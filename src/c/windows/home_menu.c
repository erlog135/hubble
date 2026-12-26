#include "home_menu.h"

#if !defined(PBL_PLATFORM_APLITE)

// ─────────────────────────────────────────────────────────────────────────────
// Per-item text layouts inside each 120px shape (auto-scaled 1.5x on high-DPI).
// Swap resource_id / flip_resource_id and tune dx/dy/w/h per final icon shape.
// ─────────────────────────────────────────────────────────────────────────────

// 1. Events: top "events", centered large count, bottom "today"
static const HomeMenuTextDef s_events_defs[] = {
  { .rel = { .dx = 0, .dy = -38, .w = 108, .h = 28 },
    .style = HOME_TEXT_STYLE_TITLE,
    .binding = HOME_TEXT_STATIC,
    .static_text = "events",
    .alignment = GTextAlignmentCenter },
  { .rel = { .dx = 0, .dy = -8, .w = 108, .h = 26 },
    .style = HOME_TEXT_STYLE_BIG_VALUE,
    .binding = HOME_TEXT_EVENTS_COUNT,
    .static_text = NULL,
    .alignment = GTextAlignmentCenter },
  { .rel = { .dx = 0, .dy = 26, .w = 112, .h = 42 },
    .style = HOME_TEXT_STYLE_SUBTITLE,
    .binding = HOME_TEXT_STATIC,
    .static_text = "today",
    .alignment = GTextAlignmentCenter },
};

// 2. Sun: top "sun", centered altitude ("24°"), bottom "above/below horizon"
static const HomeMenuTextDef s_sun_defs[] = {
  { .rel = { .dx = 0, .dy = -38, .w = 108, .h = 28 },
    .style = HOME_TEXT_STYLE_TITLE,
    .binding = HOME_TEXT_STATIC,
    .static_text = "sun",
    .alignment = GTextAlignmentCenter },
  { .rel = { .dx = 0, .dy = -8, .w = 108, .h = 26 },
    .style = HOME_TEXT_STYLE_BIG_VALUE,
    .binding = HOME_TEXT_SUN_ALTITUDE,
    .static_text = NULL,
    .alignment = GTextAlignmentCenter },
  { .rel = { .dx = 0, .dy = 26, .w = 112, .h = 42 },
    .style = HOME_TEXT_STYLE_SUBTITLE,
    .binding = HOME_TEXT_SUN_HORIZON,
    .static_text = NULL,
    .alignment = GTextAlignmentCenter },
};

// 3. Planets: top "planets", centered count, bottom "in sky"
static const HomeMenuTextDef s_planets_defs[] = {
  { .rel = { .dx = 0, .dy = -38, .w = 108, .h = 28 },
    .style = HOME_TEXT_STYLE_TITLE,
    .binding = HOME_TEXT_STATIC,
    .static_text = "planets",
    .alignment = GTextAlignmentCenter },
  { .rel = { .dx = 0, .dy = -8, .w = 108, .h = 26 },
    .style = HOME_TEXT_STYLE_BIG_VALUE,
    .binding = HOME_TEXT_PLANETS_COUNT,
    .static_text = NULL,
    .alignment = GTextAlignmentCenter },
  { .rel = { .dx = 0, .dy = 26, .w = 112, .h = 42 },
    .style = HOME_TEXT_STYLE_SUBTITLE,
    .binding = HOME_TEXT_STATIC,
    .static_text = "in sky",
    .alignment = GTextAlignmentCenter },
};

// 4. Moon: top "moon", centered illumination ("78%"), bottom moon phase name
static const HomeMenuTextDef s_moon_defs[] = {
  { .rel = { .dx = 0, .dy = -38, .w = 108, .h = 28 },
    .style = HOME_TEXT_STYLE_TITLE,
    .binding = HOME_TEXT_STATIC,
    .static_text = "moon",
    .alignment = GTextAlignmentCenter },
  { .rel = { .dx = 0, .dy = -8, .w = 108, .h = 26 },
    .style = HOME_TEXT_STYLE_BIG_VALUE,
    .binding = HOME_TEXT_MOON_ILLUM,
    .static_text = NULL,
    .alignment = GTextAlignmentCenter },
  { .rel = { .dx = 0, .dy = 26, .w = 112, .h = 42 },
    .style = HOME_TEXT_STYLE_SUBTITLE,
    .binding = HOME_TEXT_MOON_PHASE,
    .static_text = NULL,
    .alignment = GTextAlignmentCenter },
};

const HomeMenuItem g_home_menu_items[HOME_MENU_COUNT] = {
  [HOME_MENU_EVENTS] = {
    .resource_id      = RESOURCE_ID_MENU_HEART,
    .flip_resource_id = RESOURCE_ID_MENU_HEART_FLIP_SEQUENCE,
    .text_defs        = s_events_defs,
    .text_def_count   = ARRAY_LENGTH(s_events_defs),
  },
  [HOME_MENU_SUN] = {
    .resource_id      = RESOURCE_ID_MENU_HEART,
    .flip_resource_id = RESOURCE_ID_MENU_HEART_FLIP_SEQUENCE,
    .text_defs        = s_sun_defs,
    .text_def_count   = ARRAY_LENGTH(s_sun_defs),
  },
  [HOME_MENU_PLANETS] = {
    .resource_id      = RESOURCE_ID_MENU_HEART,
    .flip_resource_id = RESOURCE_ID_MENU_HEART_FLIP_SEQUENCE,
    .text_defs        = s_planets_defs,
    .text_def_count   = ARRAY_LENGTH(s_planets_defs),
  },
  [HOME_MENU_MOON] = {
    .resource_id      = RESOURCE_ID_MENU_HEART,
    .flip_resource_id = RESOURCE_ID_MENU_HEART_FLIP_SEQUENCE,
    .text_defs        = s_moon_defs,
    .text_def_count   = ARRAY_LENGTH(s_moon_defs),
  },
};

#endif
