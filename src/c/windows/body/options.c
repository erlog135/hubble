#include "options.h"
#include "locator.h"
#include "details.h"
#include "../../style.h"

static ActionMenu *s_menu;
static ActionMenuLevel *s_root;

static void prv_destroy_menu(void) {
  if (s_root) {
    action_menu_hierarchy_destroy(s_root, NULL, NULL);
    s_root = NULL;
  }
  s_menu = NULL;
}

static void prv_on_locate(ActionMenu *menu, const ActionMenuItem *action, void *context) {
  (void)menu;
  (void)action;
  (void)context;

  // Get current details content and set locator target
  const DetailsContent *content = details_get_current_content();
  if (content) {
    locator_set_target(content->altitude_deg, content->azimuth_deg);
  }

  locator_show();
}

static void prv_on_refresh(ActionMenu *menu, const ActionMenuItem *action, void *context) {
  (void)menu;
  (void)action;
  (void)context;

  // Get current body ID
  const DetailsContent *content = details_get_current_content();
  if (content && content->body_id >= 0) {
    int body_id = content->body_id;
    
    // Remove the details window from the stack
    details_hide();
    
    // Request the body data again and show the window
    details_show_body(body_id);
  }
}


static void prv_on_close(ActionMenu *menu, const ActionMenuItem *performed_action, void *context) {
  (void)menu;
  (void)performed_action;
  (void)context;
  prv_destroy_menu();
}

void options_menu_show(void) {
  if (s_menu) {
    return;
  }

  s_root = action_menu_level_create(2);
  action_menu_level_add_action(s_root, "Locate", prv_on_locate, NULL);
  action_menu_level_add_action(s_root, "Refresh", prv_on_refresh, NULL);

  ActionMenuConfig config = (ActionMenuConfig){
      .root_level = s_root,
      .colors = {
          .background = LAYOUT_HIGHLIGHT,
          .foreground = LAYOUT_HIGHLIGHT_FG,
      },
      .did_close = prv_on_close,
  };

  s_menu = action_menu_open(&config);
}

void options_menu_deinit(void) {
  if (s_menu) {
    action_menu_close(s_menu, false);
    s_menu = NULL;
  }
  prv_destroy_menu();
}