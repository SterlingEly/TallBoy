// ============================================================
// TallBoy -- src/pkjs/index.js  v3.71
// PebbleKit JS: weather, solar, AQI, config page
//
// The phone side of the face. The watch (src/main.c) never touches the
// network, so this file does three jobs:
//  1. Weather, UV and sunrise/sunset from the Open-Meteo forecast API, and
//     US AQI from the Open-Meteo air-quality API. Both are fetched at startup
//     and every 30 minutes, and sent to the watch with the message keys in
//     appinfo.json. Fields the API did not return are left out of the
//     message, so the watch keeps showing nothing rather than a false zero.
//  2. The settings page: an inline HTML page built in buildConfigPage()
//     (no Clay, same approach as Radium 2), shown on 'showConfiguration'.
//  3. Settings storage: saved in localStorage under STORAGE_KEY and sent to
//     the watch as the Cfg* message keys on 'webviewclosed'.
// Do not rename STORAGE_KEY or any message key: that drops users' saved
// settings. The header version tracks the last JS change (v3.71), not the
// watch version. v3.71: grouped info-line picker and the wide-slot migration in loadSettings().
// ============================================================

var STORAGE_KEY = 'tallboy_settings_v362';

// ------------------------------------------------------------
// Info line options (v3.71). One list for both pickers, in the order and groups agreed with
// Sterling (2026-11-07): Time & date, Activity, Body, Weather & air, Sun & light, Combos, Device.
// Names and forms are shared with Radium 2. v is the watch's SlotType ID (src/main.c); IDs are
// never reused. The watch draws the longest form of each option that fits its line, so the same
// option works in the wide and stacked layouts; combos are only offered on wide lines.
//   health: needs Pebble Health (not on aplite)   hr: needs a heart-rate sensor
//   combo:  two or three values on one line (wide lines only)
// ------------------------------------------------------------
var INFO_GROUPS = ['Time & date', 'Activity', 'Body', 'Weather & air', 'Sun & light', 'Combos', 'Device'];
var INFO_OPTIONS = [
  { v:  1, g: 0, n: 'Day' },
  { v:  2, g: 0, n: 'Date' },
  { v:  3, g: 0, n: 'Day & date' },
  { v:  6, g: 1, n: 'Steps', health: 1 },
  { v:  7, g: 1, n: 'Distance', health: 1 },
  { v:  9, g: 1, n: 'Pace %', health: 1 },
  { v:  8, g: 1, n: 'Typical by now', health: 1 },
  { v: 26, g: 1, n: 'Typical day', health: 1 },
  { v: 10, g: 1, n: 'Active calories', health: 1 },
  { v: 27, g: 1, n: 'Total calories', health: 1 },
  { v: 11, g: 2, n: 'Heart rate', health: 1, hr: 1 },
  { v: 28, g: 2, n: 'Sleep', health: 1 },
  { v:  4, g: 3, n: 'Temperature' },
  { v:  5, g: 3, n: 'Weather' },
  { v: 22, g: 3, n: 'UV index' },
  { v: 29, g: 3, n: 'Air quality (AQI)' },
  { v: 12, g: 4, n: 'Sunrise' },
  { v: 13, g: 4, n: 'Sunset' },
  { v: 14, g: 4, n: 'Day length' },
  { v: 23, g: 4, n: 'Light left' },
  { v: 31, g: 5, n: 'Steps \u00b7 distance', health: 1, combo: 1 },
  { v: 18, g: 5, n: 'Steps \u00b7 typical', health: 1, combo: 1 },
  { v: 19, g: 5, n: 'Typical \u00b7 pace', health: 1, combo: 1 },
  { v: 32, g: 5, n: 'Calories \u00b7 heart', health: 1, hr: 1, combo: 1 },
  { v: 33, g: 5, n: 'Active \u00b7 resting cal', health: 1, combo: 1 },
  { v: 25, g: 5, n: 'Temp \u00b7 UV', combo: 1 },
  { v: 30, g: 5, n: 'Temp \u00b7 UV \u00b7 AQI', combo: 1 },
  { v: 17, g: 5, n: 'Sunrise \u00b7 sunset', combo: 1 },
  { v: 24, g: 5, n: 'UV \u00b7 light left', combo: 1 },
  { v: 15, g: 6, n: 'Battery' },
  { v: 16, g: 6, n: 'Bluetooth' },
  { v: 20, g: 6, n: 'Battery \u00b7 Bluetooth', combo: 1 }
];
// Watches with Pebble Health and with a heart-rate sensor, by SDK platform name.
// Only emery (Pebble Time 2) and diorite have a heart-rate sensor; gabbro and flint do not.
// (diorite covers both the Pebble 2 HR and the Pebble 2 SE, so heart rate stays offered there.)
var HEALTH_PLATFORMS = ['basalt', 'chalk', 'diorite', 'emery', 'flint', 'gabbro'];
var HR_PLATFORMS     = ['diorite', 'emery'];

// Wide lines drawn on round watches (src/main.c ROUND_WIDE_LINES: lines above and below).
var ROUND_WIDE_LINES = { chalk: 1, gabbro: 2 };

function pblColorToCss(idx) {
  var r = ((idx >> 4) & 3) * 85;
  var g = ((idx >> 2) & 3) * 85;
  var b = ( idx       & 3) * 85;
  return 'rgb(' + r + ',' + g + ',' + b + ')';
}
function pblLuminance(idx) {
  return ((idx >> 4) & 3) * 2 + ((idx >> 2) & 3) * 4 + (idx & 3);
}

// Color mode values:
//   0 = DYNAMIC (legacy alias for medium — not exposed in UI)
//   1 = STATIC  (custom color picker)
//   2 = PACE_DARK   (dark palette, white fg)
//   3 = PACE_MED    (medium palette, white fg)  <- default
//   4 = PACE_LIGHT  (light palette, black fg)

var DEFAULT_SETTINGS = {
  v: 2,   // settings format: 2 = v3.71 slot IDs (see loadSettings)
  infoMode:   0, infoLayout: 1,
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
// CONFIG PAGE
// ============================================================
// One info-line picker, grouped. Options the watch can't show here are left out; a saved choice
// that is left out stays selected, marked "(not on this watch)" or "(too wide here)".
function slotSelect(id, currentVal, platform, stacked) {
  var health = HEALTH_PLATFORMS.indexOf(platform) >= 0 || !platform;
  var hr = HR_PLATFORMS.indexOf(platform) >= 0 || !platform;
  var out = '<select id="' + id + '"><option value="0"' + (currentVal === 0 ? ' selected' : '') + '>None</option>';
  for (var g = 0; g < INFO_GROUPS.length; g++) {
    var opts = '';
    for (var i = 0; i < INFO_OPTIONS.length; i++) {
      var o = INFO_OPTIONS[i];
      if (o.g !== g) continue;
      var why = (o.health && !health) || (o.hr && !hr) ? ' (not on this watch)'
              : (o.combo && stacked) ? ' (too wide here)' : '';
      if (why && o.v !== currentVal) continue;
      opts += '<option value="' + o.v + '"' + (o.v === currentVal ? ' selected' : '') + '>' + o.n + why + '</option>';
    }
    if (opts) out += '<optgroup label="' + INFO_GROUPS[g] + '">' + opts + '</optgroup>';
  }
  return out + '</select>';
}

function radioGroup(name, labels, values, currentVal) {
  var out = '<div class="toggle">';
  for (var i = 0; i < labels.length; i++) {
    out += '<input type="radio" name="' + name + '" id="' + name + i + '" value="' + values[i] + '"' + (values[i] === currentVal ? ' checked' : '') + '>';
    out += '<label for="' + name + i + '">' + labels[i] + '</label>';
  }
  return out + '</div>';
}

function colorPicker(fieldId, currentIdx) {
  var bg = pblColorToCss(currentIdx);
  var lum = pblLuminance(currentIdx);
  var fg = lum >= 5 ? '#000' : '#fff';
  var grid = '<div class="cp-grid" id="' + fieldId + '_grid" style="display:none">';
  for (var idx = 0; idx < 64; idx++) {
    var css = pblColorToCss(idx);
    var sel = (idx === currentIdx) ? ' cp-sel' : '';
    grid += '<div class="cp-sw' + sel + '" style="background:' + css + '"'
          + ' onclick="cpPick(\'' + fieldId + '\',' + idx + ')">'
          + '</div>';
  }
  grid += '</div>';
  return '<input type="hidden" id="' + fieldId + '" value="' + currentIdx + '">'
    + '<div class="cp-trigger" id="' + fieldId + '_tr"'
    + ' style="background:' + bg + ';color:' + fg + '"'
    + ' onclick="cpToggle(\'' + fieldId + '\')">'
    + '<span id="' + fieldId + '_lbl">' + currentIdx + '</span>'
    + '</div>'
    + grid;
}

function buildConfigPage(s, isColor, platform) {
  var wideRows = '', stackRows = '';
  var wideLabels = ['Above 1','Above 2','Above 3','Below 1','Below 2','Below 3'];
  // Round watches draw only the first ROUND_WIDE_LINES set lines above and below the digits; the
  // other rows are hidden but keep their values (doSave reads hidden selects too).
  var roundN = ROUND_WIDE_LINES[platform] || 3;
  for (var i = 0; i < 6; i++) {
    var hide = (i % 3) >= roundN ? ' style="display:none"' : '';
    wideRows += '<div class="row"' + hide + '><span class="lbl">' + wideLabels[i] + '</span>' + slotSelect('w'+i, s.wide[i], platform, false) + '</div>';
  }
  for (var i = 0; i < 8; i++)
    stackRows += '<div class="row"><span class="lbl">' + (i+1) + '</span>' + slotSelect('s'+i, s.stack[i], platform, true) + '</div>';

  // Color pickers for static mode — includes colon
  var colorDefs = [
    ['colBg',     'Background',    s.colBg],
    ['colDigH',   'Hour digits',   s.colDigH],
    ['colDigM',   'Minute digits', s.colDigM],
    ['colColon',  'Colon',         s.colColon],
    ['colShadow', 'Shadow',        s.colShadow],
    ['colInfo',   'Info & icons',  s.colInfo]
  ];
  var colorRows = '';
  for (var i = 0; i < colorDefs.length; i++) {
    colorRows += '<div class="color-row">'
      + '<span class="lbl">' + colorDefs[i][1] + '</span>'
      + colorPicker(colorDefs[i][0], colorDefs[i][2])
      + '</div>';
  }

  // Color section: pace palette selector + static color pickers
  var colorSection = isColor
    ? '<div class="section"><h3>Background Color</h3>'
      + '<label class="sub-lbl">Color mode</label>'
      + radioGroup('cm',
          ['Pace: Dark','Pace: Medium','Pace: Light','Static'],
          [2, 3, 4, 1],
          s.colorMode)
      + '<p class="note">Pace modes color the background by how your step count compares to a typical day.<br>'
      + 'Dark and Medium use white digits. Light uses black digits.</p>'
      + '<div id="static-colors" style="display:none;margin-top:12px">'
      + colorRows
      + '</div></div>'
    : '';

  var invertSection = !isColor
    ? '<div class="section"><h3>Display</h3>'
      + '<label class="sub-lbl">Theme</label>'
      + radioGroup('inv',['Black on white','White on black'],[1,0],s.invert)
      + '</div>'
    : '';

  var html = '<!DOCTYPE html><html><head>'
    + '<meta name="viewport" content="width=device-width,initial-scale=1">'
    + '<style>'
    + 'body{font:14px sans-serif;background:#111;color:#eee;padding:14px;max-width:400px;margin:0 auto}'
    + 'h2{color:#fff;margin:0 0 16px;font-size:20px}'
    + '.section{margin-bottom:22px}'
    + '.section h3{color:#aaa;font-size:11px;text-transform:uppercase;letter-spacing:1px;margin:0 0 8px;border-bottom:1px solid #333;padding-bottom:4px}'
    + '.sub-lbl{color:#aaa;font-size:12px;display:block;margin-bottom:4px}'
    + '.row{display:flex;align-items:center;gap:8px;padding:5px 6px;background:#1a1a1a;border:1px solid #2a2a2a;border-radius:6px;margin-bottom:4px}'
    + '.lbl{color:#888;font-size:12px;min-width:80px;flex-shrink:0}'
    + 'select{flex:1;padding:6px 8px;background:#222;border:1px solid #444;color:#eee;border-radius:4px;font-size:12px}'
    + '.toggle{display:flex;flex-wrap:wrap}'
    + '.toggle input{display:none}'
    + '.toggle label{flex:1;text-align:center;padding:8px 4px;background:#222;border:1px solid #444;cursor:pointer;color:#aaa;font-size:12px;line-height:1.3;min-width:60px}'
    + '.toggle input:checked+label{background:#4a9;color:#fff;border-color:#4a9}'
    + '.toggle label:first-of-type{border-radius:6px 0 0 6px}'
    + '.toggle label:last-of-type{border-radius:0 6px 6px 0}'
    + '.pair{display:flex;gap:10px}.pair>div{flex:1}'
    + '.color-row{display:flex;align-items:flex-start;gap:8px;padding:6px 6px;background:#1a1a1a;border:1px solid #2a2a2a;border-radius:6px;margin-bottom:4px}'
    + '.cp-trigger{flex:1;height:32px;border-radius:4px;cursor:pointer;display:flex;align-items:center;padding:0 10px;font-size:12px;font-weight:bold;border:2px solid #555;user-select:none}'
    + '.cp-grid{display:flex;flex-wrap:wrap;gap:3px;padding:8px;background:#222;border:1px solid #444;border-radius:6px;margin-top:6px;flex:1}'
    + '.cp-sw{width:20px;height:20px;border-radius:3px;cursor:pointer;border:2px solid transparent;flex-shrink:0;transition:transform .1s}'
    + '.cp-sw:hover{transform:scale(1.2);z-index:1}'
    + '.cp-sel{border-color:#fff!important;transform:scale(1.15)}'
    + '#save{width:100%;padding:14px;background:#4a9;border:none;color:#fff;font-size:16px;font-weight:bold;border-radius:8px;cursor:pointer;margin-top:4px}'
    + '#save:active{background:#3a8}'
    + '.note{color:#666;font-size:11px;margin:8px 0 0;line-height:1.5}'
    + '</style></head><body>'
    + '<h2>TallBoy</h2>'
    + '<div class="section"><h3>Info Display Mode</h3>'
    + radioGroup('im',['Always On','Always Off','Shake','Shake — 1 min','Debug'],[2,1,3,4,0],s.infoMode)
    + '</div>'
    + '<div class="section"><h3>Info Layout</h3>'
    + radioGroup('il',['Wide','Stacked Left','Stacked Right'],[0,1,2],s.infoLayout)
    + '</div>'
    + '<div class="section"><h3>Wide Mode Lines</h3>'
    + '<p class="note" style="margin:0 0 8px">3 lines above the time, 3 below.</p>'
    + wideRows + '</div>'
    + '<div class="section"><h3>Stacked Mode Lines</h3>'
    + '<p class="note" style="margin:0 0 8px">Shared by Stacked Left and Stacked Right.</p>'
    + stackRows + '</div>'
    + '<div class="section"><h3>Units</h3>'
    + '<div class="pair">'
    + '<div><label class="sub-lbl">Temperature</label>'
    + radioGroup('tu',['F','C'],[0,1],s.tempUnit) + '</div>'
    + '<div><label class="sub-lbl">Distance</label>'
    + radioGroup('du',['mi','km'],[0,1],s.distUnit) + '</div></div>'
    + '<p class="note">Clock format uses your Pebble system setting.</p>'
    + '</div>'
    + colorSection
    + invertSection
    + '<button id="save" onclick="doSave()">Save</button>'
    + '<script>';

  if (isColor) {
    html +=
      '(function(){'
      + '  function upd(){var c=document.querySelector("input[name=cm]:checked");'
      + '    document.getElementById("static-colors").style.display=(c&&+c.value===1)?"block":"none";}'
      + '  document.querySelectorAll("input[name=cm]").forEach(function(r){r.addEventListener("change",upd);});'
      + '  upd();'
      + '})();'
      + 'function cpToggle(fid){'
      + '  var g=document.getElementById(fid+"_grid");'
      + '  var open=g.style.display==="none";'
      + '  document.querySelectorAll(".cp-grid").forEach(function(el){el.style.display="none";});'
      + '  if(open) g.style.display="flex";'
      + '}'
      + 'function cpPick(fid,idx){'
      + '  document.getElementById(fid).value=idx;'
      + '  var r=((idx>>4)&3)*85,g2=((idx>>2)&3)*85,b=(idx&3)*85;'
      + '  var tr=document.getElementById(fid+"_tr");'
      + '  tr.style.background="rgb("+r+","+g2+","+b+")";'
      + '  var lum=((idx>>4)&3)*2+((idx>>2)&3)*4+(idx&3);'
      + '  tr.style.color=lum>=5?"#000":"#fff";'
      + '  document.getElementById(fid+"_lbl").textContent=idx;'
      + '  var sw=document.getElementById(fid+"_grid");'
      + '  sw.querySelectorAll(".cp-sw").forEach(function(el,i){el.classList.toggle("cp-sel",i===idx);});'
      + '  document.getElementById(fid+"_grid").style.display="none";'
      + '}';
  }

  html +=
    'function doSave(){'
    + '  var im=document.querySelector("input[name=im]:checked");'
    + '  var il=document.querySelector("input[name=il]:checked");'
    + '  var tu=document.querySelector("input[name=tu]:checked");'
    + '  var du=document.querySelector("input[name=du]:checked");'
    + '  var inv=document.querySelector("input[name=inv]:checked");'
    + '  var cm=document.querySelector("input[name=cm]:checked");'
    + '  var wide=[],stack=[];'
    + '  for(var i=0;i<6;i++) wide.push(+document.getElementById("w"+i).value);'
    + '  for(var i=0;i<8;i++) stack.push(+document.getElementById("s"+i).value);'
    + '  function ci(id){var el=document.getElementById(id);return el?+el.value:0;}'
    + '  var s={'
    + '    infoMode:im?+im.value:0,infoLayout:il?+il.value:1,'
    + '    wide:wide,stack:stack,'
    + '    tempUnit:tu?+tu.value:0,distUnit:du?+du.value:0,'
    + '    invert:inv?+inv.value:0,colorMode:cm?+cm.value:3,'
    + '    colBg:ci("colBg"),colDigH:ci("colDigH"),colDigM:ci("colDigM"),'
    + '    colShadow:ci("colShadow"),colInfo:ci("colInfo"),colColon:ci("colColon")'
    + '  };'
    + '  location.href="pebblejs://close#"+encodeURIComponent(JSON.stringify(s));'
    + '}'
    + '</script></body></html>';

  return html;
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
  var isColor = false, p = '';
  try {
    p = Pebble.getActiveWatchInfo().platform;
    isColor = (p === 'basalt' || p === 'chalk' || p === 'emery' || p === 'gabbro');
  } catch(e) {}
  Pebble.openURL('data:text/html,' + encodeURIComponent(buildConfigPage(loadSettings(), isColor, p)));
});

Pebble.addEventListener('webviewclosed', function(e) {
  if (!e.response || e.response === 'CANCELLED') return;
  try {
    var s = JSON.parse(decodeURIComponent(e.response));
    saveSettings(s); sendSettings(s);
  } catch(err) { console.log('Config parse error: ' + err); }
});
