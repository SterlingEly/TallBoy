// ============================================================
// TallBoy -- src/pkjs/index.js  v3.72
// PebbleKit JS: weather, solar, AQI, config page
//
// The phone side of the face. The watch (src/main.c) never touches the
// network, so this file does three jobs:
//  1. Weather, UV and sunrise/sunset from the Open-Meteo forecast API, and
//     US AQI from the Open-Meteo air-quality API. Both are fetched at startup
//     and every 30 minutes, and sent to the watch with the message keys in
//     appinfo.json. Fields the API did not return are left out of the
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

var STORAGE_KEY = 'tallboy_settings_v362';

// Color mode values:
//   0 = DYNAMIC (legacy alias for medium — not exposed in UI)
//   1 = STATIC  (custom color picker)
//   2 = PACE_DARK   (dark palette, white fg)
//   3 = PACE_MED    (medium palette, white fg)  <- default
//   4 = PACE_LIGHT  (light palette, black fg)

var DEFAULT_SETTINGS = {
  v: 2,   // settings format: 2 = v3.71 slot IDs (see loadSettings)
  infoMode:   4, infoLayout: 1,   // 4 = "1 min" (default from v3.72; was 0 = debug)
  wide:    [3, 5, 0, 31, 17, 15],
  stack:   [1, 3, 6, 9, 11, 5, 15, 16],
  tempUnit: 0, distUnit: 0, invert: 0,
  colorMode: 3,
  colBg: 32, colDigH: 63, colDigM: 63, colShadow: 0, colInfo: 63, colColon: 63
};

function loadSettings() {
  try {
    var saved = localStorage.getItem(STORAGE_KEY);
    if (saved) {
      var p = JSON.parse(saved), d = DEFAULT_SETTINGS;
      // Before v3.71 four options drew more on wide lines than in the stacked column. Those wide
      // forms are combos of their own now; move saved wide lines to the combo that draws the same.
      if (p.v !== 2 && p.wide) {
        var moved = { 6: 31, 10: 32, 27: 33, 9: 19 };
        for (var w = 0; w < p.wide.length; w++) if (moved[p.wide[w]]) p.wide[w] = moved[p.wide[w]];
      }
      return {
        v:          2,
        infoMode:   p.infoMode   !== undefined ? p.infoMode   : d.infoMode,
        infoLayout: p.infoLayout !== undefined ? p.infoLayout : d.infoLayout,
        wide:       p.wide   || d.wide.slice(),
        stack:      p.stack  || d.stack.slice(),
        tempUnit:   p.tempUnit   !== undefined ? p.tempUnit   : d.tempUnit,
        distUnit:   p.distUnit   !== undefined ? p.distUnit   : d.distUnit,
        invert:     p.invert     !== undefined ? p.invert     : d.invert,
        colorMode:  p.colorMode  !== undefined ? p.colorMode  : d.colorMode,
        colBg:      p.colBg      !== undefined ? p.colBg      : d.colBg,
        colDigH:    p.colDigH    !== undefined ? p.colDigH    : d.colDigH,
        colDigM:    p.colDigM    !== undefined ? p.colDigM    : d.colDigM,
        colShadow:  p.colShadow  !== undefined ? p.colShadow  : d.colShadow,
        colInfo:    p.colInfo    !== undefined ? p.colInfo    : d.colInfo,
        colColon:   p.colColon   !== undefined ? p.colColon   : d.colColon
      };
    }
  } catch(e) {}
  return JSON.parse(JSON.stringify(DEFAULT_SETTINGS));
}

function saveSettings(s) {
  try { localStorage.setItem(STORAGE_KEY, JSON.stringify(s)); } catch(e) {}
}

function sendSettings(s) {
  var msg = {
    CfgInfoMode: s.infoMode, CfgInfoLayout: s.infoLayout,
    CfgTempUnit: s.tempUnit, CfgDistUnit: s.distUnit,
    CfgInvert: s.invert, CfgColorMode: s.colorMode,
    CfgColorBg: s.colBg, CfgColorDigH: s.colDigH,
    CfgColorDigM: s.colDigM, CfgColorShadow: s.colShadow,
    CfgColorInfo: s.colInfo, CfgColorColon: s.colColon
  };
  for (var i = 0; i < 6; i++) msg['CfgWide'  + (i+1)] = s.wide[i];
  for (var i = 0; i < 8; i++) msg['CfgStack' + (i+1)] = s.stack[i];
  Pebble.sendAppMessage(msg,
    function() { console.log('Settings sent OK'); },
    function(e) { console.log('Settings error: ' + e.error.message); });
}

// ============================================================
// WEATHER + SOLAR
// Fetches from Open-Meteo on connect and every 30 minutes.
// Sends: WeatherTempF, WeatherTempC, WeatherCode, UvIndex,
//        SunriseTime, SunsetTime, SunriseTomorrow
// ============================================================
function isNumber(value) {
  return typeof value === 'number' && isFinite(value);
}

function localTimestamp(values, index) {
  var value = values && values[index];
  if (typeof value !== 'string' || !value) return 0;
  var time = Date.parse(value);
  return isFinite(time) ? Math.round(time / 1000) : 0;
}

function fetchWeather() {
  navigator.geolocation.getCurrentPosition(function(pos) {
    var lat = pos.coords.latitude, lon = pos.coords.longitude;
    var url = 'https://api.open-meteo.com/v1/forecast'
      + '?latitude=' + lat + '&longitude=' + lon
      + '&current=temperature_2m,weather_code,uv_index'
      + '&daily=sunrise,sunset&temperature_unit=celsius'
      + '&timezone=auto&forecast_days=2';
    var xhr = new XMLHttpRequest();
    xhr.onload = function() {
      try {
        if (this.status < 200 || this.status >= 300) return;
        var d = JSON.parse(this.responseText);
        var current = d.current || {}, daily = d.daily || {};
        var msg = {};
        if (isNumber(current.temperature_2m) && isNumber(current.weather_code)) {
          msg.WeatherTempC = Math.round(current.temperature_2m);
          msg.WeatherTempF = Math.round(current.temperature_2m * 9 / 5 + 32);
          msg.WeatherCode = current.weather_code;
        }
        if (isNumber(current.uv_index) && current.uv_index >= 0)
          msg.UvIndex = Math.round(current.uv_index);
        var rise = localTimestamp(daily.sunrise, 0);
        var set = localTimestamp(daily.sunset, 0);
        var riseTom = localTimestamp(daily.sunrise, 1);
        if (rise > 0 && set > 0) {
          msg.SunriseTime = rise;
          msg.SunsetTime = set;
        }
        if (riseTom > 0) msg.SunriseTomorrow = riseTom;
        if (!Object.keys(msg).length) return;
        Pebble.sendAppMessage(msg,
          function() { console.log('Weather data sent'); },
          function(e) { console.log('Weather error: ' + e.error.message); });
      } catch(e) { console.log('Parse error: ' + e); }
    };
    xhr.open('GET', url);
    xhr.send();
  }, function(e) { console.log('Geo error: ' + e.message); },
  { timeout: 15000, maximumAge: 300000 });
}

// ============================================================
// AIR QUALITY (AQI)
// Uses Open-Meteo Air Quality API — same no-key approach.
// We fetch the US composite AQI supplied by Open-Meteo.
// Fetched on connect and every 30 minutes alongside weather.
// ============================================================
function fetchAqi() {
  navigator.geolocation.getCurrentPosition(function(pos) {
    var lat = pos.coords.latitude, lon = pos.coords.longitude;
    var url = 'https://air-quality-api.open-meteo.com/v1/air-quality'
      + '?latitude=' + lat + '&longitude=' + lon
      + '&current=us_aqi'
      + '&timezone=auto';
    var xhr = new XMLHttpRequest();
    xhr.onload = function() {
      try {
        if (this.status < 200 || this.status >= 300) return;
        var d = JSON.parse(this.responseText);
        if (d.current && isNumber(d.current.us_aqi) && d.current.us_aqi >= 0) {
          var aqi = Math.round(d.current.us_aqi);
          Pebble.sendAppMessage({ AqiIndex: aqi },
            function() { console.log('AQI sent: ' + aqi); },
            function(e) { console.log('AQI send error: ' + e.error.message); });
        }
      } catch(e) { console.log('AQI parse error: ' + e); }
    };
    xhr.open('GET', url);
    xhr.send();
  }, function(e) { console.log('AQI geo error: ' + e.message); },
  { timeout: 15000, maximumAge: 300000 });
}

// ============================================================
// LIFECYCLE
// ============================================================
Pebble.addEventListener('ready', function() {
  console.log('TallBoy JS ready');
  sendSettings(loadSettings());
  fetchWeather();
  fetchAqi();
  setInterval(fetchWeather, 30 * 60 * 1000);
  setInterval(fetchAqi, 30 * 60 * 1000);
});

Pebble.addEventListener('showConfiguration', function() {
  var p = '';
  try { p = Pebble.getActiveWatchInfo().platform; } catch(e) {}
  Pebble.openURL(Config.buildUrl(loadSettings(), p));
});

Pebble.addEventListener('webviewclosed', function(e) {
  if (!e.response || e.response === 'CANCELLED') return;
  try {
    var s = JSON.parse(decodeURIComponent(e.response));
    saveSettings(s); sendSettings(s);
  } catch(err) { console.log('Config parse error: ' + err); }
});
