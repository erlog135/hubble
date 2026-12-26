#include "msgproc.h"
#include "body_info.h"
#include <string.h>
#include <stdlib.h>

// Phase names for Moon (variant 0..7)
static const char* const MOON_PHASES[] = {
  "New Moon",
  "Waxing Crescent",
  "First Quarter",
  "Waxing Gibbous",
  "Full Moon",
  "Waning Gibbous",
  "Third Quarter",
  "Waning Crescent"
};

static const char* const MONTH_ABBR[] = {
  "Jan", "Feb", "Mar", "Apr", "May", "Jun",
  "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"
};

static const char* const EVENT_LABELS[BODY_EVENT_TYPE_COUNT] = {
  "Rise",               // BODY_EVENT_RISE
  "Set",                // BODY_EVENT_SET
  "Transit",            // BODY_EVENT_UPPER_TRANSIT
  "Astro Dawn",         // BODY_EVENT_ASTRONOMICAL_DAWN
  "Nautical Dawn",      // BODY_EVENT_NAUTICAL_DAWN
  "Civil Dawn",         // BODY_EVENT_CIVIL_DAWN
  "Civil Dusk",         // BODY_EVENT_CIVIL_DUSK
  "Nautical Dusk",      // BODY_EVENT_NAUTICAL_DUSK
  "Astro Dusk",         // BODY_EVENT_ASTRONOMICAL_DUSK
  "Solar Noon",         // BODY_EVENT_SOLAR_NOON
  "March Equinox",      // BODY_EVENT_MARCH_EQUINOX
  "June Solstice",      // BODY_EVENT_JUNE_SOLSTICE
  "Sept Equinox",       // BODY_EVENT_SEPTEMBER_EQUINOX
  "Dec Solstice",       // BODY_EVENT_DECEMBER_SOLSTICE
  "New Moon",           // BODY_EVENT_NEW_MOON
  "First Quarter",      // BODY_EVENT_FIRST_QUARTER
  "Full Moon",          // BODY_EVENT_FULL_MOON
  "Third Quarter",      // BODY_EVENT_THIRD_QUARTER
  "Lunar Perigee",      // BODY_EVENT_LUNAR_PERIGEE
  "Total Lunar Ecl.",   // BODY_EVENT_LUNAR_ECLIPSE_TOTAL
  "Part. Lunar Ecl.",   // BODY_EVENT_LUNAR_ECLIPSE_PARTIAL
  "Total Solar Ecl.",   // BODY_EVENT_SOLAR_ECLIPSE_TOTAL
  "Annular Solar Ecl.", // BODY_EVENT_SOLAR_ECLIPSE_ANNULAR
  "Part. Solar Ecl.",   // BODY_EVENT_SOLAR_ECLIPSE_PARTIAL
  "Max Elong E",        // BODY_EVENT_GREATEST_ELONG_EAST
  "Max Elong W",        // BODY_EVENT_GREATEST_ELONG_WEST
  "Opposition",         // BODY_EVENT_OPPOSITION
  "Peak Mag"            // BODY_EVENT_PEAK_MAGNITUDE
};

bool msgproc_unpack_body_message(DictionaryIterator *iter, DetailsContent *content) {
  if (!iter || !content) {
    return false;
  }

  Tuple *core_tuple = dict_find(iter, MESSAGE_KEY_BODY_CORE);
  if (!core_tuple || core_tuple->type != TUPLE_BYTE_ARRAY ||
      core_tuple->length < sizeof(BodyCorePayload)) {
    return false;
  }

  BodyCorePayload core;
  memcpy(&core, core_tuple->value->data, sizeof(BodyCorePayload));

  if (core.version != BODY_CORE_VERSION || core.body_id >= NUM_BODIES) {
    return false;
  }

  const char *body_name = body_info_get_name(core.body_id);
  if (!body_name) {
    return false;
  }

  memset(content, 0, sizeof(*content));
  content->body_id = core.body_id;
  content->visual_variant = core.visual_variant;
  content->visibility = core.visibility;
  content->illum_pct = core.illum_pct;
  content->phase_deg = core.phase_deg;
  content->azimuth_deg = core.azimuth_deg;
  content->altitude_deg = core.altitude_deg;
  content->illumination_x10 = core.mag_x10;
  content->rise_ts = core.rise_ts;
  content->set_ts = core.set_ts;
  content->rise_hour = DETAILS_TIME_INVALID;
  content->rise_minute = DETAILS_TIME_INVALID;
  content->set_hour = DETAILS_TIME_INVALID;
  content->set_minute = DETAILS_TIME_INVALID;

  content->has_rise_set_progress = (core.flags & BODY_FLAG_HAS_RISE_SET_PROGRESS) != 0;
  content->rise_set_progress = (int32_t)core.rise_set_progress;
  content->has_trajectory = false;
  content->event_count = 0;

  snprintf(content->title_text, sizeof(content->title_text), "%s", body_name);

  bool is_moon = (core.body_id == 0);
  bool can_have_rise_set = (core.body_id <= 9);

  // Page 1 detail text: Moon shows phase, planets show magnitude, Sun/constellations show altitude
  if (is_moon && core.visual_variant < ARRAY_LENGTH(MOON_PHASES)) {
    snprintf(content->detail_text, sizeof(content->detail_text), "%s",
             MOON_PHASES[core.visual_variant]);
  } else if (core.body_id >= 1 && core.body_id <= 8 && (core.flags & BODY_FLAG_HAS_MAGNITUDE)) {
    int mag_abs = abs((int)core.mag_x10);
    int mag_int = mag_abs / 10;
    int mag_frac = mag_abs % 10;
    snprintf(content->detail_text, sizeof(content->detail_text), "Mag %c%d.%d",
             core.mag_x10 < 0 ? '-' : '+', mag_int, mag_frac);
  } else {
    if (core.altitude_deg >= 0) {
      snprintf(content->detail_text, sizeof(content->detail_text), "%d° above",
               (int)core.altitude_deg);
    } else {
      snprintf(content->detail_text, sizeof(content->detail_text), "%d° below",
               -(int)core.altitude_deg);
    }
  }

  // Page 2 Rise / Set labels and formatted local times
  if (can_have_rise_set) {
    snprintf(content->grid_top_left, sizeof(content->grid_top_left), "RISE");
    snprintf(content->grid_top_right, sizeof(content->grid_top_right), "SET");

    if (core.visibility == BODY_VISIBILITY_CIRCUMPOLAR) {
      snprintf(content->grid_bottom_left, sizeof(content->grid_bottom_left), "Always");
      snprintf(content->grid_bottom_right, sizeof(content->grid_bottom_right), "Up");
    } else if (core.visibility == BODY_VISIBILITY_NEVER_RISES) {
      snprintf(content->grid_bottom_left, sizeof(content->grid_bottom_left), "Below");
      snprintf(content->grid_bottom_right, sizeof(content->grid_bottom_right), "Horizon");
    } else {
      if (core.rise_ts != BODY_TIMESTAMP_INVALID) {
        time_t rts = (time_t)core.rise_ts;
        struct tm *rt = localtime(&rts);
        if (rt) {
          content->rise_hour = (uint8_t)rt->tm_hour;
          content->rise_minute = (uint8_t)rt->tm_min;
        }
        msgproc_format_clock_timestamp(core.rise_ts, content->grid_bottom_left,
                                       sizeof(content->grid_bottom_left));
      } else {
        snprintf(content->grid_bottom_left, sizeof(content->grid_bottom_left), "--:--");
      }

      if (core.set_ts != BODY_TIMESTAMP_INVALID) {
        time_t sts = (time_t)core.set_ts;
        struct tm *st = localtime(&sts);
        if (st) {
          content->set_hour = (uint8_t)st->tm_hour;
          content->set_minute = (uint8_t)st->tm_min;
        }
        msgproc_format_clock_timestamp(core.set_ts, content->grid_bottom_right,
                                       sizeof(content->grid_bottom_right));
      } else {
        snprintf(content->grid_bottom_right, sizeof(content->grid_bottom_right), "--:--");
      }
    }
  }

  content->image_resource_id = body_info_get_resource_id_for_variant(core.body_id,
                                                                     core.visual_variant);
  content->image_type = (core.body_id > 8) ? DETAILS_IMAGE_TYPE_PDC : DETAILS_IMAGE_TYPE_BITMAP;

  // Optional BODY_TRAJECTORY (bodies only: 6 points = 3 past + 3 future)
  Tuple *traj_tuple = dict_find(iter, MESSAGE_KEY_BODY_TRAJECTORY);
  const size_t expected_traj_bytes = (size_t)(DETAILS_TRAJECTORY_POINTS_EACH * 2) *
                                     sizeof(BodyTrajPointWire);
  if (traj_tuple && traj_tuple->type == TUPLE_BYTE_ARRAY &&
      traj_tuple->length >= expected_traj_bytes) {
    const uint8_t *raw = traj_tuple->value->data;
    for (int i = 0; i < DETAILS_TRAJECTORY_POINTS_EACH; ++i) {
      BodyTrajPointWire pt;
      memcpy(&pt, raw + (size_t)i * sizeof(BodyTrajPointWire), sizeof(BodyTrajPointWire));
      content->trajectory_past[i].d_az_deg = pt.d_az_deg;
      content->trajectory_past[i].d_alt_deg = pt.d_alt_deg;
    }
    const size_t fut_offset = (size_t)DETAILS_TRAJECTORY_POINTS_EACH * sizeof(BodyTrajPointWire);
    for (int i = 0; i < DETAILS_TRAJECTORY_POINTS_EACH; ++i) {
      BodyTrajPointWire pt;
      memcpy(&pt, raw + fut_offset + (size_t)i * sizeof(BodyTrajPointWire),
             sizeof(BodyTrajPointWire));
      content->trajectory_future[i].d_az_deg = pt.d_az_deg;
      content->trajectory_future[i].d_alt_deg = pt.d_alt_deg;
    }
    content->has_trajectory = true;
  }

  // Optional BODY_EVENTS (chronological list of upcoming body events)
  Tuple *events_tuple = dict_find(iter, MESSAGE_KEY_BODY_EVENTS);
  if (events_tuple && events_tuple->type == TUPLE_BYTE_ARRAY &&
      events_tuple->length >= sizeof(BodyEventRecord)) {
    uint8_t count = (uint8_t)(events_tuple->length / sizeof(BodyEventRecord));
    if (count > BODY_MAX_EVENTS) {
      count = BODY_MAX_EVENTS;
    }
    memcpy(content->events, events_tuple->value->data,
           (size_t)count * sizeof(BodyEventRecord));
    content->event_count = count;
  }

  return true;
}

const char* msgproc_format_time(int hour, int minute, char *buffer, size_t buffer_size) {
  if (!buffer || buffer_size == 0) {
    return "--:--";
  }
  if (hour < 0 || hour >= 24 || minute < 0 || minute >= 60) {
    snprintf(buffer, buffer_size, "--:--");
    return buffer;
  }

  if (clock_is_24h_style()) {
    snprintf(buffer, buffer_size, "%02d:%02d", hour, minute);
  } else {
    bool is_pm = (hour >= 12);
    int display_hour = hour % 12;
    if (display_hour == 0) display_hour = 12;
    snprintf(buffer, buffer_size, "%d:%02d%s", display_hour, minute, is_pm ? "PM" : "AM");
  }

  return buffer;
}

const char* msgproc_format_clock_timestamp(int32_t timestamp, char *buffer, size_t buffer_size) {
  if (!buffer || buffer_size == 0) {
    return "--:--";
  }
  if (timestamp == BODY_TIMESTAMP_INVALID) {
    snprintf(buffer, buffer_size, "--:--");
    return buffer;
  }

  time_t ts = (time_t)timestamp;
  struct tm *t = localtime(&ts);
  if (!t) {
    snprintf(buffer, buffer_size, "--:--");
    return buffer;
  }
  return msgproc_format_time(t->tm_hour, t->tm_min, buffer, buffer_size);
}

const char* msgproc_format_event_timestamp(int32_t timestamp, char *buffer, size_t buffer_size) {
  if (!buffer || buffer_size == 0) {
    return "--:--";
  }
  if (timestamp == BODY_TIMESTAMP_INVALID) {
    snprintf(buffer, buffer_size, "--:--");
    return buffer;
  }

  time_t now_ts = time(NULL);
  struct tm now_tm;
  struct tm *tmp = localtime(&now_ts);
  if (!tmp) {
    return msgproc_format_clock_timestamp(timestamp, buffer, buffer_size);
  }
  now_tm = *tmp;

  time_t ev_ts = (time_t)timestamp;
  struct tm ev_tm;
  tmp = localtime(&ev_ts);
  if (!tmp) {
    snprintf(buffer, buffer_size, "--:--");
    return buffer;
  }
  ev_tm = *tmp;

  char clock_buf[12];
  msgproc_format_time(ev_tm.tm_hour, ev_tm.tm_min, clock_buf, sizeof(clock_buf));

  bool same_year = (ev_tm.tm_year == now_tm.tm_year);
  if (same_year && ev_tm.tm_yday == now_tm.tm_yday) {
    snprintf(buffer, buffer_size, "Today %s", clock_buf);
  } else if ((same_year && ev_tm.tm_yday == now_tm.tm_yday + 1) ||
             (ev_ts > now_ts && (ev_ts - now_ts) < 48 * 3600 &&
              ev_tm.tm_mday != now_tm.tm_mday &&
              ((ev_tm.tm_yday == now_tm.tm_yday + 1) || (ev_tm.tm_yday == 0 && now_tm.tm_mon == 11)))) {
    snprintf(buffer, buffer_size, "Tmrw %s", clock_buf);
  } else if (same_year) {
    const char *mon = (ev_tm.tm_mon >= 0 && ev_tm.tm_mon < 12) ? MONTH_ABBR[ev_tm.tm_mon] : "???";
    snprintf(buffer, buffer_size, "%s %d, %s", mon, ev_tm.tm_mday, clock_buf);
  } else {
    const char *mon = (ev_tm.tm_mon >= 0 && ev_tm.tm_mon < 12) ? MONTH_ABBR[ev_tm.tm_mon] : "???";
    snprintf(buffer, buffer_size, "%s %d, %d", mon, ev_tm.tm_mday, ev_tm.tm_year + 1900);
  }

  return buffer;
}

void msgproc_format_event_title(const BodyEventRecord *ev, int body_id,
                                char *buffer, size_t buffer_size) {
  if (!ev || !buffer || buffer_size == 0) {
    return;
  }

  BodyEventType t = (BodyEventType)ev->type;
  if (t == BODY_EVENT_RISE) {
    snprintf(buffer, buffer_size, "%s",
             body_id == 9 ? "Sunrise" : (body_id == 0 ? "Moonrise" : "Rise"));
    return;
  }
  if (t == BODY_EVENT_SET) {
    snprintf(buffer, buffer_size, "%s",
             body_id == 9 ? "Sunset" : (body_id == 0 ? "Moonset" : "Set"));
    return;
  }

  const char *base = (t < BODY_EVENT_TYPE_COUNT) ? EVENT_LABELS[t] : "Event";
  if (t == BODY_EVENT_UPPER_TRANSIT || t == BODY_EVENT_SOLAR_NOON ||
      t == BODY_EVENT_GREATEST_ELONG_EAST || t == BODY_EVENT_GREATEST_ELONG_WEST) {
    snprintf(buffer, buffer_size, "%s (%d°)", base, (int)ev->meta);
  } else if (t == BODY_EVENT_SOLAR_ECLIPSE_PARTIAL && ev->meta > 0) {
    snprintf(buffer, buffer_size, "Solar Ecl. (%d%%)", (int)ev->meta);
  } else if (t == BODY_EVENT_PEAK_MAGNITUDE) {
    int mag_abs = abs((int)ev->meta);
    snprintf(buffer, buffer_size, "Peak Mag %c%d.%d",
             ev->meta < 0 ? '-' : '+', mag_abs / 10, mag_abs % 10);
  } else {
    snprintf(buffer, buffer_size, "%s", base);
  }
}

bool msgproc_unpack_home_summary(DictionaryIterator *iter, HomeSummaryPayload *out) {
  if (!iter || !out) {
    return false;
  }

  Tuple *summary_tuple = dict_find(iter, MESSAGE_KEY_HOME_SUMMARY);
  if (!summary_tuple || summary_tuple->type != TUPLE_BYTE_ARRAY ||
      summary_tuple->length < sizeof(HomeSummaryPayload)) {
    return false;
  }

  HomeSummaryPayload payload;
  memcpy(&payload, summary_tuple->value->data, sizeof(HomeSummaryPayload));
  if (payload.version != HOME_SUMMARY_VERSION) {
    return false;
  }

  *out = payload;
  return true;
}

const char* msgproc_get_moon_phase_name(uint8_t phase_idx) {
  if (phase_idx >= ARRAY_LENGTH(MOON_PHASES)) {
    return "--";
  }

  time_t now = time(NULL);
  struct tm *t = localtime(&now);
  if (t && t->tm_mon == 9 && t->tm_mday == 31) {
    if (phase_idx == 3) return "Ghastly Gibus";
    if (phase_idx == 5) return "Ghostly Gibus";
  }

  return MOON_PHASES[phase_idx];
}
