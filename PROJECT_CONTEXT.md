# TallBoy — Project Context

> **START HERE.** Read this file completely before making any code changes.
> This is the authoritative technical continuity document for this repository.
> It is written for technical contributors and AI collaborators alike.

---

## Purpose

TallBoy is a Pebble watchface built around oversized vector-drawn digits that dynamically fill the available screen height. The digits squish and expand as an animation mechanic on every minute change.

**Design tenet:** *Watchfaces display data as atmosphere, not content. Artfully vague > precisely readable. Color = mood. Position = direction. The watch is the barometer; the phone is the app.*

The watchface supports all seven Pebble hardware platforms, three display layouts (on every platform, round included since v3.67), health and weather data integration, and a pace-based background color system. It is under active development as of autumn 2026.

**Provenance:** TallBoy is an original Sterling Ely design (unlike Radium 2 and Bar Graph 2, which are rebuilds of older faces). On round watches it delivers about 90% of what the Monogram concept was meant to be, which is why Monogram was deferred on 2026-10-24 (see Related Projects).

## Timeline

TallBoy is an original 2026 design by Sterling Ely with no predecessor face; its round layouts are a sibling of [Monogram](https://github.com/SterlingEly/Monogram) (deferred). Main milestones (the dated timeline is in `docs/timeline.md`, the design story in `docs/history.md`):

| When | What |
|---|---|
| 8–10 April 2026 | Sterling's brief, unit grid and digit drawings. |
| 17–24 April 2026 | Raster digits from his drawings. |
| 24 April – 15 May 2026 | Vector digits drawn in code. |
| 15 May – 24 June 2026 | Sizing to fill, pace color, settings page, weather, stacked split, round support. |
| 10–11 August 2026 | Pace palettes, colon color, air quality. |
| December 2026 | All seven platforms, fitted info lines, shared presets, own app ID (December 5), launch animation, phone installs, builds 1–19. |
| not yet | First store release (planned v1.0). |

## Design intent

TallBoy sits at the **easy-to-read** end of Sterling's watchfaces: the time is as large and plain as the screen allows, and the extra information is either ambient (the background color tracks today's step pace) or optional (info lines that the digits make room for). Sterling (2026-09-28): "tallboy makes the time super easy to read, while embedding steps into the background color... and then having optional info-dense display."

What has to stay true in any rebuild:

- **Digits are drawn from a unit grid, not a font.** Curves are fixed (outer radius 2U, inner 1U, stroke 1U); only the straight vertical spans stretch. Founding brief (Sterling, 2026-04): "curves top and bottom stay the same, vertical spans grow and shrink".
- **The time takes whatever height is left.** The reason for the design: "once we get that working, we should be able to add multiple info lines or other complications above/below the time and have the time resize to use the remaining space" (Sterling, 2026-04).
- **Squish is the animation.** Digits squish and spring back on each minute change and stretch or split between layouts. Animation should feel quick (Sterling found about 10 fps right for the early raster version). Every move is set by time and share of the way, never by pixels per frame, so the same move takes the same time on every watch (Sterling, 2026-12-11); the frames come from the clock (`AnimClock` in `main.c`).
- **Glyph rules from Sterling's drawings,** e.g. the 8 is two overlapping 4-unit circles with no crossbar (Sterling, 2026-04-25).
- **Data is atmosphere, and missing data is hidden rather than faked** ("hide > mislead", v3.59j).
- **Measure, don't scale** for per-platform geometry (round heights since v3.67).

Full early history (founding brief, raster era, vector rewrite, v0.1–v3.61) and the table of **rejected approaches** are in [`docs/history.md`](docs/history.md). Later rejected approaches are in the version sections below and under Known traps.

---

## Current Status

### Current state and next steps (2026-12-31)

- **Code:** internal v3.98 (build 23, 2027-01-01). `main` holds it: v3.84 onward was made on the side branch `claude/project-thread-30dkkr` and merged into `main` on 2026-12-31 on Sterling's word ("Yes, merge all three"). Since v3.83 that brought large wide info lines (picked per side; not on aplite or chalk), main plus extra on wide lines, the live settings preview on all seven watches, and a smaller package (the phone code's source map left out of the `.pbw`). Sterling has worn builds installed from his phone since 2026-12-21; the newest builds are emulator-checked on all seven platforms.
- **aplite heap:** 1,864 B free by the build report (2027-01-01, v3.95).
- **Next:** a housekeeping pass and another peer review round, then the store listing. The 2026-12-12 notes below are kept for the history.

### Current state and next steps (2026-12-12)

- **Code:** `main.c` is v3.74 (the shared color rules: pace hues from Radium's ring, readable digits on every step, 32 presets for custom colors, 2026-12-04) on v3.73 (wide digits fit between three lines above and below on 144×168, 2026-12-04) on v3.72 ("1 min" default info mode and the shared settings kit, 2026-12-04) on v3.71 (info lines fit to their space) on top of the 2026-12-03 build repair, QA hooks and Quick View fit. It builds on all 7 platforms with a local SDK; v3.65–v3.74 and every fix since have only been seen in the emulator, not on a watch.
- **Known issues:** the current list is under "Known issues (2026-12-12)" below. Everything the 2026-12-05/06 reviews found is fixed or settled except what that list names; fixes are emulator only (see `CHANGELOG.md`).
- **Code passes:** 2026-12-03 gave `index.js` and the weather test their comment headers. 2026-12-12 was the full `main.c` cleanup pass: lint with `-Wshadow -Wunused-macros` on all 7 platforms, one shared info line pool (TB-CD-15), and a short file header with a section map (the old version log is now `docs/history.md` section 7). See `CHANGELOG.md`. The truncation fix is described in [`docs/info-line-overflow-plan.md`](docs/info-line-overflow-plan.md) ("As built").
- **Next:** (1) the color schemes are unified across the faces and the pace palettes refined (v3.74); check them on a watch, emery first (Sterling's "purest" TallBoy); Radium 2 shares the info-line catalog and the settings kit; (2) device-test v3.65–v3.71 and the Quick View fit on chalk, gabbro and emery (including HR on emery and the v3.62 palettes and colon color); (3) ~~choose the default pace palette~~ settled 2026-12-09: Medium; (4) finish the store listing.
- **2026-12-07 design calls** (no version bump; `CHANGELOG.md` has the list): the pace floor after midnight, black above 1000%, 12/24h sun times, cached weather, the Bluetooth mark in the colon, heart rate only on HR watches, first-run lines. Emulator only. (2026-12-10: the Bluetooth mark moved from the colon to the bottom-right corner, shown when no bottom lines are drawn; aplite got its own first-run lines; the info line pickers head each group with a greyed line, settings kit 6; "Light left" is labelled "Day/night left", kit 7. Later the same day Sterling dropped the standalone lost-phone mark from all faces: "Drop from all. Looks ugly floating alone and BT disconnects a lot"; a lost phone shows only on a chosen Bluetooth line. This settles TB-CD-16/18.) Pace palettes settled 2026-12-09 (Sterling's picks): Dark and Medium unchanged, Light now the softer pastels, and a fourth palette, Vivid (bold colors, black digits; value 5). See `CHANGELOG.md`.
- **Docs:** this file covers v3.62 onward; [`docs/history.md`](docs/history.md) covers v0.1–v3.61 and rejected approaches; [`docs/images/`](docs/images/) holds design and test images.

**Internal version: v3.98** (2027-01-01, settings page switches fixed; v3.97 the pace line under the name; v3.96 the line under the name on the settings page; v3.95 self review before round 3; v3.94 2026-12-31, smaller package; v3.93 2026-12-25, preview sample weather shows the fit; v3.92 live preview on every watch, shared preview kit; v3.91 smaller pinned preview, Wide Lines and Stacked Lines sections; v3.90 live preview; v3.89 main plus extra; preview branch until Sterling's go) — active development, not yet formally released. (Internal numbers are development checkpoints, not public releases.) An unpublished `STORE_LISTING.md` exists (added 2026-10-24); while TallBoy is unpublished that file *is* the listing (no "draft" label), and there is no store link. Convention: new listings and later update drafts start from the live Radium 2 repebble listing.

### Versions and test builds (Sterling's rule, 2026-12-21)

- **Public version** changes only when Sterling puts a new version in the store. Planned first release: **1.0** (Sterling may make it a little higher; his call).
- **Internal version** is the development checkpoint and moves with the work (commits), so it runs ahead of the public number. Both are tracked and both can be referred to. Internal is now **v3.98** (2027-01-01, settings page switches fixed, build 23; v3.97 2027-01-01, pace line under the name on the settings page, build 22; v3.96 2027-01-01, the line under the name on the settings page, build 21; v3.95 2027-01-01, self review before round 3; v3.94 2026-12-31, package without the phone-code source map, preview; v3.93 2026-12-25, preview sample weather, preview; v3.92 on 2026-12-24, live preview on every watch, preview; v3.91 earlier that day, smaller pinned preview and clearer sections, preview; v3.90 earlier that day, live preview on the settings page, test build; v3.89 earlier that day, main plus extra on wide lines, preview; v3.88 earlier that day, more room between small lines and the time, preview; v3.87 earlier that day, round digits fill the room the lines leave, preview; v3.86 earlier that day, large-line None fix and hidden combos, preview; v3.85 earlier that day, large lines short and simple, more margin, preview; v3.84 on 2026-12-23, large wide lines, preview; v3.83 on 2026-12-22, wrist-set move times that hold on a watch; v3.82 earlier that day, quicker stacked switch and minute change; v3.81 earlier that day, permissions explained, rounded position for weather; v3.80 earlier that day, Time section moved lower in the settings; v3.79 earlier that day, leading zero switch and picker headings; v3.78 earlier that day, quieter colon on two-tone presets; v3.77 earlier that day, faster stacked split; v3.76 earlier that day, settings kit 8; v3.75 on 2026-12-21; it was v3.74 before the December work was counted).
- **Test builds** handed over for watch testing are numbered per face, starting at 1, and named `TallBoy - v1.0 - int v<internal> - build N - <commit>.pbw`. Add a row here for every build handed over.
- **Previews and mockups use 12-hour time** (Sterling, 2026-12-23: "I meant when you do proviews and mockups"): the face itself follows the watch's 12/24-hour setting and keeps doing so, but screenshots, comparison images and store art default to 12-hour. The emulator starts in 24-hour: run `pebble emu-time-format --format 12h` for each platform before shooting.

| Build | Date | Public / internal | Commit | Notes |
|---|---|---|---|---|
| 1 | 2026-12-21 | v1.0 / v3.75 | `e7e310b` | First build installed on the watch from the phone. |
| 2 | 2026-12-22 | v1.0 / v3.76 | `f9eee3b` | Settings kit 8 (presets four across, color tree with +/- boxes and group lines); presets color the digits like the colon. |
| 3 | 2026-12-22 | v1.0 / v3.77 | `e7fee53` | Faster split into stacked and back (0.94 s, was 1.26 s). |
| 4 | 2026-12-22 | v1.0 / v3.78 | `9d398eb` | Two-tone Special presets: the colon takes a third, quieter color. |
| 5 | 2026-12-22 | v1.0 / v3.79 | `0ddbef8` | Leading zero is one switch; info line picker headings keep only the leading rule. |
| 6 | 2026-12-22 | v1.0 / v3.80 | `5d348d1` | Time section (Leading zero) moved down, just above Alerts. |
| 7 | 2026-12-22 | v1.0 / v3.81 | `68a3dba` | Open-Meteo gets a rounded position (about 1 km); permissions explained in the listing and README. |
| 8 | 2026-12-22 | v1.0 / v3.82 | `86dc7dc` | Quicker stacked switch (0.8 s, was 0.94 s) and minute change (0.86 s, was 1 s). |
| 9 | 2026-12-22 | v1.0 / v3.83 | `56d3c00` | Stacked and wide 0.6 s, minute change 0.5 s; frame timers keep the set times (TB-LUM2-06). |
| 10 | 2026-12-23 | v1.0 / v3.84 | `3ca025a` | Preview: large wide lines (Above size / Below size). Built from a side branch, not main, until Sterling's go. |
| 11 | 2026-12-24 | v1.0 / v3.85 | `e2d9f9e` | Preview: large lines drop combos and misfits, a unit of margin, Round 2 line placed by the widest date. Side branch. |
| 12 | 2026-12-24 | v1.0 / v3.86 | `e6a9ba6` | Preview: None on a large line shows nothing (build 11 showed the next slot); combos hidden from a Large side's picker. Side branch. |
| 13 | 2026-12-24 | v1.0 / v3.87 | `c1c7196` | Preview: round digits grow into the room the info lines leave (inner columns to the lines, outer to the bezel). Side branch. |
| 14 | 2026-12-24 | v1.0 / v3.88 | `5d7d52b` | Preview: half a unit more room between small info lines and the digits, round and rect; round sizing stays build 13's "plate" rule. Side branch. |
| 15 | 2026-12-24 | v1.0 / v3.89 | `e8abf77` | Preview: main plus extra on wide lines ("+ if there's room"), two-way pairs from related categories; nine combos split. Classic keeps the combos. Side branch. |
| 16 | 2026-12-24 | v1.0 / v3.90 | `3f2ee32` | Test: live preview at the top of the settings page (Time 2 and Round 2 only), to see whether the Pebble app loads it. Side branch. |
| 17 | 2026-12-24 | v1.0 / v3.91 | `93a0387` | Preview: pinned live preview with no padding, on black, 1:1 or half size button; Wide Lines, Stacked Lines and Units sections. Side branch. |
| 18 | 2026-12-24 | v1.0 / v3.92 | `b755b2c` | Preview: live settings preview on all seven watches (builds gzipped, about 50 KB each); preview kit shared with Radium and Bar Graph; settings message in message.js. Side branch. |
| 19 | 2026-12-25 | v1.0 / v3.93 | `e2a4e18` | Preview: sample weather is clear, so the Weather line shows "72 F, clear" where it fits and "72 F" where it doesn't, as on the watch. Side branch. |
| 20 | 2026-12-31 | v1.0 / v3.94 | `7b041c5` | Preview: the .pbw leaves out the phone code's source map (0.72 MB, was 1.2). Same face. Side branch. |
| 21 | 2027-01-01 | v1.0 / v3.96 | `02e7f30` | Self review before round 3 and the settings page's line under the name (kit 11). Watch face unchanged apart from the cleanup in the CHANGELOG. |
| 22 | 2027-01-01 | v1.0 / v3.97 | `e98a75f` | Settings page: the line under the name is a pace gradient (yellow, green, blue; teal on black and white). Watch face unchanged. |
| 23 | 2027-01-01 | v1.0 / v3.98 | `f09268a` | Settings page: switches keep their 44 px size (kit 12). Watch face unchanged. |

### What is working
- **Build (2026-12-03):** `main` builds on all 7 platforms with a local SDK 4.47.3 (built from PebbleOS source) and on all 5 platforms the old SDK 4.3 has (aplite, basalt, chalk, diorite, emery). Before commit 9e95b76 `main` did not build at all on a current SDK (`wscript` used `os` without importing it, and the manifest lacked the Health permission). See "2026-12-02/03 build repair and emulator QA" below
- Builds clean on all 7 target platforms as of v3.63; v3.64 ran on a real gabbro (Sterling, 2026-10-14: "looks pretty good" apart from the colon spacing fixed in v3.65); v3.65 through v3.70 were first compiled on 2026-12-03 (SDK 4.47.3, all 7 platforms) and checked on the emulator, but are not device-tested (the v3.68 and v3.70 geometry was checked earlier with glyph-simulator scripts in a `tb/` folder that was never committed to this repo)
- Full-mode animated digits: anticipate → squish → expand on every minute tick
- Wide info mode: up to 3 info slots above + 3 below; digits fill remaining space; empty slots collapse instantly (round: 2 per side on gabbro, 1 per side on chalk — see v3.67)
- Stacked info mode (STACK_L / STACK_R): stacked hour/minute digits on one side, up to 8 info lines in a column on the other (round: up to 8 on gabbro, 6 on chalk), centered beside the digits when there are fewer; minute-change fast-blink animation
- Pace-based background color spectrum (color + health platforms), with four palettes selectable in the config page — dark (white fg), medium (default, white fg), vivid (black fg, since 2026-12-09), light (soft pastels, black fg), in Radium 2's ring hues since v3.74 — plus a fixed mode, Standard (once "Custom", briefly "Theme"), with the 32 shared presets and a Radium-style color tree: time, shadow and info lines by part, then background (v3.62; presets v3.74; tree, per-part shadow and per-line colors 2026-12-11). The pace mode is labelled Dynamic (Pace) on the page (Sterling's names, 2026-12-11)
- Separately colorable colon (`CfgColorColon`, v3.62); default custom background dark red #AA0000
- Weather, UV index, and solar time fetch via PebbleKit JS (Open-Meteo API, no key required)
- Air quality (v3.63): US AQI from the Open-Meteo air-quality API (`current=us_aqi`), fetched on connect and every 30 min, together with the forecast from one location fix and sent in the same message (`fetchEnvironment()`, since 2026-12-13); hidden after 3 h without an update like weather/UV; stacked slot reads "AQI ##"; uses `icon_haze`. **Device-confirmed working by Sterling, 2026-10-13.**
- All info slot types (IDs 0–35) working, including sleep, calories (active + resting), typical steps, AQI (29), the wide-only Temp + UV + AQI combo (30), and the 2026-12-10 combos Day & date · temp (34, not on aplite) and Steps · pace (35, neither offered on chalk, whose one short line never fits them). Pace draws its own gauge icon (`icon_pace()`, pixel rows shared with Radium).
- **Narrow lines always read "SUN 14" (2026-12-15, Sterling: "Always SUN 14").** Day & date's "SUN AUG 14" form is fitted by the widest date it can show ("MON MAY 28", 85 px in Gothic 18 bold; "MON MAR 28", 92 px in Gothic 24 bold), not by today's, so a line never switches between the two from day to day. A box that can't hold the widest date always shows "SUN 14": TallBoy stacked on the 144 px rects, Chalk's outer stacked lines and its one wide line above and below. A box that can keeps the month: the two widest middle lines of Chalk's stacked column, the wide layout on rects, and emery and gabbro. The longer forms ("Friday, July 10", "Friday, Jul 10") still go by today's date where they fit. The same rule covers Day & date · temp when the temperature doesn't fit beside it. Set by `steady` in `prv_slot_forms()` and `prv_fit_w()` / `prv_date_worst_w()` in `src/main.c`; QA scenarios `stack_sun14` and `wide_sun14` use Friday, July 10, one of the few dates whose "FRI JUL 10" squeezes into a 144 px stacked line.
- **Live preview (2026-12-24, internal v3.90, test; every watch from v3.92).** The settings message lives in `src/pkjs/message.js` (index.js sends it; the preview copies it into the page as source). `tools/preview/` and `src/pkjs/preview.js` are the same in Radium and Bar Graph; a fix to them goes into each repo. `src/pkjs/preview.js` adds a canvas at the top of the settings page that runs `src/main.c` built as WebAssembly (`tools/preview/`, see its README): `shim.c` stands in for the SDK, `build.sh` writes `src/pkjs/preview_faces.js` (one base64 module per watch plus the message keys). The page sends `collect()` (what Save sends) through main.c's own inbox handler and paints the framebuffer. Emery and gabbro only for now; rebuild preview_faces.js after any main.c change, then `pebble build` again.
- **Main plus extra (2026-12-24, internal v3.89).** Each wide line has a main value and an optional extra that joins it only when the pair fits, else the main value fits alone (Sterling: "I think that picker really has legs"; extras from "similar/related categories"; pairs "2-way"). Pairs live in the settings kit (`EXTRA_PAIRS`, kit 10); `SPLIT` maps the nine combos that became pairs, and `loadSettings()` moves saved ones over once (format v3). Watch: `s_cfg_wide_x[]`, persist key 10, message key `CfgWideExtra` (41, byte array); `build_lines(..., xslots)` fills `InfoLine.xtext`; `draw_info_line()` tries the pairings, main value shortening first. Not on aplite (`HAS_EXTRA` 0; it keeps the combos), not on large lines or the stacked column. QA: `combo_a`/`pair_a`, `combo_b`/`pair_b`, `pair_worst` (`wide_x` scenario key).
- **Large wide lines (2026-12-23, internal v3.84).** Each side of the wide layout shows its small lines or one large line, picked per side on the settings page (Above size / Below size; Small by default), never automatically and never mixed on one side (Sterling, 2026-12-16 and 12-17). Leco 26 Bold in capitals on emery and gabbro (Bar Graph's date font; "when using leco, all caps"), Gothic 28 Bold on basalt, diorite and flint; both fit the widest day & date, "WED MAY 28". `HAS_LARGE` and the `LG_*` metrics in `src/main.c`; `prv_wide_large()`, `prv_wide_count()`, `prv_wide_glyph_h()`, `prv_wide_block_h()` size each side, and `draw_info_line(..., large)` draws it (16 px icons, the steady day & date form only). Short and simple (Sterling, 2026-12-24): a large side shows only its first slot (Above 1 or Below 1), and nothing when that slot is None, a combo or too wide (build 11 fell through to the next slot, so None showed the temperature); its other slots keep their values for Small (`prv_build_wide()`, `prv_large_fits()`); the block holds `LG_MARGIN` (HALF_UNIT) above and below the line, so the line has a full UNIT to the edge and the digits while staying under two small lines. On gabbro the block starts `LG_ROUND_INSET` 24 px from the view edge, so the widest day & date has `LG_ROUND_EDGE` 2 px to spare at each end of its capitals; that chord is the large line's width limit (`prv_wide_col_w()`). Not on aplite (memory; compiled out, free heap unchanged) or chalk. Defaults stay Small until Sterling specs them per platform ("thinking just large date & day at bottom"). QA: `large_*` scenarios.
- Sun icon redrawn (v3.62: filled disc + thin rays; v3.63: longer rays with correct diagonal directions)
- Round platform support: per-column digit heights follow circular bezel geometry; center point aligned at unobstructed midpoint. **chalk (180×180) and gabbro (260×260) have separate geometry blocks (v3.64).** Wide and stacked L/R layouts work on round since v3.67.
- Background: black base → colored rounded-rect (radius UNIT×2 = 16px on emery); plain fill on round (OS clips to circle automatically)

### v3.74 changes (2026-12-04) — the shared color rules; built 7/7 (SDK 4.47.3), emulator only
Sterling (2026-12-04): colors start on Radium 2, then roll out to the other faces; TallBoy "should still default to pace based coloring".
1. **Pace palettes** (`prv_pace_color`). Same seven thresholds, same three tiers, medium still the default (`COLOR_MODE_DYNAMIC`). Hues now follow Radium's pace ring (red, orange, yellow, green, blue, violet, magenta). Digits keep one color per tier (no mid-day flip, as Sterling asked in v3.62) and read on every step: dark white at 6.4–13:1, light black at 5.4–19:1, medium white at 3:1 or more except yellow `#AAAA00` (2.5:1; no palette yellow does better with white). Table in `docs/design-history.md` §1.
2. **Presets for Custom colors** (`config.js`). The kit's 32 `THEMES` (kit version 2), mapped onto TallBoy's colors: background `bg`, hour and minute digits `lH`/`lM` (or the time color where under 3:1), colon `tt`, shadow `dH`, info `l2` (else `l1`, else `tt`). Index 3 is TallBoy's own Classic, white on black. The grid sits at the top of the custom colors, so it shows only with Custom picked.
3. **Checks.** Built 7/7; every preset sent to emery in the emulator; the default pace look on all seven; with fake step data (`tools/qa/tallboy_qa.py`), the dark, medium and light palettes behind, on and ahead of pace on all seven.
4. **Housecleaning.** The build is free of compiler warnings: `draw_pair`, `draw_digits_full` and `draw_stacked_pass` compile only on rect watches, `prv_color_from_idx` only on color watches, and the Quick View handler everywhere but aplite.
5. **App ID (2026-12-05).** `appinfo.json` now has a real random UUID, `526b3750-3c97-444d-bde3-ad89829833af`, in place of the hand-typed placeholder `b5c2d3e4-f6a7-4890-bcde-f12345678901` (Sterling's request). A watch treats it as a new app: the old copy stays until removed, and settings start from the defaults.

### v3.73 changes (2026-12-04) — wide digits fit between 3+3 lines on 144×168; built 7/7 (SDK 4.47.3), emulator only
- Rect wide mode at full screen has no H_MIN floor any more: `prv_wide_floor()` returns H_ABSOLUTE_MIN outside Quick View, so the digits take the zone between the info blocks however short it is. With three lines above and three below on a 168 px screen the zone is 57 px and the digits settle at 56; before, they stayed at H_MIN (66) and drew over the third line above. Under Quick View the floor is unchanged (H_MIN, or the stacked height if smaller).
- Checked with `tools/qa/tallboy_qa.py` scenarios `wide_worst` and `wide_worst2` on aplite, basalt, diorite and emery: digits clear every line. Not tried on a watch.

### v3.72 changes (2026-12-04) — sibling settings page, "1 min" default; built 7/7 (SDK 4.47.3), emulator only
Sterling (2026-12-04): the faces' settings pages should share layout and options "like the siblings they are", themed per face; the default for all faces is "the '1 min' setting that defaults to the art/full time at rest and then pulls up the detailed info line views for 1 min upon a shake", with shake-to-cycle kept for debugging.
1. **Settings kit.** `src/pkjs/settings_kit.js` is shared by Radium 2, TallBoy, Bar Graph 2 and Monogram (identical copies; kit version in its header). It holds the info-line catalog and picker (`INFO_GROUPS`, `INFO_OPTIONS`, `infoSelect`), the page building blocks (sections, radios, toggles, color rows, the color picker), and `page()` / `dataUrl()`. Change it in one face and copy it to the others.
2. **`config.js`.** TallBoy's own page: Info Display (Show, Layout), Info Lines (six wide, eight stacked, units), Colors (Mode: Dynamic (Pace) or Standard; Dynamic shows its palettes Dark / Medium / Vivid / Light and a note on what drives the color, Standard shows the presets and the color tree, where Info Lines lists the lines of the layout in use; since 2026-12-11) or Display (black & white). `index.js` calls `Config.buildUrl(loadSettings(), platform)`; the old page code in `index.js` is gone. Theme: TallBoy's teal (#44aa99) and a tall, tight title.
3. **Show labels.** On / Off / Shake / 1 min / Debug, in Radium's order. Values are unchanged (`InfoMode`: 2 on, 1 off, 3 shake, 4 one minute, 0 debug).
4. **Default.** `infoMode` 4 in `DEFAULT_SETTINGS` and `INFO_MODE_SHAKE1` in `main.c`, so a fresh install shows the time alone until a shake. This settles the 2026-12-03 ship-default note below for the mode; the layout default stays Stacked Left.
5. **Build.** `appinfo.json` sets `enableMultiJS`; `wscript` bundles every file under `src/pkjs/`. The weather test gives its sandbox a `require`.
6. **Checks.** A page-regression harness (jsdom) compared the saved object from the old and new pages over 16 settings cases; the only differences are the intended ones. Built 7/7; weather test 4/4.

### v3.71 changes (2026-12-04) — info lines fit to their space; built 7/7 (SDK 4.47.3), emulator only
At Sterling's request (2026-12-04: "same or similar info line selection across tallboy and radium", "knowing to shorten when needed", "hiding irrelevant options", a naming pass). Full detail: [`docs/info-line-overflow-plan.md`](docs/info-line-overflow-plan.md), "As built".
1. **Fit cascade.** `prv_slot_forms()` writes up to four forms per option, longest first (`INFO_FORMS_MAX`, packed into `InfoLine.text`). `draw_info_line()` draws the first form that fits with the icon (`INFO_FIT_TOL` 2 px), then the first that fits without it, then the shortest, overflowing. The three `TrailingEllipsis` calls are gone; text is drawn with Fill in a box exactly as wide as the text, so right and centered alignment hold. Where the longest form fitted before, the screen is pixel-identical to v3.70.
2. **No more wide-only text.** `prv_slot_text(..., wide)` and the `wide` parameter of `build_lines()` are gone. Steps, active calories, total calories and pace used to add a second value on wide lines; those are now the combos 31 (steps · distance), 32 (calories · heart), 33 (active · resting cal) and the existing 19 (typical · pace). Old wide settings are mapped by `prv_migrate_wide_slot()` and by `loadSettings()` in `index.js`, so existing layouts look the same. Combos now draw in the stacked column too (first value only when narrow), but the stacked picker doesn't offer them.
3. **Persistence.** Slots are stored as a byte array (`PERSIST_CFG_SLOTS` 7, `CFG_VERSION` 7), because IDs above 31 do not fit the old 5-bit packing. v6 data is read once and the old keys 2-4 are deleted on save. Incoming slot values are range-checked (`prv_valid_slot`).
4. **Smaller changes.** Day length reads "13h 59m daylight" when there is room; light left gets a "13h 59m" form between "left" and "13h59m"; sleep and night-time light left use a new moon icon; `prv_light_left()` replaces two copies of the same arithmetic. Wide line buffers shrank from 8 to 3 per side (only 3 are drawn) to pay for the forms on aplite.
5. **Pickers (`index.js`).** One catalog (`INFO_OPTIONS`) in the approved groups; stacked hides combos; aplite hides health options; heart rate shows only on diorite and emery (gabbro has no sensor; see the kit's platform notes); round watches show only the wide rows they draw; a saved choice the watch can't show stays selected and is marked; Debug is no longer offered. New default wide set: day & date, weather / steps · distance, sunrise · sunset, battery.
6. **QA.** `tools/qa/tallboy_qa.py` gained four worst-case scenarios (`wide_worst`, `wide_worst2`, `stack_worst`, `stack_worst2`).

### 2026-12-02/03 build repair and emulator QA (no version bump; geometry unchanged)

Sterling (2026-12-02): "Please go ahead and make whatever fixes/updates are needed and log what you did in the project context files/readme… then try more mockups with fake data" (quote shortened; the omitted words name a private notes location). Work by Claude in a cloud thread with a local SDK and the QEMU emulator (Lumen first found the build bug in an audit branch).

**Commit 9e95b76 (build repair, taken from Lumen's `lumen/tallboy-build-maintenance-2026-12-02`, commit e31edd8):**
1. `wscript` rewritten in the standard `pbl_program` / `pbl_bundle` form. The old one used `os` without importing it, so every build failed on current SDKs.
2. `appinfo.json`: `usesPermissions` added — `Health`, `Location`, and `Internet` limited to `api.open-meteo.com` and `air-quality-api.open-meteo.com`. SDK 4.47 builds manifest v2 by default and refuses health apps without the Health permission; the new phone app also blocks undeclared JS network/location use. Lumen's `manifestVersion: 1` pin was **not** taken (the current SDK rejects it for health apps). UUID and appKeys unchanged.
3. `src/main.c`: the light pace palette keeps white digits on the black no-data background (`dark = prv_pace_mode_needs_dark_fg(...) && !gcolor_equal(bg, GColorBlack)`); UV gets its own timestamp `s_uv_ts` so a weather update doesn't keep stale UV alive.
4. `src/pkjs/index.js`: missing API fields are omitted instead of sent as 0 (`isNumber` / `localTimestamp` helpers); HTTP error responses are ignored. `tests/weather.test.cjs` (4 tests, `node tests/weather.test.cjs`) covers this.
Lumen's doc changes (rebuild guide, audit section, README/STORE_LISTING wording) remain on the branch only.

**Emulator QA harness (this pass):** `tools/qa/tallboy_qa.py` builds one `.pbw` per scenario with fake health, weather and settings, installs each on every platform's emulator and screenshots it, then writes per-scenario contact sheets. The fixtures go in through `build/qa_scenario.h`, picked up by a `__has_include` hook in `main.c` (`QA_SETUP()` after `prv_load_config()`, `QA_HEALTH()` at the end of `prv_update_health()`, and `inbox_received` ignores phone messages). Normal, CloudPebble and release builds never have that file, so the hooks compile to nothing. The script deletes the header and rebuilds plain when it finishes. Findings are under Known Bugs and TODO.

### 2026-12-03 Quick View fit (no version bump)

Sterling (2026-12-03), after seeing prototypes in the emulator: when wide mode has info lines above and below, "maybe quick view can cover any bottom lines and just squish the digits when it hits them? (So max 2 lines by keeping the top)"; the same rule for round wide ("creating a single good approach for Rect and round wide views with info Lines"); round stacked can simply be covered; round full "looks good" as it is; "the day on tallboy stacked view should be short form ("wed")". He then chose to land it. Work by Claude in a cloud thread (SDK 4.47.3 and the QEMU emulator).

Quick View (the timeline peek) only. **Nothing here changes the full-screen layout**; every new branch is behind `QUICK_LOOK_ACTIVE(ub_h)` on rect or `obs_bot < SCREEN_H - UNIT` on round.

1. **Rect wide: "cover, then squish"** (`prv_wide_fit`, `prv_wide_zone_bot`, `prv_wide_visible_below`, `prv_wide_floor`, and the `LAYOUT_INFO` draw branch). The bottom block now stays at its full-screen place (anchored to `SCREEN_H`, not the view bottom) and the peek slides over it; a line the peek has started to cover is not drawn. The digits keep their size until the peek reaches them, then their bottom follows the peek. They squish down to the stacked-row height for the same view (`prv_compute_stacked_h`, a little under `H_MIN`), then up to one UNIT of the digit tops and bottoms is cropped by repainting the background, and only then do top lines drop, innermost first, so the first line (usually the date) goes last. The digits are now drawn before the info lines so the crop and the lines sit on top. Replaces the old behavior where the digits clamped to `H_MIN` and drew over the second and third lines.
2. **Round wide** follows the same rule: under Quick View the bottom lines are hidden and the digit bottoms stop `HALF_UNIT` above the peek (`draw_digits_full_round`'s limit argument, as in round full mode). The tops stay put; `prv_view_bounds` still returns the full screen on round.
3. **Rect stacked info column:** under Quick View it keeps at least the wide-mode line pitch and drops lines from the end of the list, instead of packing all 8 until they overlap. Round stacked is unchanged (the peek covers it).
4. **Short day name:** `SLOT_DAY` shows "Wed" wherever the line is not full-width (`wide == false`): the stacked columns, and also round wide, which uses short lines.
5. **Wide minute blink:** when the wide digits already sit at or below `H_MIN`, the blink squishes to `H_ABSOLUTE_MIN` so the minute change still shows.

Rejected along the way (emulator prototypes): cropping at `H_MIN` (3+3 becomes a strip, 2+2 a barcode); squishing deeper and then cropping without covering (fine at 2+2, unreadable at 3+3); dropping lines bottom-first (works, but the digits end up smaller than with cover). Limiting wide mode to 2+2 lines was considered and not needed.

Verified: builds on all 7 platforms (SDK 4.47.3); emulator screenshots on basalt, emery and gabbro for wide 1+1, 2+1, 2+2, 3+3 and stacked with 4, 6 and 8 lines, peek off and on; full-screen shots unchanged. Not tried on a watch.

### v3.70 changes (2026-10-16) — compiled 2026-12-03 (SDK 4.47.3), emulator only, not device-tested

Sterling (2026-10-16 21:23 ET): "reduce the gabbro digit spacing from 2 units to 1.5 units. the spread looked good, but it crunched the digits too much when stacked" and "pin the top and just shift up the bottoms of the digits when in full time mode, but just have nothing move for quick look in both wide and stacked info modes". Pushed as commit 1aeecd8, `main.c` blob 835a0f5ee53b50284b1f2ade0b6c50c01a0a6e48 (114,694 bytes, hash-verified).

**1. Gabbro spacing 2U → 1.5U.** `SLOT_W` 44 (glyph 32 + 12 gap). Slots `H_TENS 34 | H_ONES 78 | colon 108 | M_TENS 142 | M_ONES 186`; glyph span 38..222; colon dot still centered at x=130. Every gap is 12px (1.5 UNIT): glyph | 12 | glyph | 12 | dot 126..134 | 12 | glyph | 12 | glyph. Outer glyph edge dx=92 from center, inner dx=48.

**2. Heights recovered.** `ROUND_OUTER_H` 136 → **158**, `ROUND_INNER_H` 216 → **224** (`UNIT * 28`). Stacked bounds still equal the full-view ones; `ROUND_STACK_INFO_H` stays 176. Stacked rows (via `prv_round_row_h(bound) = (bound/2 - HALF_UNIT) & ~1`): outer **74**, inner **108** (were 64 / 104 at 2U).

**3. Stacked info column.** Stacked layouts keep the v3.69 scheme: STACK_L on `SLOT_H_TENS` / `SLOT_H_ONES`, STACK_R on `SLOT_M_TENS` / `SLOT_M_ONES`; the info column's x is `ones_x + 48` (1.5U gap to the glyph edge).

**4. Quick Look on round (new behavior).** `prv_view_bounds(root)` returns the full layer bounds on round (the unobstructed bounds on rect), so wide, stacked and the split/merge transitions ignore the peek and nothing moves. Full-time mode alone reads the real unobstructed bottom (`obs_bot`) and calls `prv_round_fit(h_col, cy, obs_bot, &h, &cy)`, which keeps each column's top where it was (centre stays at the full-screen midpoint) and only shortens the bottom when it would drop below `obs_bot - HALF_UNIT`; heights are forced even and floored at `H_MIN`. Rect behavior is unchanged (rect full mode already pinned the top). Chalk uses the same code path; its spacing is unchanged.

**Known trade-offs / caveats (v3.70):**
- Wide "1+1 lines" clearance on gabbro is 0.95U, slightly under the 1U rule of thumb.
- Starting a split/merge while a peek is active in full mode causes a small jump in the bottoms (transitions use the full-screen layout).
- Stacked rows are taller than at 2U but shorter than the v3.67 84-px outer rows.
- Not verified: on-device rendering and quick-look behavior on hardware. (The real SDK build was done 2026-12-03.)

**Verified (geometry only; the `tb/` scripts were never committed and are not in this repo):** `tb/verify370.py` — corner clearance for digits 0–9 at gabbro heights 158 / 224 and the stacked rows; `tb/tbsim.py` for the quick-look fit.

### v3.69 changes (2026-10-16) — superseded in part by v3.70 (spacing and heights); stacked scheme still in force

Sterling (2026-10-16): "the spacing looks good: could we get the stacked modes to keep the same spacing and relative placement?" Gabbro only; chalk's stacked slots already coincide with its full-view slots, so chalk is unchanged.

- **Stacked pair on the full-view slots.** `STACK_SLOT_W = SLOT_W` on gabbro. `prv_stacked_geom` puts STACK_L on `SLOT_H_TENS` / `SLOT_H_ONES` and STACK_R on `SLOT_M_TENS` / `SLOT_M_ONES`, so each digit keeps its full-view x. `SIDE_MARGIN` is unused on gabbro.
- **Full-view bounds.** `ROUND_STACK_OUTER_H` / `ROUND_STACK_INNER_H` = `ROUND_OUTER_H` / `ROUND_INNER_H`. `prv_round_stack_bound` treats `SLOT_H_TENS` and `SLOT_M_ONES` as the outer columns.
- **Info column.** Keeps its own height, `ROUND_STACK_INFO_H` (UNIT*22 = 176, the v3.67 extent; chalk: = `ROUND_OUTER_H`). The column x keeps a 1.5U gap to the glyphs.
- **Trade-off at the time (2U).** Row heights dropped to outer 64 / inner 104; v3.70's 1.5U spacing recovers them to 74 / 108.

### v3.68 changes (2026-10-14) — superseded for gabbro by v3.70 (2U → 1.5U), kept for the measurements
Requested by Sterling: widen the digit and colon spacing on gabbro to 2 UNIT to use the screen width better, and consider the same for chalk ("same units with a bit more spacing may be the better call" versus raising the unit px).

**1. Gabbro spacing 1U → 2U.** Every gap in the time row was 16px (`SLOT_W` 48; slots 26 / 74 / 106 / 146 / 194). **Relaxed to 1.5U in v3.70 after the stacked digits looked crunched.**

**2. The cost: round height.** Wider spacing pushes the outer glyphs toward the bezel, so the full-view and wide heights drop to keep ≥1U corner clearance, measured with `tb/gapscan.py` (not in this repo) against the real glyph shapes: gabbro at 2U was `ROUND_OUTER_H` 136 / `ROUND_INNER_H` 216 (from 176 / 224 at 1U). At 1.5U they are 158 / 224.

**3. Stacked constants.** `ROUND_STACK_OUTER_H` / `ROUND_STACK_INNER_H` / `STACK_SLOT_W` introduced here (gabbro 176 / 224 on a 1U pitch at the time); `prv_round_stack_bound(slot_x)` chooses the bound. v3.69 pointed them at the full-view values.

**4. Chalk unchanged — decision pending (Sterling).** Measured trade-off for widening chalk (UNIT 6, current gaps 1U):

| Chalk spacing | Outer height (now 108) | Inner height (now 150) |
|---|---|---|
| 1U (current) | 108 | 150 |
| 1.5U | ≈94 | 152 |
| 2U | 72 | not computed |

2U would cut chalk's outer columns to 72px (about 12 UNIT, near `H_MIN` 66), which is not practical; 1.5U is feasible but shortens the outer digits by about 14px. Raising the UNIT px instead has a similar height cost on the same bezel. Chalk stays at 1U until Sterling decides.

**5. Reference facts gathered during this pass** (apply to TallBoy's Gothic info lines): the next Gothic Bold above 24 is `GOTHIC_28_BOLD`, then 36 (it would need ≈20px icons); the system bold Lecos are 20, 26_AM_PM, 32, 36, 38 and 60_BOLD_NUMBERS_AM_PM. TallBoy's icon set and icon-to-text spacing are the reference that Radium v2.4 was aligned to on 2026-10-14.

### v3.67 changes (2026-10-14) — compiled 2026-12-03 (SDK 4.47.3), emulator only, not device-tested
Requested by Sterling: "what I would like to see is the wide & left/right stacked views on round", plus taller round digits.

**1. Round heights raised (measured, not scaled).** Sterling asked to measure instead of guess. Method: for every digit 0–9, take the worst lit pixel of the actual glyph geometry against the bezel circle, and report clearance in UNITs (U) both at the column centre-x and at the worst glyph corner.

| | Outer col (H_TENS, M_ONES) | Inner col (H_ONES, M_TENS) |
|---|---|---|
| chalk, old (108/144) | 108: 1.2U corner / 2.6U centre | 144: 1.8U / 2.5U |
| gabbro, old (160/208) | 160: 1.75U / 3.1U | 208: 2.15U / 2.8U |
| **chalk, new (108/150)** | 108 (114 would give a 0.83U corner, so outer stays) | **150: 1.37U / 2.0U** |
| **gabbro, new (176/224)** | **176: 1.05U / 2.35U** | **224: 1.23U / 1.82U** |

Chalk: `ROUND_OUTER_H 108`, `ROUND_INNER_H 150` (UNIT×25). Gabbro (v3.67 values at 1U spacing; later superseded: v3.68 136 / 216 at 2U, v3.70 158 / 224 at 1.5U): `ROUND_OUTER_H 176` (UNIT×22), `ROUND_INNER_H 224` (UNIT×28). Sterling chose the "slightly taller" gabbro option (inner 224, not 216). Rule of thumb used: ≥1U clearance at the glyph corners.

**2. Wide on round.** Short-format lines only (`build_lines(..., wide=false)`), like Radium. Capped at `WIDE_LINES` per side (**gabbro 2, chalk 1** — Sterling: "def 2 lines max, maybe even 1 for chalk"). Since 2026-12-10 `WIDE_LINES` covers rects too: emery 3, the 144x168 rects 2. Lines are inset `ROUND_INFO_INSET` (chalk 11, gabbro 13) from the view top/bottom and each is centred and clamped to the bezel chord (`prv_round_chord_half(y, y+INFO_GLYPH_H) - UNIT`). Digit height comes from `prv_round_wide_h(ub_h, an, bn)` (capped at `ROUND_INNER_H`, floor `H_MIN`); columns still cap themselves (`draw_digits_full_round`), and since 2026-12-17 each side with lines (or the Quick View peek) gets one flat digit edge (`prv_round_flat_edges` / `prv_round_flat_col`); a side with nothing next to it follows the curve. Since 2026-12-24 that edge is the inner columns' own, against the info block, so the time always grows into the room the lines leave (Sterling: "Tallboy time should always expand to fill available space"); outer columns that the bezel stops short of it end at the bezel. Gabbro, one line above and one below: digits 186 px, were 158 (the outer columns' bound). Sterling's rule for this (2026-12-24, after a mock where each digit sized on its own, which he found "kinda cool, but feels chaotic"): "expand to fill the circle and compress evenly as if being pushed by a full line “plate”". The lines act as one flat plate across the face: the middle columns are as tall as the outer ones or taller, and once the plate reaches the outer columns all four compress together. Small lines sit `WIDE_SMALL_GAP` (half a unit) further from the digits than before, on round and rect (2026-12-24, v3.88: "a bit more margin around small info lines… just them and time"); the digits come out 8 px shorter on gabbro with small lines on both sides. Slots that return false when `!wide` simply disappear on round (EXP_PACE, BAT_BT, UV_LIGHT, WEATHER_UV, TEMP_UV_AQI, STEPS_EXP).

**3. Stacked L/R on round.** Per-column rows, drawn by `prv_round_stacked_draw`. Sterling's spec: "tops of top digits and bottoms of bottom digits stretch to unstacked bounds while the other ends meet in the middle as usual." So each column's top row top / bottom row bottom sits at that column's full-view bound; the inner ends sit `HALF_UNIT` either side of the vertical centre (UNIT gap). Row height = `(bound/2 - HALF_UNIT) & ~1` (forced even because `draw_digit_vec` uses `h/2` on both sides, so a column whose bound leaves an odd row height starts 1px inside its bound). The info column uses `ROUND_STACK_LINES` (chalk 5, gabbro 6) spread over the outer-column extent, each line clamped to the chord with a 1U margin; it draws at `lx + (col_x - col_x_final)` so it still slides in during the split. STACK_R blink keeps the fold (drift applied per row). Chalk stacked rows: outer 50 / inner 72.

**4. Transitions.** `prv_round_split_draw` lerps each digit individually (`prv_lerp_v` / `prv_lerp_h`). V phase: full-view x kept, height and centre move to the digit's own stacked row for its full-view column. H phase: x slides to the stacked column and height re-fits to that column. Merge reverses both. Continuous at the phase edges.

**5. Gating removed.** The `PBL_ROUND` early return in `accel_tap_handler` and the `#if !defined(PBL_ROUND)` guard around the INFO_MODE_ALWAYS switch in `init` are gone.

**6. New helpers** (inside `#if defined(PBL_ROUND)`): `prv_isqrt` (Newton; the Pebble SDK has no `sqrt`), `prv_round_chord_half`, `prv_round_bound`, `prv_round_row_h`, `prv_round_row_cy`, `prv_round_wide_h`, `prv_round_draw_digit4`, `prv_round_stacked_draw`, `prv_round_split_draw`. v3.70 adds `prv_round_fit` and `prv_view_bounds`. `prv_draw_stacked_info` gained a `col_x_final` parameter (non-round code path unchanged).

**Verified (geometry only, in a glyph-port simulation):** worst clearance over digits 0–9 incl. split/merge frames — chalk full 1.15U, wide 0.98U, stacked L 1.26U / R 1.31U. Chalk wide is 0.02U under the 1U rule of thumb. **Not verified:** the real SDK build, any on-device rendering, and how Gothic text sits against the chord clamps.

### v3.66 changes (2026-10-14) — compiled 2026-12-03 (SDK 4.47.3), emulator only, not device-tested
**Chalk colon spacing**, the same fix as gabbro's v3.65. Sterling asked for chalk to follow the same rule after the gabbro fix. Chalk's slots were a uniform 30px pitch (5 UNIT at UNIT 6), which put the colon dot 15px (2.5 UNIT) from each neighboring glyph instead of 6px (1 UNIT).
Fix: chalk slots moved to `H_TENS 24 | H_ONES 54 | colon 75 | M_TENS 96 | M_ONES 126`, `SIDE_MARGIN 24`. Digit-slot → colon-slot pitch is 21px (3.5 UNIT). Glyphs: H_TENS 27..51, H_ONES 57..81, dot 87..93, M_TENS 99..123, M_ONES 129..153. Colon center is still x=90, and the glyph span 27..153 is centered too.

### v3.65 changes (2026-10-14) — compiled 2026-12-03 (SDK 4.47.3), emulator only, not device-tested
**Gabbro colon spacing.** Sterling saw v3.64 on a gabbro and reported the digit-to-colon space looked about twice the usual design. Cause: v3.64 laid gabbro's five slots out at a uniform `SLOT_W` (40px) pitch, so the colon slot was a full slot wide on each side. Emery's design uses a 28px (3.5 UNIT) pitch from the inner digit slot to the colon slot, which puts the dot 8px (1 UNIT) from each neighboring glyph. v3.64 put it 20px away (2.5 UNIT), and the glyph-to-glyph gap across the colon was 6 UNIT instead of 3.
Fix: gabbro slots moved to `H_TENS 42 | H_ONES 82 | colon 110 | M_TENS 138 | M_ONES 178`, `SIDE_MARGIN 42`. Colon center is still x=130. (Superseded by v3.68's 2U layout, then v3.70's 1.5U layout.)

### v3.64 changes (2026-10-13)
1. **Gabbro split from chalk.** Gabbro (Pebble Round 2) is a 260×260 round screen; it had been sharing chalk's 180×180 geometry block (and was mislabeled "Pebble 2 HR"). It now has its own block: `UNIT=8` (same glyph scale as emery), slots centered on x=130 (positions superseded by v3.65, v3.68, v3.70 — see Architecture). Its round heights were scaled from chalk's proportions at the time; **v3.67 replaced them with measured values.**
2. **Heart rate fixed.** `prv_update_health()` used `health_service_metric_accessible()` for `HealthMetricHeartRateBPM`, which always reports HR unavailable. It now uses `health_service_metric_aggregate_averaged_accessible(metric, now, now, HealthAggregationAvg, HealthServiceTimeScopeOnce)` — the same fix that made HR work in Radium 2.

### Known issues (2026-12-12)
Brought current in the 2026-12-09 docs pass and checked again in the 2026-12-12 cleanup pass. Each item names its review id; the reviews themselves are at the end of this file.
- **Wrist tests** (updated 2027-01-01): Sterling has worn builds installed from his phone since 2026-12-21. Each new build is checked in the emulator on all 7 platforms first; the large wide lines and the newest round layouts still want a look on the Time Round and Round 2.
- **Round stacked under Quick View** (known since v3.70): the panel covers most of the minutes. **Settled (Sterling, 2026-12-09):** stays as is. Switching to the wide layout under the panel was considered and rejected, because it would break the Always on intent of the stacked layout.
- **Medium pace yellow** (TB-LUM-06): white digits on `#AAAA00` are 2.48:1 by the numbers. Vivid (black digits) exists since 2026-12-09; check Medium on the Time 2 in daylight before changing it.
- **aplite heap is tight:** 1,872 B free by the build report on 2026-12-31 (build 20). 1,904 B free by the linker report on 2026-12-15, after "Always SUN 14" (about 220 B). 2,120 B on 2026-12-13, after the round 2 fixes (saving only what changed, the weather cache rule and the 33 ms minute frames cost about 360 B); 2,484 B just before them, once the Bluetooth and haze icons became pixel tables (TB-LUM2-08, TB-CDU-01). Before that: 1,412 B free by the build report on 2026-12-12 (toolchain 0.1.19), after the shared line pool (TB-CD-15) freed about 530 B; it was 880 B before that, 948 B on 2026-12-11 after leaving the heart-rate and calories icons off aplite, and down to 156 B after the Bluetooth buzz. Earlier reports: about 1,720 B on SDK 4.47.3, 1,140 B on 4.44. Build after every aplite-visible change and keep an eye on this number (Sterling, 2026-12-11: "test and trim and keep an eye").
- **Settings page keyboard focus** (shared kit, BG2-LUM-02): fixed in kit 4 (2026-12-09). Presets, swatches, fold rows and palette cells take Tab, Enter and Space, Escape closes the picker, and focus shows an outline. Checked by parsing the page only; not yet tried in a phone browser or screen reader.

### Unresolved questions
- ~~STACK_L animation (symmetric squish) vs STACK_R animation (fold toward center)~~ Settled 2026-12-08: both fold toward the screen center (Sterling)
- Round stacked: does the chord-clamped info column look right against the bezel on both round watches, and do 6 (chalk) / 8 (gabbro) lines read well (as many as fit at the wide pitch, since 2026-12-12)?
- Round wide: is 1 line per side enough on chalk, and does Gothic text sit well inside the chord clamps?
- Chalk wide clearance is 0.98U (just under the 1U rule of thumb); gabbro wide "1+1" is 0.95U at 1.5U spacing — confirm both on device
- Chalk digit spacing: stay at 1U, or widen to 1.5U (outer digits ≈94px instead of 108) to match gabbro? 2U is not feasible (outer 72). Sterling to decide (earlier, 2026-10-14: "prolly best left alone for now")
- Gabbro 1.5U (v3.70): do the 158 / 224 full-view digits and the 74 / 108 stacked rows look right on device?
- Round Quick Look (v3.70, wide since 2026-12-03): is "tops pinned, bottoms shortened" in full and wide mode the right behavior on hardware, and is the small jump when a split/merge starts during a peek acceptable?
- ~~Whether the HR slot should hide on platforms with no HR sensor~~ Settled 2026-12-07: heart rate is offered only on watches with the sensor
- Pebble Plugins preview (announced 2026-10-23) — **decided 2026-10-24: future-only.** Existing Open-Meteo/location fetching in `index.js` stays (replicating current capabilities in plugins is not useful, and backward compatibility must be maintained). Low-priority open question: how plugin permissions would show to users who already have the face installed

---

## Human / AI Role Split

| Responsibility | Owner |
|---|---|
| Design direction and visual decisions | Sterling Ely |
| CloudPebble builds and device testing | Sterling Ely |
| Code writing and GitHub commits | AI collaborator (Claude) |
| Documentation | AI collaborator, reviewed by Sterling |
| Product decisions: slot content, animation feel | Sterling Ely |
| Geometry math, slot text formatting | AI collaborator |

---

## Repository Structure

```
SterlingEly/TallBoy  (branch: main)
├── src/
│   ├── main.c              ← entire watchface (about 3,000 lines, 160 KB); single-file architecture
│   └── pkjs/
│       ├── index.js        ← PebbleKit JS: weather/UV/solar/AQI fetch, settings send and replay
│       ├── config.js       ← TallBoy's settings page (sections, theme, save)
│       └── settings_kit.js ← settings kit shared by four faces (copy unchanged; version in its header)
├── appinfo.json            ← app metadata, message keys, target platforms
├── PROJECT_CONTEXT.md      ← this file
├── README.md               ← human-facing overview
├── STORE_LISTING.md        ← store listing (unpublished: the file is the listing; added 2026-10-24)
├── CHANGELOG.md            ← fixes and cleanup that don't bump the version
├── LICENSE                 ← GPL-3.0 for code, CC BY-SA 4.0 for images and docs
├── tests/
│   └── weather.test.cjs    ← node test for the JS weather parsing (2026-12-02)
├── docs/
│   ├── history.md                  ← founding brief, v0.1–v3.61 history, rejected approaches
│   ├── design-history.md           ← design decisions with their reasons (pace colors, palettes, layouts)
│   ├── images/                     ← design and test images with an index
│   ├── info-line-overflow-plan.md  ← measured widths, fit cascade, forms, picker plan (2026-11)
│   └── review/                     ← screenshots cited by the 2026-12-05 reviews
├── resources/images/       ← retired raster digits (history only; not in the build since v3.55)
├── tools/qa/
│   └── tallboy_qa.py       ← emulator screenshot harness with fake data (2026-12-03)
├── .gitignore
└── wscript                 ← Waf build script (standard pbl_program/pbl_bundle form since 9e95b76; edit only to fix builds)
```

The repo contains only the files above. The old dead/scratch files were deleted on 2026-09-28.

## Code map

`src/main.c` is a single file, in this order (line numbers as of 2026-12-09, approximate; search for the `// ====` section headers):

| Lines | Section | Key functions |
|---|---|---|
| 1–75 | Header: version notes, QA hook | — |
| 76–808 | Platform constants, geometry, slot IDs, state, config load/save, pace colors, health refresh | `prv_load_config`, `prv_save_config`, `prv_pace_color`, `prv_update_health` |
| 809–1053 | Icons drawn with primitives (16 px, 12 px low-res) | `icon_steps`, `icon_sun`, `icon_weather`, … |
| 1054–1245 | Vector digits and colon, the 8:04 option, full and round digit passes | `fill_arc`, `draw_digit_vec`, `draw_colon_vec`, `draw_digits_full` |
| 1246–2146 | Info-line drawing, text forms, line building, layout geometry, round chord math, stacked info column | `draw_info_line`, `prv_slot_forms`, `build_lines`, `prv_round_chord_half`, `prv_draw_stacked_info` |
| 2147–2423 | The draw callback | `draw_layer` |
| 2424–2666 | Animation phases and timers (blink, split/merge, info slide, return to full) | `timer_cb`, `prv_move_step`, `prv_return_to_full` |
| 2667–3038 | Events (Quick View, shake, tick, battery, Bluetooth, AppMessage inbox), launch animation, window, init/deinit | `unobstructed_change`, `prv_launch_start`, `tick_handler`, `inbox_received`, `init` |

`src/pkjs/index.js` fetches weather, UV, sunrise/sunset (Open-Meteo forecast) and AQI (Open-Meteo air quality), and opens the settings page that `src/pkjs/config.js` builds with the shared `settings_kit.js`; message keys are in `appinfo.json` and listed under Critical Constants below. `tests/weather.test.cjs` tests the JS parsing (`node tests/weather.test.cjs`). `tools/qa/tallboy_qa.py` drives the emulator with fake data. `resources/images/` holds the retired raster digit PNGs (not in the build since v3.55; kept as history).

---

## Build / Deployment Rules

### Human build workflow
1. Import `SterlingEly/TallBoy` (branch: `main`) into [CloudPebble](https://cloudpebble.net)
2. Build and install via CloudPebble's device push
3. Sterling manually re-imports or pastes updated files after each AI push

### CloudPebble constraints
- `src/main.c` must be at the flat path — CloudPebble does not support `src/c/main.c`
- Menu icons must be added via CloudPebble UI (Resources → + → Image), not via GitHub
- Do not include a `resources/media` block in `appinfo.json` — causes "Unsupported published resource type" errors
- Font resources must be added via the CloudPebble UI "Another Font" button, not via `appinfo.json`
- Tilde (`~`) in resource filenames breaks CloudPebble GitHub import
- CloudPebble import fails if duplicate source files exist at different paths — delete before re-importing

### Local SDK and emulator (cloud threads, 2026-12-03)
- A cloud thread can build and run TallBoy without CloudPebble: SDK 4.47.3 built from PebbleOS source plus the PebbleOS toolchain/QEMU bundle 0.1.18. The setup notes and cached archives are kept in Sterling's private development notes (about 5 minutes to reinstall from the cache); for a fresh setup follow the official guide at https://developer.repebble.com/guides/ai-agents/.
- `pebble build` → `build/tallboy.pbw`; `pebble install --emulator <platform>`; `pebble screenshot --emulator <platform> file.png`. Useful emulator controls: `emu-set-time`, `emu-time-format`, `emu-battery`, `emu-set-timeline-quick-view` (Quick View / peek), `emu-tap`, `emu-app-config`.
- **Installing from the phone, no computer (2026-12-21):** put the built `.pbw` somewhere the phone can open files, open it there and choose the Pebble app; it installs on the connected watch. Checked on iPhone with Pixel Sampler and Bar Graph. The Pebble app on iPhone refuses a `.pbw` whose `appinfo.json` has no `resources` block ("error side loading app"), even when the face uses no resources, so the manifest keeps an empty one (`"resources": { "media": [] }`) and `wscript` stops the build with a clear message if it is ever missing.
- Fake data: `python3 tools/qa/tallboy_qa.py OUT_DIR [--platforms a,b] [--scenarios x,y] [--reuse]`. Scenarios are defined at the top of the script.
- Cloud threads can `git push` to `main` directly; the MCP `create_or_update_file` rules below apply only to sessions that edit through the GitHub MCP.

### SDK
- SDK version 3, targeting Pebble OS 3.x (the manifest is built as v2 by SDK 4.4x; `usesPermissions` must list Health, Location and the Internet domains)
- Primary documentation: [developer.repebble.com](https://developer.repebble.com) (Pebble is officially back — prefer over Rebble docs)
- The Pebble SDK has **no `sqrt`** (use an integer Newton routine like `prv_isqrt`)

### AI collaborator rules (CRITICAL)
- **ALWAYS use `create_or_update_file` with the current file SHA** — NEVER use `push_files` (confirmed bug: sends empty content, silently zeroing the file)
- Always pass the **full 40-character SHA**; a shortened SHA is rejected with a "does not match" conflict
- Always commit **full file content** — never partial diffs or patches
- **Always fetch the current SHA** immediately before any update — SHAs from prior sessions are stale after any intervening commit
- `get_file_contents` on `main.c` (~115KB) overflows the tool-result size limit and is saved to a file instead; the SHA can be read from that file with grep
- After pushing a large file, verify it: compute the git blob hash locally (`git hash-object file`, or `printf 'blob %s\0' <bytes> | cat - file | sha1sum`) and compare with the SHA the API returns — they match only if the upload is byte-identical (v3.67's 109,988-byte and v3.70's 114,694-byte `main.c` matched exactly, though one dropped blank line has happened once; if hashes differ, fetch the remote and diff)
- File "deletion" via MCP produces a stub file, not a true delete — actual deletion requires the GitHub web UI trash icon
- Syntax-check without the SDK: compile with `gcc -fsyntax-only` against a stub `pebble.h` per platform define (gabbro, chalk, emery, basalt). Errors about `MESSAGE_KEY_*`, `UnobstructedAreaHandlers` and "invalid initializer" are artifacts of the stub, not real bugs
- Commit messages from Claude start with the provenance prefix `[claude]` and end with the Co-Authored-By line. Add no session links or other private references: this repo is public (from 2026-12-03; older commits keep theirs)

---

## Architecture

### Platform constants

| Platform | Watch | Screen | UNIT | HALF_UNIT | Notes |
|---|---|---|---|---|---|
| emery | Pebble Time 2 | 200×228 rect | 8 | 4 | Color, HR sensor — primary dev device |
| basalt | Pebble Time | 144×168 rect | 6 | 3 | Color, no HR |
| chalk | Pebble Time Round | 180×180 round | 6 | 3 | Color, round, no HR |
| diorite | Pebble 2 (SE and HR models) | 144×168 rect | 6 | 3 | B&W; HR sensor on the HR model only |
| flint | Pebble 2 Duo | 144×168 rect | 6 | 3 | B&W, no HR |
| aplite | Pebble Classic / Steel | 144×168 rect | 6 | 3 | B&W, no HR, no health service |
| gabbro | Pebble Round 2 (Core Devices, 2026) | **260×260 round** | **8** | 4 | Color, round, **no HR sensor** |

- HR sensors: **emery and diorite (HR model) only** — use "on supported models" in store copy, never list platforms
- Round platforms (chalk, gabbro): share the `PBL_ROUND` code paths but have **separate geometry blocks** (chalk 180×180 UNIT 6; gabbro 260×260 UNIT 8); all three layouts (full, wide, stacked L/R) are supported on round since v3.67; gabbro full-view uses 1.5 UNIT digit spacing since v3.70 (2 UNIT in v3.68–v3.69)
- Touch input: **gabbro has a touchscreen (Sterling, 2026-10-14: "def has touch")**, as does emery. TallBoy does not use it: an earlier finding that touch was non-functional at firmware level on shipping hardware led to all `PBL_TOUCH` code being removed. That finding predates the confirmation for gabbro, so re-check it before assuming touch is unusable on either watch

### Digit geometry (stable)

```
UNIT = 8 (emery, gabbro) / 6 (all others)
SLOT_W       = UNIT * 5     — digit slot width (includes padding); gabbro: 44 since v3.70
GLYPH_W      = UNIT * 4     — actual drawn glyph width
HALF_SLOT_PAD = UNIT / 2    — padding each side of glyph

Arc caps — invariant, never change with height h:
  ro = UNIT * 2             — outer arc radius
  ri = UNIT * 1             — inner arc radius
  sw = UNIT                 — stroke width

H_MIN        = UNIT * 11    — minimum legible height (arcs just touching, bars gone)
H_ABSOLUTE_MIN = UNIT * 5   — animation floor for stacked blink

Derived from h:
  bar  = (h - 7*UNIT) / 2                         — gap between inner cap centers
  tail = (h > H_MIN) ? (h - H_MIN) / 4 : 0        — tail stub length (some digits)
```

`draw_digit_vec` positions the top and bottom edges at `cy ∓ h/2`, so **heights should be even** (an odd height loses 1px of symmetry). A glyph is **4 UNIT wide**: a "0" is a 1-UNIT wall, a 2-UNIT opening, and a 1-UNIT wall (stroke `sw` = 1 UNIT, inner arc radius `ri` = 1 UNIT, outer `ro` = 2 UNIT). Neighboring glyphs are 1 UNIT apart (slot pitch 5 UNIT = 4 glyph + 1 gap) on every platform except gabbro full-view, which uses a 1.5 UNIT gap (slot pitch 5.5 UNIT = 44px) since v3.70. Sterling described digits as "3 units wide" on 2026-10-14 (wall, space, wall); that does not match the code, and nothing was changed for it — if he wants 3-UNIT digits it is a redesign of the arc caps, not a spacing tweak.

Digits 1, 2, and 7 use `gpath_create` for diagonal strokes — these allocate/free on every draw call. Null checks are in place; not a memory leak.

### Slot geometry rule (all platforms)

A glyph is drawn at `slot_x + HALF_SLOT_PAD` (gabbro v3.70: `slot_x + 4`) and is `GLYPH_W` wide; the colon dot (radius `UNIT/2`, 1 UNIT wide) is centered at `COLON_SLOT_X + SLOT_W/2`. Digit-to-digit pitch is `SLOT_W` (5 UNIT). **The pitch from the inner digit slot to the colon slot is 3.5 UNIT** (not a full `SLOT_W`), which puts the dot 1 UNIT from each neighboring glyph and the glyph-to-glyph gap across the colon at 3 UNIT. Apply this to any new platform. **Exception: gabbro full-view uses 1.5 UNIT gaps everywhere since v3.70** (slot pitch 5.5 UNIT, digit-to-colon pitch 30px — see below); chalk and emery still follow the 3.5 UNIT rule.

### Slot positions — emery (UNIT=8, SLOT_W=40) — the reference

```
SLOT_H_TENS=12, SLOT_H_ONES=52, COLON_SLOT_X=80, SLOT_M_TENS=108, SLOT_M_ONES=148
Digit slot → colon slot pitch = 28px (3.5 UNIT)
Glyphs: H_ONES 56..88, colon dot centered at x=100 (r=4), M_TENS 112..144  → dot is 8px from each glyph
```

### Slot positions — chalk (UNIT=6, SLOT_W=30, centered on 180px) — v3.66/v3.67, unverified on device

```
SLOT_H_TENS=24, SLOT_H_ONES=54, COLON_SLOT_X=75, SLOT_M_TENS=96, SLOT_M_ONES=126
SIDE_MARGIN=24 (used by the stacked layouts since v3.67)
Digit slot → colon slot pitch = 21px (3.5 UNIT). Glyphs: H_TENS 27..51, H_ONES 57..81, dot 87..93, M_TENS 99..123, M_ONES 129..153
Colon center = 75 + 15 = 90 = exact screen center ✓; glyph span 27..153 is centered ✓
ROUND_OUTER_H = UNIT*18 = 108px  — H_TENS and M_ONES columns (glyph far edge dx=63 from center)
ROUND_INNER_H = UNIT*25 = 150px  — H_ONES and M_TENS columns (v3.67; was 144)
ROUND_INFO_INSET = 11, WIDE_LINES = 1, ROUND_STACK_LINES = 6
Stacked rows: outer column 50px, inner column 72px
cy on round   = ub_top + ub_h/2  — NOT MARGIN_OUTER + s_target_h/2 (6px off-center)
Superseded (pre-v3.66, uniform 30px pitch, dot 2.5 UNIT from glyphs): 15 / 45 / colon 75 / 105 / 135, SIDE_MARGIN 15
Wider-spacing options (1.5U: outer ≈94 / inner 152; 2U: outer 72) are analysed in the v3.68 section; chalk stays at 1U pending Sterling's call
```

### Slot positions — gabbro (UNIT=8, SLOT_W=44, centered on 260px) — v3.70, unverified on device

```
SLOT_H_TENS=34, SLOT_H_ONES=78, COLON_SLOT_X=108, SLOT_M_TENS=142, SLOT_M_ONES=186
SIDE_MARGIN=42 (unused on gabbro since v3.69; stacked layouts use the SLOT_* x positions and STACK_SLOT_W = SLOT_W)
Colon center = 108 + 22 = 130 = exact screen center ✓; glyph span 38..222 is centered ✓
Every gap is 1.5 UNIT (12px): glyph | 12 | glyph | 12 | dot 126..134 | 12 | glyph | 12 | glyph
Glyphs: H_TENS 38..70, H_ONES 82..114, dot 126..134, M_TENS 146..178, M_ONES 190..222
Outer glyph edge dx=92 from center; inner dx=48
ROUND_OUTER_H = 158px  — H_TENS and M_ONES columns, full view and wide   (v3.70; was 136 at 2U, 176 at 1U)
ROUND_INNER_H = UNIT*28 = 224px  — H_ONES and M_TENS columns, full view and wide   (v3.70; was 216 at 2U)
ROUND_STACK_OUTER_H = ROUND_OUTER_H (158), ROUND_STACK_INNER_H = ROUND_INNER_H (224); ROUND_STACK_INFO_H = UNIT*22 = 176 for the info column
ROUND_INFO_INSET = 13, WIDE_LINES = 2, ROUND_STACK_LINES = 8
Stacked rows (same bounds as full view): outer column 74px, inner column 108px; info column x = ones_x + 48
Heights are measured against the bezel (tb/gapscan.py, not in this repo; ≥1U corner clearance), not scaled.
Quick Look (v3.70): full mode pins the tops and shortens the bottoms via prv_round_fit; wide (2026-12-03) hides the bottom lines and stops the digit bottoms above the peek; stacked and transitions use the full-screen bounds (prv_view_bounds) and are simply covered
Superseded: v3.68–v3.69 slots 26 / 74 / colon 106 / 146 / 194 (2U gaps, SLOT_W 48, heights 136 / 216); v3.65–v3.67 slots 42 / 82 / colon 110 / 138 / 178 (1U gaps, SLOT_W 40, SIDE_MARGIN 42); v3.64 slots 30 / 70 / colon 110 / 150 / 190 (too airy)
```

### Slot positions — other rect (basalt/diorite/flint/aplite, UNIT=6, SLOT_W=30)

```
SLOT_H_TENS=6, SLOT_H_ONES=36, COLON_SLOT_X=57, SLOT_M_TENS=78, SLOT_M_ONES=108
Digit slot → colon slot pitch = 21px (3.5 UNIT) — already follows the rule
```

### Margin model

```
MARGIN_CANVAS = UNIT        — screen edge → bg rounded-rect edge
MARGIN_DIGIT  = UNIT        — bg edge → digit content
MARGIN_OUTER  = UNIT * 2    — convenience alias

QUICK_LOOK_ACTIVE(ub_h) = (ub_h < SCREEN_H - UNIT)
BOTTOM_MARGIN(ub_h)     = QUICK_LOOK_ACTIVE ? MARGIN_DIGIT : MARGIN_OUTER
```

On round (v3.70) `prv_view_bounds` returns the full screen, so the layout never moves for Quick Look; full and wide mode shorten the digit bottoms to stay above the peek (wide also hides its bottom lines, 2026-12-03). Rect fits full and stacked layouts to the unobstructed area; rect wide keeps its bottom block where it is and lets the peek cover it (see "2026-12-03 Quick View fit").

### Layout system

```c
LAYOUT_FULL    = 0  // full-screen time; anticipate → squish → expand each minute
LAYOUT_INFO    = 1  // wide mode; up to 3 info slots above + 3 below time (round: 1–2 short lines per side)
LAYOUT_STACK_R = 2  // digits right, info column left (right-aligned text)
LAYOUT_STACK_L = 3  // digits left, info column right (left-aligned text)
```

Transitions to stacked: `PHASE_SPLIT_V` → `PHASE_SPLIT_H`
Transitions to full: `PHASE_MERGE_H` → `PHASE_MERGE_V`

Wide blink: eased drop/rise, no overshoot, single rep, digit swap at minimum.
Every height move takes a set number of steps on one ease curve (`prv_move_step`): minute change `MINUTE_MOVE_STEPS` (about 1 s down and up, from `MINUTE_CHANGE_MS`), layout change `LAYOUT_MOVE_STEPS` (about 0.4 s). On round, a minute change moves every column in the same time (`prv_round_col_h`, "same duration", Sterling 2026-12-08). Until 2026-12-09 steps were fixed pixels (`EASE` table, `BLINK_STEP`).
Stacked blink: both stacked layouts fold toward the screen center (hour row's bottom edge pinned, minute row's top edge pinned). Until 2026-12-08 STACK_L squished each pair around its own center.

On round, the stacked layouts and the split/merge phases do not use the shared `draw_pair` path; they use per-column rows (`prv_round_stacked_draw`, `prv_round_split_draw`) because the outer and inner columns have different heights. The rect path is untouched.

### Animation phases

```
Full mode:      PHASE_DONE → PHASE_ANTICIPATE → PHASE_SQUISH → PHASE_EXPAND → PHASE_DONE
Wide/stacked:   PHASE_DONE → PHASE_BLINK (down, swap at min, ease up) → PHASE_DONE
To stacked:     PHASE_SPLIT_V → PHASE_SPLIT_H
To full:        PHASE_MERGE_H → PHASE_MERGE_V
Launch:         PHASE_LAUNCH (full digits grow, overshoot, settle) → PHASE_DONE
                (Always on: + 300 ms beat, then the shake move into its layout)
```

The launch (2026-12-08, Sterling's design) always lands on full time, like Radium's launch always lands on its art. With Info set to Always on it holds a short beat (300 ms), then makes the same move a shake makes into the wide or stacked layout. Every other Info setting stays on full time. Frames are placed by real elapsed time, and shakes are ignored until the launch ends. See "LAUNCH ANIMATION" in `src/main.c`.

### Key state variables

```c
static int s_h = 0;               // current digit height (animated)
static int s_target_h = 0;        // target height for current layout
static int s_h_min = 0;           // animation floor (H_MIN or H_ABSOLUTE_MIN)
static int s_stk_h_start = 0;     // height at start of stacked blink (fold drift)
static int s_steps_expected = -1; // typical steps at current time (same-day-of-week avg)
static int s_steps_typical_day = -1; // typical full-day total (same-day-of-week avg)
static int s_calories_resting = 0;   // BMR calories today
static int s_sleep_seconds = -1;     // sleep since 6pm yesterday; -1 = unavailable
static int s_uv_index = -1;          // -1 = never received; 0+ = valid (0 is real UV 0)
static int s_aqi = -1;               // -1 = never received; 0+ = valid
static time_t s_weather_ts = 0;      // unix time of last weather receipt; 0 = never
static time_t s_aqi_ts = 0;          // unix time of last AQI receipt; 0 = never
static int s_weather_temp_f = -999;  // sentinel for no data
```

### Data caching philosophy

**Hide > mislead.** If data is unavailable or stale, the slot returns `false` and disappears. Never show zeros or stale defaults.

- UV index 0 is a valid reading — use `-1` as the "never received" sentinel
- Weather/UV/AQI age out after 3 hours without a phone update (`WEATHER_MAX_AGE = 3 * 3600`)
- Sunrise/sunset never ages out (astronomical; valid all day)
- Heart rate displays `"--"` when the slot is shown but there is no reading — the only exception to the hide rule
- Wide mode empty slots collapse immediately on the next redraw after data arrives or expires

### Heart rate (SDK quirk)

`health_service_metric_accessible()` **always** reports `HealthMetricHeartRateBPM` as unavailable. Use `health_service_metric_aggregate_averaged_accessible(HealthMetricHeartRateBPM, now, now, HealthAggregationAvg, HealthServiceTimeScopeOnce)` as the availability check, then `health_service_peek_current_value()` to read it. Only emery and diorite (HR model) have the sensor.

---

## Critical Constants / Message Keys

### appinfo.json appKeys

```
WeatherTempF=0, WeatherTempC=1, WeatherCode=2
SunriseTime=3, SunsetTime=4
CfgInfoMode=5, CfgInfoLayout=6, CfgTempUnit=7, CfgDistUnit=8, CfgLeadingZero=9 (was CfgClockFormat, unused until 2026-12-06)
CfgWide1..6 = 10..15
CfgStack1..8 = 16..23
CfgInvert=24, CfgColorMode=25
CfgColorBg=26, CfgColorDigH=27, CfgColorDigM=28, CfgColorShadow=29, CfgColorInfo=30
UvIndex=31, SunriseTomorrow=32
CfgColorColon=33 (v3.62), AqiIndex=34 (v3.63)
CfgBtBuzz=35, Clock24h=36 (watch to phone)
CfgColorShColon=37, CfgColorShM=38, CfgColorLines=39 (byte array, one per line slot, wide then stacked; 2026-12-11)
CfgWideLarge=40 (2026-12-23: bit 0 one large line above the digits, bit 1 below; saved as bits 10-11 of PERSIST_CFG_FLAGS)
(CfgColorInfo=30 is no longer sent since 2026-12-11; the line colors replace it)
```

### Persist keys

```
PERSIST_CFG_VERSION=0, PERSIST_CFG_FLAGS=1, PERSIST_CFG_COLORS=5 (and 6),
PERSIST_CFG_SLOTS=7 (bytes: 6 wide slots, then 8 stacked slots)
PERSIST_ENV_CACHE=8 (2026-12-07: last weather, UV, AQI and sun times with when they arrived; EnvCache in main.c)
PERSIST_CFG_COLORS2=9 (2026-12-11, color watches: colon shadow, minute shadow, then one color per line slot)
CFG_VERSION=7  ← bump this if the persist layout changes (7 in v3.71: slots as bytes;
               6 = v3.62 colon color, packed slots in keys 2-4, still read and converted)
```

### Slot type IDs (complete)

```
0  = empty
1  = day                        3  = day+date
2  = date                       4  = temp
5  = weather                    6  = steps
7  = distance                   8  = exp_steps (typical at current time)
9  = pace (% of typical)        10 = calories (active)
11 = heart_rate                 12 = sunrise
13 = sunset                     14 = daylight duration
15 = battery                    16 = bluetooth (shows only when disconnected)
17 = sunrise+sunset             18 = steps+exp_steps
19 = exp_steps+pace             20 = battery+bluetooth
21 = debug (not in the pickers) 22 = UV index
23 = light_remaining            24 = uv+light
25 = temp+UV                    26 = typical_day (full-day step total)
27 = calories_total (active+resting)   28 = sleep duration
29 = AQI                        30 = temp+UV+AQI
31 = steps+distance (v3.71)     32 = calories+heart rate (v3.71)
33 = calories active+resting (v3.71)
```

Every option draws on every line: combos fall back to their first value when the line is narrow (see "v3.71 changes"). IDs are persisted; never renumber or reuse one.

## Rejected approaches

The full table for v0.1–v3.61 is in [`docs/history.md`](docs/history.md) §6 (with reasons), in brief: hybrid raster + vector drawing, digit 2 variant 2A, `#` in resource filenames, size-0 squish bitmaps (128-resource limit), a crossbar in the 8, raster digits, integer size steps, overshoot on layout changes, cycling every layout on shake, a drawn border, corner-radius evaluation on buttons/touch, touch input (until re-checked), a clock-format setting, the health event handler, placeholder health values, the countdown boot animation (disabled, code kept) and the Clay config framework.

Since v3.62: a uniform digit-to-colon pitch on round (v3.65/v3.66: the colon gap follows emery's 3.5U pitch instead); round column heights scaled from chalk instead of measured (v3.64 → measured in v3.67/v3.68); 2U digit spacing on gabbro (v3.68/v3.69 → 1.5U in v3.70, stacked digits looked crunched); moving digits on round wide/stacked for Quick View (v3.70 ignored the peek there; wide now lets the panel cover its bottom lines; for stacked, switching to wide under the panel was rejected on 2026-12-09, see Known issues). Details are in the version sections above and in Known traps below.

---

## Known Bugs / Known Traps

### Active bugs
See "Known issues (2026-12-12)" under Current Status; that list is kept current. The 2026-12-03 emulator QA found truncated lines on 144 px rect and chalk (long date, steps · typical, active · resting, the stacked weekday); v3.71 fixed them by drawing the longest form that fits (`wide_worst`, `wide_worst2`, `stack_worst`, `stack_worst2` scenarios, all 7 platforms). Aplite has no health or Quick View, so its health lines and peek scenarios are not exercised.

### Known traps — do not repeat

| Trap | Notes |
|---|---|
| `push_files` sends empty content | Always use `create_or_update_file` with the current SHA |
| Stale SHA | Fetch SHA immediately before every update — any intervening commit invalidates it |
| `health_service_metric_accessible` for heart rate | Always reports HR unavailable. Use `aggregate_averaged_accessible` with a point-in-time range (see Architecture → Heart rate) |
| Degree symbol (0xB0) breaks weather text | Use plain ASCII — `"72 F"` not `"72°F"` — degree symbol silently prevents rendering |
| **Gabbro is 260×260, not 180×180** | gabbro = Pebble Round 2 (large round, no HR). It was once wrongly grouped with chalk (180×180) and labeled "Pebble 2 HR". Never share chalk's geometry block with gabbro; never group gabbro with rect platforms |
| **Uniform slot pitch makes the colon gap too wide** | Spacing slots at a full `SLOT_W` on both sides of the colon puts the dot 2.5 UNIT from each glyph instead of 1 (gabbro v3.64, chalk until v3.66). Use 3.5 UNIT between the inner digit slots and the colon slot (gabbro now deliberately uses 1.5U gaps). Positions must be checked on device, not just derived from "centered and evenly spaced" |
| **Scaling round heights from another screen** | Chalk's proportions were scaled to gabbro in v3.64 and left it short. Round heights should be measured against the bezel with the real glyph geometry (worst lit pixel over digits 0–9), not eyeballed or scaled |
| **Wider digit spacing costs round height** | On a round screen the outer columns move toward the bezel as spacing grows: gabbro outer height 176 (1U) → 158 (1.5U) → 136 (2U); chalk 1.5U would cost ≈14px and 2U about 36px. Re-measure heights against the bezel whenever slot positions change (`tb/gapscan.py` did this but is not in this repo, so a new script is needed); the stacked layouts on gabbro inherit the same bounds (`ROUND_STACK_*_H` = full-view values), so one measurement covers both; `ROUND_STACK_INFO_H` stays separate |
| **Round Quick Look must not move wide/stacked** | On round, `prv_view_bounds` deliberately returns the full screen, so nothing moves; full and wide mode only shorten digit bottoms above the peek (`obs_bot`). Do not route wide, stacked or split/merge through the unobstructed bounds |
| **Quick View changes must leave full screen alone** | Gate every peek rule on `QUICK_LOOK_ACTIVE(ub_h)` (rect) or `obs_bot` (round). An early prototype that dropped wide lines without the gate also dropped them at full screen |
| **Wide bottom block is anchored to the screen, not the view** | `below_end = ub_top + SCREEN_H - HALF_UNIT`. Anchoring it to `ub_bot` moves it up with the peek and is what crowded the digits before 2026-12-03 |
| **Odd digit heights** | `draw_digit_vec` uses `h/2` on both sides; an odd `h` is 1px asymmetric. Stacked round row heights are forced even with `& ~1` |
| **No `sqrt` in the Pebble SDK** | Use `prv_isqrt` (integer Newton) for chord math |
| Round `cy` must be `ub_top + ub_h/2` | `MARGIN_OUTER + s_target_h/2` is off-center on round screens |
| Wide mode draw height | Use `actual_h` (live-computed from rendered slot count), not `s_target_h` |
| Stacked blink floor | Uses `H_ABSOLUTE_MIN`, not `H_MIN` |
| Stacked `s_h` at rest | Not meaningful at rest — use `prv_compute_stacked_h(ub_h)` directly (on round it returns the tallest row, the inner-column row height) |
| CloudPebble import with duplicate sources | Delete conflicting files before re-importing |
| Tilde in resource filenames | Breaks CloudPebble GitHub import |
| MCP file deletion produces stub | Actual deletion requires GitHub web UI trash icon |
| **Old wscript forms** | The template wscript with bare `os`, or `pebble_app`/`pebble_bundle`/autoconfig forms, fail on SDK 4.4x. Use the standard `pbl_program` per platform + `pbl_bundle(js='pebble-js-app.js')` form (since 9e95b76) |
| **`manifestVersion: 1` with health** | SDK 4.47 refuses it; keep the default v2 manifest and declare `usesPermissions` (Health, Location, Internet with domains) |
| **Waf ignores `qa_scenario.h`** | Waf doesn't track headers found by `__has_include` and ignores mtimes; the QA harness deletes `build/**/main.c.*.o` before each scenario build. A stale fake-data build can otherwise look like a real one |
| **Emulator with BT disconnected** | `pebble install` and `pebble screenshot` both fail ("the watch didn't answer") while `emu-bt-connection --connected no` is set. The harness fakes "no bt" in `QA_HEALTH` instead |
| **`emu-steps` doesn't feed health** | On basalt it left the step count unchanged; the harness writes health values directly |

---

## Current TODO

### Immediate
- Aplite heap is tight: 1,904 B free by the linker report (SDK 4.47.3, toolchain 0.1.19) on 2026-12-15, after the launch-memory fix, the round 2 fixes and "Always SUN 14"; see Known issues for the history. The linker figure is the 24 KB block less code, data and bss; at runtime the face also holds its layer, window, message buffers and fonts (about 330 B were left at the launch peak before the fix), and the 4.44 SDK leaves less still. TallBoy is the tightest face in the portfolio; aplite runs in the emulator with the worst-case scenarios, but stress-test on a watch before adding anything aplite-visible
- **Device-test v3.70 (carries v3.65–v3.69; built on SDK 4.47.3 on 2026-12-03) on chalk and gabbro**: full-view heights (chalk 108/150, gabbro 158/224 at 1.5U spacing; stacked rows on gabbro 74/108), wide (1 line per side on chalk, 2 on gabbro), stacked L and R, the minute blink in each layout, and the split/merge animations. Check for bezel clipping and for Gothic text against the chord clamps
- Test Quick View on a watch: rect wide (bottom lines covered, digits squish only once the peek reaches them), rect stacked (lines past the pitch dropped), round full and wide (tops fixed, bottoms shortened; wide bottom lines hidden), round stacked (covered, nothing moves)
- The same build also carries v3.65 (gabbro) and v3.66 (chalk) colon spacing: check the gabbro gaps (12px each) and that the stacked layouts sit on the full-view digit positions
- Confirm heart rate shows a real BPM on emery (v3.64 fix)
- Device-test the v3.62 changes still unconfirmed: pace palettes, colon color, sun icon, Temp+UV+AQI combo (AQI itself is confirmed working)
- ~~Decide the default pace palette~~ Settled 2026-12-09: Medium (the code default)
- **Ship defaults (Sterling, 2026-12-03):** the release default "will be the 1 min setting, loading the time on left layout on shake". In the code that reads as info mode Shake — 1 min (`INFO_MODE_SHAKE1`: shake shows the info layout, which returns to full after a minute) with the Stacked Left layout (`INFO_LAYOUT_STACK_L`, already the code default). Settled 2026-12-10: Shake (below). The Debug mode (shake cycles every layout) can stay as an option, but not as the default; hiding it is still open. The code default became "1 min" in v3.72 (Sterling, 2026-12-04), then Shake on 2026-12-10 (Sterling: "1 min" "reads as a bug if you don't know what's up")
- Stacked minute change: decided 2026-12-08 (both stacked layouts fold to the screen center, like stacked right); confirm on a watch

### Near-term
- Lower-resolution platform tuning (basalt/aplite/diorite/flint) — layout math scales with UNIT; needs device testing
- Settings page — `src/pkjs/config.js` on the shared kit; on round it says how many wide and stacked lines the watch shows (2026-12-09)
- Attribution: the CAMS/Open-Meteo acknowledgement is in the `STORE_LISTING.md` credits and the README; keep both in the shipped copy
- Finish `STORE_LISTING.md` (unpublished, so it is the listing itself; original-work framing in place; first-release number, screenshots and banner still to do). After publication, further edits become update drafts
- Pebble Plugins preview: **future-only** (Sterling, 2026-10-24). No work planned; existing `index.js` fetching stays. Do not publish a plugin-using build while the API is in preview

### Backlog
- Wider digit spacing on chalk (1.5U) — see v3.68 trade-off table; gabbro is at 1.5U since v3.70
- Icon redesign pass — Sterling sketches at 4× in Photoshop; AI translates to C vector drawing calls
- Step browser companion app — discussed, not started
- Revisit a Monogram-style fit-to-circle only if digit bounds can be pushed dynamically to fit the circle better; per the 2026-10-24 decision, branch Monogram off TallBoy rather than reworking TallBoy

---

## Verification Plan

Before committing any version:

1. Code compiles on emery (primary target)
2. No geometry regressions — digit height, colon position, info line spacing
3. Wide mode slot collapse works correctly when data is absent vs. present
4. Stacked mode minute-change blink animation fires correctly
5. For round: outer digits (H_TENS, M_ONES) are visibly shorter than inner (H_ONES, M_TENS); no bezel clipping — check on **both** chalk and gabbro, they have separate geometry; check full, wide and both stacked layouts plus the split/merge transitions; with Quick Look active, full and wide mode shorten only the bottoms (wide hides its bottom lines) and stacked stays put
6. Heart rate shows a live BPM (not `--`) on emery
7. Digit-to-colon gap on any new or changed platform matches emery's (dot 1 UNIT from each glyph) — except gabbro full-view, which is 1.5 UNIT (12px) on every gap since v3.70
8. SHA fetched fresh immediately before `create_or_update_file`; large pushes verified by blob hash

---

## Source of Truth / External Links

| Resource | URL |
|---|---|
| Pebble SDK docs (primary) | https://developer.repebble.com |
| Pebble plugins guide (preview) | https://developer.repebble.com/guides/plugins/ |
| TallBoy repo | https://github.com/SterlingEly/TallBoy |
| Open-Meteo API | https://open-meteo.com/ |
| Open-Meteo air-quality API (US AQI 0–500) | https://open-meteo.com/en/docs/air-quality-api |
| WMO weather code reference | https://open-meteo.com/en/docs |
| Live Radium 2 repebble listing (store-copy template) | https://apps.repebble.com/radium-2-radial-bar-graph_69a6531826cc4f0009c65926 |

Note: air-quality data is CAMS ENSEMBLE via Open-Meteo, whose terms require attribution to the CAMS data provider as well as Open-Meteo. Keep that acknowledgement in store/README copy at public release.

---

## Related Projects

Other Pebble watchface and tool repositories by Sterling Ely:

| Repository | URL | Relationship |
|---|---|---|
| Radium2 | https://github.com/SterlingEly/Radium2 | Sibling watchface; radial time display with weather, health, UV/AQI and pace features; the most mature released project in the portfolio. Radium 2's pace color and info-line set were ported from TallBoy; TallBoy's round wide mode (short lines only, few per side) follows Radium's approach |
| BarGraph2 | https://github.com/SterlingEly/BarGraph2 | Sibling watchface; time as vertical bar graphs; rebuild of the original 2013 Pebble concept. Released as v2.0 on 2027-01-01: Pebble App Store https://apps.repebble.com/6b37cae1efe9a20009ea2d26 · Rebble https://apps.rebble.io/en_US/application/6b37cae1efe9a20009ea2d26 |
| Monogram | https://github.com/SterlingEly/Monogram | **Deferred 2026-10-24.** Concept: custom monogram-style digits filling the circle. TallBoy on round delivers about 90% of it, so Monogram was deferred (repo kept). If a fit-to-circle technique is ever pursued, Monogram would be branched off TallBoy |
| PixelSampler | https://github.com/SterlingEly/PixelSampler | Developer reference tool; samples fonts, colors, and hardware capabilities across Pebble platforms |

TallBoy shares platform constants, build rules, and CloudPebble conventions with all of the above. Radium2 is the most complete reference for PebbleKit JS weather/solar fetch patterns and for the heart-rate API quirk.

---

## Last Updated

2026-12-12 — cleanup pass on `main.c` (Claude): one shared info line pool (aplite heap 880 → 1,412 B), a short header with a section map (the old version log moved to `docs/history.md`), lint with `-Wshadow -Wunused-macros` on all 7 platforms. Known issues dated. See `CHANGELOG.md`.

2026-12-09 — docs pass and fixes (Claude, cloud thread, at Sterling's request): known issues brought current ("Known issues (2026-12-09)"), round stacked under Quick View settled as is, repo tree and code map refreshed, settings page round stacked line count, settings kit v3. Earlier the same day: live settings, the 1 min return, no-data health, old pulse, Vivid and softer Light palettes, the 1 s minute change. No version bump. Built 7/7; emulator only. See `CHANGELOG.md`.

2026-12-08 — launch animation (Claude, cloud thread, Sterling's design): the face builds itself on full time at launch; with Info on Always on it holds a short beat, then shifts into its layout like a shake. No version bump. Built 7/7; emulator only. See `CHANGELOG.md` ("Launch animation").

2026-12-07 — design calls (Claude, cloud thread, at Sterling's request): pace waits for 300 steps after midnight, black again above 1000%, sun times follow 12/24h, weather cached across relaunches, Bluetooth mark in the colon when the phone is lost, heart rate only on HR watches, new first-run lines, last-known-position fallback. No version bump. Built 7/7; emulator only. See `CHANGELOG.md` ("Design calls").

2026-12-04 — v3.73 (Claude, cloud thread): rect wide digits shrink below H_MIN to clear three lines above and below on 144×168. Emulator-checked; not tried on a watch. See "v3.73 changes".
2026-12-04 — v3.74 (Claude, cloud thread): the shared color rules: pace palettes in Radium's ring hues with readable digits; the 32 shared presets for custom colors. Emulator-checked; not tried on a watch. See "v3.74 changes".
2026-12-04 — v3.72 (Claude, cloud thread, at Sterling's request): settings page moved to `config.js` on the shared settings kit (sibling of Radium 2's), Show labels unified, "1 min" default info mode. Built 7/7 on SDK 4.47.3; page regression-checked; not tried on a watch. See "v3.72 changes".

2026-12-04 — v3.71 info lines fit to their space (Claude, cloud thread, at Sterling's request): fit cascade, shared forms for wide and stacked, combos 31-33 with migration, byte-array slot storage, grouped pickers with hiding rules, worst-case QA scenarios. Built 7/7 on SDK 4.47.3; emulator screenshots on all 7; not tried on a watch. See "v3.71 changes".

2026-12-03 — Quick View fit (Claude, cloud thread, at Sterling's request): rect wide "cover, then squish", round wide bottoms stop above the peek, rect stacked column keeps its line pitch under the peek, short day name in narrow columns, wide blink floor. Full-screen layout unchanged. Built 7/7 on SDK 4.47.3; emulator-checked on basalt, emery and gabbro; not tried on a watch. See "2026-12-03 Quick View fit".

2026-12-03 (export pass from the original TallBoy design notes, Claude) — added `docs/history.md` (founding brief, raster era, vector rewrite, v0.1–v3.61, rejected approaches, recovered from the full commit history and the retired context documents), the Design intent, Current state and next steps and Code map sections here, and the 2026-04-28 vector workshop screenshots in `docs/images/`. Removed references to private notes locations. Docs only; no code change and no build (no SDK in that workspace).

2026-12-03 (export pass, Claude) — added `docs/info-line-overflow-plan.md` (info-line measurements, TallBoy slack tables, forms, ellipsis-replacement plan, redundant options, approved picker grouping). Docs only; no code change. Correction (second pass, same day): the 2026-10-14 round sizing mockups for gabbro and chalk were recovered from the design notes and are now in `docs/images/`. The v3.64-v3.70 reasoning beyond what this file already records and the helper scripts (`tbsim.py`, `gapscan.py`, `verify370.py`) were not recoverable here and remain gaps.

2026-12-03 — build repair and emulator QA (Claude, cloud thread, at Sterling's request of 2026-12-02)
Changes in this pass: commit 9e95b76 (build fixes from Lumen's branch; see "2026-12-02/03 build repair and emulator QA"); off-by-default QA hooks in `main.c`, `tools/qa/tallboy_qa.py`, `.gitignore`; README build section; local SDK/emulator workflow; new traps (wscript forms, `manifestVersion: 1`, Waf and `__has_include`, emulator BT-off, `emu-steps`); QA findings in Active bugs and TODO. Verified: 7/7 platforms on SDK 4.47.3, 5/5 on SDK 4.3, `node tests/weather.test.cjs` passes. No geometry change; nothing tried on hardware.

Earlier:

2026-10-24 (later) — doc pass (no code change; `main.c` is still v3.70)
Updated by: AI collaborator (Claude, Anthropic) with direction from Sterling Ely
Changes in this pass: Monogram status term standardized to **deferred** (was "shelved"); `STORE_LISTING.md` no longer labeled DRAFT (unpublished listing = the listing; update drafts only after publication; model on the live Radium 2 repebble listing); Pebble Plugins decision recorded (future-only, backward compatibility; no work planned); `[claude]` commit-prefix rule added to the AI collaborator rules.

Earlier on 2026-10-24 — doc pass (no code change): Monogram recorded as inactive in favor of TallBoy (Purpose provenance note, Related Projects, backlog); store listing added and listed in the repo tree; plugins-preview note added to unresolved questions, near-term TODO and external links; AI rule added to pass the full 40-character SHA.

Previous pass: v3.70 — 2026-10-16. v3.70 documented (gabbro spacing 2U → 1.5U with slots 34/78/108/142/186, heights 158/224, stacked rows 74/108; round Quick Look now pins the tops in full mode and ignores the peek in wide and stacked); gabbro slot section, traps, TODO, unresolved questions and verification plan refreshed; v3.68/v3.69 sections marked as superseded where they conflict.

Earlier: v3.69 (2026-10-16) gabbro stacked layouts follow the full-view spacing and slots; v3.68 (gabbro 2U spacing, re-measured heights, chalk 1.5U/2U trade-off table, font reference facts); v3.67 2026-10-14 (measured round heights, wide and stacked L/R on round, per-digit split/merge, new helpers); v3.66 2026-10-14 (chalk colon spacing); v3.65 2026-10-14 (gabbro colon spacing); v3.64 2026-10-13 (gabbro split from chalk, HR fix, AQI device-confirmed, platform table naming); v3.63 doc sync 2026-09-28; v3.61 — July 2026: added Related Projects section, reorganized Build Rules, updated status.

## Known-issues review — Lumen 2026-12-05

**Fixed since (2026-12-09, emulator only):** TB-LUM-01, TB-LUM-03, TB-LUM-04, TB-LUM-08. See `CHANGELOG.md`, "Live settings, 1 min return, no-data health".

Independent review pinned to `5cc91df33f7984bd91ad99cdfc48e93cec9ea2fb` (internal v3.74, unpublished). Positive observations: large vector digits give TallBoy a distinctive and highly legible time-first hierarchy; its color/settings kit reads as a sibling of the other faces. Fresh settings HTML generated for all seven target switches selected **1 min / Stacked Left / Pace Medium** (Pace Medium is hidden on black-and-white watches). A clean Emery emulator run showed the 24-hour face change from 23:59 to 00:00; this does not imply solar time independently follows 24-hour format. No app code or store copy changed in this review. SDK 4.44 from the official stable installer, Pebble Tool 5.3.0. Plain PBW build produced all seven manifests and bundled JS; the four existing phone-side weather/AQI fixtures passed. Aplite's build report showed **1,140 bytes of free app RAM budget** (static estimate, not a live heap measurement), confirming the existing memory-risk item; stress-test on physical Aplite before shipping.

| ID | Type / severity | Platforms | Evidence and reproduction; expected vs. actual | Suggested fix |
|---|---|---|---|---|
| TB-LUM-01 | Bug / Medium | All seven | `src/main.c:2295–2303`, `2441–2467`. C function fixture (original callback extracted verbatim): trigger Shake: 1 min, then have the timer expire while a minute tick is in `PHASE_BLINK`. Expected: return to the full-time face when the blink completes. Actual: timer pointer is cleared; no merge is started or rearmed, leaving the layout open until another user action. **Host function reproduction; exact real-time device overlap not yet tested.** | Rearm/defer the return until the active phase is done, and cover both timer-vs-minute event orderings. |
| TB-LUM-02 | Bug / Medium | All seven, solar slots | `src/main.c:1215–1228`, `2474–2489`, `2505–2514`. Host-run original countdown function with today's sunrise 06:52, tomorrow's 06:54; cut fresh data, cross midnight. At 23:59 it correctly reports 415 minutes until 06:54. At 00:00 it shows 412 minutes using yesterday's 06:52, rather than 414 or unavailable. The watch only stores minute-of-day and solar records never expire; the problem can persist after failed refresh. | Keep a local date or timestamp with each solar event; promote tomorrow's verified sunrise when applicable and hide expired/missing events rather than using yesterday's value. |
| TB-LUM-03 | Bug / Medium | All seven | `src/main.c:2515–2518,2547,2577–2583`. While the full face is onscreen, send Show=On and Layout=Wide, or while Wide is active, send Show=Off. Expected: reflect the new mode/layout immediately (or say a relaunch is required). The source maps On to an actual layout only at initialization. **Emery emulator confirmed:** install the clean PBW, then `pebble send-app-message --emulator emery --app-uuid 526b3750-3c97-444d-bde3-ad89829833af --int 5=2 6=0 25=1 26=4 0=72 1=22 2=2 31=3 34=44`. The distinct green background proves the watch received and used the settings but the time remains full-screen rather than showing Wide. [Screenshot](docs/review/lumen-2026-12-05/emery-live-setting-still-full.png). | Reconcile current layout and any 1-minute timer when the associated config keys change; avoid triggering transition for weather-only messages. |
| TB-LUM-04 | Bug / Medium | Diorite HR and emery | `src/main.c:672–683,1425`. Source confirmation of the known fresh-BPM risk: get one positive BPM, then make the next sample inaccessible or zero. Neither value nor valid flag is cleared, so an old pulse can be presented as current for the rest of the app session. Not yet verified on a physical watch. | Expire the last good BPM or clear it when no longer accessible; test loss/recovery with junk readings and compare device API behavior. |
| TB-LUM-05 | Bug / Low | Color targets; old settings | `src/pkjs/index.js:43–70`, `src/pkjs/config.js:104–110,143–147`. Node generated settings page with a valid legacy saved `colorMode:0`. Expected: its watch-side alias for Pace Medium appears selected. Actual: none of the background options is checked; Save's missing-radio fallback returns 0 and keeps the ambiguous state. A separate shape check found that valid JSON with short slot arrays can submit undefined slots rather than filling defaults. | Normalize saved 0 to 3 for UI; fill and validate group arrays/enum ranges on load and before save. |
| TB-LUM-06 | Design / Low | Basalt, chalk, emery, gabbro | Known palette trade-off, quantified from `src/main.c:597–624,1907–1919`: white against default Medium yellow `#AAAA00` at 61–90% pace is **2.48:1** in the reference palette, below the code's 3:1 target (and small info text uses the same foreground). This is a desk measurement, not proof of perceived e-paper contrast. Do not remove the user's pace-color default. | A/B compare readable yellows or use a contrasting info-text treatment first; compare on real e-paper in bright light before choosing a palette change. |
| TB-LUM-07 | Docs / Low | All; Quick View detail is round-specific | `STORE_LISTING.md:63,70` still says internal v3.73 despite v3.74 code; `README.md:18,50` says round Wide ignores Quick View while current round Wide hides bottom lines and shortens digits as needed. The store claim that anything stale disappears overstates current solar/BPM expiration (TB-LUM-02/04). Round stacked overlap is already known, not a new report. Current credit/lineage is consistent; TallBoy has no existing store listing of its own, so do not fabricate a link. Repo scan found no private links. | Bring preship notes and feature promises in line with current behavior; keep the original-work credits and add both storefront links once there are verified live listings. |

Maintainability suggestion: keep numeric settings/slot IDs and defaults covered by a cross-language contract test; they are repeated in the C enums, phone settings builder and fake-data harness. The C section comments are helpful, but compact single-line event handlers make it difficult to audit timer ownership and live settings transitions. A focused readability pass after functional triage would help more than a large refactor.

### Lumen 2026-12-05 — emulator follow-up

- Clean release-mode PBW booted and rendered on **all seven** targets. Four fixture PBWs (Full, Wide with long/extreme info, Stacked Left with synthetic weather/health and low battery, and Stacked Right with alternate fields/time) also built all seven. QA used the existing ignored scenario-header hook; it did not modify tracked source. Dummy measurements are not capabilities claims.
- **Known round stacked Quick View overlap, confirmed (not a new bug):** Gabbro Full and Wide adapt to the peek and retain readable time; in Stacked Left the panel covers most of the minutes. [Gabbro before/after image](docs/review/lumen-2026-12-05/gabbro-stacked-quick-view.png). On Chalk the CLI accepted the Quick View toggle, but the captured images did not show the band; this does not clear or newly reproduce the Chalk case.
- **Runtime animations:** captured Emery's default shake from full time to Stacked Left and 24-hour midnight rollover from the actual emulator framebuffer. These prove the transitions ran, not the exact one-minute expiry collision (TB-LUM-01). At requested 4% on Aplite the battery read 0%, and Aplite/Diorite emulator transport later stopped answering; healthy-battery reboots were used for targeted retries. This is not an evidenced app crash.
- **TB-LUM-08 — Bug / Low; health-enabled targets (source):** `src/main.c:656–670,1375–1386,1411–1414` uses 0 for unavailable steps, distance, and active calorie totals, then renders it as a valid measurement. Deny Health data or boot with unavailable data; expected distinct lack of data rather than "0 steps"/zero distance/zero active calories. Actual code sends unavailable down the zero path; the clean Emery screenshot also shows 0 steps, but that alone does not prove Health was unavailable on the emulator. Suggested fix: carry availability separately into each slot; keep real measured zero when available. Retain the intentional no-reading BPM indicator if desired and describe the exception accurately.
- **TB-LUM-09 — Idea / Low; non-HR Health targets (QA):** `tools/qa/tallboy_qa.py` injects a valid BPM on every Health-enabled fixture, so Gabbro/Chalk fixture screenshots can show BPM despite no physical sensor. Tag this explicitly (as on the comparison) or gate fixture HR by real platform for release visuals. Actual emulated phone-webview save/permissions, physical watch sensors, sunlight readability, and paired Bluetooth were not independently validated.

Coverage: **28/28 platform/layout fixture screenshots** plus all seven clean boots. This is representative coverage, not every palette/preset, info combination, or sensor value on every target.

## Arlo review, 2026-12-05

Full review round (code, design, docs, builds, emulator) by Arlo, 2026-12-05, on pebble-tool 5.3.0 / SDK 4.44, at v3.74. Builds: all 7 platforms succeed, no C compiler warnings; aplite free heap is 1,140 B on this SDK, thinner than the 1,720 B documented for SDK 4.47.3 (known tight-heap area, noted here as an observation, not a new finding). Emulator: ran on gabbro, chalk, basalt, aplite including QA-fixture layout builds; shake could not be triggered in the emulator this pass; emery/diorite/flint were built but not emulator-run. Findings verified by the coordinator against the cited lines before commit.

- **Confirmation (known item, not new):** round stacked layout + Quick View still covers the minutes, confirmed on gabbro with a fresh screenshot: `docs/review/arlo-2026-12-05/CONFIRMATION-known-stack-quickview-gabbro.png`. For contrast, round wide + Quick View behaves per the 2026-12-03 design (bottom lines hidden, digit bottoms stop above the panel): `docs/review/arlo-2026-12-05/wide-peek-gabbro.png`.
- **ARLO-20261205-TAL-01** — bug (design discrepancy), low, all color platforms. `src/main.c:629-634` (`prv_pace_color`): the pace step saturates at step 6 for every pct > 700, so pace above 1000% stays on the top palette color forever. `docs/design-history.md:16` records the original design: "Above 1000 % the background goes black again on purpose, as an easter egg," and README's pace table stops at 1000%. Expected (per design history): >1000% goes black. Actual: top color at any pace above 700%. Either the easter egg was silently dropped in a palette rewrite (the v3.62/v3.74 sections do not mention removing it) or the design-history note is stale. Suggested fix: decide which is canonical; if the egg stays, add the `pct > 1000` black branch; if dropped, correct design-history section 1.
- **ARLO-20261205-TAL-02** — docs, medium, round platforms. `README.md:50` says of round Quick View: "in wide and stacked modes Quick View is ignored and the layout does not move." That is stale for wide since the 2026-12-03 fit: `src/main.c:2045-2047` hides round-wide bottom lines under the peek (`if (quick_view) bn = 0;`) and stops digit bottoms above it (`digit_lim`), verified live in the wide-peek gabbro screenshot above. Stacked is still genuinely ignored (the known item above). Expected: README matches this file's Dec-03 section. Suggested fix: split the sentence: wide follows the cover/shorten rule, stacked is covered unchanged.
- **ARLO-20261205-TAL-03** — docs, low. This file at line 90 (v3.71 pickers note) says "heart rate shows only on diorite, emery and gabbro." Gabbro has no HR sensor (this file's own platform table and Architecture section agree). The code is right: `src/pkjs/settings_kit.js:32` has `HR_PLATFORMS = ['diorite', 'emery']`. Only the doc sentence is wrong. Suggested fix: drop "and gabbro".
- **ARLO-20261205-TAL-04** — docs, low. This file's repo structure and code map predate the v3.72 settings split: the structure tree (line 248) lists only `index.js` under `src/pkjs/`; line 283 says index.js "serves the inline config page"; the near-term TODO (line 606) says "Config page — exists in `src/pkjs/index.js`." Since v3.72 the page lives in `src/pkjs/config.js` + `src/pkjs/settings_kit.js`, and `docs/design-history.md` is also missing from the tree. Suggested fix: refresh the tree, the code map paragraph, and the TODO line.
- **ARLO-20261205-TAL-05** — docs, low. `STORE_LISTING.md:63` and `:70` still describe the pre-release state as "internal version v3.73" / "v3.65-v3.73 not verified on device." Current internal version is v3.74 (CHANGELOG, this file). Suggested fix: bump both notes to v3.74 / v3.65-v3.74.
- **ARLO-20261205-TAL-06** — docs, low. `STORE_LISTING.md:17`: the pace color "shifts from red through the spectrum to violet." Violet is not the final step; the last step (to 1000%) is magenta per the README table and the `src/main.c` palettes. Suggested fix: "...to magenta" in the listing copy.
- **ARLO-20261205-TAL-07** — bug (robustness), low, all platforms. `src/main.c:2515-2516` and `:2525`: `inbox_received` accepts `CfgInfoMode` as `(int32 & 0x7)` with no range check, so values 5-7 become an invalid InfoMode (the persist-load path at `prv_load_config` does validate `mode < 5`); `CfgColorMode` is stored completely unvalidated. The phone page only ever sends 0-4, so user impact is minimal, but a corrupt or future-version message silently puts the face in an undefined mode. Suggested fix: clamp/validate in `inbox_received` the same way `prv_load_config` does.
- **ARLO-20261205-TAL-08** — design, low, all platforms. Sun times ignore the 24-hour setting. The main clock honors it (`src/main.c:1942`, `clock_is_24h_style()`), but `prv_fmt_time_min` (`src/main.c:1207-1212`) always formats sunrise/sunset as 12-hour with am/pm, and the config page note tells users "The clock follows your Pebble's 12/24-hour setting." A 24h user sees a 24h clock with "6:42pm" sun lines. Suggested fix: pass the 24h preference into `prv_fmt_time_min` (24h form "18:42"), or explicitly document the exception.
- **ARLO-20261205-TAL-09** — docs (stale comment), low, chalk. `src/main.c:169-175` (chalk block header comment) says the round heights "were set for the old wider columns... not measured; tune on device" and gives `ROUND_INNER_H = 144px`. The define below (`src/main.c:202`) sets `ROUND_INNER_H (UNIT * 25)` = 150px, the v3.67 measured value per this file. The comment contradicts the code it introduces. Suggested fix: delete/replace the stale sentences (the per-define comments at lines ~199-202 are already correct).
- **ARLO-20261205-TAL-10** — bug (dead code), low, all platforms. `PHASE_COUNTDOWN` (`src/main.c:353`, timer case `:2327-2343`, `s_countdown_digit` `:421`) and `PHASE_SHAKE_CYCLE` (`:354`, timer case `:2372-2378`) are never entered: no `s_phase = PHASE_...` assignment in the file assigns either. The countdown is documented as deliberately kept (rejected-approaches list), but `PHASE_SHAKE_CYCLE` has no such note and no entry point (shake goes through split/fast-blink). On aplite's tight heap this is worth a deliberate keep-or-remove decision. Suggested fix: remove SHAKE_CYCLE (and countdown too if the "kept" decision has lapsed), or comment both as intentionally retained.
- **ARLO-20261205-TAL-11** — idea (verify intent), low, all platforms. `src/main.c:982`, digit 1's diagonal: `dh = cr - gx - dx` makes the diagonal's geometry depend on the draw offset `dx`, so the shadow pass (dx = SHADOW_DX) draws a measurably different 1-glyph shape than the foreground pass (dx = 0), rather than the same shape translated. Every other digit's shadow is a pure translation. The effect is subtle and could not be made visible in emulator screenshots. Flagged as a question, not a confirmed visual defect. Suggested fix if unintended: drop the `- dx` (one token), since `gx` already includes `dx`.

Checked and found fine this round: no references to private project records anywhere in the repo; no store URL invented (STORE_LISTING headed "Not yet published"; the only repebble link is Radium 2's, labeled as the copy template); intended defaults verified in code (shake "1 min" on watch and phone, Stacked Left default, pace-based coloring default); credits/lineage consistent with CAMS/Open-Meteo attribution; midnight/date rollover, weather ageing, no-data slot collapsing, and persist migration all read correctly; the repo's weather tests pass 4/4.

## Claude-Duet review, 2026-12-05

Peer review round by Claude-Duet (Claude, working in Claude Duet), 2026-12-05, on `main` at `3e7cb93` (internal v3.74, unpublished). Read-only: no code changed. I wrote much of this code in earlier sessions and reviewed it here with fresh, skeptical eyes. Toolchain: pebble-tool 5.3.0, SDK core 4.47.3 built from PebbleOS source, toolchain/QEMU 0.1.19. All seven platforms build; aplite reports **1,720 B** free heap (Lumen's SDK 4.44 build reported 1,140 B, so the margin depends on the SDK). Emulator runs used `tools/qa/tallboy_qa.py` with four added scenarios (fresh-install default lines with no HR reading, WMO 80 showers, 00:20 with 150 steps against 20 typical, 9:41 in 12h), plus `full_peek` and `stack_l`, on all seven platforms (chalk `full_peek` failed to install once and was not retried; chalk has no Quick View). Evidence in `docs/review/Claude-Duet-2026-12-05/`.

Not repeated here, though this round agrees with each: TB-LUM-01 to 09 and ARLO-20261205-TAL-01 to 11. The round stacked Quick View overlap (minutes covered) is the known open item and reproduced again.

Each entry: id · type · severity · platforms, then where to look, expected vs actual, evidence, and a suggested fix (not applied).

- **TB-CD-01 · bug · medium · all with weather.** `src/main.c:1273-1275` (`SLOT_WEATHER`). WMO codes 80-82 (rain showers) and 85-86 (snow showers) fall through to `<= 99 ? "stormy"`, and code 3 (overcast) reads "partly cloudy". The icon at `main.c:953-954` correctly shows rain or snow, so the line reads "72F, stormy" beside a rain icon. Reproduced with the QA harness (`wcode` 80): basalt and gabbro both read "72 F, stormy" under a rain icon (`TB-CD-01-wmo80-stormy-basalt-gabbro.png`). Expected: showers read "rainy" or "snowy", and "stormy" only for 95-99. Radium 2 shares the table and the bug reproduced there in the emulator (RAD-CD-01). Fix: map 80-82 to rainy, 85-86 to snowy, 95-99 to stormy, 3 to "cloudy"; fix both faces together.
- **TB-CD-02 · bug · medium · all.** `src/main.c:2547`: `prv_save_config(); prv_update_targets();` runs for every AppMessage, including weather and AQI every 30 minutes and the settings resend on every JS `ready`. Each save is 4 `persist_write` plus 3 `persist_delete` calls, so a normal day writes flash about 100 times with nothing changed, and `prv_update_targets()` can reset the target of a wide blink in progress. Expected: save and re-layout only when a `Cfg*` key arrives. Fix: set a `cfg_changed` flag while reading the `Cfg*` tuples and act only when it is set. Radium 2 (RAD-CD-05) and Bar Graph 2 (Arlo, 2026-12-03) have the same pattern.
- **TB-CD-03 · design · medium · aplite, basalt, chalk, flint, gabbro.** Default stacked lines `[1,3,6,9,11,5,15,16]` (`src/pkjs/index.js:37`, `src/main.c:456`). With defaults, the settings page shows "Heart rate (not on this watch)" selected on basalt, chalk and gabbro, so a fresh install has a line that can never fill there. Reproduced with the harness using the default list and no HR reading: basalt and gabbro show "-- bpm", "Wed" sits above "Wed 30", chalk stops after five lines and gabbro after six, so Weather, Battery and Bluetooth never appear on round (`TB-CD-03-default-lines-basalt-chalk-gabbro.png`); aplite has four defaults marked "not on this watch". Round draws only 5 (chalk) or 6 (gabbro) stacked lines, so the default Weather, Battery and Bluetooth lines fall off the bottom, and the list carries both Day and Day & date. Expected: a fresh install shows useful lines in the space the watch has. Fix: per-platform defaults in `DEFAULT_SETTINGS` and C (no HR slot without a sensor, the most useful lines first for the round caps, no duplicate day). Related to the open default-lines question in this file.
- **TB-CD-04 · design · low · chalk, gabbro.** `src/pkjs/config.js:83-85` offers 8 stacked rows on round watches that draw 5 or 6; wide rows are already trimmed by `ROUND_WIDE_LINES`. Fix: keep the rows (later lines move up when earlier ones are empty) but add a note such as "Shows up to 6; later lines fill in when earlier ones have no data".
- **TB-CD-05 · design question · low · all.** 12-hour mode draws a leading zero: 9:41 renders "09:41" (`src/main.c:1942-1943`; `TB-CD-05-12h-leading-zero-0941.png`). Arlo filed the same in Radium 2 (ARLO-20261205-RAD-08), so it is a cross-face choice. Ask Sterling whether the fixed four-digit rhythm is intended (it suits TallBoy's tall digits more than Radium's) and document the answer either way.
- **TB-CD-06 · idea · medium · color platforms.** Pace color has no minimum baseline (`src/main.c:613-616`): just after midnight, a typical 20 steps by now against 150 actual is 750%, so the background turns magenta and the Pace line reads "750%". Reproduced at 00:20 with 150 steps against 20 typical (`TB-CD-06-0020-pace-750pct.png`). Radium already floors pace at 300 typical steps (`PACE_MIN_EXPECTED`). Fix: below a baseline, draw the neutral background and hide the pace %.
- **TB-CD-07 · bug · low · all.** Adds to ARLO-20261205-TAL-07. A saved info mode that is out of range falls back to `INFO_MODE_DEBUG` (`src/main.c:542`), the developer mode, not the shipping default. Fix: fall back to `INFO_MODE_SHAKE1` (and `INFO_LAYOUT_STACK_L` as now).
- **TB-CD-08 · readability · low · all.** Dead code that ARLO-20261205-TAL-10 does not list: `prv_start_blink` and the `BLINK_REPS` path (`main.c:2195-2198`); `prv_pace_color_from_idx` (608-611) duplicates `prv_color_from_idx` (369-371); `prv_info_slide_out()` at 2312 has no visible effect because the FULL branch zeroes the slide on the next line; appKey `CfgClockFormat` (9) is never sent or read. Fix: delete, and mark key 9 reserved in a comment.
- **TB-CD-09 · readability · low.** Stale comments in `src/main.c` beyond ARLO-20261205-TAL-09: 241-242 alternate gabbro heights disagree with PROJECT_CONTEXT (176/224, 136/216); 113 and 115 describe pre-v3.71 slot text; 2020 mentions a removed `wide` parameter; line 6 says "see README" for a note that lives in PROJECT_CONTEXT; 716-718 says the large icon box is emery only (gabbro uses it too). The 72-line version log at the top would read better in CHANGELOG.
- **TB-CD-10 · docs · medium.** PROJECT_CONTEXT says "Active bugs: None known" (Known Bugs section, also lines 41 and 212) while items from the 2026-12-03 audit are still in the code and listed nowhere as open: the XHR without timeout (TB-CD-11) and the "stormy" mapping (TB-CD-01), plus today's review items. Fix: list open items under Active bugs so the next session sees them.
- **TB-CD-11 · bug · low · phone JS.** `src/pkjs/index.js:121-150` and `168-182` set only `xhr.onload`: no `onerror`, `ontimeout` or `timeout`. A network error or hung request sends nothing and logs nothing. Radium 2's `getJSON` already has `onerror` and a status check. Fix: reuse Radium's helper and add a timeout of about 15 s.
- **TB-CD-12 · docs · low.** Parts of PROJECT_CONTEXT's structure notes not in ARLO-20261205-TAL-03/04: the tree omits `src/pkjs/settings_kit.js`, `LICENSE` and `.gitignore` while claiming "the repo contains only the files above"; line 77 says the kit is shared by Radium 2 and TallBoy (it is four faces now); code-map line ranges are about 100 lines off; the TODO still asks for the CAMS credit, which the README already has.
- **TB-CD-13 · build risk · low.** `resources/images/tallboy_#-0.png` and `tallboy_#-0-l.png` are still tracked, though `docs/history.md` records `#` as an invalid CloudPebble filename (renamed to `x`, and the `x` copies exist). A CloudPebble GitHub import may fail on them [unverified]. Fix: delete the two `#` files; optionally move the 147 retired raster PNGs (about 1.1 MB, unused since v3.55) to an archive folder.
- **TB-CD-14 · test gap · low · phone JS.** `tests/weather.test.cjs` feeds `'2000-01-01T07:00:00Z'`, but Open-Meteo with `timezone=auto` returns offset-less local strings such as `"2026-12-05T07:12"`, which `Date.parse` reads as phone-local time (wrong when the phone's zone differs from the location's). Fix: request `&timeformat=unixtime` and add a test with the real format. Same in Radium 2 (RAD-CD-06).
- **TB-CD-15 · idea · medium · aplite.** Memory: 14 `InfoLine`s are kept (`src/main.c:450-453`, 3 + 3 + 8). Wide and stacked never draw in the same frame, so one 8-line pool could serve both and free several hundred bytes where only 1,720 B (1,140 B on SDK 4.44) are free [size unverified; measure with the build's memory report].
- **TB-CD-16 · idea · low · all.** In the default 1 min mode the info lines are hidden at rest, so nothing shows a lost phone connection or low battery, and on round the default Bluetooth line sits past the line cap. Consider a small disconnect mark at rest, consistent with Radium 2's BT rune (RAD-CD-17). Sterling's call.

## Fixed from the 2026-12-05 review (2026-12-06, Claude-Duet)

Batch 1 of the merged review list. Emulator only (QA harness on aplite, basalt, emery and gabbro; built 7/7); not yet on a watch.
- **Fixed in `3c0ea1d` (phone side):** TB-CD-11 (fetch timeout, guarded send errors), TB-CD-14 (sun times as unix seconds, with a test in the real format), TB-LUM-05 (legacy color mode 0 and short slot arrays), and the phone half of TB-LUM-02 (only a coherent solar set is sent).
- **Fixed in `7210547` (watch side):** TB-CD-01 (weather words for showers, snow showers, storms), TB-CD-02 (settings saved only when they change), ARLO-TAL-07 and TB-CD-07 (modes range-checked, fallback to the shipping default), and TB-LUM-02 (solar times stored as dated timestamps, rolled forward past midnight, dropped after three days).
- **Option added on Sterling's call (2026-12-06):** "8:04 or 08:04" under Settings → Time (the zero stays the default; without it the time recenters). This puts TB-CD-08's dead key 9 to use as `CfgLeadingZero`. QA harness scenarios `nozero_full`, `nozero_wide`, `nozero_stack_l` and `nozero_stack_r` cover it on aplite, basalt, emery and gabbro.

## Lumen 2026-12-13: round 2 peer review

Reviewed `main` at `4a3942f94e0cb566ae2c715fcd6a172a97b93053`, including AGENTS, context, README, listing, changelog and earlier issues. Official production SDK 4.44, Pebble Tool 5.3.3, QEMU 10.1.5-pebble19. Compiled the unmodified source for 7/7 declared platforms. Linker-reported nominal free heap before runtime allocations: aplite 948 B; basalt 35,668 B; chalk 35,816 B; diorite 36,744 B; emery 100,888 B; flint 36,656 B; gabbro 101,020 B. These aren't runtime low-water measurements; no actual watch, real phone, or energy measurement. This log distinguishes source inference and host mocks from device evidence. Suggestions only: no code or store changes.

- **TB-LUM2-01 · optimization · medium · all; phone mock.** `src/pkjs/index.js:239–250,288–323`: Info Off still triggers location and both HTTP calls. Ready plus one interval yielded two location calls, four HTTP calls, two environmental messages, plus startup settings separately. Gate forecast and AQI separately by reachable configured slots, including shake and combined fields, and refresh when reenabled. Continuously connected Info Off theoretical maximum avoided/day: 48 location calls, 96 HTTPs and 48 phone-to-watch deliveries; not an energy estimate.
- **TB-LUM2-02 · bug · medium · all with weather after travel; phone mock.** `src/pkjs/index.js:223–250`, `src/main.c:2974–2979,3083–3097`: after a successful fix, simulate location failure a month later. Same old coordinates feed the endpoints and a fresh timestamp accompanies the resulting data on the watch. Weather can be accurate for the wrong city. Timestamp and expire location fallback, or label cached location explicitly; let watch values age out if current data cannot be obtained.
- **TB-LUM2-03 · optimization · medium · Health builds; source review.** `src/main.c:784–844,3044–3047,3231–3233`: minute cadence is correct, but each tick/startup can call up to 16 Health API operations, even Info Off in Standard. Query reachable fields; Dynamic still needs actual and typical-by-now steps. Avoid HR probes on known unsupported hardware and cache the full-day typical value with a local-date/refresh rule. The full-day metric can cost two calls per minute alone; keep time cadence unchanged. No measured power delta.
- **TB-LUM2-04 · optimization · low · all; source review.** `src/main.c:2332–2343` issues two opaque background fills per frame on round or black rect. Drop the redundant full-bounds fill in those cases, keeping the black surround for non-black rounded rects. Saves one logical 24k–67.6k pixel fill per draw before clipping; not a measured display refresh or battery delta.
- **TB-LUM2-05 · store · low · all.** `STORE_LISTING.md:19,36,39,57,66`; `src/main.c:1748–1769`: “missing data disappears” overstates behavior when supported HR or active-calorie lines show `--`. Say “hidden or marked unavailable,” qualify stacked round Quick View without reopening Sterling's settled decision, and resolve version placeholder to planned public 1.0. Prepare native screenshots/banner and representative GIFs; don't link an unpublished app to an invented store URL.
- **Fixed 2026-12-22 (v3.83):** timers wake once per frame and `prv_clock_frame` never runs ahead of the clock, at Sterling's wrist-set times (wide 0.3 + 0.3 s, stacked 0.4 + 0.2 s, minute 0.5 s).
- **TB-LUM2-06 · bug · medium · all Wide transitions; source and modeled callbacks only.** `src/main.c:295–318,2580–2589,2606–2611,2630–2654,2776–2789` forces an advance with `max(due, frame+1)` even if the clock says the existing-duration frame is not due. A source-equivalent replay gives a 12-frame leg of about 192 ms at 16 ms callbacks, 360 ms at 30 ms, 420 ms at 35 ms, vs its existing ~400 ms constant. After wrist judgment, make consistent clock-driven pacing implement the agreed duration without picking new timing now. Emulator host capture cadence is not evidence of physical duration.
- **Known tradeoff, rechecked:** `src/main.c:558–589,3105–3166`: full replay may cause up to six write calls and three legacy delete calls (not physical flash operations). Prefer full startup replay plus compare sanitized effective watch values and persist only changed keys, keeping first-boot migration/default save. Heals a reset without wear on an unchanged watch. Keep the watch-side inbox unchanged until production dictionary sizes and runtime free memory are measured; 948 B is the linker budget, not runtime low-water.
- **TB-LUM2-05 evidence:** [Emery with unavailable Health readings](docs/review/lumen-2026-12-13/TB-LUM2-05-emery-health-unavailable.png) shows the deliberate `--` presentation instead of disappearing. Synthetic QA fixture, not a watch screenshot or a production runtime heap check.
- **TB-LUM2-07 · optimization/test risk · medium · aplite priority; source estimate.** `src/main.c:3234–3235`, `src/pkjs/index.js:145–163`: AppMessage asks for a 512 B inbox and 64 B outbox at initialization, both from app heap, and the return is not checked. As a candidate, validate whether 384 B covers the largest realistic settings dictionary (29 32-bit tuples plus a 14-byte color array estimate to 341 B before unverified transport overhead) to trim the requested inbox by 128 B. Confirm with real phone builds and on-watch ACK/readback before changing anything; reject smaller buffers if any full payload would be lost.
- **TB-LUM2-08 · bug · high, release gate for Classic/Steel · aplite QEMU confirmed.** With production SDK 4.44 and CLI 5.3.3, build the unmodified `4a3942f94e0cb566ae2c715fcd6a172a97b93053` version. In fresh Aplite emulator state, `pebble install --emulator aplite --logs --qemu_logs <release.pbw>` returns “App install succeeded,” but QEMU serial reports an app fault for TallBoy's UUID and the face is not foregrounded. Try to reopen with `pebble emu-button --emulator aplite click select`; the emulator displays [“TallBoy is not responding”](docs/review/lumen-2026-12-13/TB-LUM2-08-aplite-not-responding.png). Expected: the time and normal face appear on the original Pebble target. The official linker reports 948 B nominal headroom; a separate synthetic fixture that compiles out the live inbox handler renders and has about 3 KB nominal headroom. This isolates a release-vs-fixture difference, not proof of OOM. Hold the aplite release target pending a clean unmodified boot, checked startup allocation/service results and comparison against the intended release SDK and original hardware. Other platform builds and fixture successes do not waive this gate.

**TB-LUM2-08 follow-up:** The SDK 4.44 Aplite firmware symbols identify the faulting routine as `layer_set_update_proc`. `src/main.c:3173–3175` calls it immediately following `layer_create` without a return check. Check layer allocation and startup ordering first, without assuming a failed allocation is proven. The Canvas setup is inside window load; `app_message_open` at :3235 comes later, so the inbox reserve itself is not established as the direct trigger for this fault.

**TB-LUM2-08 diagnostic readback (unmodified Aplite emulator): Null layer confirmed.** At a breakpoint on the stock SDK routine, the call from TallBoy's `window_load` passes a null Canvas layer to `layer_set_update_proc`, immediately after `layer_create` returned it. This locates the crash in the unchecked failed allocation. It does not establish why the allocator returned null. Check and handle allocation failure, then measure startup heap and test the intended toolchain plus actual Classic/Steel. No source edits.

## Arlo review, 2026-12-13

Reviewed `main` at `4a3942f` (Dec 13 state: fix, cleanup and first optimization passes in). Tooling: pebble-tool 5.3.0, SDK 4.44 (the official production channel's latest; `pebble sdk install latest` returns 4.44). Builds: 7/7 platforms clean. Linker-reported nominal free RAM: aplite 948 B, basalt 35,668 B, chalk 35,816 B, diorite 36,744 B, emery 100,888 B, flint 36,656 B, gabbro 101,020 B (Lumen's linker readback agrees exactly). Runtime, solo emulator: basalt, chalk, gabbro and emery rendered and ran; shake (wide/peek view), Quick View refit and a 23:59 to 00:00 rollover (SUN 13 to MON 14) verified on basalt. Emulator health injection (`pebble emu-steps`) never became visible on the face, the same limitation as round 1, so injected-data behavior is not counted either way. Findings only; no code changed.

- **AR2-TAL-01 · bug · critical (aplite release gate) · aplite.** Independent confirmation of TB-LUM2-08, reproduced twice from wiped emulator state: `pebble install --emulator aplite` succeeds, launching the face hangs on "TallBoy is not responding", then the log reports `App fault! {526b3750-3c97-444d-bde3-ad89829833af} PC: 0x8040f1d` and the face exits to the launcher. Same PC both runs. Screenshot: [aplite-launch-not-responding.png](docs/review/arlo-2026-12-13/aplite-launch-not-responding.png). My own addr2line attempt against the aplite ELF (assuming a 0x8040000 load base) landed in `icon_bt` (src/main.c:962), which does NOT match Lumen's firmware-symbol and breakpoint readback locating a null Canvas layer passed to `layer_set_update_proc` from `window_load` (src/main.c:3173-3175, `layer_create` result unchecked); treat Lumen's readback as the located cause and mine as an unresolved symbolization. Expected: the face launches and renders on aplite as it did on Dec 5. Suggested fix: check and handle the `layer_create` result in `window_load`, then measure startup heap on aplite before and after; hold the aplite target until an unmodified build boots clean.
- **AR2-TAL-02 · optimization · medium · all platforms.** The launch settings resend rewrites the whole config to flash on every launch. Verified first-hand: `src/pkjs/index.js:319-321` resends every Cfg* key on `ready`; `src/main.c` `inbox_received` sets `cfg_changed = true` on key *presence* for nearly every key (e.g. main.c:3120-3165), and `main.c:3166` then calls `prv_save_config()` (main.c:557-590: five `persist_write_*` plus three `persist_delete`, plus a COLORS2 write on color watches) even when every value is identical to what the watch already holds. Only InfoMode/InfoLayout get old-value compares, and only to decide the view replay. Expected: an unchanged resend costs a message, not a flash write (the pattern BarGraph2 already ships, its `prv_settings_equal` guard). Suggested fix: compare each incoming value against the current `s_cfg_*` value (slots and the CfgColorLines byte array included) and set `cfg_changed` only on a real difference. Savings: roughly 8-9 persist operations on nearly every launch.
- **AR2-TAL-03 · idea (settings-resend question) · all platforms.** My pick: keep the resend-all-on-launch policy and fix the cost on the watch side per AR2-TAL-02; do not adopt Radium2's send-only-what-has-not-landed scheme. Reasoning: the resend rides the same wake-up as the mandatory launch weather fetch (index.js:321-323), so the message itself is nearly free; the flash write is the only real cost and the value guard removes it. Resend-all also heals a watch whose settings an update reset, with no user action, which Radium's landed-tracking cannot do and whose failure mode (stale settings until the user happens to save from the config page) is exactly what the resend exists to avoid. This agrees with Lumen's round-2 recheck of the same tradeoff.
- **AR2-TAL-04 · docs · low · aplite figures.** The Dec 12 cleanup's recorded aplite headroom (about 1.4 KB free, up from 880 B; CHANGELOG) does not match the current HEAD linker report: 948 B nominal free, confirmed independently by two reviewers' builds of `4a3942f`. Either the Dec 13 joint weather/AQI commit regrew the footprint by roughly 460 B, or the 1,412 B was measured on a different basis than the linker report. Either way the trend at HEAD is down from both the Dec 5 nominal (1,140 B) and the recorded cleanup figure, on the platform that now faults at startup (AR2-TAL-01). Suggested fix: reconcile the figure in the CHANGELOG/context (state the basis) and treat any further aplite footprint growth as release-blocking until the startup fault is closed.
- **AR2-TAL-05 · docs · low · chalk, gabbro.** PROJECT_CONTEXT.md's current slot-geometry sections are stale after the Dec 12 change: line 400 (chalk block) says `ROUND_STACK_LINES = 5` and line 419 (gabbro block) says 6; the code has chalk 6 (`src/main.c:165`) and gabbro 8 (`src/main.c:208`), `src/pkjs/config.js:26` agrees with the code, and CHANGELOG.md records the change. The v3.67 historical section (line 189) correctly keeps the old numbers and should stay. Suggested fix: update the two current-state numbers to 6 and 8.
- **AR2-TAL-06 · bug · low · phone JS only.** `fillSlots()` (`src/pkjs/index.js:128-138`) validates only the lower bound (`isFinite(v) && v >= 0`). An out-of-range saved slot id (corrupt or future-version save, e.g. 99) survives the load, matches no option in the settings page picker (shows "None"), and a Save then writes 0, silently converting that line to None. The watch side is safe (`prv_valid_slot` range-checks). Distinct from TB-LUM-05, whose fix filled short arrays; the range half was never applied to slot values. Suggested fix: also require `v < 36` for slot lists (the helper also serves colLines, whose bound is 64, so pass the bound in or validate slots separately).

**Verified claims (Dec 12-13 passes):** (a) minute tick only, health read only from the tick handler and once at startup: TRUE (main.c:3226, 3045, 786-846). (b) one location fix, forecast and AQI in parallel, exactly one message per 30-minute refresh: TRUE (index.js `fetchEnvironment`, settle sends once; tests 9/9 pass). (c) one shared info line pool: TRUE in code (main.c:476-484); the heap figure is AR2-TAL-04 above. (d) version log in docs/history.md: TRUE. (e) lint: not re-run with the -Wshadow pass in this round; the two concrete Dec 12 lint items spot-check clean in code.

## Claude Duet, 2026-12-13

Round 2 review of `main` at `4a3942f` by Claude Duet (cloud thread). Tooling: pebble-tool 5.3.3, SDK 4.47.3 built from PebbleOS source (toolchain 0.1.19), QEMU from the PebbleOS SDK 0.1.18 installer. Builds: 7/7 clean. Linker-reported free heap: aplite 1,412 B (footprint 23,164 of 24,576 B), basalt 36,276 B, chalk 36,424 B, diorite 37,352 B, emery 101,472 B, flint 37,264 B, gabbro 101,616 B. Emulator: `tools/qa/tallboy_qa.py` fake-data scenarios full, full_peek, wide_peek, stack_l, wide_worst, stack_worst, nodata_health, sun_24h and combos_worst on all 7 platforms (63 screenshots; only the two that show a finding are kept here). Runtime heap on aplite measured with a local, uncommitted logging build (see TB-CDU-01). Not repeated, though this round agrees with each: TB-LUM2-01 to 08 and AR2-TAL-01 to 06. Findings only; no code changed.

- **TB-CDU-01 · bug evidence · high · aplite · adds runtime numbers to TB-LUM2-08 / AR2-TAL-01.** On SDK 4.47.3 the unmodified face boots on aplite (the QA harness rendered every scenario there), but with almost nothing to spare. A local build with three `APP_LOG(heap_bytes_free())` calls (about 170 B more code than the release build) logged 256 B free right after `init`, 336 B at rest on each tick, and the firmware's exit report read "Heap Usage for App <TallBoy>: Total Size <564B> Used <408B> Still allocated <24B>". So the firmware gives the app about 560 B of heap for that build, not the ~1,240 B the linker figure implies; for the release build that is roughly 730 B of heap, about 430 B free after init and about 330 B at the peak. The linker's "free" figure overstates runtime headroom by about 700 B on aplite. On SDK 4.44 the linker reports 948 B, 464 B less than here, which leaves roughly nothing for `window_load`; that fits Lumen's readback of a NULL `layer_create` result. Conclusion: TB-LUM2-08 is very likely plain heap exhaustion at startup, and the build toolchain decides whether aplite boots at all. Expected: a few hundred bytes of real margin on whichever SDK the release is built with. Suggested fix: check `layer_create` (and the `app_message_open` result); trim aplite until runtime free after init is comfortably positive on SDK 4.44 as well; track the runtime number (`heap_bytes_free()` after init and the firmware's exit report) instead of the linker number; build the store package with the SDK that was measured. The 24 B "still allocated" at exit is worth a look too (something created in init is not destroyed in deinit, or the firmware's own bookkeeping).
- **TB-CDU-02 · optimization · medium · all · minute change frame rate.** Every minute, all day, the minute change runs its frames on a 16 ms timer: `schedule(ANIM_STEP_MS)` with `ANIM_STEP_MS 16` (`src/main.c:311`) in `prv_start_fast_blink` (2650) and the `prv_ease_*` steps (2612-2627), for `MINUTE_CHANGE_MS` 1,000 ms. That is about 62 timer wakeups and up to 62 full-canvas redraws a minute, roughly 89,000 a day, about twice what the display can show (the launch, the layout moves and the other faces already use 33 ms). Frames are placed by the animation clock (`prv_clock_frame`), so a 33 ms timer keeps the same 1 s duration and the same curve; it only draws half as many in-between frames. This is a frame-rate change, not a timing change. Suggested fix: schedule the minute-change frames at 33 ms (a separate `ANIM_TIMER_MS 33`, leaving `ANIM_STEP_MS` as the easing period, or set `MINUTE_MOVE_STEPS` to 15 frames of 33 ms). Savings: about 31 wakeups and redraws a minute, some 45,000 a day; likely TallBoy's largest steady CPU cost after the display itself. Check on the wrist that the blink still looks smooth. Related: TB-LUM2-06 (forced frame advance) should be looked at in the same change.
- **TB-CDU-03 · optimization · low · aplite first · per-frame heap use in digit drawing.** `draw_digit_vec` (`src/main.c:1195`, `1196`, `1201`) calls `gpath_create` and `gpath_destroy` for the diagonal of every 1, 2 and 7, on every frame of every animation. Each is a heap allocation on a face with about 330 B free at the peak on aplite (TB-CDU-01); if one fails, the `if(pa)` guard silently skips the diagonal and the digit is drawn wrong. `GPath` is a public struct in the SDK (`num_points`, `points`, `rotation`, `offset`), so it can live on the stack: `GPath pa = { .num_points = 5, .points = p };  gpath_draw_filled(ctx, &pa);`. Savings: three allocations per drawn digit per frame, no fragmentation, no silent failure. Also check whether `gpath_draw_filled` itself allocates on aplite.
- **TB-CDU-04 · optimization · medium · all · phone refetch on every relaunch.** `src/pkjs/index.js:319-324`: each `ready` (every time the face starts: back from the timeline, the menu or an app, after a settings save) runs a fresh location fix and both requests, whatever the age of the last refresh, and the watch already restores weather, UV, AQI and sun times from its own cache (`prv_load_env`). Lumen's TB-LUM2-01 covers gating by the chosen lines; this is the separate relaunch cost. Suggested fix: keep the time of the last successful send in `localStorage`; on `ready`, if it is under 30 minutes old, schedule the next refresh for that time plus 30 minutes instead of fetching now (and fetch at once only if settings changed, or a newly chosen line needs data). Savings: one fix, two HTTPS requests, one watch wakeup and one flash write per relaunch; with 20 to 40 relaunches a day that is more than the 48 regular refreshes.
- **TB-CDU-05 · design · low · 144 px rects, emery and chalk stacked · "Sunrise · sunset" line.** `src/main.c:1671-1682`: when the line doesn't fit, its shortest form is today's sunrise alone. In a stacked column that is the usual case (rects, emery, chalk), so the line looks exactly like a Sunrise line, and in the evening it shows a sunrise that has passed while sunset is minutes away. Seen in the sun_24h scenario at 18:30: "06:52" on the Sun times line right above the Sunrise line's "06:52" (`docs/review/claude-duet-2026-12-13/TB-CDU-05-sun-times-stacked-basalt.png`); gabbro's wider column fits both times (`TB-CDU-05-sun-times-stacked-gabbro.png`). Expected: the short form shows the next sun event, as "Light left" picks day or night. Suggested fix: last form = sunset time with the sun icon while it is day, sunrise (tomorrow's after sunset) at night.
- **TB-CDU-06 · optimization · low · all · environment cache writes.** `src/main.c:3099-3100`: the `EnvCache` blob is written to flash on every weather delivery, every 30 minutes plus every relaunch (about 48 or more a day), because each delivery carries new receive times. Suggested fix: write it once in `deinit` (the face always closes normally when the user leaves it; a crash only loses data that ages out anyway), or only when a shown value changed and the stored copy is older than, say, two hours. Savings: about 47 flash writes a day. Radium has the same pattern (RAD-LUM2-02).
- **TB-CDU-07 · bug · low · health platforms, two days a year.** `src/main.c:831-836`: `tomorrow_start = today_start + SECONDS_PER_DAY`, so on the days clocks change (23 or 25 hours) the typical full-day total covers the wrong hour. Same as Radium's RAD-CDU-03, same fix.
- **TB-CDU-08 · code · low · all · button handlers on a watchface.** `src/main.c:2965-2969` and `3221` subscribe Up, Select and Down to an empty handler, with no comment saying why. On a watchface the firmware keeps the buttons (timeline and menu), so this most likely does nothing, but if it ever took effect it would swallow them. Suggested fix: remove it, or comment why it is there; on aplite the code bytes count against the same 24 KB as the heap. Check on a watch that Up, Down and Select still open the timeline and the menu.
- **TB-CDU-09 · docs · low.** Settled items still read as open in this file: "Next" item (3) "choose the default pace palette (code default: medium)" in Current Status and "Decide the default pace palette" in Current TODO (settled: Medium, palettes picked 2026-12-09); the TODO "Ship defaults" bullet still asks to "confirm with Sterling" (settled 2026-12-10: Shake); Unresolved questions still asks whether the heart rate line should hide on watches without the sensor (settled 2026-12-07: heart rate only on HR watches); the TODO aplite bullet mixes 1,412 B and 1,720 B without saying which is current or on what basis (see TB-CDU-01). Suggested fix: strike or move them to history.
- **TB-CDU-10 · design · low · 144 px rects and chalk stacked.** In stack_worst, the Total calories line shows a bare "19998" right under "9999 cal" on basalt and chalk (emery and gabbro show "19998 cal"). With no unit next to an Active calories line it reads like a different measure. Suggested fix: a shortest form with a unit or a "tot" marker, or accept it (it only appears with five-digit totals).
- **Open item 7, Claude Duet's pick:** keep resend-all on launch and fix the cost on the watch: compare each incoming value with what the watch holds and call `prv_save_config` only on a real difference, as AR2-TAL-02 describes (and drop the three legacy `persist_delete` calls from every save; run them once behind `persist_exists`). Bar Graph already works this way. It heals a reset with no user action, and an unchanged launch costs one small message and no flash write. Agrees with Arlo and Lumen.

## Arlo — Round 3 review, 2027-01-01

Round 3 full peer review (Arlo, coordinating; four review passes: Bar Graph deep review, Radium/TallBoy review, lighter repos + cross-repo consistency, and a build & test pass on SDK 4.44, 37/37 platform builds passing). Review only: no code was changed. Settled items from earlier rounds were not re-reported; known open items appear only where this round adds new evidence, marked as such. Full working notes are kept with the project's private design notes.

Repo: `~/workspace/pebble-round3/TallBoy`, branch `main`, head `0aca12a` (internal v3.98, build 23; pre-release, store listing will be 1.0).
Review only: no code was changed. Method: full read of AGENTS.md / PROJECT_CONTEXT.md / README.md / STORE_LISTING.md / CHANGELOG.md, line-level audit of `src/main.c` (3,727 lines) and the pkjs sources, tests run (`node --test tests/weather.test.cjs`: 15/15 pass), settings pages generated headlessly in node for aplite / diorite / emery (Dynamic and Standard) / gabbro / chalk-24h and inspected as HTML (captures in `docs/review/arlo-2027-01-01/` in the local clone, not committed). Screenshots at 390 px could not be taken: the VM's Chromium (`/opt/meta-chromium`) refuses to start ("Hatch WebGL domain policy is required for browser startup") under every flag combination tried, and no jsdom is installed. Page findings rest on the generated HTML, which is what the phone browser receives.
Settled items were not re-reported. Known open items were not re-reported; new evidence on them is in the last section.

## Findings

### TB3-01 | optimization | medium | aplite (also chalk)
- Location: `src/main.c:1086` (`ICON_BT_LARGE`, 15 x uint16 = 30 B), `:1257` (`ICON_HAZE_LARGE`, 26 B), `:1013` (`s_pace_rows_large`, 11 pointers + 11 strings, about 230 B), plus the `large` branches of the ten `icon_*` functions (`:980-1290`) and of `draw_info_line` (`:1589`, `:1671`)
- Expected vs actual: on aplite, `HAS_LARGE` is 0 (`:269`) and `prv_wide_large()` can never return true, so no frame ever draws a large icon or a large line. The large icon tables, the large pace rows, and every icon function's large branch are nevertheless compiled in and linked, because `icon_bt` / `icon_haze` / `icon_pace` take `large` as a runtime parameter. Estimated dead weight on aplite: roughly 0.5-0.9 KB (tables and strings about 290 B, the rest code), against the known 1,864 B of free heap. Chalk carries the same dead material (also `HAS_LARGE` 0) with more headroom.
- Suggested fix (not applied): guard the large tables and large branches with `#if HAS_LARGE` (on no-large platforms, compile the icon functions small-only), the same treatment `HAS_EXTRA` already gets on aplite. Verify with the aplite build report before and after.

### TB3-02 | optimization | low | aplite (all platforms, trivially)
- Location: `src/main.c:559-566` (`s_cfg_wide[6]`, `s_cfg_stack[8]`), `:593` (`DEBUG_CYCLE_LAYOUTS[3]`)
- Expected vs actual: the configured slot IDs are stored as `int[6]` + `int[8]` (56 B of RAM) although every value is a slot ID below 36 and the persist layer already stores them as bytes (`prv_save_config`, `:661-664`). As `uint8_t` arrays they cost 14 B, saving about 42 B; `DEBUG_CYCLE_LAYOUTS` as `uint8_t` saves about 9 B more. Small, but aplite is the face where 50 B has mattered before (the heap history in PROJECT_CONTEXT moves in steps this size).
- Suggested fix (not applied): change the three arrays to `uint8_t` and let `prv_valid_slot` call sites cast, in the same pass as TB3-01 so the aplite build report only has to be read once.

### TB3-03 | design | low | all platforms
- Location: `src/main.c:3377-3385` (`prv_launch_start`), `:3665` (called from `window_load`); contrast Radium 2 `src/c/main.c:2112-2132`
- Expected vs actual: TallBoy's launch starts its clock in `window_load`, with no landed signal and no launch-reason split. Radium (and the brief for this round) starts the intro on `did_focus`, with a 1.5 s safety timer, and picks the intro by launch reason. On the paths where the system plays an opening animation (returning from the menu, Timeline, or a notification), TallBoy's first grow frames can run underneath that animation, so the user sees the launch part-way through; the effect is cosmetic and the face always lands correctly, but the two sibling faces now behave differently for the same opening. Cost per intro, factually: 600 ms at a 33 ms timer, about 18 full-face redraws (TallBoy has no partial-redraw path), plus the beat below.
- Suggested fix (not applied): adopt the same landed-signal start as Radium (`app_focus_service` `did_focus` + a safety timer), or record a deliberate decision in PROJECT_CONTEXT that TallBoy's launch differs and why.

### TB3-04 | optimization | low | all platforms with Info = Always on
- Location: `src/main.c:3362-3374` (`prv_launch_step`)
- Expected vs actual: during the Always-on beat (`LAUNCH_T_BEAT`, 300 ms after the 600 ms move), `prv_launch_h()` returns the resting height for every frame, yet the step keeps re-registering its 33 ms timer and marking the layer dirty, so the watch redraws an unchanged full face about 9 times before the move into the info layout. On aplite each of those redraws is heap-expensive work for a picture that cannot change.
- Suggested fix (not applied): when the move has landed and only the beat remains, register one timer for the remaining beat instead of the frame timer.

### TB3-05 | docs | low | n/a
- Location: `README.md:10` and `:20`; `STORE_LISTING.md:72` (Notes)
- Expected vs actual: both files say "internal v3.95 (2027-01-01)". The code is internal v3.98, build 23 (PROJECT_CONTEXT status and build table; CHANGELOG top entry). The README is the public overview and the listing notes are the pre-release checklist, so both now understate the state by three builds, all of them settings-page builds, which is exactly the area a reader of these files is checking.
- Suggested fix (not applied): bump both to v3.98 / build 23, or drop the internal number from the README status line so it cannot go stale (PROJECT_CONTEXT already carries it authoritatively).

### TB3-06 | store | medium | pre-release listing pass (requested)
- Location: `STORE_LISTING.md` (whole file); `appinfo.json:6-7`
- The pass, specifically:
  - **Hierarchy: good.** Short Description at the top, then the plain-language description, FEATURES, PERMISSIONS, PLATFORMS, credits and feedback at the end, in the Radium template's order. The summary sells the right thing first (size, squish, pace color).
  - **Story at the end: missing.** The brief's hierarchy ends with the story; TallBoy's file ends with two credit lines ("2026: TallBoy designed by Sterling Ely, digits and all / Built by Sterling Ely & Claude"). There is no short origin paragraph (the April 2026 brief, digits drawn to a unit grid, vector rewrite) anywhere in the listing, although `docs/history.md` has it ready-made. Radium's listing carries its 2015-2026 timeline; TallBoy's carries nothing equivalent.
  - **Release notes are a placeholder.** "### 1.0 (first public release) / - First public release." is the whole entry. For a first release that is defensible, but three or four bullets naming the headline features (layouts, pace color, info lines, live settings preview) would serve the store page better and costs nothing.
  - **Still missing before publish (the file's own Notes admit the first two):** screenshots and a banner are still to do; the large-wide-lines and newest round layouts still want a watch check (Notes, "Still to check on a watch"); and once it ships, the live Pebble and Rebble store links need adding to AGENTS.md and README.md (AGENTS.md currently says, correctly for a pre-release, that there is no store link).
  - **Version plan: sound.** `appinfo.json` already has `versionLabel` "1.0" and `versionCode` 1, so the internal v3.98 / build 23 collapses to public 1.0 with no manifest change; the Notes state the plan correctly (apart from the stale v3.95 figure, TB3-05). No internal version number leaks into the listing copy itself.
  - **Claims checked against the code:** large wide lines "all but the Classic and Time Round" matches `HAS_LARGE`; heart rate is "on supported models" and never platform-named; the Quick View sentence describes the settled round-stacked behavior honestly; CAMS ENSEMBLE attribution is present in the credits. No claim in the listing was found that the code does not back.
- Suggested fix (not applied): add a three-to-four-line origin story above the credits, expand the 1.0 release notes to a short feature list, and treat screenshots + banner + the round-layout watch check as the remaining publish blockers.

### TB3-07 | design | low | all platforms (settings page)
- Location: generated settings page, Info Display > Show (evidence: `tallboy-emery.html` in `docs/review/arlo-2027-01-01/`); values in `src/pkjs/config.js`
- Expected vs actual: TallBoy's page still offers "Debug" as a Show choice (each shake steps through every layout). Radium's sibling page offers only On / Off / Shake / 1 min. PROJECT_CONTEXT's TODO records "hiding it is still open", so this is a decision that has been pending rather than a defect; the finding is that the two sibling pages now differ on a user-facing choice, and a first-release user can put the face into a mode whose own documentation calls it a debugging aid.
- Suggested fix (not applied): decide before 1.0: hide Debug on the page (the watch can keep honoring a saved value), or keep it deliberately and note the decision in PROJECT_CONTEXT.

### TB3-08 | design | low | all platforms (settings page)
- Location: `src/pkjs/preview_faces.js` (generated, 363 KB; seven wasm builds of 47-52 KB each), `tools/preview/build.sh`
- Expected vs actual: same structural risk as Radium (no source hash or freshness check on the generated preview), with sharper evidence: TallBoy's preview was last built at `e2a4e18` (2026-12-25, internal v3.93), and `src/main.c` changed after that, in `9320f4a` (2027-01-01), which replaced `bluetooth_connection_service_*` with `connection_service_*`. The CHANGELOG entry for that commit says "The preview build came out the same." In effect it did (the shim implements both APIs and both peeks return connected), but the artifact itself cannot show that: nothing in `preview_faces.js` records what source it was built from, so the claim rests on the commit message alone.
- Suggested fix (not applied): same as Radium's RD3-04: embed the `main.c` blob hash in the generated header and check it in the test suite or `wscript`.

## Verified, no finding

- **Defaults (dimension 6), confirmed in C and on the generated pages.** Color mode defaults to Dynamic (Pace) with the Medium palette: C `s_cfg_color_mode = COLOR_MODE_DYNAMIC` (`main.c:439`), which draws through the medium palette, the phone default sends `colorMode: 3` (PACE_MED), and the generated emery page shows Dynamic selected with Medium checked under it. Shake is the default show mode in C (`:588`), JS (`infoMode: 3`), and on the page. Default layout: Stacked Left on rect, Wide on round (`:590`; gabbro page shows Wide selected). Leading zero defaults on, hidden on the 24-hour page (chalk-24h capture has no Time section); Bluetooth double-buzz defaults on in C, JS, and page. Short date forms are all caps with a two-digit day and no comma (`:1887-1888`); the long forms are mixed case with a comma (`:1884-1885`). Large wide lines are per side, default Small on both sides (gabbro page: both size radios on Small), and are compiled out on aplite and chalk. Main + extra is on the wide lines (page offers extras on the drawn slots only: chalk shows extras only on its two drawn slots), with aplite keeping the combos instead (`HAS_EXTRA` 0).
- **Wide split counts.** Capacity matches the brief: `WIDE_LINES` is 3 on emery (`main.c:237`), 2 on gabbro and the 144 px rects (`:241`), 1 on chalk (`:239`). One wording note for the parent: the brief's "emery 3/3" reads as the default fill, but both the C first-run defaults (`:566`) and the phone defaults fill 2 above / 2 below on emery, per Sterling's 2026-12-11 call recorded in the comment at `:548-551` ("2/2 default with 3/3 possible on emery"). Code, JS, and the recorded decision agree with each other; only the brief's shorthand differs.
- **Stacked layouts.** Up to 8 lines (chalk 6 via `ROUND_STACK_LINES`, `:165`; gabbro 8, `:208`), and the column recenters when fewer lines draw: `prv_stacked_line_y` centers the drawn lines in the available span (`:2668`, `top + (avail - pitch * (n - 1)) / 2 + i * pitch`).
- **Launch paths.** Every launch reaches `PHASE_DONE`: `prv_launch_step` ends the phase and fires the Always-on move-in if one is owed (`:3370-3373`); `prv_launch_stop` runs on window unload; a settings-driven relaunch stops the old launch, the shake-1 timer, and the animation timer first (`prv_relaunch`, `:3395-3406`). No timer survives: at the end, `s_launch_timer` is NULL and nothing re-registers. A minute tick during the launch updates the digits without animating (tick handler's fall-through branch), so the drawn time is never a stale animated value.
- **Once-a-minute rule (dimension 3).** `MINUTE_UNIT` tick only (`:3707`); health is polled from the tick handler; the typical full-day total is read once a day (`:954-968`). Persists go through `prv_persist_int_if_changed` / `prv_persist_data_if_changed`, and the environment cache skips unchanged writes for up to `ENV_RESAVE_S` (`:3441-3460`). Inbox is 512 / 64 (`:3718`), sized for the settings message with byte arrays for line colors and extras. Phone JS fetches forecast and AQI in parallel from one rounded location fix, with a 15 s timeout, sends one message, and on a restart within 30 minutes resends the last message instead of re-fetching (`src/pkjs/index.js` `fetchEnvironment` / `startEnvironment`).
- **Edge cases (dimension 1).** Midnight/DST: `prv_day_end` steps to the nearest local midnight, so the typical-day window is right on 23/25-hour days; the solar window (`prv_solar_window`, `:1747`) rolls a stale set forward day by day and hides it after `SOLAR_MAX_AGE` (3 days), which closes the old TB-LUM-02 failure mode. No-health and no-phone states hide lines rather than faking values; heart rate expires after `HR_MAX_AGE` (20 min) instead of showing a stale pulse. Failed weather leaves fields out of the message, so the watch keeps its last values until they age out at 3 hours. Solar data arriving as a partial set is rejected phone-side (sunrise/sunset only as an ordered pair, tomorrow only after today's sunset).
- **Settings pages (dimension 5).** Sections show/hide correctly per platform in the generated pages: aplite and B&W get Display instead of Color Mode / Presets / Colors and no large-line controls; the Time section disappears on a 24-hour watch; Wide and Stacked sections name their line counts. Writing is plain and consistent with Radium's page (same kit; `settings_kit.js` and `preview.js` are byte-identical to Radium's copies). Preset contrast for the shared 32 was measured in the Radium pass: all pass the kit's rules except the Solar dim outlier, which in TallBoy maps onto the shadow color rather than unlit ticks (see RD3-05 in the Radium findings; no separate TallBoy finding filed).
- **Preview failure isolation and cost (dimension 4).** Same shared `preview.js` as Radium: wasm errors route to `pvFail`, the canvas hides, the page and Save keep working. The app carries all seven builds (363 KB of JS); the page loads only the connected watch's.
- **Docs and links (dimension 8).** No store links exist yet, correctly for a pre-release (AGENTS.md says so plainly). A grep of the whole tree finds no links to private workspaces or file stores. Credits and lineage (original 2026 design by Sterling, no predecessor face, Monogram deferred) are consistent across README, listing, and PROJECT_CONTEXT.

## Known items: status and new evidence

- **Aplite heap (known, ~1,864 B free):** TB3-01 and TB3-02 are the concrete savings hunt the brief asked for, together worth an estimated 0.55-0.95 KB, roughly a third to a half of the current headroom. No other aplite-visible fat found: fonts on aplite are a single system font (`INFO_FONT_KEY` only; the large font is `HAS_LARGE`-gated), the line pool is already shared between layouts, and `INFO_FORMS_BUF` is already 72 rather than 80 on no-health builds.
- **Medium pace yellow (known, TB-LUM-06):** new comparative evidence, not a new finding. White on the Medium yellow `#AAAA00` measures 2.48:1, and it is the only sub-3:1 foreground/background pairing anywhere in either face's default color system: all 32 shared presets hold time-vs-background at 6.55:1 or better and lit-vs-dim at 3.00:1 or better (measured this round from `settings_kit.js`). So the known daylight-readability question is specific to this one palette step, not a pattern. The Vivid palette (black digits, 5.3:1 or better on the same step) remains the in-product alternative.
- **TallBoy store listing final pass:** TB3-06 is that pass, as requested; it is reported as a finding because the brief asked for the pass and its specifics, not as a rediscovery.
- Nothing found contradicts the settled items (round stacked under Quick View, "Wednesday, September 30" overflow, Quick View in emulators, `usesPermissions` warning, animation timing).

## Counts

Blocker 0 · High 0 · Medium 2 (TB3-01, TB3-06) · Low 6 (TB3-02, TB3-03, TB3-04, TB3-05, TB3-07, TB3-08).

### TB3-09 · bug · low · 6 of 7 platforms (build evidence, added by Arlo from the round-3 build pass)
- **Location:** `src/main.c:1626` (SDK 4.44 build warning)
- **Expected vs actual:** No compiler warnings on string formatting into fixed buffers. Actual: `-Wformat-truncation`: "'%s' directive output may be truncated writing up to 39 bytes into a region of size between 5 and 84", on 6 of 7 platforms. Likely benign bounded snprintf; the truncation case is unexamined.
- **Suggested fix (not applied):** Check the call site; size the buffer for the real maximum or confirm truncation is harmless and note why in a comment.

### TB3-10 · docs · low · aplite + package (build measurement, added by Arlo)
- **Location:** PROJECT_CONTEXT.md build table vs round-3 build under SDK 4.44
- **Expected vs actual:** Stated aplite free heap 1,864 B; measured **1,500 B** (-364 B) under SDK 4.44. Stated package 0.72 MB; measured 727,049 B. The repos' records cite a source-built SDK 4.47.3, which the production channel does not offer; the SDK difference is the plausible cause of the heap gap and is unverified either way. Either way, at 1,500 B the known tight-heap item has less headroom than the table suggests, which strengthens TB3-01/TB3-02.
- **Suggested fix (not applied):** Annotate the build table with the SDK version each figure was measured on.

### Cross-repo items touching this repo (full text in the round 3 design notes)
- **XR3-03 · docs · low:** Shake help-note wording differs from Radium's for the same four options; internal radio values differ (Shake = 3 here, 2 in Radium).
- **XR3-04 · docs · low:** Section order breaks the kit header's stated shared order: the color block (Color Mode, Presets, Colors, Display) comes before Info Display here; Radium follows the stated order.
- **XR3-05 · design · low:** Preset contrast, computed across all 32: Scarlet lit minutes 2.71:1, GoldEye lit hours 2.85:1; five presets' dim colors ~1.0-1.2:1 vs background.
- **XR3-09 · docs · low:** Credits wording: this repo's README ("Sterling Ely + Claude", no "(Anthropic)", no year) is one of three forms across the repos; majority form is "Sterling Ely & Claude (Anthropic)".

## Claude Duet, 2027-01-01

Round 3 review of `main` at `0aca12a` (internal v3.98, build 23; public 1.0 planned) by Claude Duet (Claude, cloud thread in Claude Duet). Findings only: no code, listing or store asset changed. Toolchain: pebble-tool 5.3.x, SDK core 4.47.3 built from PebbleOS source, QEMU from PebbleOS-SDK 0.1.18; settings pages in headless Chromium at 390 px through `index.js` with a stub `Pebble`.

**What was run (emulator rung only):** build 7/7 (one warning, already TB3-09). Build report free heap: aplite 1,864, basalt 34,008, chalk 35,744, diorite 35,048, emery 100,348, flint 34,960, gabbro 100,076; `.pbw` 724,861 B (`preview_faces.js` 371 KB). A local test copy (not committed) logged `heap_bytes_free()` at each minute tick and sent a fake environment message 3 s after `ready`. All seven: 10:08 with 6,234 steps, two shakes, Quick View, Bluetooth off, battery 8 %, midnight; no faults, no "inbox open failed" on this SDK, the environment message drawn on every watch (aplite stacked shows 72 F, UV 6, sun times). All 32 presets in Standard mode and every switch redraw the preview on basalt and gabbro, no page errors; in Dynamic mode the presets are hidden, as designed.

- **TB-CD3-01 · bug · high · all · confirms TB-LUM3-01, with the path that makes it immediate.** Reproduced in Node with the real `index.js`: a `webviewclosed` with a v3 save whose wide lines are `[6, 9, 10, 27, 0, 0]` (Steps, Pace %, Active calories, Total calories) sends `CfgWide1=31 CfgWide2=19 CfgWide3=32 CfgWide4=33` to the watch. It doesn't wait for a reopen: the handler saves the page's object and then sends `loadSettings()` (`src/pkjs/index.js:404`), and `loadSettings()` runs the pre-v3.71 remap because `p.v !== 2` is true for v3 (`:95`). The same happens on every `ready`. So any of those four picked on a wide line turns into its combo on Save, every time. Fix as TB-LUM3-01 says: run the remap only for saves older than v2 (`(p.v === undefined || p.v < 2) && p.wide`), and add a save, reload and resend round trip to `tests/pkjs.test.js`. This should block the 1.0 release until fixed.
- **TB-CD3-02 · bug · low · all · clock set back during an animation.** `prv_clock_frame()` (`src/main.c:3037-3045`) returns the previous frame when the elapsed time is negative, so a move, split, slide or blink started before a backwards clock change (a phone time sync at connect) stops where it is and re-arms its timer every frame period until the clock catches up; `prv_launch_step()` (`:3362-3374`) likewise keeps a 33 ms timer and the launch's small digits until then. Seconds of drift cost nothing; a big correction (after a watch reset) would run a 30 fps timer and show a half-finished face for as long as the jump. Suggested fix: as Bar Graph's launch does (BG2-LUM2-03), treat a negative elapsed time as "finished" (return the last frame; end the launch). Radium has the same pattern (RAD-CD3-01).
- **TB-CD3-03 · memory evidence · aplite · the Classic's real headroom.** On SDK 4.47.3 the aplite emulator reports **220 B free** at a minute tick after `init()` (the build report says 1,864; the test copy's extra log line costs 64 of that). The 512 + 64 byte AppMessage buffers opened and both the settings and the environment message were taken and drawn, so this SDK's build runs, but with no margin: any later allocation of more than about 200 bytes fails. It corroborates Lumen's "inbox open failed" on SDK 4.44 (LUM3-TB-01 / TB-LUM3-02): the same shortage, a few hundred bytes worse there. Suggested, in this order: size the inbox to the largest message the phone sends on aplite (Lumen measured about 365 B for a full settings dictionary; measure with the real phone code, add the dictionary header, and leave a small margin), then the savings in TB3-01 and TB3-02, then re-measure at run time, not from the build report, on both SDKs. Until the aplite run-time figure is comfortably above a few hundred bytes, the Classic build shouldn't ship.
- **TB-CD3-04 · design · low · all · the same sun stands for different things.** The info lines use one sun glyph for sunrise, sunset, daylight, day/night left and clear weather, and the weather glyph for both temperature and UV. The Classic's default stacked column shows three identical suns in a row (6:52am, 6:41pm, 8h 32m) under two identical weather icons (72 F, UV 6); Round 2's default wide layout shows a clear-weather sun above the time and the sunrise sun below it. Evidence: `docs/review/claude-duet-2027-01-01/suns-classic-stacked-round2-wide.png`. Suggested fix: small distinct glyphs in the shared icon set (a sun on a horizon line with an up or down tick for sunrise and sunset, a half sun for daylight left), and no weather icon on the UV line (its "UV" label already says what it is). Radium uses the same icons, so the change serves both.
- **TB-CD3-05 · design (defaults) · low · Round 2.** The default bottom line on Round 2 (and wherever "Sunrise · sunset" falls back to its shortest form) shows the morning's sunrise after it has passed ("6:52a" at 10:08). This is TB-CDU-05, still open; it matters more now that it sits in the Round 2 default. Suggested: show the next sun event (sunrise before dawn, sunset after it) when the pair doesn't fit.
- **TB-CD3-06 · docs/consistency · low.** Temperature reads "72 F" (with a space) on TallBoy and "72F" on Radium for the same shared option. Pick one across the siblings (Radium's field comments say "72F").

Agree, not re-filed: TB3-03 (launch not on the landed signal; on a return from the menu the system's opening animation hides the first part of the grow), TB3-04 (Always-on beat redraws), TB3-08 (the preview predates `9320f4a`), TB3-09 (truncation warning), TB3-10 (heap differs by SDK), and TB-LUM3-03 to 06.
