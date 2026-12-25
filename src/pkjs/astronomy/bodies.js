var Astronomy = require('astronomy-engine');
var Constellations = require('./constellations');

// Constellation names in order (matching BODY_NAMES indices 10-28)
var CONSTELLATION_NAMES = [
  'Aries', 'Taurus', 'Gemini', 'Cancer', 'Leo', 'Virgo',
  'Libra', 'Scorpius', 'Sagittarius', 'Capricornus', 'Aquarius', 'Pisces',
  'Orion', 'Ursa Major', 'Ursa Minor', 'Cassiopeia', 'Cygnus', 'Crux', 'Lyra'
];

// Visibility states (must match BODY_VISIBILITY_* in C msgproc.h)
var VISIBILITY_NORMAL = 0;
var VISIBILITY_CIRCUMPOLAR = 1;
var VISIBILITY_NEVER_RISES = 2;

var PROGRESS_MAX = 65536;
var PROGRESS_QUARTER = 16384; // 12 o'clock (upper transit)
var PROGRESS_HALF = 32768;    // 3 o'clock (set)
var PROGRESS_THREE_QTR = 49152; // 6 o'clock (lower transit)

function resolveBody(body) {
  if (!body) {
    throw new Error('Body is required');
  }
  return body;
}

function isConstellation(body) {
  return CONSTELLATION_NAMES.indexOf(body) !== -1;
}

function clamp(v, lo, hi) {
  return Math.min(hi, Math.max(lo, v));
}

function wrapDeltaDeg(delta) {
  var d = delta;
  while (d > 180) d -= 360;
  while (d < -180) d += 360;
  return d;
}

function getHorizontal(body, observer, date) {
  var when = date || new Date();

  // Check if this is a constellation (index >= 10)
  var constellationIndex = CONSTELLATION_NAMES.indexOf(body);

  if (constellationIndex !== -1) {
    // Use fixed RA/Dec from constellations.js
    var coords = Constellations.CONSTELLATION_COORDS[constellationIndex];
    var horConst = Astronomy.Horizon(when, observer, coords.ra / 15, coords.dec, Astronomy.Refraction.Normal);
    return {
      azimuth: horConst.azimuth,
      altitude: horConst.altitude
    };
  } else {
    // Use astronomy engine for planets, moon, sun
    var equ = Astronomy.Equator(resolveBody(body), when, observer, true, true);
    var hor = Astronomy.Horizon(when, observer, equ.ra, equ.dec, Astronomy.Refraction.Normal);
    return {
      azimuth: hor.azimuth,
      altitude: hor.altitude
    };
  }
}

function getIllumination(body, date) {
  var when = date || new Date();
  return Astronomy.Illumination(resolveBody(body), when);
}

function getRiseSet(body, observer, date) {
  var when = date || new Date();
  var rise = Astronomy.SearchRiseSet(resolveBody(body), observer, +1, when, 99);
  var set = Astronomy.SearchRiseSet(resolveBody(body), observer, -1, when, 99);
  return {
    rise: rise ? rise.date : null,
    set: set ? set.date : null
  };
}

/**
 * Compute authoritative bracketing rise/set cycle, visibility state, and normalized
 * clockwise ring progress [0..65535]:
 *   0     = 9 o'clock (Rise)
 *   16384 = 12 o'clock (Upper Transit / Culmination)
 *   32768 = 3 o'clock (Set)
 *   49152 = 6 o'clock (Lower Transit / Antitransit)
 */
function getRiseSetCycle(body, observer, date, horizontal) {
  var when = date || new Date();
  var resolved = resolveBody(body);
  var hor = horizontal || getHorizontal(resolved, observer, when);
  var nowMs = when.getTime();
  var isAbove = (hor.altitude >= 0);

  function hourAngleProgress() {
    try {
      var ha = Astronomy.HourAngle(resolved, when, observer); // [0..24), 0=culmination(12h)
      var shifted = (ha + 6) % 24; // 0h -> 12 o'clock (6/24 = 0.25)
      return clamp(Math.round((shifted / 24) * PROGRESS_MAX), 0, PROGRESS_MAX - 1);
    } catch (e) {
      return isAbove ? PROGRESS_QUARTER : PROGRESS_THREE_QTR;
    }
  }

  if (isAbove) {
    var prevRise = Astronomy.SearchRiseSet(resolved, observer, +1, when, -2);
    var nextSet = Astronomy.SearchRiseSet(resolved, observer, -1, when, +2);

    if (!prevRise || !nextSet) {
      return {
        rise: prevRise ? prevRise.date : null,
        set: nextSet ? nextSet.date : null,
        progress: hourAngleProgress(),
        visibility: VISIBILITY_CIRCUMPOLAR
      };
    }

    var riseMs = prevRise.date.getTime();
    var setMs = nextSet.date.getTime();
    var progress = PROGRESS_QUARTER;

    if (setMs > riseMs) {
      var transit = null;
      try {
        transit = Astronomy.SearchHourAngle(resolved, observer, 0, prevRise.date, +1);
      } catch (e) {
        transit = null;
      }

      var transitMs = transit && transit.time ? transit.time.date.getTime() : null;
      if (transitMs !== null && transitMs > riseMs && transitMs < setMs) {
        if (nowMs <= transitMs) {
          progress = Math.round(((nowMs - riseMs) / (transitMs - riseMs)) * PROGRESS_QUARTER);
        } else {
          progress = PROGRESS_QUARTER + Math.round(((nowMs - transitMs) / (setMs - transitMs)) * PROGRESS_QUARTER);
        }
      } else {
        progress = Math.round(((nowMs - riseMs) / (setMs - riseMs)) * PROGRESS_HALF);
      }
    }

    return {
      rise: prevRise.date,
      set: nextSet.date,
      progress: clamp(progress, 0, PROGRESS_HALF),
      visibility: VISIBILITY_NORMAL
    };
  } else {
    var prevSet = Astronomy.SearchRiseSet(resolved, observer, -1, when, -2);
    var nextRise = Astronomy.SearchRiseSet(resolved, observer, +1, when, +2);

    if (!prevSet || !nextRise) {
      return {
        rise: nextRise ? nextRise.date : null,
        set: prevSet ? prevSet.date : null,
        progress: hourAngleProgress(),
        visibility: VISIBILITY_NEVER_RISES
      };
    }

    var prevSetMs = prevSet.date.getTime();
    var nextRiseMs = nextRise.date.getTime();
    var belowProgress = PROGRESS_THREE_QTR;

    if (nextRiseMs > prevSetMs) {
      var lower = null;
      try {
        lower = Astronomy.SearchHourAngle(resolved, observer, 12, prevSet.date, +1);
      } catch (e) {
        lower = null;
      }

      var lowerMs = lower && lower.time ? lower.time.date.getTime() : null;
      if (lowerMs !== null && lowerMs > prevSetMs && lowerMs < nextRiseMs) {
        if (nowMs <= lowerMs) {
          belowProgress = PROGRESS_HALF + Math.round(((nowMs - prevSetMs) / (lowerMs - prevSetMs)) * PROGRESS_QUARTER);
        } else {
          belowProgress = PROGRESS_THREE_QTR + Math.round(((nowMs - lowerMs) / (nextRiseMs - lowerMs)) * PROGRESS_QUARTER);
        }
      } else {
        belowProgress = PROGRESS_HALF + Math.round(((nowMs - prevSetMs) / (nextRiseMs - prevSetMs)) * PROGRESS_HALF);
      }
    }

    return {
      rise: nextRise.date,
      set: prevSet.date,
      progress: clamp(belowProgress, PROGRESS_HALF, PROGRESS_MAX - 1),
      visibility: VISIBILITY_NORMAL
    };
  }
}

/**
 * Sample horizontal delta trajectory around `date` at fixed `stepMinutes` intervals.
 * Ordered closest-to-body (index 0) -> farthest (index countEach - 1).
 */
function getTrajectorySamples(body, observer, date, stepMinutes, countEach, horizontalNow) {
  var when = date || new Date();
  var stepMs = (stepMinutes || 60) * 60 * 1000;
  var count = countEach || 3;
  var horNow = horizontalNow || getHorizontal(body, observer, when);
  var nowMs = when.getTime();

  var past = [];
  var future = [];

  for (var i = 1; i <= count; i++) {
    var pastHor = getHorizontal(body, observer, new Date(nowMs - i * stepMs));
    past.push({
      dAz: Math.round(wrapDeltaDeg(pastHor.azimuth - horNow.azimuth)),
      dAlt: Math.round(pastHor.altitude - horNow.altitude)
    });

    var futHor = getHorizontal(body, observer, new Date(nowMs + i * stepMs));
    future.push({
      dAz: Math.round(wrapDeltaDeg(futHor.azimuth - horNow.azimuth)),
      dAlt: Math.round(futHor.altitude - horNow.altitude)
    });
  }

  return {
    past: past,
    future: future
  };
}

/**
 * Compute visual asset variant index, signed phase angle [0..359], illumination %,
 * and visual magnitude for pre-rendered watch resources.
 *
 * Variant conventions (shared with C body_info.c):
 *   - Moon (0), Mercury (1), Venus (2): 0..7 phase buckets
 *       0=New, 1=Waxing/Right Crescent, 2=Right Quarter, 3=Right Gibbous,
 *       4=Full, 5=Left Gibbous, 6=Left Quarter, 7=Left Crescent
 *   - Mars (3): 0=Full (>=96% lit), 1=Evening (right-lit) Gibbous, 2=Morning (left-lit) Gibbous
 *   - Saturn (5): 0=Edge-on (|ring_tilt|<8°), 1=Mid (8°..18°), 2=Wide (>=18°)
 *   - Others: 0
 */
function getVisualState(bodyName, date) {
  var when = date || new Date();
  var state = {
    variant: 0,
    phaseDeg: 0,
    illumPct: 0,
    mag: 0,
    hasMag: false,
    hasPhase: false
  };

  if (isConstellation(bodyName)) {
    return state;
  }

  if (bodyName === 'Sun') {
    state.illumPct = 100;
    state.phaseDeg = 180;
    return state;
  }

  var illum = Astronomy.Illumination(bodyName, when);
  state.mag = illum.mag;
  state.hasMag = true;
  state.illumPct = clamp(Math.round(illum.phase_fraction * 100), 0, 100);
  state.hasPhase = true;

  if (bodyName === 'Moon') {
    var moonAngle = Astronomy.MoonPhase(when); // 0=New, 90=1stQ, 180=Full, 270=3rdQ
    state.phaseDeg = Math.round(moonAngle) % 360;
    state.variant = Math.floor(((moonAngle + 22.5) % 360) / 45);
    return state;
  }

  if (bodyName === 'Mercury' || bodyName === 'Venus') {
    // Illumination.phase_angle is unsigned [0..180] (0=Full, 180=New).
    // Evening visibility (east of Sun) -> Sun is to west/right -> right limb lit [0..180].
    // Morning visibility (west of Sun) -> Sun is to east/left -> left limb lit [180..360].
    var elong = Astronomy.Elongation(bodyName, when);
    var signedPhase = (elong.visibility === 'evening')
      ? ((180 - illum.phase_angle + 360) % 360)
      : ((180 + illum.phase_angle) % 360);
    state.phaseDeg = Math.round(signedPhase) % 360;
    state.variant = Math.floor(((signedPhase + 22.5) % 360) / 45);
    return state;
  }

  if (bodyName === 'Mars') {
    var marsElong = Astronomy.Elongation('Mars', when);
    var marsPhase = (marsElong.visibility === 'evening')
      ? ((180 - illum.phase_angle + 360) % 360)
      : ((180 + illum.phase_angle) % 360);
    state.phaseDeg = Math.round(marsPhase) % 360;
    if (illum.phase_fraction >= 0.96) {
      state.variant = 0; // Full
    } else {
      state.variant = (marsElong.visibility === 'evening') ? 1 : 2;
    }
    return state;
  }

  if (bodyName === 'Saturn') {
    var absTilt = Math.abs(illum.ring_tilt || 0);
    state.phaseDeg = 180;
    if (absTilt < 8) {
      state.variant = 0; // Edge-on
    } else if (absTilt < 18) {
      state.variant = 1; // Moderate tilt
    } else {
      state.variant = 2; // Wide tilt
    }
    return state;
  }

  // Jupiter, Uranus, Neptune, Pluto
  state.phaseDeg = 180;
  state.variant = 0;
  return state;
}

module.exports = {
  VISIBILITY_NORMAL: VISIBILITY_NORMAL,
  VISIBILITY_CIRCUMPOLAR: VISIBILITY_CIRCUMPOLAR,
  VISIBILITY_NEVER_RISES: VISIBILITY_NEVER_RISES,
  isConstellation: isConstellation,
  getHorizontal: getHorizontal,
  getIllumination: getIllumination,
  getRiseSet: getRiseSet,
  getRiseSetCycle: getRiseSetCycle,
  getTrajectorySamples: getTrajectorySamples,
  getVisualState: getVisualState
};
