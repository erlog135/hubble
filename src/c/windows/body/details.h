/**
 * Body details viewer window with 3 animated pages:
 * 1: Visual (name, centered image, phase/magnitude/altitude info)
 * 2: Event (rise/set perimeter ring & times; skipped for constellations)
 * 3: Location (horizon chart, staggered trajectory dots, altitude & azimuth ticks)
 */
#pragma once

#include <pebble.h>

#define DETAILS_TIME_INVALID 0xFF
#define DETAILS_TRAJECTORY_POINTS_EACH 3  // Past count and future count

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
  char grid_bottom_left[10];  // Formatted rise time
  char grid_bottom_right[10]; // Formatted set time
  char long_text[80];         // Reserved / legacy formatted details buffer
  uint32_t image_resource_id; // RESOURCE_ID_*
  DetailsImageType image_type;
  int16_t azimuth_deg;        // Azimuth in degrees (0-360)
  int16_t altitude_deg;       // Altitude in degrees (-90 to 90)
  int16_t illumination_x10;   // Illumination as magnitude * 10 (-256 to 255)
  int body_id;                // Body ID for favoriting (-1 if not applicable)

  // Unpacked rise/set clock components (DETAILS_TIME_INVALID if unavailable)
  uint8_t rise_hour;
  uint8_t rise_minute;
  uint8_t set_hour;
  uint8_t set_minute;

  // TODO(body-package-overhaul): Populate directly from overhauled BODY_PACKAGE.
  // Normalized clockwise progress around Page 2 ring [0..ANIMATION_NORMALIZED_MAX]:
  // 0 = 9 o'clock (Rise), 16384 = 12 o'clock, 32768 = 3 o'clock (Set), 49152 = 6 o'clock.
  int32_t rise_set_progress;
  bool has_rise_set_progress;

  // TODO(body-package-overhaul): Populate from astronomy-engine samples in BODY_PACKAGE.
  // Ordered closest-to-body (index 0) -> farthest (index DETAILS_TRAJECTORY_POINTS_EACH - 1).
  DetailsTrajectoryPoint trajectory_past[DETAILS_TRAJECTORY_POINTS_EACH];
  DetailsTrajectoryPoint trajectory_future[DETAILS_TRAJECTORY_POINTS_EACH];
  bool has_trajectory;
} DetailsContent;

void details_init(void);
void details_deinit(void);

// Passing NULL uses the default static content.
void details_show(const DetailsContent *content);

// Show details for a specific body by requesting data from the phone
void details_show_body(int body_id);

void details_hide(void);

// Get the current details content (for use by options menu)
const DetailsContent* details_get_current_content(void);