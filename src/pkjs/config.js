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
// its two info line layouts, its pace-colored background, its custom colors and presets, and its theme.
// On Save the page returns the settings object (the same shape as DEFAULT_SETTINGS in index.js), which index.js
// stores and sends to the watch as the Cfg* message keys. Info line values must match SlotType in src/main.c,
// and the mode and layout values must match InfoMode and InfoLayout there.
// ============================================================
var K = require('./settings_kit');

// Most wide lines each watch draws above the digits, and the most below (WIDE_LINES in src/main.c; Sterling,
// 2026-12-10): emery 3, chalk 1, every other watch 2. The rows past the limit are hidden on the page but keep their
// values. A platform the page doesn't know gets all three.
var WIDE_LINES = { aplite: 2, basalt: 2, diorite: 2, flint: 2, chalk: 1, gabbro: 2, emery: 3 };
// Most lines the stacked column draws on round watches (ROUND_STACK_LINES in src/main.c); rect watches draw all
// eight. The page still offers eight on round, because a line with no data (weather before the first fetch, say)
// gives its place to the next one down.
var ROUND_STACK_LINES = { chalk: 5, gabbro: 6 };

// The custom ("Static") colors. TallBoy stores each as a 6-bit GColor value (0 = black, 63 = white).
var CUSTOM_COLORS = [
  ['colBg',     'Background'],
  ['colDigH',   'Hour digits'],
  ['colDigM',   'Minute digits'],
  ['colColon',  'Colon'],
  ['colShadow', 'Shadow'],
  ['colInfo',   'Info & icons']
];

// ------------------------------------------------------------
// PRESETS for the Custom colors: the 32 shared themes in settings_kit.js (THEMES), mapped onto TallBoy's six
// colors. The digits are the time, so they take the theme's lit colors (hours and minutes may differ in hue, as on
// Radium); a lit color too close to the background (under 3:1) falls back to the time color, white or black.
// The colon takes the time color, the info lines the theme's inner info-line tint (or the outer one, or the time
// color, if that is under 3:1 on the background), and the shadow the hour's unlit shade, for a little depth.
// TallBoy's own Classic (white on black) takes the theme list's Classic slot.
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
var PRESETS = K.THEMES.map(function(t, i) {
  if (i === 3) return { label: 'Classic', colBg: '#000000', colDigH: '#ffffff', colDigM: '#ffffff', colColon: '#ffffff',
                        colShadow: '#000000', colInfo: '#ffffff' };
  return { label: t.label, colBg: t.bg, colDigH: readable(t.bg, t.lH, t.tt), colDigM: readable(t.bg, t.lM, t.tt),
           colColon: t.tt, colShadow: t.dH, colInfo: readable(t.bg, t.l2, t.l1, t.tt) };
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
    // digits recenter. Same control as Radium's page.
    // ----------------------------------------------------------------
    var time = K.caption('12-hour time')
      + K.radios('lz', [{ label: '08:04', value: 1 }, { label: '8:04', value: 0 }],
                 s.leadingZero !== undefined ? s.leadingZero : 1)
      + K.note('The clock follows your Pebble\'s 12/24-hour setting. 24-hour time always shows two digits.');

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
    // Each layout's lines sit in their own block, so the page script (relevance()) can show only the chosen one.
    var lines = '<div id="wide-lines">' + K.caption('Wide layout')
      + K.note(wideN < 3 ? 'Up to ' + wideN + ' above the time and ' + wideN + ' below on this watch.'
                          : 'Three lines above the time, three below.');
    for (var i = 0; i < 6; i++) {
      lines += K.field(wideLabels[i], K.infoSelect('w' + i, s.wide[i], { platform: platform, combos: true, skip: skip }), (i % 3) >= wideN);
    }
    lines += '</div>';
    var stackN = ROUND_STACK_LINES[platform];
    lines += '<div id="stack-lines">' + K.caption('Stacked layout')
      + K.note('Shared by Stacked Left and Stacked Right.'
               + (stackN ? ' This watch shows up to ' + stackN + '; a line with no data makes room for the next.' : ''));
    for (var j = 0; j < 8; j++) {
      lines += K.field('Line ' + (j + 1), K.infoSelect('s' + j, s.stack[j], { platform: platform, combos: false, skip: skip }));
    }
    lines += '</div>';
    lines += K.caption('Temperature')
      + K.radios('tu', [{ label: '°F', value: 0 }, { label: '°C', value: 1 }], s.tempUnit)
      + (K.hasHealth(platform)
          ? K.caption('Distance') + K.radios('du', [{ label: 'Miles', value: 0 }, { label: 'Kilometers', value: 1 }], s.distUnit)
          : '');

    // ----------------------------------------------------------------
    // COLORS (color watches): the background follows your step pace, or custom colors.
    // Color mode values: 2 pace dark, 3 pace medium (default), 5 pace vivid, 4 pace light, 1 custom ("static"); 0 is an old alias
    // for medium and is not offered. On black & white watches, Display offers the two themes instead.
    // ----------------------------------------------------------------
    var colors = {};
    for (var c = 0; c < CUSTOM_COLORS.length; c++) colors[CUSTOM_COLORS[c][0]] = K.indexToHex(s[CUSTOM_COLORS[c][0]]);
    var look = color
      ? K.section('Colors',
          K.caption('Background')
          // Listed darkest to lightest; Vivid's value is 5 because it was added after Light.
          + K.radios('cm', [{ label: 'Pace Dark', value: 2 }, { label: 'Pace Medium', value: 3 },
                            { label: 'Pace Vivid', value: 5 }, { label: 'Pace Light', value: 4 },
                            { label: 'Custom', value: 1 }], s.colorMode)
          + K.note('Pace colors the background by how your steps so far compare with a typical day. '
                 + 'Dark and Medium use white digits, Vivid and Light use black.')
          + '<div id="custom-colors">'
          + K.caption('Presets') + K.presetGrid(K.THEME_ROWS.map(function(label, r) {
              return { label: label, presets: PRESETS.slice(r * 8, r * 8 + 8).map(function(p) {
                return { label: p.label, bg: p.colBg, edge: p.colDigM, text: p.colInfo,
                         pip: 'linear-gradient(90deg,' + p.colDigH + ' 50%,' + p.colDigM + ' 50%)' };
              }) };
            }))
          + K.caption('Colors')
          + CUSTOM_COLORS.map(function(d) { return K.colorRow(d[1], d[0]); }).join('') + '</div>')
      : K.section('Display',
          K.caption('Theme')
          + K.radios('inv', [{ label: 'White on black', value: 0 }, { label: 'Black on white', value: 1 }], s.invert));

    var body = K.header('TallBoy')
      + (clock24h === true ? '' : K.section('Time', time))   // 12-hour only (Sterling, 2026-12-11: "Hide it")
      + K.section('Info Display', infoDisplay)
      + K.section('Info Lines', lines, 'info-lines')
      + look
      + K.section('Alerts', alerts);

    // Page script. Values the page doesn't show (custom colors on a black & white watch, invert on a color one)
    // are sent back as they were saved.
    var script = 'var SAVED=' + JSON.stringify({ invert: s.invert, colorMode: s.colorMode, distUnit: s.distUnit,
                                             leadingZero: s.leadingZero !== undefined ? s.leadingZero : 1 }) + ';'
      + 'COLORS=' + JSON.stringify(colors) + ';'
      + 'LABELS=' + JSON.stringify(CUSTOM_COLORS.reduce(function(m, d) { m[d[0]] = d[1]; return m; }, {})) + ';'
      // Custom colors show only with Custom picked.
      + 'function showCustom(){var e=document.getElementById("custom-colors");if(e)e.style.display=rad("cm")===1?"":"none";}'
      + 'Array.prototype.forEach.call(document.querySelectorAll(\'input[name="cm"]\'),function(r){r.onchange=showCustom;});'
      // A preset sets all six custom colors.
      + 'var PRESETS=' + JSON.stringify(PRESETS) + ';'
      + 'function applyPreset(i){for(var k in COLORS)COLORS[k]=PRESETS[i][k];K.paintAll();}'
      // '#rrggbb' to the watch's 6-bit color.
      + 'function idx(h){var n=K.int(h);return (Math.round((n>>16&255)/85)<<4)|(Math.round((n>>8&255)/85)<<2)|Math.round((n&255)/85);}'
      + 'function has(n){return !!document.querySelector(\'input[name="\'+n+\'"]\');}'
      + 'function save(){var wide=[],stack=[],i;'
      +   'for(i=0;i<6;i++)wide.push(sel("w"+i));for(i=0;i<8;i++)stack.push(sel("s"+i));'
      +   'var o={v:2,infoMode:rad("im"),infoLayout:rad("il"),wide:wide,stack:stack,tempUnit:rad("tu"),'
      +   'distUnit:has("du")?rad("du"):SAVED.distUnit,leadingZero:has("lz")?rad("lz"):SAVED.leadingZero,btBuzz:tog("bb"),invert:has("inv")?rad("inv"):SAVED.invert,'
      +   'colorMode:has("cm")?rad("cm"):SAVED.colorMode};'
      +   'for(var k in COLORS)o[k]=idx(COLORS[k]);'
      +   'K.close(o);}'
      // Hide what the current choices make irrelevant (Sterling, 2026-12-09: "options that are not relevant ... should
      // be hidden"): with the info Off, the layout and every line; otherwise only the chosen layout's lines, except in
      // Debug, which steps through every layout. Hidden controls keep their values and are still saved.
      + 'function vis(id,on){var e=document.getElementById(id);if(e)e.style.display=on?"":"none";}'
      + 'function relevance(){var m=rad("im"),l=rad("il"),on=m!==1,all=m===0;'
      +   'vis("layout-pick",on);vis("info-lines",on);vis("wide-lines",all||l===0);vis("stack-lines",all||l!==0);}'
      + 'Array.prototype.forEach.call(document.querySelectorAll(\'input[name="im"],input[name="il"]\'),'
      +   'function(e){e.addEventListener("change",relevance);});'
      + 'relevance();showCustom();K.paintAll();';

    return K.dataUrl(K.page({
      title: 'TallBoy',
      // TallBoy's theme: a tall, tight name like its digits, in the teal it has always used.
      theme: { accent: '#44aa99', ink: '#000000',
               css: 'h1{font-size:32px;font-weight:800;letter-spacing:-1px;line-height:1;margin-bottom:6px;'
                  + 'transform:scaleY(1.3);transform-origin:0 100%}' },
      body: body,
      script: script,
      colors: color
    }));
  }
};
