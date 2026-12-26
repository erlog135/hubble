#pragma once

#include <pebble.h>

#if !defined(PBL_PLATFORM_APLITE)

#include "../style.h"
#include "../utils/pdc_utils.h"
#include "./body/details_config.h"

#define HOME_MENU_TEXT_COLOR LAYOUT_FOREGROUND

// Match typography conventions from the body details page (details_config.h).
#define HOME_MENU_FONT_TITLE        VIEWER_TITLE_FONT_KEY
#define HOME_MENU_FONT_BIG_NUM      VIEWER_NUM_FONT_KEY
#define HOME_MENU_FONT_BIG_SUFFIX   VIEWER_SUBTITLE_BOLD_KEY
#define HOME_MENU_FONT_BIG_FALLBACK VIEWER_SUBTITLE_BOLD_KEY
#define HOME_MENU_FONT_SUBTITLE     VIEWER_DETAIL_FONT_KEY

// Center-relative positioning descriptor (defined in 1.0x / 120px shape space;
// automatically scaled 1.5x on high-density displays).
typedef struct {
  int16_t dx;  // horizontal offset of rect center from layer center (px at 1.0x)
  int16_t dy;  // vertical   offset of rect center from layer center (px at 1.0x)
  int16_t w;
  int16_t h;
} HomeMenuRelRect;

typedef enum {
  HOME_TEXT_STYLE_TITLE = 0,
  HOME_TEXT_STYLE_BIG_VALUE,
  HOME_TEXT_STYLE_SUBTITLE,
} HomeMenuTextStyle;

typedef enum {
  HOME_TEXT_STATIC = 0,
  HOME_TEXT_EVENTS_COUNT,
  HOME_TEXT_SUN_ALTITUDE,
  HOME_TEXT_SUN_HORIZON,
  HOME_TEXT_PLANETS_COUNT,
  HOME_TEXT_MOON_ILLUM,
  HOME_TEXT_MOON_PHASE,
} HomeMenuTextBinding;

typedef struct {
  HomeMenuRelRect     rel;
  HomeMenuTextStyle   style;
  HomeMenuTextBinding binding;
  const char         *static_text;  // Used when binding == HOME_TEXT_STATIC
  GTextAlignment      alignment;
} HomeMenuTextDef;

typedef enum {
  HOME_MENU_EVENTS = 0,
  HOME_MENU_SUN = 1,
  HOME_MENU_PLANETS = 2,
  HOME_MENU_MOON = 3,
  HOME_MENU_COUNT = 4
} HomeMenuIndex;

typedef struct {
  uint32_t               resource_id;
  uint32_t               flip_resource_id;
  const HomeMenuTextDef *text_defs;
  uint8_t                text_def_count;
} HomeMenuItem;

extern const HomeMenuItem g_home_menu_items[HOME_MENU_COUNT];

#endif
