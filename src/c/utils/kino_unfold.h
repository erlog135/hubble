#pragma once

#include <pebble.h>

#if !defined(PBL_PLATFORM_APLITE)

typedef struct KinoUnfold KinoUnfold;

typedef enum {
  KinoUnfoldDirectionUnfold,
  KinoUnfoldDirectionFold
} KinoUnfoldDirection;

KinoUnfold* kino_unfold_create(GDrawCommandImage *image, GPoint origin, Layer *layer);
void kino_unfold_destroy(KinoUnfold *unfold);
Animation* kino_unfold_get_animation(KinoUnfold *unfold);
void kino_unfold_draw(KinoUnfold *unfold, GContext *ctx, GPoint offset);

/**
 * Sets the direction of the animation (Unfold vs Fold).
 * If set to Fold, the easing switches to Ease-In, and staggering reverses.
 */
void kino_unfold_set_direction(KinoUnfold *unfold, KinoUnfoldDirection direction);

/**
 * Configure the timeline groups and base sweep angle.
 */
void kino_unfold_set_delay_groups(KinoUnfold *unfold, int num_groups, int32_t angle);

/**
 * Replicates kino_reel_unfold_set_start_as_dot().
 */
void kino_unfold_set_start_as_dot(KinoUnfold *unfold, int16_t dot_radius);

/**
 * Configure precise timing for the animation.
 */
void kino_unfold_set_timings(KinoUnfold *unfold, uint32_t point_duration_ms, uint32_t group_delay_ms);

/**
 * Apply a spring/overshoot bounce to each point (Only applies to Unfold).
 * 0.0 applies standard Ease-Out. 1.5 to 2.0 give a great spring.
 */
void kino_unfold_set_overshoot(KinoUnfold *unfold, float overshoot_amount);

#endif
