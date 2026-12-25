#pragma once

#include <pebble.h>

// Body names corresponding to BODY_NAMES in JavaScript msgproc.js
extern const char* BODY_NAMES[];
extern const int NUM_BODIES;

// Default resource IDs for body images
extern const uint32_t BODY_RESOURCE_IDS[];

// Get body name by ID, returns NULL if invalid ID
const char* body_info_get_name(int body_id);

// Get default body resource ID by ID, returns RESOURCE_ID_FULL_MOON if invalid ID
uint32_t body_info_get_resource_id(int body_id);

// Get variant-specific resource ID for pre-rendered phase / ring-tilt sprites:
//   Moon (0), Mercury (1), Venus (2): variant 0..7 (8 phase shadows)
//   Mars (3): variant 0=Full, 1=Evening (right) Gibbous, 2=Morning (left) Gibbous
//   Saturn (5): variant 0=Edge-on (<8°), 1=Moderate (8-18°), 2=Wide (>=18°)
//   Others: variant 0
uint32_t body_info_get_resource_id_for_variant(int body_id, uint8_t variant);
