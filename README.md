# TallBoy

*Squishy time, colored by your movement.*

A Pebble watchface built around oversized vector-drawn digits that dynamically scale to fill the available screen height — squishing and expanding as an animation mechanic on every minute change.

**Design:** Sterling Ely  
**Implementation:** Sterling Ely + Claude  
**Primary device:** Pebble Time 2 (emery, 200×228, color)  
**Status:** Active development — internal v3.74, not yet formally released

---

> **Technical contributors and AI collaborators:** Read [`PROJECT_CONTEXT.md`](PROJECT_CONTEXT.md) before making any code changes. It contains the current version status, architecture reference, build rules, known traps, and TODO list.

---

## Current status

Internal version **v3.74** targets all 7 Pebble platforms. Animated digits, three display layouts, health and weather data, and pace-based background color are all working. Round platform support was added in v3.60–v3.61 with per-column digit heights that follow the circular bezel; in v3.64 the Pebble Round 2 (gabbro, 260×260) got its own geometry instead of sharing the original Time Round's (chalk, 180×180), and v3.65 / v3.66 tightened the digit-to-colon spacing on gabbro and chalk to match the Time 2 design. **v3.67 raised the round digit heights (measured against the bezel) and brought the wide and stacked left/right layouts to both round watches.** v3.68 widened the gabbro digit and colon spacing to 2 units and v3.69 made the gabbro stacked layouts follow it. **v3.70 relaxes the gabbro spacing from 2 units to 1.5 units** (the 2U spread looked good in full view but crunched the stacked digits; the digits get taller again, with outer columns 158 px and inner columns 224 px), **and changes how round watches handle Quick View: full-time mode pins the digit tops and shortens only the bottoms to fit above the panel, while wide and stacked info modes ignore Quick View entirely so nothing moves** (chalk uses the same code path; its spacing is unchanged). **v3.71 fits every info line to its space** (the longest version of its text that fits, never "…") and reorganizes the info options into groups. **v3.72 gives TallBoy a settings page laid out like Radium 2's and makes "1 min" the default: the time alone at rest, the info lines for a minute after a shake.** v3.73 lets wide digits shrink to clear three info lines above and three below on 144×168 screens. v3.74 brings the color rules shared with the other faces: pace colors in Radium 2's ring hues with digits that read on every step, and the 32 shared presets for custom colors. The v3.65–v3.74 changes still need device verification. A config page (PebbleKit JS) covers layouts, units, info slots and colors; v3.62 added three pace palettes (dark / medium / light) and a colon color, and v3.63 added air quality (AQI) from Open-Meteo, now confirmed working on device.

TallBoy is not on any store yet. [`STORE_LISTING.md`](STORE_LISTING.md) holds its store listing (while unpublished the file is the listing; once published, edits become update drafts).

See [PROJECT_CONTEXT.md](PROJECT_CONTEXT.md) for the full status, known bugs, and next work, and [docs/history.md](docs/history.md) for how the design got here (from Photoshop-drawn raster digits in April 2026 to the vector digits used now). Design and test images are in [docs/images/](docs/images/).

---

The settings page shows a live preview at the top: the face drawn by its own code (`src/main.c` built as WebAssembly, see [`tools/preview/README.md`](tools/preview/README.md)), redrawn as the settings change, with sample data.

## How it works

Everything lives in `src/main.c`. Digits are drawn entirely from geometric primitives (`fill_arc` + `graphics_fill_rect`) — no bitmaps, no system fonts for digit rendering.

Each digit occupies a **5×UNIT slot** and is drawn with arc caps (outer radius 2u, inner radius 1u) that remain invariant while vertical stems stretch with the digit height `h`. At minimum height (`H_MIN = 11u`), the arcs just touch and bars disappear entirely.

Digits 1, 2, and 7 use diagonal strokes via `gpath_create` — these allocate and free on every draw frame with null checks in place.

---

## Layouts

Three display modes. By default ("Shake", since 2026-12-10; "1 min" from v3.72) the face opens on the full time and a shake toggles the info layout (Stacked Left with eight lines on rect watches, Wide on round watches, since 2026-12-11); the settings page also offers info always on or off, 1 min (a shake shows the info for a minute), and Debug (each shake steps through every layout):

| Layout | Description |
|--------|-------------|
| Full | Full-screen time; anticipate → squish → expand animation each minute |
| Wide | Up to 3 info slots above + 3 below time; digits fill remaining space; empty slots collapse. Either side can instead show one large line (not on the Classic or the Time Round) |
| Stacked L / R | Stacked hour/minute digits on one side, up to 8 info slots in a column on the other |

The face opens with a short launch: the digits grow past their size, dip and settle (0.6 s). Every move, the launch, the minute change, the layout changes and the split into stacked, takes a set time measured by the clock, so it looks the same on every Pebble however far the digits travel.

For 12-hour time the settings page offers "08:04" (the default) or "8:04"; the choice is hidden when the watch is set to 24-hour.

When the phone disconnects the watch double-buzzes (Alerts > "Buzz on Bluetooth loss", on by default; never during Quiet Time). A Bluetooth info line, if chosen, shows "no bt".

All three layouts work on every platform. On the round watches (chalk, gabbro) the digit columns follow the circular bezel — outer columns shorter, inner columns taller, no clipping — and the info layouts adapt to the circle:

- **Wide:** lines are inset to fit the bezel (Pebble Round 2: 2 lines above and 2 below; Pebble Time Round: 1 and 1), and each shows the longest version of its text that fits.
- **Stacked:** the top digits' tops and the bottom digits' bottoms stretch to the same bounds as the full view, and the other ends meet at the middle; the info column is clamped to the bezel.
- **Quick View (round):** in full-time mode the digit tops stay put and only the bottoms are shortened to clear the panel; in wide mode the panel covers the bottom info lines first and the digits shorten only once it reaches them. In stacked mode the layout stays put and the panel covers part of the minutes; this is on purpose, so the info column stays always on. (Rect watches fit the whole face to the unobstructed area.)

Chalk and gabbro have separate geometry because their screens differ (180×180 vs 260×260).

---

## Info slots

Info lines display health, weather, solar, and device status data. **Data caching philosophy: hide > mislead** — if data is unavailable or stale, the slot disappears entirely rather than showing zeros or stale values.

Every option has several lengths of text, and each line shows the longest that fits its space (for example "Wednesday, September 30", "Wednesday, Sep 30", "WED SEP 30" or "WED 30"; short dates are all caps with a two-digit day, like Radium's), so nothing is cut off with "…". The settings page groups the options (Time & date, Activity, Body, Weather & air, Sun & light, Combos, Device) and leaves out the ones a watch can't show. On wide lines, each line can also take an extra, a second related reading that joins it when both fit ("6,234 steps · 115%") and drops when they don't. A few combos that shrink as a whole (sunrise · sunset, active · resting calories, temperature · UV · AQI) remain single options; on Pebble Classic, which is short of memory, the combos stay instead of extras. See [`docs/info-line-overflow-plan.md`](docs/info-line-overflow-plan.md) for every option and its lengths, and [`PROJECT_CONTEXT.md`](PROJECT_CONTEXT.md) for the slot IDs.

Heart rate is available on supported models only (Pebble Time 2 and the Pebble 2 HR).

---

## Step pace background color

On color platforms with health data, the background color reflects today's step pace compared to a typical day (same day-of-week average from the last 4 weeks via Pebble Health API):

| Pace vs typical | Color |
|---|---|
| No data / 0% | Black |
| ≤ 30% | Red |
| ≤ 60% | Orange |
| ≤ 90% | Yellow |
| ≤ 200% | Green |
| ≤ 400% | Blue |
| ≤ 700% | Violet |
| ≤ 1000% | Magenta |
| Above 1000% | Black again (the spectrum ends where the day started) |

Pace waits for something real to compare: until today's steps or typical-by-now reaches 300, the background stays black and the pace line hides, so a few steps after midnight don't flash wild colors. Until typical-by-now itself reaches 300, 300 stands in for it, so an early walk shows a sensible color (often blue) straight away.

(The table shows the medium palette, the default; dark, vivid and light palettes use the same thresholds and hues, deeper, bolder or paler (vivid and light take black digits). Since v3.74 the hues match Radium 2's pace ring.) This is the Dynamic (Pace) color mode. Or pick Standard for fixed colors: start from any of the 32 presets the faces share, then set the time, shadow (hours, colon, minutes), the info lines (all at once or each line) and the background, in the same tree as Radium 2 and Bar Graph.

---

## Weather, solar and air-quality data

Fetched by PebbleKit JS (`src/pkjs/index.js`) on watch connect and every 30 minutes, using the [Open-Meteo API](https://open-meteo.com/) (no API key required). Air-quality data is CAMS ENSEMBLE data via Open-Meteo.

Weather, UV and AQI data ages out after 3 hours without a phone update. Sunrise and sunset times never age out.

---

## Permissions

The Pebble phone app asks for these when the face is installed. It has no place for a note on each, so this is what they are for:

- **Health:** steps, distance, calories, heart rate and sleep for the info lines and the pace colors. Read on the watch.
- **Location:** weather, UV, air quality, sunrise and sunset. Only a position rounded to two decimals (about 1 km) is sent to Open-Meteo, about every 30 minutes, and not at all with Info set to Off.
- **Internet:** Open-Meteo only (`api.open-meteo.com` and `air-quality-api.open-meteo.com`), declared that narrowly in the manifest. No account, ads or tracking.

---

## Target platforms

All 7 Pebble platforms: aplite, basalt, chalk, diorite, emery, flint, gabbro.

---

## Build

**CloudPebble:** import `SterlingEly/TallBoy` (branch: `main`) into [CloudPebble](https://cloudpebble.net) and build.

**Local SDK:** install the Pebble SDK and run `pebble build` from the repository root. `main` builds on all seven platforms with the current SDK (verified 2026-12-03 on SDK 4.47.3 built from PebbleOS source, and on SDK 4.3 for the five older platforms). The face declares the `Health`, `Location` and `Internet` (Open-Meteo only) permissions that current SDKs and the new Pebble phone app require. `node --test tests/weather.test.cjs` checks the phone-side weather mapping without a phone.

**Emulator screenshots with fake data:** `python3 tools/qa/tallboy_qa.py OUT_DIR` builds a set of fake-data scenarios (health, weather, long dates, each layout and palette) and screenshots them in the emulator on every platform, with contact sheets. The fake data only exists in those QA builds; normal and CloudPebble builds are unaffected.

See [`PROJECT_CONTEXT.md`](PROJECT_CONTEXT.md) for the build details, CloudPebble rules and known traps.

---

## History

TallBoy is an original 2026 design by Sterling Ely: his own digits, drawn to a unit grid, built with Claude. It has no predecessor face. Its round layouts are a sibling of Sterling's [Monogram](https://github.com/SterlingEly/Monogram), which is deferred.

- **April 2026 — design:** Sterling's brief and digit drawings (April 8–10); raster digits from his drawings (April 17–24); then vector digits drawn in code (from April 24).
- **May–June 2026:** the step pace background color, digits sized to fill the height, the custom settings page, weather, the split into stacked, and round support (June 24).
- **August 2026:** pace palettes, a colon color, air quality.
- **December 2026:** builds on all seven platforms, info lines that fit their space, the shared presets, its own app ID, the launch animation, installs from the phone, large wide lines, main plus extra, and a live preview on the settings page.
- **Not yet:** the first store release (planned as v1.0).

The dated timeline is in [docs/timeline.md](docs/timeline.md), and the design story, with the approaches that were tried and dropped, in [docs/history.md](docs/history.md).

## Related projects

| Repository | Description |
|---|---|
| [Radium2](https://github.com/SterlingEly/Radium2) | Radial time display watchface — the most mature released project in the portfolio |
| [BarGraph2](https://github.com/SterlingEly/BarGraph2) | Time as vertical bar graphs — rebuild of the original 2013 concept |
| [Monogram](https://github.com/SterlingEly/Monogram) | Custom monogram-style digit watchface — **deferred** (2026-10-24); TallBoy on round covers about 90% of its intent, and any revival would branch off TallBoy |
| [PixelSampler](https://github.com/SterlingEly/PixelSampler) | Developer reference tool for Pebble fonts, colors, and hardware |

## License

Copyright © 2026 Sterling Ely.

- **Code** (the C and JavaScript source and the build files) is licensed under the GNU General Public License, version 3 or (at your option) any later version. The full text is in [`LICENSE`](LICENSE).
- **Images and written material** (the digit images in `resources/images/`, icons, screenshots and the Markdown documents) are licensed under [Creative Commons Attribution-ShareAlike 4.0 International](https://creativecommons.org/licenses/by-sa/4.0/) (CC BY-SA 4.0).

Both licenses let anyone share and adapt the work, as long as they credit the author and release their version under the same terms.
