#include "home.h"
#include "events.h"
#include "./catalog/planets.h"
#include "./body/details.h"
#include "../style.h"
#include "../utils/app_comm.h"
#include "../utils/body_types.h"
#include "../utils/msgproc.h"
#include "../utils/logging.h"
#include <stdlib.h>
#include <string.h>

#if !defined(PBL_PLATFORM_APLITE)
#include "home_menu.h"
#include "../utils/kino_unfold.h"
#include "../utils/pdc_utils.h"
#endif

// Refresh summary if older than 5 minutes when returning to Home
#define HOME_SUMMARY_STALE_SEC 300

// ─────────────────────────────────────────────────────────────────────────────
// Live summary state (populated via HOME_SUMMARY AppMessage)
// ─────────────────────────────────────────────────────────────────────────────
static Window *s_window;
static bool    s_has_summary       = false;
static time_t  s_last_summary_time = 0;

static char s_events_count_str[8]  = "--";
static char s_sun_alt_str[8]       = "--";
static char s_sun_horizon_str[16]  = "horizon";
static char s_planets_count_str[8] = "--";
static char s_moon_illum_str[8]    = "--";
static char s_moon_phase_str[20]   = "--";

static void prv_request_home_summary(void) {
  if (!app_comm_is_ready()) {
    return;
  }

  DictionaryIterator *out_iter;
  AppMessageResult result = app_message_outbox_begin(&out_iter);
  if (result != APP_MSG_OK) {
    HUBBLE_LOG(APP_LOG_LEVEL_WARNING, "Home summary outbox begin failed: %d", (int)result);
    return;
  }

  int value = 1;
  dict_write_int(out_iter, MESSAGE_KEY_REQUEST_HOME_SUMMARY, &value, sizeof(int), true);

  result = app_message_outbox_send();
  if (result != APP_MSG_OK) {
    HUBBLE_LOG(APP_LOG_LEVEL_WARNING, "Home summary request send failed: %d", (int)result);
  }
}

static void prv_apply_summary_payload(const HomeSummaryPayload *summary) {
  snprintf(s_events_count_str, sizeof(s_events_count_str), "%u", (unsigned)summary->events_today);

  int abs_alt = abs((int)summary->sun_altitude_deg);
  snprintf(s_sun_alt_str, sizeof(s_sun_alt_str), "%d°", abs_alt);
  snprintf(s_sun_horizon_str, sizeof(s_sun_horizon_str), "%s",
           summary->sun_altitude_deg >= 0 ? "above horizon" : "below horizon");

  snprintf(s_planets_count_str, sizeof(s_planets_count_str), "%u", (unsigned)summary->planets_in_sky);
  snprintf(s_moon_illum_str, sizeof(s_moon_illum_str), "%u%%", (unsigned)summary->moon_illum_pct);
  snprintf(s_moon_phase_str, sizeof(s_moon_phase_str), "%s",
           msgproc_get_moon_phase_name(summary->moon_phase_idx));

  s_has_summary = true;
  s_last_summary_time = time(NULL);
}

#if defined(PBL_PLATFORM_APLITE)
// ═════════════════════════════════════════════════════════════════════════════
// Aplite fallback: lightweight 4-item SimpleMenuLayer
// ═════════════════════════════════════════════════════════════════════════════
static SimpleMenuLayer   *s_menu_layer;
static SimpleMenuSection  s_menu_sections[1];
static SimpleMenuItem     s_menu_items[4];

static char s_aplite_events_sub[20];
static char s_aplite_sun_sub[24];
static char s_aplite_planets_sub[20];
static char s_aplite_moon_sub[28];

static void prv_aplite_refresh_subtitles(void) {
  if (s_has_summary) {
    snprintf(s_aplite_events_sub, sizeof(s_aplite_events_sub), "%s today", s_events_count_str);
    snprintf(s_aplite_sun_sub, sizeof(s_aplite_sun_sub), "%s %s", s_sun_alt_str, s_sun_horizon_str);
    snprintf(s_aplite_planets_sub, sizeof(s_aplite_planets_sub), "%s in sky", s_planets_count_str);
    snprintf(s_aplite_moon_sub, sizeof(s_aplite_moon_sub), "%s %s", s_moon_illum_str, s_moon_phase_str);
  } else {
    snprintf(s_aplite_events_sub, sizeof(s_aplite_events_sub), "-- today");
    snprintf(s_aplite_sun_sub, sizeof(s_aplite_sun_sub), "--");
    snprintf(s_aplite_planets_sub, sizeof(s_aplite_planets_sub), "-- in sky");
    snprintf(s_aplite_moon_sub, sizeof(s_aplite_moon_sub), "--");
  }

  s_menu_items[0].subtitle = s_aplite_events_sub;
  s_menu_items[1].subtitle = s_aplite_sun_sub;
  s_menu_items[2].subtitle = s_aplite_planets_sub;
  s_menu_items[3].subtitle = s_aplite_moon_sub;

  if (s_menu_layer) {
    menu_layer_reload_data(simple_menu_layer_get_menu_layer(s_menu_layer));
  }
}

static void prv_on_home_summary_received(DictionaryIterator *iter) {
  HomeSummaryPayload payload;
  if (!msgproc_unpack_home_summary(iter, &payload)) {
    return;
  }
  prv_apply_summary_payload(&payload);
  prv_aplite_refresh_subtitles();
}

static void prv_aplite_select_callback(int index, void *context) {
  (void)context;
  switch (index) {
    case 0:  // Events
      events_show();
      break;
    case 1:  // Sun
      details_show_body(9);
      break;
    case 2:  // Planets
      planets_menu_show();
      break;
    case 3:  // Moon
      details_show_body(0);
      break;
    default:
      break;
  }
}

static void prv_window_load(Window *window) {
  Layer *window_layer = window_get_root_layer(window);
  const GRect bounds = layer_get_bounds(window_layer);

  s_menu_items[0] = (SimpleMenuItem){
    .title = "Events",
    .callback = prv_aplite_select_callback,
  };
  s_menu_items[1] = (SimpleMenuItem){
    .title = "The Sun",
    .callback = prv_aplite_select_callback,
  };
  s_menu_items[2] = (SimpleMenuItem){
    .title = "Planets  >",
    .callback = prv_aplite_select_callback,
  };
  s_menu_items[3] = (SimpleMenuItem){
    .title = "The Moon",
    .callback = prv_aplite_select_callback,
  };

  prv_aplite_refresh_subtitles();

  s_menu_sections[0] = (SimpleMenuSection){
    .title = "Hubble",
    .num_items = ARRAY_LENGTH(s_menu_items),
    .items = s_menu_items,
  };

  s_menu_layer = simple_menu_layer_create(bounds, window, s_menu_sections,
                                          ARRAY_LENGTH(s_menu_sections), NULL);
  MenuLayer *menu_layer = simple_menu_layer_get_menu_layer(s_menu_layer);
  menu_layer_set_normal_colors(menu_layer, LAYOUT_BACKGROUND, LAYOUT_FOREGROUND);
  menu_layer_set_highlight_colors(menu_layer, LAYOUT_HIGHLIGHT, LAYOUT_HIGHLIGHT_FG);
  layer_add_child(window_layer, simple_menu_layer_get_layer(s_menu_layer));

  app_comm_set_home_summary_handler(prv_on_home_summary_received);
  prv_request_home_summary();
}

static void prv_window_appear(Window *window) {
  (void)window;
  if (!s_has_summary || (time(NULL) - s_last_summary_time) > HOME_SUMMARY_STALE_SEC) {
    prv_request_home_summary();
  }
}

static void prv_window_unload(Window *window) {
  (void)window;
  app_comm_set_home_summary_handler(NULL);
  if (s_menu_layer) {
    simple_menu_layer_destroy(s_menu_layer);
    s_menu_layer = NULL;
  }
}

#else
// ═════════════════════════════════════════════════════════════════════════════
// PDC Sequence Home Menu (Basalt, Chalk, Diorite, Emery, Flint, Gabbro)
// ═════════════════════════════════════════════════════════════════════════════
#define DOT_RADIUS        (PDC_HIGH_DENSITY ? 7 : 5)
#define SLIDE_DURATION_MS 100
#define FOLD_DURATION_MS  200
#define BETWEEN_DELAY_MS  30

typedef struct {
  int                menu_index;
  GDrawCommandImage *image;
  KinoUnfold        *unfold;
  bool               show_dot;
  bool               hide_text;
} IconLayerData;

static Layer *s_dots_layer;
static Layer *s_current_layer;
static Layer *s_outgoing_layer;
static int    s_current_index = 0;
static bool   s_is_animating  = false;

static PropertyAnimation *s_slide_out_anim = NULL;
static PropertyAnimation *s_slide_in_anim  = NULL;

static AppTimer *s_fold_dot_timer   = NULL;
static AppTimer *s_unfold_dot_timer = NULL;

static int16_t prv_scale_px(int16_t v) {
#if PDC_HIGH_DENSITY
  return (int16_t)(((int32_t)v * 3) / 2);
#else
  return v;
#endif
}

static const char *prv_resolve_text(const HomeMenuTextDef *def) {
  switch (def->binding) {
    case HOME_TEXT_EVENTS_COUNT:  return s_events_count_str;
    case HOME_TEXT_SUN_ALTITUDE:  return s_sun_alt_str;
    case HOME_TEXT_SUN_HORIZON:   return s_sun_horizon_str;
    case HOME_TEXT_PLANETS_COUNT: return s_planets_count_str;
    case HOME_TEXT_MOON_ILLUM:    return s_moon_illum_str;
    case HOME_TEXT_MOON_PHASE:    return s_moon_phase_str;
    case HOME_TEXT_STATIC:
    default:
      return def->static_text ? def->static_text : "";
  }
}

static int16_t prv_measure_text_w(const char *text, GFont font, int16_t max_h) {
  if (!text || text[0] == '\0') {
    return 0;
  }
  GSize sz = graphics_text_layout_get_content_size(
      text, font, GRect(0, 0, 260, max_h),
      GTextOverflowModeTrailingEllipsis, GTextAlignmentLeft);
  return sz.w;
}

// Draws a large numeric value centered inside `rect`.
// Leading digits render in LECO; trailing non-digit suffixes (e.g. "°", "%") render
// in Gothic Bold (since LECO omits those glyphs). Non-numeric placeholders ("--")
// fall back to Gothic Bold centered.
static void prv_draw_big_value(GContext *ctx, const char *text, GRect rect) {
  if (!text || text[0] == '\0') {
    return;
  }

  char num_part[12];
  int num_len = 0;
  const char *p = text;
  while (*p != '\0' && ((*p >= '0' && *p <= '9') || *p == ':') &&
         num_len < (int)(sizeof(num_part) - 1)) {
    num_part[num_len++] = *p++;
  }
  num_part[num_len] = '\0';

  if (num_len == 0) {
    GFont fallback_font = fonts_get_system_font(HOME_MENU_FONT_BIG_FALLBACK);
    GRect fb_rect = GRect(rect.origin.x, rect.origin.y - FONT_GLYPH_TOP_OFFSET,
                          rect.size.w, rect.size.h + 4);
    graphics_draw_text(ctx, text, fallback_font, fb_rect,
                       GTextOverflowModeTrailingEllipsis, GTextAlignmentCenter, NULL);
    return;
  }

  GFont num_font = fonts_get_system_font(HOME_MENU_FONT_BIG_NUM);
  GFont suf_font = fonts_get_system_font(HOME_MENU_FONT_BIG_SUFFIX);

  int16_t num_w = prv_measure_text_w(num_part, num_font, rect.size.h + 8);
  int16_t suf_w = (*p != '\0') ? prv_measure_text_w(p, suf_font, rect.size.h + 8) : 0;
  int16_t total_w = num_w + suf_w;
  int16_t start_x = rect.origin.x + (rect.size.w - total_w) / 2;

  graphics_draw_text(ctx, num_part, num_font,
                     GRect(start_x, rect.origin.y, num_w + 2, rect.size.h + 8),
                     GTextOverflowModeTrailingEllipsis, GTextAlignmentLeft, NULL);

  if (suf_w > 0) {
    graphics_draw_text(ctx, p, suf_font,
                       GRect((int16_t)(start_x + num_w), (int16_t)(rect.origin.y + 1),
                             suf_w + 4, rect.size.h + 8),
                       GTextOverflowModeTrailingEllipsis, GTextAlignmentLeft, NULL);
  }
}

static void prv_draw_item_texts(GContext *ctx, GRect bounds, int menu_index) {
  if (menu_index < 0 || menu_index >= HOME_MENU_COUNT) {
    return;
  }

  const HomeMenuItem *item = &g_home_menu_items[menu_index];
  int16_t cx = bounds.size.w / 2;
  int16_t cy = bounds.size.h / 2;

  graphics_context_set_text_color(ctx, HOME_MENU_TEXT_COLOR);

  for (uint8_t i = 0; i < item->text_def_count; i++) {
    const HomeMenuTextDef *def = &item->text_defs[i];
    const char *text = prv_resolve_text(def);

    int16_t dx = prv_scale_px(def->rel.dx);
    int16_t dy = prv_scale_px(def->rel.dy);
    int16_t w  = prv_scale_px(def->rel.w);
    int16_t h  = prv_scale_px(def->rel.h);

    GRect abs_rect = GRect(
      cx + dx - w / 2,
      cy + dy - h / 2,
      w,
      h
    );

    if (def->style == HOME_TEXT_STYLE_BIG_VALUE) {
      prv_draw_big_value(ctx, text, abs_rect);
    } else {
      const char *font_key = (def->style == HOME_TEXT_STYLE_TITLE)
                               ? HOME_MENU_FONT_TITLE
                               : HOME_MENU_FONT_SUBTITLE;
      GRect draw_rect = GRect(abs_rect.origin.x,
                              (int16_t)(abs_rect.origin.y - FONT_GLYPH_TOP_OFFSET),
                              abs_rect.size.w,
                              (int16_t)(abs_rect.size.h + FONT_GLYPH_TOP_OFFSET));
      graphics_draw_text(ctx, text, fonts_get_system_font(font_key),
                         draw_rect, GTextOverflowModeWordWrap,
                         def->alignment, NULL);
    }
  }
}

static void icon_update_proc(Layer *layer, GContext *ctx) {
  IconLayerData *data = (IconLayerData *)layer_get_data(layer);
  if (!data || !data->unfold || !data->image) return;

  GRect  bounds   = layer_get_bounds(layer);
  GSize  pdc_size = gdraw_command_image_get_bounds_size(data->image);
  GPoint offset   = GPoint(
    (bounds.size.w - pdc_size.w) / 2,
    (bounds.size.h - pdc_size.h) / 2
  );

  kino_unfold_draw(data->unfold, ctx, offset);

  if (!data->hide_text) {
    prv_draw_item_texts(ctx, bounds, data->menu_index);
  }

  if (data->show_dot) {
    GPoint center = GPoint(bounds.size.w / 2, bounds.size.h / 2);
    graphics_context_set_fill_color(ctx, LAYOUT_FOREGROUND);
    graphics_fill_circle(ctx, center, DOT_RADIUS);
  }
}

static void dots_update_proc(Layer *layer, GContext *ctx) {
  if (s_is_animating) return;

  GRect bounds = layer_get_bounds(layer);
  int   cx     = bounds.size.w / 2;

  graphics_context_set_fill_color(ctx, LAYOUT_FOREGROUND);

  if (s_current_index > 0) {
    graphics_fill_circle(ctx, GPoint(cx, 0), DOT_RADIUS);
  }
  if (s_current_index < HOME_MENU_COUNT - 1) {
    graphics_fill_circle(ctx, GPoint(cx, bounds.size.h), DOT_RADIUS);
  }
}

static Layer *icon_layer_create(GRect frame, int menu_index) {
  Layer         *layer = layer_create_with_data(frame, sizeof(IconLayerData));
  IconLayerData *data  = (IconLayerData *)layer_get_data(layer);

  data->menu_index = menu_index;
  data->show_dot   = false;
  data->hide_text  = true;

  data->image = gdraw_command_image_create_with_resource(
    g_home_menu_items[menu_index].resource_id
  );

#if PDC_HIGH_DENSITY
  pdc_utils_scale_image_3_2(data->image);
#endif

  GSize  pdc_size   = gdraw_command_image_get_bounds_size(data->image);
  GPoint pdc_center = GPoint(pdc_size.w / 2, pdc_size.h / 2);

  data->unfold = kino_unfold_create(data->image, pdc_center, layer);
  kino_unfold_set_start_as_dot(data->unfold, DOT_RADIUS);
  kino_unfold_set_timings(data->unfold, 350, 40);
  kino_unfold_set_overshoot(data->unfold, 1.5f);

  layer_set_update_proc(layer, icon_update_proc);
  return layer;
}

static void icon_layer_destroy(Layer *layer) {
  if (!layer) return;
  IconLayerData *data = (IconLayerData *)layer_get_data(layer);
  if (data->unfold) { kino_unfold_destroy(data->unfold);        data->unfold = NULL; }
  if (data->image)  { gdraw_command_image_destroy(data->image); data->image  = NULL; }
  layer_destroy(layer);
}

static void set_layer_text_hidden(Layer *icon_layer, bool hidden) {
  if (!icon_layer) return;
  IconLayerData *data = (IconLayerData *)layer_get_data(icon_layer);
  if (!data) return;
  data->hide_text = hidden;
  layer_mark_dirty(icon_layer);
}

static void on_slide_in_stopped(Animation *animation, bool finished, void *context) {
  (void)animation;
  (void)finished;
  if (s_fold_dot_timer) {
    app_timer_cancel(s_fold_dot_timer);
    s_fold_dot_timer = NULL;
  }

  Layer *old_layer = (Layer *)context;
  if (old_layer) {
    if (s_outgoing_layer == old_layer) {
      s_outgoing_layer = NULL;
    }
    layer_remove_from_parent(old_layer);
    icon_layer_destroy(old_layer);
  }
  s_is_animating = false;
  set_layer_text_hidden(s_current_layer, false);
  if (s_dots_layer) {
    layer_mark_dirty(s_dots_layer);
  }
}

static void on_initial_unfold_stopped(Animation *animation, bool finished, void *context) {
  (void)animation;
  (void)finished;
  (void)context;
  s_is_animating = false;
  set_layer_text_hidden(s_current_layer, false);
  if (s_dots_layer) {
    layer_mark_dirty(s_dots_layer);
  }
}

static void fold_dot_timer_cb(void *context) {
  s_fold_dot_timer = NULL;
  Layer *old_layer = (Layer *)context;
  if (!old_layer) return;
  IconLayerData *data = (IconLayerData *)layer_get_data(old_layer);
  if (!data) return;
  data->show_dot = true;
  layer_mark_dirty(old_layer);
}

static void unfold_dot_timer_cb(void *context) {
  s_unfold_dot_timer = NULL;
  Layer *new_layer = (Layer *)context;
  if (!new_layer) return;
  IconLayerData *data = (IconLayerData *)layer_get_data(new_layer);
  if (!data) return;
  data->show_dot = false;
  layer_mark_dirty(new_layer);
}

static void navigate(int direction) {
  if (s_is_animating) return;

  if (s_unfold_dot_timer) {
    app_timer_cancel(s_unfold_dot_timer);
    s_unfold_dot_timer = NULL;
  }

  int next_index = s_current_index + direction;
  if (next_index < 0 || next_index >= HOME_MENU_COUNT) return;

  s_is_animating = true;
  layer_mark_dirty(s_dots_layer);

  Layer *root      = window_get_root_layer(s_window);
  GRect  screen    = layer_get_bounds(root);
  int    w         = screen.size.w;
  int    h         = screen.size.h;
  Layer *old_layer = s_current_layer;
  s_outgoing_layer = old_layer;

  set_layer_text_hidden(old_layer, true);

  GRect dot_top    = GRect(0, -h / 2, w, h);
  GRect dot_bottom = GRect(0,  h / 2, w, h);

  GRect end_out  = (direction > 0) ? dot_top    : dot_bottom;
  GRect start_in = (direction > 0) ? dot_bottom : dot_top;

  Layer *next_layer = icon_layer_create(start_in, next_index);
  IconLayerData *next_data = (IconLayerData *)layer_get_data(next_layer);
  next_data->show_dot = true;
  layer_add_child(root, next_layer);

  layer_remove_from_parent(s_dots_layer);
  layer_add_child(root, s_dots_layer);

  // Anim 1: fold current PDC into a dot
  IconLayerData *cur_data = (IconLayerData *)layer_get_data(old_layer);
  kino_unfold_set_direction(cur_data->unfold, KinoUnfoldDirectionFold);
  Animation *fold_anim = kino_unfold_get_animation(cur_data->unfold);
  animation_set_duration(fold_anim, FOLD_DURATION_MS);

  // Anim 2: slide current layer to dot position (Half 1)
  GRect cur_frame = screen;
  s_slide_out_anim = property_animation_create_layer_frame(old_layer, &cur_frame, &end_out);
  Animation *slide_out = property_animation_get_animation(s_slide_out_anim);
  animation_set_duration(slide_out, SLIDE_DURATION_MS);
  animation_set_curve(slide_out, AnimationCurveEaseIn);

  // Anim 3: slide next layer from dot position to center (Half 2)
  uint32_t half2_start = SLIDE_DURATION_MS + BETWEEN_DELAY_MS;
  GRect next_start = start_in;
  s_slide_in_anim = property_animation_create_layer_frame(next_layer, &next_start, &screen);
  Animation *slide_in = property_animation_get_animation(s_slide_in_anim);
  animation_set_duration(slide_in, SLIDE_DURATION_MS);
  animation_set_curve(slide_in, AnimationCurveEaseOut);
  animation_set_delay(slide_in, half2_start);
  animation_set_handlers(slide_in, (AnimationHandlers){
    .stopped = on_slide_in_stopped,
  }, old_layer);

  // Anim 4: unfold next PDC (Half 2)
  Animation *unfold_anim = kino_unfold_get_animation(next_data->unfold);
  animation_set_delay(unfold_anim, half2_start);

  s_fold_dot_timer   = app_timer_register(FOLD_DURATION_MS, fold_dot_timer_cb,   old_layer);
  s_unfold_dot_timer = app_timer_register(half2_start,      unfold_dot_timer_cb, next_layer);

  s_current_index = next_index;
  s_current_layer = next_layer;

  animation_schedule(fold_anim);
  animation_schedule(slide_out);
  animation_schedule(slide_in);
  animation_schedule(unfold_anim);
}

static void up_click_handler(ClickRecognizerRef recognizer, void *context) {
  (void)recognizer;
  (void)context;
  navigate(-1);
}

static void down_click_handler(ClickRecognizerRef recognizer, void *context) {
  (void)recognizer;
  (void)context;
  navigate(1);
}

static void select_click_handler(ClickRecognizerRef recognizer, void *context) {
  (void)recognizer;
  (void)context;
  if (s_is_animating) return;

  uint32_t flip_res = g_home_menu_items[s_current_index].flip_resource_id;
  switch (s_current_index) {
    case HOME_MENU_EVENTS:
      events_show_with_transition(flip_res);
      break;
    case HOME_MENU_SUN:
      details_show_body_with_transition(9, flip_res);
      break;
    case HOME_MENU_PLANETS:
      planets_menu_show_with_transition(flip_res);
      break;
    case HOME_MENU_MOON:
      details_show_body_with_transition(0, flip_res);
      break;
    default:
      break;
  }
}

static void click_config_provider(void *context) {
  (void)context;
  window_single_click_subscribe(BUTTON_ID_UP,     up_click_handler);
  window_single_click_subscribe(BUTTON_ID_DOWN,   down_click_handler);
  window_single_click_subscribe(BUTTON_ID_SELECT, select_click_handler);
}

static void prv_on_home_summary_received(DictionaryIterator *iter) {
  HomeSummaryPayload payload;
  if (!msgproc_unpack_home_summary(iter, &payload)) {
    return;
  }
  prv_apply_summary_payload(&payload);
  if (s_current_layer) {
    layer_mark_dirty(s_current_layer);
  }
}

static void prv_window_load(Window *window) {
  Layer *root   = window_get_root_layer(window);
  GRect  bounds = layer_get_bounds(root);

  window_set_background_color(window, LAYOUT_BACKGROUND);

  s_current_layer = icon_layer_create(bounds, s_current_index);
  layer_add_child(root, s_current_layer);

  s_dots_layer = layer_create(bounds);
  layer_set_update_proc(s_dots_layer, dots_update_proc);
  layer_add_child(root, s_dots_layer);

  window_set_click_config_provider(window, click_config_provider);

  app_comm_set_home_summary_handler(prv_on_home_summary_received);
  prv_request_home_summary();

  // Kick off the initial unfold animation.
  // Pass data->unfold as context because kino_unfold's anim_update reads animation_get_context().
  s_is_animating = true;
  IconLayerData *data      = (IconLayerData *)layer_get_data(s_current_layer);
  Animation     *init_anim = kino_unfold_get_animation(data->unfold);
  animation_set_handlers(init_anim, (AnimationHandlers){
    .stopped = on_initial_unfold_stopped,
  }, data->unfold);
  animation_schedule(init_anim);
}

static void prv_window_appear(Window *window) {
  (void)window;
  if (!s_has_summary || (time(NULL) - s_last_summary_time) > HOME_SUMMARY_STALE_SEC) {
    prv_request_home_summary();
  }
}

static void prv_window_unload(Window *window) {
  (void)window;
  app_comm_set_home_summary_handler(NULL);

  if (s_fold_dot_timer)   { app_timer_cancel(s_fold_dot_timer);   s_fold_dot_timer   = NULL; }
  if (s_unfold_dot_timer) { app_timer_cancel(s_unfold_dot_timer); s_unfold_dot_timer = NULL; }

  animation_unschedule_all();
  s_slide_out_anim = NULL;
  s_slide_in_anim  = NULL;
  s_is_animating   = false;

  if (s_outgoing_layer) {
    layer_remove_from_parent(s_outgoing_layer);
    icon_layer_destroy(s_outgoing_layer);
    s_outgoing_layer = NULL;
  }
  if (s_current_layer) {
    icon_layer_destroy(s_current_layer);
    s_current_layer = NULL;
  }
  if (s_dots_layer) {
    layer_destroy(s_dots_layer);
    s_dots_layer = NULL;
  }
}
#endif

// ─────────────────────────────────────────────────────────────────────────────
// Public Window Lifecycle API
// ─────────────────────────────────────────────────────────────────────────────
void home_init(void) {
  if (s_window) {
    return;
  }

  s_window = window_create();
  window_set_background_color(s_window, LAYOUT_BACKGROUND);
  window_set_window_handlers(s_window, (WindowHandlers){
    .load   = prv_window_load,
    .appear = prv_window_appear,
    .unload = prv_window_unload,
  });
}

void home_deinit(void) {
  if (!s_window) {
    return;
  }

  window_stack_remove(s_window, false);
  window_destroy(s_window);
  s_window = NULL;
}

void home_show(void) {
  if (!s_window) {
    home_init();
  }
  window_stack_push(s_window, true);
}

void home_hide(void) {
  if (s_window) {
    window_stack_remove(s_window, true);
  }
}
