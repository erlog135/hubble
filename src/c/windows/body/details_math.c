#include "details_math.h"
#include "details_config.h"
#include "details.h"
#include <time.h>

static int32_t prv_clamp_i32(int32_t v, int32_t lo, int32_t hi) {
  if (v < lo) return lo;
  if (v > hi) return hi;
  return v;
}

#if defined(PBL_ROUND) || VIEWER_ANIMATIONS_ENABLED
static int32_t prv_normalize_trig_angle(int32_t angle) {
  int32_t norm = angle % TRIG_MAX_ANGLE;
  if (norm < 0) {
    norm += TRIG_MAX_ANGLE;
  }
  return norm;
}
#endif

#if defined(PBL_ROUND)
static int32_t prv_isqrt(int32_t n) {
  if (n <= 0) {
    return 0;
  }
  uint32_t x = (uint32_t)n;
  uint32_t res = 0;
  uint32_t bit = 1UL << 30;
  while (bit > x) {
    bit >>= 2;
  }
  while (bit != 0) {
    if (x >= res + bit) {
      x -= res + bit;
      res = (res >> 1) + bit;
    } else {
      res >>= 1;
    }
    bit >>= 2;
  }
  return (int32_t)res;
}
#endif

#if VIEWER_ANIMATIONS_ENABLED
int32_t details_math_sub_progress(int32_t t_ms, int32_t delay_ms, int32_t dur_ms) {
  if (dur_ms <= 0) {
    return (t_ms >= delay_ms) ? DETAILS_NORM_MAX : 0;
  }
  if (t_ms <= delay_ms) {
    return 0;
  }
  int32_t elapsed = t_ms - delay_ms;
  if (elapsed >= dur_ms) {
    return DETAILS_NORM_MAX;
  }
  // Safe in 32-bit for durations up to ~32s (elapsed * 65536 <= 2^31 - 1).
  return (elapsed * DETAILS_NORM_MAX) / dur_ms;
}

int32_t details_math_ease_out(int32_t t) {
  t = prv_clamp_i32(t, 0, DETAILS_NORM_MAX);
  if (t == 0) return 0;
  if (t == DETAILS_NORM_MAX) return DETAILS_NORM_MAX;

  // Q12 arithmetic keeps all squares/cubes safely inside 32-bit signed int.
  int32_t inv = (DETAILS_NORM_MAX - t) >> 4;  // [0..4096]
  int32_t inv2 = (inv * inv) >> 12;           // [0..4096]
  int32_t inv3 = (inv2 * inv) >> 12;          // [0..4096]
  return DETAILS_NORM_MAX - (inv3 << 4);
}

int32_t details_math_ease_in_out(int32_t t) {
  t = prv_clamp_i32(t, 0, DETAILS_NORM_MAX);
  if (t == 0) return 0;
  if (t == DETAILS_NORM_MAX) return DETAILS_NORM_MAX;

  if (t < (DETAILS_NORM_MAX / 2)) {
    // 4 * t^3 in Q12
    int32_t u = t >> 4;                       // [0..2048]
    int32_t u2 = (u * u) >> 12;
    int32_t u3 = (u2 * u) >> 12;
    return (4 * u3) << 4;
  } else {
    // 1 - 4 * (1 - t)^3 in Q12
    int32_t inv = (DETAILS_NORM_MAX - t) >> 4;
    int32_t inv2 = (inv * inv) >> 12;
    int32_t inv3 = (inv2 * inv) >> 12;
    return DETAILS_NORM_MAX - ((4 * inv3) << 4);
  }
}

int32_t details_math_ease_out_back(int32_t t, int32_t s_milli) {
  t = prv_clamp_i32(t, 0, DETAILS_NORM_MAX);
  if (t == 0) {
    return 0;
  }
  if (t == DETAILS_NORM_MAX) {
    return DETAILS_NORM_MAX;
  }

  // Penner back-out: 1 + (s + 1) * (t - 1)^3 + s * (t - 1)^2, computed in Q12.
  int32_t u = (t - DETAILS_NORM_MAX) >> 4;    // [-4096..0]
  int32_t u2 = (u * u) >> 12;                 // [0..4096]
  int32_t u3 = (u2 * u) >> 12;                // [-4096..0]

  int32_t c1 = (s_milli * 4096) / 1000;       // Q12
  int32_t c3 = c1 + 4096;                     // Q12

  int32_t term3 = (c3 * u3) >> 12;            // Q12 (negative)
  int32_t term2 = (c1 * u2) >> 12;            // Q12 (positive)
  return DETAILS_NORM_MAX + ((term3 + term2) << 4);
}

int16_t details_math_lerp(int16_t a, int16_t b, int32_t t) {
  int32_t diff = (int32_t)b - (int32_t)a;
  int32_t scaled = diff * t;
  if (scaled >= 0) {
    return (int16_t)(a + ((scaled + 32768) >> 16));
  }
  return (int16_t)(a - (((-scaled) + 32768) >> 16));
}
#endif

DetailsRingGeometry details_math_ring_geometry(GRect viewport, int16_t ring_width) {
  DetailsRingGeometry g;
  g.viewport = viewport;
  g.ring_width = ring_width;
  g.center = GPoint(viewport.origin.x + viewport.size.w / 2,
                    viewport.origin.y + viewport.size.h / 2);

  g.inner_rect = GRect(viewport.origin.x + ring_width,
                       viewport.origin.y + ring_width,
                       viewport.size.w - 2 * ring_width,
                       viewport.size.h - 2 * ring_width);

  int16_t min_dim = (viewport.size.w < viewport.size.h) ? viewport.size.w : viewport.size.h;
  g.r_outer = min_dim / 2;
  g.r_inner = g.r_outer - ring_width;
  if (g.r_inner < 1) {
    g.r_inner = 1;
  }
  g.r_track = g.r_outer - (ring_width / 2);

#if defined(PBL_ROUND)
  g.left_outer_x = viewport.origin.x;
  g.left_inner_x = g.center.x - g.r_inner;
  g.right_inner_x = g.center.x + g.r_inner;
  g.right_outer_x = viewport.origin.x + viewport.size.w - 1;
#else
  g.left_outer_x = viewport.origin.x;
  g.left_inner_x = g.inner_rect.origin.x;
  g.right_inner_x = g.inner_rect.origin.x + g.inner_rect.size.w - 1;
  g.right_outer_x = viewport.origin.x + viewport.size.w - 1;
#endif

  return g;
}

GPoint details_math_ring_point(const DetailsRingGeometry *geom, int32_t progress) {
  int32_t p = progress % DETAILS_NORM_MAX;
  if (p < 0) {
    p += DETAILS_NORM_MAX;
  }

#if defined(PBL_ROUND)
  // 0 = 9 o'clock (270 deg = 49152), sweeping clockwise.
  int32_t angle = prv_normalize_trig_angle(49152 + p);
  int16_t x = geom->center.x + (int16_t)((sin_lookup(angle) * (int32_t)geom->r_track) / TRIG_MAX_RATIO);
  int16_t y = geom->center.y - (int16_t)((cos_lookup(angle) * (int32_t)geom->r_track) / TRIG_MAX_RATIO);
  return GPoint(x, y);
#else
  int16_t half_w = geom->ring_width / 2;
  int16_t tx0 = geom->viewport.origin.x + half_w;
  int16_t ty0 = geom->viewport.origin.y + half_w;
  int16_t tx1 = geom->viewport.origin.x + geom->viewport.size.w - 1 - half_w;
  int16_t ty1 = geom->viewport.origin.y + geom->viewport.size.h - 1 - half_w;

  int32_t tw = tx1 - tx0;
  int32_t th = ty1 - ty0;
  int32_t half_h = th / 2;
  int32_t perimeter = 2 * (tw + th);
  if (perimeter <= 0) {
    return geom->center;
  }

  // Exact symmetric anchor at 9 o'clock (tx0, ty0 + half_h) going clockwise:
  // Top half (9 -> 12 -> 3) has length half_h + tw + half_h = tw + th = perimeter / 2.
  int32_t dist = (p * perimeter + (DETAILS_NORM_MAX / 2)) >> 16;
  if (dist >= perimeter) {
    dist -= perimeter;
  }

  int16_t start_y = ty0 + (int16_t)half_h;
  if (dist < half_h) {
    return GPoint(tx0, (int16_t)(start_y - dist));
  }
  dist -= half_h;

  if (dist < tw) {
    return GPoint((int16_t)(tx0 + dist), ty0);
  }
  dist -= tw;

  if (dist < th) {
    return GPoint(tx1, (int16_t)(ty0 + dist));
  }
  dist -= th;

  if (dist < tw) {
    return GPoint((int16_t)(tx1 - dist), ty1);
  }
  dist -= tw;

  return GPoint(tx0, (int16_t)(ty1 - dist));
#endif
}

int32_t details_math_estimate_rise_set_progress(uint8_t rise_h, uint8_t rise_m,
                                                uint8_t set_h, uint8_t set_m,
                                                int16_t altitude_deg) {
  // Fallback estimation used only if has_rise_set_progress is false.
  if (rise_h == DETAILS_TIME_INVALID || rise_m == DETAILS_TIME_INVALID ||
      set_h == DETAILS_TIME_INVALID || set_m == DETAILS_TIME_INVALID) {
    return (altitude_deg >= 0) ? (DETAILS_NORM_MAX / 4) : ((DETAILS_NORM_MAX * 3) / 4);
  }

  time_t now = time(NULL);
  struct tm *t = localtime(&now);
  int32_t now_min = t ? (t->tm_hour * 60 + t->tm_min) : 720;
  int32_t rise_min = (int32_t)rise_h * 60 + rise_m;
  int32_t set_min = (int32_t)set_h * 60 + set_m;

  int32_t up_span = set_min - rise_min;
  if (up_span <= 0) {
    up_span += 1440;
  }
  int32_t down_span = 1440 - up_span;
  if (down_span <= 0) {
    down_span = 720;
  }

  if (altitude_deg >= 0) {
    int32_t elapsed = now_min - rise_min;
    if (elapsed < 0) {
      elapsed += 1440;
    }
    if (elapsed > up_span) {
      int32_t to_set = set_min - now_min;
      if (to_set < 0) {
        to_set += 1440;
      }
      elapsed = (to_set <= up_span) ? (up_span - to_set) : (up_span / 2);
    }
    int32_t frac = (elapsed * (DETAILS_NORM_MAX / 2)) / up_span;
    return prv_clamp_i32(frac, 0, DETAILS_NORM_MAX / 2);
  } else {
    int32_t elapsed = now_min - set_min;
    if (elapsed < 0) {
      elapsed += 1440;
    }
    if (elapsed > down_span) {
      int32_t to_rise = rise_min - now_min;
      if (to_rise < 0) {
        to_rise += 1440;
      }
      elapsed = (to_rise <= down_span) ? (down_span - to_rise) : (down_span / 2);
    }
    int32_t frac = (elapsed * (DETAILS_NORM_MAX / 2)) / down_span;
    return (DETAILS_NORM_MAX / 2) + prv_clamp_i32(frac, 0, DETAILS_NORM_MAX / 2);
  }
}

#if VIEWER_ANIMATIONS_ENABLED
GPoint details_math_spiral_arc_point(GPoint center, GPoint target,
                                     int32_t eased_u, int16_t sweep_deg) {
  if (eased_u == 0) {
    return center;
  }
  if (eased_u == DETAILS_NORM_MAX) {
    return target;
  }

  int32_t dx = (int32_t)target.x - (int32_t)center.x;
  int32_t dy = (int32_t)target.y - (int32_t)center.y;

  // Sweep angle starts at -sweep_deg (at u=0) and sweeps clockwise to 0 (at u=1),
  // slightly overshooting clockwise when eased_u > DETAILS_NORM_MAX.
  int32_t sweep_trig = DEG_TO_TRIGANGLE(sweep_deg);
  int32_t delta_raw = ((sweep_trig >> 4) * ((eased_u - DETAILS_NORM_MAX) >> 4)) >> 8;
  int32_t delta_angle = prv_normalize_trig_angle(delta_raw);

  int32_t c = cos_lookup(delta_angle);
  int32_t s = sin_lookup(delta_angle);

  // Clockwise 2D rotation in screen coordinates (+X right, +Y down) scaled by eased_u.
  int32_t rx = (dx * c - dy * s) / TRIG_MAX_RATIO;
  int32_t ry = (dx * s + dy * c) / TRIG_MAX_RATIO;

  int16_t x = center.x + (int16_t)((rx * eased_u) >> 16);
  int16_t y = center.y + (int16_t)((ry * eased_u) >> 16);
  return GPoint(x, y);
}

static int32_t prv_ring_track_perimeter(const DetailsRingGeometry *geom) {
#if defined(PBL_ROUND)
  // 2 * pi * r_track ~= (62832 * r_track) / 10000
  return ((int32_t)geom->r_track * 6283) / 1000;
#else
  int16_t half_w = geom->ring_width / 2;
  int32_t tw = (geom->viewport.size.w - 1) - 2 * half_w;
  int32_t th = (geom->viewport.size.h - 1) - 2 * half_w;
  return 2 * (tw + th);
#endif
}

static int32_t prv_back_out_peak_excess(int32_t s_milli) {
  int32_t c1 = (s_milli * 4096) / 1000;
  int32_t c3 = c1 + 4096;
  if (c1 <= 0 || c3 <= 0) {
    return 1;
  }
  int32_t x_peak = (2 * c1 * 4096) / (3 * c3);
  int32_t x2 = (x_peak * x_peak) >> 12;
  int32_t x3 = (x2 * x_peak) >> 12;
  int32_t peak_q12 = ((c1 * x2) >> 12) - ((c3 * x3) >> 12);
  return (peak_q12 > 0) ? (peak_q12 << 4) : 1;
}

GPoint details_math_spiral_to_ring_point(const DetailsRingGeometry *geom,
                                         int32_t ring_progress,
                                         int32_t pos_u,
                                         int16_t sweep_deg,
                                         int16_t overshoot_px,
                                         int32_t s_milli) {
  if (pos_u <= DETAILS_NORM_MAX) {
    GPoint target = details_math_ring_point(geom, ring_progress);
    return details_math_spiral_arc_point(geom->center, target, pos_u, sweep_deg);
  }

  // Overshoot strictly along the ring track (clockwise) by up to overshoot_px.
  int32_t perimeter = prv_ring_track_perimeter(geom);
  if (perimeter <= 0 || overshoot_px <= 0) {
    return details_math_ring_point(geom, ring_progress);
  }

  int32_t excess = pos_u - DETAILS_NORM_MAX;
  int32_t peak_excess = prv_back_out_peak_excess(s_milli);
  int32_t max_delta_prog = ((int32_t)overshoot_px * DETAILS_NORM_MAX) / perimeter;
  int32_t delta_prog = (excess * max_delta_prog) / peak_excess;
  return details_math_ring_point(geom, ring_progress + delta_prog);
}

GPoint details_math_u_bezier_point(GPoint p0, GPoint p2, GRect viewport,
                                   int16_t sag_px, int32_t eased_u) {
  eased_u = prv_clamp_i32(eased_u, 0, DETAILS_NORM_MAX);
  if (eased_u == 0) {
    return p0;
  }
  if (eased_u == DETAILS_NORM_MAX) {
    return p2;
  }

  int16_t bottom_limit = viewport.origin.y + viewport.size.h - VIEWER_LOC_BODY_RADIUS - 2;
  int16_t top_limit = viewport.origin.y + VIEWER_LOC_BODY_RADIUS + 2;

  int16_t ctrl_y;
  if (sag_px >= 0) {
    // Normal downward U-curve
    int16_t max_y = (p0.y > p2.y) ? p0.y : p2.y;
    ctrl_y = max_y + sag_px;
    if (ctrl_y > bottom_limit) {
      if (max_y >= bottom_limit - 6) {
        ctrl_y = max_y - (sag_px / 2);
        if (ctrl_y < top_limit) {
          ctrl_y = top_limit;
        }
      } else {
        ctrl_y = bottom_limit;
      }
    }
  } else {
    // Inverted upward arch (upside-down U-curve for descending bodies)
    int16_t arch_px = -sag_px;
    int16_t min_y = (p0.y < p2.y) ? p0.y : p2.y;
    ctrl_y = min_y - arch_px;
    if (ctrl_y < top_limit) {
      if (min_y <= top_limit + 6) {
        ctrl_y = min_y + (arch_px / 2);
        if (ctrl_y > bottom_limit) {
          ctrl_y = bottom_limit;
        }
      } else {
        ctrl_y = top_limit;
      }
    }
  }

  GPoint p1 = GPoint((p0.x + p2.x) / 2, ctrl_y);

  // Quadratic Bezier evaluated in Q12 (safe in 32-bit signed int).
  int32_t u = eased_u >> 4;
  int32_t inv = 4096 - u;
  int32_t w0 = (inv * inv) >> 12;
  int32_t w1 = (2 * inv * u) >> 12;
  int32_t w2 = (u * u) >> 12;

  int16_t x = (int16_t)((w0 * p0.x + w1 * p1.x + w2 * p2.x + 2048) >> 12);
  int16_t y = (int16_t)((w0 * p0.y + w1 * p1.y + w2 * p2.y + 2048) >> 12);
  return GPoint(x, y);
}
#endif

DetailsLocationLayout details_math_location_layout(GRect viewport,
                                                   int16_t azimuth_deg,
                                                   int16_t altitude_deg) {
  DetailsLocationLayout l;
  l.viewport = viewport;
  l.center_az_deg = azimuth_deg;
  l.body_alt_deg = altitude_deg;
  l.body_x = viewport.origin.x + viewport.size.w / 2;

  l.safe_top = viewport.origin.y + VIEWER_LOC_TOP_LABEL_CLEARANCE + VIEWER_LOC_BODY_RADIUS;
  l.safe_bottom = viewport.origin.y + viewport.size.h - VIEWER_LOC_BOTTOM_CLEARANCE - VIEWER_LOC_BODY_RADIUS;
  if (l.safe_bottom < l.safe_top) {
    l.safe_top = viewport.origin.y + viewport.size.h / 2;
    l.safe_bottom = l.safe_top;
  }

  // Center the vertical span between the body and horizon inside [safe_top, safe_bottom],
  // then clamp body_y into [safe_top, safe_bottom] if the altitude exceeds half the band.
  int16_t chart_mid_y = (l.safe_top + l.safe_bottom) / 2;
  int32_t alt_offset_px = ((int32_t)altitude_deg * VIEWER_LOC_ALT_PIXELS_PER_TICK) /
                          VIEWER_LOC_ALT_UNITS_PER_TICK;
  int16_t raw_body_y = (int16_t)(chart_mid_y - (alt_offset_px / 2));

  int16_t clamped_body_y = raw_body_y;
  if (clamped_body_y < l.safe_top) {
    clamped_body_y = l.safe_top;
  } else if (clamped_body_y > l.safe_bottom) {
    clamped_body_y = l.safe_bottom;
  }

  l.body_y = clamped_body_y;
  l.horizon_y = (int16_t)(clamped_body_y + alt_offset_px);
  return l;
}

GPoint details_math_project_sky_delta(const DetailsLocationLayout *layout,
                                      int16_t d_az_deg, int16_t d_alt_deg) {
  while (d_az_deg > 180) d_az_deg -= 360;
  while (d_az_deg < -180) d_az_deg += 360;

  int32_t dx = ((int32_t)d_az_deg * VIEWER_LOC_AZ_PIXELS_PER_TICK) / VIEWER_LOC_AZ_UNITS_PER_TICK;
  int32_t dy = ((int32_t)d_alt_deg * VIEWER_LOC_ALT_PIXELS_PER_TICK) / VIEWER_LOC_ALT_UNITS_PER_TICK;
  return GPoint((int16_t)(layout->body_x + dx), (int16_t)(layout->body_y - dy));
}

int16_t details_math_round_chord_inset(GRect full_bounds, int16_t y) {
#if defined(PBL_ROUND)
  int32_t r = full_bounds.size.w / 2;
  int32_t cy = full_bounds.size.h / 2;
  int32_t dy = (int32_t)y - cy;
  int32_t r2_minus_dy2 = r * r - dy * dy;
  if (r2_minus_dy2 <= 0) {
    return (int16_t)r;
  }
  int32_t half_chord = prv_isqrt(r2_minus_dy2);
  int32_t inset = r - half_chord;
  return (inset > 0) ? (int16_t)inset : 0;
#else
  (void)full_bounds;
  (void)y;
  return 0;
#endif
}
