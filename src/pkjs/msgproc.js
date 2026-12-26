// Message processing utilities for body/details window
/**
 * Byte-aligned little-endian AppMessage payloads (replaces legacy 7-byte bit-packing):
 *
 * 1. BODY_CORE (24 bytes):
 *    offset  0: uint8  version (= 1)
 *    offset  1: uint8  body_id [0..28]
 *    offset  2: uint8  visual_variant (phase/ring-tilt sprite index)
 *    offset  3: uint8  visibility (0=normal, 1=circumpolar, 2=never_rises)
 *    offset  4: uint8  flags (bit0=has_rise_set_progress, bit1=has_phase, bit2=has_mag)
 *    offset  5: uint8  illum_pct [0..100]
 *    offset  6: int16  azimuth_deg [0..359]
 *    offset  8: int16  altitude_deg [-90..90]
 *    offset 10: int16  mag_x10 (magnitude * 10)
 *    offset 12: uint16 rise_set_progress [0..65535]
 *    offset 14: int32  rise_ts (Unix UTC seconds, 0 if invalid)
 *    offset 18: int32  set_ts  (Unix UTC seconds, 0 if invalid)
 *    offset 22: int16  phase_deg [0..359]
 *
 * 2. BODY_TRAJECTORY (24 bytes, sent only for bodies 0..9):
 *    6 x { int16 d_az_deg, int16 d_alt_deg }
 *    [0..2] = past (-1h, -2h, -3h), [3..5] = future (+1h, +2h, +3h)
 *
 * 3. BODY_EVENTS (N * 6 bytes, up to 16 events, sent only for bodies 0..9):
 *    N x { uint8 type, int8 meta, int32 timestamp }
 */

var Keys = require('message_keys');
var Bodies = require('./astronomy/bodies');
var Events = require('./astronomy/events');
var logger = require('./logger');

var BODY_CORE_VERSION = 1;
var BODY_CORE_BYTES = 24;
var HOME_SUMMARY_VERSION = 1;
var HOME_SUMMARY_BYTES = 8;
var TRAJECTORY_POINTS_EACH = 3;
var TRAJECTORY_STEP_MINUTES = 60;

var BODY_FLAG_HAS_RISE_SET_PROGRESS = 1 << 0;
var BODY_FLAG_HAS_PHASE = 1 << 1;
var BODY_FLAG_HAS_MAGNITUDE = 1 << 2;

var MAX_TIME_T = 2147483647;

// Body names keyed by body id (must stay in sync with watch side)
var BODY_NAMES = [
  'Moon',
  'Mercury',
  'Venus',
  'Mars',
  'Jupiter',
  'Saturn',
  'Uranus',
  'Neptune',
  'Pluto',
  'Sun',
  // +12 traditional zodiac constellations
  'Aries',
  'Taurus',
  'Gemini',
  'Cancer',
  'Leo',
  'Virgo',
  'Libra',
  'Scorpius',
  'Sagittarius',
  'Capricornus',
  'Aquarius',
  'Pisces',
  // +7 other notable ones
  'Orion',
  'Ursa Major',
  'Ursa Minor',
  'Cassiopeia',
  'Cygnus',
  'Crux',
  'Lyra'
];

function clamp(value, min, max) {
  return Math.min(max, Math.max(min, value));
}

function toByteArray(uint8Array) {
  var out = new Array(uint8Array.length);
  for (var i = 0; i < uint8Array.length; i++) {
    out[i] = uint8Array[i];
  }
  return out;
}

function dateToSafeUnixSec(d) {
  if (!d) {
    return 0;
  }
  var ts = Math.floor(d.getTime() / 1000);
  if (ts <= 0 || ts > MAX_TIME_T) {
    return 0;
  }
  return ts;
}

function buildBodyPayloads(bodyId, observer, date) {
  var bodyName = BODY_NAMES[bodyId];
  if (!bodyName) {
    throw new Error('Unknown body id: ' + bodyId);
  }
  if (!observer) {
    throw new Error('Observer required to compute body payloads');
  }

  var when = date || new Date();
  var isSolarSystemBody = (bodyId <= 9); // Moon (0), planets (1-8), Sun (9)

  var horizontal = { azimuth: 0, altitude: 0 };
  try {
    horizontal = Bodies.getHorizontal(bodyName, observer, when);
  } catch (err) {
    logger.log('Warning: Horizontal calc failed for ' + bodyName + ': ' + err.message);
  }

  var visual = { variant: 0, phaseDeg: 0, illumPct: 0, mag: 0, hasMag: false, hasPhase: false };
  try {
    visual = Bodies.getVisualState(bodyName, when);
  } catch (err) {
    logger.log('Warning: Visual state calc failed for ' + bodyName + ': ' + err.message);
  }

  var cycle = {
    rise: null,
    set: null,
    progress: 0,
    visibility: Bodies.VISIBILITY_NORMAL
  };
  var hasProgress = false;
  if (isSolarSystemBody) {
    try {
      cycle = Bodies.getRiseSetCycle(bodyName, observer, when, horizontal);
      hasProgress = true;
    } catch (err) {
      logger.log('Warning: Rise/set cycle calc failed for ' + bodyName + ': ' + err.message);
    }
  }

  // --- Encode BODY_CORE (24 bytes, little-endian) ---
  var coreBuf = new ArrayBuffer(BODY_CORE_BYTES);
  var coreView = new DataView(coreBuf);
  var flags = 0;
  if (hasProgress) flags |= BODY_FLAG_HAS_RISE_SET_PROGRESS;
  if (visual.hasPhase) flags |= BODY_FLAG_HAS_PHASE;
  if (visual.hasMag) flags |= BODY_FLAG_HAS_MAGNITUDE;

  var azDeg = ((Math.round(horizontal.azimuth || 0) % 360) + 360) % 360;
  var altDeg = clamp(Math.round(horizontal.altitude || 0), -90, 90);
  var magX10 = clamp(Math.round((visual.mag || 0) * 10), -32768, 32767);

  coreView.setUint8(0, BODY_CORE_VERSION);
  coreView.setUint8(1, bodyId & 0xFF);
  coreView.setUint8(2, visual.variant & 0xFF);
  coreView.setUint8(3, cycle.visibility & 0xFF);
  coreView.setUint8(4, flags & 0xFF);
  coreView.setUint8(5, clamp(visual.illumPct, 0, 100));
  coreView.setInt16(6, azDeg, true);
  coreView.setInt16(8, altDeg, true);
  coreView.setInt16(10, magX10, true);
  coreView.setUint16(12, clamp(Math.round(cycle.progress || 0), 0, 65535), true);
  coreView.setInt32(14, dateToSafeUnixSec(cycle.rise), true);
  coreView.setInt32(18, dateToSafeUnixSec(cycle.set), true);
  coreView.setInt16(22, clamp(Math.round(visual.phaseDeg || 0), 0, 359), true);

  // --- Encode BODY_TRAJECTORY (24 bytes, bodies only) ---
  var trajBytes = null;
  if (isSolarSystemBody) {
    try {
      var traj = Bodies.getTrajectorySamples(
        bodyName, observer, when, TRAJECTORY_STEP_MINUTES, TRAJECTORY_POINTS_EACH, horizontal
      );
      var trajBuf = new ArrayBuffer(TRAJECTORY_POINTS_EACH * 2 * 4);
      var trajView = new DataView(trajBuf);
      var off = 0;
      for (var p = 0; p < TRAJECTORY_POINTS_EACH; p++) {
        trajView.setInt16(off, clamp(traj.past[p].dAz, -180, 180), true);
        trajView.setInt16(off + 2, clamp(traj.past[p].dAlt, -180, 180), true);
        off += 4;
      }
      for (var f = 0; f < TRAJECTORY_POINTS_EACH; f++) {
        trajView.setInt16(off, clamp(traj.future[f].dAz, -180, 180), true);
        trajView.setInt16(off + 2, clamp(traj.future[f].dAlt, -180, 180), true);
        off += 4;
      }
      trajBytes = new Uint8Array(trajBuf);
    } catch (err) {
      logger.log('Warning: Trajectory calc failed for ' + bodyName + ': ' + err.message);
    }
  }

  // --- Encode BODY_EVENTS (N * 6 bytes, bodies only) ---
  var eventsBytes = null;
  if (isSolarSystemBody) {
    try {
      var bodyEvents = Events.getBodyEvents(bodyName, observer, when);
      if (bodyEvents && bodyEvents.length > 0) {
        var evBuf = new ArrayBuffer(bodyEvents.length * 6);
        var evView = new DataView(evBuf);
        for (var e = 0; e < bodyEvents.length; e++) {
          var evOff = e * 6;
          evView.setUint8(evOff, bodyEvents[e].type & 0xFF);
          evView.setInt8(evOff + 1, clamp(bodyEvents[e].meta, -128, 127));
          evView.setInt32(evOff + 2, bodyEvents[e].timestamp, true);
        }
        eventsBytes = new Uint8Array(evBuf);
      }
    } catch (err) {
      logger.log('Warning: Body events calc failed for ' + bodyName + ': ' + err.message);
    }
  }

  logger.log(
    'Built payloads for ' + bodyName +
    ' (variant=' + visual.variant +
    ', progress=' + cycle.progress +
    ', vis=' + cycle.visibility +
    ', events=' + (eventsBytes ? (eventsBytes.length / 6) : 0) + ')'
  );

  return {
    core: new Uint8Array(coreBuf),
    trajectory: trajBytes,
    events: eventsBytes
  };
}

function sendBodyData(bodyId, observer, date) {
  var payloads = buildBodyPayloads(bodyId, observer, date);
  var dict = {};
  dict[Keys.BODY_CORE] = toByteArray(payloads.core);
  if (payloads.trajectory) {
    dict[Keys.BODY_TRAJECTORY] = toByteArray(payloads.trajectory);
  }
  if (payloads.events) {
    dict[Keys.BODY_EVENTS] = toByteArray(payloads.events);
  }

  Pebble.sendAppMessage(
    dict,
    function() {
      logger.log('Sent body data for body ' + bodyId);
    },
    function(err) {
      logger.log('Failed to send body data: ' + JSON.stringify(err));
    }
  );
}

function createBodyRequestHandler(observerProvider) {
  return function(payload) {
    logger.log('Processing body request from payload: ' + JSON.stringify(payload));

    var bodyId = null;
    if (payload.hasOwnProperty('REQUEST_BODY')) {
      bodyId = payload['REQUEST_BODY'];
    } else if (payload.hasOwnProperty(Keys.REQUEST_BODY)) {
      bodyId = payload[Keys.REQUEST_BODY];
    }

    if (bodyId === undefined || bodyId === null) {
      return false;
    }

    logger.log('Received body request for body ' + bodyId);

    var observer = (typeof observerProvider === 'function') ? observerProvider() : observerProvider;
    if (!observer) {
      logger.log('Cannot process body request: missing observer');
      return false;
    }

    try {
      sendBodyData(bodyId, observer, new Date());
      return true;
    } catch (err) {
      logger.log('Error handling body request: ' + err.message);
      return false;
    }
  };
}

function buildHomeSummaryPayload(observer, date, claySettings) {
  if (!observer) {
    throw new Error('Observer required to compute home summary');
  }

  var when = date || new Date();
  var todayStart = new Date(when.getFullYear(), when.getMonth(), when.getDate(), 0, 0, 0, 0);
  var todayEnd = new Date(when.getFullYear(), when.getMonth(), when.getDate() + 1, 0, 0, 0, 0);
  var startMs = todayStart.getTime();
  var endMs = todayEnd.getTime();

  // 1. Count enabled astronomical events occurring today
  var eventsToday = 0;
  try {
    var allEvents = Events.getAllEvents(observer, todayStart, claySettings || {});
    var seen = {};
    var categories = Object.keys(allEvents);
    for (var c = 0; c < categories.length; c++) {
      var cat = categories[c];
      var list = allEvents[cat] || [];
      for (var i = 0; i < list.length; i++) {
        var ev = list[i];
        var t = ev && (ev.time || ev.start || ev.peak || ev.date);
        if (!t) continue;
        var ms = t.getTime();
        if (ms >= startMs && ms < endMs) {
          var key = cat + '|' + (ev.body || '') + '|' + (ev.type || '') + '|' +
                    (ev.subtype || '') + '|' + Math.floor(ms / 60000);
          if (!seen[key]) {
            seen[key] = true;
            eventsToday++;
          }
        }
      }
    }
  } catch (err) {
    logger.log('Warning: Home summary events count failed: ' + err.message);
  }

  // 2. Current Sun altitude in degrees
  var sunAltDeg = 0;
  try {
    var sunHor = Bodies.getHorizontal('Sun', observer, when);
    sunAltDeg = clamp(Math.round(sunHor.altitude || 0), -90, 90);
  } catch (err) {
    logger.log('Warning: Home summary Sun calc failed: ' + err.message);
  }

  // 3. Count of planets (Mercury..Pluto, indices 1..8) currently above horizon
  var planetsInSky = 0;
  for (var p = 1; p <= 8; p++) {
    try {
      var pHor = Bodies.getHorizontal(BODY_NAMES[p], observer, when);
      if (pHor && pHor.altitude > 0) {
        planetsInSky++;
      }
    } catch (err) {
      logger.log('Warning: Home summary planet calc failed for ' + BODY_NAMES[p] + ': ' + err.message);
    }
  }

  // 4. Current Moon phase index [0..7] and illumination % [0..100]
  var moonPhaseIdx = 0;
  var moonIllumPct = 0;
  try {
    var moonVisual = Bodies.getVisualState('Moon', when);
    moonPhaseIdx = clamp(moonVisual.variant || 0, 0, 7);
    moonIllumPct = clamp(moonVisual.illumPct || 0, 0, 100);
  } catch (err) {
    logger.log('Warning: Home summary Moon calc failed: ' + err.message);
  }

  var buf = new ArrayBuffer(HOME_SUMMARY_BYTES);
  var view = new DataView(buf);
  view.setUint8(0, HOME_SUMMARY_VERSION);
  view.setUint8(1, clamp(eventsToday, 0, 255));
  view.setInt16(2, sunAltDeg, true);
  view.setUint8(4, clamp(planetsInSky, 0, 8));
  view.setUint8(5, moonPhaseIdx);
  view.setUint8(6, moonIllumPct);
  view.setUint8(7, 0);

  logger.log(
    'Built home summary (eventsToday=' + eventsToday +
    ', sunAlt=' + sunAltDeg +
    ', planetsInSky=' + planetsInSky +
    ', moonPhase=' + moonPhaseIdx +
    ', moonIllum=' + moonIllumPct + '%)'
  );

  return new Uint8Array(buf);
}

function sendHomeSummary(observer, date, claySettings) {
  var payload = buildHomeSummaryPayload(observer, date, claySettings);
  var dict = {};
  dict[Keys.HOME_SUMMARY] = toByteArray(payload);

  Pebble.sendAppMessage(
    dict,
    function() {
      logger.log('Sent home summary');
    },
    function(err) {
      logger.log('Failed to send home summary: ' + JSON.stringify(err));
    }
  );
}

function registerBodyRequestHandler(observerProvider) {
  return createBodyRequestHandler(observerProvider);
}

module.exports = {
  BODY_NAMES: BODY_NAMES,
  buildBodyPayloads: buildBodyPayloads,
  sendBodyData: sendBodyData,
  buildHomeSummaryPayload: buildHomeSummaryPayload,
  sendHomeSummary: sendHomeSummary,
  registerBodyRequestHandler: registerBodyRequestHandler
};
