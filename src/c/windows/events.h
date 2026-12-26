#pragma once

#include <pebble.h>

void events_init(void);
void events_deinit(void);

void events_show(void);
#if !defined(PBL_PLATFORM_APLITE)
void events_show_with_transition(uint32_t pdc_res_id);
#endif
void events_hide(void);