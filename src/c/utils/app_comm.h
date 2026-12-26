#pragma once

#include <pebble.h>

typedef void (*AppCommInboxHandler)(DictionaryIterator *iter);
typedef void (*AppCommErrorHandler)(AppMessageResult reason);

// Initialize AppMessage once for the entire app lifetime.
void app_comm_init(void);

// Deinitialize AppMessage handlers.
void app_comm_deinit(void);

// Returns true once AppMessage has been opened.
bool app_comm_is_ready(void);

// Register domain-specific handlers (each may be NULL to unregister).
void app_comm_set_body_handlers(AppCommInboxHandler on_received,
                                AppCommErrorHandler on_error);

void app_comm_set_declination_handler(AppCommInboxHandler on_received);

void app_comm_set_events_refresh_handlers(AppCommInboxHandler on_received,
                                          AppCommErrorHandler on_error);

void app_comm_set_home_summary_handler(AppCommInboxHandler on_received);
