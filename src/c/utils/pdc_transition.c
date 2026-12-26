#include "pdc_transition.h"

#if !defined(PBL_PLATFORM_APLITE)

#include "pdc_utils.h"

#define MAX_ACTIVE_TRANSITIONS 4

struct PDCTransition {
  Window *window;
  Layer *overlay_layer;
  GDrawCommandSequence *pdc_seq;
  AppTimer *anim_timer;
  int current_frame;
  int frame_step;
  ClickConfigProvider user_ccp;
  void *user_context;
};

// Window-keyed registry so nested windows with/without transitions never clobber each other.
static PDCTransition *s_transitions[MAX_ACTIVE_TRANSITIONS];

static void prv_register_transition(PDCTransition *tr) {
  for (int i = 0; i < MAX_ACTIVE_TRANSITIONS; i++) {
    if (!s_transitions[i]) {
      s_transitions[i] = tr;
      return;
    }
  }
}

static void prv_unregister_transition(PDCTransition *tr) {
  for (int i = 0; i < MAX_ACTIVE_TRANSITIONS; i++) {
    if (s_transitions[i] == tr) {
      s_transitions[i] = NULL;
      return;
    }
  }
}

static PDCTransition *prv_find_transition_for_window(Window *window) {
  if (!window) {
    return NULL;
  }
  for (int i = 0; i < MAX_ACTIVE_TRANSITIONS; i++) {
    if (s_transitions[i] && s_transitions[i]->window == window) {
      return s_transitions[i];
    }
  }
  return NULL;
}

static PDCTransition *prv_find_transition_for_ccp(void *context) {
  PDCTransition *tr = prv_find_transition_for_window(window_stack_get_top_window());
  if (tr) {
    return tr;
  }
  if (context) {
    for (int i = MAX_ACTIVE_TRANSITIONS - 1; i >= 0; i--) {
      if (s_transitions[i] && s_transitions[i]->user_context == context) {
        return s_transitions[i];
      }
    }
  }
  for (int i = MAX_ACTIVE_TRANSITIONS - 1; i >= 0; i--) {
    if (s_transitions[i]) {
      return s_transitions[i];
    }
  }
  return NULL;
}

// -----------------------------------------------------------
// Drawing & Centering
// -----------------------------------------------------------
static void overlay_update_proc(Layer *layer, GContext *ctx) {
  PDCTransition *tr = (PDCTransition *)layer_get_data(layer);
  if (!tr || !tr->pdc_seq) return;

  GDrawCommandFrame *frame = gdraw_command_sequence_get_frame_by_index(tr->pdc_seq, tr->current_frame);
  if (!frame) return;

  GRect layer_bounds = layer_get_bounds(layer);
  GSize pdc_bounds = gdraw_command_sequence_get_bounds_size(tr->pdc_seq);

  GPoint center_offset = GPoint(
    (layer_bounds.size.w - pdc_bounds.w) / 2,
    (layer_bounds.size.h - pdc_bounds.h) / 2
  );

  gdraw_command_frame_draw(ctx, tr->pdc_seq, frame, center_offset);
}

// -----------------------------------------------------------
// Animation Loop
// -----------------------------------------------------------
static void anim_timer_cb(void *context) {
  PDCTransition *tr = (PDCTransition *)context;

  tr->current_frame += tr->frame_step;
  int total_frames = gdraw_command_sequence_get_num_frames(tr->pdc_seq);

  // Opening animation finished
  if (tr->frame_step > 0 && tr->current_frame >= total_frames - 1) {
    tr->current_frame = total_frames - 1;
    layer_set_hidden(tr->overlay_layer, true);
    tr->anim_timer = NULL;
    return;
  }

  // Closing animation finished
  if (tr->frame_step < 0 && tr->current_frame <= 0) {
    tr->current_frame = 0;
    tr->anim_timer = NULL;
    window_stack_pop(false);
    return;
  }

  layer_mark_dirty(tr->overlay_layer);
  tr->anim_timer = app_timer_register(66, anim_timer_cb, tr);
}

// -----------------------------------------------------------
// Back Button Interception
// -----------------------------------------------------------
static void back_click_handler(ClickRecognizerRef recognizer, void *context) {
  (void)recognizer;
  (void)context;
  PDCTransition *tr = prv_find_transition_for_window(window_stack_get_top_window());
  if (!tr) {
    window_stack_pop(true);
    return;
  }

  tr->frame_step = -1;
  layer_set_hidden(tr->overlay_layer, false);

  if (!tr->anim_timer) {
    tr->anim_timer = app_timer_register(66, anim_timer_cb, tr);
  }
}

static void library_click_config_provider(void *context) {
  window_single_click_subscribe(BUTTON_ID_BACK, back_click_handler);

  PDCTransition *tr = prv_find_transition_for_ccp(context);
  if (tr && tr->user_ccp) {
    tr->user_ccp(context);
  }
}

void pdc_transition_set_click_config(PDCTransition *transition, ClickConfigProvider user_ccp, void *user_context) {
  if (!transition) return;
  transition->user_ccp = user_ccp;
  transition->user_context = user_context;
  window_set_click_config_provider_with_context(transition->window, library_click_config_provider, user_context);
}

// -----------------------------------------------------------
// Initialization & Destruction
// -----------------------------------------------------------
PDCTransition* pdc_transition_create(Window *window, uint32_t pdc_resource_id) {
  if (!window || pdc_resource_id == 0) return NULL;

  Layer *root_layer = window_get_root_layer(window);
  GRect bounds = layer_get_bounds(root_layer);

  Layer *overlay = layer_create_with_data(bounds, sizeof(PDCTransition));
  if (!overlay) return NULL;

  PDCTransition *tr = (PDCTransition *)layer_get_data(overlay);
  tr->window = window;
  tr->overlay_layer = overlay;
  tr->pdc_seq = gdraw_command_sequence_create_with_resource(pdc_resource_id);
  tr->anim_timer = NULL;
  tr->current_frame = 0;
  tr->frame_step = 1;
  tr->user_ccp = NULL;
  tr->user_context = NULL;

  if (!tr->pdc_seq) {
    layer_destroy(overlay);
    return NULL;
  }

#if PDC_HIGH_DENSITY
  pdc_utils_scale_sequence_3_2(tr->pdc_seq);
#endif

  layer_set_update_proc(overlay, overlay_update_proc);
  layer_add_child(root_layer, overlay);

  prv_register_transition(tr);

  // Start opening transition
  tr->anim_timer = app_timer_register(33, anim_timer_cb, tr);

  return tr;
}

void pdc_transition_destroy(PDCTransition *transition) {
  if (!transition) return;

  if (transition->anim_timer) {
    app_timer_cancel(transition->anim_timer);
    transition->anim_timer = NULL;
  }
  if (transition->pdc_seq) {
    gdraw_command_sequence_destroy(transition->pdc_seq);
    transition->pdc_seq = NULL;
  }

  prv_unregister_transition(transition);

  // Destroying the layer frees the memory tied to layer_create_with_data.
  layer_destroy(transition->overlay_layer);
}

#endif
