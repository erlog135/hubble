#include "kino_unfold.h"

#if !defined(PBL_PLATFORM_APLITE)

#include <stdlib.h>

struct KinoUnfold {
  GDrawCommandImage *original_image;
  GDrawCommandImage *animating_image;
  GPoint origin;
  Layer *layer;
  Animation *animation;
  AnimationImplementation anim_impl;

  uint32_t progress;
  KinoUnfoldDirection direction;

  int num_groups;
  int32_t base_angle;

  bool start_as_dot;
  int16_t dot_radius;

  uint32_t total_duration_ms;
  uint32_t point_duration_ms;
  uint32_t group_delay_ms;
  float overshoot_amount;
};

static void recalculate_total_duration(KinoUnfold *unfold) {
  if (!unfold) return;
  unfold->total_duration_ms = unfold->point_duration_ms + (unfold->num_groups > 1 ? (unfold->num_groups - 1) * unfold->group_delay_ms : 0);
  if (unfold->animation) {
    animation_set_duration(unfold->animation, unfold->total_duration_ms);
  }
}

static GPoint interpolate_point(GPoint origin, GPoint target, int32_t progress) {
  int32_t dx = target.x - origin.x;
  int32_t dy = target.y - origin.y;
  return GPoint(
    origin.x + (dx * progress) / (int32_t)ANIMATION_NORMALIZED_MAX,
    origin.y + (dy * progress) / (int32_t)ANIMATION_NORMALIZED_MAX
  );
}

static void update_interpolated_image(KinoUnfold *unfold) {
  if (!unfold || !unfold->original_image || !unfold->animating_image) return;

  GDrawCommandList *orig_list = gdraw_command_image_get_command_list(unfold->original_image);
  GDrawCommandList *anim_list = gdraw_command_image_get_command_list(unfold->animating_image);
  if (!orig_list || !anim_list) return;

  uint32_t current_time = ((uint64_t)unfold->progress * unfold->total_duration_ms) / ANIMATION_NORMALIZED_MAX;
  uint32_t count = gdraw_command_list_get_num_commands(orig_list);

  for (uint32_t i = 0; i < count; i++) {
    GDrawCommand *orig_cmd = gdraw_command_list_get_command(orig_list, i);
    GDrawCommand *anim_cmd = gdraw_command_list_get_command(anim_list, i);
    if (!orig_cmd || !anim_cmd) continue;

    GDrawCommandType type = gdraw_command_get_type(orig_cmd);

    // --- Dot Radius Timeline ---
    if (unfold->start_as_dot) {
      uint32_t stroke_duration = unfold->total_duration_ms / 4;
      int32_t stroke_prog = 0;

      if (stroke_duration > 0) {
        if (unfold->direction == KinoUnfoldDirectionUnfold) {
          if (current_time >= stroke_duration) stroke_prog = ANIMATION_NORMALIZED_MAX;
          else {
            float t = (float)current_time / (float)stroke_duration;
            float eased_t = (t < 0.5f) ? (2.0f * t * t) : (-1.0f + (4.0f - 2.0f * t) * t);
            stroke_prog = (int32_t)(eased_t * ANIMATION_NORMALIZED_MAX);
          }
        } else {
          // Fold animates stroke back to a dot during the very last 25%
          uint32_t fold_stroke_start = unfold->total_duration_ms - stroke_duration;
          if (current_time <= fold_stroke_start) stroke_prog = ANIMATION_NORMALIZED_MAX;
          else {
            float t = (float)(current_time - fold_stroke_start) / (float)stroke_duration;
            float eased_t = (t < 0.5f) ? (2.0f * t * t) : (-1.0f + (4.0f - 2.0f * t) * t);
            stroke_prog = ANIMATION_NORMALIZED_MAX - (int32_t)(eased_t * ANIMATION_NORMALIZED_MAX);
          }
        }
      }

      uint16_t orig_stroke = gdraw_command_get_stroke_width(orig_cmd);
      int32_t start_stroke = unfold->dot_radius * 2;
      int32_t new_stroke = start_stroke + ((orig_stroke - start_stroke) * stroke_prog) / (int32_t)ANIMATION_NORMALIZED_MAX;
      gdraw_command_set_stroke_width(anim_cmd, new_stroke > 0 ? new_stroke : 0);
    }

    uint16_t num_points = (type == GDrawCommandTypeCircle) ? 1 : gdraw_command_get_num_points(orig_cmd);
    bool is_precise = (type == GDrawCommandTypePrecisePath);

    for (uint16_t p = 0; p < num_points; p++) {
      GPoint orig_pt = gdraw_command_get_point(orig_cmd, p);

      int32_t origin_x = unfold->origin.x;
      int32_t origin_y = unfold->origin.y;
      if (is_precise) { origin_x *= 8; origin_y *= 8; }

      int32_t dx = orig_pt.x - origin_x;
      int32_t dy = orig_pt.y - origin_y;
      int32_t angle = atan2_lookup(dy, dx);

      int32_t rel_angle = (angle - unfold->base_angle + TRIG_MAX_ANGLE) % TRIG_MAX_ANGLE;
      int32_t group = (rel_angle * unfold->num_groups) / TRIG_MAX_ANGLE;
      if (group >= unfold->num_groups) group = unfold->num_groups - 1;

      // Reverse the staggering order if we are folding
      int32_t group_idx = (unfold->direction == KinoUnfoldDirectionFold) ? (unfold->num_groups - 1 - group) : group;

      uint32_t start_time = group_idx * unfold->group_delay_ms;
      uint32_t end_time = start_time + unfold->point_duration_ms;

      int32_t local_prog = 0;
      if (current_time >= start_time) {
        if (current_time >= end_time) local_prog = ANIMATION_NORMALIZED_MAX;
        else local_prog = ((current_time - start_time) * ANIMATION_NORMALIZED_MAX) / unfold->point_duration_ms;
      }

      int32_t eased_prog = local_prog;
      if (local_prog > 0 && local_prog < ANIMATION_NORMALIZED_MAX) {
        float t = (float)local_prog / (float)ANIMATION_NORMALIZED_MAX;

        if (unfold->direction == KinoUnfoldDirectionUnfold) {
          if (unfold->overshoot_amount > 0.0f) { // Back-Out
            float pr = t - 1.0f;
            float s = unfold->overshoot_amount;
            float eased_t = pr * pr * ((s + 1.0f) * pr + s) + 1.0f;
            eased_prog = (int32_t)(eased_t * ANIMATION_NORMALIZED_MAX);
          } else {
            // Standard Ease-Out (quadratic): fast start, slow end
            eased_prog = (int32_t)((t * (2.0f - t)) * ANIMATION_NORMALIZED_MAX);
          }
        } else {
          // Fold: each point accelerates INTO the origin (ease-in).
          float inv = 1.0f - t;
          int32_t geom_direct = (int32_t)(inv * inv * (float)ANIMATION_NORMALIZED_MAX);
          GPoint orig_scale = is_precise ? GPoint(origin_x, origin_y) : unfold->origin;
          GPoint new_pt = interpolate_point(orig_scale, orig_pt, geom_direct);
          gdraw_command_set_point(anim_cmd, p, new_pt);
          if (type == GDrawCommandTypeCircle && p == 0) {
            int32_t orig_radius = gdraw_command_get_radius(orig_cmd);
            int32_t new_radius = (orig_radius * geom_direct) / (int32_t)ANIMATION_NORMALIZED_MAX;
            gdraw_command_set_radius(anim_cmd, (new_radius > 0) ? (uint16_t)new_radius : 0);
          }
          continue;
        }
      }

      int32_t geom_prog = (unfold->direction == KinoUnfoldDirectionFold) ?
                          (ANIMATION_NORMALIZED_MAX - eased_prog) : eased_prog;

      GPoint orig_scale = is_precise ? GPoint(origin_x, origin_y) : unfold->origin;
      GPoint new_pt = interpolate_point(orig_scale, orig_pt, geom_prog);
      gdraw_command_set_point(anim_cmd, p, new_pt);

      if (type == GDrawCommandTypeCircle && p == 0) {
        int32_t orig_radius = gdraw_command_get_radius(orig_cmd);
        int32_t new_radius = (orig_radius * geom_prog) / (int32_t)ANIMATION_NORMALIZED_MAX;
        gdraw_command_set_radius(anim_cmd, (new_radius > 0) ? (uint16_t)new_radius : 0);
      }
    }
  }
}

static void anim_update(Animation *animation, const AnimationProgress progress) {
  KinoUnfold *unfold = (KinoUnfold *)animation_get_context(animation);
  unfold->progress = progress;
  update_interpolated_image(unfold);
  if (unfold->layer) layer_mark_dirty(unfold->layer);
}

KinoUnfold* kino_unfold_create(GDrawCommandImage *image, GPoint origin, Layer *layer) {
  if (!image) return NULL;

  KinoUnfold *unfold = malloc(sizeof(KinoUnfold));
  memset(unfold, 0, sizeof(KinoUnfold));

  unfold->original_image = gdraw_command_image_clone(image);
  unfold->animating_image = gdraw_command_image_clone(image);

  unfold->origin = origin;
  unfold->layer = layer;
  unfold->progress = 0;
  unfold->direction = KinoUnfoldDirectionUnfold;

  unfold->num_groups = 5;
  unfold->base_angle = rand() % TRIG_MAX_ANGLE;
  unfold->start_as_dot = false;
  unfold->point_duration_ms = 450;
  unfold->group_delay_ms = 40;
  unfold->overshoot_amount = 0.0f;

  unfold->animation = animation_create();
  animation_set_handlers(unfold->animation, (AnimationHandlers){0}, unfold);

  unfold->anim_impl = (AnimationImplementation) { .update = anim_update };
  animation_set_implementation(unfold->animation, &unfold->anim_impl);
  animation_set_curve(unfold->animation, AnimationCurveLinear);

  recalculate_total_duration(unfold);
  update_interpolated_image(unfold);
  return unfold;
}

void kino_unfold_set_direction(KinoUnfold *unfold, KinoUnfoldDirection direction) {
  if (!unfold) return;
  unfold->direction = direction;
  unfold->progress = 0;

  if (unfold->animation) {
    animation_unschedule(unfold->animation);
    animation_destroy(unfold->animation);
  }
  unfold->animation = animation_create();
  animation_set_handlers(unfold->animation, (AnimationHandlers){0}, unfold);
  animation_set_implementation(unfold->animation, &unfold->anim_impl);
  animation_set_curve(unfold->animation, AnimationCurveLinear);
  animation_set_duration(unfold->animation, unfold->total_duration_ms);

  update_interpolated_image(unfold);
  if (unfold->layer) layer_mark_dirty(unfold->layer);
}

void kino_unfold_set_delay_groups(KinoUnfold *unfold, int num_groups, int32_t angle) {
  if (!unfold) return;
  unfold->num_groups = (num_groups > 0) ? num_groups : 1;
  unfold->base_angle = (angle == 0) ? (rand() % TRIG_MAX_ANGLE) : angle;
  recalculate_total_duration(unfold);
}

void kino_unfold_set_start_as_dot(KinoUnfold *unfold, int16_t dot_radius) {
  if (!unfold) return;
  unfold->start_as_dot = true;
  unfold->dot_radius = dot_radius;
}

void kino_unfold_set_timings(KinoUnfold *unfold, uint32_t point_duration_ms, uint32_t group_delay_ms) {
  if (!unfold) return;
  unfold->point_duration_ms = point_duration_ms;
  unfold->group_delay_ms = group_delay_ms;
  recalculate_total_duration(unfold);
}

void kino_unfold_set_overshoot(KinoUnfold *unfold, float overshoot_amount) {
  if (!unfold) return;
  unfold->overshoot_amount = overshoot_amount;
}

void kino_unfold_destroy(KinoUnfold *unfold) {
  if (!unfold) return;
  if (unfold->animation) {
    animation_unschedule(unfold->animation);
    animation_destroy(unfold->animation);
  }
  if (unfold->original_image) gdraw_command_image_destroy(unfold->original_image);
  if (unfold->animating_image) gdraw_command_image_destroy(unfold->animating_image);
  free(unfold);
}

Animation* kino_unfold_get_animation(KinoUnfold *unfold) {
  return unfold->animation;
}

void kino_unfold_draw(KinoUnfold *unfold, GContext *ctx, GPoint offset) {
  if (!unfold || !unfold->animating_image) return;
  gdraw_command_image_draw(ctx, unfold->animating_image, offset);
}

#endif
