#include "body_events.h"
#include "../../style.h"
#include "../../utils/msgproc.h"
#include "../../utils/logging.h"

static Window *s_window;
static StatusBarLayer *s_status_layer;
static MenuLayer *s_menu_layer;

static uint16_t prv_get_num_sections(MenuLayer *menu_layer, void *data) {
  (void)menu_layer;
  (void)data;
  return 1;
}

static uint16_t prv_get_num_rows(MenuLayer *menu_layer, uint16_t section_index, void *data) {
  (void)menu_layer;
  (void)section_index;
  (void)data;
  const DetailsContent *c = details_get_current_content();
  return (c && c->event_count > 0) ? c->event_count : 1;
}

static int16_t prv_get_header_height(MenuLayer *menu_layer, uint16_t section_index, void *data) {
  (void)menu_layer;
  (void)section_index;
  (void)data;
  return MENU_CELL_BASIC_HEADER_HEIGHT;
}

static void prv_draw_header(GContext *ctx, const Layer *cell_layer, uint16_t section_index, void *data) {
  (void)section_index;
  (void)data;
  const DetailsContent *c = details_get_current_content();
  char header[32];
  snprintf(header, sizeof(header),
           PBL_IF_ROUND_ELSE("      %s Events", "%s Events"),
           c ? c->title_text : "Body");
  menu_cell_basic_header_draw(ctx, cell_layer, header);
}

static void prv_draw_row(GContext *ctx, const Layer *cell_layer, MenuIndex *cell_index, void *data) {
  (void)data;
  const DetailsContent *c = details_get_current_content();
  if (!c || c->event_count == 0) {
    menu_cell_basic_draw(ctx, cell_layer, "No Events", "Unavailable", NULL);
    return;
  }

  uint16_t row = cell_index->row;
  if (row >= c->event_count) {
    return;
  }

  const BodyEventRecord *ev = &c->events[row];
  char title_buf[28];
  char time_buf[24];
  msgproc_format_event_title(ev, c->body_id, title_buf, sizeof(title_buf));
  msgproc_format_event_timestamp(ev->timestamp, time_buf, sizeof(time_buf));

  menu_cell_basic_draw(ctx, cell_layer, title_buf, time_buf, NULL);
}

static void prv_select_callback(MenuLayer *menu_layer, MenuIndex *cell_index, void *data) {
  (void)menu_layer;
  (void)data;
  const DetailsContent *c = details_get_current_content();
  if (!c || c->event_count == 0 || cell_index->row >= c->event_count) {
    return;
  }

  // TODO(event-subscriptions): Allow subscribing/unsubscribing per event here,
  // persist subscriptions, and display all subscribed events on the main Events page.
  HUBBLE_LOG(APP_LOG_LEVEL_INFO, "Selected event type %d (subscriptions TODO)",
             (int)c->events[cell_index->row].type);
}

static void prv_window_load(Window *window) {
  Layer *window_layer = window_get_root_layer(window);
  const GRect bounds = layer_get_bounds(window_layer);

  s_status_layer = status_bar_layer_create();
  status_bar_layer_set_colors(s_status_layer, LAYOUT_BACKGROUND, LAYOUT_FOREGROUND);
  layer_add_child(window_layer, status_bar_layer_get_layer(s_status_layer));

  const GRect menu_frame = GRect(bounds.origin.x,
                                 bounds.origin.y + STATUS_BAR_LAYER_HEIGHT,
                                 bounds.size.w,
                                 bounds.size.h - STATUS_BAR_LAYER_HEIGHT);
  s_menu_layer = menu_layer_create(menu_frame);
  menu_layer_set_normal_colors(s_menu_layer, LAYOUT_BACKGROUND, LAYOUT_FOREGROUND);
  menu_layer_set_highlight_colors(s_menu_layer, LAYOUT_HIGHLIGHT, LAYOUT_HIGHLIGHT_FG);
  menu_layer_set_callbacks(s_menu_layer, NULL, (MenuLayerCallbacks){
    .get_num_sections = prv_get_num_sections,
    .get_num_rows = prv_get_num_rows,
    .get_header_height = prv_get_header_height,
    .draw_header = prv_draw_header,
    .draw_row = prv_draw_row,
    .select_click = prv_select_callback,
  });
  menu_layer_set_click_config_onto_window(s_menu_layer, window);
  layer_add_child(window_layer, menu_layer_get_layer(s_menu_layer));
}

static void prv_window_unload(Window *window) {
  (void)window;
  if (s_menu_layer) {
    menu_layer_destroy(s_menu_layer);
    s_menu_layer = NULL;
  }
  if (s_status_layer) {
    status_bar_layer_destroy(s_status_layer);
    s_status_layer = NULL;
  }
}

void body_events_show(const DetailsContent *content) {
  (void)content;
  if (!s_window) {
    s_window = window_create();
    window_set_background_color(s_window, LAYOUT_BACKGROUND);
    window_set_window_handlers(s_window, (WindowHandlers){
      .load = prv_window_load,
      .unload = prv_window_unload,
    });
  }

  if (window_stack_contains_window(s_window)) {
    if (s_menu_layer) {
      menu_layer_reload_data(s_menu_layer);
      menu_layer_set_selected_index(s_menu_layer, MenuIndex(0, 0), MenuRowAlignTop, false);
    }
  } else {
    window_stack_push(s_window, true);
  }
}

void body_events_hide(void) {
  if (s_window) {
    window_stack_remove(s_window, true);
  }
}

void body_events_deinit(void) {
  if (!s_window) {
    return;
  }
  window_stack_remove(s_window, false);
  window_destroy(s_window);
  s_window = NULL;
  s_menu_layer = NULL;
  s_status_layer = NULL;
}
