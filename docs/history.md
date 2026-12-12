# TallBoy — design history, rejected approaches and early versions

This file covers how TallBoy got to v3.61: the founding idea, the raster era, the move to vector digits, and the many approaches that were tried and dropped. `PROJECT_CONTEXT.md` covers v3.62 onward and the current architecture.

**Sources.** The commit history of this repository (full, from the first commit on 2026-04-08), the retired context documents in that history (`CONTEXT_TALLBOY.md` up to v3.40 and `CLAUDE_CONTEXT.md` up to v3.47d, deleted on 2026-09-28; read them with `git show 4d9c9b0:CONTEXT_TALLBOY.md` and `git show 7bd4961:CLAUDE_CONTEXT.md`), and Sterling's design notes from the development sessions. Quotes are Sterling's words. Dates on quotes are matched to the commits that followed them and may be off by a day. Version numbers before v3.62 are internal checkpoints. Note that **v1.0–v1.4 were used twice** (2026-04-18 and again 2026-04-19 to 04-24, after a revert); the commit hash is the reliable reference.

Exported 2026-12-03. Parts of the April–August 2026 design discussion were sampled rather than read in full, so reasoning for some mid-series versions (roughly v2.x–v3.58) comes from commit messages only.

---

## 1. The founding idea (2026-04-08 to 04-10)

Sterling's brief, in his words (about 2026-04-09/10):

- New face built from his own custom digits, with modular heights: "curves top and bottom stay the same, vertical spans grow and shrink". Rect screens only at first; time as HH:MM.
- Why: it would be "fun… once we get that working, we should be able to add multiple info lines or other complications above/below the time and have the time resize to use the remaining space".
- Two ways to build it — raster (pre-drawn PNGs at several heights) or dynamic drawing — "try both".

**The unit grid.** Everything is measured in UNITs so the digits stay consistent at any height:

- emery (200 px wide): 200 / 25 = **8 px per UNIT**. A digit is 4 UNIT wide; 1 UNIT gap between digits; the colon is 1 UNIT wide with 1 UNIT each side. Stroke 8 px, inner space 16 px, side margins 16 px, top/bottom 6 px at the tallest size.
- 144 px platforms: **6 px per UNIT** (assets carry a `-l` suffix).
- The digit's curves are fixed (outer radius 2U, inner radius 1U, stroke 1U); only the straight vertical spans stretch. This invariant survived every rewrite and is still how `draw_digit_vec` works.

## 2. Raster era (v0.1–v1.4, 2026-04-17 to 04-24)

Sterling drew six digit heights in Photoshop and exported them as transparent PNGs, 40×228 on emery and 30×168 low-res, named `tallboy_<digit>-<size>[-l].png`. Height formula: h = (3 + 4·size)·UNIT; each half's straight span = (size−1)·2·UNIT.

| Version (date) | What changed |
|---|---|
| scaffold (04-09) | `appinfo`, `wscript`, `main.c`, digit drawing library |
| v0.1–v0.3 (04-17) | Hybrid: raster digits plus vector-drawn parts, emery only; demo mode on shake; auto-cycling demo sequence for the emulator |
| v0.4 (04-17) | **Pure raster; vector removed.** Sterling: "the drawn lines look terrible, but the raster seems to be working well. perhaps we should just lock that in and get the basics of scaling and perfecting layout in raster version first, then move on to scaling and dynamic drawing" |
| v0.5–v0.7 (04-17) | Slot positions; size-cycle phase; fast cycle at 100 ms/frame; all rect platforms with low-res assets; squish on every minute; shake cycles; Quick View. Sterling: "The animation looks good. It works when it goes around 10fps… quick squish to smallest and back to set size on time change? (& maybe 2 quick cycles on shake?)" |
| v0.9 (04-18) | Stacked layouts, info lines, data wiring |
| v1.0–v1.3, first run (04-18) | Settings struct, countdown animation, size-0 "squish" frames, stacked Quick View squishes to size 1 (Sterling: "vertical stacked layout should squish to size 1 when quick look is up") |
| revert (04-19) | Back to v0.9, "last known working build", after the resource-limit failures below |
| v1.0–v1.4, second run (04-19 to 04-24) | Countdown boot animation, wide layout with info lines above/below (`WIDE_COMPS`), Gothic 18 Bold, colon scales with squish, 2-over-2 info lines with the time auto-sizing to fill the middle |

**Digit 2 variants.** Two designs of the 2 were drawn (2A and 2B). Sterling: "2B is the way to go. More consistent." The two merge at size 3 and below. 2A was dropped (commit `900f079`).

**Problems that shaped the raster era:**

- CloudPebble path errors ("No file was found to satisfy the manifest filename") until paths were made relative to `resources/`.
- A `#` in the shared squish file name was an invalid filename; Sterling asked to rename it, and it became `x` (`tallboy_x-0.png`).
- **Pebble's 128-resource limit.** All digits × six sizes × two resolutions plus squish frames came to 138 entries. Past the limit, digits 0, 1 and the colon rendered corrupted. Squish frames were dropped and sizes 4–6 of digits 0 and 1 fell back to size 3 (`afe6d5f`), then the full 134-entry set was restored without squish frames.
- Resource ID ordering and loading bitmaps before the window existed also corrupted images (`ab0990c`, `e03033b`).
- Large raster bitmaps ran flint out of memory during the countdown (fixed by freeing each digit's bitmap, v2.1).

## 3. Vector digits (v1.5–v3.24, 2026-04-24 to 05-15)

With layout settled in raster, the dynamic approach came back. From v2.0 the countdown showed **raster outer digits beside vector inner digits** so the two could be compared at the same size; `docs/images/2026-04-28-vector-digit-workshop.png` shows that stage.

- v1.5–v1.9 (04-24/25): procedural digits as a fifth layout; arc angles checked against pixel analysis of the PNGs.
- **The 8.** Early vector 8s drew a horizontal bar at the waist. Sterling (about 2026-04-25): the 8 "does not have a "bar" it's just the overlap of the edges of 2 4-unit wide circles… at the center line". v1.9 and v2.4–v2.9 converged on two stacked rings whose caps overlap by exactly 1 UNIT at the waist. From v3.0, 3, 5, 6 and 9 take their ring positions from the 8.
- v2.2 (04-25): a slow "workshop" countdown (size 6, 1.5 s per digit) so each digit could be screenshotted and corrected.
- v3.1–v3.24 (04-28 to 05-15): numbered feedback rounds on screenshots ("tb-02" … "batch-11"): tails on 2/3/5/6/9 anchored to arc edges, 7 as a parallelogram, GPath diagonals for 1/2/7, the 3 locked at v3.14, then single-change fixes to the 5. v3.24 was a documentation and cleanup pass.
- A raster "red stripe" marker (v3.21) made it obvious on screen which digits were still raster.

## 4. Vector-only, layout and data (v3.25–v3.61, 2026-05-15 to 06-24)

| Version (date) | What changed |
|---|---|
| v3.12 (05-04) | **Step pace background color** first appears (color + health platforms) |
| v3.25 (05-15) | **Raster system removed**; new pace spectrum; full day names |
| v3.26–v3.27 (05-15) | Dynamic vertical sizing to the available height; **integer sizes retired**, all animation in pixel heights |
| v3.28–v3.30 (05-16) | 8× faster animation, 2U margins; ROYGBIV pace colors; 8 info lines (pace %, calories, HR, BT, expected steps); health read once a minute from the tick handler (`health_handler` removed) |
| v3.31–v3.36 (05-17/18) | Stacked vs wide info lines; sunrise/sunset; STACK_L; mixed-case months; strict 1U gaps; a drawn border (later removed) |
| v3.37–v3.39 (05-18 to 05-20) | Font metrics measured on device and locked in; margin model (`MARGIN_CANVAS` / `MARGIN_DIGIT`); three-line wide layout; touch used to cycle the background corner radius for evaluation |
| v3.40 (05-21) | Housekeeping and full README/context rewrite |
| v3.42–v3.44 (05-25/26) | Eased animation with anticipation and stagger; countdown boot animation disabled (kept in code) |
| v3.45 (05-27) | **Custom inline config page** (Radium 2 precedent), weather and solar fetch in PebbleKit JS, slot-driven info lines |
| v3.47 (05-28) | Radium icons, more slots, wide combos, drag-to-order config; aplite fixes; info-line arrays moved off the stack (watch "not responding" crash) |
| v3.48–v3.51 (05-29/30) | Digit shadow; split/merge animation between full and stacked; shake toggles full ↔ configured layout; monotonic ease for layout changes (bounce kept for the minute blink) |
| v3.52–v3.54 (05-30 to 06-01) | Config redesign (InfoMode, InfoLayout, separate wide and stacked slots); colon dots travel with hours/minutes; system 12/24-hour setting; sunrise/sunset slot |
| v3.55 (06-01) | **All raster PNG resources removed from the build** (the files remain in `resources/images/` as history) |
| v3.56–v3.58 (06-04/05) | Corner radius previews on buttons; invert option for black-and-white; color config system and color picker |
| v3.59–v3.59u (06-05 to 06-24) | HR fix; UV index; 16 px icons (12 px low-res); data rule "hide > mislead" (UV sentinel −1, 3 h weather timeout); touch code removed; weekly-scope typical steps; resting calories; sleep; stacked minute animations (STACK_L symmetric squish, STACK_R fold); empty wide slots collapse; radius fixed at UNIT×2 to match the stroke |
| v3.60–v3.61 (06-24) | Round support (chalk, gabbro); per-column heights so outer digits follow the circle |
| docs (07-02/03) | `PROJECT_CONTEXT.md` introduced; stale docs and scratch files retired |

## 5. v3.62–v3.63 (2026-08-10/11), design notes

- **Pace palettes.** Sterling asked for three palettes, "medium should be the same as what we had before and light and dark should be the closest we can get to each hue but lighter and darker", with the same number of steps. All three use the same seven thresholds (≤30 / 60 / 90 / 200 / 400 / 700 / 1000 % of the typical steps by this time of day) and colors from the Pebble 64-color palette. After trying the first version (2026-08-10): "colors were good, but the foreground flip was not ideal". On the selector: "this isn't just debug: I want a few options. we'll figure out which should be default later... let's stick with medium for now." The default palette is still open.
- **Colon** gets its own color; default custom scheme is background 32 (`#AA0000`), black shadow, white digits.
- **Sun icon**: filled disc with thin rays, then longer rays with the diagonals corrected.
- **AQI**: stacked slot 29 and wide Temp + UV + AQI slot 30. Sterling (2026-08-11): "we have room for "aqi ##" (and dont we do that for UV?)", so the stacked label became "AQI ##".

## 6. Rejected or retired approaches

| Approach | When | Why it was dropped |
|---|---|---|
| Hybrid raster + vector drawing | v0.1–v0.3 | The early drawn strokes looked bad; raster first to settle layout (Sterling, v0.4) |
| Digit 2 variant 2A | 04-17 | 2B "more consistent" |
| `#` in a resource filename | 04-18 | Invalid filename in CloudPebble; renamed `x` |
| Size-0 squish bitmaps | v1.1–v1.3 | Pushed the app past the 128-resource limit and corrupted other digits |
| A bar across the middle of the 8 | v1.5–v2.8 | The 8 is two overlapping circles (Sterling, ~04-25) |
| Raster digits altogether | v3.25 / v3.55 | Vector digits matched the drawings and scale to any height without resource limits |
| Integer size steps 1–6 | v3.27 | Pixel heights allow smooth animation and exact fitting; size 1 already retired in v3.21f |
| Overshoot "wiggle" on layout changes | v3.20 → v3.51d | Kept for the minute blink only; layout changes ease without overshoot |
| Cycling through every layout on shake (5, then 9 steps) | v3.32–v3.51 | Shake now toggles between full and the configured info layout |
| Drawn screen border | v3.34–v3.38b | Removed |
| Corner-radius evaluation on touch / SELECT / UP | v3.39b–v3.59s | Evaluation tool; radius fixed at UNIT×2 (v3.59u) |
| Touch input | v3.39b–v3.59k | Not working on emery firmware at the time; re-check on emery and gabbro is an open item |
| Clock-format setting in the config | v3.52b | Uses the watch's system 12/24-hour setting |
| Health event handler | v3.30 | Health read once a minute from the tick |
| Placeholder or fake health values | v3.55–v3.59j | "Hide > mislead": show nothing rather than wrong data |
| Countdown boot animation | v3.44 | Disabled, code kept |
| Clay config framework | v3.45 | Custom inline page, as in Radium 2 |

Later rejected approaches (uniform colon pitch on round, scaled rather than measured round heights, 2U gabbro spacing) are in `PROJECT_CONTEXT.md` under the v3.65–v3.70 sections and Known traps.

## 7. The main.c version log (v3.59j to v3.74)

Until 2026-12-12 the top of `src/main.c` carried a running log of every change since v3.59j. It moved here word for word when the file header was cut down to an overview, because some of these notes (v3.59j to v3.59u above all) are recorded nowhere else. `CHANGELOG.md` and `PROJECT_CONTEXT.md` carry the story from v3.62 on.

```text
v3.59j: data caching philosophy — hide > mislead; UV sentinel -1; 3h weather timeout
v3.59k: remove PBL_TOUCH code — non-functional on emery firmware (see PROJECT_CONTEXT, platform facts)
v3.59l: icon-text gap HALF_UNIT; sun icon thick+diagonals; steps fill bounds;
        temp unit spacing; stacked light short format; typical steps via SDK;
        SLOT_TYPICAL_DAY (26): full-day step goal
v3.59m: Weekly scope for typical steps (same-day-of-week, most granular);
        SLOT_CALORIES_TOT (27): resting+active; SLOT_SLEEP (28): sleep duration
v3.59n: fix wide mode digit freeze — apply pending time at blink bottom (not in SQUISH)
v3.59o: stacked minute animation — STACK_L: Option A (symmetric), STACK_R: Option B (fold)
v3.59p: fix stacked full-height bug; fix blink travel (H_ABSOLUTE_MIN floor); naming pass
v3.59q: wide mode empty slots collapse — digit height computed from actual rendered count
v3.59r: sun icon rays doubled to stroke_width 2 for better visibility
v3.59s: remove UP button radius debug feature
v3.59t: restore rounded rect background (fixed radius UNIT*3)
v3.59u: background radius corrected to UNIT*2 (matches digit stroke weight)
v3.60: round platform support (chalk+gabbro, full mode only); faster wide blink (BLINK_STEP 6→8)
v3.61: round per-column heights — outer digits shorter to follow circle, no clipping;
       cy centered at ub midpoint on round
v3.62: sun icon filled disc + thin rays; three pace palettes (dark/medium/light);
       greys in palette; colon separate color; default custom bg = dark red
v3.63: sun icon rays longer + correct diagonal directions; AQI slot (29);
       wide combo slot temp+UV+AQI (30); AQI message key 34; AQI stacked labeled "AQI ##"
v3.64: gabbro split from chalk -- Pebble Round 2 is 260x260 (UNIT=8, own slot positions and
       round column heights), it was wrongly sharing chalk's 180x180 block;
       heart-rate availability check fixed (health_service_metric_accessible always reports
       HR unavailable -- use aggregate_averaged_accessible with a point-in-time range)
v3.65: gabbro colon spacing -- slots now use emery's pitch (digit slot to colon slot = 28px =
       3.5 UNIT, not a full SLOT_W of 40) so the gap across the colon is 3 UNIT, not 6.
v3.66: chalk colon spacing -- same 3.5 UNIT digit-slot-to-colon pitch (21px at UNIT 6), so the
       colon dot is 1 UNIT from each neighboring glyph (was a uniform 30px pitch = 2.5 UNIT).
v3.67: round heights raised (chalk 108/150, gabbro 176/224 -- 2U clearance at column centre,
       >=1U at glyph corners, measured against the bezel); wide and stacked L/R layouts now
       work on round. Wide: short-format lines only, 2 above + 2 below (chalk 1 + 1), inset
       to fit the chord. Stacked: top row tops / bottom row bottoms stretch to each column's
       full-view bound, the other ends meet at the middle gap; info column clamped to the chord.
v3.68: gabbro digit spacing 1U -> 2U (digit-to-digit and digit-to-colon-dot gaps are both 16px; glyph
       span 30..230). Wider spacing pushes the outer glyphs toward the bezel, so the full-view round
       heights drop to keep >=1U corner clearance (gabbro 176/224 -> 136/216). Stacked layouts keep
       their own 1U pitch (STACK_SLOT_W = 5 UNIT) and their own bounds (ROUND_STACK_*_H), so the info
       column keeps its width (superseded in v3.69, below). Chalk unchanged (see PROJECT_CONTEXT for the 1.5U / 2U trade-off).
v3.69: gabbro stacked layouts follow the full-view spacing and placement: the stacked pair sits on the
       full-view hour (STACK_L) or minute (STACK_R) slots with the same 2U pitch, and uses the
       full-view bounds (136 / 216). The info column keeps its own height (ROUND_STACK_INFO_H) and
       its 1.5U gap to the digits, so it starts 8px further left than in v3.68.
v3.70: gabbro digit spacing 2U -> 1.5U (12px gaps; SLOT_W 44, glyph span 38..222; slots 34/78/108/142/186)
       because 2U crunched the stacked rows. Heights re-measured: 158 / 224 (full, wide, stacked bounds).
       Round quick look (Timeline peek): full mode pins the digit tops and lifts only the bottoms to
       clear the peek; wide and stacked info modes ignore it (laid out on the full screen, nothing moves).
2026-12-03 (no version bump): Quick View fit. Rect wide lets the peek cover the bottom info lines and
       squishes the digits only once the peek reaches them (then crops up to 1 UNIT, then drops top
       lines innermost first); round wide does the same (bottom lines hidden, digit bottoms above the
       peek); rect stacked keeps its line pitch under the peek; day slot short ("Wed") off full-width
       lines; wide blink can squish to H_ABSOLUTE_MIN. Full-screen layouts are unchanged.
v3.71: info lines fit to their space. Each option has up to four forms, longest first, and a line
       draws the longest that fits (then without its icon, then the shortest, overflowing slightly);
       no more "..." or cuts, and right / centered lines keep their alignment. Wide and stacked use
       the same forms (the wide-only text is gone), so four wide-only variants became combos:
       steps · distance (31), calories · heart (32), active · resting cal (33), and pace now maps
       to typical · pace (19). Settings persist as bytes (key 7, CFG_VERSION 7; v6 is converted).
       Moon icon for sleep and night-time light left. See docs/info-line-overflow-plan.md.
v3.72: the default info mode is "1 min" (time alone at rest, info lines for a minute after a shake;
       Debug was the default before; since 2026-12-10 the default is "Shake", at Sterling's word: "1 min" reads
       as a bug if you don't know what's up). The settings page moved to src/pkjs/config.js, built on the
       settings kit Radium 2 shares; Debug is offered there again, last.
v3.73: rect wide mode at full screen lets the digits shrink below H_MIN to fit between the info
       blocks, so three lines above and three below on a 168 px screen no longer touch the digits.
v3.74: the shared color rules. Pace palettes take Radium's ring hues with digits that read on every step
       (see prv_pace_color); Custom colors get the 32 shared presets on the settings page.
2026-12-06 (no version bump): review fixes. Showers, snow showers and storms get their own weather
       words; solar times are stored as timestamps and expire (prv_solar_window); incoming modes are
       range-checked with the shipping default as fallback; settings are saved only when they change.
```

## 8. Not recovered

- The Photoshop source files for the digits (only the exported PNGs exist, in `resources/images/`).
- The design notes behind v3.64–v3.70 beyond what `PROJECT_CONTEXT.md` records, and the helper scripts `tbsim.py`, `gapscan.py` and `verify370.py`.
- `resources/images/dummy-1..3.png` are from a 2026-04-25 diagnostic for an emery image offset; `dummy-3.png` had an invalid PNG signature at the time. They are not part of the build.
