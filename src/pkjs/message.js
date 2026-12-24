// ============================================================
// Settings to watch message (2026-12-24)
//
// settingsMessage(s) turns the saved settings object into the AppMessage dictionary the watch reads (inbox in
// src/main.c). index.js sends it; the settings page's live preview (preview.js) runs the same function, copied into
// the page as source, so the preview gets exactly what the watch would. Both functions must stay self-contained
// (no outside variables), because the preview copies them as text.
// ============================================================

// The watch message for settings object s.
function settingsMessage(s) {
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
  var i;
  for (i = 0; i < 6; i++) msg['CfgWide' + (i + 1)] = s.wide[i];
  // The six extras as one byte array (main plus extra); Classic's watch code ignores it.
  msg.CfgWideExtra = s.wideX || [0, 0, 0, 0, 0, 0];
  for (i = 0; i < 8; i++) msg['CfgStack' + (i + 1)] = s.stack[i];
  return msg;
}

// What the preview shows: the info lines whenever they are on at all (Shake and 1 min show them only after a
// shake, which a preview can't do), and the wide layout for Debug, which steps through every layout.
function previewMessage(m) {
  var out = {}, k;
  for (k in m) out[k] = m[k];
  if (m.CfgInfoMode !== 1) out.CfgInfoMode = 2;          // 1 Off stays off; anything else shows On
  if (m.CfgInfoMode === 0) out.CfgInfoLayout = 0;        // Debug: Wide
  return out;
}

module.exports = { settingsMessage: settingsMessage, previewMessage: previewMessage };
