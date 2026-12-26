#include "planets.h"
#include "../body/details.h"
#include "../../style.h"
#include "../../utils/bodymsg.h"
#include "../../utils/logging.h"
#include "../../utils/body_info.h"
#if !defined(PBL_PLATFORM_APLITE)
#include "../../utils/pdc_transition.h"
#endif

#define PLANET_START_ID 1
#define PLANET_END_ID 8
#define PLANET_COUNT (PLANET_END_ID - PLANET_START_ID + 1)

static Window *s_window;
static SimpleMenuLayer *s_menu_layer;
static SimpleMenuSection s_menu_sections[1];
static SimpleMenuItem s_menu_items[PLANET_COUNT];
#if !defined(PBL_PLATFORM_APLITE)
static PDCTransition *s_transition = NULL;
static uint32_t s_transition_res_id = 0;
#endif

static void prv_menu_select_callback(int index, void *context) {
  int body_id = PLANET_START_ID + index;
  HUBBLE_LOG(APP_LOG_LEVEL_INFO, "Planets menu selected: %s (body ID: %d)",
          s_menu_items[index].title, body_id);

  if (index >= 0 && index < PLANET_COUNT) {
    details_show_body(body_id);
  } else {
    HUBBLE_LOG(APP_LOG_LEVEL_ERROR, "Invalid menu index: %d", index);
    details_show(NULL);
  }
}

static void prv_window_load(Window *window) {
  Layer *window_layer = window_get_root_layer(window);
  const GRect bounds = layer_get_bounds(window_layer);

  // Build menu items from body ID range
  for (int i = 0; i < PLANET_COUNT; i++) {
    int body_id = PLANET_START_ID + i;
    s_menu_items[i] = (SimpleMenuItem){
        .title = body_info_get_name(body_id),
        .callback = prv_menu_select_callback,
    };
  }

  s_menu_sections[0] = (SimpleMenuSection){
      .num_items = ARRAY_LENGTH(s_menu_items),
      .items = s_menu_items,
  };

  const GRect menu_frame = GRect(bounds.origin.x, bounds.origin.y,
                                 bounds.size.w, bounds.size.h);
  s_menu_layer = simple_menu_layer_create(menu_frame, window, s_menu_sections,
                                          ARRAY_LENGTH(s_menu_sections), NULL);
  MenuLayer *menu_layer = simple_menu_layer_get_menu_layer(s_menu_layer);
  menu_layer_set_normal_colors(menu_layer, LAYOUT_BACKGROUND, LAYOUT_FOREGROUND);
  menu_layer_set_highlight_colors(menu_layer, LAYOUT_HIGHLIGHT, LAYOUT_HIGHLIGHT_FG);
  layer_add_child(window_layer, simple_menu_layer_get_layer(s_menu_layer));

#if !defined(PBL_PLATFORM_APLITE)
  if (s_transition_res_id != 0) {
    s_transition = pdc_transition_create(window, s_transition_res_id);
    if (s_transition) {
      ClickConfigProvider menu_ccp = window_get_click_config_provider(window);
      void *menu_ctx = window_get_click_config_context(window);
      pdc_transition_set_click_config(s_transition, menu_ccp, menu_ctx);
    }
  }
#endif
}

static void prv_window_unload(Window *window) {
  (void)window;
#if !defined(PBL_PLATFORM_APLITE)
  if (s_transition) {
    pdc_transition_destroy(s_transition);
    s_transition = NULL;
  }
  s_transition_res_id = 0;
#endif
  simple_menu_layer_destroy(s_menu_layer);
  s_menu_layer = NULL;
}

void planets_menu_init(void) {
  if (s_window) {
    return;
  }

  s_window = window_create();
  window_set_background_color(s_window, LAYOUT_BACKGROUND);
  window_set_window_handlers(s_window, (WindowHandlers){
                                    .load = prv_window_load,
                                    .unload = prv_window_unload,
                                });
}

void planets_menu_deinit(void) {
  if (!s_window) {
    return;
  }

  window_stack_remove(s_window, false);
  window_destroy(s_window);
  s_window = NULL;
  s_menu_layer = NULL;
  APP_LOG(APP_LOG_LEVEL_INFO, "Planets menu deinitialized");
}

void planets_menu_show(void) {
#if !defined(PBL_PLATFORM_APLITE)
  s_transition_res_id = 0;
#endif
  if (!s_window) {
    planets_menu_init();
  }
  window_stack_push(s_window, true);
}

#if !defined(PBL_PLATFORM_APLITE)
void planets_menu_show_with_transition(uint32_t pdc_res_id) {
  s_transition_res_id = pdc_res_id;
  if (!s_window) {
    planets_menu_init();
  }
  window_stack_push(s_window, pdc_res_id == 0);
}
#endif

void planets_menu_hide(void) {
  if (s_window) {
    window_stack_remove(s_window, true);
    window_destroy(s_window);
    s_window = NULL;
  }
}
