#pragma once

#include <pebble.h>
#include "app_state.h"

typedef enum {
  ORIGAMI_ANIM_NONE        = 0,
  ORIGAMI_ANIM_HOUR_UNFOLD = 1, // :59 -> :00 full unfold & 30 deg rotation
  ORIGAMI_ANIM_MINUTE_FOLD = 2, // m-1 -> m smooth crease & rim-tab slide
  ORIGAMI_ANIM_STAGE_SNAP  = 3, // :20 / :40 wing lock-in press & spring bounce
} OrigamiAnimType;

typedef struct {
  int anim_active;        // 0 = steady, 1 = animating
  OrigamiAnimType type;
  int anim_progress;      // 0..1024
  int anim_prev_hour_idx; // 0..11
  int anim_next_hour_idx; // 0..11
  int anim_prev_min;      // 0..59
  int anim_next_min;      // 0..59
} OrigamiAnimState;

void origami_render_frame(GContext *ctx, GRect bounds, const struct tm *t,
                          const OrigamiAnimState *anim);
