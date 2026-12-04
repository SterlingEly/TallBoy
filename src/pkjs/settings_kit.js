// ============================================================
// Settings kit -- the shared look and controls of the settings pages
//
// Radium 2, TallBoy, Bar Graph 2 and Monogram each ship an identical copy of this file, so their settings pages
// are siblings: the same card layout, controls, color picker and info line picker, in the same section order.
// Each face gives its own theme (accent color and a few touches of its own) and its own sections. When you change
// this file, copy it to the other faces unchanged; the line below is how to tell the copies apart.
//   Kit version: 1 (2026-12-04)
//
// Shared section order, where a face has the section:
//   Info Display -> Info Lines (+ Units) -> Presets -> Colors (color watches) / Display (black & white watches)
//   -> the face's own sections (Outer Ring, ...) -> Health -> Save to Watch
//
// How a page is built (all on the phone, then shown as a data: URL):
//   var K = require('./settings_kit');
//   var body = K.header('Radium', '2') + K.section('Info Display', K.caption('Show') + K.radios(...)) + ...;
//   return K.dataUrl(K.page({ title: 'Radium 2', theme: {...}, body: body, script: '...page script...' }));
// The page script can use the helpers in CLIENT below (rad, tog, sel, K.tree, the color picker). Saving is the
// page's own job: it reads its controls and ends with K.close(settingsObject).
//
// Plain ES5, no libraries: this runs in PebbleKit JS on the phone and in the phone's web view.
// ============================================================

// ------------------------------------------------------------
// Watch platforms (SDK names). An unknown platform ('' or undefined) is offered everything, so a page opened in a
// browser or on a new watch never hides options it might need.
//   aplite: Pebble / Pebble Steel (black & white, no Health)    diorite: Pebble 2 (black & white, heart rate)
//   flint: Pebble 2 Duo (black & white)    basalt: Pebble Time    chalk: Pebble Time Round
//   emery: Pebble Time 2 (heart rate)      gabbro: Pebble Round 2
// ------------------------------------------------------------
var COLOR_PLATFORMS = ['basalt', 'chalk', 'emery', 'gabbro'];
var HR_PLATFORMS = ['diorite', 'emery'];
function isColor(p) { return !p || COLOR_PLATFORMS.indexOf(p) >= 0; }
function hasHealth(p) { return p !== 'aplite'; }
function hasHR(p) { return !p || HR_PLATFORMS.indexOf(p) >= 0; }

// ------------------------------------------------------------
// The Pebble 64-color palette, in spectrum order for the picker, with the SDK's names (shown as tooltips).
// Every color is one of 0x00/0x55/0xaa/0xff per channel.
// ------------------------------------------------------------
var PALETTE = [
  '#000000','#555555','#aaaaaa','#ffffff','#550000','#aa5555','#aa0000','#ffaaaa',
  '#ff5555','#ff0000','#aa5500','#ffaa55','#ff5500','#ffaa00','#555500','#aaaa55',
  '#aaaa00','#ffffaa','#ffff55','#ffff00','#55aa00','#aaff55','#55ff00','#aaff00',
  '#005500','#55aa55','#00aa00','#aaffaa','#55ff55','#00ff00','#00aa55','#55ffaa',
  '#00ff55','#00ffaa','#005555','#55aaaa','#00aaaa','#aaffff','#55ffff','#00ffff',
  '#0055aa','#55aaff','#0055ff','#00aaff','#000055','#5555aa','#0000aa','#aaaaff',
  '#5555ff','#0000ff','#5500aa','#aa55ff','#5500ff','#aa00ff','#550055','#aa55aa',
  '#aa00aa','#ffaaff','#ff55ff','#ff00ff','#aa0055','#ff55aa','#ff0055','#ff00aa'
];
var PALETTE_NAMES = {
  '#000000':'Black','#000055':'Oxford Blue','#0000aa':'Duke Blue','#0000ff':'Blue',
  '#005500':'Dark Green','#005555':'Midnight Green','#0055aa':'Cobalt Blue','#0055ff':'Blue Moon',
  '#00aa00':'Islamic Green','#00aa55':'Jaeger Green','#00aaaa':'Tiffany Blue','#00aaff':'Vivid Cerulean',
  '#00ff00':'Green','#00ff55':'Malachite','#00ffaa':'Medium Spring Green','#00ffff':'Cyan',
  '#550000':'Bulgarian Rose','#550055':'Imperial Purple','#5500aa':'Indigo','#5500ff':'Electric Ultramarine',
  '#555500':'Army Green','#555555':'Dark Gray','#5555aa':'Liberty','#5555ff':'Very Light Blue',
  '#55aa00':'Kelly Green','#55aa55':'May Green','#55aaaa':'Cadet Blue','#55aaff':'Picton Blue',
  '#55ff00':'Bright Green','#55ff55':'Screamin Green','#55ffaa':'Medium Aquamarine','#55ffff':'Electric Blue',
  '#aa0000':'Dark Candy Apple Red','#aa0055':'Jazzberry Jam','#aa00aa':'Purple','#aa00ff':'Vivid Violet',
  '#aa5500':'Windsor Tan','#aa5555':'Rose Vale','#aa55aa':'Purpureus','#aa55ff':'Lavender Indigo',
  '#aaaa00':'Limerick','#aaaa55':'Brass','#aaaaaa':'Light Gray','#aaaaff':'Baby Blue Eyes',
  '#aaff00':'Spring Bud','#aaff55':'Inchworm','#aaffaa':'Mint Green','#aaffff':'Celeste',
  '#ff0000':'Red','#ff0055':'Folly','#ff00aa':'Fashion Magenta','#ff00ff':'Magenta',
  '#ff5500':'Orange','#ff5555':'Sunset Orange','#ff55aa':'Brilliant Rose','#ff55ff':'Shocking Pink',
  '#ffaa00':'Chrome Yellow','#ffaa55':'Rajah','#ffaaaa':'Melon','#ffaaff':'Rich Brilliant Lavender',
  '#ffff00':'Yellow','#ffff55':'Icterine','#ffffaa':'Pastel Yellow','#ffffff':'White'
};

// Conversions between the page's '#rrggbb' strings and what the watches store.
//   hexToInt / intToHex: 24-bit 0xRRGGBB (Radium, Monogram, Bar Graph send this; the watch calls GColorFromHEX).
//   hexToIndex / indexToHex: the 6-bit GColor8 value 0b00RRGGBB (TallBoy stores this; 0 = black, 63 = white).
function hexToInt(hex) { return parseInt(String(hex).slice(1), 16) || 0; }
function intToHex(n) { var s = ((n >>> 0) & 0xffffff).toString(16); while (s.length < 6) s = '0' + s; return '#' + s; }
function hexToIndex(hex) {
  var n = hexToInt(hex);
  return (Math.round(((n >> 16) & 255) / 85) << 4) | (Math.round(((n >> 8) & 255) / 85) << 2) | Math.round((n & 255) / 85);
}
function indexToHex(idx) {
  var c = ['00', '55', 'aa', 'ff'];
  return '#' + c[(idx >> 4) & 3] + c[(idx >> 2) & 3] + c[idx & 3];
}

// ------------------------------------------------------------
// Info line options, shared by Radium 2 and TallBoy (and any later face with info lines). v is the field ID on the
// watch (FIELD_* in Radium's main.c, SlotType in TallBoy's main.c): the two faces use the same numbers, and an ID is
// never reused. Groups and order were agreed with Sterling (2026-11-07): Time & date, Activity, Body, Weather & air,
// Sun & light, Combos, Device. The watch draws the longest form of each option that fits its line.
//   health: needs Pebble Health (not on aplite)   hr: needs a heart-rate sensor
//   combo: two or three values on one line, offered only where the face says there is room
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
  { v: 31, g: 5, n: 'Steps · distance', health: 1, combo: 1 },
  { v: 18, g: 5, n: 'Steps · typical', health: 1, combo: 1 },
  { v: 19, g: 5, n: 'Typical · pace', health: 1, combo: 1 },
  { v: 32, g: 5, n: 'Calories · heart', health: 1, hr: 1, combo: 1 },
  { v: 33, g: 5, n: 'Active · resting cal', health: 1, combo: 1 },
  { v: 25, g: 5, n: 'Temp · UV', combo: 1 },
  { v: 30, g: 5, n: 'Temp · UV · AQI', combo: 1 },
  { v: 17, g: 5, n: 'Sunrise · sunset', combo: 1 },
  { v: 24, g: 5, n: 'UV · light left', combo: 1 },
  { v: 15, g: 6, n: 'Battery' },
  { v: 16, g: 6, n: 'Bluetooth' },
  { v: 20, g: 6, n: 'Battery · Bluetooth', combo: 1 }
];

// Escapes text for use inside HTML (labels and attribute values built from settings).
function esc(s) {
  return String(s).replace(/&/g, '&amp;').replace(/</g, '&lt;').replace(/>/g, '&gt;').replace(/"/g, '&quot;');
}

// One info line picker, grouped. Options this watch or line can't show are left out; a saved choice that would be
// left out stays selected, marked "(not on this watch)" or "(too wide here)", so opening Settings never changes it.
//   id: the select's id    cur: the saved field ID    o.platform: SDK platform name    o.combos: offer combos here
function infoSelect(id, cur, o) {
  var health = hasHealth(o.platform), hr = hasHR(o.platform);
  var out = '<select id="' + id + '"><option value="0"' + (cur === 0 ? ' selected' : '') + '>None</option>';
  for (var g = 0; g < INFO_GROUPS.length; g++) {
    var opts = '';
    for (var i = 0; i < INFO_OPTIONS.length; i++) {
      var opt = INFO_OPTIONS[i];
      if (opt.g !== g) continue;
      var why = (opt.health && !health) || (opt.hr && !hr) ? ' (not on this watch)'
              : (opt.combo && !o.combos) ? ' (too wide here)' : '';
      if (why && opt.v !== cur) continue;
      opts += '<option value="' + opt.v + '"' + (opt.v === cur ? ' selected' : '') + '>' + esc(opt.n + why) + '</option>';
    }
    if (opts) out += '<optgroup label="' + esc(INFO_GROUPS[g]) + '">' + opts + '</optgroup>';
  }
  return out + '</select>';
}

// ------------------------------------------------------------
// Building blocks. Each returns an HTML string. Ids must be unique on the page.
// ------------------------------------------------------------

// Page title: the face's name, then an optional second part drawn in the accent color ('Radium' + '2').
function header(name, accentPart) {
  return '<h1>' + esc(name) + (accentPart ? ' <span>' + esc(accentPart) + '</span>' : '') + '</h1>'
       + '<p class="sub">Watchface Settings</p>';
}

// A titled card. id (optional) wraps the whole section so the page can show or hide it.
function section(title, inner, id) {
  return '<div class="sect"' + (id ? ' id="' + id + '"' : '') + '><h2>' + esc(title) + '</h2>'
       + '<div class="card">' + inner + '</div></div>';
}

// A small label above a control inside a card ("Show", "Temperature").
function caption(text) { return '<span class="cap">' + esc(text) + '</span>'; }

// Grey help text inside a card. html is trusted (it may hold &rarr; and <br>).
function note(html) { return '<span class="note">' + html + '</span>'; }

// Segmented buttons. items: [{ label, value }]; cur: the value to check. Values are numbers (read back with rad()).
// Ids are name + value, so the page can check one with getElementById(name + value).
function radios(name, items, cur) {
  var out = '<div class="seg">';
  for (var i = 0; i < items.length; i++) {
    var id = name + items[i].value;
    out += '<input type="radio" name="' + name + '" id="' + id + '" value="' + items[i].value + '"'
         + (items[i].value === cur ? ' checked' : '') + '><label for="' + id + '">' + esc(items[i].label) + '</label>';
  }
  return out + '</div>';
}

// An on/off switch row (read back with tog(id)).
function toggle(id, label, on) {
  return '<div class="row"><label for="' + id + '">' + esc(label) + '</label>'
       + '<label class="sw"><input type="checkbox" id="' + id + '"' + (on ? ' checked' : '') + '><span class="knob"></span></label></div>';
}

// A labelled row holding a control (usually an infoSelect).
function field(label, control, hidden) {
  return '<div class="field"' + (hidden ? ' style="display:none"' : '') + '><label>' + esc(label) + '</label>' + control + '</div>';
}

// A slider with its value shown on the right (as a number with thousands separators).
function slider(id, label, min, max, step, value) {
  return '<div class="slide"><div class="slide-lbl">' + esc(label) + ' <span id="' + id + '-val">'
       + Number(value).toLocaleString('en-US') + '</span></div>'
       + '<input type="range" id="' + id + '" min="' + min + '" max="' + max + '" step="' + step + '" value="' + value + '"'
       + ' oninput="document.getElementById(\'' + id + '-val\').textContent=Number(this.value).toLocaleString(\'en-US\')"></div>';
}

// A plain row with a color swatch on the right (for a short flat list of colors).
function colorRow(label, key) {
  return '<div class="row"><label>' + esc(label) + '</label>' + swatch(key) + '</div>';
}

// A color swatch that opens the picker for key (a key of the page's COLORS map, or of its CASCADE map).
function swatch(key) {
  return '<div class="swatch" id="sw-' + key + '" onclick="K.pick(\'' + key + '\');event.stopPropagation()"></div>';
}

// A color tree: rows that fold open, each with an optional swatch, as deep as needed (Radium uses four levels).
// node: { id, label, key, kids: [nodes] }. key is the swatch's color key; kids makes the row fold.
function tree(nodes, level) {
  level = level || 0;
  var out = '';
  for (var i = 0; i < nodes.length; i++) {
    var n = nodes[i];
    var sw = n.key ? swatch(n.key) : '';
    if (n.kids && n.kids.length) {
      out += '<div class="tr l' + level + ' fold" onclick="K.tree(\'' + n.id + '\')"><label>' + esc(n.label) + '</label>'
           + '<div class="right">' + sw + '<span class="xb" id="xb-' + n.id + '">+</span></div></div>'
           + '<div class="kids" id="kd-' + n.id + '">' + tree(n.kids, level + 1) + '</div>';
    } else {
      out += '<div class="tr l' + level + '"><label>' + esc(n.label) + '</label>' + sw + '</div>';
    }
  }
  return out;
}

// A grid of preset buttons in labelled rows. rows: [{ label, presets: [{ label, bg, edge, pip, text }] }], where
// bg/edge/text are CSS colors and pip is a CSS background (a color or a gradient). Each button calls
// applyPreset(index), with index counting across all rows, so the page keeps its presets in one flat list.
function presetGrid(rows) {
  var out = '<div class="presets">', n = 0;
  for (var r = 0; r < rows.length; r++) {
    if (rows[r].label) out += '<div class="preset-row-label">' + esc(rows[r].label) + '</div>';
    out += '<div class="preset-row">';
    for (var i = 0; i < rows[r].presets.length; i++, n++) {
      var p = rows[r].presets[i];
      out += '<div class="preset" onclick="applyPreset(' + n + ')" style="background:' + p.bg + ';border-color:' + p.edge + '">'
           + '<div class="preset-pip" style="background:' + p.pip + '"></div>'
           + '<div class="preset-label" style="color:' + p.text + '">' + esc(p.label) + '</div></div>';
    }
    out += '</div>';
  }
  return out + '</div>';
}

// ------------------------------------------------------------
// Page CSS. The theme sets --accent (buttons, switches, the selected segment) and --ink (text drawn on the accent);
// theme.css adds the face's own touches (Radium's lume glow, for example).
// ------------------------------------------------------------
var CSS = ''
  + '*{box-sizing:border-box}'
  + 'body{font-family:-apple-system,Roboto,Helvetica,Arial,sans-serif;background:#111;color:#fff;margin:0 auto;padding:16px 16px 28px;max-width:480px}'
  + 'h1{font-size:24px;margin:0 0 2px;letter-spacing:-0.5px}'
  + 'h1 span{color:var(--accent)}'
  + 'p.sub{color:#666;font-size:13px;margin:0 0 18px}'
  + 'h2{font-size:11px;text-transform:uppercase;color:#777;letter-spacing:1.5px;margin:20px 0 6px}'
  + '.card{background:#1a1a1a;border-radius:10px;overflow:hidden}'
  + '.row,.field{display:flex;align-items:center;justify-content:space-between;gap:12px;padding:10px 14px;border-bottom:1px solid #222}'
  + '.row:last-child,.field:last-child{border-bottom:none}'
  + '.row label{font-size:15px;color:#ddd;flex:1}'
  + '.field label{font-size:14px;color:#aaa;white-space:nowrap;min-width:64px}'
  + 'select{flex:1;min-width:0;background:#242424;color:#ddd;border:1px solid #333;border-radius:6px;padding:6px 8px;font-size:14px}'
  + '.cap{display:block;font-size:12px;color:#888;padding:10px 14px 0}'
  + '.note{display:block;font-size:12px;color:#666;line-height:1.45;padding:2px 14px 10px}'
  + '.seg{display:flex;gap:6px;padding:8px 14px 12px}'
  + '.seg input{display:none}'
  + '.seg label{flex:1;text-align:center;padding:8px 4px;border-radius:7px;background:#242424;font-size:13px;cursor:pointer;color:#aaa;line-height:1.25}'
  + '.seg input:checked+label{background:var(--accent);color:var(--ink);font-weight:bold}'
  + '.sw{position:relative;width:44px;height:26px;flex-shrink:0;flex:none}'
  + '.sw input{opacity:0;width:0;height:0}'
  + '.knob{position:absolute;cursor:pointer;top:0;left:0;right:0;bottom:0;background:#333;border-radius:13px;transition:.2s}'
  + '.knob:before{content:"";position:absolute;width:20px;height:20px;left:3px;bottom:3px;background:#777;border-radius:50%;transition:.2s}'
  + 'input:checked+.knob{background:var(--accent)}'
  + 'input:checked+.knob:before{transform:translateX(18px);background:var(--ink)}'
  + '.slide{padding:10px 14px 12px}'
  + '.slide-lbl{font-size:15px;color:#ddd;display:flex;justify-content:space-between;margin-bottom:8px}'
  + '.slide-lbl span{color:var(--accent);font-weight:bold}'
  + 'input[type=range]{width:100%;accent-color:var(--accent)}'
  // Color tree: level 0 rows are bold capitals; each deeper level is indented, smaller and on a darker ground.
  + '.tr{display:flex;align-items:center;justify-content:space-between;gap:8px;border-bottom:1px solid #222}'
  + '.tr.fold{cursor:pointer;user-select:none}'
  + '.tr label{flex:1;cursor:inherit}'
  + '.tr .right{display:flex;align-items:center;gap:8px}'
  + '.l0{padding:9px 14px}.l0 label{font-size:13px;font-weight:bold;text-transform:uppercase;letter-spacing:.06em;color:#fff}'
  + '.l1{padding:7px 14px 7px 28px;background:#141414}.l1 label{font-size:14px;color:#aaa}'
  + '.l2{padding:6px 14px 6px 42px;background:#0e0e0e}.l2 label{font-size:13px;color:#888}'
  + '.l3{padding:5px 14px 5px 56px;background:#090909}.l3 label{font-size:12px;color:#777}'
  + '.kids{display:none}.kids.open{display:block}'
  + '.xb{font-size:18px;color:#555;line-height:1;width:22px;text-align:center;transition:transform .2s}'
  + '.xb.open{transform:rotate(45deg);color:var(--accent)}'
  + '.swatch{width:32px;height:24px;border-radius:4px;cursor:pointer;border:2px solid #333;flex-shrink:0}'
  // Presets
  + '.presets{padding:4px 14px 10px}'
  + '.preset-row-label{font-size:10px;text-transform:uppercase;letter-spacing:.08em;color:#888;padding:8px 0 4px}'
  + '.preset-row{display:flex;gap:6px;margin-bottom:4px}'
  + '.preset{flex:1;min-width:0;border-radius:8px;border:2px solid #333;padding:8px 2px;cursor:pointer;display:flex;flex-direction:column;align-items:center;gap:5px}'
  + '.preset:active{opacity:.7}'
  + '.preset-pip{width:20px;height:3px;border-radius:2px}'
  + '.preset-label{font-size:10px;white-space:nowrap;overflow:hidden;max-width:100%}'
  // Color picker (one modal for the page)
  + '.modal-bg{display:none;position:fixed;top:0;left:0;right:0;bottom:0;background:rgba(0,0,0,.8);z-index:100;align-items:center;justify-content:center}'
  + '.modal-bg.open{display:flex}'
  + '.modal{background:#1a1a1a;border-radius:12px;padding:16px;width:90%;max-width:340px}'
  + '.modal h3{margin:0 0 12px;font-size:14px;color:#aaa;text-transform:uppercase;letter-spacing:1px}'
  + '.palette{display:grid;grid-template-columns:repeat(8,1fr);gap:4px}'
  + '.pal{width:100%;aspect-ratio:1;border-radius:3px;cursor:pointer;border:2px solid transparent}'
  + '.pal.sel{border-color:#fff}'
  + '.modal button{margin-top:12px;width:100%;padding:10px;background:#333;color:#aaa;border:none;border-radius:7px;font-size:14px;cursor:pointer}'
  + 'button.save{display:block;width:100%;padding:14px;background:var(--accent);color:var(--ink);border:none;border-radius:8px;font-size:17px;font-weight:bold;cursor:pointer;margin-top:24px}'
  + 'button.save:active{opacity:.8}';

// ------------------------------------------------------------
// Page-side helpers, included in every page's script before the page's own script.
//   rad(name)  the checked radio's value as a number (0 if none)    tog(id)  1 if the switch is on, else 0
//   sel(id)    a select's value as a number (0 if missing)          K.tree(id)  fold a color-tree row open or shut
//   Color picker: the page defines COLORS (key -> '#rrggbb'), and may define CASCADE (a parent key -> the keys it
//   sets, for "set all" swatches), LABELS (key -> picker title) and onColors() (redraws mixed swatches).
//   K.setColor(key, hex) sets one color and repaints; K.pick(key) opens the picker; K.paintAll() paints every swatch.
//   K.close(obj) returns the settings to the phone app and closes the page.
// ------------------------------------------------------------
var CLIENT = ''
  + 'function rad(n){var e=document.querySelector(\'input[name="\'+n+\'"]:checked\');return e?parseInt(e.value,10):0;}'
  + 'function tog(id){var e=document.getElementById(id);return e&&e.checked?1:0;}'
  + 'function sel(id){var e=document.getElementById(id);return e?parseInt(e.value,10)||0:0;}'
  + 'var COLORS={},CASCADE={},LABELS={};'
  + 'var K={'
  + 'tree:function(id){var k=document.getElementById("kd-"+id),b=document.getElementById("xb-"+id);'
  +   'var o=k.classList.toggle("open");b.classList.toggle("open",o);},'
  + 'paint:function(key){var e=document.getElementById("sw-"+key);if(e&&COLORS[key])e.style.background=COLORS[key];},'
  + 'paintAll:function(){for(var k in COLORS)K.paint(k);if(typeof onColors==="function")onColors();},'
  + 'setColor:function(key,hex){COLORS[key]=hex;K.paint(key);if(typeof onColors==="function")onColors();},'
  + 'keys:null,'
  + 'pick:function(key){K.keys=CASCADE[key]||[key];var cur=COLORS[key]||COLORS[K.keys[0]];'
  +   'document.getElementById("pk-title").textContent=LABELS[key]||key.replace(/([a-z])([A-Z])/g,"$1 $2");'
  +   'var g=document.getElementById("pk-grid");g.innerHTML="";'
  +   'PALETTE.forEach(function(hex){var d=document.createElement("div");d.className="pal"+(hex===cur?" sel":"");'
  +   'd.style.background=hex;d.title=PALETTE_NAMES[hex]||hex;'
  +   'd.onclick=function(){K.keys.forEach(function(k){COLORS[k]=hex;K.paint(k);});'
  +   'if(typeof onColors==="function")onColors();K.unpick();};g.appendChild(d);});'
  +   'document.getElementById("pk").classList.add("open");},'
  + 'unpick:function(){document.getElementById("pk").classList.remove("open");K.keys=null;},'
  + 'split:function(id,a,b){var e=document.getElementById("sw-"+id);'
  +   'if(e)e.style.background="linear-gradient(135deg,"+a+" 50%,"+b+" 50%)";},'
  + 'quad:function(id,a,b,c,d){var e=document.getElementById("sw-"+id);'
  +   'if(e)e.style.background="conic-gradient("+a+" 0 25%,"+b+" 0 50%,"+c+" 0 75%,"+d+" 0 100%)";},'
  + 'hex:function(n){var s=((n>>>0)&16777215).toString(16);while(s.length<6)s="0"+s;return "#"+s;},'
  + 'int:function(h){return parseInt(String(h).slice(1),16)||0;},'
  + 'close:function(o){window.location="pebblejs://close#"+encodeURIComponent(JSON.stringify(o));}'
  + '};';

// The whole page. opts: { title, theme: { accent, ink, css }, body, script, colors: bool (include the picker) }.
function page(opts) {
  var t = opts.theme || {};
  return '<!DOCTYPE html><html><head><meta charset="utf-8">'
    + '<meta name="viewport" content="width=device-width,initial-scale=1">'
    + '<title>' + esc(opts.title) + '</title>'
    + '<style>:root{--accent:' + (t.accent || '#ffffff') + ';--ink:' + (t.ink || '#000000') + '}' + CSS + (t.css || '') + '</style>'
    + '</head><body>'
    + opts.body
    + '<button class="save" onclick="save()">Save to Watch</button>'
    + (opts.colors ? '<div class="modal-bg" id="pk" onclick="if(event.target===this)K.unpick()"><div class="modal">'
        + '<h3 id="pk-title">Pick a color</h3><div class="palette" id="pk-grid"></div>'
        + '<button onclick="K.unpick()">Cancel</button></div></div>' : '')
    + '<script>'
    + (opts.colors ? 'var PALETTE=' + JSON.stringify(PALETTE) + ',PALETTE_NAMES=' + JSON.stringify(PALETTE_NAMES) + ';' : '')
    + CLIENT
    + (opts.script || '')
    + '</script></body></html>';
}

function dataUrl(html) { return 'data:text/html;charset=utf-8,' + encodeURIComponent(html); }

module.exports = {
  KIT_VERSION: 1,
  isColor: isColor, hasHealth: hasHealth, hasHR: hasHR,
  PALETTE: PALETTE, PALETTE_NAMES: PALETTE_NAMES,
  hexToInt: hexToInt, intToHex: intToHex, hexToIndex: hexToIndex, indexToHex: indexToHex,
  INFO_GROUPS: INFO_GROUPS, INFO_OPTIONS: INFO_OPTIONS, infoSelect: infoSelect,
  esc: esc, header: header, section: section, caption: caption, note: note, radios: radios, toggle: toggle,
  field: field, slider: slider, swatch: swatch, colorRow: colorRow, tree: tree, presetGrid: presetGrid,
  page: page, dataUrl: dataUrl
};
