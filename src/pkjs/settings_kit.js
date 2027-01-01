// ============================================================
// Settings kit -- the shared look and controls of the settings pages
//
// Radium 2, TallBoy, Bar Graph 2 and Monogram each ship an identical copy of this file, so their settings pages
// are siblings: the same card layout, controls, color picker and info line picker, in the same section order.
// Each face gives its own theme (accent color and a few touches of its own) and its own sections. When you change
// this file, copy it to the other faces unchanged; the line below is how to tell the copies apart.
// Monogram is parked (2026-12-09) and still ships kit 3: copy this file there when work on it resumes.
//   Kit version: 12 (2027-01-01: switches keep their 44 px size; a row's label style was stretching them)
//   Earlier: 11 (2027-01-01: a full-width line under the name on every page, the same 3 px line everywhere;
//                each face themes it by color and treatment in its own .rule CSS (Sterling: "the
//                same size line for all and differentiate by color / treatment"))
//   Earlier: 10 (2026-12-24: main plus extra. A wide line picks a main value and, optionally, an extra from a
//                related category that joins it when the pair fits (EXTRA_PAIRS, extraSelect). Nine combos split
//                into a main and an extra (SPLIT); their wide pickers no longer list them)
//   Earlier: 9 (2026-12-22: info line group headings keep only the leading rule, "── ACTIVITY", so a long
//                group name can't wrap a stray "──" onto its own line in the phone's picker)
//   Earlier: 8 (2026-12-22: presets in rows of four; color tree folds from a +/- box on the left, with a
//                line down the side of each open group, keeping the capital top-level rows and split swatches)
//   Earlier: 7 (2026-12-10: "Light left" is now "Day/night left", since after sunset it counts to sunrise)
//   Earlier: 6 (2026-12-10: info line pickers head each group with a greyed, unselectable line)
//   Earlier: 4 (2026-12-09: swatches, presets, folding rows and the picker work from a keyboard)
//                (and the same day: the Fire & Ice preset replaces Prism, last in the Special row)
//   Earlier: 3 (2026-12-09: an unknown platform is offered no heart rate); 2 (2026-12-04, THEMES)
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
// Watch platforms (SDK names). An unknown platform ('' or undefined) is offered color and Health, so a page opened
// in a browser or on a new watch never hides options it might need. Heart rate is the exception: most watches have
// no sensor, so an unknown one is offered none rather than a line that would most likely stay empty.
//   aplite: Pebble / Pebble Steel (black & white, no Health)    diorite: Pebble 2 (black & white, see below)
//   flint: Pebble 2 Duo (black & white)    basalt: Pebble Time    chalk: Pebble Time Round
//   emery: Pebble Time 2 (heart rate)      gabbro: Pebble Round 2
// diorite counts as a heart-rate watch on purpose: the Pebble 2 HR and the Pebble 2 SE (no sensor) share that
// platform name, and the phone can't tell them apart. On an SE the heart-rate line has no reading to show, so
// offering it costs SE owners one option they won't use; the watch side handles the missing sensor.
// ------------------------------------------------------------
var COLOR_PLATFORMS = ['basalt', 'chalk', 'emery', 'gabbro'];
var HR_PLATFORMS = ['diorite', 'emery'];
function isColor(p) { return !p || COLOR_PLATFORMS.indexOf(p) >= 0; }
function hasHealth(p) { return p !== 'aplite'; }
function hasHR(p) { return HR_PLATFORMS.indexOf(p) >= 0; }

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
  { v: 23, g: 4, n: 'Day/night left' },        // daylight left by day, time to sunrise by night
  { v: 34, g: 5, n: 'Day & date · temp', combo: 1 },
  { v: 31, g: 5, n: 'Steps · distance', health: 1, combo: 1 },
  { v: 35, g: 5, n: 'Steps · pace', health: 1, combo: 1 },
  { v: 18, g: 5, n: 'Steps · typical', health: 1, combo: 1 },
  { v: 19, g: 5, n: 'Typical · pace', health: 1, combo: 1 },
  { v: 32, g: 5, n: 'Calories · heart', health: 1, hr: 1, combo: 1 },
  { v: 33, g: 5, n: 'Active · resting cal', health: 1, combo: 1 },
  { v: 25, g: 5, n: 'Temp · UV', combo: 1 },
  { v: 30, g: 5, n: 'Temp · UV · AQI', combo: 1 },
  { v: 17, g: 5, n: 'Sunrise · sunset', combo: 1 },
  { v: 24, g: 5, n: 'UV · day/night left', combo: 1 },
  { v: 15, g: 6, n: 'Battery' },
  { v: 16, g: 6, n: 'Bluetooth' },
  { v: 20, g: 6, n: 'Battery · Bluetooth', combo: 1 }
];

// ---- Main plus extra (kit 10, 2026-12-24) ----
// A wide info line picks a main value and, optionally, an extra that joins it ("6,234 steps · 115%") only when the
// pair fits; when it doesn't, the line shows the main value alone. Sterling, 2026-12-24: "It also allows us more
// combos without a huge picker", with extras from "similar/related categories", and pairs that "work 2-way".
// EXTRA_PAIRS lists each pair once; both values offer the other as an extra, except where the second field is
// false (one way only: the first value offers the second, not the reverse).
//   Weather (5) is never an extra: its text ("72 F, partly cloudy") is too long to ride along.
//   Sunrise and sunset don't pair: "Sunrise · sunset" (17) stays one option, since the two shrink together.
var EXTRA_PAIRS = [
  [3, 4],                                      // day & date + temperature
  [4, 22], [4, 29], [22, 29],                  // temperature, UV, air quality
  [5, 22, false], [5, 29, false],              // weather + UV or air quality (weather is never an extra)
  [22, 23], [14, 23],                          // UV + day/night left, day length + day/night left
  [6, 7], [6, 9], [6, 8], [6, 26], [6, 10],    // steps + distance, pace, typical by now, typical day, active cal
  [7, 9], [8, 9],                              // distance + pace, typical by now + pace
  [10, 11], [27, 11],                          // active or total calories + heart rate
  [15, 16]                                     // battery + Bluetooth (Bluetooth shows only when the phone is lost)
];
// The combos that split into a main and an extra, and the pair each becomes (index.js moves saved lines over once).
// Typical · pace becomes pace + typical, so the line still keeps the pace when the pair doesn't fit.
// The other combos stay single options: Day & date is one idea that changes its own wording as it shrinks, and
// Sunrise · sunset (17), Active · resting cal (33) and Temp · UV · AQI (30) shrink as a whole.
var SPLIT = { 34: [3, 4], 31: [6, 7], 35: [6, 9], 18: [6, 8], 19: [9, 8], 32: [10, 11], 25: [4, 22], 24: [22, 23], 20: [15, 16] };
// The extras a main value offers on this watch, as INFO_OPTIONS entries, in their picker order.
function extrasFor(main, platform) {
  var health = hasHealth(platform), hr = hasHR(platform), out = [];
  for (var i = 0; i < INFO_OPTIONS.length; i++) {
    var opt = INFO_OPTIONS[i], ok = false;
    if ((opt.health && !health) || (opt.hr && !hr) || opt.combo) continue;
    for (var j = 0; j < EXTRA_PAIRS.length && !ok; j++) {
      var p = EXTRA_PAIRS[j];
      ok = (p[0] === main && p[1] === opt.v) || (p[2] !== false && p[1] === main && p[0] === opt.v);
    }
    if (ok) out.push(opt);
  }
  return out;
}
// The extra picker for one wide line: "Nothing" and the extras its main value offers. An extra saved for this line
// that its main no longer offers shows as Nothing (the watch draws no extra for it either way).
function extraSelect(id, main, cur, platform) {
  var opts = extrasFor(main, platform), out = '<select id="' + id + '"><option value="0">Nothing</option>';
  for (var i = 0; i < opts.length; i++)
    out += '<option value="' + opts[i].v + '"' + (opts[i].v === cur ? ' selected' : '') + '>' + esc(opts[i].n) + '</option>';
  return out + '</select>';
}

// Escapes text for use inside HTML (labels and attribute values built from settings).
function esc(s) {
  return String(s).replace(/&/g, '&amp;').replace(/</g, '&lt;').replace(/>/g, '&gt;').replace(/"/g, '&quot;');
}

// One info line picker, grouped. Options this watch or line can't show are left out; a saved choice that would be
// left out stays selected, marked "(not on this watch)" or "(too wide here)", so opening Settings never changes it.
// Each group starts with a heading line, "── ACTIVITY ──", as a disabled option: greyed and unselectable in every
// phone's picker. (Until kit 5 the groups were <optgroup>s, but the Pebble app's picker drew their labels on some
// phones and not others; Sterling asked for headings, 2026-12-10.)
//   id: the select's id    cur: the saved field ID    o.platform: SDK platform name    o.combos: offer combos here
//   o.skip: field IDs this face can't draw on this watch (optional; e.g. TallBoy on aplite, short of memory)
//   o.split: leave out the combos that split into a main and an extra (SPLIT), for lines with an extra picker
function infoSelect(id, cur, o) {
  var health = hasHealth(o.platform), hr = hasHR(o.platform);
  var out = '<select id="' + id + '"><option value="0"' + (cur === 0 ? ' selected' : '') + '>None</option>';
  for (var g = 0; g < INFO_GROUPS.length; g++) {
    var opts = '';
    for (var i = 0; i < INFO_OPTIONS.length; i++) {
      var opt = INFO_OPTIONS[i];
      if (opt.g !== g) continue;
      if (o.split && SPLIT[opt.v] && opt.v !== cur) continue;
      var why = (opt.health && !health) || (opt.hr && !hr) || (o.skip && o.skip.indexOf(opt.v) >= 0)
                ? ' (not on this watch)'
              : (opt.combo && !o.combos) ? ' (too wide here)' : '';
      if (why && opt.v !== cur) continue;
      opts += '<option value="' + opt.v + '"' + (opt.v === cur ? ' selected' : '') + '>' + esc(opt.n + why) + '</option>';
    }
    // Group heading: a leading rule and the name ("── ACTIVITY"). A trailing rule as well (kit 6-8) ended at a
    // different place for each name and wrapped onto a line of its own after "SUN & LIGHT" on an iPhone.
    if (opts) out += '<option disabled>' + esc('\u2500\u2500 ' + INFO_GROUPS[g].toUpperCase()) + '</option>' + opts;
  }
  return out + '</select>';
}

// ------------------------------------------------------------
// Building blocks. Each returns an HTML string. Ids must be unique on the page.
// ------------------------------------------------------------

// Page title: the face's name, then an optional second part drawn in the accent color ('Radium' + '2'), then the
// line that runs the width of the page between the name and the rest (themed per face: see .rule in the CSS).
function header(name, accentPart) {
  return '<h1>' + esc(name) + (accentPart ? ' <span>' + esc(accentPart) + '</span>' : '') + '</h1>'
       + '<div class="rule"></div>'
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
// Swatches, presets, folding rows and palette cells are <div>s styled as buttons, so each also carries
// role="button" and tabindex="0": a keyboard (or switch control) can reach it with Tab and press it with Enter
// or Space (the keydown handler in CLIENT), and a screen reader announces it as a button with its aria-label.
// Before kit 4 (2026-12-09) they could only be tapped (BG2-LUM-02, C11).
function swatch(key) {
  return '<div class="swatch" id="sw-' + key + '" role="button" tabindex="0" aria-label="'
       + esc(key.replace(/([a-z])([A-Z])/g, '$1 $2')) + ' color"'
       + ' onclick="K.pick(\'' + key + '\');event.stopPropagation()"></div>';
}

// A color tree: rows that fold open, each with an optional swatch, as deep as needed (Radium uses four levels).
// node: { id, label, key, kids: [nodes] }. key is the swatch's color key; kids makes the row fold.
// Layout (kit 8, Sterling 2026-12-22: the best of the two earlier looks): a row that folds starts with a +/- box on
// the left; a row that doesn't gets an empty box-sized gap, so labels at one level line up. An open group draws a
// thin line down from under its box to its last row, so the hierarchy reads at a glance. Each level is indented
// by TREE_INDENT px, which puts a child's box under its parent's label. Top-level rows keep their capitals and
// their own shade, and a mixed swatch keeps its diagonal split (the page's onColors() paints those).
var TREE_PAD = 14, TREE_BOX = 26, TREE_INDENT = 34;
function tree(nodes, level) {
  level = level || 0;
  var out = '', pad = TREE_PAD + level * TREE_INDENT;
  for (var i = 0; i < nodes.length; i++) {
    var n = nodes[i];
    var sw = n.key ? swatch(n.key) : '';
    if (n.kids && n.kids.length) {
      out += '<div class="tr l' + level + ' fold" style="padding-left:' + pad + 'px" role="button" tabindex="0"'
           + ' aria-expanded="false" id="fd-' + n.id + '" onclick="K.tree(\'' + n.id + '\')">'
           + '<span class="xb" id="xb-' + n.id + '" aria-hidden="true">+</span><label>' + esc(n.label) + '</label>' + sw + '</div>'
           // The group's side line sits under the middle of this row's box (see .kids:after).
           + '<div class="kids" id="kd-' + n.id + '" style="--lx:' + (pad + TREE_BOX / 2) + 'px">'
           + tree(n.kids, level + 1) + '</div>';
    } else {
      out += '<div class="tr l' + level + '" style="padding-left:' + pad + 'px"><span class="xb-gap"></span>'
           + '<label>' + esc(n.label) + '</label>' + sw + '</div>';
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
      out += '<div class="preset" role="button" tabindex="0" aria-label="' + esc(p.label) + ' preset"'
           + ' onclick="applyPreset(' + n + ')" style="background:' + p.bg + ';border-color:' + p.edge + '">'
           + '<div class="preset-pip" style="background:' + p.pip + '"></div>'
           + '<div class="preset-label" style="color:' + p.text + '">' + esc(p.label) + '</div></div>';
    }
    out += '</div>';
  }
  return out + '</div>';
}

// ------------------------------------------------------------
// THEMES: the shared color schemes, 32 in four rows of eight (Dark, Light, Color, Special). Every face's presets
// come from this one list, so a scheme looks like itself on every face; each face maps the fields onto its own
// color slots (see each face's config.js) and may swap in its own "Classic" (its original look) at index 3.
// Chosen 2026-12-04 from 40 Radium presets (Sterling's direction; the full story is in Radium 2's
// docs/design-history.md).
//
// Fields (named for Radium, where every one has a slot):
//   bg   = background        obg  = overlay background (behind the time and info lines)
//   tt   = time text: white on dark themes, black on light ones
//   lH/lM/lB/lS = lit hour / minute / battery / steps
//   dH/dM/dB/dS = dim (unlit) hour / minute / battery / steps
//   tH/tM       = tip: the current hour and minute
//   l1/l2/l3/l4 = info line colors (outer-top / inner-top / inner-bottom / outer-bottom)
//
// The rules the set follows:
//   - Each row runs in spectrum order: red, orange, yellow, green, blue, purple, then a neutral.
//   - The time is white on dark faces and black on light ones; everything else is quieter than it.
//   - Unlit is a shade of the lit color, at least 3:1 contrast from lit wherever the 64-color palette allows,
//     because lit against unlit is what makes the time readable on e-paper. (Scarlet's minutes and Lavender fall
//     short; their tips mark the edge.)
//   - Tips take the time color: the most contrast, and they balance the time. Classic keeps its mint tips.
//   - Info lines are a tint of the theme color, at most two colors (inner pair, outer pair), never the time color.
//   - Hours and minutes may sit one step apart in hue where it fits, like Radium's green to cyan.
// ------------------------------------------------------------
var THEME_ROWS = ['Dark', 'Light', 'Color', 'Special'];   // eight themes each, in THEMES order
var THEMES = [
  // ---- DARK (8) -- light on black ----
  { label:'Scarlet',       bg:'#000000',obg:'#000000',tt:'#ffffff',
    lH:'#ff0000',lM:'#aa0000',lB:'#aaaaaa',lS:'#aaaaaa',
    dH:'#550000',dM:'#550000',dB:'#550000',dS:'#550000',
    tH:'#ffffff',tM:'#ffffff',
    l1:'#ff5555',l2:'#ffaaaa',l3:'#ffaaaa',l4:'#ff5555' },
  { label:'Ember',         bg:'#000000',obg:'#000000',tt:'#ffffff',
    lH:'#ff5500',lM:'#ffaa00',lB:'#ff5500',lS:'#ffaa00',
    dH:'#550000',dM:'#555500',dB:'#550000',dS:'#555500',
    tH:'#ffffff',tM:'#ffffff',
    l1:'#ffaa00',l2:'#ffaa55',l3:'#ffaa55',l4:'#ffaa00' },
  { label:'Volt',          bg:'#000000',obg:'#000000',tt:'#ffffff',
    lH:'#aaff00',lM:'#ffff00',lB:'#aaff00',lS:'#ffff00',
    dH:'#555500',dM:'#555500',dB:'#555500',dS:'#555500',
    tH:'#ffffff',tM:'#ffffff',
    l1:'#aaaa55',l2:'#ffffaa',l3:'#ffffaa',l4:'#aaaa55' },
  // Radium Classic: the original all-green Radium, with its mint tips. Labelled 'Classic' so it fits its button.
  { label:'Classic',       bg:'#000000',obg:'#000000',tt:'#ffffff',
    lH:'#00ff00',lM:'#00ff00',lB:'#00ff00',lS:'#00ff00',
    dH:'#005500',dM:'#005500',dB:'#005500',dS:'#005500',
    tH:'#aaffaa',tM:'#aaffaa',
    l1:'#00ff00',l2:'#aaffaa',l3:'#aaffaa',l4:'#00ff00' },
  { label:'Radium',        bg:'#000000',obg:'#000000',tt:'#ffffff',
    lH:'#00ff00',lM:'#00ffff',lB:'#00ff00',lS:'#00ffff',
    dH:'#005500',dM:'#005555',dB:'#005500',dS:'#005555',
    tH:'#ffffff',tM:'#ffffff',
    l1:'#aaffff',l2:'#aaffaa',l3:'#aaffaa',l4:'#aaffff' },
  { label:'Cobalt',        bg:'#000000',obg:'#000000',tt:'#ffffff',
    lH:'#0055ff',lM:'#00aaff',lB:'#0055ff',lS:'#00aaff',
    dH:'#000055',dM:'#000055',dB:'#000055',dS:'#000055',
    tH:'#ffffff',tM:'#ffffff',
    l1:'#00aaff',l2:'#aaaaff',l3:'#aaaaff',l4:'#00aaff' },
  { label:'Violet',        bg:'#000000',obg:'#000000',tt:'#ffffff',
    lH:'#aa55ff',lM:'#aa55ff',lB:'#aa55ff',lS:'#aa55ff',
    dH:'#550055',dM:'#550055',dB:'#550055',dS:'#550055',
    tH:'#ffffff',tM:'#ffffff',
    l1:'#aa55aa',l2:'#ffaaff',l3:'#ffaaff',l4:'#aa55aa' },
  { label:'Slate',         bg:'#000000',obg:'#000000',tt:'#ffffff',
    lH:'#aaaaaa',lM:'#aaaaaa',lB:'#aaaaaa',lS:'#aaaaaa',
    dH:'#555555',dM:'#555555',dB:'#555555',dS:'#555555',
    tH:'#ffffff',tM:'#ffffff',
    l1:'#aaaaaa',l2:'#aaaaaa',l3:'#aaaaaa',l4:'#aaaaaa' },

  // ---- LIGHT (8) -- dark on white or cream ----
  { label:'Ruby',          bg:'#ffffff',obg:'#ffffff',tt:'#000000',
    lH:'#aa0000',lM:'#aa0000',lB:'#aa0000',lS:'#aa0000',
    dH:'#ffaaaa',dM:'#ffaaaa',dB:'#ffaaaa',dS:'#ffaaaa',
    tH:'#000000',tM:'#000000',
    l1:'#ff5555',l2:'#aa0000',l3:'#aa0000',l4:'#ff5555' },
  { label:'Amber',         bg:'#ffffff',obg:'#ffffff',tt:'#000000',
    lH:'#ff5500',lM:'#ff5500',lB:'#ff5500',lS:'#ff5500',
    dH:'#ffffaa',dM:'#ffffaa',dB:'#ffffaa',dS:'#ffffaa',
    tH:'#000000',tM:'#000000',
    l1:'#aa5500',l2:'#aa5500',l3:'#aa5500',l4:'#aa5500' },
  { label:'Sepia',         bg:'#ffffaa',obg:'#ffffaa',tt:'#000000',
    lH:'#550000',lM:'#550000',lB:'#550000',lS:'#550000',
    dH:'#ffaa55',dM:'#ffaa55',dB:'#ffaa55',dS:'#ffaa55',
    tH:'#000000',tM:'#000000',
    l1:'#aa5500',l2:'#aa5500',l3:'#aa5500',l4:'#aa5500' },
  { label:'Jade',          bg:'#ffffff',obg:'#ffffff',tt:'#000000',
    lH:'#005500',lM:'#005500',lB:'#005500',lS:'#005500',
    dH:'#aaffaa',dM:'#aaffaa',dB:'#aaffaa',dS:'#aaffaa',
    tH:'#000000',tM:'#000000',
    l1:'#00aa55',l2:'#005500',l3:'#005500',l4:'#00aa55' },
  { label:'Sapphire',      bg:'#ffffff',obg:'#ffffff',tt:'#000000',
    lH:'#0000aa',lM:'#5555ff',lB:'#555555',lS:'#555555',
    dH:'#aaaaff',dM:'#aaffff',dB:'#aaaaff',dS:'#aaffff',
    tH:'#000000',tM:'#000000',
    l1:'#5555ff',l2:'#0000aa',l3:'#0000aa',l4:'#5555ff' },
  { label:'Lavender',      bg:'#ffffff',obg:'#ffffff',tt:'#000000',
    lH:'#aa00ff',lM:'#aa00ff',lB:'#aa00ff',lS:'#aa00ff',
    dH:'#ffaaff',dM:'#ffaaff',dB:'#ffaaff',dS:'#ffaaff',
    tH:'#000000',tM:'#000000',
    l1:'#aa55aa',l2:'#aa00ff',l3:'#aa00ff',l4:'#aa55aa' },
  { label:'Rose',          bg:'#ffffff',obg:'#ffffff',tt:'#000000',
    lH:'#aa0055',lM:'#aa0055',lB:'#aa0055',lS:'#aa0055',
    dH:'#ffaaff',dM:'#ffaaff',dB:'#ffaaff',dS:'#ffaaff',
    tH:'#000000',tM:'#000000',
    l1:'#ff0055',l2:'#aa0055',l3:'#aa0055',l4:'#ff0055' },
  { label:'Paper',         bg:'#ffffff',obg:'#ffffff',tt:'#000000',
    lH:'#555555',lM:'#555555',lB:'#555555',lS:'#555555',
    dH:'#aaaaaa',dM:'#aaaaaa',dB:'#aaaaaa',dS:'#aaaaaa',
    tH:'#000000',tM:'#000000',
    l1:'#555555',l2:'#555555',l3:'#555555',l4:'#555555' },

  // ---- COLORS (8) -- on a colored background; the unlit track is engraved (darker or lighter than the background) ----
  { label:'Crimson',       bg:'#aa0000',obg:'#aa0000',tt:'#ffffff',
    lH:'#ffaaaa',lM:'#ffaaaa',lB:'#ffaaaa',lS:'#ffaaaa',
    dH:'#550000',dM:'#550000',dB:'#550000',dS:'#550000',
    tH:'#ffffff',tM:'#ffffff',
    l1:'#ffaaaa',l2:'#ffaaaa',l3:'#ffaaaa',l4:'#ffaaaa' },
  { label:'Flame',         bg:'#ff5500',obg:'#ff5500',tt:'#000000',
    lH:'#550000',lM:'#550000',lB:'#550000',lS:'#550000',
    dH:'#ffaa55',dM:'#ffaa55',dB:'#ffaa55',dS:'#ffaa55',
    tH:'#000000',tM:'#000000',
    l1:'#550000',l2:'#550000',l3:'#550000',l4:'#550000' },
  { label:'Solar',         bg:'#ffff55',obg:'#ffff55',tt:'#000000',
    lH:'#aa5500',lM:'#aa5500',lB:'#aa5500',lS:'#aa5500',
    dH:'#ffffaa',dM:'#ffffaa',dB:'#ffffaa',dS:'#ffffaa',
    tH:'#000000',tM:'#000000',
    l1:'#aa5500',l2:'#550000',l3:'#550000',l4:'#aa5500' },
  { label:'Forest',        bg:'#005500',obg:'#005500',tt:'#ffffff',
    lH:'#aaffaa',lM:'#aaffaa',lB:'#aaffaa',lS:'#aaffaa',
    dH:'#000000',dM:'#000000',dB:'#000000',dS:'#000000',
    tH:'#ffffff',tM:'#ffffff',
    l1:'#aaffaa',l2:'#aaffaa',l3:'#aaffaa',l4:'#aaffaa' },
  { label:'Teal',          bg:'#005555',obg:'#005555',tt:'#ffffff',
    lH:'#aaffff',lM:'#aaffff',lB:'#aaffff',lS:'#aaffff',
    dH:'#000000',dM:'#000000',dB:'#000000',dS:'#000000',
    tH:'#ffffff',tM:'#ffffff',
    l1:'#aaffff',l2:'#aaffff',l3:'#aaffff',l4:'#aaffff' },
  { label:'Sky',           bg:'#55aaff',obg:'#55aaff',tt:'#000000',
    lH:'#000055',lM:'#000055',lB:'#000055',lS:'#000055',
    dH:'#aaffff',dM:'#aaffff',dB:'#aaffff',dS:'#aaffff',
    tH:'#000000',tM:'#000000',
    l1:'#000055',l2:'#000055',l3:'#000055',l4:'#000055' },
  { label:'Midnight',      bg:'#0000aa',obg:'#0000aa',tt:'#ffffff',
    lH:'#00ffff',lM:'#aaaaff',lB:'#00ffff',lS:'#aaaaff',
    dH:'#000055',dM:'#000055',dB:'#000055',dS:'#000055',
    tH:'#ffffff',tM:'#ffffff',
    l1:'#00ffff',l2:'#aaffff',l3:'#aaffff',l4:'#00ffff' },
  { label:'Plum',          bg:'#550055',obg:'#550055',tt:'#ffffff',
    lH:'#ff55ff',lM:'#ff55ff',lB:'#ff55ff',lS:'#ff55ff',
    dH:'#000000',dM:'#000000',dB:'#000000',dS:'#000000',
    tH:'#ffffff',tM:'#ffffff',
    l1:'#ff55ff',l2:'#ffaaff',l3:'#ffaaff',l4:'#ff55ff' },

  // ---- SPECIAL (8) -- many colors, on purpose ----
  { label:'Inferno',       bg:'#000000',obg:'#000000',tt:'#ffffff',
    lH:'#ff0000',lM:'#ff5500',lB:'#ffaa00',lS:'#aaff00',
    dH:'#550000',dM:'#550000',dB:'#550000',dS:'#550000',
    tH:'#ffffff',tM:'#ffffff',
    l1:'#aaaaaa',l2:'#ffaa00',l3:'#ffaa00',l4:'#aaaaaa' },
  { label:'Rainbow',       bg:'#000000',obg:'#000000',tt:'#ffffff',
    lH:'#ff0000',lM:'#ffaa00',lB:'#00ff00',lS:'#00ffff',
    dH:'#550000',dM:'#555500',dB:'#550000',dS:'#555500',
    tH:'#ffffff',tM:'#ffffff',
    l1:'#aaaaaa',l2:'#ffaa55',l3:'#aaaaaa',l4:'#aaaaaa' },
  { label:'GoldEye',       bg:'#000000',obg:'#005500',tt:'#ffffff',
    lH:'#ff5500',lM:'#00aaff',lB:'#aaff00',lS:'#aaff00',
    dH:'#550000',dM:'#0000aa',dB:'#550000',dS:'#0000aa',
    tH:'#ffffff',tM:'#ffffff',
    l1:'#aaff00',l2:'#aaff00',l3:'#aaff00',l4:'#aaff00' },
  { label:'Poison',        bg:'#550055',obg:'#550055',tt:'#ffffff',
    lH:'#aaff00',lM:'#00ff55',lB:'#aaff00',lS:'#00ff55',
    dH:'#000000',dM:'#000000',dB:'#000000',dS:'#000000',
    tH:'#ffffff',tM:'#ffffff',
    l1:'#55aa55',l2:'#aaffaa',l3:'#aaffaa',l4:'#55aa55' },
  { label:'Aurora',        bg:'#000000',obg:'#000000',tt:'#ffffff',
    lH:'#00ff55',lM:'#00ffff',lB:'#00aaff',lS:'#aaffaa',
    dH:'#005500',dM:'#005555',dB:'#005500',dS:'#005555',
    tH:'#ffffff',tM:'#ffffff',
    l1:'#aaffff',l2:'#aaffaa',l3:'#aaffaa',l4:'#aaffff' },
  { label:'Ocean',         bg:'#000000',obg:'#000000',tt:'#ffffff',
    lH:'#00aaff',lM:'#00ffff',lB:'#00aaff',lS:'#00aaff',
    dH:'#000055',dM:'#005555',dB:'#000055',dS:'#005555',
    tH:'#ffffff',tM:'#ffffff',
    l1:'#00aaff',l2:'#aaffff',l3:'#aaffff',l4:'#00aaff' },
  { label:'Neon',          bg:'#000000',obg:'#000000',tt:'#ffffff',
    lH:'#00ff00',lM:'#ff00ff',lB:'#00ffff',lS:'#ff55ff',
    dH:'#005500',dM:'#550055',dB:'#005500',dS:'#550055',
    tH:'#ffffff',tM:'#ffffff',
    l1:'#ffaaff',l2:'#aaffaa',l3:'#aaffaa',l4:'#ffaaff' },
  // Fire & Ice (2026-12-09) took Prism's place: Prism was already red against cyan, with lime and purple
  // for battery and steps. Fire & Ice keeps the two sides apart: warm hours and battery, cool minutes and steps,
  // white time, and no purple.
  { label:'Fire & Ice',    bg:'#000000',obg:'#000000',tt:'#ffffff',
    lH:'#ff5500',lM:'#00ffff',lB:'#ffaa00',lS:'#00aaff',
    dH:'#550000',dM:'#005555',dB:'#550000',dS:'#005555',
    tH:'#ffffff',tM:'#ffffff',
    l1:'#aaffff',l2:'#ffaa55',l3:'#ffaa55',l4:'#aaffff' },
];

// ------------------------------------------------------------
// Page CSS. The theme sets --accent (buttons, switches, the selected segment) and --ink (text drawn on the accent);
// theme.css adds the face's own touches (Radium's lume glow, for example).
// Grey text is kept at #999 or lighter on the near-black cards so helper notes stay readable (about 6:1).
// --ink should be whichever of black or white reads best on --accent: on the mid-tone accents used here, black.
// ------------------------------------------------------------
var CSS = ''
  + '*{box-sizing:border-box}'
  + 'body{font-family:-apple-system,Roboto,Helvetica,Arial,sans-serif;background:#111;color:#fff;margin:0 auto;padding:16px 16px 28px;max-width:480px}'
  + 'h1{font-size:24px;margin:0 0 2px;letter-spacing:-0.5px}'
  + 'h1 span{color:var(--accent)}'
  + '.rule{height:3px;border-radius:2px;margin:8px 0 10px;background:var(--accent)}'
  + 'p.sub{color:#999;font-size:13px;margin:0 0 18px}'
  + 'h2{font-size:11px;text-transform:uppercase;color:#999;letter-spacing:1.5px;margin:20px 0 6px}'
  + '.card{background:#1a1a1a;border-radius:10px;overflow:hidden}'
  + '.row,.field{display:flex;align-items:center;justify-content:space-between;gap:12px;padding:10px 14px;border-bottom:1px solid #222}'
  + '.row:last-child,.field:last-child{border-bottom:none}'
  + '.row label{font-size:15px;color:#ddd;flex:1}'
  + '.field label{font-size:14px;color:#aaa;white-space:nowrap;min-width:64px}'
  + 'select{flex:1;min-width:0;background:#242424;color:#ddd;border:1px solid #333;border-radius:6px;padding:6px 8px;font-size:14px}'
  + '.cap{display:block;font-size:12px;color:#aaa;padding:10px 14px 0}'
  + '.note{display:block;font-size:12px;color:#999;line-height:1.45;padding:2px 14px 10px}'
  + '.seg{display:flex;gap:6px;padding:8px 14px 12px}'
  + '.seg input{display:none}'
  + '.seg label{flex:1;text-align:center;padding:8px 4px;border-radius:7px;background:#242424;font-size:13px;cursor:pointer;color:#aaa;line-height:1.25}'
  + '.seg input:checked+label{background:var(--accent);color:var(--ink);font-weight:bold}'
  // '.row .sw' outranks '.row label' (which gives row labels flex:1); with '.sw' alone every switch stretched
  // across the row, its knob left near the middle (found rendering the pages, 2027-01-01).
  + '.row .sw,.sw{position:relative;width:44px;height:26px;flex:none}'
  + '.sw input{opacity:0;width:0;height:0}'
  + '.knob{position:absolute;cursor:pointer;top:0;left:0;right:0;bottom:0;background:#333;border-radius:13px;transition:.2s}'
  + '.knob:before{content:"";position:absolute;width:20px;height:20px;left:3px;bottom:3px;background:#777;border-radius:50%;transition:.2s}'
  + 'input:checked+.knob{background:var(--accent)}'
  + 'input:checked+.knob:before{transform:translateX(18px);background:var(--ink)}'
  + '.slide{padding:10px 14px 12px}'
  + '.slide-lbl{font-size:15px;color:#ddd;display:flex;justify-content:space-between;margin-bottom:8px}'
  + '.slide-lbl span{color:var(--accent);font-weight:bold}'
  + 'input[type=range]{width:100%;accent-color:var(--accent)}'
  // Color tree: level 0 rows are bold capitals on their own shade; each deeper level is indented (left padding set
  // per row by tree()), smaller and on a darker ground. A folding row starts with a +/- box; an open group draws a
  // line down its left side from under that box (.kids:after, drawn over the rows' backgrounds).
  + '.tr{display:flex;align-items:center;gap:10px;border-bottom:1px solid #222;padding-right:14px}'
  + '.tr.fold{cursor:pointer;user-select:none}'
  + '.tr label{flex:1;cursor:inherit}'
  + '.l0{padding-top:9px;padding-bottom:9px;background:#1f1f1f}.l0 label{font-size:13px;font-weight:bold;text-transform:uppercase;letter-spacing:.06em;color:#fff}'
  + '.l1{padding-top:7px;padding-bottom:7px;background:#141414}.l1 label{font-size:14px;color:#aaa}'
  + '.l2{padding-top:6px;padding-bottom:6px;background:#0e0e0e}.l2 label{font-size:13px;color:#888}'
  + '.l3{padding-top:5px;padding-bottom:5px;background:#090909}.l3 label{font-size:12px;color:#777}'
  + '.kids{display:none;position:relative}.kids.open{display:block}'
  + '.kids:after{content:"";position:absolute;left:var(--lx);top:0;bottom:0;border-left:1px solid #444;pointer-events:none}'
  + '.xb,.xb-gap{width:26px;height:26px;flex:none;box-sizing:border-box}'
  + '.xb{border:1px solid #444;border-radius:6px;display:flex;align-items:center;justify-content:center;font-size:18px;line-height:1;color:#aaa}'
  + '.xb.open{border-color:var(--accent);color:var(--accent)}'
  + '.swatch{width:32px;height:24px;border-radius:4px;cursor:pointer;border:2px solid #333;flex-shrink:0}'
  // A visible ring on whatever the keyboard has focused (focus-visible: not shown after a tap).
  + '[role=button]:focus-visible,button:focus-visible,input:focus-visible,select:focus-visible{outline:2px solid var(--accent);outline-offset:2px}'
  // Presets
  + '.presets{padding:4px 14px 10px}'
  + '.preset-row-label{font-size:10px;text-transform:uppercase;letter-spacing:.08em;color:#888;padding:8px 0 4px}'
  // Rows of four (Sterling, 2026-12-22): eight across cut names short ("Scarle"); each group of eight wraps to 4 x 2.
  + '.preset-row{display:grid;grid-template-columns:repeat(4,1fr);gap:6px;margin-bottom:4px}'
  + '.preset{min-width:0;border-radius:8px;border:2px solid #333;padding:8px 2px;cursor:pointer;display:flex;flex-direction:column;align-items:center;gap:5px}'
  + '.preset:active{opacity:.7}'
  + '.preset-pip{width:20px;height:3px;border-radius:2px}'
  + '.preset-label{font-size:13px;white-space:nowrap;overflow:hidden;text-overflow:ellipsis;max-width:100%}'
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
  +   'var o=k.classList.toggle("open");b.classList.toggle("open",o);b.textContent=o?"\u2212":"+";'
  +   'var f=document.getElementById("fd-"+id);if(f)f.setAttribute("aria-expanded",o?"true":"false");},'
  + 'paint:function(key){var e=document.getElementById("sw-"+key);if(e&&COLORS[key])e.style.background=COLORS[key];},'
  + 'paintAll:function(){for(var k in COLORS)K.paint(k);if(typeof onColors==="function")onColors();},'
  + 'setColor:function(key,hex){COLORS[key]=hex;K.paint(key);if(typeof onColors==="function")onColors();},'
  + 'keys:null,opener:null,'
  + 'pick:function(key){K.keys=CASCADE[key]||[key];var cur=COLORS[key]||COLORS[K.keys[0]];'
  +   'K.opener=document.getElementById("sw-"+key);'
  +   'document.getElementById("pk-title").textContent=LABELS[key]||key.replace(/([a-z])([A-Z])/g,"$1 $2");'
  +   'var g=document.getElementById("pk-grid");g.innerHTML="";'
  +   'var first=null;'
  +   'PALETTE.forEach(function(hex){var d=document.createElement("div");d.className="pal"+(hex===cur?" sel":"");'
  +   'd.style.background=hex;d.title=PALETTE_NAMES[hex]||hex;'
  +   'd.setAttribute("role","button");d.tabIndex=0;d.setAttribute("aria-label",d.title);'
  +   'if(hex===cur||!first)first=d;'   // focus lands on the current color, else the first cell
  +   'd.onclick=function(){K.keys.forEach(function(k){COLORS[k]=hex;K.paint(k);});'
  +   'if(typeof onColors==="function")onColors();K.unpick();};g.appendChild(d);});'
  +   'document.getElementById("pk").classList.add("open");if(first)first.focus();},'
  // Closing the picker hands focus back to the swatch that opened it, so a keyboard user carries on from there.
  + 'unpick:function(){document.getElementById("pk").classList.remove("open");K.keys=null;'
  +   'if(K.opener&&K.opener.focus)K.opener.focus();K.opener=null;},'
  + 'split:function(id,a,b){var e=document.getElementById("sw-"+id);'
  +   'if(e)e.style.background="linear-gradient(135deg,"+a+" 50%,"+b+" 50%)";},'
  + 'quad:function(id,a,b,c,d){var e=document.getElementById("sw-"+id);'
  +   'if(e)e.style.background="conic-gradient("+a+" 0 25%,"+b+" 0 50%,"+c+" 0 75%,"+d+" 0 100%)";},'
  + 'hex:function(n){var s=((n>>>0)&16777215).toString(16);while(s.length<6)s="0"+s;return "#"+s;},'
  + 'int:function(h){return parseInt(String(h).slice(1),16)||0;},'
  + 'close:function(o){window.location="pebblejs://close#"+encodeURIComponent(JSON.stringify(o));}'
  + '};'
  // Keyboard: Enter or Space presses a focused <div role="button"> (real <button>s and inputs already do this);
  // Escape closes the color picker.
  + 'document.addEventListener("keydown",function(e){'
  +   'if(e.key==="Escape"&&K.keys){K.unpick();return;}'
  +   'var t=e.target;if((e.key==="Enter"||e.key===" ")&&t&&t.getAttribute&&t.getAttribute("role")==="button"'
  +   '&&t.tagName!=="BUTTON"){e.preventDefault();t.click();}});';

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
  KIT_VERSION: 12,  // keep in step with "Kit version" in the header
  THEMES: THEMES, THEME_ROWS: THEME_ROWS,
  isColor: isColor, hasHealth: hasHealth, hasHR: hasHR,
  PALETTE: PALETTE, PALETTE_NAMES: PALETTE_NAMES,
  hexToInt: hexToInt, intToHex: intToHex, hexToIndex: hexToIndex, indexToHex: indexToHex,
  INFO_GROUPS: INFO_GROUPS, INFO_OPTIONS: INFO_OPTIONS, infoSelect: infoSelect,
  EXTRA_PAIRS: EXTRA_PAIRS, SPLIT: SPLIT, extrasFor: extrasFor, extraSelect: extraSelect,
  esc: esc, header: header, section: section, caption: caption, note: note, radios: radios, toggle: toggle,
  field: field, slider: slider, swatch: swatch, colorRow: colorRow, tree: tree, presetGrid: presetGrid,
  page: page, dataUrl: dataUrl
};
