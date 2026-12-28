# TallBoy — timeline

The dated history of TallBoy, an original 2026 design by Sterling Ely: his own digits, drawn to a unit grid, built with Claude. It is not a rebuild of an older face, so there is no predecessor to credit. Its round layouts are a sibling of Sterling's Monogram face (see the README). Dates come from this repository's commits and changelog. The README and PROJECT_CONTEXT carry the main milestones; [docs/history.md](history.md) tells the design story in full, with the approaches that were tried and dropped.

| Date | What happened |
|---|---|
| 8–10 April 2026 | **Design.** Sterling's brief: a face built from his own custom digits whose curves stay fixed while the straight spans grow and shrink, so the time can resize around info lines. He sets the unit grid (8 px a unit on the Pebble Time 2) and draws six digit heights in Photoshop. Repository created April 8. |
| 17–24 April 2026 | Raster digits (v0.1–v1.4): his drawings as images, the squish on every minute, wide and stacked layouts, info lines. Pebble's 128-resource limit forces a revert on April 19. |
| 24 April – 15 May 2026 | Vector digits (v1.5–v3.24): the digits redrawn in code and corrected over a dozen screenshot rounds against his drawings. |
| 4 May 2026 | The step pace background color first appears (v3.12). |
| 15 May – 24 June 2026 | v3.25–v3.61: raster removed, digits sized in pixels to fill the height, eased animation, the custom settings page, weather and sun times, the digit shadow, the split into stacked, "hide, don't mislead" for missing data, and round support (June 24). |
| 10–11 August 2026 | v3.62–v3.63: three pace palettes, a colon color, air quality. |
| 24 October 2026 | Decided: TallBoy on round covers most of what Monogram set out to do, so Monogram is deferred. |
| 2–4 December 2026 | Builds on all seven platforms; info lines fit their space (v3.71); a settings page laid out like Radium 2's (v3.72); the 32 shared presets (v3.74). |
| 5 December 2026 | TallBoy gets its own app ID. |
| 6–13 December 2026 | Review fixes; "8:04" or "08:04"; the launch animation; the minute change about 1 s; Shake the default info mode; the Bluetooth buzz; eight stacked lines on rect and wide on round as defaults; a pass to wake the watch only once a minute. |
| 17 December 2026 | On round, each side of the info lines pushes its own digit edge. |
| 21 December 2026 | Build 1: first build installed on a watch straight from the phone. |
| 22 December 2026 | Builds 2–9: settings kit 8, digits the color of the colon, a quieter colon on two-tone presets, faster moves (0.6 s layouts, 0.5 s minute change). |
| 23–25 December 2026 | Builds 10–19 (previews): large wide info lines, round digits growing into the room the lines leave, main plus extra on wide lines, and a live preview of the face at the top of the settings page for all seven watches. |
| not yet | First store release (planned as v1.0). |

Build-by-build detail is in [PROJECT_CONTEXT.md](../PROJECT_CONTEXT.md) (build table) and [CHANGELOG.md](../CHANGELOG.md).
