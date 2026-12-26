#include "app_comm.h"
#include "logging.h"

// Sized for BODY_CORE (24B) + BODY_TRAJECTORY (24B) + BODY_EVENTS (up to 16 * 6B = 96B)
// plus AppMessage tuple headers (~166B max), while staying safe on Aplite's 24KB RAM ceiling.
#define APP_COMM_INBOX_SIZE 256
#define APP_COMM_OUTBOX_SIZE 64

static bool s_ready = false;
static AppCommInboxHandler s_body_rx = NULL;
static AppCommErrorHandler s_body_err = NULL;
static AppCommInboxHandler s_declination_rx = NULL;
static AppCommInboxHandler s_events_rx = NULL;
static AppCommErrorHandler s_events_err = NULL;
static AppCommInboxHandler s_home_summary_rx = NULL;

static void prv_inbox_received(DictionaryIterator *iter, void *context) {
  (void)context;
  if (!iter) {
    return;
  }

  if (dict_find(iter, MESSAGE_KEY_BODY_CORE) ||
      dict_find(iter, MESSAGE_KEY_BODY_TRAJECTORY) ||
      dict_find(iter, MESSAGE_KEY_BODY_EVENTS)) {
    if (s_body_rx) {
      s_body_rx(iter);
    }
  }

  if (dict_find(iter, MESSAGE_KEY_DECLINATION)) {
    if (s_declination_rx) {
      s_declination_rx(iter);
    }
  }

  if (dict_find(iter, MESSAGE_KEY_EVENTS_REFRESHED)) {
    if (s_events_rx) {
      s_events_rx(iter);
    }
  }

  if (dict_find(iter, MESSAGE_KEY_HOME_SUMMARY)) {
    if (s_home_summary_rx) {
      s_home_summary_rx(iter);
    }
  }
}

static void prv_inbox_dropped(AppMessageResult reason, void *context) {
  (void)context;
  HUBBLE_LOG(APP_LOG_LEVEL_ERROR, "AppMessage inbox dropped: %d", (int)reason);
  if (s_body_err) {
    s_body_err(reason);
  }
  if (s_events_err) {
    s_events_err(reason);
  }
}

static void prv_outbox_sent(DictionaryIterator *iter, void *context) {
  (void)iter;
  (void)context;
  HUBBLE_LOG(APP_LOG_LEVEL_INFO, "AppMessage outbox sent");
}

static void prv_outbox_failed(DictionaryIterator *iter, AppMessageResult reason, void *context) {
  (void)context;
  HUBBLE_LOG(APP_LOG_LEVEL_ERROR, "AppMessage outbox failed: %d", (int)reason);
  if (iter && dict_find(iter, MESSAGE_KEY_REQUEST_BODY)) {
    if (s_body_err) {
      s_body_err(reason);
    }
  } else if (iter && dict_find(iter, MESSAGE_KEY_REQUEST_EVENTS_REFRESH)) {
    if (s_events_err) {
      s_events_err(reason);
    }
  } else {
    if (s_body_err) {
      s_body_err(reason);
    }
    if (s_events_err) {
      s_events_err(reason);
    }
  }
}

void app_comm_init(void) {
  if (s_ready) {
    return;
  }

  app_message_register_inbox_received(prv_inbox_received);
  app_message_register_inbox_dropped(prv_inbox_dropped);
  app_message_register_outbox_sent(prv_outbox_sent);
  app_message_register_outbox_failed(prv_outbox_failed);

  AppMessageResult res = app_message_open(APP_COMM_INBOX_SIZE, APP_COMM_OUTBOX_SIZE);
  if (res != APP_MSG_OK) {
    HUBBLE_LOG(APP_LOG_LEVEL_ERROR, "app_message_open failed: %d", (int)res);
    return;
  }

  s_ready = true;
}

void app_comm_deinit(void) {
  if (!s_ready) {
    return;
  }
  app_message_deregister_callbacks();
  s_body_rx = NULL;
  s_body_err = NULL;
  s_declination_rx = NULL;
  s_events_rx = NULL;
  s_events_err = NULL;
  s_home_summary_rx = NULL;
  s_ready = false;
}

bool app_comm_is_ready(void) {
  return s_ready;
}

void app_comm_set_body_handlers(AppCommInboxHandler on_received,
                                AppCommErrorHandler on_error) {
  s_body_rx = on_received;
  s_body_err = on_error;
}

void app_comm_set_declination_handler(AppCommInboxHandler on_received) {
  s_declination_rx = on_received;
}

void app_comm_set_events_refresh_handlers(AppCommInboxHandler on_received,
                                          AppCommErrorHandler on_error) {
  s_events_rx = on_received;
  s_events_err = on_error;
}

void app_comm_set_home_summary_handler(AppCommInboxHandler on_received) {
  s_home_summary_rx = on_received;
}
