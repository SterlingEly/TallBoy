// ============================================================
// TallBoy -- settings page (built on the phone, shown as a data: URL)
//
// buildUrl(s, platform) returns the whole page (HTML, CSS and script) as a data: URL.
//   s: the current settings, as loadSettings() in index.js returns them (always complete).
//   platform: the SDK platform name ('basalt', 'diorite', ...), or '' when unknown.
// The layout, controls, color picker and info line options come from settings_kit.js, which Radium 2, Bar Graph 2
// and Monogram share, so the faces' settings pages look and work alike. This file holds what is TallBoy's own:
// its two info line layouts, its pace-colored background and its theme.
// On Save the page returns the settings object (the same shape as DEFAULT_SETTINGS in index.js), which index.js
// stores and sends to the watch as the Cfg* message keys. Info line values must match SlotType in src/main.c,
// and the mode and layout values must match InfoMode and InfoLayout there.
// ============================================================
var K = require('./settings_kit');

// Wide lines drawn on round watches, above and below the digits (ROUND_WIDE_LINES in src/main.c). The rows the
// watch can't draw are hidden on the page but keep their values.
var ROUND_WIDE_LINES = { chalk: 1, gabbro: 2 };

// The custom ("Static") colors. TallBoy stores each as a 6-bit GColor value (0 = black, 63 = white).
var CUSTOM_COLORS = [
  ['colBg',     'Background'],
  ['colDigH',   'Hour digits'],
  ['colDigM',   'Minute digits'],
  ['colColon',  'Colon'],
  ['colShadow', 'Shadow'],
  ['colInfo',   'Info & icons']
];

module.exports = {
  buildUrl: function(s, platform) {
    var color = K.isColor(platform);

    // ----------------------------------------------------------------
    // INFO DISPLAY: when the info lines show, and where.
    // Mode values match InfoMode in main.c: 2 always on, 1 always off, 3 shake toggles, 4 shake shows them for
    // a minute ("1 min", the default from v3.72), 0 debug (each shake cycles the views). The order and names match
    // Radium's page; Debug is TallBoy's extra. Layout values match InfoLayout: 0 wide, 1 stacked left, 2 right.
    // ----------------------------------------------------------------
    var infoDisplay = K.caption('Show')
      + K.radios('im', [{ label: 'On', value: 2 }, { label: 'Off', value: 1 }, { label: 'Shake', value: 3 },
                        { label: '1 min', value: 4 }, { label: 'Debug', value: 0 }], s.infoMode)
      + K.note('1 min shows the time alone at rest and the info lines for a minute after a shake. Shake toggles them. '
             + 'Debug steps through every view, one per shake.')
      + K.caption('Layout')
      + K.radios('il', [{ label: 'Wide', value: 0 }, { label: 'Stacked Left', value: 1 }, { label: 'Stacked Right', value: 2 }],
                 s.infoLayout);

    // ----------------------------------------------------------------
    // INFO LINES: six wide lines (combos fit there) and eight stacked lines, then units.
    // ----------------------------------------------------------------
    var roundN = ROUND_WIDE_LINES[platform] || 3;
    var wideLabels = ['Above 1', 'Above 2', 'Above 3', 'Below 1', 'Below 2', 'Below 3'];
    var lines = K.caption('Wide layout')
      + K.note(roundN < 3 ? 'Up to ' + roundN + ' above the time and ' + roundN + ' below on this watch.'
                          : 'Three lines above the time, three below.');
    for (var i = 0; i < 6; i++) {
      lines += K.field(wideLabels[i], K.infoSelect('w' + i, s.wide[i], { platform: platform, combos: true }), (i % 3) >= roundN);
    }
    lines += K.caption('Stacked layout') + K.note('Shared by Stacked Left and Stacked Right.');
    for (var j = 0; j < 8; j++) {
      lines += K.field('Line ' + (j + 1), K.infoSelect('s' + j, s.stack[j], { platform: platform, combos: false }));
    }
    lines += K.caption('Temperature')
      + K.radios('tu', [{ label: '°F', value: 0 }, { label: '°C', value: 1 }], s.tempUnit)
      + (K.hasHealth(platform)
          ? K.caption('Distance') + K.radios('du', [{ label: 'Miles', value: 0 }, { label: 'Kilometers', value: 1 }], s.distUnit)
          : '')
      + K.note('The clock follows your Pebble\'s 12/24-hour setting.');

    // ----------------------------------------------------------------
    // COLORS (color watches): the background follows your step pace, or custom colors.
    // Color mode values: 2 pace dark, 3 pace medium (default), 4 pace light, 1 custom ("static"); 0 is an old alias
    // for medium and is not offered. On black & white watches, Display offers the two themes instead.
    // ----------------------------------------------------------------
    var colors = {};
    for (var c = 0; c < CUSTOM_COLORS.length; c++) colors[CUSTOM_COLORS[c][0]] = K.indexToHex(s[CUSTOM_COLORS[c][0]]);
    var look = color
      ? K.section('Colors',
          K.caption('Background')
          + K.radios('cm', [{ label: 'Pace Dark', value: 2 }, { label: 'Pace Medium', value: 3 },
                            { label: 'Pace Light', value: 4 }, { label: 'Custom', value: 1 }], s.colorMode)
          + K.note('Pace colors the background by how your steps so far compare with a typical day. '
                 + 'Dark and Medium use white digits, Light uses black.')
          + '<div id="custom-colors">' + CUSTOM_COLORS.map(function(d) { return K.colorRow(d[1], d[0]); }).join('') + '</div>')
      : K.section('Display',
          K.caption('Theme')
          + K.radios('inv', [{ label: 'White on black', value: 0 }, { label: 'Black on white', value: 1 }], s.invert));

    var body = K.header('TallBoy')
      + K.section('Info Display', infoDisplay)
      + K.section('Info Lines', lines)
      + look;

    // Page script. Values the page doesn't show (custom colors on a black & white watch, invert on a color one)
    // are sent back as they were saved.
    var script = 'var SAVED=' + JSON.stringify({ invert: s.invert, colorMode: s.colorMode, distUnit: s.distUnit }) + ';'
      + 'COLORS=' + JSON.stringify(colors) + ';'
      + 'LABELS=' + JSON.stringify(CUSTOM_COLORS.reduce(function(m, d) { m[d[0]] = d[1]; return m; }, {})) + ';'
      // Custom colors show only with Custom picked.
      + 'function showCustom(){var e=document.getElementById("custom-colors");if(e)e.style.display=rad("cm")===1?"":"none";}'
      + 'Array.prototype.forEach.call(document.querySelectorAll(\'input[name="cm"]\'),function(r){r.onchange=showCustom;});'
      // '#rrggbb' to the watch's 6-bit color.
      + 'function idx(h){var n=K.int(h);return (Math.round((n>>16&255)/85)<<4)|(Math.round((n>>8&255)/85)<<2)|Math.round((n&255)/85);}'
      + 'function has(n){return !!document.querySelector(\'input[name="\'+n+\'"]\');}'
      + 'function save(){var wide=[],stack=[],i;'
      +   'for(i=0;i<6;i++)wide.push(sel("w"+i));for(i=0;i<8;i++)stack.push(sel("s"+i));'
      +   'var o={v:2,infoMode:rad("im"),infoLayout:rad("il"),wide:wide,stack:stack,tempUnit:rad("tu"),'
      +   'distUnit:has("du")?rad("du"):SAVED.distUnit,invert:has("inv")?rad("inv"):SAVED.invert,'
      +   'colorMode:has("cm")?rad("cm"):SAVED.colorMode};'
      +   'for(var k in COLORS)o[k]=idx(COLORS[k]);'
      +   'K.close(o);}'
      + 'showCustom();K.paintAll();';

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
