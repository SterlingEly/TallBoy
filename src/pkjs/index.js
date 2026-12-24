// ============================================================
// TallBoy -- src/pkjs/index.js  v3.72
// PebbleKit JS: weather, solar, AQI, config page
//
// The phone side of the face. The watch (src/main.c) never touches the
// network, so this file does three jobs:
//  1. Weather, UV and sunrise/sunset from the Open-Meteo forecast API, and
//     US AQI from the Open-Meteo air-quality API. Both are fetched together at
//     startup and every 30 minutes, from one position fix, and sent to the
//     watch as one message with the message keys in appinfo.json. Fields the API did not return are left out of the
//     message, so the watch keeps showing nothing rather than a false zero.
//  2. The settings page: built in config.js (with settings_kit.js, which the
//     other faces share), shown on 'showConfiguration'.
//  3. Settings storage: saved in localStorage under STORAGE_KEY and sent to
//     the watch as the Cfg* message keys on 'webviewclosed'.
// Do not rename STORAGE_KEY or any message key: that drops users' saved
// settings. The header version tracks the last JS change (v3.72), which matches
// the watch version since v3.72. v3.71: grouped info-line picker and the wide-slot migration in loadSettings().
// v3.72: the settings page moved to config.js and the shared settings kit; "1 min" is the default info mode.
// ============================================================

var Config = require('./config');
var K = require('./settings_kit');   // SPLIT: the combos that became a main value and an extra

var STORAGE_KEY = 'tallboy_settings_v362';

// Color mode values:
//   0 = DYNAMIC (legacy alias for medium — not exposed in UI)
//   1 = STATIC  (custom color picker)
//   2 = PACE_DARK   (dark palette, white fg)
//   3 = PACE_MED    (medium palette, white fg)  <- default
//   4 = PACE_LIGHT  (soft pastel palette, black fg)
//   5 = PACE_VIVID  (boldest palette, black fg)

var DEFAULT_SETTINGS = {
  v: 3,   // settings format: 2 = v3.71 slot IDs, 3 = main plus extra on wide lines (see loadSettings)
  infoMode:   3, infoLayout: 1,   // 3 = "Shake" (default since 2026-12-10; "1 min" (4) from v3.72, debug (0) before)
  // First-run lines; must match s_cfg_wide / s_cfg_stack in src/main.c (see there for what each is, and
  // ROUND_DEFAULTS and APLITE_LINES below for the round and aplite ones). Set by Sterling 2026-12-11.
  wide:    [3, 5, 0, 6, 17, 0],
  // Each wide line's extra (main plus extra, 2026-12-24; 0 none): steps + distance, as the old steps · distance
  // combo drew. Must match s_cfg_wide_x in src/main.c. Classic (aplite) takes no extras.
  wideX:   [0, 0, 0, 7, 0, 0],
  stack:   [3, 6, 7, 9, 10, 5, 23, 15],
  tempUnit: 0, distUnit: 0, invert: 0,
  leadingZero: 1,   // 12-hour clock: 1 shows 08:04, 0 shows 8:04
  btBuzz: 1,        // 1 double-buzzes when the phone disconnects, 0 stays quiet
  // Large wide lines (2026-12-23): bit 0 one large line above the digits, bit 1 below; 0 keeps the small lines.
  // Only basalt, diorite, flint, emery and gabbro draw them (HAS_LARGE in src/main.c); the others ignore it.
  wideLarge: 0,
  colorMode: 3,
  // Custom colors, each a 6-bit GColor value (0 black, 63 white). colShadow is the hour digits' shadow;
  // colShColon and colShM (2026-12-11) the colon's and the minutes'. colLines holds one color per info line slot:
  // the six wide slots, then the eight stacked ones. colInfo, the one info color before that, is only read from
  // older saves (see loadSettings) and is no longer sent.
  colBg: 32, colDigH: 63, colDigM: 63, colColon: 63,
  colShadow: 0, colShColon: 0, colShM: 0,
  colLines: [63, 63, 63, 63, 63, 63, 63, 63, 63, 63, 63, 63, 63, 63]
};

// Aplite's own first-run lines (no Pebble Health there); must match the PBL_PLATFORM_APLITE s_cfg_wide /
// s_cfg_stack in src/main.c. Wide: day & date, weather / sun times, battery · Bluetooth. Stacked: day, date,
// weather, UV, sunrise, sunset, day/night left, battery.
var APLITE_LINES = { wide: [3, 5, 0, 17, 20, 0], stack: [1, 2, 5, 22, 12, 13, 23, 15] };

// Round watches shake to the wide view (Sterling, 2026-12-11); must match s_cfg_info_layout and the
// PBL_PLATFORM_CHALK s_cfg_wide in src/main.c. Gabbro keeps the 2/2 wide lines above; chalk fits one each way.
var ROUND_INFO_LAYOUT = 0;   // Wide
var CHALK_WIDE = [3, 0, 0, 6, 0, 0];   // with DEFAULT_SETTINGS.wideX: steps + distance below

// The SDK platform name of the connected watch ('aplite', 'basalt', ...), or '' if the phone can't say.
function watchPlatform() {
  try { return Pebble.getActiveWatchInfo().platform || ''; } catch (e) { return ''; }
}

// The defaults for this watch: DEFAULT_SETTINGS, with aplite's own lines on an aplite watch and the wide view on a
// round one.
function defaultSettings() {
  var d = JSON.parse(JSON.stringify(DEFAULT_SETTINGS));
  var p = watchPlatform();
  if (p === 'aplite') { d.wide = APLITE_LINES.wide.slice(); d.stack = APLITE_LINES.stack.slice(); d.wideX = [0, 0, 0, 0, 0, 0]; }
  if (p === 'chalk' || p === 'gabbro') d.infoLayout = ROUND_INFO_LAYOUT;
  if (p === 'chalk') d.wide = CHALK_WIDE.slice();
  return d;
}

function loadSettings() {
  try {
    var saved = localStorage.getItem(STORAGE_KEY);
    if (saved) {
      var p = JSON.parse(saved), d = defaultSettings();
      // Before v3.71 four options drew more on wide lines than in the stacked column. Those wide
      // forms are combos of their own now; move saved wide lines to the combo that draws the same.
      if (p.v !== 2 && p.wide) {
        var moved = { 6: 31, 10: 32, 27: 33, 9: 19 };
        for (var w = 0; w < p.wide.length; w++) if (moved[p.wide[w]]) p.wide[w] = moved[p.wide[w]];
      }
      // Main plus extra (v3): a wide line saved with a combo that now splits becomes its main value and extra,
      // once (settings_kit SPLIT). Classic (aplite) keeps its combos: it takes no extras.
      var wide = fillSlots(p.wide, d.wide, SLOT_ID_COUNT), wideX = fillSlots(p.wideX, d.wideX, SLOT_ID_COUNT);
      if (p.v !== 3) {
        wideX = [0, 0, 0, 0, 0, 0];
        if (watchPlatform() !== 'aplite') {
          for (var x = 0; x < wide.length; x++) {
            var pair = K.SPLIT[wide[x]];
            if (pair) { wide[x] = pair[0]; wideX[x] = pair[1]; }
          }
        }
      }
      return {
        v:          3,
        infoMode:   p.infoMode   !== undefined ? p.infoMode   : d.infoMode,
        infoLayout: p.infoLayout !== undefined ? p.infoLayout : d.infoLayout,
        wide:       wide,
        wideX:      wideX,
        stack:      fillSlots(p.stack, d.stack, SLOT_ID_COUNT),
        tempUnit:   p.tempUnit   !== undefined ? p.tempUnit   : d.tempUnit,
        distUnit:   p.distUnit   !== undefined ? p.distUnit   : d.distUnit,
        invert:     p.invert     !== undefined ? p.invert     : d.invert,
        leadingZero: p.leadingZero !== undefined ? p.leadingZero : d.leadingZero,
        btBuzz:     p.btBuzz     !== undefined ? p.btBuzz     : d.btBuzz,
        wideLarge:  p.wideLarge  !== undefined ? (p.wideLarge & 3) : d.wideLarge,
        // 0 (DYNAMIC) is the pre-v3.6 name for the medium palette; the page has no button for it, so show and send
        // it as 3 (PACE_MED), which the watch draws the same way. Anything else out of range gets the default.
        colorMode:  normalizeColorMode(p.colorMode, d.colorMode),
        colBg:      p.colBg      !== undefined ? p.colBg      : d.colBg,
        colDigH:    p.colDigH    !== undefined ? p.colDigH    : d.colDigH,
        colDigM:    p.colDigM    !== undefined ? p.colDigM    : d.colDigM,
        colColon:   p.colColon   !== undefined ? p.colColon   : d.colColon,
        colShadow:  p.colShadow  !== undefined ? p.colShadow  : d.colShadow,
        // Saves from before 2026-12-11 had one shadow color and one info color; every part starts from those.
        colShColon: p.colShColon !== undefined ? p.colShColon : (p.colShadow !== undefined ? p.colShadow : d.colShColon),
        colShM:     p.colShM     !== undefined ? p.colShM     : (p.colShadow !== undefined ? p.colShadow : d.colShM),
        colLines:   fillSlots(p.colLines, p.colInfo !== undefined ? d.colLines.map(function() { return p.colInfo; })
                                                                   : d.colLines, COLOR_COUNT)
      };
    }
  } catch(e) {}
  return defaultSettings();
}

// A saved list (info line slots, or line colors), made the full length with valid numbers. Lists saved by older
// pages can be shorter (fewer slots existed then) or hold gaps; without this the page would show blank pickers and
// send undefined slots. Each missing, non-numeric or out-of-range entry (0 to limit - 1) takes the default for that
// position. Before 2026-12-13 only the lower bound was checked, so an unknown slot ID (a damaged save, or one from
// a newer version) showed as None and the next Save turned it into None (round 2 review: AR2-TAL-06).
var SLOT_ID_COUNT = 36;   // SLOT_ID_COUNT in main.c: one past the last info line ID
var COLOR_COUNT   = 64;   // the 64 Pebble colors, stored as 6-bit indexes
function fillSlots(saved, defaults, limit) {
  var out = defaults.slice();
  if (saved && typeof saved.length === 'number') {
    for (var i = 0; i < out.length && i < saved.length; i++) {
      var v = parseInt(saved[i], 10);
      if (isFinite(v) && v >= 0 && v < limit) out[i] = v;
    }
  }
  return out;
}

// See the color mode list above: 0 becomes 3, 1-4 stay, anything else takes the default.
function normalizeColorMode(mode, dflt) {
  if (mode === 0) return 3;
  return (mode >= 1 && mode <= 5) ? mode : dflt;
}

function saveSettings(s) {
  try { localStorage.setItem(STORAGE_KEY, JSON.stringify(s)); } catch(e) {}
}

function sendSettings(s) {
  var msg = {
    CfgInfoMode: s.infoMode, CfgInfoLayout: s.infoLayout,
    CfgTempUnit: s.tempUnit, CfgDistUnit: s.distUnit,
    CfgInvert: s.invert, CfgColorMode: s.colorMode,
    CfgLeadingZero: s.leadingZero !== undefined ? s.leadingZero : 1,
    CfgBtBuzz: s.btBuzz !== undefined ? s.btBuzz : 1,
    CfgWideLarge: s.wideLarge || 0,
    CfgColorBg: s.colBg, CfgColorDigH: s.colDigH,
    CfgColorDigM: s.colDigM, CfgColorColon: s.colColon,
    CfgColorShadow: s.colShadow, CfgColorShColon: s.colShColon, CfgColorShM: s.colShM,
    // An array of numbers goes to the watch as a byte array: one key for all fourteen line colors.
    CfgColorLines: s.colLines
  };
  for (var i = 0; i < 6; i++) msg['CfgWide'  + (i+1)] = s.wide[i];
  // The six extras as one byte array (main plus extra); Classic's watch code ignores it.
  msg.CfgWideExtra = s.wideX || [0, 0, 0, 0, 0, 0];
  for (var i = 0; i < 8; i++) msg['CfgStack' + (i+1)] = s.stack[i];
  Pebble.sendAppMessage(msg,
    function() { console.log('Settings sent OK'); },
    function(e) { console.log('Settings error: ' + sendErrorText(e)); });
}

// ============================================================
// WEATHER + SOLAR
// Fetched from Open-Meteo on connect and every 30 minutes, together with the AQI (fetchEnvironment below).
// Sends: WeatherTempF, WeatherTempC, WeatherCode, UvIndex,
//        SunriseTime, SunsetTime, SunriseTomorrow, AqiIndex
// ============================================================
function isNumber(value) {
  return typeof value === 'number' && isFinite(value);
}

// How long one request may take before it counts as failed. Without a deadline a request that never answers
// (a stalled connection fires neither onload nor onerror) would leave the watch without an update.
var FETCH_TIMEOUT_MS = 15000;

// GET url and parse it as JSON. Calls exactly one of onOk(data) or onFail(reason), once, whatever happens:
// a non-2xx status, a body that is not a JSON object, a network error or the timeout all count as failures.
// (The same helper as Radium 2's.)
function getJSON(url, onOk, onFail) {
  var settled = false;
  function finish(fn, arg) { if (settled) return; settled = true; fn(arg); }
  var xhr = new XMLHttpRequest();
  xhr.onload = function() {
    // An error reply (rate limit, server error) can still be JSON; treat it as a failure, not as data.
    if (this.status < 200 || this.status >= 300) { finish(onFail, 'HTTP ' + this.status); return; }
    var data;
    try { data = JSON.parse(this.responseText); } catch (e) { finish(onFail, 'parse: ' + e); return; }
    if (!data || typeof data !== 'object') { finish(onFail, 'not an object'); return; }
    finish(onOk, data);
  };
  xhr.onerror = function() { finish(onFail, 'network error'); };
  xhr.ontimeout = function() { finish(onFail, 'timeout'); };
  xhr.open('GET', url);
  xhr.timeout = FETCH_TIMEOUT_MS;   // set after open(): some engines reject it before
  xhr.send();
}

// The text of a PebbleKit send error. The error object is not always shaped the same way, so never assume
// e.error.message exists (reading it unguarded throws inside the error handler).
function sendErrorText(e) {
  return (e && e.error && e.error.message) ? e.error.message : JSON.stringify(e);
}

// values[index] as a Unix time in seconds, or 0 when it is missing or not a time. The forecast is requested
// with timeformat=unixtime, so the API sends plain seconds. (Its default, local strings like "2026-04-07T06:23"
// with no offset, would be read by Date.parse in the PHONE's time zone, which is wrong whenever the phone's zone
// differs from the location's: travel, a VPN, a manually set zone.) A string is still accepted, as a fallback.
function localTimestamp(values, index) {
  var value = values && values[index];
  if (typeof value === 'number') return (isFinite(value) && value > 0) ? Math.round(value) : 0;
  if (typeof value !== 'string' || !value) return 0;
  var time = Date.parse(value);
  return isFinite(time) ? Math.round(time / 1000) : 0;
}

// The last place the phone reported, kept so a failed location request (no fix indoors, location briefly off)
// still brings weather and sun times for where the watch most likely is, instead of nothing. Only latitude and
// longitude are kept, on the phone, rounded to about 1 km, which is all the forecasts need, with the time of the
// fix. Added 2026-12-07, the same as Radium 2. A fix older than LAST_POS_MAX_AGE_MS is not used: after a trip, the
// old place's weather would arrive as if current, so it is better to send nothing and let the watch's readings age
// out (round 2 review, 2026-12-13: TB-LUM2-02). A position saved before then has no time and is not used.
var LAST_POS_KEY = 'tallboy_last_position';
var LAST_POS_MAX_AGE_MS = 3 * 60 * 60 * 1000;   // the watch's own limit for a weather reading (WEATHER_MAX_AGE)

function saveLastPosition(lat, lon) {
  try {
    localStorage.setItem(LAST_POS_KEY, JSON.stringify({ lat: Math.round(lat * 100) / 100, lon: Math.round(lon * 100) / 100,
                                                        at: Date.now() }));
  } catch (e) { /* storage full or unavailable: the next fix tries again */ }
}

function loadLastPosition() {
  var p = null;
  try { p = JSON.parse(localStorage.getItem(LAST_POS_KEY) || 'null'); } catch (e) { return null; }
  if (!p || !isNumber(p.lat) || !isNumber(p.lon) || !isNumber(p.at)) return null;
  var age = Date.now() - p.at;
  return (age >= 0 && age < LAST_POS_MAX_AGE_MS) ? p : null;
}

// Calls use(lat, lon) with the phone's position, or with the last known one when the phone can't get a fix.
// label names the caller in the log.
function withPosition(label, use) {
  navigator.geolocation.getCurrentPosition(
    function(pos) {
      saveLastPosition(pos.coords.latitude, pos.coords.longitude);
      use(pos.coords.latitude, pos.coords.longitude);
    },
    function(err) {
      var last = loadLastPosition();
      console.log(label + ' geo error: ' + (err && err.message) + (last ? '; using the last known position' : ''));
      if (last) use(last.lat, last.lon);
    },
    { timeout: 15000, maximumAge: 300000 });
}

// Puts the forecast fields into msg. Fields the API did not return are left out.
function addForecast(msg, d) {
  var current = d.current || {}, daily = d.daily || {};
  if (isNumber(current.temperature_2m) && isNumber(current.weather_code)) {
    msg.WeatherTempC = Math.round(current.temperature_2m);
    msg.WeatherTempF = Math.round(current.temperature_2m * 9 / 5 + 32);
    msg.WeatherCode = current.weather_code;
  }
  if (isNumber(current.uv_index) && current.uv_index >= 0)
    msg.UvIndex = Math.round(current.uv_index);
  // The watch uses these as a set, so send them only when they make sense together: sunset after sunrise,
  // and tomorrow's sunrise after today's sunset. Tomorrow's sunrise alone is not sent.
  var rise = localTimestamp(daily.sunrise, 0);
  var set = localTimestamp(daily.sunset, 0);
  var riseTom = localTimestamp(daily.sunrise, 1);
  if (rise > 0 && set > rise) {
    msg.SunriseTime = rise;
    msg.SunsetTime = set;
    if (riseTom > set) msg.SunriseTomorrow = riseTom;
  }
}

// ============================================================
// AIR QUALITY (AQI)
// Uses the Open-Meteo Air Quality API (no key), which supplies the US composite AQI.
// ============================================================
// Puts the AQI into msg when the API returned a sensible one.
function addAqi(msg, d) {
  if (d.current && isNumber(d.current.us_aqi) && d.current.us_aqi >= 0)
    msg.AqiIndex = Math.round(d.current.us_aqi);
}

// One refresh: one position fix, the forecast and air-quality requests in parallel, then ONE message to the
// watch with whatever arrived. One message instead of two means the watch wakes once and writes its weather
// cache to flash once per refresh. A request that fails just leaves its fields out; if both fail, nothing is sent.
// With Info set to Off no info line ever shows, and nothing else on the face uses weather, air quality or sun
// times, so no refresh runs: no location fix, no requests, no message (round 2 review, 2026-12-13: TB-LUM2-01).
// Turning Info back on refreshes at once (webviewclosed).
var INFO_MODE_OFF = 1;   // INFO_MODE_OFF in main.c
function fetchEnvironment() {
  if (loadSettings().infoMode === INFO_MODE_OFF) return;
  withPosition('Weather', function(lat, lon) {
    // Send Open-Meteo only a rounded position: two decimals is about a kilometre, plenty for the weather, UV,
    // air quality and sun times, and it keeps the exact spot on the phone (it was the exact fix before 2026-12-22).
    var where = '?latitude=' + Math.round(lat * 100) / 100 + '&longitude=' + Math.round(lon * 100) / 100;
    var forecastUrl = 'https://api.open-meteo.com/v1/forecast' + where
      + '&current=temperature_2m,weather_code,uv_index'
      + '&daily=sunrise,sunset&temperature_unit=celsius'
      + '&timezone=auto'
      + '&timeformat=unixtime'   // sunrise/sunset as plain seconds; see localTimestamp()
      + '&forecast_days=2';
    var aqiUrl = 'https://air-quality-api.open-meteo.com/v1/air-quality' + where
      + '&current=us_aqi'
      + '&timezone=auto';
    var msg = {};
    var pending = 2;              // requests still out
    function settle() {
      if (--pending > 0) return;
      if (!Object.keys(msg).length) return;
      Pebble.sendAppMessage(msg,
        function() { console.log('Weather data sent'); saveLastSent(msg); },
        function(e) { console.log('Weather error: ' + sendErrorText(e)); });
    }
    getJSON(forecastUrl, function(d) { addForecast(msg, d); settle(); },
      function(err) { console.log('Weather fetch error: ' + err); settle(); });
    getJSON(aqiUrl, function(d) { addAqi(msg, d); settle(); },
      function(err) { console.log('AQI fetch error: ' + err); settle(); });
  });
}

// The last weather message the watch took, and when. The face starts often (back from the timeline, the menu or an
// app, after a settings save), and each start used to run a location fix and both requests even when the last
// refresh was minutes old (round 2 review, 2026-12-13: TB-CDU-04). Now a start within REFRESH_MS of the last
// refresh sends that same message again instead, from the phone's memory, so a watch that lost its own cache (a
// reinstall) still gets it at once, and the next real refresh comes REFRESH_MS after the last one. The watch stamps
// a reading when it arrives, so a resent one can look up to REFRESH_MS newer than it is; that stays well inside its
// three-hour limit, and the watch doesn't write its cache to flash for an unchanged reading.
var REFRESH_MS = 30 * 60 * 1000;
var LAST_SENT_KEY = 'tallboy_last_weather';

function saveLastSent(msg) {
  try { localStorage.setItem(LAST_SENT_KEY, JSON.stringify({ at: Date.now(), msg: msg })); } catch (e) {}
}

// The last sent message and its time, or null when there is none, it can't be read, or it is REFRESH_MS old.
function loadRecentSent() {
  var last = null;
  try { last = JSON.parse(localStorage.getItem(LAST_SENT_KEY) || 'null'); } catch (e) { return null; }
  if (!last || !isNumber(last.at) || !last.msg || typeof last.msg !== 'object') return null;
  var age = Date.now() - last.at;
  return (age >= 0 && age < REFRESH_MS) ? last : null;
}

// At a start: refresh now if the last refresh is due, else resend it and refresh when it falls due; then every
// REFRESH_MS from there.
function startEnvironment() {
  var recent = loadRecentSent();
  function every() { fetchEnvironment(); setInterval(fetchEnvironment, REFRESH_MS); }
  if (!recent) { every(); return; }
  Pebble.sendAppMessage(recent.msg, function() {}, function(e) { console.log('Weather resend error: ' + sendErrorText(e)); });
  setTimeout(every, REFRESH_MS - (Date.now() - recent.at));
}

// ============================================================
// LIFECYCLE
// ============================================================
Pebble.addEventListener('ready', function() {
  console.log('TallBoy JS ready');
  sendSettings(loadSettings());
  startEnvironment();
});

// The watch's clock style, as the watch last reported it (prv_report_clock_style in main.c): true for 24-hour,
// false for 12-hour, null if it never has. The settings page hides the 12-hour leading-zero choice on a 24-hour watch.
var CLOCK_KEY = 'tallboy_clock24h';
function watchClock24h() {
  var v = null;
  try { v = localStorage.getItem(CLOCK_KEY); } catch (e) {}
  return v === '1' ? true : v === '0' ? false : null;
}
Pebble.addEventListener('appmessage', function(e) {
  var p = (e && e.payload) || {};
  if (p.Clock24h !== undefined) {
    try { localStorage.setItem(CLOCK_KEY, p.Clock24h ? '1' : '0'); } catch (err) {}
  }
});

Pebble.addEventListener('showConfiguration', function() {
  Pebble.openURL(Config.buildUrl(loadSettings(), watchPlatform(), watchClock24h()));
});

Pebble.addEventListener('webviewclosed', function(e) {
  if (!e.response || e.response === 'CANCELLED') return;
  try {
    var s = JSON.parse(decodeURIComponent(e.response));
    var wasOff = loadSettings().infoMode === INFO_MODE_OFF;
    // Sent as read back, so the watch always gets every key filled in, whatever the page returned.
    saveSettings(s); sendSettings(loadSettings());
    if (wasOff && loadSettings().infoMode !== INFO_MODE_OFF) fetchEnvironment();   // Info back on: refresh now
  } catch(err) { console.log('Config parse error: ' + err); }
});
