#pragma once

#include <pebble.h>
#include "details.h"

// Show chronological list of applicable upcoming events for the given body.
void body_events_show(const DetailsContent *content);

// Hide and clean up the body events window.
void body_events_hide(void);
void body_events_deinit(void);
