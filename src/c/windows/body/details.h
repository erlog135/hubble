/**
 * Body details viewer window with 3 animated pages:
 * 1: Visual (name, centered image/placeholder, phase/magnitude/altitude info)
 * 2: Event (rise/set perimeter ring & times; SELECT opens chronological events list; skipped for constellations)
 * 3: Location (horizon chart, staggered 1h trajectory dots for bodies, altitude & azimuth ticks)
 */
#pragma once

#include <pebble.h>
#include "../../utils/body_types.h"

#define DETAILS_TIME_INVALID 0xFF
#define DETAILS_TRAJECTORY_POINTS_EACH 3  // Past count (-1h,-2h,-3h) and future count (+1h,+2h,+3h)

typedef enum {
  DETAILS_IMAGE_TYPE_PDC,
  DETAILS_IMAGE_TYPE_BITMAP,
} DetailsImageType;

typedef struct {
  int16_t d_az_deg;   // Delta azimuth relative to current azimuth (degrees)
  int16_t d_alt_deg;  // Delta altitude relative to current altitude (degrees)
} DetailsTrajectoryPoint;

typedef struct {
  char title_text[16];        // Body name
  char detail_text[24];       // Phase, magnitude, or altitude summary
  char grid_top_left[10];     // Rise label ("RISE")
  char grid_top_right[10];    // Set label ("SET")
  char grid_bottom_left[12];  // Formatted rise time or visibility state
  char grid_bottom_right[12]; // Formatted set time or visibility state
  uint32_t image_resource_id; // RESOURCE_ID_* (variant-aware)
  DetailsImageType image_type;
  int16_t azimuth_deg;        // Azimuth in degrees (0-359)
  int16_t altitude_deg;       // Altitude in degrees (-90 to 90)
  int16_t illumination_x10;   // Visual magnitude * 10
  int16_t phase_deg;          // Signed visual phase angle [0..359]
  int body_id;                // Body ID for favoriting (-1 if not applicable)
  uint8_t visual_variant;     // Pre-rendered sprite variant index (phase / ring tilt)
  uint8_t visibility;         // BODY_VISIBILITY_*
  uint8_t illum_pct;          // Illuminated percentage [0..100]

  // Unpacked rise/set clock components (DETAILS_TIME_INVALID if unavailable)
  uint8_t rise_hour;
  uint8_t rise_minute;
  uint8_t set_hour;
  uint8_t set_minute;

  // Unix UTC timestamps for bracketing rise/set (BODY_TIMESTAMP_INVALID if unavailable)
  int32_t rise_ts;
  int32_t set_ts;

  // Normalized clockwise progress around Page 2 ring [0..65535]:
  // 0 = 9 o'clock (Rise), 16384 = 12 o'clock (Upper Transit),
  // 32768 = 3 o'clock (Set), 49152 = 6 o'clock (Lower Transit).
  int32_t rise_set_progress;
  bool has_rise_set_progress;

  // Real astronomy-engine 1-hour trajectory samples (populated for bodies 0..9 only).
  // Ordered closest-to-body (index 0) -> farthest (index DETAILS_TRAJECTORY_POINTS_EACH - 1).
  DetailsTrajectoryPoint trajectory_past[DETAILS_TRAJECTORY_POINTS_EACH];
  DetailsTrajectoryPoint trajectory_future[DETAILS_TRAJECTORY_POINTS_EACH];
  bool has_trajectory;

  // Chronological list of upcoming applicable events for this body (bodies 0..9 only).
  BodyEventRecord events[BODY_MAX_EVENTS];
  uint8_t event_count;
} DetailsContent;

void details_init(void);
void details_deinit(void);

// Passing NULL uses the default static content.
void details_show(const DetailsContent *content);

// Show details for a specific body by requesting data from the phone.
void details_show_body(int body_id);

#if !defined(PBL_PLATFORM_APLITE)
// Show details for a specific body with a PDC flip transition overlay.
void details_show_body_with_transition(int body_id, uint32_t pdc_res_id);
#endif

void details_hide(void);

// Get the current details content (for use by options menu & events list).
const DetailsContent* details_get_current_content(void);
