#pragma once

#include <pebble.h>
#include "../windows/body/details.h"

// Unpack an incoming AppMessage dictionary containing BODY_CORE (and optional
// BODY_TRAJECTORY and BODY_EVENTS) into a DetailsContent structure.
// Returns true on success, false on invalid/missing BODY_CORE.
bool msgproc_unpack_body_message(DictionaryIterator *iter, DetailsContent *content);

// Format hour/minute in the user's 12h or 24h style.
const char* msgproc_format_time(int hour, int minute, char *buffer, size_t buffer_size);

// Format a Unix UTC timestamp as local clock time (e.g. "6:42AM" or "18:42").
const char* msgproc_format_clock_timestamp(int32_t timestamp, char *buffer, size_t buffer_size);

// Format a Unix UTC timestamp with relative/calendar day context for event lists
// (e.g. "Today 6:42PM", "Tmrw 5:15AM", "May 14, 10:20PM", "Mar 20, 2027").
const char* msgproc_format_event_timestamp(int32_t timestamp, char *buffer, size_t buffer_size);

// Get a concise display title for a BodyEventRecord (including optional metadata).
void msgproc_format_event_title(const BodyEventRecord *ev, int body_id,
                                char *buffer, size_t buffer_size);

// Unpack an incoming HOME_SUMMARY payload. Returns true on valid payload.
bool msgproc_unpack_home_summary(DictionaryIterator *iter, HomeSummaryPayload *out);

// Return display name for a moon phase index [0..7] (returns "" if out of range).
const char* msgproc_get_moon_phase_name(uint8_t phase_idx);
