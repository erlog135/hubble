#include "bodymsg.h"
#include "app_comm.h"
#include "msgproc.h"
#include "../windows/body/details.h"
#include "logging.h"

static int s_pending_body_id = -1;

static void prv_on_body_received(DictionaryIterator *iter) {
  if (s_pending_body_id == -1) {
    HUBBLE_LOG(APP_LOG_LEVEL_WARNING, "Received body data but no request was pending");
    return;
  }

  DetailsContent content;
  if (!msgproc_unpack_body_message(iter, &content)) {
    HUBBLE_LOG(APP_LOG_LEVEL_ERROR, "Failed to unpack body message");
    return;
  }

  if (content.body_id != s_pending_body_id) {
    HUBBLE_LOG(APP_LOG_LEVEL_WARNING, "Ignoring stale body response %d (waiting for %d)",
               content.body_id, s_pending_body_id);
    return;
  }

  s_pending_body_id = -1;
  details_show(&content);
  HUBBLE_LOG(APP_LOG_LEVEL_INFO, "Unpacked and displayed body %d (%d events)",
             content.body_id, (int)content.event_count);
}

static void prv_on_body_error(AppMessageResult reason) {
  HUBBLE_LOG(APP_LOG_LEVEL_ERROR, "Body comm error: %d", (int)reason);
  s_pending_body_id = -1;
}

void bodymsg_init(void) {
  app_comm_set_body_handlers(prv_on_body_received, prv_on_body_error);
  s_pending_body_id = -1;
}

void bodymsg_deinit(void) {
  app_comm_set_body_handlers(NULL, NULL);
  s_pending_body_id = -1;
}

bool bodymsg_is_ready(void) {
  return app_comm_is_ready();
}

bool bodymsg_request_body(int body_id) {
  if (!app_comm_is_ready()) {
    HUBBLE_LOG(APP_LOG_LEVEL_ERROR, "AppMessage not ready");
    return false;
  }

  if (s_pending_body_id != -1 && s_pending_body_id != body_id) {
    HUBBLE_LOG(APP_LOG_LEVEL_INFO, "Replacing pending body request %d with %d",
               s_pending_body_id, body_id);
  }

  DictionaryIterator *out_iter;
  AppMessageResult result = app_message_outbox_begin(&out_iter);
  if (result != APP_MSG_OK) {
    HUBBLE_LOG(APP_LOG_LEVEL_ERROR, "Error preparing outbox: %d", (int)result);
    return false;
  }

  dict_write_int(out_iter, MESSAGE_KEY_REQUEST_BODY, &body_id, sizeof(int), true);

  result = app_message_outbox_send();
  if (result != APP_MSG_OK) {
    HUBBLE_LOG(APP_LOG_LEVEL_ERROR, "Error sending body request: %d", (int)result);
    return false;
  }

  s_pending_body_id = body_id;
  HUBBLE_LOG(APP_LOG_LEVEL_INFO, "Requested data for body %d", body_id);
  return true;
}
