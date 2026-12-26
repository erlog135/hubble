#include "events.h"
#include "../style.h"
#include "../utils/app_comm.h"
#include "../utils/logging.h"
#if !defined(PBL_PLATFORM_APLITE)
#include "../utils/pdc_transition.h"
#endif

// TODO(event-subscriptions): Expand this window into a main "Events" page that lists
// all user-subscribed body events (chronologically) alongside Timeline refresh controls.

static Window *s_window;
static TextLayer *s_text_layer;
static bool s_refresh_pending = false;
#if !defined(PBL_PLATFORM_APLITE)
static PDCTransition *s_transition = NULL;
static uint32_t s_transition_res_id = 0;
#endif

static void prv_inbox_received_callback(DictionaryIterator *iter);
static void prv_comm_error_callback(AppMessageResult reason);

static void prv_request_events_refresh(void) {
  if (!app_comm_is_ready()) {
    HUBBLE_LOG(APP_LOG_LEVEL_ERROR, "AppMessage not ready for events refresh");
    text_layer_set_text(s_text_layer, "\n\n\nConnection Error");
    return;
  }

  DictionaryIterator *out_iter;
  AppMessageResult result = app_message_outbox_begin(&out_iter);

  if (result != APP_MSG_OK) {
    HUBBLE_LOG(APP_LOG_LEVEL_ERROR, "Error preparing outbox: %d", (int)result);
    text_layer_set_text(s_text_layer, "\n\n\nSend Error");
    return;
  }

  int value = 1;
  dict_write_int(out_iter, MESSAGE_KEY_REQUEST_EVENTS_REFRESH, &value, sizeof(int), true);

  result = app_message_outbox_send();
  if (result != APP_MSG_OK) {
    HUBBLE_LOG(APP_LOG_LEVEL_ERROR, "Error sending request: %d", (int)result);
    text_layer_set_text(s_text_layer, "\n\n\nSend Error");
    return;
  }

  s_refresh_pending = true;
  text_layer_set_text(s_text_layer, "\n\n\nRefreshing...");
  HUBBLE_LOG(APP_LOG_LEVEL_INFO, "Requested events refresh");
}

static void prv_window_load(Window *window) {
  Layer *window_layer = window_get_root_layer(window);
  const GRect bounds = layer_get_bounds(window_layer);

  s_text_layer = text_layer_create(bounds);
  text_layer_set_background_color(s_text_layer, LAYOUT_BACKGROUND);
  text_layer_set_text_color(s_text_layer, LAYOUT_FOREGROUND);
  text_layer_set_text(s_text_layer, "\n\n\nEvents");
  text_layer_set_font(s_text_layer, fonts_get_system_font(FONT_KEY_GOTHIC_24_BOLD));
  text_layer_set_text_alignment(s_text_layer, GTextAlignmentCenter);

  layer_add_child(window_layer, text_layer_get_layer(s_text_layer));

#if !defined(PBL_PLATFORM_APLITE)
  if (s_transition_res_id != 0) {
    s_transition = pdc_transition_create(window, s_transition_res_id);
    if (s_transition) {
      pdc_transition_set_click_config(s_transition, NULL, NULL);
    }
  }
#endif
}

static void prv_window_appear(Window *window) {
  (void)window;
  app_comm_set_events_refresh_handlers(prv_inbox_received_callback, prv_comm_error_callback);
  prv_request_events_refresh();
}

static void prv_window_disappear(Window *window) {
  (void)window;
  app_comm_set_events_refresh_handlers(NULL, NULL);
  s_refresh_pending = false;
}

static void prv_inbox_received_callback(DictionaryIterator *iter) {
  Tuple *events_refreshed_tuple = dict_find(iter, MESSAGE_KEY_EVENTS_REFRESHED);
  if (events_refreshed_tuple && s_refresh_pending && s_text_layer) {
    int32_t event_count = events_refreshed_tuple->value->int32;
    s_refresh_pending = false;

    if (event_count >= 0) {
      static char buffer[64];
      snprintf(buffer, sizeof(buffer), "\n\n\nRefreshed %d events", (int)event_count);
      text_layer_set_text(s_text_layer, buffer);
      HUBBLE_LOG(APP_LOG_LEVEL_INFO, "Events refresh completed: %d events", (int)event_count);
    } else {
      text_layer_set_text(s_text_layer, "\n\n\nRefresh Failed");
      HUBBLE_LOG(APP_LOG_LEVEL_ERROR, "Events refresh failed");
    }
  }
}

static void prv_comm_error_callback(AppMessageResult reason) {
  HUBBLE_LOG(APP_LOG_LEVEL_ERROR, "Events comm error. Reason: %d", (int)reason);
  if (s_refresh_pending && s_text_layer) {
    s_refresh_pending = false;
    text_layer_set_text(s_text_layer, "\n\n\nMessage Error");
  }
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
  text_layer_destroy(s_text_layer);
  s_text_layer = NULL;
}

void events_init(void) {
  if (s_window) {
    return;
  }

  s_window = window_create();
  window_set_background_color(s_window, LAYOUT_BACKGROUND);
  window_set_window_handlers(s_window, (WindowHandlers){
                                    .load = prv_window_load,
                                    .appear = prv_window_appear,
                                    .disappear = prv_window_disappear,
                                    .unload = prv_window_unload,
                                });
}

void events_deinit(void) {
  if (!s_window) {
    return;
  }

  app_comm_set_events_refresh_handlers(NULL, NULL);
  window_stack_remove(s_window, false);
  window_destroy(s_window);
  s_window = NULL;
  s_text_layer = NULL;
  s_refresh_pending = false;
}

void events_show(void) {
#if !defined(PBL_PLATFORM_APLITE)
  s_transition_res_id = 0;
#endif
  if (!s_window) {
    events_init();
  }
  window_stack_push(s_window, true);
}

#if !defined(PBL_PLATFORM_APLITE)
void events_show_with_transition(uint32_t pdc_res_id) {
  s_transition_res_id = pdc_res_id;
  if (!s_window) {
    events_init();
  }
  window_stack_push(s_window, pdc_res_id == 0);
}
#endif

void events_hide(void) {
  if (s_window) {
    window_stack_remove(s_window, true);
  }
}
