#include "origami_render.h"
#include "raster.h"
#include "solar.h"

typedef struct {
  int32_t x;
  int32_t y;
} PtFP;

#define MAX_POLY_VERTS 12

typedef struct {
  int n;
  PtFP v[MAX_POLY_VERTS];
} PolyFP;

// Reference square-diamond half-diagonal (total tip-to-tail 184 px inside 260x260 screen).
#define ENV_D_PX          92
#define ENV_D_FP          (ENV_D_PX << FP_SHIFT)
#define ENV_SIDE_FP       (130 << FP_SHIFT)               // D * sqrt(2) ~= 130.1 px
#define ENV_WING_Y_FP     (ENV_SIDE_FP - ENV_D_FP)        // +38 px (bottom edge of folded wings)
#define ENV_TAIL_END_Y_FP (2 * ENV_WING_Y_FP - ENV_D_FP)  // -16 px (lands flush on wings at :59)

static inline int32_t lerp_1024(int32_t a, int32_t b, int32_t t) {
  return a + (((b - a) * t) >> 10);
}

static inline int32_t norm_angle(int32_t a) {
  int32_t m = a % TRIG_MAX_ANGLE;
  return m < 0 ? m + TRIG_MAX_ANGLE : m;
}

static inline int32_t lerp_angle_1024(int32_t a, int32_t b, int32_t t) {
  int32_t diff = b - a;
  if (diff < -TRIG_MAX_ANGLE / 2) diff += TRIG_MAX_ANGLE;
  if (diff > TRIG_MAX_ANGLE / 2) diff -= TRIG_MAX_ANGLE;
  return norm_angle(a + ((diff * t) >> 10));
}

static inline void polar_fp(int32_t cx_fp, int32_t cy_fp, int32_t angle, int32_t r_fp,
                            int32_t *out_x_fp, int32_t *out_y_fp) {
  int32_t dx, dy;
  clock_trig(angle, &dx, &dy);
  *out_x_fp = cx_fp + ((r_fp * dx) >> 16);
  *out_y_fp = cy_fp + ((r_fp * dy) >> 16);
}

static inline PtFP xform_pt(PtFP p, int32_t cx_fp, int32_t cy_fp,
                            int32_t sin_a, int32_t cos_a, int32_t scale_1024) {
  int32_t sx = (p.x * scale_1024) >> 10;
  int32_t sy = (p.y * scale_1024) >> 10;
  return (PtFP){
    .x = cx_fp + ((sx * cos_a - sy * sin_a) >> 16),
    .y = cy_fp + ((sx * sin_a + sy * cos_a) >> 16),
  };
}

static void xform_poly_to_screen(const PolyFP *in, PolyFP *out,
                                 int32_t cx_fp, int32_t cy_fp,
                                 int32_t sin_a, int32_t cos_a, int32_t scale_1024) {
  out->n = in->n;
  for (int i = 0; i < in->n; i++) {
    out->v[i] = xform_pt(in->v[i], cx_fp, cy_fp, sin_a, cos_a, scale_1024);
  }
}

static bool extract_poly_coords(const PolyFP *p, int32_t ox_fp, int32_t oy_fp,
                                int32_t xs[MAX_POLY_VERTS], int32_t ys[MAX_POLY_VERTS]) {
  if (p->n < 3 || p->n > MAX_POLY_VERTS) return false;
  for (int i = 0; i < p->n; i++) {
    xs[i] = p->v[i].x + ox_fp;
    ys[i] = p->v[i].y + oy_fp;
  }
  return true;
}

static void fill_screen_poly(GBitmap *fb, GRect fb_bounds, bool is_8bit,
                             const PolyFP *p, int32_t ox_fp, int32_t oy_fp, GColor8 color) {
  int32_t xs[MAX_POLY_VERTS], ys[MAX_POLY_VERTS];
  if (extract_poly_coords(p, ox_fp, oy_fp, xs, ys)) {
    fb_fill_convex_poly_aa(fb, fb_bounds, is_8bit, xs, ys, p->n, color);
  }
}

// Compute per-ring offset vector (ux, uy) for a capped 3-ring IGN soft shadow penumbra.
static bool soft_shadow_step(int32_t dx, int32_t dy, int32_t div,
                             int32_t min_step, int32_t max_step,
                             int32_t *out_ux, int32_t *out_uy) {
  uint32_t len = isqrt_u32((uint32_t)(dx * dx + dy * dy));
  if (len == 0) return false;
  int32_t step = clamp_i32((int32_t)(len / (uint32_t)div), min_step, max_step);
  *out_ux = (int32_t)(((int64_t)dx * step) / (int32_t)len);
  *out_uy = (int32_t)(((int64_t)dy * step) / (int32_t)len);
  return true;
}

static const uint8_t k_penumbra_thresh[3] = { 4, 8, 12 }; // 25%, 50%, 75% (outer -> inner)

static void cast_shadow_poly_opt_soft(GBitmap *fb, GRect fb_bounds, bool is_8bit,
                                      const int32_t *xs, const int32_t *ys, int n,
                                      int32_t dx, int32_t dy, int32_t div,
                                      int32_t min_step, int32_t max_step,
                                      GColor8 bg_color, GColor8 shadow_color) {
  int32_t ux, uy;
  if (g_settings.soft_shadows && soft_shadow_step(dx, dy, div, min_step, max_step, &ux, &uy)) {
    int32_t rxs[MAX_POLY_VERTS], rys[MAX_POLY_VERTS];
    for (int r = 3; r >= 1; r--) {
      for (int i = 0; i < n; i++) {
        rxs[i] = xs[i] + ux * r;
        rys[i] = ys[i] + uy * r;
      }
      fb_fill_shadow_poly_dither_aa(fb, fb_bounds, is_8bit, rxs, rys, n,
                                    bg_color, shadow_color, k_penumbra_thresh[3 - r]);
    }
  }
  fb_fill_shadow_poly_aa(fb, fb_bounds, is_8bit, xs, ys, n, bg_color, shadow_color);
}

static void fill_screen_shadow(GBitmap *fb, GRect fb_bounds, bool is_8bit,
                               const PolyFP *p, int32_t ox_fp, int32_t oy_fp,
                               GColor8 bg_color, GColor8 shadow_color) {
  int32_t xs[MAX_POLY_VERTS], ys[MAX_POLY_VERTS];
  if (!extract_poly_coords(p, ox_fp, oy_fp, xs, ys)) return;
  cast_shadow_poly_opt_soft(fb, fb_bounds, is_8bit, xs, ys, p->n,
                            ox_fp, oy_fp, 6, 12, 32, bg_color, shadow_color);
}

static void stroke_screen_poly(GBitmap *fb, GRect fb_bounds, bool is_8bit,
                               const PolyFP *p, int32_t width_fp, GColor8 color) {
  if (p->n < 2) return;
  for (int i = 0; i < p->n; i++) {
    int j = (i + 1) % p->n;
    fb_draw_line_aa(fb, fb_bounds, is_8bit, p->v[i].x, p->v[i].y, p->v[j].x, p->v[j].y, width_fp, color);
  }
}

static inline int32_t side_dot(PtFP p, PtFP mid, PtFP n) {
  return (p.x - mid.x) * n.x + (p.y - mid.y) * n.y;
}

static PtFP reflect_pt(PtFP p, PtFP mid, PtFP n, int32_t n_len_sq) {
  if (n_len_sq <= 0) return p;
  int64_t num = (int64_t)2 * (int64_t)side_dot(p, mid, n);
  return (PtFP){
    .x = p.x - (int32_t)((num * (int64_t)n.x) / (int64_t)n_len_sq),
    .y = p.y - (int32_t)((num * (int64_t)n.y) / (int64_t)n_len_sq),
  };
}

static PtFP intersect_seg(PtFP a, PtFP b, int32_t da, int32_t db) {
  int32_t denom = da - db;
  if (denom == 0) return a;
  int64_t num = (int64_t)da;
  return (PtFP){
    .x = a.x + (int32_t)((num * (int64_t)(b.x - a.x)) / (int64_t)denom),
    .y = a.y + (int32_t)((num * (int64_t)(b.y - a.y)) / (int64_t)denom),
  };
}

// Split convex polygon `in` by crease line (through `mid`, normal `n`):
//   out_keep: points with side_dot >= 0
//   out_fold: optional; when non-NULL, points with side_dot <= 0 reflected across the crease line
static void fold_poly(const PolyFP *in, PtFP mid, PtFP n,
                      PolyFP *out_keep, PolyFP *out_fold) {
  out_keep->n = 0;
  if (out_fold) out_fold->n = 0;
  if (in->n < 3) return;

  int32_t n_len_sq = 0;
  if (out_fold) {
    n_len_sq = n.x * n.x + n.y * n.y;
    if (n_len_sq <= 0) {
      *out_keep = *in;
      return;
    }
  }

  PolyFP raw_fold;
  raw_fold.n = 0;

  for (int i = 0; i < in->n; i++) {
    int j = (i + 1) % in->n;
    PtFP a = in->v[i], b = in->v[j];
    int32_t da = side_dot(a, mid, n);
    int32_t db = side_dot(b, mid, n);
    bool a_in = (da >= 0), b_in = (db >= 0);

    if (a_in && out_keep->n < MAX_POLY_VERTS) out_keep->v[out_keep->n++] = a;
    if (!a_in && out_fold && raw_fold.n < MAX_POLY_VERTS) raw_fold.v[raw_fold.n++] = a;

    if (a_in != b_in) {
      PtFP hit = intersect_seg(a, b, da, db);
      if (out_keep->n < MAX_POLY_VERTS) out_keep->v[out_keep->n++] = hit;
      if (out_fold && raw_fold.n < MAX_POLY_VERTS) raw_fold.v[raw_fold.n++] = hit;
    }
  }

  if (out_fold && raw_fold.n >= 3) {
    for (int i = 0; i < raw_fold.n; i++) {
      out_fold->v[i] = reflect_pt(raw_fold.v[i], mid, n, n_len_sq);
    }
    out_fold->n = raw_fold.n;
  }
}

static void clip_screen_poly(const PolyFP *subj, const PolyFP *clip, PolyFP *out) {
  out->n = 0;
  if (subj->n < 3 || clip->n < 3) return;

  int64_t area2 = 0;
  for (int i = 0; i < clip->n; i++) {
    int j = (i + 1) % clip->n;
    area2 += (int64_t)clip->v[i].x * clip->v[j].y - (int64_t)clip->v[i].y * clip->v[j].x;
  }
  if (area2 == 0) return;
  int32_t sign = (area2 > 0) ? 1 : -1;

  PolyFP cur = *subj;
  for (int i = 0; i < clip->n && cur.n >= 3; i++) {
    int j = (i + 1) % clip->n;
    PtFP n = {
      (clip->v[i].y - clip->v[j].y) * sign,
      (clip->v[j].x - clip->v[i].x) * sign,
    };
    PolyFP next;
    fold_poly(&cur, clip->v[i], n, &next, NULL);
    cur = next;
  }
  *out = cur;
}

static void draw_flap_shadow_clipped(GBitmap *fb, GRect fb_bounds, bool is_8bit,
                                     const PolyFP *flap_screen, const PolyFP *base_screen,
                                     int32_t ox_fp, int32_t oy_fp) {
  if (flap_screen->n < 3 || base_screen->n < 3) return;
  PolyFP flap_sh;
  flap_sh.n = flap_screen->n;
  for (int i = 0; i < flap_screen->n; i++) {
    flap_sh.v[i].x = flap_screen->v[i].x + ox_fp;
    flap_sh.v[i].y = flap_screen->v[i].y + oy_fp;
  }
  PolyFP clipped;
  clip_screen_poly(&flap_sh, base_screen, &clipped);
  if (clipped.n < 3 || clipped.n > MAX_POLY_VERTS) return;
  int32_t xs[MAX_POLY_VERTS], ys[MAX_POLY_VERTS];
  for (int i = 0; i < clipped.n; i++) {
    xs[i] = clipped.v[i].x;
    ys[i] = clipped.v[i].y;
  }
  fb_darken_convex_poly_aa(fb, fb_bounds, is_8bit, xs, ys, clipped.n);
}

// Shared crease line for Stage 1 (right wing, 0..20m) and Stage 2 (left wing, 20..40m).
static bool stage_crease(int stage, int32_t fold_t, PtFP *out_mid, PtFP *out_n) {
  int32_t start = (stage == 1) ? 0 : (20 * 1024);
  int32_t t = clamp_i32(((fold_t - start) * 1024) / (20 * 1024), 0, 1024);
  if (t <= 0) return false;
  int32_t side_x = (stage == 1) ? ENV_D_FP : -ENV_D_FP;
  PtFP p0 = { side_x, 0 };
  PtFP pt = { lerp_1024(side_x, 0, t), lerp_1024(0, ENV_WING_Y_FP, t) };
  *out_mid = (PtFP){ (p0.x + pt.x) / 2, (p0.y + pt.y) / 2 };
  *out_n   = (PtFP){ pt.x - p0.x, pt.y - p0.y };
  return true;
}

// Painted corner tip folded along with each paper layer (front AND back dipped vermilion).
typedef struct {
  PolyFP poly;
  PolyFP cap_l;
  PolyFP cap_r;
} FoldLayer;

// Compute the 3 sequential physical paper-fold stages from fold_t in [0..60*1024],
// folding both the sheet AND the vermilion tip regions so the nose always folds flush
// with the moving wings (never floating over or kinking across a crease).
static void compute_fold_layers(int32_t fold_t, FoldLayer *out_base,
                                FoldLayer *out_wr, FoldLayer *out_wl,
                                PolyFP *out_tail_base, int32_t *out_spine_bot_y) {
  const int32_t cap_y = -ENV_D_FP + (30 << FP_SHIFT);
  const int32_t cap_w = 30 << FP_SHIFT;

  *out_base = (FoldLayer){
    .poly  = { .n = 4, .v = { { 0, -ENV_D_FP }, { ENV_D_FP, 0 }, { 0, ENV_D_FP }, { -ENV_D_FP, 0 } } },
    .cap_l = { .n = 3, .v = { { 0, -ENV_D_FP }, { -cap_w, cap_y }, { 0, cap_y } } },
    .cap_r = { .n = 3, .v = { { 0, -ENV_D_FP }, { 0, cap_y }, { cap_w, cap_y } } },
  };
  *out_wr = (FoldLayer){ 0 };
  *out_wl = (FoldLayer){ 0 };
  out_tail_base->n = 0;

  // Fold in place via one temporary PolyFP (~1.1 KB less stack than init/after1/after2).
  // Stage 1 only crosses cap_r (x >= 0) and Stage 2 only crosses cap_l (x <= 0).
  PtFP mid, n;
  PolyFP tmp;
  if (stage_crease(1, fold_t, &mid, &n)) {
    fold_poly(&out_base->poly, mid, n, &tmp, &out_wr->poly);
    out_base->poly = tmp;
    fold_poly(&out_base->cap_r, mid, n, &tmp, &out_wr->cap_r);
    out_base->cap_r = tmp;
  }
  if (stage_crease(2, fold_t, &mid, &n)) {
    fold_poly(&out_base->poly, mid, n, &tmp, &out_wl->poly);
    out_base->poly = tmp;
    fold_poly(&out_base->cap_l, mid, n, &tmp, &out_wl->cap_l);
    out_base->cap_l = tmp;
  }
  int32_t t3 = clamp_i32(((fold_t - 40 * 1024) * 1024) / (19 * 1024), 0, 1024);
  int32_t spine_bot_y = ENV_D_FP;
  if (t3 > 0) {
    spine_bot_y = (ENV_D_FP + lerp_1024(ENV_D_FP, ENV_TAIL_END_Y_FP, t3)) / 2;
    fold_poly(&out_base->poly, (PtFP){ 0, spine_bot_y }, (PtFP){ 0, -FP_ONE }, &tmp, out_tail_base);
    out_base->poly = tmp;
  }
  *out_spine_bot_y = spine_bot_y;
}

typedef struct {
  GColor8 bg, shadow, front_lt, front_sh, back_lt, back_sh;
  GColor8 hour_lt, hour_sh, crease, accent, ui_ink, dot_ink, tab_dark;
  int32_t sh_dx, sh_dy, sun_x, sun_y;
} SolarVisuals;

// Physically-based cast shadow constants (watch flat, 12 o'clock = North).
#define PAPER_H_FP           (6 * FP_ONE)  // virtual sheet hover height above mat (6 px)
#define MAX_SHADOW_FP        (22 * FP_ONE) // horizon cap (92 + 22 = 114 px, inside 116 px ticks)
#define SIN_ALT_DAY_65K      6850          // sin(+6.0 deg) * 65536
#define SIN_ALT_LOW_65K     -1716          // sin(-1.5 deg) * 65536
#define SIN_ALT_TWILIGHT_65K -9121         // sin(-8.0 deg) * 65536

static void clamp_vec_fp(int64_t x, int64_t y, int32_t max_len, int32_t *out_x, int32_t *out_y) {
  int64_t d2 = x * x + y * y;
  int64_t max2 = (int64_t)max_len * max_len;
  if (d2 > max2) {
    uint32_t len = isqrt_u32((uint32_t)d2);
    if (len > 0) {
      x = (x * max_len) / (int64_t)len;
      y = (y * max_len) / (int64_t)len;
    }
  }
  *out_x = (int32_t)x;
  *out_y = (int32_t)y;
}

static void set_body_shadow(int32_t east_65k, int32_t north_65k, int32_t sin_alt_65k,
                            bool is_twilight, SolarVisuals *out) {
  out->sun_x = east_65k;
  out->sun_y = -north_65k;
  if (sin_alt_65k > 0) {
    // Exact flat-sheet shadow: L = h * cot(alt) pointing opposite the body azimuth.
    // At exact zenith (east = 0, north = 0), cast shadow is strictly (0, 0).
    int32_t denom = max_i32(sin_alt_65k, 1024);
    int64_t raw_x = (-(int64_t)east_65k  * PAPER_H_FP) / denom;
    int64_t raw_y = ( (int64_t)north_65k * PAPER_H_FP) / denom;
    clamp_vec_fp(raw_x, raw_y, MAX_SHADOW_FP, &out->sh_dx, &out->sh_dy);
  } else if (is_twilight) {
    uint32_t hlen = isqrt_u32((uint32_t)((int64_t)east_65k * east_65k +
                                         (int64_t)north_65k * north_65k) >> 4);
    if (hlen > 0) {
      int32_t den = (int32_t)hlen;
      out->sh_dx = (int32_t)((-(int64_t)(east_65k >> 2) * MAX_SHADOW_FP) / den);
      out->sh_dy = (int32_t)(( (int64_t)(north_65k >> 2) * MAX_SHADOW_FP) / den);
    } else {
      out->sh_dx = 0;
      out->sh_dy = 0;
    }
  } else {
    out->sh_dx = 0;
    out->sh_dy = 0;
  }
}

static void apply_paper_dim(SolarVisuals *out, int lt_steps, int sh_steps) {
  out->front_lt = dim_gcolor(out->front_lt, lt_steps, true);
  out->front_sh = dim_gcolor(out->front_sh, sh_steps, true);
  out->back_lt  = dim_gcolor(out->back_lt,  lt_steps, true);
  out->back_sh  = dim_gcolor(out->back_sh,  sh_steps, true);
  out->hour_lt  = dim_gcolor(out->hour_lt,  lt_steps, true);
  out->hour_sh  = dim_gcolor(out->hour_sh,  sh_steps, true);
}

static void compute_solar_lighting(const struct tm *t, SolarVisuals *out) {
  const uint8_t solar_mode = g_settings.solar_lighting_mode;

  out->bg       = g_settings.background_color;
  out->shadow   = g_settings.shadow_color;
  out->front_lt = g_settings.fold_lit_color;
  out->front_sh = g_settings.fold_shadow_color;
  out->back_lt  = g_settings.active_lit_color;
  out->back_sh  = g_settings.active_shadow_color;
  out->hour_lt  = g_settings.hour_lit_color;
  out->hour_sh  = g_settings.hour_shadow_color;
  out->crease   = g_settings.crease_color;
  out->accent   = g_settings.accent_color;
  out->sh_dx    = 4 * FP_ONE;
  out->sh_dy    = 6 * FP_ONE;
  out->sun_x    = -32768; // 65536-scale (-0.5, -0.5)
  out->sun_y    = -32768;

  bool night_white_ticks = false;
  if (solar_mode != SOLAR_LIGHT_OFF) {
    SkyState sky = { 0 };
    compute_sky_state(t, &sky);

    bool is_low_sun  = (sky.sun_sin_alt_65k >  SIN_ALT_LOW_65K && sky.sun_sin_alt_65k <= SIN_ALT_DAY_65K);
    bool is_twilight = (sky.sun_sin_alt_65k >  SIN_ALT_TWILIGHT_65K && sky.sun_sin_alt_65k <= SIN_ALT_LOW_65K);
    bool is_night    = (sky.sun_sin_alt_65k <= SIN_ALT_TWILIGHT_65K);

    // At night, switch light source & shadow casting to the real Moon (when above horizon).
    if (!is_night) {
      set_body_shadow(sky.sun_east_65k, sky.sun_north_65k, sky.sun_sin_alt_65k, is_twilight, out);
    } else if (sky.moon_sin_alt_65k > 0 && sky.moon_illum_1024 >= 100) {
      set_body_shadow(sky.moon_east_65k, sky.moon_north_65k, sky.moon_sin_alt_65k, false, out);
    } else {
      out->sun_x = 0;
      out->sun_y = 0;
      out->sh_dx = 0;
      out->sh_dy = 0;
    }

    if (solar_mode == SOLAR_LIGHT_WARM || solar_mode == SOLAR_LIGHT_FULL) {
      if (!is_night && sky.solar_eclipse == 2 && solar_mode == SOLAR_LIGHT_FULL) {
        // Total / deep solar eclipse: daytime falls dark like a moonless night.
        out->bg     = dim_gcolor(out->bg,     3, false);
        out->shadow = dim_gcolor(out->shadow, 3, false);
        apply_paper_dim(out, 2, 3);
        out->crease = dim_gcolor(out->crease, 1, false);
        out->accent = GColorYellow;
        night_white_ticks = true;
      } else if (!is_night && sky.solar_eclipse >= 1) {
        out->bg     = dim_gcolor(out->bg,     2, false);
        out->shadow = dim_gcolor(out->shadow, 2, false);
        apply_paper_dim(out, 1, 1);
      } else if (is_low_sun || (is_twilight && solar_mode == SOLAR_LIGHT_WARM)) {
        out->bg       = dim_gcolor(out->bg,       1, false);
        out->shadow   = dim_gcolor(out->shadow,   2, false);
        out->front_sh = dim_gcolor(out->front_sh, 1, true);
        out->back_sh  = dim_gcolor(out->back_sh,  1, true);
        out->hour_sh  = dim_gcolor(out->hour_sh,  1, true);
      } else if (is_twilight) {
        out->bg     = dim_gcolor(out->bg,     2, false);
        out->shadow = dim_gcolor(out->shadow, 3, false);
        apply_paper_dim(out, 1, 1);
      } else if (is_night && solar_mode == SOLAR_LIGHT_FULL) {
        // Night brightness follows real lunar illumination (phase * lunar eclipse) while moon is up.
        int32_t eff_illum = (sky.moon_sin_alt_65k > 0) ? sky.moon_illum_1024 : 0;
        out->shadow = dim_gcolor(out->shadow, 3, false);
        out->crease = dim_gcolor(out->crease, 1, true);
        out->accent = GColorYellow;
        night_white_ticks = true;
        if (eff_illum >= 512) {
          // Full / bright gibbous moon (>=50% lit): full-bright paper with crisp shadow on slate mat.
          out->bg = dim_gcolor(out->bg, 2, false);
        } else if (eff_illum >= 256) {
          // Quarter / crescent moon: dark night mat, gently dimmed paper.
          out->bg = dim_gcolor(out->bg, 3, false);
          apply_paper_dim(out, 1, 1);
        } else if (eff_illum >= 100) {
          // Thin crescent moon: dim paper with preserved hue.
          out->bg = dim_gcolor(out->bg, 3, false);
          apply_paper_dim(out, 2, 2);
        } else {
          // New moon / total lunar eclipse / moon below horizon: minimum brightness.
          out->bg = dim_gcolor(out->bg, 3, false);
          apply_paper_dim(out, 2, 3);
        }
      }
    }

    // Contrast guards so cast shadow and creases never merge invisibly into paper or mat
    // after 2-bit-per-channel dimming.
    if (gcolor_equal(out->crease, out->bg) && !gcolor_equal(g_settings.crease_color, out->bg)) {
      out->crease = g_settings.crease_color;
    }
    if (!gcolor_equal(g_settings.shadow_color, g_settings.background_color) &&
        (out->sh_dx != 0 || out->sh_dy != 0)) {
      bool sh_collides = gcolor_equal(out->shadow, out->front_sh) ||
                         gcolor_equal(out->shadow, out->front_lt) ||
                         gcolor_equal(out->shadow, out->back_sh)  ||
                         gcolor_equal(out->shadow, out->back_lt);
      if (sh_collides) {
        GColor8 darker = dim_gcolor(out->shadow, 1, false);
        if (!gcolor_equal(darker, out->bg)) {
          out->shadow = darker;
        }
      }
    }
  }

  bool dark_bg = ((out->bg.r + out->bg.g + out->bg.b) <= 3);
  bool dark_crease = ((out->crease.r + out->crease.g + out->crease.b) <= 3);
  bool need_contrast = gcolor_equal(out->crease, out->bg) || (dark_bg && dark_crease);
  out->ui_ink   = night_white_ticks ? GColorWhite : (need_contrast ? out->back_lt : out->crease);
  out->dot_ink  = night_white_ticks ? GColorWhite : out->shadow;
  out->tab_dark = need_contrast ? out->back_sh : out->crease;
}

typedef struct {
  int active_hour_idx;
  int32_t hour_angle;
  int32_t fold_t;
  int32_t tab_angle;
  int32_t scale_1024;
  int32_t flap_sh_scale;
  bool hide_tab;
} FramePose;

static void eval_frame_pose(const struct tm *t, const OrigamiAnimState *anim, FramePose *out) {
  out->active_hour_idx = t->tm_hour % 12;
  out->hour_angle      = out->active_hour_idx * ORIGAMI_STEP_ANGLE;
  if (g_settings.hour_motion == HOUR_MOTION_SMOOTH && !(anim && anim->anim_active)) {
    out->hour_angle = norm_angle(out->hour_angle + (t->tm_min * ORIGAMI_STEP_ANGLE) / 60);
  }
  out->fold_t        = t->tm_min * 1024;
  out->tab_angle     = (t->tm_min * TRIG_MAX_ANGLE) / 60;
  out->scale_1024    = 1024;
  out->flap_sh_scale = 1024;
  out->hide_tab      = false;

  if (!anim || !anim->anim_active) return;

  int32_t p = clamp_i32(anim->anim_progress, 0, 1024);
  int32_t ta_prev = (anim->anim_prev_min * TRIG_MAX_ANGLE) / 60;
  int32_t ta_next = (anim->anim_next_min * TRIG_MAX_ANGLE) / 60;

  if (anim->type == ORIGAMI_ANIM_HOUR_UNFOLD) {
    int32_t a_prev = anim->anim_prev_hour_idx * ORIGAMI_STEP_ANGLE;
    int32_t a_next = anim->anim_next_hour_idx * ORIGAMI_STEP_ANGLE;
    if (p < 480) {
      int32_t q = ease_in_out_1024((p * 1024) / 480);
      out->fold_t          = lerp_1024(59 * 1024, 0, q);
      out->scale_1024      = lerp_1024(1024, 900, q);
      out->hour_angle      = a_prev;
      out->active_hour_idx = anim->anim_prev_hour_idx;
      out->hide_tab        = true;
    } else {
      int32_t raw_q = ((p - 480) * 1024) / (1024 - 480);
      int32_t q = ease_in_out_1024(raw_q);
      int32_t u = raw_q - 768;
      int32_t spring = (raw_q > 512 && u * u < 256 * 256)
                         ? (((256 * 256 - u * u) * 28) / (256 * 256)) : 0;
      out->fold_t          = 0;
      out->scale_1024      = lerp_1024(900, 1024, q) + spring;
      out->hour_angle      = lerp_angle_1024(a_prev, a_next, q);
      out->active_hour_idx = anim->anim_next_hour_idx;
    }
  } else if (anim->type == ORIGAMI_ANIM_MINUTE_FOLD) {
    int32_t q = ease_in_out_1024(p);
    out->fold_t    = lerp_1024(anim->anim_prev_min * 1024, anim->anim_next_min * 1024, q);
    out->tab_angle = lerp_angle_1024(ta_prev, ta_next, q);
    if (g_settings.hour_motion == HOUR_MOTION_SMOOTH) {
      int32_t h_base = out->active_hour_idx * ORIGAMI_STEP_ANGLE;
      int32_t h_prev = norm_angle(h_base + (anim->anim_prev_min * ORIGAMI_STEP_ANGLE) / 60);
      int32_t h_next = norm_angle(h_base + (anim->anim_next_min * ORIGAMI_STEP_ANGLE) / 60);
      out->hour_angle = lerp_angle_1024(h_prev, h_next, q);
    }
    int32_t u = p - 512;
    int32_t lift = (512 * 512 - u * u) / ((512 * 512) / 14);
    if (lift > 0) out->scale_1024 = 1024 + lift;
  } else if (anim->type == ORIGAMI_ANIM_STAGE_SNAP) {
    int32_t slide_end = g_settings.minute_fold_anim_enabled ? 440 : 0;
    int32_t bounce_p = 0;
    if (slide_end > 0 && p < slide_end) {
      int32_t q = ease_in_out_1024((p * 1024) / slide_end);
      out->fold_t    = lerp_1024(anim->anim_prev_min * 1024, anim->anim_next_min * 1024, q);
      out->tab_angle = lerp_angle_1024(ta_prev, ta_next, q);
    } else {
      out->fold_t    = anim->anim_next_min * 1024;
      out->tab_angle = ta_next;
      bounce_p       = ((p - slide_end) * 1024) / (1024 - slide_end);
    }
    if (bounce_p > 0) {
      if (bounce_p < 360) {
        int32_t bq = ease_in_out_1024((bounce_p * 1024) / 360);
        out->scale_1024    = lerp_1024(1024, 956, bq);
        out->flap_sh_scale = lerp_1024(1024, 2048, bq);
      } else if (bounce_p < 720) {
        int32_t bq = ease_in_out_1024(((bounce_p - 360) * 1024) / 360);
        out->scale_1024    = lerp_1024(956, 1044, bq);
        out->flap_sh_scale = lerp_1024(2048, 1024, bq);
      } else {
        int32_t bq = ease_in_out_1024(((bounce_p - 720) * 1024) / 304);
        out->scale_1024 = lerp_1024(1044, 1024, bq);
      }
    }
  }
}

typedef struct {
  GBitmap *fb;
  GRect fb_bounds;
  bool is_8bit;
  int32_t cx_fp, cy_fp, sin_a, cos_a, scale_1024;
  int32_t sh_dx, sh_dy;
  const PolyFP *base_s;
  GColor8 crease, hour_l, hour_r;
} LayerCtx;

static void draw_layer_caps(const LayerCtx *rc, const PolyFP *cap_l, const PolyFP *cap_r,
                            PolyFP *tmp_s) {
  if (cap_l && cap_l->n >= 3) {
    xform_poly_to_screen(cap_l, tmp_s, rc->cx_fp, rc->cy_fp, rc->sin_a, rc->cos_a, rc->scale_1024);
    fill_screen_poly(rc->fb, rc->fb_bounds, rc->is_8bit, tmp_s, 0, 0, rc->hour_l);
    stroke_screen_poly(rc->fb, rc->fb_bounds, rc->is_8bit, tmp_s, 16, rc->crease);
  }
  if (cap_r && cap_r->n >= 3) {
    xform_poly_to_screen(cap_r, tmp_s, rc->cx_fp, rc->cy_fp, rc->sin_a, rc->cos_a, rc->scale_1024);
    fill_screen_poly(rc->fb, rc->fb_bounds, rc->is_8bit, tmp_s, 0, 0, rc->hour_r);
    stroke_screen_poly(rc->fb, rc->fb_bounds, rc->is_8bit, tmp_s, 16, rc->crease);
  }
}

static void render_flap_screen(const LayerCtx *rc, const PolyFP *poly_s,
                               const PolyFP *cap_l, const PolyFP *cap_r,
                               GColor8 fill_color, int32_t stroke_w_fp,
                               bool draw_shadow) {
  if (poly_s->n < 3) return;
  if (draw_shadow && (rc->sh_dx != 0 || rc->sh_dy != 0)) {
    draw_flap_shadow_clipped(rc->fb, rc->fb_bounds, rc->is_8bit, poly_s, rc->base_s,
                             rc->sh_dx, rc->sh_dy);
  }
  fill_screen_poly(rc->fb, rc->fb_bounds, rc->is_8bit, poly_s, 0, 0, fill_color);
  if ((cap_l && cap_l->n >= 3) || (cap_r && cap_r->n >= 3)) {
    PolyFP cap_tmp;
    draw_layer_caps(rc, cap_l, cap_r, &cap_tmp);
  }
  stroke_screen_poly(rc->fb, rc->fb_bounds, rc->is_8bit, poly_s, stroke_w_fp, rc->crease);
}

static void format_date_text(const struct tm *t, uint8_t mode, char *buf, size_t cap,
                             int32_t *out_half_h, int32_t *out_stroke_w, int32_t *out_clear_x) {
  static const char *const k_dow[7] = { "SUN", "MON", "TUE", "WED", "THU", "FRI", "SAT" };
  static const char *const k_mon[12] = {
    "JAN", "FEB", "MAR", "APR", "MAY", "JUN", "JUL", "AUG", "SEP", "OCT", "NOV", "DEC"
  };
  const char *dow = k_dow[clamp_i32(t->tm_wday, 0, 6)];
  const char *mon = k_mon[clamp_i32(t->tm_mon, 0, 11)];
  int m = t->tm_mon + 1;
  int d = t->tm_mday;
  *out_half_h = 6;
  *out_stroke_w = 18;
  *out_clear_x = 28 * FP_ONE;

  switch (mode) {
    case DATE_DISPLAY_DAY:
      snprintf(buf, cap, "%d", d);
      *out_half_h = 7; *out_stroke_w = 24; *out_clear_x = 18 * FP_ONE;
      break;
    case DATE_DISPLAY_DOW_DAY:
    case DATE_DISPLAY_MON_DAY:
      snprintf(buf, cap, "%s %d", (mode == DATE_DISPLAY_DOW_DAY) ? dow : mon, d);
      *out_half_h = 5; *out_stroke_w = 18; *out_clear_x = 30 * FP_ONE;
      break;
    case DATE_DISPLAY_MD:
      snprintf(buf, cap, "%d/%d", m, d);
      break;
    case DATE_DISPLAY_DM:
      snprintf(buf, cap, "%d/%d", d, m);
      break;
    case DATE_DISPLAY_FULL:
      snprintf(buf, cap, "%s %s %d", dow, mon, d);
      *out_half_h = 5; *out_stroke_w = 16; *out_clear_x = 42 * FP_ONE;
      break;
    case DATE_DISPLAY_DOW:
      snprintf(buf, cap, "%s", dow);
      *out_clear_x = 22 * FP_ONE;
      break;
    case DATE_DISPLAY_MON:
      snprintf(buf, cap, "%s", mon);
      *out_clear_x = 22 * FP_ONE;
      break;
    default:
      buf[0] = '\0';
      break;
  }
}

typedef struct {
  bool active;
  int tick_idx; // 6 (bottom) or 0 (top)
  int32_t cy, half_h, stroke_w, clear_x;
  char buf[16];
} RimLabel;

static void origami_render_rim_labels_setup(const struct tm *t, const FramePose *pose,
                                            const PolyFP *base_s,
                                            int32_t cx_fp, int32_t cy_fp, int32_t cy_px,
                                            bool show_tab, RimLabel *out_time, RimLabel *out_date) {
  *out_time = (RimLabel){ 0 };
  *out_date = (RimLabel){ 0 };

  if (g_settings.center_display != CENTER_DISPLAY_NONE) {
    int h = t->tm_hour;
    if (g_settings.time_mode == TIME_MODE_12H) {
      h = h % 12;
      if (h == 0) h = 12;
    }
    out_time->active = true;
    if (g_settings.center_display == CENTER_DISPLAY_HOUR) {
      snprintf(out_time->buf, sizeof(out_time->buf), "%d", h);
      out_time->half_h = 7;
      out_time->stroke_w = 24;
      out_time->clear_x = 18 * FP_ONE;
    } else {
      snprintf(out_time->buf, sizeof(out_time->buf), "%d:%02d", h, t->tm_min);
      out_time->half_h = 6;
      out_time->stroke_w = 20;
      out_time->clear_x = 28 * FP_ONE;
    }
  }

  if (g_settings.date_display != DATE_DISPLAY_NONE) {
    out_date->active = true;
    format_date_text(t, g_settings.date_display, out_date->buf, sizeof(out_date->buf),
                     &out_date->half_h, &out_date->stroke_w, &out_date->clear_x);
    if (!out_date->buf[0]) out_date->active = false;
  }

  if (!out_time->active && !out_date->active) return;

  // Score 6 o'clock (preferred) vs 12 o'clock against minute tab and paper/shadow.
  int32_t score_bot = 0, score_top = 1;
  bool tab_blocks_bot = false, tab_blocks_top = false;
  if (show_tab) {
    int32_t ma = norm_angle(pose->tab_angle);
    int32_t d_top = ma;
    if (d_top > TRIG_MAX_ANGLE / 2) d_top = TRIG_MAX_ANGLE - d_top;
    int32_t d_bot = abs(ma - TRIG_MAX_ANGLE / 2);
    const int32_t tab_pad = TRIG_MAX_ANGLE / 15; // +/-24 deg (~4 min)
    tab_blocks_bot = (d_bot < tab_pad);
    tab_blocks_top = (d_top < tab_pad);
    if (tab_blocks_bot) score_bot += 1000;
    if (tab_blocks_top) score_top += 1000;
  }
  const int32_t x_pad = 24 * FP_ONE;
  const int32_t y_hit = 100 * FP_ONE;
  // Only move readouts when the paper itself (not its floating cast shadow) enters the band.
  for (int i = 0; i < base_s->n; i++) {
    int32_t vx = base_s->v[i].x - cx_fp;
    int32_t vy = base_s->v[i].y - cy_fp;
    if (vx > -x_pad && vx < x_pad) {
      if (vy > y_hit)  score_bot += 100;
      if (vy < -y_hit) score_top += 100;
    }
  }
  bool flip_top = (score_top < score_bot);

  if (out_time->active && out_date->active && (tab_blocks_bot || tab_blocks_top)) {
    // Minute tab is crossing 6 or 12 o'clock: stack both labels cleanly at the opposite pole
    // (time outermost at r=118, date tucked at r=103) so neither ever collides with the tab.
    bool stack_top = tab_blocks_bot;
    int32_t dir = stack_top ? -1 : 1;
    out_time->tick_idx = stack_top ? 0 : 6;
    out_date->tick_idx = out_time->tick_idx;
    out_time->cy = cy_px + dir * 118;
    out_date->cy = cy_px + dir * 103;
    out_time->half_h = 5;
    out_time->stroke_w = 18;
    out_date->half_h = 4;
    out_date->stroke_w = 16;
  } else {
    if (out_time->active) {
      out_time->tick_idx = flip_top ? 0 : 6;
      out_time->cy = flip_top ? (cy_px - 112) : (cy_px + 112);
    }
    if (out_date->active) {
      bool date_top = out_time->active ? !flip_top : flip_top;
      out_date->tick_idx = date_top ? 0 : 6;
      out_date->cy = date_top ? (cy_px - 112) : (cy_px + 112);
    }
  }
}

static bool rim_label_covers_dot(const RimLabel *lbl, int32_t dx, int32_t dy) {
  if (!lbl->active) return false;
  int32_t side = (lbl->tick_idx == 0) ? -1 : 1;
  return (dx > -lbl->clear_x && dx < lbl->clear_x && dy * side > 100 * FP_ONE);
}

static void draw_rim_label(GBitmap *fb, GRect fb_bounds, bool is_8bit, int32_t cx_px,
                           const RimLabel *lbl, int active_hour_idx, const SolarVisuals *sv) {
  if (!lbl->active) return;
  GColor8 ink = (lbl->tick_idx == active_hour_idx) ? sv->accent : sv->ui_ink;
  fb_draw_vector_text(fb, fb_bounds, is_8bit, lbl->buf, cx_px, lbl->cy,
                      lbl->half_h, lbl->stroke_w, ink);
}

void origami_render_frame(GContext *ctx, GRect bounds, const struct tm *t,
                          const OrigamiAnimState *anim) {
  SolarVisuals sv;
  compute_solar_lighting(t, &sv);

  graphics_context_set_fill_color(ctx, sv.bg);
  graphics_fill_rect(ctx, bounds, 0, GCornerNone);

  GBitmap *fb = graphics_capture_frame_buffer(ctx);
  if (!fb) return;

  GRect fb_bounds = gbitmap_get_bounds(fb);
#if defined(PBL_COLOR)
  const bool is_8bit = true;
#else
  const bool is_8bit = false;
#endif

  const int32_t cx_px = bounds.size.w / 2;
  const int32_t cy_px = bounds.size.h / 2;
  // Place origin on a pixel center (+0.5 px) so cardinal spines (00/03/06/09) land
  // squarely on one pixel instead of straddling two pixels and blending gray/white.
  const int32_t cx_fp = (cx_px << FP_SHIFT) + (FP_ONE / 2);
  const int32_t cy_fp = (cy_px << FP_SHIFT) + (FP_ONE / 2);

  FramePose pose;
  eval_frame_pose(t, anim, &pose);
  int32_t sin_a = sin_lookup(pose.hour_angle);
  int32_t cos_a = cos_lookup(pose.hour_angle);

  const bool use_solar = (g_settings.solar_lighting_mode != SOLAR_LIGHT_OFF);
  int64_t local_sun_x = (int64_t)sv.sun_x * cos_a + (int64_t)sv.sun_y * sin_a;
  bool lit_right = use_solar && (local_sun_x > 0);
  int32_t flap_sh_dx, flap_sh_dy;
  if (use_solar) {
    flap_sh_dx = ((sv.sh_dx * pose.flap_sh_scale) >> 10) / 5;
    flap_sh_dy = ((sv.sh_dy * pose.flap_sh_scale) >> 10) / 5;
    clamp_vec_fp(flap_sh_dx, flap_sh_dy, 2 * FP_ONE, &flap_sh_dx, &flap_sh_dy);
  } else {
    flap_sh_dx = (1 * FP_ONE * pose.flap_sh_scale) >> 10;
    flap_sh_dy = (2 * FP_ONE * pose.flap_sh_scale) >> 10;
  }

  // Compute local fold geometry (sheet + two-sided vermilion nose folded together);
  // keep `base_s`, `wing_r_s`, and `wing_l_s` transformed once for shadows + fills.
  FoldLayer base, wing_r, wing_l;
  PolyFP tail_base;
  int32_t spine_bot_y;
  compute_fold_layers(pose.fold_t, &base, &wing_r, &wing_l, &tail_base, &spine_bot_y);

  PolyFP base_s, wing_r_s, wing_l_s, tmp_s;
  xform_poly_to_screen(&base.poly, &base_s, cx_fp, cy_fp, sin_a, cos_a, pose.scale_1024);

  // Precompute minute-tab visibility & 6/12 o'clock readouts before painting the dial layer.
  const bool show_tab = g_settings.show_minute_tab && !pose.hide_tab;
  RimLabel lbl_time, lbl_date;
  origami_render_rim_labels_setup(t, &pose, &base_s, cx_fp, cy_fp, cy_px,
                                  show_tab, &lbl_time, &lbl_date);

  // 1. Dial markings painted flat onto the mat (underneath floating shadows & paper):
  //    rim anchor ticks, optional 60 minute dots, and optional time/date readouts.
  if (g_settings.rim_ticks_style != RIM_TICKS_NONE) {
    if (g_settings.rim_ticks_style == RIM_TICKS_MARKED) {
      static bool s_dots_init = false;
      static int16_t s_dot_cx = 0, s_dot_cy = 0;
      static int16_t s_dot_x[48], s_dot_y[48];
      if (!s_dots_init || s_dot_cx != cx_px || s_dot_cy != cy_px) {
        int di = 0;
        for (int m = 0; m < 60; m++) {
          if (m % 5 == 0) continue;
          int32_t dx, dy;
          polar_fp(cx_fp, cy_fp, (m * TRIG_MAX_ANGLE) / 60, 121 * FP_ONE, &dx, &dy);
          s_dot_x[di] = (int16_t)dx;
          s_dot_y[di] = (int16_t)dy;
          di++;
        }
        s_dot_cx = (int16_t)cx_px;
        s_dot_cy = (int16_t)cy_px;
        s_dots_init = true;
      }
      for (int di = 0; di < 48; di++) {
        int32_t dx = s_dot_x[di] - cx_fp;
        int32_t dy = s_dot_y[di] - cy_fp;
        if (rim_label_covers_dot(&lbl_time, dx, dy) || rim_label_covers_dot(&lbl_date, dx, dy)) {
          continue;
        }
        fb_fill_circle_aa(fb, fb_bounds, is_8bit, s_dot_x[di], s_dot_y[di], 18, sv.dot_ink);
      }
    }
    for (int i = 0; i < 12; i++) {
      if ((lbl_time.active && i == lbl_time.tick_idx) ||
          (lbl_date.active && i == lbl_date.tick_idx)) {
        continue;
      }
      bool is_cardinal = (i % 3 == 0);
      bool is_hour = (i == pose.active_hour_idx);
      int32_t x0, y0, x1, y1;
      polar_fp(cx_fp, cy_fp, i * ORIGAMI_STEP_ANGLE, (is_cardinal ? 116 : 119) * FP_ONE, &x0, &y0);
      polar_fp(cx_fp, cy_fp, i * ORIGAMI_STEP_ANGLE, 126 * FP_ONE, &x1, &y1);
      fb_draw_line_aa(fb, fb_bounds, is_8bit, x0, y0, x1, y1,
                      is_hour ? 46 : (is_cardinal ? 32 : 20),
                      is_hour ? sv.accent : sv.ui_ink);
    }
  }
  draw_rim_label(fb, fb_bounds, is_8bit, cx_px, &lbl_time, pose.active_hour_idx, &sv);
  draw_rim_label(fb, fb_bounds, is_8bit, cx_px, &lbl_date, pose.active_hour_idx, &sv);

  // 2. Floating paper cast shadow (`base` defines exact outer silhouette across :00..:59).
  //    Uses sv.shadow on untouched mat and darkens painted ticks/numbers in place.
  if (!gcolor_equal(sv.shadow, sv.bg) && (sv.sh_dx != 0 || sv.sh_dy != 0)) {
    fill_screen_shadow(fb, fb_bounds, is_8bit, &base_s, sv.sh_dx, sv.sh_dy, sv.bg, sv.shadow);
  }

  LayerCtx rc = {
    .fb = fb, .fb_bounds = fb_bounds, .is_8bit = is_8bit,
    .cx_fp = cx_fp, .cy_fp = cy_fp, .sin_a = sin_a, .cos_a = cos_a,
    .scale_1024 = pose.scale_1024, .sh_dx = flap_sh_dx, .sh_dy = flap_sh_dy,
    .base_s = &base_s, .crease = sv.crease,
    .hour_l = lit_right ? sv.hour_sh : sv.hour_lt,
    .hour_r = lit_right ? sv.hour_lt : sv.hour_sh,
  };

  // 3. Base front sheet + solar-oriented spine bevel + unfolded red tip portion
  fill_screen_poly(fb, fb_bounds, is_8bit, &base_s, 0, 0, sv.front_lt);
  {
    PtFP spine_top = { 0, -ENV_D_FP };
    PtFP shade_n = { lit_right ? -FP_ONE : FP_ONE, 0 };
    PolyFP base_shaded;
    fold_poly(&base.poly, spine_top, shade_n, &base_shaded, NULL);
    xform_poly_to_screen(&base_shaded, &tmp_s, cx_fp, cy_fp, sin_a, cos_a, pose.scale_1024);
    fill_screen_poly(fb, fb_bounds, is_8bit, &tmp_s, 0, 0, sv.front_sh);

    PtFP st = xform_pt(spine_top, cx_fp, cy_fp, sin_a, cos_a, pose.scale_1024);
    PtFP sb = xform_pt((PtFP){ 0, spine_bot_y }, cx_fp, cy_fp, sin_a, cos_a, pose.scale_1024);
    fb_draw_line_aa(fb, fb_bounds, is_8bit, st.x, st.y, sb.x, sb.y, 16, sv.crease);
  }
  draw_layer_caps(&rc, &base.cap_l, &base.cap_r, &tmp_s);
  stroke_screen_poly(fb, fb_bounds, is_8bit, &base_s, 22, sv.crease);

  // Transform both wings once, then cast their self-shadows onto `base` under the flaps
  // so `wing_l` never paints a thick dark shadow band over `wing_r` along the center spine.
  xform_poly_to_screen(&wing_r.poly, &wing_r_s, cx_fp, cy_fp, sin_a, cos_a, pose.scale_1024);
  xform_poly_to_screen(&wing_l.poly, &wing_l_s, cx_fp, cy_fp, sin_a, cos_a, pose.scale_1024);
  if (rc.sh_dx != 0 || rc.sh_dy != 0) {
    draw_flap_shadow_clipped(fb, fb_bounds, is_8bit, &wing_r_s, &base_s, rc.sh_dx, rc.sh_dy);
    draw_flap_shadow_clipped(fb, fb_bounds, is_8bit, &wing_l_s, &base_s, rc.sh_dx, rc.sh_dy);
  }

  // 4. Stage 1 right wing flap & Stage 2 left wing flap (each carrying its folded red tip)
  render_flap_screen(&rc, &wing_r_s, NULL, &wing_r.cap_r, lit_right ? sv.back_lt : sv.back_sh, 22, false);
  render_flap_screen(&rc, &wing_l_s, &wing_l.cap_l, NULL, lit_right ? sv.back_sh : sv.back_lt, 22, false);

  // 5. Stage 3 bottom tail packet (lands flush on ENV_WING_Y_FP at :59)
  xform_poly_to_screen(&tail_base, &tmp_s, cx_fp, cy_fp, sin_a, cos_a, pose.scale_1024);
  render_flap_screen(&rc, &tmp_s, NULL, NULL, sv.back_sh, 24, true);

  // 6. Floating Minute Tab + its cast shadow (drawn over the painted dial ticks/numbers)
  if (show_tab) {
    int32_t ma = norm_angle(pose.tab_angle);
    int32_t m_sin = sin_lookup(ma);
    int32_t m_cos = cos_lookup(ma);
    int32_t tab_tx = cx_fp + ((108 * FP_ONE * m_sin) >> 16);
    int32_t tab_ty = cy_fp - ((108 * FP_ONE * m_cos) >> 16);
    int32_t tab_mx = cx_fp + ((116 * FP_ONE * m_sin) >> 16);
    int32_t tab_my = cy_fp - ((116 * FP_ONE * m_cos) >> 16);
    int32_t tab_blx, tab_bly, tab_brx, tab_bry;
    polar_fp(cx_fp, cy_fp, ma - (TRIG_MAX_ANGLE / 115), 118 * FP_ONE, &tab_blx, &tab_bly);
    polar_fp(cx_fp, cy_fp, ma + (TRIG_MAX_ANGLE / 115), 118 * FP_ONE, &tab_brx, &tab_bry);
    int64_t tab_sun_x = (int64_t)sv.sun_x * m_cos + (int64_t)sv.sun_y * m_sin;
    bool tab_lit_right = use_solar && (tab_sun_x > 0);

    if (!gcolor_equal(sv.shadow, sv.bg)) {
      int32_t tsh_x = use_solar ? (sv.sh_dx / 4) : (1 * FP_ONE);
      int32_t tsh_y = use_solar ? (sv.sh_dy / 4) : (2 * FP_ONE);
      clamp_vec_fp(tsh_x, tsh_y, 4 * FP_ONE, &tsh_x, &tsh_y);
      if (tsh_x != 0 || tsh_y != 0) {
        int32_t slxs[3] = { tab_tx + tsh_x, tab_blx + tsh_x, tab_mx + tsh_x };
        int32_t slys[3] = { tab_ty + tsh_y, tab_bly + tsh_y, tab_my + tsh_y };
        int32_t srxs[3] = { tab_tx + tsh_x, tab_mx + tsh_x, tab_brx + tsh_x };
        int32_t srys[3] = { tab_ty + tsh_y, tab_my + tsh_y, tab_bry + tsh_y };
        cast_shadow_poly_opt_soft(fb, fb_bounds, is_8bit, slxs, slys, 3,
                                  tsh_x, tsh_y, 4, 8, 16, sv.bg, sv.shadow);
        cast_shadow_poly_opt_soft(fb, fb_bounds, is_8bit, srxs, srys, 3,
                                  tsh_x, tsh_y, 4, 8, 16, sv.bg, sv.shadow);
      }
    }

    int32_t lxs[3] = { tab_tx, tab_blx, tab_mx }, lys[3] = { tab_ty, tab_bly, tab_my };
    int32_t rxs[3] = { tab_tx, tab_mx, tab_brx }, rys[3] = { tab_ty, tab_my, tab_bry };
    fb_fill_convex_poly_aa(fb, fb_bounds, is_8bit, lxs, lys, 3, tab_lit_right ? sv.tab_dark : sv.back_lt);
    fb_fill_convex_poly_aa(fb, fb_bounds, is_8bit, rxs, rys, 3, tab_lit_right ? sv.back_lt : sv.tab_dark);
    fb_draw_line_aa(fb, fb_bounds, is_8bit, tab_tx, tab_ty, tab_blx, tab_bly, 16, sv.ui_ink);
    fb_draw_line_aa(fb, fb_bounds, is_8bit, tab_tx, tab_ty, tab_brx, tab_bry, 16, sv.ui_ink);
    fb_draw_line_aa(fb, fb_bounds, is_8bit, tab_blx, tab_bly, tab_mx, tab_my, 16, sv.ui_ink);
    fb_draw_line_aa(fb, fb_bounds, is_8bit, tab_brx, tab_bry, tab_mx, tab_my, 16, sv.ui_ink);
  }

  graphics_release_frame_buffer(ctx, fb);
}
