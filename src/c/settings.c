#include "app_state.h"
#include "settings.h"

ClaySettings g_settings;

static int32_t tuple_to_int(const Tuple *t) {
  if (!t || t->length == 0) {
    return 0;
  }
  if (t->type == TUPLE_CSTRING) {
    return atoi(t->value->cstring);
  }
  if (t->type == TUPLE_UINT) {
    if (t->length == 1) return (int32_t)t->value->uint8;
    if (t->length == 2) return (int32_t)t->value->uint16;
    if (t->length == 4) return (int32_t)t->value->uint32;
    return 0;
  }
  if (t->type == TUPLE_INT) {
    if (t->length == 1) return (int32_t)t->value->int8;
    if (t->length == 2) return (int32_t)t->value->int16;
    if (t->length == 4) return (int32_t)t->value->int32;
    return 0;
  }
  return 0;
}

static void default_settings(void) {
  // Default palette: Washi & Indigo (all values exact Clay 64-color hex)
  g_settings.schema_version           = SETTINGS_VERSION;
  g_settings.background_color         = GColorWhite;                 // 0xFFFFFF
  g_settings.shadow_color             = GColorFromHEX(0xAAAAAA);     // soft cast shadow
  g_settings.fold_lit_color           = GColorWhite;                 // 0xFFFFFF front lit washi
  g_settings.fold_shadow_color        = GColorFromHEX(0xAAAAAA);     // 0xAAAAAA front shadow
  g_settings.active_lit_color         = GColorFromHEX(0xAAAAFF);     // 0xAAAAFF back lining lit
  g_settings.active_shadow_color      = GColorFromHEX(0x5555AA);     // 0x5555AA back lining shadow
  g_settings.hour_lit_color           = GColorFromHEX(0xFF5555);     // 0xFF5555 vermilion tip lit
  g_settings.hour_shadow_color        = GColorFromHEX(0xAA0000);     // 0xAA0000 vermilion tip shadow
  g_settings.crease_color             = GColorFromHEX(0x000055);     // 0x000055 deep indigo crease ink
  g_settings.accent_color             = GColorFromHEX(0xAA0000);     // 0xAA0000 vermilion accent tick
  g_settings.rim_ticks_style          = RIM_TICKS_MARKED;
  g_settings.show_minute_tab          = 1;
  g_settings.center_display           = CENTER_DISPLAY_NONE;
  g_settings.hour_motion              = HOUR_MOTION_STEP;
  g_settings.hour_anim_enabled        = 1;
  g_settings.minute_fold_anim_enabled = 1;
  g_settings.stage_snap_anim_enabled  = 1;
  g_settings.solar_lighting_mode      = SOLAR_LIGHT_FULL;
  g_settings.soft_shadows             = 0;
  g_settings.has_location             = 0;
  g_settings.lat_e4                   = 0;
  g_settings.lon_e4                   = 0;
  g_settings.time_mode                = TIME_MODE_12H;
  g_settings.date_display             = DATE_DISPLAY_DOW_DAY;
}

void load_settings(void) {
  default_settings();
  ClaySettings loaded;
  if (persist_read_data(SETTINGS_KEY, &loaded, sizeof(loaded)) == (int)sizeof(loaded) &&
      loaded.schema_version == SETTINGS_VERSION) {
    g_settings = loaded;
  }
}

static void save_settings(void) {
  persist_write_data(SETTINGS_KEY, &g_settings, sizeof(g_settings));
}

typedef struct {
  const uint32_t *key;
  uint16_t offset;
} ColorSpec;

typedef struct {
  const uint32_t *key;
  uint16_t offset;
  uint8_t min_val;
  uint8_t max_val;
  uint8_t is_bool;
} U8Spec;

static const ColorSpec k_colors[] = {
  { &MESSAGE_KEY_BackgroundColor,   offsetof(ClaySettings, background_color) },
  { &MESSAGE_KEY_ShadowColor,       offsetof(ClaySettings, shadow_color) },
  { &MESSAGE_KEY_FoldLitColor,      offsetof(ClaySettings, fold_lit_color) },
  { &MESSAGE_KEY_FoldShadowColor,   offsetof(ClaySettings, fold_shadow_color) },
  { &MESSAGE_KEY_ActiveLitColor,    offsetof(ClaySettings, active_lit_color) },
  { &MESSAGE_KEY_ActiveShadowColor, offsetof(ClaySettings, active_shadow_color) },
  { &MESSAGE_KEY_HourLitColor,      offsetof(ClaySettings, hour_lit_color) },
  { &MESSAGE_KEY_HourShadowColor,   offsetof(ClaySettings, hour_shadow_color) },
  { &MESSAGE_KEY_CreaseColor,       offsetof(ClaySettings, crease_color) },
  { &MESSAGE_KEY_AccentColor,       offsetof(ClaySettings, accent_color) },
};

static const U8Spec k_u8[] = {
  { &MESSAGE_KEY_RimTicksStyle,         offsetof(ClaySettings, rim_ticks_style),          RIM_TICKS_MINIMAL,   RIM_TICKS_MARKED,    0 },
  { &MESSAGE_KEY_ShowMinuteTab,         offsetof(ClaySettings, show_minute_tab),          0,                   1,                   1 },
  { &MESSAGE_KEY_CenterDisplay,         offsetof(ClaySettings, center_display),           CENTER_DISPLAY_NONE, CENTER_DISPLAY_TIME, 0 },
  { &MESSAGE_KEY_HourHandMotion,        offsetof(ClaySettings, hour_motion),              HOUR_MOTION_STEP,    HOUR_MOTION_SMOOTH,  0 },
  { &MESSAGE_KEY_HourAnimEnabled,       offsetof(ClaySettings, hour_anim_enabled),        0,                   1,                   1 },
  { &MESSAGE_KEY_MinuteFoldAnimEnabled, offsetof(ClaySettings, minute_fold_anim_enabled), 0,                   1,                   1 },
  { &MESSAGE_KEY_StageSnapAnimEnabled,  offsetof(ClaySettings, stage_snap_anim_enabled),  0,                   1,                   1 },
  { &MESSAGE_KEY_SolarLightingMode,     offsetof(ClaySettings, solar_lighting_mode),      SOLAR_LIGHT_OFF,     SOLAR_LIGHT_FULL,    0 },
  { &MESSAGE_KEY_SoftShadows,           offsetof(ClaySettings, soft_shadows),             0,                   1,                   1 },
  { &MESSAGE_KEY_TimeMode,              offsetof(ClaySettings, time_mode),                TIME_MODE_12H,       TIME_MODE_24H,       0 },
  { &MESSAGE_KEY_DateDisplay,           offsetof(ClaySettings, date_display),             DATE_DISPLAY_NONE,   DATE_DISPLAY_MON,    0 },
};

void inbox_received_handler(DictionaryIterator *iter, void *context) {
  (void)context;
  bool updated = false;
  uint8_t *base = (uint8_t *)&g_settings;

  for (size_t i = 0; i < ARRAY_LENGTH(k_colors); i++) {
    Tuple *t = dict_find(iter, *k_colors[i].key);
    if (t) {
      GColor val = GColorFromHEX((uint32_t)tuple_to_int(t));
      GColor *dst = (GColor *)(base + k_colors[i].offset);
      if (!gcolor_equal(val, *dst)) {
        *dst = val;
        updated = true;
      }
    }
  }

  for (size_t i = 0; i < ARRAY_LENGTH(k_u8); i++) {
    Tuple *t = dict_find(iter, *k_u8[i].key);
    if (t) {
      int32_t raw = tuple_to_int(t);
      uint8_t val = k_u8[i].is_bool
        ? (raw ? 1 : 0)
        : (uint8_t)clamp_i32(raw, k_u8[i].min_val, k_u8[i].max_val);
      uint8_t *dst = base + k_u8[i].offset;
      if (val != *dst) {
        *dst = val;
        updated = true;
      }
    }
  }

  Tuple *t_lat = dict_find(iter, MESSAGE_KEY_LocationLat);
  Tuple *t_lon = dict_find(iter, MESSAGE_KEY_LocationLon);
  if (t_lat && t_lon) {
    int32_t lat_e4 = tuple_to_int(t_lat);
    int32_t lon_e4 = tuple_to_int(t_lon);
    if (lat_e4 >= -900000 && lat_e4 <= 900000 && lon_e4 >= -1800000 && lon_e4 <= 1800000) {
      if (!g_settings.has_location || g_settings.lat_e4 != lat_e4 || g_settings.lon_e4 != lon_e4) {
        g_settings.has_location = 1;
        g_settings.lat_e4 = lat_e4;
        g_settings.lon_e4 = lon_e4;
        updated = true;
      }
    }
  }

  if (updated) {
    save_settings();
    app_on_settings_saved();
  }
}
