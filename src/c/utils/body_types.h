#pragma once

#include <pebble.h>

#define BODY_CORE_VERSION 1

// Visibility state values stored in BodyCorePayload.visibility
#define BODY_VISIBILITY_NORMAL      0
#define BODY_VISIBILITY_CIRCUMPOLAR 1
#define BODY_VISIBILITY_NEVER_RISES 2

// Bit flags in BodyCorePayload.flags
#define BODY_FLAG_HAS_RISE_SET_PROGRESS (1 << 0)
#define BODY_FLAG_HAS_PHASE             (1 << 1)
#define BODY_FLAG_HAS_MAGNITUDE         (1 << 2)

#define BODY_TIMESTAMP_INVALID 0
#define BODY_MAX_EVENTS        16

// BodyEventType IDs (must stay in sync with BODY_EVENT_TYPE in src/pkjs/astronomy/events.js)
typedef enum {
  BODY_EVENT_RISE = 0,
  BODY_EVENT_SET = 1,
  BODY_EVENT_UPPER_TRANSIT = 2,
  BODY_EVENT_ASTRONOMICAL_DAWN = 3,
  BODY_EVENT_NAUTICAL_DAWN = 4,
  BODY_EVENT_CIVIL_DAWN = 5,
  BODY_EVENT_CIVIL_DUSK = 6,
  BODY_EVENT_NAUTICAL_DUSK = 7,
  BODY_EVENT_ASTRONOMICAL_DUSK = 8,
  BODY_EVENT_SOLAR_NOON = 9,
  BODY_EVENT_MARCH_EQUINOX = 10,
  BODY_EVENT_JUNE_SOLSTICE = 11,
  BODY_EVENT_SEPTEMBER_EQUINOX = 12,
  BODY_EVENT_DECEMBER_SOLSTICE = 13,
  BODY_EVENT_NEW_MOON = 14,
  BODY_EVENT_FIRST_QUARTER = 15,
  BODY_EVENT_FULL_MOON = 16,
  BODY_EVENT_THIRD_QUARTER = 17,
  BODY_EVENT_LUNAR_PERIGEE = 18,
  BODY_EVENT_LUNAR_ECLIPSE_TOTAL = 19,
  BODY_EVENT_LUNAR_ECLIPSE_PARTIAL = 20,
  BODY_EVENT_SOLAR_ECLIPSE_TOTAL = 21,
  BODY_EVENT_SOLAR_ECLIPSE_ANNULAR = 22,
  BODY_EVENT_SOLAR_ECLIPSE_PARTIAL = 23,
  BODY_EVENT_GREATEST_ELONG_EAST = 24,
  BODY_EVENT_GREATEST_ELONG_WEST = 25,
  BODY_EVENT_OPPOSITION = 26,
  BODY_EVENT_PEAK_MAGNITUDE = 27,
  BODY_EVENT_TYPE_COUNT = 28
} BodyEventType;

// Wire & in-memory representation of a single upcoming body event (6 bytes)
typedef struct __attribute__((packed)) {
  uint8_t type;      // BodyEventType
  int8_t  meta;      // Optional metadata (peak alt deg, elongation deg, obscuration %, mag*10)
  int32_t timestamp; // Unix UTC seconds
} BodyEventRecord;

// Wire representation of BODY_CORE (24 bytes, little-endian)
typedef struct __attribute__((packed)) {
  uint8_t  version;
  uint8_t  body_id;
  uint8_t  visual_variant;
  uint8_t  visibility;
  uint8_t  flags;
  uint8_t  illum_pct;
  int16_t  azimuth_deg;
  int16_t  altitude_deg;
  int16_t  mag_x10;
  uint16_t rise_set_progress;
  int32_t  rise_ts;
  int32_t  set_ts;
  int16_t  phase_deg;
} BodyCorePayload;

// Wire representation of a single BODY_TRAJECTORY point (4 bytes, little-endian)
typedef struct __attribute__((packed)) {
  int16_t d_az_deg;
  int16_t d_alt_deg;
} BodyTrajPointWire;

#define HOME_SUMMARY_VERSION 1

// Wire representation of HOME_SUMMARY (8 bytes, little-endian)
typedef struct __attribute__((packed)) {
  uint8_t version;
  uint8_t events_today;
  int16_t sun_altitude_deg;
  uint8_t planets_in_sky;
  uint8_t moon_phase_idx;
  uint8_t moon_illum_pct;
  uint8_t flags;
} HomeSummaryPayload;
