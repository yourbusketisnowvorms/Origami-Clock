#pragma once

#include <pebble.h>
#include <stddef.h>
#include <stdint.h>

#define SETTINGS_KEY     1
#define SETTINGS_VERSION 3

// Fixed-point coordinate scale: 1/16 px
#define FP_SHIFT 4
#define FP_ONE   (1 << FP_SHIFT)

// Reference angle geometry (12 hourly positions around the dial)
#define ORIGAMI_PLEAT_COUNT    12
#define ORIGAMI_STEP_ANGLE     (TRIG_MAX_ANGLE / ORIGAMI_PLEAT_COUNT)

// Rim anchor ticks
typedef enum {
  RIM_TICKS_MINIMAL = 0, // 12 subtle radial notches (cardinals slightly longer)
  RIM_TICKS_NONE    = 1, // Pure origami geometry only
  RIM_TICKS_MARKED  = 2, // 12 notches + 60 tiny minute dots/ticks
} RimTicksStyle;

// Optional time readout (replaces 6 or 12 o'clock rim tick)
typedef enum {
  CENTER_DISPLAY_NONE   = 0, // Pure origami (no time readout)
  CENTER_DISPLAY_HOUR   = 1, // Vector hour numeral replacing 6 / 12 o'clock tick
  CENTER_DISPLAY_TIME   = 2, // Vector H:MM replacing 6 / 12 o'clock tick
} CenterDisplay;

// Hour motion
typedef enum {
  HOUR_MOTION_STEP   = 0, // Snaps cleanly to each hour index (0..11)
  HOUR_MOTION_SMOOTH = 1, // Drifts smoothly between hour positions
} HourMotion;

// Time format for optional time readout
typedef enum {
  TIME_MODE_12H = 0,
  TIME_MODE_24H = 1,
} TimeMode;

// Optional date readout (replaces 6 or 12 o'clock rim tick)
typedef enum {
  DATE_DISPLAY_NONE    = 0,
  DATE_DISPLAY_DAY     = 1, // 29
  DATE_DISPLAY_DOW_DAY = 2, // TUE 29
  DATE_DISPLAY_MON_DAY = 3, // DEC 29
  DATE_DISPLAY_MD      = 4, // 12/29
  DATE_DISPLAY_DM      = 5, // 29/12
  DATE_DISPLAY_FULL    = 6, // TUE DEC 29
  DATE_DISPLAY_DOW     = 7, // TUE
  DATE_DISPLAY_MON     = 8, // DEC
} DateDisplay;

// Solar lighting modes driven by real-time solar altitude & azimuth
typedef enum {
  SOLAR_LIGHT_OFF    = 0, // Static top-left studio light
  SOLAR_LIGHT_SHADOW = 1, // Moving sun shadow & real facet flip (preserves custom colors)
  SOLAR_LIGHT_WARM   = 2, // Moving shadow + low-sun dimming (keeps light mat)
  SOLAR_LIGHT_FULL   = 3, // Full day-night gallery lighting (dawn/day/sunset/night)
} SolarLightingMode;

typedef struct {
  uint8_t schema_version;
  GColor background_color;   // Outer mat / gallery backdrop
  GColor shadow_color;       // Cast drop shadow under origami form
  GColor fold_lit_color;     // Tucked / remaining-minute pleat (lit facet)
  GColor fold_shadow_color;  // Tucked / remaining-minute pleat (shaded facet)
  GColor active_lit_color;   // Unfolded / elapsed-minute pleat (lit facet)
  GColor active_shadow_color;// Unfolded / elapsed-minute pleat (shaded facet)
  GColor hour_lit_color;     // Hero current-hour pleat (lit facet)
  GColor hour_shadow_color;  // Hero current-hour pleat (shaded facet)
  GColor crease_color;       // Crisp valley/mountain crease lines & ticks
  GColor accent_color;       // Rim highlight / active hour tick / minute tab accent
  uint8_t rim_ticks_style;
  uint8_t show_minute_tab;
  uint8_t center_display;
  uint8_t hour_motion;
  uint8_t hour_anim_enabled;
  uint8_t minute_fold_anim_enabled;
  uint8_t stage_snap_anim_enabled;
  uint8_t solar_lighting_mode;
  uint8_t soft_shadows;
  uint8_t has_location;
  int32_t lat_e4;
  int32_t lon_e4;
  uint8_t time_mode;
  uint8_t date_display;
} ClaySettings;

extern ClaySettings g_settings;

// Pure integer helpers (zero float/double — gabbro has no FPU)
static inline int32_t min_i32(int32_t a, int32_t b) { return a < b ? a : b; }
static inline int32_t max_i32(int32_t a, int32_t b) { return a > b ? a : b; }
static inline int32_t clamp_i32(int32_t v, int32_t lo, int32_t hi) {
  return v < lo ? lo : (v > hi ? hi : v);
}

// Convert clockwise clock angle from 12 o'clock (0..TRIG_MAX_ANGLE) to unit trig vector.
// Screen coordinates: +x right, +y down.
// 12 o'clock -> (0, -TRIG_MAX_RATIO), 3 o'clock -> (+TRIG_MAX_RATIO, 0).
static inline void clock_trig(int32_t angle, int32_t *out_dx, int32_t *out_dy) {
  *out_dx = sin_lookup(angle);
  *out_dy = -cos_lookup(angle);
}

// Pure integer square root (floor)
static inline uint32_t isqrt_u32(uint32_t n) {
  uint32_t res = 0;
  uint32_t bit = 1U << 30;
  while (bit > n) {
    bit >>= 2;
  }
  while (bit != 0) {
    if (n >= res + bit) {
      n -= res + bit;
      res = (res >> 1) + bit;
    } else {
      res >>= 1;
    }
    bit >>= 2;
  }
  return res;
}

// Smooth cubic ease-in-out on [0, 1024] -> [0, 1024]
static inline int32_t ease_in_out_1024(int32_t t) {
  t = clamp_i32(t, 0, 1024);
  if (t < 512) {
    // 4 * (t/1024)^3 * 1024 = 4 * t^3 / 1024^2
    int32_t t2 = (t * t) >> 10;
    return (t2 * t * 4) >> 10;
  } else {
    int32_t u = 1024 - t;
    int32_t u2 = (u * u) >> 10;
    return 1024 - ((u2 * u * 4) >> 10);
  }
}

void app_on_settings_saved(void);
void app_trigger_hour_anim(int prev_hour_idx, int next_hour_idx);
