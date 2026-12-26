#pragma once

#include <pebble.h>

#if !defined(PBL_PLATFORM_APLITE)

// Opaque structure representing an active PDC sequence window transition.
typedef struct PDCTransition PDCTransition;

/**
 * Creates and attaches the transition to a Window.
 *
 * IMPORTANT: Call this at the VERY END of your window_load() function
 * so that the transition renders on top of all other UI elements.
 *
 * @param window The window to attach the transition to.
 * @param pdc_resource_id The RESOURCE_ID of the transparent PDC sequence.
 * @return A pointer to the PDCTransition, or NULL if it failed.
 */
PDCTransition* pdc_transition_create(Window *window, uint32_t pdc_resource_id);

/**
 * Destroys the transition and frees memory.
 * Call this inside your window_unload() function.
 */
void pdc_transition_destroy(PDCTransition *transition);

/**
 * Sets up the window's click handlers so the transition can intercept the BACK button.
 *
 * @param transition The active transition.
 * @param user_ccp (Optional) Your own ClickConfigProvider if you need to
 *                 use UP/SELECT/DOWN buttons. Can be NULL.
 * @param user_context The context to pass to your user_ccp.
 */
void pdc_transition_set_click_config(PDCTransition *transition, ClickConfigProvider user_ccp, void *user_context);

#endif
