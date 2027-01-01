// ============================================================
// TallBoy -- settings page (built on the phone, shown as a data: URL)
//
// buildUrl(s, platform, clock24h) returns the whole page (HTML, CSS and script) as a data: URL.
//   s: the current settings, as loadSettings() in index.js returns them (always complete).
//   platform: the SDK platform name ('basalt', 'diorite', ...), or '' when unknown.
//   clock24h: true if the watch last reported a 24-hour clock, false for 12-hour, null if it never has. On a 24-hour
//             watch the Time section (the 12-hour leading-zero choice) is left out, since it does nothing there.
// The layout, controls, color picker and info line options come from settings_kit.js, which Radium 2, Bar Graph 2
// and Monogram share, so the faces' settings pages look and work alike. This file holds what is TallBoy's own:
// its two info line layouts, its two color modes (Dynamic (Pace) and Standard), its presets and color tree, and its
// page theme.
// On Save the page returns the settings object (the same shape as DEFAULT_SETTINGS in index.js), which index.js
// stores and sends to the watch as the Cfg* message keys. Info line values must match SlotType in src/main.c,
// and the mode and layout values must match InfoMode and InfoLayout there.
// ============================================================
var K = require('./settings_kit');
var Preview = require('./preview');

// Most wide lines each watch draws above the digits, and the most below (WIDE_LINES in src/main.c; Sterling,
// 2026-12-10): emery 3, chalk 1, every other watch 2. The rows past the limit are hidden on the page but keep their
// values. A platform the page doesn't know gets all three.
var WIDE_LINES = { aplite: 2, basalt: 2, diorite: 2, flint: 2, chalk: 1, gabbro: 2, emery: 3 };
// Most lines the stacked column draws on round watches (ROUND_STACK_LINES in src/main.c); rect watches draw all
// eight. The page still offers eight on round, because a line with no data (weather before the first fetch, say)
// gives its place to the next one down.
var ROUND_STACK_LINES = { chalk: 6, gabbro: 8 };
// Watches that can draw a large wide line (HAS_LARGE in src/main.c): one large line a side in place of the small
// ones, picked per side (Sterling, 2026-12-16: "you'd pick large and get 1 slot or small and get 2"). Aplite is
// short of memory and the Time Round's one small line a side already fills its space ("Chalk stays at 1/1 small").
var HAS_LARGE = { basalt: 1, diorite: 1, flint: 1, emery: 1, gabbro: 1 };

// The Standard colors (color mode 1; "Theme" and "Static" in older notes). TallBoy stores each as a 6-bit GColor value
// (0 = black, 63 = white). On the page they live in the COLORS map as '#rrggbb' under these keys; the fourteen info
// line colors are colL0-colL13 there (the six wide slots, then the eight stacked ones) and travel as one colLines
// list in the saved settings (see index.js).
var LINE_KEYS = [];
for (var lk = 0; lk < 14; lk++) LINE_KEYS.push('colL' + lk);
var COLOR_KEYS = ['colBg', 'colDigH', 'colColon', 'colDigM', 'colShadow', 'colShColon', 'colShM'].concat(LINE_KEYS);

// ------------------------------------------------------------
// PRESETS for the Standard colors: the 32 shared themes in settings_kit.js (THEMES), mapped onto TallBoy's colors.
// The digits and the colon take the theme's time color (white on dark themes, black on light ones), so the time
// stands out and reads as one piece (Sterling, 2026-12-22: "the digits should stand out and be the same color as
// the colon. White colons with muted digits is weird"; until then the digits took the lit colors, often pale or
// dark shades, beside a white colon). The Special row (indexes 24-31) is the exception: those themes are built on
// two bright accents, so their hours and minutes keep the theme's lit colors (falling back to the time color if
// one is under 3:1 on the background). Their colon can't match both, and the rule (Sterling, 2026-12-22) is that
// the colon is never the most prominent element: the digits are. So it takes a third, quieter color, quietColon()
// below: the mix of the two digit colors, one Pebble step darker (lighter on a light background) until it reads
// less strongly than either digit.
// Every info line takes the theme's inner info-line tint (or the outer one, or the time
// color, if that is under 3:1 on the background); the shadow the unlit shades, the hour's behind the hours and
// colon and the minute's behind the minutes, for a little depth. A preset sets every line alike; each line can
// then be changed on its own. TallBoy's own Classic (white on black) takes the theme list's Classic slot.
// ------------------------------------------------------------
function lum(hex) {   // relative luminance of '#rrggbb' (WCAG)
  var n = parseInt(hex.slice(1), 16), c = [n >> 16 & 255, n >> 8 & 255, n & 255].map(function(v) {
    v /= 255; return v <= 0.03928 ? v / 12.92 : Math.pow((v + 0.055) / 1.055, 2.4);
  });
  return 0.2126 * c[0] + 0.7152 * c[1] + 0.0722 * c[2];
}
function contrast(a, b) { var x = lum(a), y = lum(b); return (Math.max(x, y) + 0.05) / (Math.min(x, y) + 0.05); }
function readable(bg) {   // the first color that reads on bg at 3:1 or more; the last is the fallback
  for (var i = 1; i < arguments.length - 1; i++) if (contrast(arguments[i], bg) >= 3) return arguments[i];
  return arguments[arguments.length - 1];
}
// Pebble colors have four levels a channel (00, 55, aa, ff). step() moves each channel one level toward black
// (dir -1) or white (+1); snap() rounds a mixed color to the nearest Pebble color.
function snap(v) { return Math.round(v / 85) * 85; }
function toHex(r, g, b) { return '#' + [r, g, b].map(function(v) { return ('0' + v.toString(16)).slice(-2); }).join(''); }
function rgb(hex) { var n = parseInt(hex.slice(1), 16); return [n >> 16 & 255, n >> 8 & 255, n & 255]; }
function step(hex, dir) {
  var c = rgb(hex).map(function(v) { return Math.max(0, Math.min(255, v + dir * 85)); });
  return toHex(c[0], c[1], c[2]);
}
// The colon for a two-tone time: less prominent than both digits (lower contrast on the background than either),
// but still there (at least 1.5:1). Starts from the mix of the two digit colors, stepped toward the background.
function quietColon(bg, h, m) {
  var a = rgb(h), b = rgb(m), dir = lum(bg) < 0.5 ? -1 : 1;
  var c = toHex(snap((a[0] + b[0]) / 2), snap((a[1] + b[1]) / 2), snap((a[2] + b[2]) / 2));
  var limit = Math.min(contrast(h, bg), contrast(m, bg));
  for (var i = 0; i < 4 && contrast(c, bg) >= limit * 0.6; i++) {
    var next = step(c, dir);
    if (contrast(next, bg) < 1.5) break;
    c = next;
  }
  return c;
}
var SPECIAL_FROM = 24;   // first theme of the Special row (THEMES is four rows of eight)
var PRESETS = K.THEMES.map(function(t, i) {
  var p = (i === 3)
    ? { label: 'Classic', colBg: '#000000', colDigH: '#ffffff', colDigM: '#ffffff', colColon: '#ffffff',
        colShadow: '#000000', colShColon: '#000000', colShM: '#000000' }
    : { label: t.label, colBg: t.bg,
        colDigH: i >= SPECIAL_FROM ? readable(t.bg, t.lH, t.tt) : t.tt,
        colDigM: i >= SPECIAL_FROM ? readable(t.bg, t.lM, t.tt) : t.tt,
        colColon: t.tt, colShadow: t.dH, colShColon: t.dH, colShM: t.dM };
  if (i >= SPECIAL_FROM && p.colDigH !== p.colDigM) p.colColon = quietColon(t.bg, p.colDigH, p.colDigM);
  var info = (i === 3) ? '#ffffff' : readable(t.bg, t.l2, t.l1, t.tt);
  LINE_KEYS.forEach(function(k) { p[k] = info; });
  return p;
});

module.exports = {
  buildUrl: function(s, platform, clock24h) {
    var color = K.isColor(platform);

    // ----------------------------------------------------------------
    // ALERTS: the double buzz when the phone disconnects (on by default; skipped in Quiet Time). Same switch, same
    // place, on Radium and Bar Graph.
    // ----------------------------------------------------------------
    var alerts = K.toggle('bb', 'Buzz on Bluetooth loss', s.btBuzz !== undefined ? s.btBuzz : 1)
      + K.note('Two short buzzes when your phone disconnects. Never during Quiet Time.');

    // ----------------------------------------------------------------
    // TIME: the hour on a 12-hour clock. LeadingZero 1 keeps "08:04" (the default), 0 drops the zero and the
    // digits recenter. One switch (2026-12-22; Sterling found the two "08:04" / "8:04" buttons unclear), the same
    // control as Radium's page.
    // ----------------------------------------------------------------
    var time = K.toggle('lz', 'Leading zero', s.leadingZero !== undefined ? s.leadingZero : 1)
      + K.note('On shows 08:04, off shows 8:04. Only for 12-hour time: 24-hour time always shows two digits, '
             + 'and the clock follows your Pebble\'s 12/24-hour setting.');

    // ----------------------------------------------------------------
    // INFO DISPLAY: when the info lines show, and where.
    // Mode values match InfoMode in main.c: 2 always on, 1 always off, 3 shake toggles, 4 shake shows them for
    // a minute ("1 min", the default from v3.72 until "Shake" took over on 2026-12-10), 0 debug (each shake cycles
    // the views). The order and names match Radium's page; Debug is TallBoy's extra.
    // Layout values match InfoLayout: 0 wide, 1 stacked left, 2 right.
    // ----------------------------------------------------------------
    var infoDisplay = K.caption('Show')
      + K.radios('im', [{ label: 'On', value: 2 }, { label: 'Off', value: 1 }, { label: 'Shake', value: 3 },
                        { label: '1 min', value: 4 }, { label: 'Debug', value: 0 }], s.infoMode)
      + K.note('1 min shows the time alone at rest and the info lines for a minute after a shake. Shake toggles them. '
             + 'Debug steps through every view, one per shake.')
      + '<div id="layout-pick">' + K.caption('Layout')
      + K.radios('il', [{ label: 'Wide', value: 0 }, { label: 'Stacked Left', value: 1 }, { label: 'Stacked Right', value: 2 }],
                 s.infoLayout) + '</div>';

    // ----------------------------------------------------------------
    // INFO LINES: six wide lines (combos fit there) and eight stacked lines, then units.
    // ----------------------------------------------------------------
    var wideN = WIDE_LINES[platform] || 3;
    // Options this watch can't draw: aplite has too little memory for "Day & date · temp" (34), so main.c leaves
    // it out there. Chalk's one short line never fits either combo (34, 35); they would always fall back to their
    // first value, so the picker doesn't offer them. (Gabbro keeps them: both fit on its inner lines.)
    var skip = platform === 'aplite' ? [34] : platform === 'chalk' ? [34, 35] : [];
    var wideLabels = ['Above 1', 'Above 2', 'Above 3', 'Below 1', 'Below 2', 'Below 3'];
    var large = HAS_LARGE[platform] ? (s.wideLarge || 0) : 0;
    // Main plus extra (kit 10): each wide line also has "+ if there's room", an extra that joins the main value
    // when the pair fits. Classic (aplite) is short of memory for it and keeps the combos instead.
    var hasExtra = platform !== 'aplite';
    var wideX = s.wideX || [0, 0, 0, 0, 0, 0];
    // Each layout's lines get a section of their own, Wide Lines and Stacked Lines, so the two read apart when both
    // show (Debug) and the page script (relevance()) can show only the chosen one. Sterling, 2026-12-24: "wide vs
    // stacked mode config get lost with each other".
    var wideLines = K.note(wideN < 3 ? 'Up to ' + wideN + ' above the time and ' + wideN + ' below on this watch.'
                          : 'Three lines above the time, three below.')
      + (hasExtra ? K.note('"+ if there\'s room" adds a second reading to a line, when both fit. When they don\'t, the line shows its main value alone.') : '')
      + (HAS_LARGE[platform] ? K.note('Large shows one short line on that side, in bigger text, with no extra. Combos, and anything too wide for it, are left out.') : '');
    for (var i = 0; i < 6; i++) {
      // Large watches get a Small/Large switch at the head of each side. With Large picked, the side draws only its
      // first line, so its other rows hide (the page script's relevance(); they keep their values).
      if (HAS_LARGE[platform] && i % 3 === 0) {
        var side = i < 3 ? 0 : 1;
        wideLines += K.field(side ? 'Below size' : 'Above size',
                         K.radios('lg' + side, [{ label: 'Small', value: 0 }, { label: 'Large', value: 1 }], (large >> side) & 1));
      }
      wideLines += '<div id="wrow' + i + '">'
        + K.field(wideLabels[i], K.infoSelect('w' + i, s.wide[i], { platform: platform, combos: true, skip: skip, split: hasExtra }), (i % 3) >= wideN)
        + (hasExtra && (i % 3) < wideN
            ? '<div id="xrow' + i + '">' + K.field('+ if there\'s room', K.extraSelect('x' + i, s.wide[i], wideX[i], platform)) + '</div>' : '')
        + '</div>';
    }
    var stackN = ROUND_STACK_LINES[platform];
    var stackLines = K.note('Shared by Stacked Left and Stacked Right.'
               + (stackN && stackN < 8 ? ' This watch shows up to ' + stackN + '; a line with no data makes room for the next.' : ''));
    for (var j = 0; j < 8; j++) {
      stackLines += K.field('Line ' + (j + 1), K.infoSelect('s' + j, s.stack[j], { platform: platform, combos: false, skip: skip }));
    }
    // Units apply to both layouts.
    var units = K.caption('Temperature')
      + K.radios('tu', [{ label: '°F', value: 0 }, { label: '°C', value: 1 }], s.tempUnit)
      + (K.hasHealth(platform)
          ? K.caption('Distance') + K.radios('du', [{ label: 'Miles', value: 0 }, { label: 'Kilometers', value: 1 }], s.distUnit)
          : '');

    // ----------------------------------------------------------------
    // COLORS (color watches). Two modes, and only the chosen one's options show (Sterling, 2026-12-11: hide whole
    // menus until they are picked). Names are Sterling's (2026-12-11: "Dynamic (Pace)" and "Standard"):
    //   Dynamic (Pace), the default: the background follows your step pace, in one of four palettes; the digits and
    //     lines take white or black to read on it. A short note says what drives the color.
    //   Standard: a fixed scheme. The Presets and Colors sections appear, laid out like Radium's and Bar Graph's:
    //     Time, Shadow and Info Lines, each with its parts, then Background. A row with a swatch and parts sets all
    //     its parts at once (CASCADE in the page script).
    // Color mode values (index.js, main.c): 2 pace dark, 3 pace medium (default), 5 pace vivid, 4 pace light,
    // 1 standard ("theme" and "static" in older notes); 0 is an old alias for medium and is not offered. The page shows them as
    // two choices, Dynamic (Pace) or Standard (cs), and the palette (cm) under Dynamic. On black & white watches,
    // Display offers the two themes instead.
    // ----------------------------------------------------------------
    var colors = {};
    COLOR_KEYS.forEach(function(k) {
      var m = /^colL(\d+)$/.exec(k);
      colors[k] = K.indexToHex(m ? s.colLines[+m[1]] : s[k]);
    });
    var isStandard = s.colorMode === 1;
    var colorMode = K.caption('Mode')
      + K.radios('cs', [{ label: 'Dynamic (Pace)', value: 0 }, { label: 'Standard', value: 1 }], isStandard ? 1 : 0)
      + '<div id="pace-opts">' + K.caption('Palette')
      // Listed darkest to lightest; Vivid's value is 5 because it was added after Light.
      + K.radios('cm', [{ label: 'Dark', value: 2 }, { label: 'Medium', value: 3 },
                        { label: 'Vivid', value: 5 }, { label: 'Light', value: 4 }], isStandard ? 3 : s.colorMode)
      // Sterling (2026-12-11): say that the background changes with current steps against typical steps by now.
      + K.note('The background color changes with your steps so far today, compared with your typical steps '
             + 'by this time of day. Dark and Medium use white digits, Vivid and Light use black.') + '</div>'
      + '<div id="theme-note">' + K.note('Fixed colors: pick a preset below, then change any part. Info Lines sets every line at once, '
             + 'or open it to color each line.') + '</div>';
    // The info line rows follow the Info Lines section: the wide lines this watch draws (Above and Below, up to
    // WIDE_LINES each), then the stacked lines (all eight; round watches show fewer, see the Info Lines note).
    // Lines past the watch's limit keep their colors but get no row. They sit straight under Info Lines, as
    // Radium's do (Sterling, 2026-12-11: "info lines should be a heading that can be colored, with each below"):
    // Info Lines sets them all, and relevance() shows only the rows of the layout in use (both in Debug).
    var wideRows = [], stackRows = [];
    for (var w = 0; w < 6; w++) {
      if ((w % 3) < wideN) wideRows.push({ label: (w < 3 ? 'Above ' : 'Below ') + (w % 3 + 1), key: 'colL' + w });
    }
    for (var st = 0; st < 8; st++) stackRows.push({ label: 'Line ' + (st + 1), key: 'colL' + (6 + st) });
    var colorTree = K.tree([
      { id: 'time', label: 'Time', key: 'TimeAll', kids: [
        { label: 'Hours', key: 'colDigH' }, { label: 'Colon', key: 'colColon' }, { label: 'Minutes', key: 'colDigM' }] },
      { id: 'shadow', label: 'Shadow', key: 'ShadowAll', kids: [
        { label: 'Hours', key: 'colShadow' }, { label: 'Colon', key: 'colShColon' }, { label: 'Minutes', key: 'colShM' }] },
      { id: 'lines', label: 'Info Lines', key: 'LinesAll', kids: wideRows.concat(stackRows) },
      { label: 'Background', key: 'colBg' }
    ]);
    var presetRows = K.THEME_ROWS.map(function(label, r) {
      return { label: label, presets: PRESETS.slice(r * 8, r * 8 + 8).map(function(p) {
        return { label: p.label, bg: p.colBg, edge: p.colDigM, text: p.colL0,
                 pip: p.colDigH === p.colDigM ? p.colDigH : 'linear-gradient(90deg,' + p.colDigH + ' 50%,' + p.colDigM + ' 50%)' };
      }) };
    });
    var look = color
      ? K.section('Color Mode', colorMode)
        + K.section('Presets', K.presetGrid(presetRows), 'presets-sect')
        + K.section('Colors', colorTree, 'colors-sect')
      : K.section('Display',
          K.caption('Theme')
          + K.radios('inv', [{ label: 'White on black', value: 0 }, { label: 'Black on white', value: 1 }], s.invert));

    // The live preview (preview.js): the face drawn by its own code, at the top of the page. Only watches with a
    // preview build get one; the rest of the page is the same either way.
    var pv = Preview.previewParts(platform);

    var body = K.header('TallBoy')
      + (pv ? pv.html : '')
      + K.section('Info Display', infoDisplay)
      + K.section('Wide Lines', wideLines, 'wide-lines')
      + K.section('Stacked Lines', stackLines, 'stack-lines')
      + K.section('Units', units, 'units-sect')
      + look
      // Time sits low in the menu (Sterling, 2026-12-22: "let's move it lower in the menu"): it holds
      // only the leading zero switch, which most people set once. 12-hour watches only
      // (Sterling, 2026-12-11: "Hide it" on 24-hour watches).
      + (clock24h === true ? '' : K.section('Time', time))
      + K.section('Alerts', alerts);

    // Page script. Values the page doesn't show (theme colors on a black & white watch, invert on a color one)
    // are sent back as they were saved.
    var script = 'var SAVED=' + JSON.stringify({ invert: s.invert, colorMode: s.colorMode, distUnit: s.distUnit,
                                             wideLarge: s.wideLarge || 0, wideX: wideX,
                                             leadingZero: s.leadingZero !== undefined ? s.leadingZero : 1 }) + ';'
      + 'COLORS=' + JSON.stringify(colors) + ';'
      + 'var LINES=' + JSON.stringify(LINE_KEYS) + ';'
      // The "set all" rows and what each sets. Info Lines sets all fourteen, so a line a layout isn't using
      // still matches when that layout is picked later.
      + 'CASCADE={TimeAll:["colDigH","colColon","colDigM"],ShadowAll:["colShadow","colShColon","colShM"],'
      +   'LinesAll:LINES};'
      + 'var WIDE_ROWS=' + wideRows.length + ';'   // the first rows under Info Lines are the wide ones
      // the wide slot (0-5) each of those rows colors, so a Large side can hide the rows of the lines it doesn't draw
      + 'var WIDE_KEYS=' + JSON.stringify(wideRows.map(function (w) { return parseInt(w.key.slice(4), 10); })) + ';'
      + 'LABELS={TimeAll:"Time",ShadowAll:"Shadow",LinesAll:"Info lines",'
      +   'colDigH:"Hour digits",colColon:"Colon",colDigM:"Minute digits",colShadow:"Hour shadow",'
      +   'colShColon:"Colon shadow",colShM:"Minute shadow",colBg:"Background"};'
      // The "set all" swatches show the colors they hold, split in two: hours and minutes, and for Info Lines the
      // first and last line of the layout in use (wide when the info is off or in Debug).
      + 'function onColors(){var c=COLORS;K.split("TimeAll",c.colDigH,c.colDigM);K.split("ShadowAll",c.colShadow,c.colShM);'
      +   'var m=rad("im"),stk=m!==0&&m!==1&&rad("il")!==0;'
      +   'K.split("LinesAll",stk?c.colL6:c.colL0,stk?c.colL13:c.colL5);}'
      // A preset sets every theme color.
      + 'var PRESETS=' + JSON.stringify(PRESETS) + ';'
      + 'function applyPreset(i){for(var k in COLORS)COLORS[k]=PRESETS[i][k];K.paintAll();}'
      // '#rrggbb' to the watch's 6-bit color.
      + 'function idx(h){var n=K.int(h);return (Math.round((n>>16&255)/85)<<4)|(Math.round((n>>8&255)/85)<<2)|Math.round((n&255)/85);}'
      + 'function has(n){return !!document.querySelector(\'input[name="\'+n+\'"]\');}'
      // collect() reads the page into the object the watch gets; Save sends it, and the live preview draws it.
      + 'function collect(){var wide=[],wideX=[],stack=[],i;'
      +   'for(i=0;i<6;i++){wide.push(sel("w"+i));wideX.push(document.getElementById("x"+i)?sel("x"+i):SAVED.wideX[i]);}'
      +   'for(i=0;i<8;i++)stack.push(sel("s"+i));'
      +   'var o={v:3,infoMode:rad("im"),infoLayout:rad("il"),wide:wide,wideX:wideX,stack:stack,tempUnit:rad("tu"),'
      +   'distUnit:has("du")?rad("du"):SAVED.distUnit,wideLarge:has("lg0")?(rad("lg0")|rad("lg1")<<1):SAVED.wideLarge,leadingZero:document.getElementById("lz")?tog("lz"):SAVED.leadingZero,btBuzz:tog("bb"),invert:has("inv")?rad("inv"):SAVED.invert,'
      +   'colorMode:has("cs")?(rad("cs")===1?1:rad("cm")):SAVED.colorMode,colLines:[]};'
      +   'for(var k in COLORS){if(LINES.indexOf(k)<0)o[k]=idx(COLORS[k]);}'
      +   'for(i=0;i<LINES.length;i++)o.colLines.push(idx(COLORS[LINES[i]]));'
      +   'return o;}'
      + 'function save(){K.close(collect());}'
      // Hide what the current choices make irrelevant (Sterling, 2026-12-09: "options that are not relevant ... should
      // be hidden"): with the info Off, the layout and every line; otherwise only the chosen layout's lines, except in
      // Debug, which steps through every layout. The same goes for the line colors. Dynamic shows its palettes; Standard
      // shows the Presets and Colors sections (Sterling, 2026-12-11). Hidden controls keep their values and are saved.
      + 'function vis(id,on){var e=document.getElementById(id);if(e)e.style.display=on?"":"none";}'
      // The combo field IDs (settings_kit's INFO_OPTIONS with combo: 1).
      + 'var COMBOS=' + JSON.stringify(K.INFO_OPTIONS.filter(function (o) { return o.combo; })
                                                     .map(function (o) { return o.v; })) + ';'
      // A Large side's picker leaves the combos out, as the rest of the page leaves out what this watch can't show
      // (Sterling, 2026-12-24: "just hide unavailable options for large"), and drops a group heading left empty.
      // A combo already chosen stays, marked "(too wide here)" as the kit marks it elsewhere. Back on Small, the
      // full list returns (FULL keeps each picker's options as built).
      + 'var FULL={};'
      + 'function noCombos(id,off){var e=document.getElementById(id);if(!e)return;'
      +   'var cur=e.value;if(!(id in FULL))FULL[id]=e.innerHTML;e.innerHTML=FULL[id];'
      +   'if(off){for(var i=e.options.length-1;i>=0;i--){var o=e.options[i];'
      +     'if(COMBOS.indexOf(parseInt(o.value,10))<0)continue;'
      +     'if(o.value===cur)o.text+=" (too wide here)";else e.remove(i);}'
      +   'for(var j=e.options.length-1;j>=0;j--){var h=e.options[j],nx=e.options[j+1];'
      +     'if(h.disabled&&(!nx||nx.disabled))e.remove(j);}}'
      +   'e.value=cur;}'
      // Main plus extra: the extras each main value offers on this watch (kit's extrasFor), as [value, name] pairs.
      // Picking a new main value refills its line's extra picker, keeping the extra if the new main offers it too.
      + 'var EXTRAS=' + JSON.stringify((function () {
          var map = {};
          K.INFO_OPTIONS.forEach(function (o) {
            var x = K.extrasFor(o.v, platform).map(function (e) { return [e.v, e.n]; });
            if (x.length) map[o.v] = x;
          });
          return map;
        })()) + ';'
      + 'function fillExtra(i){var x=document.getElementById("x"+i);if(!x)return;var cur=x.value,list=EXTRAS[sel("w"+i)]||[];'
      +   'x.options.length=0;x.add(new Option("Nothing","0"));'
      +   'for(var k=0;k<list.length;k++)x.add(new Option(list[k][1],String(list[k][0])));'
      +   'x.value=cur;if(x.value!==cur)x.value="0";}'
      + 'function relevance(){var m=rad("im"),l=rad("il"),on=m!==1,all=m===0,wide=all||l===0,stk=all||l!==0;'
      +   'vis("layout-pick",on);vis("units-sect",on);vis("wide-lines",on&&wide);vis("stack-lines",on&&stk);'
      +   'vis("fd-lines",on);vis("kd-lines",on);'
      // A Large side draws only its first line, so its second and third rows (and their colors) hide.
      +   'var lgA=has("lg0")&&rad("lg0")===1,lgB=has("lg1")&&rad("lg1")===1;'
      +   'vis("wrow1",!lgA);vis("wrow2",!lgA);vis("wrow4",!lgB);vis("wrow5",!lgB);'
      // An extra row shows when its main value offers extras and its side is Small (a large line takes no extra).
      +   'for(var xi=0;xi<6;xi++)vis("xrow"+xi,!!EXTRAS[sel("w"+xi)]&&!(xi<3?lgA:lgB));'
      // and a Large side's picker leaves the combos out (the watch leaves them off a large line).
      +   'noCombos("w0",lgA);noCombos("w3",lgB);'
      +   'var kl=document.getElementById("kd-lines");'   // no color tree on black & white watches
      +   'if(kl){for(var r=0;r<kl.children.length;r++){var big=r<WIDE_ROWS&&WIDE_KEYS[r]%3>0&&(WIDE_KEYS[r]<3?lgA:lgB);'
      +   'kl.children[r].style.display=(r<WIDE_ROWS?wide&&!big:stk)?"":"none";}'
      +   'onColors();}'
      +   'if(has("cs")){var th=rad("cs")===1;vis("pace-opts",!th);vis("theme-note",th);vis("presets-sect",th);vis("colors-sect",th);}}'
      + 'for(var wi=0;wi<6;wi++)(function(i){var w=document.getElementById("w"+i);if(w)w.addEventListener("change",function(){fillExtra(i);relevance();});})(wi);'
      + 'Array.prototype.forEach.call(document.querySelectorAll(\'input[name="im"],input[name="il"],input[name="cs"],input[name="lg0"],input[name="lg1"]\'),'
      +   'function(e){e.addEventListener("change",relevance);});'
      + 'relevance();K.paintAll();'
      + (pv ? pv.script : '');

    return K.dataUrl(K.page({
      title: 'TallBoy',
      // TallBoy's theme: a tall, tight name like its digits, in the teal it has always used. The line under the name
      // evokes the pace colors (Sterling, 2027-01-01: "mostly green with yellow and blue on the sides"): on-pace green
      // with the Medium palette's neighbors at the ends, yellow just behind, blue just ahead. Plain teal on
      // black-and-white watches, which have no pace colors.
      theme: { accent: '#44aa99', ink: '#000000',
               css: 'h1{font-size:32px;font-weight:800;letter-spacing:-1px;line-height:1;margin-bottom:6px;'
                  + 'transform:scaleY(1.3);transform-origin:0 100%}'
                  + (color ? '.rule{background:linear-gradient(90deg,#aaaa00,#00aa00 15%,#00aa00 85%,#0055ff)}' : '')
                  + (pv ? pv.css : '') },
      body: body,
      script: script,
      colors: color
    }));
  }
};
