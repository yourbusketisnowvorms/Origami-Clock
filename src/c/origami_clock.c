#include <pebble.h>
#include "app_state.h"
#include "settings.h"
#include "origami_render.h"

static Window *s_main_window;
static Layer *s_canvas_layer;
static struct tm s_current_time;
static int s_last_hour_idx = -1;
static int s_last_min = -1;

static OrigamiAnimState s_anim;
static Animation *s_cur_anim = NULL;

#define HOUR_ANIM_DURATION_MS   850
#define MINUTE_ANIM_DURATION_MS 260
#define STAGE_ANIM_DURATION_MS  480

static void anim_update_proc(Animation *animation, const AnimationProgress progress) {
  (void)animation;
  s_anim.anim_progress = (int)((progress * 1024) / ANIMATION_NORMALIZED_MAX);
  if (s_canvas_layer) {
    layer_mark_dirty(s_canvas_layer);
  }
}

static void anim_stopped_proc(Animation *animation, bool finished, void *context) {
  (void)animation;
  (void)finished;
  (void)context;
  s_anim.anim_active = 0;
  s_anim.type = ORIGAMI_ANIM_NONE;
  s_anim.anim_progress = 0;
  s_cur_anim = NULL;
  if (finished && s_canvas_layer) {
    layer_mark_dirty(s_canvas_layer);
  }
}

static const AnimationImplementation s_anim_impl = {
  .update = anim_update_proc,
};

static void schedule_anim(OrigamiAnimType type, uint32_t duration_ms,
                          int prev_h, int next_h, int prev_m, int next_m) {
  if (s_cur_anim) {
    animation_unschedule(s_cur_anim);
    s_cur_anim = NULL;
  }
  s_anim.anim_active = 1;
  s_anim.type = type;
  s_anim.anim_progress = 0;
  s_anim.anim_prev_hour_idx = prev_h % 12;
  s_anim.anim_next_hour_idx = next_h % 12;
  s_anim.anim_prev_min = prev_m;
  s_anim.anim_next_min = next_m;

  s_cur_anim = animation_create();
  animation_set_duration(s_cur_anim, duration_ms);
  animation_set_curve(s_cur_anim, AnimationCurveLinear);
  animation_set_implementation(s_cur_anim, &s_anim_impl);
  animation_set_handlers(s_cur_anim, (AnimationHandlers){
    .stopped = anim_stopped_proc,
  }, NULL);
  animation_schedule(s_cur_anim);
}

void app_trigger_hour_anim(int prev_hour_idx, int next_hour_idx) {
  schedule_anim(ORIGAMI_ANIM_HOUR_UNFOLD, HOUR_ANIM_DURATION_MS,
                prev_hour_idx, next_hour_idx, 59, 0);
}

void app_on_settings_saved(void) {
  if (s_canvas_layer) {
    layer_mark_dirty(s_canvas_layer);
  }
}

static void canvas_update_proc(Layer *layer, GContext *ctx) {
  GRect bounds = layer_get_bounds(layer);
  origami_render_frame(ctx, bounds, &s_current_time, &s_anim);
}

static void tick_handler(struct tm *tick_time, TimeUnits units_changed) {
  int prev_hour = s_last_hour_idx;
  int next_hour = tick_time->tm_hour % 12;
  int prev_min = s_last_min;
  int next_min = tick_time->tm_min;
  s_current_time = *tick_time;
  s_last_hour_idx = next_hour;
  s_last_min = next_min;

  bool quiet = quiet_time_is_active();
  if (!quiet &&
      g_settings.hour_anim_enabled &&
      (units_changed & HOUR_UNIT) &&
      prev_hour >= 0 &&
      prev_hour != next_hour) {
    app_trigger_hour_anim(prev_hour, next_hour);
    return;
  }

  if (!quiet && prev_min >= 0 && prev_min != next_min) {
    if (g_settings.stage_snap_anim_enabled && (next_min == 20 || next_min == 40)) {
      schedule_anim(ORIGAMI_ANIM_STAGE_SNAP, STAGE_ANIM_DURATION_MS,
                    next_hour, next_hour, prev_min, next_min);
      return;
    }
    if (g_settings.minute_fold_anim_enabled) {
      schedule_anim(ORIGAMI_ANIM_MINUTE_FOLD, MINUTE_ANIM_DURATION_MS,
                    next_hour, next_hour, prev_min, next_min);
      return;
    }
  }

  if (s_canvas_layer) {
    layer_mark_dirty(s_canvas_layer);
  }
}

static void main_window_load(Window *window) {
  Layer *root = window_get_root_layer(window);
  s_canvas_layer = layer_create(layer_get_bounds(root));
  layer_set_update_proc(s_canvas_layer, canvas_update_proc);
  layer_add_child(root, s_canvas_layer);
}

static void main_window_unload(Window *window) {
  (void)window;
  if (s_cur_anim) {
    animation_unschedule(s_cur_anim);
    s_cur_anim = NULL;
  }
  layer_destroy(s_canvas_layer);
  s_canvas_layer = NULL;
}

static void init(void) {
  load_settings();
  time_t now = time(NULL);
  struct tm *tm_now = localtime(&now);
  if (tm_now) {
    s_current_time = *tm_now;
    s_last_hour_idx = tm_now->tm_hour % 12;
    s_last_min = tm_now->tm_min;
  }

  s_main_window = window_create();
  window_set_window_handlers(s_main_window, (WindowHandlers){
    .load = main_window_load,
    .unload = main_window_unload,
  });
  window_stack_push(s_main_window, false);

  app_message_register_inbox_received(inbox_received_handler);
  app_message_open(512, 0);
  tick_timer_service_subscribe(MINUTE_UNIT, tick_handler);
}

static void deinit(void) {
  tick_timer_service_unsubscribe();
  if (s_cur_anim) {
    animation_unschedule(s_cur_anim);
    s_cur_anim = NULL;
  }
  window_destroy(s_main_window);
}

int main(void) {
  init();
  app_event_loop();
  deinit();
}
