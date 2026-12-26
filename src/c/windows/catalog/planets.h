#pragma once

#include <pebble.h>

void planets_menu_init(void);
void planets_menu_deinit(void);
void planets_menu_show(void);
#if !defined(PBL_PLATFORM_APLITE)
void planets_menu_show_with_transition(uint32_t pdc_res_id);
#endif
void planets_menu_hide(void);
