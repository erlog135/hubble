/**
 * Centralized visual geometry, scale, and animation configuration for the
 * redesigned 3-page body viewer screen.
 */
#pragma once

#include <pebble.h>

// Set to 0 to disable all transition animations (instant page switching).
// Disabled on Aplite to preserve its tight 24 KB code + heap ceiling.
#if defined(PBL_PLATFORM_APLITE)
  #define VIEWER_ANIMATIONS_ENABLED 0
#else
  #define VIEWER_ANIMATIONS_ENABLED 1
#endif

// Large-display flag for Emery (200x228) and Gabbro (260x260).
#if defined(PBL_PLATFORM_EMERY) || defined(PBL_PLATFORM_GABBRO)
  #define VIEWER_LARGE_DISPLAY 1
#else
  #define VIEWER_LARGE_DISPLAY 0
#endif

// --- Fonts ---
#if VIEWER_LARGE_DISPLAY
  #define VIEWER_TITLE_FONT_KEY       FONT_KEY_GOTHIC_24_BOLD
  #define VIEWER_DETAIL_FONT_KEY      FONT_KEY_GOTHIC_24
  #define VIEWER_EVENT_LABEL_FONT_KEY FONT_KEY_GOTHIC_18
  #define VIEWER_EVENT_TIME_FONT_KEY  FONT_KEY_GOTHIC_24_BOLD
  #define VIEWER_LOC_LABEL_FONT_KEY   FONT_KEY_GOTHIC_18_BOLD
  #define VIEWER_TITLE_LINE_H         28
  #define VIEWER_DETAIL_LINE_H        28
  #define VIEWER_EVENT_LABEL_H        20
  #define VIEWER_EVENT_TIME_H         28
  #define VIEWER_LOC_LABEL_H          22
#else
  #define VIEWER_TITLE_FONT_KEY       FONT_KEY_GOTHIC_18_BOLD
  #define VIEWER_DETAIL_FONT_KEY      FONT_KEY_GOTHIC_18
  #define VIEWER_EVENT_LABEL_FONT_KEY FONT_KEY_GOTHIC_14
  #define VIEWER_EVENT_TIME_FONT_KEY  FONT_KEY_GOTHIC_18_BOLD
  #define VIEWER_LOC_LABEL_FONT_KEY   FONT_KEY_GOTHIC_14_BOLD
  #define VIEWER_TITLE_LINE_H         22
  #define VIEWER_DETAIL_LINE_H        22
  #define VIEWER_EVENT_LABEL_H        16
  #define VIEWER_EVENT_TIME_H         22
  #define VIEWER_LOC_LABEL_H          18
#endif

// --- Page 1: Visual ---
// TODO(planet-assets): Set to 0 once pre-rendered 80px (standard) and 120px (emery/gabbro)
// body images with phase/ring-tilt variants are added to resources/ and package.json.
#define VIEWER_USE_PLACEHOLDER_BODY_CIRCLES 1
#define VIEWER_HERO_IMAGE_SIZE          (VIEWER_LARGE_DISPLAY ? 120 : 80)
#define VIEWER_CONSTELLATION_IMAGE_SIZE 80
#define VIEWER_CONSTELLATION_ID_START   10

// --- Page 2: Event Ring & Shared Line Thickness ---
// Constant width between screen/viewport outer edge and the ring outline.
// The rise/set progression circle has diameter == VIEWER_RING_WIDTH.
#define VIEWER_RING_WIDTH               (VIEWER_LARGE_DISPLAY ? 20 : 14)
// Definable stroke width for ring outline, 3/9 lines, vertical divider, and horizon line.
// Rendered with fill primitives so both even and odd widths (e.g. 4) render accurately.
#define VIEWER_LINE_STROKE_WIDTH        4
// Padding between Rise/Set text blocks and the center vertical divider line.
#define VIEWER_EVENT_DIVIDER_PAD_Y      (VIEWER_LARGE_DISPLAY ? 6 : 4)
#define VIEWER_EVENT_INNER_PAD_Y        (VIEWER_LARGE_DISPLAY ? 8 : 4)

// --- Page 3: Location Chart ---
// Definable axis scales (degrees per tick & pixels per tick).
#define VIEWER_LOC_ALT_UNITS_PER_TICK   15
#define VIEWER_LOC_ALT_PIXELS_PER_TICK  (VIEWER_LARGE_DISPLAY ? 24 : 18)
#define VIEWER_LOC_AZ_UNITS_PER_TICK    15
#define VIEWER_LOC_AZ_PIXELS_PER_TICK   (VIEWER_LARGE_DISPLAY ? 24 : 18)

// Tick geometry.
#define VIEWER_LOC_TICK_MINOR_LEN       (VIEWER_LARGE_DISPLAY ? 5 : 4)
#define VIEWER_LOC_TICK_MAJOR_LEN       (VIEWER_LARGE_DISPLAY ? 10 : 7)
#define VIEWER_LOC_MAJOR_TICK_STEP      3  // Every 3rd tick (45 deg) is a major tick

// Body circle and safe viewport margins on Page 3.
#define VIEWER_LOC_BODY_RADIUS          (VIEWER_RING_WIDTH / 2)
#define VIEWER_LOC_TOP_LABEL_CLEARANCE  (VIEWER_LARGE_DISPLAY ? 42 : 30)
#define VIEWER_LOC_BOTTOM_CLEARANCE     (PBL_IF_ROUND_ELSE( \
                                          (VIEWER_LARGE_DISPLAY ? 28 : 20), \
                                          (VIEWER_LARGE_DISPLAY ? 18 : 12)))

// Uniform radius for all staggered trajectory dots.
#define VIEWER_LOC_DOT_RADIUS           (VIEWER_LARGE_DISPLAY ? 3 : 2)

// --- Animation Timings (milliseconds) ---
// Transition 1 -> 2 (and reversed for 2 -> 1)
#define VIEWER_ANIM_12_TOTAL_MS         450
#define VIEWER_ANIM_12_P1_TEXT_DUR_MS   130
#define VIEWER_ANIM_12_RING_DELAY_MS    0
#define VIEWER_ANIM_12_RING_DUR_MS      300
#define VIEWER_ANIM_12_CIRCLE_DELAY_MS  0
#define VIEWER_ANIM_12_CIRCLE_DUR_MS    410
#define VIEWER_ANIM_12_SCALE_DUR_MS     200
#define VIEWER_ANIM_12_TEXT_DELAY_MS    240
#define VIEWER_ANIM_12_TEXT_DUR_MS      210

// Transition 2 -> 3 (and reversed for 3 -> 2)
#define VIEWER_ANIM_23_TOTAL_MS         520
#define VIEWER_ANIM_23_P2_TEXT_DUR_MS   100
#define VIEWER_ANIM_23_RING_DELAY_MS    0
#define VIEWER_ANIM_23_RING_DUR_MS      240
#define VIEWER_ANIM_23_HORIZON_DELAY_MS 40
#define VIEWER_ANIM_23_HORIZON_DUR_MS   300
#define VIEWER_ANIM_23_CIRCLE_DELAY_MS  40
#define VIEWER_ANIM_23_CIRCLE_DUR_MS    340
#define VIEWER_ANIM_23_DOTS_DELAY_MS    330
#define VIEWER_ANIM_23_DOTS_STAGGER_MS  45
#define VIEWER_ANIM_23_DOTS_DUR_MS      95
#define VIEWER_ANIM_23_TICKS_DELAY_MS   310
#define VIEWER_ANIM_23_TICKS_DUR_MS     180

// Transition 1 -> 3 direct (constellations skipping Page 2, reversed for 3 -> 1)
#define VIEWER_ANIM_13_TOTAL_MS         460
#define VIEWER_ANIM_13_P1_TEXT_DUR_MS   130
#define VIEWER_ANIM_13_HORIZON_DELAY_MS 30
#define VIEWER_ANIM_13_HORIZON_DUR_MS   280
#define VIEWER_ANIM_13_CIRCLE_DELAY_MS  0
#define VIEWER_ANIM_13_CIRCLE_DUR_MS    330
#define VIEWER_ANIM_13_DOTS_DELAY_MS    290
#define VIEWER_ANIM_13_DOTS_STAGGER_MS  45
#define VIEWER_ANIM_13_DOTS_DUR_MS      80
#define VIEWER_ANIM_13_TICKS_DELAY_MS   280
#define VIEWER_ANIM_13_TICKS_DUR_MS     170

// --- Motion Curves & Path Parameters ---
// Back-out ease shape parameter (controls timing/feel of overshoot settle).
#define VIEWER_EASE_BACK_OUT_S_MILLI    1400
// Peak overshoot distance along the ring track (exact radius of circle in ring).
#define VIEWER_ANIM_12_OVERSHOOT_PX     (VIEWER_RING_WIDTH / 2)
// Clockwise spiral arc sweep in degrees for 1 -> 2 circle path.
#define VIEWER_SPIRAL_SWEEP_DEG         150
// Downward U-shape dip in pixels for 2 -> 3 circle path.
#define VIEWER_U_PATH_SAG_PX            (VIEWER_LARGE_DISPLAY ? 42 : 30)
