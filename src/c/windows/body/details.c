#include "details.h"
#include "details_config.h"
#include "details_math.h"
#include "body_events.h"
#include "../../style.h"
#include "../../utils/body_info.h"
#include "../../utils/bodymsg.h"
#include "../../utils/logging.h"
#include "options.h"
#if !defined(PBL_PLATFORM_APLITE)
#include "../../utils/pdc_transition.h"
#endif
#include <string.h>

// Uncomment the following line to enable demo mode
// #define DEMO_MODE

typedef enum {
  VIEWER_PAGE_VISUAL = 0,
  VIEWER_PAGE_EVENT = 1,
  VIEWER_PAGE_LOCATION = 2,
} ViewerPage;

typedef enum {
  TRANSITION_NONE = 0,
  TRANSITION_1_TO_2,
  TRANSITION_2_TO_3,
  TRANSITION_1_TO_3,
} ViewerTransitionType;

static Window *s_window;
static StatusBarLayer *s_status_layer;
static Layer *s_canvas_layer;
static GDrawCommandImage *s_pdc_image;
static GBitmap *s_bitmap_image;

static DetailsContent s_content;
static bool s_is_loading;

static ViewerPage s_current_page;
static ViewerPage s_target_page;
static ViewerTransitionType s_transition_type;
static bool s_transition_reverse;
static int32_t s_transition_ms;
static int32_t s_transition_total_ms;
static Animation *s_transition_anim;

#if !defined(PBL_PLATFORM_APLITE)
static PDCTransition *s_pdc_transition = NULL;
static uint32_t s_pdc_transition_res_id = 0;
#endif

static void prv_set_loading_content(int body_id) {
  memset(&s_content, 0, sizeof(s_content));
  snprintf(s_content.title_text, sizeof(s_content.title_text), "Loading...");
  snprintf(s_content.detail_text, sizeof(s_content.detail_text), "Fetching data");
  snprintf(s_content.grid_top_left, sizeof(s_content.grid_top_left), "RISE");
  snprintf(s_content.grid_top_right, sizeof(s_content.grid_top_right), "SET");
  snprintf(s_content.grid_bottom_left, sizeof(s_content.grid_bottom_left), "--:--");
  snprintf(s_content.grid_bottom_right, sizeof(s_content.grid_bottom_right), "--:--");
  s_content.body_id = body_id;
  s_content.rise_hour = DETAILS_TIME_INVALID;
  s_content.rise_minute = DETAILS_TIME_INVALID;
  s_content.set_hour = DETAILS_TIME_INVALID;
  s_content.set_minute = DETAILS_TIME_INVALID;
}

// Uniform trajectory dot radius configured via VIEWER_LOC_DOT_RADIUS.

static bool prv_is_constellation(void) {
  return s_content.body_id >= VIEWER_CONSTELLATION_ID_START;
}

static GSize prv_get_image_size(void) {
  if (prv_is_constellation()) {
    return GSize(VIEWER_CONSTELLATION_IMAGE_SIZE, VIEWER_CONSTELLATION_IMAGE_SIZE);
  }
  return GSize(VIEWER_HERO_IMAGE_SIZE, VIEWER_HERO_IMAGE_SIZE);
}

static void prv_localize_phase_text(DetailsContent *content) {
  if (!content || content->body_id != 0) {
    return;
  }
  time_t now = time(NULL);
  struct tm *t = localtime(&now);
  if (!t || t->tm_mon != 9 || t->tm_mday != 31) {
    return;
  }
  if (strcmp(content->detail_text, "Waxing Gibbous") == 0) {
    snprintf(content->detail_text, sizeof(content->detail_text), "Ghastly Gibus");
  } else if (strcmp(content->detail_text, "Waning Gibbous") == 0) {
    snprintf(content->detail_text, sizeof(content->detail_text), "Ghostly Gibus");
  }
}

#ifdef DEMO_MODE
static void prv_apply_demo_mode(DetailsContent *content) {
  if (!content) {
    return;
  }
  const char *name = body_info_get_name(content->body_id);
  uint32_t res_id = body_info_get_resource_id(content->body_id);

  if (content->body_id == 0) {
    snprintf(content->title_text, sizeof(content->title_text), "Moon");
    snprintf(content->detail_text, sizeof(content->detail_text), "Full Moon");
    snprintf(content->grid_top_left, sizeof(content->grid_top_left), "RISE");
    snprintf(content->grid_top_right, sizeof(content->grid_top_right), "SET");
    snprintf(content->grid_bottom_left, sizeof(content->grid_bottom_left), "10:49PM");
    snprintf(content->grid_bottom_right, sizeof(content->grid_bottom_right), "9:26AM");
    content->rise_hour = 22;
    content->rise_minute = 49;
    content->set_hour = 9;
    content->set_minute = 26;
    content->altitude_deg = 32;
    content->azimuth_deg = 142;
    content->illumination_x10 = -110;
    content->image_resource_id = RESOURCE_ID_FULL_MOON;
    content->image_type = DETAILS_IMAGE_TYPE_BITMAP;
  } else if (content->body_id >= 1 && content->body_id <= 8) {
    snprintf(content->title_text, sizeof(content->title_text), "%s", name ? name : "Planet");
    snprintf(content->detail_text, sizeof(content->detail_text), "Mag -2.4");
    snprintf(content->grid_top_left, sizeof(content->grid_top_left), "RISE");
    snprintf(content->grid_top_right, sizeof(content->grid_top_right), "SET");
    snprintf(content->grid_bottom_left, sizeof(content->grid_bottom_left), "6:15PM");
    snprintf(content->grid_bottom_right, sizeof(content->grid_bottom_right), "5:40AM");
    content->rise_hour = 18;
    content->rise_minute = 15;
    content->set_hour = 5;
    content->set_minute = 40;
    content->altitude_deg = 48;
    content->azimuth_deg = 215;
    content->illumination_x10 = -24;
    content->image_resource_id = res_id;
    content->image_type = DETAILS_IMAGE_TYPE_BITMAP;
  } else if (content->body_id == 9) {
    snprintf(content->title_text, sizeof(content->title_text), "Sun");
    snprintf(content->detail_text, sizeof(content->detail_text), "24° above");
    snprintf(content->grid_top_left, sizeof(content->grid_top_left), "RISE");
    snprintf(content->grid_top_right, sizeof(content->grid_top_right), "SET");
    snprintf(content->grid_bottom_left, sizeof(content->grid_bottom_left), "6:42AM");
    snprintf(content->grid_bottom_right, sizeof(content->grid_bottom_right), "7:18PM");
    content->rise_hour = 6;
    content->rise_minute = 42;
    content->set_hour = 19;
    content->set_minute = 18;
    content->altitude_deg = 24;
    content->azimuth_deg = 118;
    content->illumination_x10 = 0;
    content->image_resource_id = RESOURCE_ID_SUN;
    content->image_type = DETAILS_IMAGE_TYPE_PDC;
  } else {
    snprintf(content->title_text, sizeof(content->title_text), "%s", name ? name : "Cassiopeia");
    snprintf(content->detail_text, sizeof(content->detail_text), "69° above");
    content->altitude_deg = 69;
    content->azimuth_deg = 326;
    content->image_resource_id = res_id ? res_id : RESOURCE_ID_CONSTELLATION_CASSIOPEIA;
    content->image_type = DETAILS_IMAGE_TYPE_PDC;
    content->has_trajectory = false;
  }

  if (content->body_id <= 9) {
    content->has_rise_set_progress = true;
    content->rise_set_progress = 12288;
    content->has_trajectory = true;
    content->trajectory_past[0] = (DetailsTrajectoryPoint){ -14, -8 };
    content->trajectory_past[1] = (DetailsTrajectoryPoint){ -28, -17 };
    content->trajectory_past[2] = (DetailsTrajectoryPoint){ -42, -27 };
    content->trajectory_future[0] = (DetailsTrajectoryPoint){ 14, 4 };
    content->trajectory_future[1] = (DetailsTrajectoryPoint){ 28, 5 };
    content->trajectory_future[2] = (DetailsTrajectoryPoint){ 42, 3 };
    time_t now = time(NULL);
    content->events[0] = (BodyEventRecord){ BODY_EVENT_RISE, 0, (int32_t)(now + 3600) };
    content->events[1] = (BodyEventRecord){ BODY_EVENT_UPPER_TRANSIT, 58, (int32_t)(now + 18000) };
    content->events[2] = (BodyEventRecord){ BODY_EVENT_SET, 0, (int32_t)(now + 36000) };
    content->event_count = 3;
  }
}
#endif

static int32_t prv_get_rise_set_progress(void) {
  if (s_content.has_rise_set_progress) {
    return s_content.rise_set_progress;
  }
  return details_math_estimate_rise_set_progress(
      s_content.rise_hour, s_content.rise_minute,
      s_content.set_hour, s_content.set_minute,
      s_content.altitude_deg);
}

static void prv_destroy_images(void) {
  if (s_pdc_image) {
    gdraw_command_image_destroy(s_pdc_image);
    s_pdc_image = NULL;
  }
  if (s_bitmap_image) {
    gbitmap_destroy(s_bitmap_image);
    s_bitmap_image = NULL;
  }
}

static void prv_load_image(void) {
  prv_destroy_images();
  if (s_content.image_resource_id == 0) {
    return;
  }
#if VIEWER_USE_PLACEHOLDER_BODY_CIRCLES
  // TODO(planet-assets): Remove this bypass once pre-rendered 80/120px body images exist.
  // Constellations continue to load and draw their 80px PDC resources.
  if (!prv_is_constellation()) {
    return;
  }
#endif
  if (s_content.image_type == DETAILS_IMAGE_TYPE_BITMAP) {
    s_bitmap_image = gbitmap_create_with_resource(s_content.image_resource_id);
  } else {
    s_pdc_image = gdraw_command_image_create_with_resource(s_content.image_resource_id);
  }
}

static GRect prv_get_full_window_bounds(void) {
  if (!s_window) {
    return GRectZero;
  }
  return layer_get_bounds(window_get_root_layer(s_window));
}

// --- Animation Management ---

static void prv_cancel_transition(bool commit_target) {
  if (s_transition_anim) {
    Animation *anim = s_transition_anim;
    s_transition_anim = NULL;
    if (animation_is_scheduled(anim)) {
      // Synchronously invokes prv_anim_stopped, which destroys anim.
      animation_unschedule(anim);
    } else {
      animation_destroy(anim);
    }
  }
  if (commit_target && s_transition_type != TRANSITION_NONE) {
    s_current_page = s_target_page;
  }
  s_transition_type = TRANSITION_NONE;
  s_transition_reverse = false;
  s_transition_ms = 0;
  s_transition_total_ms = 0;
}

#if VIEWER_ANIMATIONS_ENABLED
static void prv_anim_update(Animation *animation, const AnimationProgress progress) {
  (void)animation;
  int32_t raw_ms = (((int32_t)progress >> 4) * s_transition_total_ms + 2048) >> 12;
  if (raw_ms < 0) raw_ms = 0;
  if (raw_ms > s_transition_total_ms) raw_ms = s_transition_total_ms;

  s_transition_ms = s_transition_reverse ? (s_transition_total_ms - raw_ms) : raw_ms;

  if (s_canvas_layer) {
    layer_mark_dirty(s_canvas_layer);
  }
}

static void prv_anim_stopped(Animation *animation, bool finished, void *context) {
  (void)finished;
  (void)context;
  if (animation == s_transition_anim) {
    s_transition_anim = NULL;
    s_current_page = s_target_page;
    s_transition_type = TRANSITION_NONE;
    s_transition_reverse = false;
    s_transition_ms = 0;
    s_transition_total_ms = 0;
    if (s_canvas_layer) {
      layer_mark_dirty(s_canvas_layer);
    }
  }
  animation_destroy(animation);
}

static const AnimationImplementation s_transition_anim_impl = {
  .update = prv_anim_update,
};
#endif

static void prv_start_page_transition(ViewerPage next_page) {
  if (next_page == s_current_page && s_transition_type == TRANSITION_NONE) {
    return;
  }

  // If a transition is mid-flight, snap to its destination before starting the next.
  if (s_transition_type != TRANSITION_NONE) {
    prv_cancel_transition(true);
    if (next_page == s_current_page) {
      if (s_canvas_layer) {
        layer_mark_dirty(s_canvas_layer);
      }
      return;
    }
  }

#if !VIEWER_ANIMATIONS_ENABLED
  s_current_page = next_page;
  s_target_page = next_page;
  if (s_canvas_layer) {
    layer_mark_dirty(s_canvas_layer);
  }
#else
  ViewerTransitionType type = TRANSITION_NONE;
  bool reverse = false;
  int32_t total_ms = 0;

  if (s_current_page == VIEWER_PAGE_VISUAL && next_page == VIEWER_PAGE_EVENT) {
    type = TRANSITION_1_TO_2;
    reverse = false;
    total_ms = VIEWER_ANIM_12_TOTAL_MS;
  } else if (s_current_page == VIEWER_PAGE_EVENT && next_page == VIEWER_PAGE_VISUAL) {
    type = TRANSITION_1_TO_2;
    reverse = true;
    total_ms = VIEWER_ANIM_12_TOTAL_MS;
  } else if (s_current_page == VIEWER_PAGE_EVENT && next_page == VIEWER_PAGE_LOCATION) {
    type = TRANSITION_2_TO_3;
    reverse = false;
    total_ms = VIEWER_ANIM_23_TOTAL_MS;
  } else if (s_current_page == VIEWER_PAGE_LOCATION && next_page == VIEWER_PAGE_EVENT) {
    type = TRANSITION_2_TO_3;
    reverse = true;
    total_ms = VIEWER_ANIM_23_TOTAL_MS;
  } else if (s_current_page == VIEWER_PAGE_VISUAL && next_page == VIEWER_PAGE_LOCATION) {
    type = TRANSITION_1_TO_3;
    reverse = false;
    total_ms = VIEWER_ANIM_13_TOTAL_MS;
  } else if (s_current_page == VIEWER_PAGE_LOCATION && next_page == VIEWER_PAGE_VISUAL) {
    type = TRANSITION_1_TO_3;
    reverse = true;
    total_ms = VIEWER_ANIM_13_TOTAL_MS;
  } else {
    s_current_page = next_page;
    if (s_canvas_layer) {
      layer_mark_dirty(s_canvas_layer);
    }
    return;
  }

  s_target_page = next_page;
  s_transition_type = type;
  s_transition_reverse = reverse;
  s_transition_total_ms = total_ms;
  s_transition_ms = reverse ? total_ms : 0;

  s_transition_anim = animation_create();
  if (!s_transition_anim) {
    s_current_page = next_page;
    s_transition_type = TRANSITION_NONE;
    if (s_canvas_layer) {
      layer_mark_dirty(s_canvas_layer);
    }
    return;
  }

  animation_set_duration(s_transition_anim, (uint32_t)total_ms);
  animation_set_curve(s_transition_anim, AnimationCurveLinear);
  animation_set_implementation(s_transition_anim, &s_transition_anim_impl);
  animation_set_handlers(s_transition_anim, (AnimationHandlers){
    .stopped = prv_anim_stopped,
  }, NULL);
  animation_schedule(s_transition_anim);
#endif
}

// --- Drawing Helpers ---

static void prv_draw_body_image_centered(GContext *ctx, GRect vp) {
  const GSize img_size = prv_get_image_size();
  const GPoint origin = GPoint(vp.origin.x + (vp.size.w - img_size.w) / 2,
                               vp.origin.y + (vp.size.h - img_size.h) / 2);

#if VIEWER_USE_PLACEHOLDER_BODY_CIRCLES
  // TODO(planet-assets): Replace placeholder circles with pre-rendered 80/120px variant bitmaps.
  if (!prv_is_constellation()) {
    const GPoint center = GPoint(vp.origin.x + vp.size.w / 2, vp.origin.y + vp.size.h / 2);
    graphics_context_set_fill_color(ctx, LAYOUT_FOREGROUND);
    graphics_fill_circle(ctx, center, (uint16_t)(img_size.w / 2));
    return;
  }
#endif

  if (s_content.image_type == DETAILS_IMAGE_TYPE_BITMAP && s_bitmap_image) {
    const GRect target = GRect(origin.x, origin.y, img_size.w, img_size.h);
    graphics_context_set_compositing_mode(ctx, GCompOpSet);
    graphics_draw_bitmap_in_rect(ctx, s_bitmap_image, target);
  } else if (s_content.image_type == DETAILS_IMAGE_TYPE_PDC && s_pdc_image) {
    gdraw_command_image_draw(ctx, s_pdc_image, origin);
  }
}

static void prv_draw_visual_text(GContext *ctx, GRect vp, int16_t slide_out_px) {
  const GRect full_bounds = prv_get_full_window_bounds();
  const GSize img_size = prv_get_image_size();
  const int16_t img_top = vp.origin.y + (vp.size.h - img_size.h) / 2;
  const int16_t img_bottom = img_top + img_size.h;

  graphics_context_set_text_color(ctx, LAYOUT_FOREGROUND);

  // Title above image
  int16_t title_y = (img_top - VIEWER_TITLE_LINE_H) / 2 - FONT_GLYPH_TOP_OFFSET - slide_out_px;
  if (title_y < -VIEWER_TITLE_LINE_H) {
    title_y = -VIEWER_TITLE_LINE_H;
  }
  int16_t title_inset = details_math_round_chord_inset(full_bounds,
                                                       (int16_t)(title_y + STATUS_BAR_LAYER_HEIGHT + VIEWER_TITLE_LINE_H / 2)) + 4;
  if (title_inset * 2 >= vp.size.w - 20) {
    title_inset = 8;
  }
  GRect title_rect = GRect(vp.origin.x + title_inset, title_y,
                           vp.size.w - title_inset * 2, VIEWER_TITLE_LINE_H + 4);
  graphics_draw_text(ctx, s_content.title_text,
                     fonts_get_system_font(VIEWER_TITLE_FONT_KEY),
                     title_rect, GTextOverflowModeTrailingEllipsis,
                     GTextAlignmentCenter, NULL);

  // Relevant info below image
  int16_t detail_space = (vp.origin.y + vp.size.h) - img_bottom;
  int16_t detail_y = img_bottom + (detail_space - VIEWER_DETAIL_LINE_H) / 2 - FONT_GLYPH_TOP_OFFSET + slide_out_px;
  int16_t detail_inset = details_math_round_chord_inset(full_bounds,
                                                        (int16_t)(detail_y + STATUS_BAR_LAYER_HEIGHT + VIEWER_DETAIL_LINE_H / 2)) + 4;
  if (detail_inset * 2 >= vp.size.w - 20) {
    detail_inset = 8;
  }
  GRect detail_rect = GRect(vp.origin.x + detail_inset, detail_y,
                            vp.size.w - detail_inset * 2, VIEWER_DETAIL_LINE_H + 4);
  graphics_draw_text(ctx, s_content.detail_text,
                     fonts_get_system_font(VIEWER_DETAIL_FONT_KEY),
                     detail_rect, GTextOverflowModeTrailingEllipsis,
                     GTextAlignmentCenter, NULL);
}

static void prv_draw_page_visual(GContext *ctx, GRect vp) {
  prv_draw_visual_text(ctx, vp, 0);
  if (!s_is_loading) {
    prv_draw_body_image_centered(ctx, vp);
  }
}

// Draws an axis-aligned thick horizontal line with exact thickness (supports even & odd widths).
static void prv_draw_thick_hline(GContext *ctx, int16_t x0, int16_t x1, int16_t y, int16_t thickness) {
  if (x1 < x0) {
    int16_t tmp = x0;
    x0 = x1;
    x1 = tmp;
  }
  int16_t w = x1 - x0 + 1;
  if (w <= 0 || thickness <= 0) {
    return;
  }
  graphics_context_set_fill_color(ctx, LAYOUT_FOREGROUND);
  graphics_fill_rect(ctx, GRect(x0, y - thickness / 2, w, thickness), 0, GCornerNone);
}

// Draws an axis-aligned thick vertical line with exact thickness (supports even & odd widths).
static void prv_draw_thick_vline(GContext *ctx, int16_t x, int16_t y0, int16_t y1, int16_t thickness) {
  if (y1 < y0) {
    int16_t tmp = y0;
    y0 = y1;
    y1 = tmp;
  }
  int16_t h = y1 - y0 + 1;
  if (h <= 0 || thickness <= 0) {
    return;
  }
  graphics_context_set_fill_color(ctx, LAYOUT_FOREGROUND);
  graphics_fill_rect(ctx, GRect(x - thickness / 2, y0, thickness, h), 0, GCornerNone);
}

// Draws the ring outline at an animated inset (for 1->2) or shrunk scale (for 2->3).
// Stroke extends inward from the ring boundary so the outer track remains full VIEWER_RING_WIDTH.
static void prv_draw_ring_outline(GContext *ctx, const DetailsRingGeometry *geom,
                                  int16_t inset_px, int32_t shrink_scale) {
  graphics_context_set_fill_color(ctx, LAYOUT_FOREGROUND);

#if defined(PBL_ROUND)
  int16_t r = geom->r_outer - inset_px;
  if (shrink_scale < DETAILS_NORM_MAX) {
    r = (int16_t)(((int32_t)r * shrink_scale + 32768) >> 16);
  }
  if (r > 0) {
    uint16_t thickness = (r < VIEWER_LINE_STROKE_WIDTH) ? (uint16_t)r : (uint16_t)VIEWER_LINE_STROKE_WIDTH;
    GRect circle_rect = GRect(geom->center.x - r, geom->center.y - r, r * 2, r * 2);
    graphics_fill_radial(ctx, circle_rect, GOvalScaleModeFitCircle, thickness, 0, TRIG_MAX_ANGLE);
  }
#else
  GRect rect = GRect(geom->viewport.origin.x + inset_px,
                     geom->viewport.origin.y + inset_px,
                     geom->viewport.size.w - 2 * inset_px,
                     geom->viewport.size.h - 2 * inset_px);
  if (shrink_scale < DETAILS_NORM_MAX) {
    int16_t w = (int16_t)(((int32_t)rect.size.w * shrink_scale + 32768) >> 16);
    int16_t h = (int16_t)(((int32_t)rect.size.h * shrink_scale + 32768) >> 16);
    rect = GRect(geom->center.x - w / 2, geom->center.y - h / 2, w, h);
  }
  if (rect.size.w > 0 && rect.size.h > 0) {
    int16_t t = VIEWER_LINE_STROKE_WIDTH;
    if (t * 2 >= rect.size.w || t * 2 >= rect.size.h) {
      graphics_fill_rect(ctx, rect, 0, GCornerNone);
    } else {
      // Top, bottom, left, and right border bars (exact thickness t)
      graphics_fill_rect(ctx, GRect(rect.origin.x, rect.origin.y, rect.size.w, t), 0, GCornerNone);
      graphics_fill_rect(ctx, GRect(rect.origin.x, rect.origin.y + rect.size.h - t, rect.size.w, t), 0, GCornerNone);
      graphics_fill_rect(ctx, GRect(rect.origin.x, rect.origin.y + t, t, rect.size.h - 2 * t), 0, GCornerNone);
      graphics_fill_rect(ctx, GRect(rect.origin.x + rect.size.w - t, rect.origin.y + t, t, rect.size.h - 2 * t), 0, GCornerNone);
    }
  }
#endif
}

// Draws the 3 & 9 o'clock lines connecting the ring outline to the screen edges.
static void prv_draw_event_side_lines(GContext *ctx, const DetailsRingGeometry *geom,
                                      int16_t inset_px) {
  int16_t y = geom->center.y;
#if defined(PBL_ROUND)
  int16_t r = geom->r_outer - inset_px;
  int16_t left_inner = geom->center.x - r;
  int16_t right_inner = geom->center.x + r;
#else
  int16_t left_inner = geom->viewport.origin.x + inset_px;
  int16_t right_inner = geom->viewport.origin.x + geom->viewport.size.w - 1 - inset_px;
#endif

  if (left_inner > geom->left_outer_x) {
    prv_draw_thick_hline(ctx, geom->left_outer_x, left_inner, y, VIEWER_LINE_STROKE_WIDTH);
  }
  if (right_inner < geom->right_outer_x) {
    prv_draw_thick_hline(ctx, right_inner, geom->right_outer_x, y, VIEWER_LINE_STROKE_WIDTH);
  }
}

// Measures a single-line string's rendered width for composite LECO + Gothic layouts.
static int16_t prv_measure_text_w(const char *text, GFont font, int16_t max_h) {
  if (!text || text[0] == '\0') {
    return 0;
  }
  GSize sz = graphics_text_layout_get_content_size(
      text, font, GRect(0, 0, 260, max_h),
      GTextOverflowModeTrailingEllipsis, GTextAlignmentLeft);
  return sz.w;
}

// Draws a formatted time string (e.g. "10:49PM", "06:42", or "--:--") centered inside
// [box_x, box_x + box_w]. On LECO platforms, splits digits/':' into LECO and suffix into
// subtitle Gothic; on non-LECO platforms (Aplite), draws the full string directly in Gothic.
static void prv_draw_leco_time_centered(GContext *ctx, const char *time_str,
                                        int16_t box_x, int16_t y, int16_t box_w) {
  if (!time_str || time_str[0] == '\0') {
    return;
  }

  GFont num_font = fonts_get_system_font(VIEWER_NUM_FONT_KEY);
#if !VIEWER_USE_LECO_NUMS
  graphics_draw_text(ctx, time_str, num_font,
                     GRect(box_x, (int16_t)(y - FONT_GLYPH_TOP_OFFSET), box_w, VIEWER_EVENT_TIME_H + 4),
                     GTextOverflowModeTrailingEllipsis, GTextAlignmentCenter, NULL);
#else
  GFont sub_font = fonts_get_system_font(VIEWER_SUBTITLE_BOLD_KEY);

  // Extract leading digits + ':' (valid LECO characters) and trailing suffix (e.g. "AM"/"PM").
  char num_part[10];
  int num_len = 0;
  const char *p = time_str;
  while (*p != '\0' && ((*p >= '0' && *p <= '9') || *p == ':') &&
         num_len < (int)(sizeof(num_part) - 1)) {
    num_part[num_len++] = *p++;
  }
  num_part[num_len] = '\0';

  if (num_len == 0) {
    graphics_draw_text(ctx, time_str, sub_font,
                       GRect(box_x, y, box_w, VIEWER_EVENT_TIME_H + 4),
                       GTextOverflowModeTrailingEllipsis, GTextAlignmentCenter, NULL);
    return;
  }

  int16_t num_w = prv_measure_text_w(num_part, num_font, VIEWER_EVENT_TIME_H + 4);
  int16_t suf_w = (*p != '\0') ? prv_measure_text_w(p, sub_font, VIEWER_EVENT_TIME_H + 4) : 0;
  int16_t gap = (suf_w > 0) ? 1 : 0;
  int16_t total_w = num_w + gap + suf_w;
  int16_t start_x = box_x + (box_w - total_w) / 2;

  graphics_draw_text(ctx, num_part, num_font,
                     GRect(start_x, y, num_w + 2, VIEWER_EVENT_TIME_H + 4),
                     GTextOverflowModeTrailingEllipsis, GTextAlignmentLeft, NULL);
  if (suf_w > 0) {
    graphics_draw_text(ctx, p, sub_font,
                       GRect((int16_t)(start_x + num_w + gap), (int16_t)(y + 1),
                             suf_w + 2, VIEWER_EVENT_TIME_H + 4),
                       GTextOverflowModeTrailingEllipsis, GTextAlignmentLeft, NULL);
  }
#endif
}

// Draws the Rise (top) and Set (bottom) text blocks and connecting vertical line inside the ring.
static void prv_draw_event_interior(GContext *ctx, const DetailsRingGeometry *geom,
                                    int32_t reveal_t) {
  if (reveal_t <= 0) {
    return;
  }

#if defined(PBL_ROUND)
  int16_t r_clear = geom->r_inner - VIEWER_LINE_STROKE_WIDTH;
  if (r_clear < 10) r_clear = 10;
  int16_t inner_top = geom->center.y - r_clear;
  int16_t inner_bottom = geom->center.y + r_clear;
  int16_t text_w = (r_clear * 16) / 10;
  int16_t text_x = geom->center.x - text_w / 2;
#else
  int16_t inner_top = geom->inner_rect.origin.y + VIEWER_LINE_STROKE_WIDTH;
  int16_t inner_bottom = geom->inner_rect.origin.y + geom->inner_rect.size.h - VIEWER_LINE_STROKE_WIDTH;
  int16_t text_x = geom->inner_rect.origin.x + VIEWER_LINE_STROKE_WIDTH + 2;
  int16_t text_w = geom->inner_rect.size.w - 2 * VIEWER_LINE_STROKE_WIDTH - 4;
#endif

  const int16_t block_h = VIEWER_EVENT_LABEL_H + VIEWER_EVENT_TIME_H - FONT_GLYPH_TOP_OFFSET;
  const int16_t top_block_y = inner_top + VIEWER_EVENT_INNER_PAD_Y;
  const int16_t bottom_block_y = inner_bottom - VIEWER_EVENT_INNER_PAD_Y - block_h;

  const int16_t div_top = top_block_y + block_h + VIEWER_EVENT_DIVIDER_PAD_Y;
  const int16_t div_bottom = bottom_block_y - VIEWER_EVENT_DIVIDER_PAD_Y;

  // Vertical divider expands cleanly from its vertical midpoint.
  if (div_bottom > div_top) {
    int16_t mid_y = (div_top + div_bottom) / 2;
    int16_t half_len = (div_bottom - div_top) / 2;
    int16_t cur_half = (int16_t)(((int32_t)half_len * reveal_t + 32768) >> 16);
    if (cur_half > 0) {
      prv_draw_thick_vline(ctx, geom->center.x,
                           (int16_t)(mid_y - cur_half), (int16_t)(mid_y + cur_half),
                           VIEWER_LINE_STROKE_WIDTH);
    }
  }

  // Reveal rise/set text cleanly once past initial threshold.
  if (reveal_t < (DETAILS_NORM_MAX / 4)) {
    return;
  }

  graphics_context_set_text_color(ctx, LAYOUT_FOREGROUND);
  GFont label_font = fonts_get_system_font(VIEWER_SUBTITLE_BOLD_KEY);

  // Subtle inward settle during reveal
#if VIEWER_ANIMATIONS_ENABLED
  int32_t text_eased = details_math_ease_out((reveal_t - DETAILS_NORM_MAX / 4) * 4 / 3);
  int16_t settle_px = details_math_lerp(4, 0, text_eased);
#else
  int16_t settle_px = 0;
#endif

  // Top block: RISE + rise time (LECO numbers)
  int16_t rise_label_y = top_block_y - FONT_GLYPH_TOP_OFFSET - settle_px;
  int16_t rise_time_y = rise_label_y + VIEWER_EVENT_LABEL_H - 1;
  graphics_draw_text(ctx, s_content.grid_top_left, label_font,
                     GRect(text_x, rise_label_y, text_w, VIEWER_EVENT_LABEL_H + 4),
                     GTextOverflowModeTrailingEllipsis, GTextAlignmentCenter, NULL);
  prv_draw_leco_time_centered(ctx, s_content.grid_bottom_left, text_x, rise_time_y, text_w);

  // Bottom block: SET + set time (LECO numbers)
  int16_t set_label_y = bottom_block_y - FONT_GLYPH_TOP_OFFSET + settle_px;
  int16_t set_time_y = set_label_y + VIEWER_EVENT_LABEL_H - 1;
  graphics_draw_text(ctx, s_content.grid_top_right, label_font,
                     GRect(text_x, set_label_y, text_w, VIEWER_EVENT_LABEL_H + 4),
                     GTextOverflowModeTrailingEllipsis, GTextAlignmentCenter, NULL);
  prv_draw_leco_time_centered(ctx, s_content.grid_bottom_right, text_x, set_time_y, text_w);
}

static void prv_draw_page_event(GContext *ctx, GRect vp) {
  const DetailsRingGeometry geom = details_math_ring_geometry(vp, VIEWER_RING_WIDTH);

  prv_draw_ring_outline(ctx, &geom, VIEWER_RING_WIDTH, DETAILS_NORM_MAX);
  prv_draw_event_side_lines(ctx, &geom, VIEWER_RING_WIDTH);
  prv_draw_event_interior(ctx, &geom, DETAILS_NORM_MAX);

  // Progression circle with diameter equal to ring width
  const GPoint body_pt = details_math_ring_point(&geom, prv_get_rise_set_progress());
  graphics_context_set_fill_color(ctx, LAYOUT_FOREGROUND);
  graphics_fill_circle(ctx, body_pt, (uint16_t)(VIEWER_RING_WIDTH / 2));
}

// Draws the azimuth top ticks/label and altitude left ticks/label for Page 3.
// display_az_x16 is the active tracked azimuth in 1/16th-degree fixed point (scrolls ticks smoothly).
// live_horizon_y, live_body_y, and display_alt_deg allow live altitude tracking during transitions.
static void prv_draw_location_axes(GContext *ctx, const DetailsLocationLayout *loc,
                                   int32_t display_az_x16, int16_t live_horizon_y,
                                   int16_t live_body_y, int16_t display_alt_deg) {
  const GRect vp = loc->viewport;
  const GRect full_bounds = prv_get_full_window_bounds();
  GFont num_font = fonts_get_system_font(VIEWER_NUM_FONT_KEY);
  GFont sub_font = fonts_get_system_font(VIEWER_SUBTITLE_BOLD_KEY);

  graphics_context_set_stroke_color(ctx, LAYOUT_FOREGROUND);
  graphics_context_set_stroke_width(ctx, 1);

  // --- Top Azimuth Ticks (in position across full top width, actively scrolling) ---
  const int16_t top_y = vp.origin.y;
  const int16_t top_inset = details_math_round_chord_inset(
      full_bounds, (int16_t)(STATUS_BAR_LAYER_HEIGHT + VIEWER_LOC_TICK_MAJOR_LEN)) + 2;
  const int16_t az_left_x = vp.origin.x + top_inset;
  const int16_t az_right_x = vp.origin.x + vp.size.w - 1 - top_inset;

  const int16_t az_unit = VIEWER_LOC_AZ_UNITS_PER_TICK;
  const int16_t az_px = VIEWER_LOC_AZ_PIXELS_PER_TICK;
  const int16_t center_az_floor = (int16_t)(display_az_x16 >> 4);
  const int16_t half_az_deg = (int16_t)(((vp.size.w / 2) * az_unit) / az_px + az_unit * 2);
  int16_t first_az = (int16_t)(((center_az_floor - half_az_deg) / az_unit) * az_unit);
  if (first_az > center_az_floor - half_az_deg) {
    first_az -= az_unit;
  }

  for (int16_t deg = first_az; deg <= center_az_floor + half_az_deg; deg += az_unit) {
    int32_t d_az_x16 = ((int32_t)deg << 4) - display_az_x16;
    int16_t x = loc->body_x + (int16_t)((d_az_x16 * az_px) / ((int32_t)az_unit << 4));
    if (x < az_left_x || x > az_right_x) {
      continue;
    }
    int16_t norm_deg = deg % 360;
    if (norm_deg < 0) norm_deg += 360;
    bool is_major = (norm_deg % (az_unit * VIEWER_LOC_MAJOR_TICK_STEP)) == 0;
    int16_t len = is_major ? VIEWER_LOC_TICK_MAJOR_LEN : VIEWER_LOC_TICK_MINOR_LEN;
    graphics_draw_line(ctx, GPoint(x, top_y), GPoint(x, (int16_t)(top_y + len)));
  }

  // Top-center Azimuth label
  static const char *k_dirs[8] = {"N", "NE", "E", "SE", "S", "SW", "W", "NW"};
  int16_t display_az_int = (int16_t)((display_az_x16 >= 0) ? ((display_az_x16 + 8) >> 4)
                                                           : -(((-display_az_x16) + 8) >> 4));
  int16_t az_wrapped = display_az_int % 360;
  if (az_wrapped < 0) az_wrapped += 360;
  int dir_idx = ((az_wrapped + 22) / 45) % 8;
  int16_t az_label_y = top_y + VIEWER_LOC_TICK_MAJOR_LEN + 2;

  graphics_context_set_text_color(ctx, LAYOUT_FOREGROUND);
#if !VIEWER_USE_LECO_NUMS
  (void)sub_font;
  char az_full[16];
  snprintf(az_full, sizeof(az_full), "%d° %s", (int)az_wrapped, k_dirs[dir_idx]);
  graphics_draw_text(ctx, az_full, num_font,
                     GRect(vp.origin.x, (int16_t)(az_label_y - FONT_GLYPH_TOP_OFFSET),
                           vp.size.w, VIEWER_LOC_LABEL_H + 4),
                     GTextOverflowModeTrailingEllipsis, GTextAlignmentCenter, NULL);
#else
  char az_num[8];
  char az_suf[8];
  snprintf(az_num, sizeof(az_num), "%d", (int)az_wrapped);
  snprintf(az_suf, sizeof(az_suf), "° %s", k_dirs[dir_idx]);

  int16_t az_num_w = prv_measure_text_w(az_num, num_font, VIEWER_LOC_LABEL_H + 4);
  int16_t az_suf_w = prv_measure_text_w(az_suf, sub_font, VIEWER_LOC_LABEL_H + 4);
  int16_t az_total_w = az_num_w + az_suf_w;
  int16_t az_start_x = vp.origin.x + (vp.size.w - az_total_w) / 2;

  graphics_draw_text(ctx, az_num, num_font,
                     GRect(az_start_x, az_label_y, az_num_w + 2, VIEWER_LOC_LABEL_H + 4),
                     GTextOverflowModeTrailingEllipsis, GTextAlignmentLeft, NULL);
  graphics_draw_text(ctx, az_suf, sub_font,
                     GRect((int16_t)(az_start_x + az_num_w), (int16_t)(az_label_y + 1),
                           az_suf_w + 2, VIEWER_LOC_LABEL_H + 4),
                     GTextOverflowModeTrailingEllipsis, GTextAlignmentLeft, NULL);
#endif

  // --- Left Altitude Ticks (locked to live_horizon_y) ---
  const int16_t alt_unit = VIEWER_LOC_ALT_UNITS_PER_TICK;
  const int16_t alt_px = VIEWER_LOC_ALT_PIXELS_PER_TICK;
  const int16_t alt_min_y = vp.origin.y + VIEWER_LOC_TOP_LABEL_CLEARANCE - 4;
  const int16_t alt_max_y = vp.origin.y + vp.size.h - 4;

  for (int16_t alt = -90; alt <= 90; alt += alt_unit) {
    int16_t y = live_horizon_y - (int16_t)(((int32_t)alt * alt_px) / alt_unit);
    if (y < alt_min_y || y > alt_max_y) {
      continue;
    }
    int16_t edge_x = details_math_round_chord_inset(full_bounds, (int16_t)(y + STATUS_BAR_LAYER_HEIGHT));
    bool is_major = (alt == 0) || ((abs(alt) % (alt_unit * VIEWER_LOC_MAJOR_TICK_STEP)) == 0);
    int16_t len = is_major ? VIEWER_LOC_TICK_MAJOR_LEN : VIEWER_LOC_TICK_MINOR_LEN;
    graphics_draw_line(ctx, GPoint(edge_x, y), GPoint((int16_t)(edge_x + len), y));
  }

  // Left Altitude label
  int16_t label_center_y = live_body_y;
  int16_t min_label_cy = vp.origin.y + VIEWER_LOC_TOP_LABEL_CLEARANCE + VIEWER_LOC_LABEL_H / 2;
  int16_t max_label_cy = vp.origin.y + vp.size.h - VIEWER_LOC_BOTTOM_CLEARANCE - VIEWER_LOC_LABEL_H / 2;
  if (label_center_y < min_label_cy) label_center_y = min_label_cy;
  if (label_center_y > max_label_cy) label_center_y = max_label_cy;

  // Nudge slightly off the horizon line if overlapping it directly
  if (abs(label_center_y - live_horizon_y) < (VIEWER_LOC_LABEL_H / 2 + VIEWER_LINE_STROKE_WIDTH)) {
    if (display_alt_deg >= 0 && (live_horizon_y - VIEWER_LOC_LABEL_H / 2 - VIEWER_LINE_STROKE_WIDTH - 2) >= min_label_cy) {
      label_center_y = live_horizon_y - VIEWER_LOC_LABEL_H / 2 - VIEWER_LINE_STROKE_WIDTH - 2;
    } else if ((live_horizon_y + VIEWER_LOC_LABEL_H / 2 + VIEWER_LINE_STROKE_WIDTH + 2) <= max_label_cy) {
      label_center_y = live_horizon_y + VIEWER_LOC_LABEL_H / 2 + VIEWER_LINE_STROKE_WIDTH + 2;
    }
  }

  int16_t alt_edge_x = details_math_round_chord_inset(
      full_bounds, (int16_t)(label_center_y + STATUS_BAR_LAYER_HEIGHT));
  int16_t alt_text_x = alt_edge_x + VIEWER_LOC_TICK_MAJOR_LEN + 3;
  int16_t alt_text_y = label_center_y - VIEWER_LOC_LABEL_H / 2;

#if !VIEWER_USE_LECO_NUMS
  char alt_full[12];
  if (display_alt_deg > 0) {
    snprintf(alt_full, sizeof(alt_full), "+%d°", (int)display_alt_deg);
  } else {
    snprintf(alt_full, sizeof(alt_full), "%d°", (int)display_alt_deg);
  }
  int16_t alt_total_w = prv_measure_text_w(alt_full, num_font, VIEWER_LOC_LABEL_H + 4);

  graphics_context_set_fill_color(ctx, LAYOUT_BACKGROUND);
  graphics_fill_rect(ctx, GRect(alt_text_x - 1, alt_text_y,
                                alt_total_w + 3, VIEWER_LOC_LABEL_H + 2), 0, GCornerNone);
  graphics_context_set_text_color(ctx, LAYOUT_FOREGROUND);
  graphics_draw_text(ctx, alt_full, num_font,
                     GRect(alt_text_x, (int16_t)(alt_text_y - FONT_GLYPH_TOP_OFFSET),
                           alt_total_w + 4, VIEWER_LOC_LABEL_H + 4),
                     GTextOverflowModeTrailingEllipsis, GTextAlignmentLeft, NULL);
#else
  const char *alt_sign = (display_alt_deg > 0) ? "+" : ((display_alt_deg < 0) ? "-" : "");
  char alt_num[8];
  snprintf(alt_num, sizeof(alt_num), "%d", (int)abs(display_alt_deg));
  const char *alt_deg_sym = "°";

  int16_t sign_w = prv_measure_text_w(alt_sign, sub_font, VIEWER_LOC_LABEL_H + 4);
  int16_t alt_num_w = prv_measure_text_w(alt_num, num_font, VIEWER_LOC_LABEL_H + 4);
  int16_t deg_w = prv_measure_text_w(alt_deg_sym, sub_font, VIEWER_LOC_LABEL_H + 4);
  int16_t alt_total_w = sign_w + alt_num_w + deg_w;

  // Clear compact black backing behind label so horizon/dots never obscure digits
  graphics_context_set_fill_color(ctx, LAYOUT_BACKGROUND);
  graphics_fill_rect(ctx, GRect(alt_text_x - 1, alt_text_y,
                                alt_total_w + 3, VIEWER_LOC_LABEL_H + 2), 0, GCornerNone);

  graphics_context_set_text_color(ctx, LAYOUT_FOREGROUND);
  int16_t cursor_x = alt_text_x;
  if (sign_w > 0) {
    graphics_draw_text(ctx, alt_sign, sub_font,
                       GRect(cursor_x, (int16_t)(alt_text_y + 1), sign_w + 2, VIEWER_LOC_LABEL_H + 4),
                       GTextOverflowModeTrailingEllipsis, GTextAlignmentLeft, NULL);
    cursor_x += sign_w;
  }
  graphics_draw_text(ctx, alt_num, num_font,
                     GRect(cursor_x, alt_text_y, alt_num_w + 2, VIEWER_LOC_LABEL_H + 4),
                     GTextOverflowModeTrailingEllipsis, GTextAlignmentLeft, NULL);
  cursor_x += alt_num_w;
  graphics_draw_text(ctx, alt_deg_sym, sub_font,
                     GRect(cursor_x, (int16_t)(alt_text_y - 2), deg_w + 2, VIEWER_LOC_LABEL_H + 4),
                     GTextOverflowModeTrailingEllipsis, GTextAlignmentLeft, NULL);
#endif
}

static void prv_draw_static_trajectory_dots(GContext *ctx, const DetailsLocationLayout *loc) {
  const GRect vp = loc->viewport;
  const int16_t r = VIEWER_LOC_DOT_RADIUS;
  if (r <= 0) {
    return;
  }
  graphics_context_set_fill_color(ctx, LAYOUT_FOREGROUND);

  for (int i = 0; i < DETAILS_TRAJECTORY_POINTS_EACH; ++i) {
    GPoint past_pt = details_math_project_sky_delta(
        loc, s_content.trajectory_past[i].d_az_deg, s_content.trajectory_past[i].d_alt_deg);
    if (past_pt.x >= vp.origin.x - r && past_pt.x <= vp.origin.x + vp.size.w + r &&
        past_pt.y >= vp.origin.y - r && past_pt.y <= vp.origin.y + vp.size.h + r) {
      graphics_fill_circle(ctx, past_pt, (uint16_t)r);
    }

    GPoint fut_pt = details_math_project_sky_delta(
        loc, s_content.trajectory_future[i].d_az_deg, s_content.trajectory_future[i].d_alt_deg);
    if (fut_pt.x >= vp.origin.x - r && fut_pt.x <= vp.origin.x + vp.size.w + r &&
        fut_pt.y >= vp.origin.y - r && fut_pt.y <= vp.origin.y + vp.size.h + r) {
      graphics_fill_circle(ctx, fut_pt, (uint16_t)r);
    }
  }
}

#if VIEWER_ANIMATIONS_ENABLED
// Computes the azimuth scroll distance (degrees) so all past dots start ahead of the body.
static int16_t prv_get_az_scroll_deg(void) {
  int16_t scroll_deg = VIEWER_ANIM_23_AZ_SCROLL_DEG;
  if (s_content.has_trajectory) {
    for (int i = 0; i < DETAILS_TRAJECTORY_POINTS_EACH; ++i) {
      int16_t past_span = (int16_t)(abs(s_content.trajectory_past[i].d_az_deg) + 16);
      if (past_span > scroll_deg) {
        scroll_deg = past_span;
      }
    }
  }
  return scroll_deg;
}

// Draws animated trajectory dots:
// - Past ("prev") dots scroll in the sky frame and appear as soon as the body passes their X.
// - Future ("next") dots appear sequentially outwards once the body circle is in place.
static void prv_draw_animated_trajectory_dots(GContext *ctx,
                                              const DetailsLocationLayout *loc,
                                              int32_t display_az_x16,
                                              int16_t live_horizon_y,
                                              int16_t gate_x,
                                              bool allow_past,
                                              const int32_t future_prog[DETAILS_TRAJECTORY_POINTS_EACH]) {
  const GRect vp = loc->viewport;
  const int16_t r_full = VIEWER_LOC_DOT_RADIUS;
  if (r_full <= 0) {
    return;
  }

  const int16_t az_unit = VIEWER_LOC_AZ_UNITS_PER_TICK;
  const int16_t az_px = VIEWER_LOC_AZ_PIXELS_PER_TICK;
  const int16_t alt_unit = VIEWER_LOC_ALT_UNITS_PER_TICK;
  const int16_t alt_px = VIEWER_LOC_ALT_PIXELS_PER_TICK;

  graphics_context_set_fill_color(ctx, LAYOUT_FOREGROUND);

  // Past dots: appear once scrolled past the body's horizontal gate_x
  if (allow_past) {
    for (int i = 0; i < DETAILS_TRAJECTORY_POINTS_EACH; ++i) {
      int32_t dot_az_x16 = ((int32_t)(loc->center_az_deg + s_content.trajectory_past[i].d_az_deg)) << 4;
      int32_t rel_az_x16 = dot_az_x16 - display_az_x16;
      int16_t x = loc->body_x + (int16_t)((rel_az_x16 * az_px) / ((int32_t)az_unit << 4));
      if (x > gate_x) {
        continue;
      }
      int16_t dot_alt = (int16_t)(loc->body_alt_deg + s_content.trajectory_past[i].d_alt_deg);
      int16_t y = live_horizon_y - (int16_t)(((int32_t)dot_alt * alt_px) / alt_unit);
      if (x >= vp.origin.x - r_full && x <= vp.origin.x + vp.size.w + r_full &&
          y >= vp.origin.y - r_full && y <= vp.origin.y + vp.size.h + r_full) {
        graphics_fill_circle(ctx, GPoint(x, y), (uint16_t)r_full);
      }
    }
  }

  // Future ("next") dots: appear sequentially outwards once body circle is in place
  for (int i = 0; i < DETAILS_TRAJECTORY_POINTS_EACH; ++i) {
    int32_t t = future_prog[i];
    if (t <= 0) {
      continue;
    }
    int16_t r = (int16_t)(((int32_t)r_full * t + 32768) >> 16);
    if (r == 0 && t >= (DETAILS_NORM_MAX / 4)) {
      r = 1;
    }
    if (r <= 0) {
      continue;
    }
    GPoint fut_pt = details_math_project_sky_delta(
        loc, s_content.trajectory_future[i].d_az_deg, s_content.trajectory_future[i].d_alt_deg);
    if (fut_pt.x >= vp.origin.x - r && fut_pt.x <= vp.origin.x + vp.size.w + r &&
        fut_pt.y >= vp.origin.y - r && fut_pt.y <= vp.origin.y + vp.size.h + r) {
      graphics_fill_circle(ctx, fut_pt, (uint16_t)r);
    }
  }
}

// Computes the live altitude reading matching the circle's current vertical position relative
// to the shifting horizon, blending cleanly onto exact s_content.altitude_deg on arrival.
static int16_t prv_compute_live_altitude_deg(const DetailsLocationLayout *loc,
                                             int16_t live_horizon_y,
                                             int16_t cur_body_y,
                                             int32_t circle_t) {
  if (circle_t >= DETAILS_NORM_MAX) {
    return loc->body_alt_deg;
  }
  int32_t raw_alt = ((int32_t)(live_horizon_y - cur_body_y) * VIEWER_LOC_ALT_UNITS_PER_TICK) /
                    VIEWER_LOC_ALT_PIXELS_PER_TICK;
  int32_t end_raw_alt = ((int32_t)(loc->horizon_y - loc->body_y) * VIEWER_LOC_ALT_UNITS_PER_TICK) /
                        VIEWER_LOC_ALT_PIXELS_PER_TICK;
  int16_t err = (int16_t)(loc->body_alt_deg - end_raw_alt);
  int32_t alt = raw_alt + details_math_lerp(0, err, circle_t);
  if (alt > 90) alt = 90;
  if (alt < -90) alt = -90;
  return (int16_t)alt;
}
// Returns signed U-curve sag: inverted (upward arch) if the body is descending
// from a higher previous-hour trajectory point so it flows naturally into the path.
static int16_t prv_get_u_sag_px(void) {
  if (s_content.has_trajectory && s_content.trajectory_past[0].d_alt_deg > 0) {
    return (int16_t)(-VIEWER_U_PATH_SAG_PX);
  }
  return VIEWER_U_PATH_SAG_PX;
}
#endif

static void prv_draw_page_location(GContext *ctx, GRect vp) {
  const DetailsLocationLayout loc = details_math_location_layout(
      vp, s_content.azimuth_deg, s_content.altitude_deg);

  // Horizon line
  if (loc.horizon_y >= vp.origin.y && loc.horizon_y < vp.origin.y + vp.size.h) {
    prv_draw_thick_hline(ctx, vp.origin.x, (int16_t)(vp.origin.x + vp.size.w - 1),
                         loc.horizon_y, VIEWER_LINE_STROKE_WIDTH);
  }

  // Trajectory dots (bodies only)
  if (s_content.has_trajectory) {
    prv_draw_static_trajectory_dots(ctx, &loc);
  }

  // Ticks and labels (drawn before body circle so circle stays topmost)
  prv_draw_location_axes(ctx, &loc, ((int32_t)loc.center_az_deg) << 4,
                         loc.horizon_y, loc.body_y, loc.body_alt_deg);

  // Body circle (topmost layer)
  graphics_context_set_fill_color(ctx, LAYOUT_FOREGROUND);
  graphics_fill_circle(ctx, GPoint(loc.body_x, loc.body_y), VIEWER_LOC_BODY_RADIUS);
}

// --- Transition Renderers ---
#if VIEWER_ANIMATIONS_ENABLED
static void prv_draw_transition_12(GContext *ctx, GRect vp) {
  const int32_t t_ms = s_transition_ms;
  const DetailsRingGeometry geom = details_math_ring_geometry(vp, VIEWER_RING_WIDTH);
  const int32_t ring_prog = prv_get_rise_set_progress();
  const GSize img_size = prv_get_image_size();

  // 1. Page 1 text slides away quickly at the start
  int32_t p1_text_t = details_math_ease_out(
      details_math_sub_progress(t_ms, 0, VIEWER_ANIM_12_P1_TEXT_DUR_MS));
  if (p1_text_t < DETAILS_NORM_MAX) {
    prv_draw_visual_text(ctx, vp, details_math_lerp(0, 40, p1_text_t));
  }

  // 2. Ring moves in from all edges simultaneously, with 3 & 9 o'clock horizon lines
  int32_t ring_t = details_math_ease_out(
      details_math_sub_progress(t_ms, VIEWER_ANIM_12_RING_DELAY_MS, VIEWER_ANIM_12_RING_DUR_MS));
  if (ring_t > 0) {
    int16_t inset = details_math_lerp(0, VIEWER_RING_WIDTH, ring_t);
    prv_draw_ring_outline(ctx, &geom, inset, DETAILS_NORM_MAX);
    prv_draw_event_side_lines(ctx, &geom, inset);
  }

  // 3. Page 2 rise/set text & vertical divider reveal inside ring
  int32_t text_t = details_math_ease_out(
      details_math_sub_progress(t_ms, VIEWER_ANIM_12_TEXT_DELAY_MS, VIEWER_ANIM_12_TEXT_DUR_MS));
  prv_draw_event_interior(ctx, &geom, text_t);

  // 4. Image replaced by equal-sized white circle, spiraling clockwise out and
  //    overshooting strictly along the ring track by VIEWER_ANIM_12_OVERSHOOT_PX.
  if (t_ms == 0) {
    prv_draw_body_image_centered(ctx, vp);
  } else {
    int32_t circle_raw = details_math_sub_progress(
        t_ms, VIEWER_ANIM_12_CIRCLE_DELAY_MS, VIEWER_ANIM_12_CIRCLE_DUR_MS);
    int32_t scale_raw = details_math_sub_progress(
        t_ms, VIEWER_ANIM_12_CIRCLE_DELAY_MS, VIEWER_ANIM_12_SCALE_DUR_MS);

    GPoint circle_pos;
    int32_t scale_u;
    if (s_transition_reverse) {
      // 2 -> 1 reverse: smooth ease-in-out directly along the spiral arc (zero overshoot).
      int32_t pos_u = details_math_ease_in_out(circle_raw);
      GPoint ring_target = details_math_ring_point(&geom, ring_prog);
      circle_pos = details_math_spiral_arc_point(
          geom.center, ring_target, pos_u, VIEWER_SPIRAL_SWEEP_DEG);
      scale_u = details_math_ease_in_out(scale_raw);
    } else {
      // 1 -> 2 forward: spiral out with back-out overshoot strictly along the ring track.
      int32_t pos_u = details_math_ease_out_back(circle_raw, VIEWER_EASE_BACK_OUT_S_MILLI);
      circle_pos = details_math_spiral_to_ring_point(
          &geom, ring_prog, pos_u, VIEWER_SPIRAL_SWEEP_DEG,
          VIEWER_ANIM_12_OVERSHOOT_PX, VIEWER_EASE_BACK_OUT_S_MILLI);
      scale_u = details_math_ease_out(scale_raw);
    }
    int16_t start_r = img_size.w / 2;
    int16_t end_r = VIEWER_RING_WIDTH / 2;
    int16_t cur_r = details_math_lerp(start_r, end_r, scale_u);
    if (cur_r < 1) cur_r = 1;

    graphics_context_set_fill_color(ctx, LAYOUT_FOREGROUND);
    graphics_fill_circle(ctx, circle_pos, (uint16_t)cur_r);
  }
}

static void prv_draw_transition_23(GContext *ctx, GRect vp) {
  const int32_t t_ms = s_transition_ms;
  const DetailsRingGeometry geom = details_math_ring_geometry(vp, VIEWER_RING_WIDTH);
  const DetailsLocationLayout loc = details_math_location_layout(
      vp, s_content.azimuth_deg, s_content.altitude_deg);
  const GPoint p2_pos = details_math_ring_point(&geom, prv_get_rise_set_progress());
  const GPoint p3_pos = GPoint(loc.body_x, loc.body_y);

  // 1. Page 2 interior text collapses quickly as the ring begins to shrink
  int32_t p2_text_hide = details_math_sub_progress(t_ms, 0, VIEWER_ANIM_23_P2_TEXT_DUR_MS);
  if (p2_text_hide < DETAILS_NORM_MAX) {
    prv_draw_event_interior(ctx, &geom, DETAILS_NORM_MAX - p2_text_hide);
  }

  // 2. Ring shrinks into the center
  int32_t ring_shrink_t = details_math_ease_in_out(
      details_math_sub_progress(t_ms, VIEWER_ANIM_23_RING_DELAY_MS, VIEWER_ANIM_23_RING_DUR_MS));
  if (ring_shrink_t < DETAILS_NORM_MAX) {
    prv_draw_ring_outline(ctx, &geom, VIEWER_RING_WIDTH, DETAILS_NORM_MAX - ring_shrink_t);
  }

  // 3. 3 & 9 o'clock lines connect in the center while shifting vertically to horizon_y
  int32_t hor_t = details_math_ease_in_out(
      details_math_sub_progress(t_ms, VIEWER_ANIM_23_HORIZON_DELAY_MS, VIEWER_ANIM_23_HORIZON_DUR_MS));
  int16_t hor_y = details_math_lerp(geom.center.y, loc.horizon_y, hor_t);
  if (hor_y >= vp.origin.y && hor_y < vp.origin.y + vp.size.h) {
    int16_t left_end = details_math_lerp(geom.left_inner_x, geom.center.x, hor_t);
    int16_t right_start = details_math_lerp(geom.right_inner_x, geom.center.x, hor_t);
    prv_draw_thick_hline(ctx, geom.left_outer_x, left_end, hor_y, VIEWER_LINE_STROKE_WIDTH);
    prv_draw_thick_hline(ctx, right_start, geom.right_outer_x, hor_y, VIEWER_LINE_STROKE_WIDTH);
  }

  // 4. Circle follows U-shape path (inverted arch if descending from previous hour)
  int32_t circle_t = details_math_ease_in_out(
      details_math_sub_progress(t_ms, VIEWER_ANIM_23_CIRCLE_DELAY_MS, VIEWER_ANIM_23_CIRCLE_DUR_MS));
  GPoint cur_pos = details_math_u_bezier_point(p2_pos, p3_pos, vp, prv_get_u_sag_px(), circle_t);
  int16_t cur_r = details_math_lerp(VIEWER_RING_WIDTH / 2, VIEWER_LOC_BODY_RADIUS, circle_t);
  if (cur_r < 1) cur_r = 1;

  // Compute live scrolling azimuth & live altitude tracking the body
  const int16_t scroll_deg = prv_get_az_scroll_deg();
  int32_t az_offset_x16 = details_math_lerp((int16_t)(scroll_deg << 4), 0, circle_t);
  int32_t display_az_x16 = (((int32_t)loc.center_az_deg) << 4) - az_offset_x16;
  int16_t live_alt_deg = prv_compute_live_altitude_deg(&loc, hor_y, cur_pos.y, circle_t);

  // 5. Trajectory dots: past dots appear as body passes their X; future dots pop in sequentially once landed
  if (s_content.has_trajectory) {
    int32_t future_prog[DETAILS_TRAJECTORY_POINTS_EACH];
    for (int i = 0; i < DETAILS_TRAJECTORY_POINTS_EACH; ++i) {
      int32_t delay = VIEWER_ANIM_23_NEXT_DELAY_MS + i * VIEWER_ANIM_23_NEXT_STAGGER_MS;
      future_prog[i] = details_math_ease_out(
          details_math_sub_progress(t_ms, delay, VIEWER_ANIM_23_NEXT_DUR_MS));
    }
    int16_t gate_x = (cur_pos.x < loc.body_x) ? cur_pos.x : loc.body_x;
    prv_draw_animated_trajectory_dots(ctx, &loc, display_az_x16, hor_y, gate_x,
                                      circle_t > 0, future_prog);
  }

  // 6. Azimuth & altitude ticks already in position, actively scrolling & updating live
  if (t_ms >= VIEWER_ANIM_23_AXES_SHOW_MS) {
    prv_draw_location_axes(ctx, &loc, display_az_x16, hor_y, cur_pos.y, live_alt_deg);
  }

  // 7. Draw body circle LAST so it is always the topmost layer above text backgrounds
  graphics_context_set_fill_color(ctx, LAYOUT_FOREGROUND);
  graphics_fill_circle(ctx, cur_pos, (uint16_t)cur_r);
}

// Direct 1 -> 3 transition for constellations (which skip Page 2).
static void prv_draw_transition_13(GContext *ctx, GRect vp) {
  const int32_t t_ms = s_transition_ms;
  const DetailsLocationLayout loc = details_math_location_layout(
      vp, s_content.azimuth_deg, s_content.altitude_deg);
  const GPoint center = GPoint(vp.origin.x + vp.size.w / 2, vp.origin.y + vp.size.h / 2);
  const GPoint p3_pos = GPoint(loc.body_x, loc.body_y);
  const GSize img_size = prv_get_image_size();

  // 1. Page 1 text slides away quickly
  int32_t p1_text_t = details_math_ease_out(
      details_math_sub_progress(t_ms, 0, VIEWER_ANIM_13_P1_TEXT_DUR_MS));
  if (p1_text_t < DETAILS_NORM_MAX) {
    prv_draw_visual_text(ctx, vp, details_math_lerp(0, 40, p1_text_t));
  }

  // 2. Horizon line extends inward from left and right edges to meet in the center
  int32_t hor_t = details_math_ease_in_out(
      details_math_sub_progress(t_ms, VIEWER_ANIM_13_HORIZON_DELAY_MS, VIEWER_ANIM_13_HORIZON_DUR_MS));
  if (hor_t > 0 && loc.horizon_y >= vp.origin.y && loc.horizon_y < vp.origin.y + vp.size.h) {
    int16_t left_end = details_math_lerp(vp.origin.x, center.x, hor_t);
    int16_t right_start = details_math_lerp(vp.origin.x + vp.size.w - 1, center.x, hor_t);
    prv_draw_thick_hline(ctx, vp.origin.x, left_end, loc.horizon_y, VIEWER_LINE_STROKE_WIDTH);
    prv_draw_thick_hline(ctx, right_start, (int16_t)(vp.origin.x + vp.size.w - 1),
                         loc.horizon_y, VIEWER_LINE_STROKE_WIDTH);
  }

  // 3. Circle eases along U-shape path to Page 3 position
  int32_t circle_t = details_math_ease_in_out(
      details_math_sub_progress(t_ms, VIEWER_ANIM_13_CIRCLE_DELAY_MS, VIEWER_ANIM_13_CIRCLE_DUR_MS));
  GPoint cur_pos = details_math_u_bezier_point(center, p3_pos, vp, prv_get_u_sag_px(), circle_t);

  const int16_t scroll_deg = prv_get_az_scroll_deg();
  int32_t az_offset_x16 = details_math_lerp((int16_t)(scroll_deg << 4), 0, circle_t);
  int32_t display_az_x16 = (((int32_t)loc.center_az_deg) << 4) - az_offset_x16;
  int16_t live_alt_deg = prv_compute_live_altitude_deg(&loc, loc.horizon_y, cur_pos.y, circle_t);

  // 4. Trajectory dots (if supplied)
  if (s_content.has_trajectory) {
    int32_t future_prog[DETAILS_TRAJECTORY_POINTS_EACH];
    for (int i = 0; i < DETAILS_TRAJECTORY_POINTS_EACH; ++i) {
      int32_t delay = VIEWER_ANIM_13_NEXT_DELAY_MS + i * VIEWER_ANIM_13_NEXT_STAGGER_MS;
      future_prog[i] = details_math_ease_out(
          details_math_sub_progress(t_ms, delay, VIEWER_ANIM_13_NEXT_DUR_MS));
    }
    int16_t gate_x = (cur_pos.x < loc.body_x) ? cur_pos.x : loc.body_x;
    prv_draw_animated_trajectory_dots(ctx, &loc, display_az_x16, loc.horizon_y, gate_x,
                                      circle_t > 0, future_prog);
  }

  // 5. Azimuth & altitude ticks already in position, actively scrolling & updating live
  if (t_ms >= VIEWER_ANIM_13_AXES_SHOW_MS) {
    prv_draw_location_axes(ctx, &loc, display_az_x16, loc.horizon_y, cur_pos.y, live_alt_deg);
  }

  // 6. Body circle / image LAST so it is always the topmost layer
  if (t_ms == 0) {
    prv_draw_body_image_centered(ctx, vp);
  } else {
    int16_t cur_r = details_math_lerp(img_size.w / 2, VIEWER_LOC_BODY_RADIUS, circle_t);
    if (cur_r < 1) cur_r = 1;
    graphics_context_set_fill_color(ctx, LAYOUT_FOREGROUND);
    graphics_fill_circle(ctx, cur_pos, (uint16_t)cur_r);
  }
}
#endif

static void prv_canvas_update_proc(Layer *layer, GContext *ctx) {
  const GRect vp = layer_get_bounds(layer);

  // Solid black background
  graphics_context_set_fill_color(ctx, LAYOUT_BACKGROUND);
  graphics_fill_rect(ctx, vp, 0, GCornerNone);

#if VIEWER_ANIMATIONS_ENABLED
  if (s_transition_type == TRANSITION_1_TO_2) {
    prv_draw_transition_12(ctx, vp);
    return;
  }
  if (s_transition_type == TRANSITION_2_TO_3) {
    prv_draw_transition_23(ctx, vp);
    return;
  }
  if (s_transition_type == TRANSITION_1_TO_3) {
    prv_draw_transition_13(ctx, vp);
    return;
  }
#endif

  switch (s_current_page) {
    case VIEWER_PAGE_VISUAL:
      prv_draw_page_visual(ctx, vp);
      break;
    case VIEWER_PAGE_EVENT:
      prv_draw_page_event(ctx, vp);
      break;
    case VIEWER_PAGE_LOCATION:
      prv_draw_page_location(ctx, vp);
      break;
    default:
      prv_draw_page_visual(ctx, vp);
      break;
  }
}

// --- Input Handlers ---

static ViewerPage prv_effective_page(void) {
  return (s_transition_type != TRANSITION_NONE) ? s_target_page : s_current_page;
}

static void prv_up_click_handler(ClickRecognizerRef recognizer, void *context) {
  (void)recognizer;
  (void)context;
  if (s_is_loading) {
    return;
  }

  ViewerPage page = prv_effective_page();
  if (page == VIEWER_PAGE_LOCATION) {
    prv_start_page_transition(prv_is_constellation() ? VIEWER_PAGE_VISUAL : VIEWER_PAGE_EVENT);
  } else if (page == VIEWER_PAGE_EVENT) {
    prv_start_page_transition(VIEWER_PAGE_VISUAL);
  }
}

static void prv_down_click_handler(ClickRecognizerRef recognizer, void *context) {
  (void)recognizer;
  (void)context;
  if (s_is_loading) {
    return;
  }

  ViewerPage page = prv_effective_page();
  if (page == VIEWER_PAGE_VISUAL) {
    prv_start_page_transition(prv_is_constellation() ? VIEWER_PAGE_LOCATION : VIEWER_PAGE_EVENT);
  } else if (page == VIEWER_PAGE_EVENT) {
    prv_start_page_transition(VIEWER_PAGE_LOCATION);
  }
}

static void prv_select_click_handler(ClickRecognizerRef recognizer, void *context) {
  (void)recognizer;
  (void)context;
  if (s_is_loading) {
    return;
  }

  if (prv_effective_page() == VIEWER_PAGE_EVENT && !prv_is_constellation()) {
    body_events_show(&s_content);
  } else {
    options_menu_show();
  }
}

#if !defined(PBL_PLATFORM_APLITE)
static void prv_back_click_handler(ClickRecognizerRef recognizer, void *context) {
  (void)recognizer;
  (void)context;
  window_stack_pop(true);
}
#endif

static void prv_click_config_provider(void *context) {
  (void)context;
  window_single_click_subscribe(BUTTON_ID_UP, prv_up_click_handler);
  window_single_click_subscribe(BUTTON_ID_DOWN, prv_down_click_handler);
  window_single_click_subscribe(BUTTON_ID_SELECT, prv_select_click_handler);
#if !defined(PBL_PLATFORM_APLITE)
  if (!s_pdc_transition) {
    window_single_click_subscribe(BUTTON_ID_BACK, prv_back_click_handler);
  }
#endif
}

// --- Window Lifecycle ---

static void prv_window_load(Window *window) {
  Layer *window_layer = window_get_root_layer(window);
  const GRect bounds = layer_get_bounds(window_layer);

  s_status_layer = status_bar_layer_create();
  status_bar_layer_set_colors(s_status_layer, LAYOUT_BACKGROUND, LAYOUT_FOREGROUND);
  layer_add_child(window_layer, status_bar_layer_get_layer(s_status_layer));

  const GRect canvas_frame = GRect(bounds.origin.x,
                                   bounds.origin.y + STATUS_BAR_LAYER_HEIGHT,
                                   bounds.size.w,
                                   bounds.size.h - STATUS_BAR_LAYER_HEIGHT);
  s_canvas_layer = layer_create(canvas_frame);
  layer_set_update_proc(s_canvas_layer, prv_canvas_update_proc);
  layer_add_child(window_layer, s_canvas_layer);

  window_set_click_config_provider(window, prv_click_config_provider);

  prv_load_image();
  s_current_page = VIEWER_PAGE_VISUAL;
  s_target_page = VIEWER_PAGE_VISUAL;
  s_transition_type = TRANSITION_NONE;

#if !defined(PBL_PLATFORM_APLITE)
  if (s_pdc_transition_res_id != 0) {
    s_pdc_transition = pdc_transition_create(window, s_pdc_transition_res_id);
    if (s_pdc_transition) {
      pdc_transition_set_click_config(s_pdc_transition, prv_click_config_provider, NULL);
    }
  }
#endif
}

static void prv_window_unload(Window *window) {
  (void)window;
#if !defined(PBL_PLATFORM_APLITE)
  if (s_pdc_transition) {
    pdc_transition_destroy(s_pdc_transition);
    s_pdc_transition = NULL;
  }
  s_pdc_transition_res_id = 0;
#endif
  prv_cancel_transition(false);
  prv_destroy_images();

  if (s_canvas_layer) {
    layer_destroy(s_canvas_layer);
    s_canvas_layer = NULL;
  }
  if (s_status_layer) {
    status_bar_layer_destroy(s_status_layer);
    s_status_layer = NULL;
  }
}

// --- Public API ---

void details_init(void) {
  if (s_window) {
    return;
  }

  bodymsg_init();

  prv_set_loading_content(-1);
  s_is_loading = false;
  s_current_page = VIEWER_PAGE_VISUAL;
  s_target_page = VIEWER_PAGE_VISUAL;
  s_transition_type = TRANSITION_NONE;
  s_transition_anim = NULL;

  s_window = window_create();
  window_set_background_color(s_window, LAYOUT_BACKGROUND);
  window_set_window_handlers(s_window, (WindowHandlers){
    .load = prv_window_load,
    .unload = prv_window_unload,
  });
}

void details_deinit(void) {
  if (!s_window) {
    return;
  }

  prv_cancel_transition(false);
  window_stack_remove(s_window, false);
  window_destroy(s_window);
  s_window = NULL;
  s_canvas_layer = NULL;
  s_status_layer = NULL;
  s_pdc_image = NULL;
  s_bitmap_image = NULL;

  body_events_deinit();
  bodymsg_deinit();
}

void details_show(const DetailsContent *content) {
  if (!s_window) {
    details_init();
  }

  if (content) {
    s_content = *content;
#ifdef DEMO_MODE
    prv_apply_demo_mode(&s_content);
#endif
    prv_localize_phase_text(&s_content);

    s_is_loading = false;
  }

  // If constellation loaded while somehow on Page 2, reset to Page 1
  if (prv_is_constellation() && s_current_page == VIEWER_PAGE_EVENT) {
    prv_cancel_transition(false);
    s_current_page = VIEWER_PAGE_VISUAL;
    s_target_page = VIEWER_PAGE_VISUAL;
  }

  if (window_stack_contains_window(s_window)) {
    prv_load_image();
    if (s_canvas_layer) {
      layer_mark_dirty(s_canvas_layer);
    }
  } else {
#if !defined(PBL_PLATFORM_APLITE)
    window_stack_push(s_window, s_pdc_transition_res_id == 0);
#else
    window_stack_push(s_window, true);
#endif
  }
}

static void prv_show_body_internal(int body_id, uint32_t pdc_res_id) {
#if !defined(PBL_PLATFORM_APLITE)
  s_pdc_transition_res_id = pdc_res_id;
#else
  (void)pdc_res_id;
#endif

  if (!s_window) {
    details_init();
  }

#ifdef DEMO_MODE
  DetailsContent demo;
  memset(&demo, 0, sizeof(demo));
  demo.body_id = body_id;
  demo.rise_hour = DETAILS_TIME_INVALID;
  demo.rise_minute = DETAILS_TIME_INVALID;
  demo.set_hour = DETAILS_TIME_INVALID;
  demo.set_minute = DETAILS_TIME_INVALID;
  prv_apply_demo_mode(&demo);
  details_show(&demo);
  return;
#endif

  if (bodymsg_request_body(body_id)) {
    prv_cancel_transition(false);
    prv_set_loading_content(body_id);
    s_is_loading = true;
    s_current_page = VIEWER_PAGE_VISUAL;
    s_target_page = VIEWER_PAGE_VISUAL;
    window_stack_push(s_window, pdc_res_id == 0);
  } else {
#if !defined(PBL_PLATFORM_APLITE)
    s_pdc_transition_res_id = 0;
#endif
    HUBBLE_LOG(APP_LOG_LEVEL_ERROR, "Failed to request body data for ID %d", body_id);
  }
}

void details_show_body(int body_id) {
  prv_show_body_internal(body_id, 0);
}

#if !defined(PBL_PLATFORM_APLITE)
void details_show_body_with_transition(int body_id, uint32_t pdc_res_id) {
  prv_show_body_internal(body_id, pdc_res_id);
}
#endif

void details_hide(void) {
  if (s_window) {
    prv_cancel_transition(false);
    window_stack_remove(s_window, true);
    window_destroy(s_window);
    s_window = NULL;
  }
}

const DetailsContent* details_get_current_content(void) {
  return &s_content;
}
