#pragma once

#include <pebble.h>

#if !defined(PBL_PLATFORM_APLITE)

// High-density check matching details_config.h:
// Emery (200x228) and Gabbro (260x260) are high density; standard watches are 144x168 or 180x180.
#if (PBL_DISPLAY_WIDTH > 200) || (PBL_DISPLAY_HEIGHT > 200)
  #define PDC_HIGH_DENSITY 1
#else
  #define PDC_HIGH_DENSITY 0
#endif

// Scale a GDrawCommandImage in place by 1.5x (3/2): bounds, points, circle radii, and stroke widths.
void pdc_utils_scale_image_3_2(GDrawCommandImage *image);

// Scale a GDrawCommandSequence in place by 1.5x (3/2): bounds and all commands across all frames.
void pdc_utils_scale_sequence_3_2(GDrawCommandSequence *sequence);

#endif
