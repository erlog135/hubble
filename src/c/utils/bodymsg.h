#pragma once

#include <pebble.h>

// Register body message handlers with the centralized AppMessage router.
void bodymsg_init(void);

// Unregister body message handlers and clear pending state.
void bodymsg_deinit(void);

// Request data for a specific body ID (sends REQUEST_BODY to PKJS).
bool bodymsg_request_body(int body_id);

// Check if AppMessage is ready to send requests.
bool bodymsg_is_ready(void);
