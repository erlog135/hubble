/**
 * Fixed-point easing, ring geometry, spiral/U-Bezier path, and location chart
 * projection math for the redesigned 3-page viewer screen.
 */
#pragma once

#include <pebble.h>
#include "details_config.h"

// Normalized fixed-point unity (matches Pebble ANIMATION_NORMALIZED_MAX).
#define DETAILS_NORM_MAX 65536

typedef struct {
  GRect viewport;
  GRect inner_rect;       // Rectangular screen inner ring outline
  GPoint center;          // Ring & viewport center
  int16_t ring_width;
  int16_t r_outer;        // Round screen outer radius fitted inside viewport
  int16_t r_inner;        // Round screen inner ring outline radius
  int16_t r_track;        // Round screen progression circle centerline radius
  int16_t left_outer_x;   // 9 o'clock outer edge X
  int16_t left_inner_x;   // 9 o'clock ring outline X
  int16_t right_inner_x;  // 3 o'clock ring outline X
  int16_t right_outer_x;  // 3 o'clock outer edge X
} DetailsRingGeometry;

typedef struct {
  GRect viewport;
  int16_t center_az_deg;
  int16_t body_alt_deg;
  int16_t body_x;
  int16_t body_y;
  int16_t horizon_y;
  int16_t safe_top;
  int16_t safe_bottom;
} DetailsLocationLayout;

// --- Easing & Interpolation ---
#if VIEWER_ANIMATIONS_ENABLED
// Maps a master timeline time (ms) onto a sub-track normalized progress [0..DETAILS_NORM_MAX].
int32_t details_math_sub_progress(int32_t t_ms, int32_t delay_ms, int32_t dur_ms);

// Cubic ease-out [0..DETAILS_NORM_MAX] -> [0..DETAILS_NORM_MAX].
int32_t details_math_ease_out(int32_t t);

// Cubic ease-in-out [0..DETAILS_NORM_MAX] -> [0..DETAILS_NORM_MAX].
int32_t details_math_ease_in_out(int32_t t);

// Back-out ease [0..DETAILS_NORM_MAX] -> signed fixed-point (overshoots > DETAILS_NORM_MAX).
int32_t details_math_ease_out_back(int32_t t, int32_t s_milli);

// Fixed-point linear interpolation supporting overshoot values of t.
int16_t details_math_lerp(int16_t a, int16_t b, int32_t t);
#endif

// --- Page 2 Ring Geometry & Progression ---

DetailsRingGeometry details_math_ring_geometry(GRect viewport, int16_t ring_width);

// Returns the progression circle center on the Page 2 ring track.
// progress in [0..DETAILS_NORM_MAX]:
//   0 = 9 o'clock (Rise), 16384 = 12 o'clock, 32768 = 3 o'clock (Set), 49152 = 6 o'clock.
GPoint details_math_ring_point(const DetailsRingGeometry *geom, int32_t progress);

// Temporary watch-side fallback for rise/set progression until BODY_PACKAGE overhaul.
int32_t details_math_estimate_rise_set_progress(uint8_t rise_h, uint8_t rise_m,
                                                uint8_t set_h, uint8_t set_m,
                                                int16_t altitude_deg);

// --- Transition Curves ---
#if VIEWER_ANIMATIONS_ENABLED
// Clockwise spiral arc from center to target parameterized by eased_u [0..DETAILS_NORM_MAX].
GPoint details_math_spiral_arc_point(GPoint center, GPoint target,
                                     int32_t eased_u, int16_t sweep_deg);

// 1 -> 2 circle path: spirals clockwise from center to ring_progress for pos_u <= DETAILS_NORM_MAX,
// then overshoots strictly ALONG the ring track (horizontal/vertical on rect, circumferential on round)
// by up to overshoot_px before settling back to ring_progress.
GPoint details_math_spiral_to_ring_point(const DetailsRingGeometry *geom,
                                         int32_t ring_progress,
                                         int32_t pos_u,
                                         int16_t sweep_deg,
                                         int16_t overshoot_px,
                                         int32_t s_milli);

// Quadratic U-shape Bezier curve from p0 to p2 inside viewport.
GPoint details_math_u_bezier_point(GPoint p0, GPoint p2, GRect viewport,
                                   int16_t sag_px, int32_t eased_u);
#endif

// --- Page 3 Location Chart Projection ---

DetailsLocationLayout details_math_location_layout(GRect viewport,
                                                   int16_t azimuth_deg,
                                                   int16_t altitude_deg);

// Projects a (delta_az, delta_alt) offset from the body onto screen coordinates.
GPoint details_math_project_sky_delta(const DetailsLocationLayout *layout,
                                      int16_t d_az_deg, int16_t d_alt_deg);

// On round screens, returns horizontal pixel inset from display edge to circular bezel at row y.
// Returns 0 on rectangular screens.
int16_t details_math_round_chord_inset(GRect full_bounds, int16_t y);
