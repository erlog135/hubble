#include "body_info.h"

// Body names corresponding to BODY_NAMES in JavaScript msgproc.js
// Must stay in sync with the JavaScript array
const char* BODY_NAMES[] = {
  "Moon",
  "Mercury",
  "Venus",
  "Mars",
  "Jupiter",
  "Saturn",
  "Uranus",
  "Neptune",
  "Pluto",
  "Sun",
  "Aries",
  "Taurus",
  "Gemini",
  "Cancer",
  "Leo",
  "Virgo",
  "Libra",
  "Scorpius",
  "Sagittarius",
  "Capricornus",
  "Aquarius",
  "Pisces",
  "Orion",
  "Ursa Major",
  "Ursa Minor",
  "Cassiopeia",
  "Cygnus",
  "Crux",
  "Lyra"
};

// TODO(planet-assets): Replace 50px planet/moon resources with pre-rendered 80px (standard)
// and 120px (emery/gabbro via ~emery/~gabbro tags or targetPlatforms) bitmaps in package.json
// using "memoryFormat": "SmallestPalette" (<=16 colors per planet, no runtime rotation):
//   - Moon (0): 8 phase variants (0..7)
//   - Mercury (1): 8 phase variants (0..7)
//   - Venus (2): 8 phase variants (0..7)
//   - Mars (3): 3 variants (0=Full, 1=Evening/Right Gibbous, 2=Morning/Left Gibbous)
//   - Saturn (5): 3 ring-tilt variants (0=Edge-on <8°, 1=Mid 8-18°, 2=Wide >=18°)
//   - Jupiter (4), Uranus (6), Neptune (7), Pluto (8), Sun (9): 1 sprite each
// Once assets are added, wire the variant tables below and set VIEWER_USE_PLACEHOLDER_BODY_CIRCLES 0.

static const uint32_t MOON_PHASE_RESOURCE_IDS[] = {
  RESOURCE_ID_NEW_MOON,
  RESOURCE_ID_WAXING_CRESCENT,
  RESOURCE_ID_FIRST_QUARTER,
  RESOURCE_ID_WAXING_GIBBOUS,
  RESOURCE_ID_FULL_MOON,
  RESOURCE_ID_WANING_GIBBOUS,
  RESOURCE_ID_THIRD_QUARTER,
  RESOURCE_ID_WANING_CRESCENT
};

// Default resource IDs for body images
const uint32_t BODY_RESOURCE_IDS[] = {
  RESOURCE_ID_FULL_MOON,
  RESOURCE_ID_PLANET_MERCURY,
  RESOURCE_ID_PLANET_VENUS,
  RESOURCE_ID_PLANET_MARS,
  RESOURCE_ID_PLANET_JUPITER,
  RESOURCE_ID_PLANET_SATURN,
  RESOURCE_ID_PLANET_URANUS,
  RESOURCE_ID_PLANET_NEPTUNE,
  RESOURCE_ID_PLANET_PLUTO,
  RESOURCE_ID_SUN,
  RESOURCE_ID_CONSTELLATION_ARIES,
  RESOURCE_ID_CONSTELLATION_TAURUS,
  RESOURCE_ID_CONSTELLATION_GEMINI,
  RESOURCE_ID_CONSTELLATION_CANCER,
  RESOURCE_ID_CONSTELLATION_LEO,
  RESOURCE_ID_CONSTELLATION_VIRGO,
  RESOURCE_ID_CONSTELLATION_LIBRA,
  RESOURCE_ID_CONSTELLATION_SCORPIUS,
  RESOURCE_ID_CONSTELLATION_SAGITTARIUS,
  RESOURCE_ID_CONSTELLATION_CAPRICORNUS,
  RESOURCE_ID_CONSTELLATION_AQUARIUS,
  RESOURCE_ID_CONSTELLATION_PISCES,
  RESOURCE_ID_CONSTELLATION_ORION,
  RESOURCE_ID_CONSTELLATION_URSA_MAJOR,
  RESOURCE_ID_CONSTELLATION_URSA_MINOR,
  RESOURCE_ID_CONSTELLATION_CASSIOPEIA,
  RESOURCE_ID_CONSTELLATION_CYGNUS,
  RESOURCE_ID_CONSTELLATION_CRUX,
  RESOURCE_ID_CONSTELLATION_LYRA
};

const int NUM_BODIES = sizeof(BODY_NAMES) / sizeof(BODY_NAMES[0]);

const char* body_info_get_name(int body_id) {
  if (body_id >= 0 && body_id < NUM_BODIES) {
    return BODY_NAMES[body_id];
  }
  return NULL;
}

uint32_t body_info_get_resource_id(int body_id) {
  if (body_id >= 0 && body_id < NUM_BODIES) {
    return BODY_RESOURCE_IDS[body_id];
  }
  return RESOURCE_ID_FULL_MOON;
}

uint32_t body_info_get_resource_id_for_variant(int body_id, uint8_t variant) {
  if (body_id == 0 && variant < ARRAY_LENGTH(MOON_PHASE_RESOURCE_IDS)) {
    return MOON_PHASE_RESOURCE_IDS[variant];
  }

  // TODO(planet-assets): Add MERCURY_PHASE_RESOURCE_IDS[8], VENUS_PHASE_RESOURCE_IDS[8],
  // MARS_VARIANT_RESOURCE_IDS[3], and SATURN_TILT_RESOURCE_IDS[3] lookups here.
  (void)variant;
  return body_info_get_resource_id(body_id);
}
