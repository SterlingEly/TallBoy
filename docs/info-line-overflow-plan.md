# TallBoy info-line overflow plan (from the Radium/TallBoy info-line design notes, 2026-11-06 to 2026-11-08; exported 2026-12-03)

Status: **implemented in v3.71 (2026-12-04)**; the "As built" section below is what the code does now. The rest of this file is the original plan and the measurements it rests on, kept for reference (its line numbers and function names describe v3.70). The Radium half of the work is in the Radium2 repo: `docs/info-line-audit.md`, `docs/info-line-curation-plan.md` and `PROJECT_CONTEXT.md` there.

## As built (v3.71)
- **One text per option, several lengths.** `prv_slot_forms()` writes up to four forms of each option, longest first. `draw_info_line()` draws the first form that fits the line with its icon (2 px of overflow allowed), then the first that fits without the icon, then the shortest form overflowing slightly. Nothing is cut or ellipsized, and right and centered lines stay aligned because the text box is always exactly as wide as the text. Layouts where the longest form already fitted look the same as v3.70.
- **Wide and stacked use the same forms.** The old `wide` flag is gone: a wide line simply has room for a longer form. Four options used to draw a second value on wide lines only; those are combos of their own now, and saved wide settings move to them (watch: `prv_migrate_wide_slot`; phone: `loadSettings`):

| Old option on a wide line | Drew | Now |
|---|---|---|
| Steps (6) | steps · distance | Steps · distance (31) |
| Active calories (10) | calories · heart rate | Calories · heart (32) |
| Total calories (27) | active · resting | Active · resting cal (33) |
| Pace % (9) | typical · pace | Typical · pace (19) |

- **Settings are stored as bytes** (persist key 7, `CFG_VERSION` 7), because IDs above 31 no longer fit the old 5-bit packing. v6 settings are read and converted once; the old keys 2-4 are deleted on the next save.
- **Pickers (phone):** one grouped list for both layouts (Time & date, Activity, Body, Weather & air, Sun & light, Combos, Device). The stacked column doesn't offer combos; aplite doesn't offer health options; heart rate is offered only on watches with the sensor; round watches show only the wide rows they draw (chalk 1 + 1, gabbro 2 + 2). A saved choice the watch can't show stays selected and is marked. Debug is not offered.
- **Forms, longest first** (examples at the widest values; a combo always ends with its first value alone, so it never disappears when its second value is missing):
  - Day: `Wednesday` / `WED`. Date: `September 30` / `SEP 30`. Day & date: `Wednesday, September 30` / `Wednesday, Sep 30` / `WED SEP 30` / `WED 30`. Short forms are all caps with a two-digit day (`DEC 08`), the same as Radium (2026-12-11); the widths in the tables below were measured on the older title-case short forms. Since 2026-12-15 day & date picks between `WED SEP 30` and `WED 30` by the widest date ("Always SUN 14"; see PROJECT_CONTEXT.md, "What is working"), so a narrow line shows `WED 30` every day.
  - Weather: `100 F, partly cloudy` / `100 F`. UV: `UV index 11` / `UV 11`. Sunrise and sunset: `10:59am` / `10:59a`.
  - Day length: `13h 59m daylight` / `13h 59m` / `13h59m`. Light left: `13h 59m daylight left` (or `til sunrise`) / `13h 59m left` / `13h 59m` / `13h59m`; the icon is the sun by day and the moon by night.
  - Steps: `99,999 steps` / `99,999`. Typical by now: `typical 99,999` / `typ 99,999` / `typ 99k`. Typical day: `typical 99,999 steps` / `day 99,999` / `day 99k`. Calories: `9999 cal` / `9999`. Heart rate: `199 bpm` / `199`. Sleep: `12h 59m sleep` / `12h 59m` / `12h59m` (moon icon).
  - Combos: Steps · distance, Steps · typical, Typical · pace, Calories · heart, Active · resting cal (`9999 active · 9999 resting` / `9999 + 9999 cal` / `19998 cal`), Temp · UV, Temp · UV · AQI, Sunrise · sunset, UV · light left, Battery · Bluetooth.
- **Memory:** each line holds its forms in `INFO_FORMS_BUF` bytes (80 with health, 72 on aplite). Wide layouts keep three line buffers above and three below, the stacked column eight.
- **QA:** `tools/qa/tallboy_qa.py` has `wide_worst`, `wide_worst2`, `stack_worst` and `stack_worst2`, which fill every line with its widest realistic value on all seven platforms.

## Where the code is (as read 2026-11-07 at `main` ~2352 lines; line numbers drift)
- Slot text: `prv_slot_text(buf, len, slot, t, wide)` (about lines 1080-1385). Mixed-case text (`Wednesday`, `Mon, May 10`), middle dot `DOT` = `" · "`.
- Drawing: `draw_info_line(ctx, line, y, col_x, col_w, align)` (about lines 1001-1062) with **three** `GTextOverflowModeTrailingEllipsis` calls (stacked left/right and wide/centered).
- Stacked column widths: `prv_stacked_geom` (about lines 1538-1563): rect 144 = 71 px, chalk = 89, emery = 99, gabbro = 133. Wide width = screen width - 2.
- Slot IDs 1-30 are persisted; **never renumber.** Slots 17-20 and 24-27, 30 are combos or wide-only.

## Measured facts that apply to TallBoy
- Per-glyph widths of Gothic 18 Bold (rect and chalk) and Gothic 24 Bold (emery and gabbro): digits 8 / 10, narrow glyphs (`I i l j , . : space`) 3-4 / 4, `M W m w` 12 (14 for `m` at 24), `%` 14 / 17. Width = sum of glyph advances (no kerning). Middle dot is 4 px (12 px with its two spaces) at both sizes. Same on every platform.
- `GTextOverflowModeFill` never wraps or ellipsizes, but when text is wider than its box it **ignores right and center alignment**, anchors at the box's left edge and runs off to the right (measured on gabbro and emery, 2026-11-07, with far-too-wide rulers).
- Sterling's preference (2026-11-06): slight overflow is better than "..." or a cut; nothing huge.

## Plan for the ellipsis sites
A plain swap to Fill is not enough: TallBoy's stacked-right column is right-aligned and wide lines are centered, so an overflowing line would jump to the left edge and spill. Preferred: before drawing, measure the string (`graphics_text_layout_get_content_size` with Fill, left-aligned, in a wide rect) and, if it does not fit the column, pick the next shorter form (table below) or truncate by characters until it fits, then draw with Fill so the alignment works. Test on device before and after; every layout that fits today must look unchanged (form 1 is today's text).

## Forms to add (TallBoy; widths px at Gothic 18 / Gothic 24)
| Slot | Form 1 (today) | Form 2 | Form 3 |
|---|---|---|---|
| Stacked day | Wednesday 75/82 | Wed 28/30 | |
| Stacked day+date | Mon, May 10 84/92 | Mon 5/10 64/73 | Mon 10 48/54 |
| Typical steps (stacked; `SLOT_EXP_STEPS`, `SLOT_TYPICAL_DAY`) | typ 99,999 70/83 | typ 12k 49/57 | 4,200 36/44 |
| Wide day+date | Wednesday, September 10 176/196 | Wednesday, Sep 10 128/142 | Wed, Sep 10 81/90 |
| Wide weather | 100 F, partly cloudy 132/148 | 100 F, cloudy 88/100 | 100 F 36/43 |
| Wide steps+distance | 12,345 steps · 4.2mi 132/151 | 12,345 · 4.2mi (about 100/118) | |
| Wide steps+typ | 99,999 steps · typ 99,999 166/192 | 99,999 · typ 99,999 126/149 | 99,999 · typ 99k 105/123 |
| Wide calories total | 9999 active · 9999 resting 173/198 | 9999 + 9999 cal 106/124 | 9999 · 9999 76/92 |
| Wide temp+UV+AQI | 100 F · UV 11 · AQI 42 140/159 | 100 F · UV 11 86/99 | |
| Wide light left | 13h 59m daylight left 142/162 | 13h 59m left 84/98 | |
| Wide UV+light | UV 11 · 13h 59m light 140/160 | UV 11 · 13h 59m 106/123 | |

Sterling, 2026-11-07: "the mon, may 10 formatting is too long, it seems so, need to cull that option from that size's layout" (144x168 rect stacked). Shorthand is fine; overlapping options (two-line "Wednesday" + "March 10" and one-line "Wed Mar 10") stay.

## Redundant options seen in the code (do not delete IDs; merge in the picker only)
- `SLOT_EXP_PACE` and `SLOT_PACE` read identically in wide mode.
- `SLOT_SUN_TIMES` in stacked mode shows only the sunrise (same as `SLOT_SUNRISE`).
- `SLOT_TYPICAL_DAY` and `SLOT_EXP_STEPS` both read "typ N" in stacked mode, for different numbers (full-day total versus so-far).

## Picker plan (approved by Sterling 2026-11-07; applies to both faces)
Group by topic, priority order inside a group, alphabetical as the fallback: Time & date, Activity, Body, Weather & air, Sun & light, Combos, then Device (battery, Bluetooth) last. Hide options that cannot show in the slot or on the platform (combos in small slots, heart rate without the sensor, and so on). Radium and TallBoy should offer the same info options unless there is a reason not to; TallBoy's wide combos are the starting list for Radium.

## Measured slack tables (before any change)
The numbers below are from Radium's DEBUG_MEASURE glyph table. Round screens are additionally limited by the bezel, which is not modeled (chalk and gabbro figures are upper bounds). The Dec 3 emulator screenshots (11 fake-data scenarios on 7 platforms) agree on the 144 px rect and chalk truncations but were not compared line by line.

## TallBoy: stacked column (info beside the stacked time digits)
Available width = column width (rect/chalk/emery/gabbro: 71 / 89 / 99 / 133 px; computed from `SIDE_MARGIN` and the slot pitch in TallBoy's `prv_stacked_geom`); icon lines also subtract icon + gap (15 px on rect/chalk, 20 px on emery/gabbro). Round screens (chalk, gabbro) are additionally limited by the bezel, which is NOT modeled here, so chalk/gabbro numbers are upper bounds. TallBoy uses the trailing-ellipsis overflow mode, so a miss costs the overflow plus the "...".
| Slot | Text | w@18 | w@24 | rect 144 | chalk 180 | emery 200 | gabbro 260 |
|---|---|---|---|---|---|---|---|
| Day | `Wednesday` | 75 | 82 | ✗ -4 | ✓ +14 | ✓ +17 | ✓ +51 |
| Date | `May 10` | 48 | 54 | ✓ +23 | ✓ +41 | ✓ +45 | ✓ +79 |
| Day+Date | `Mon, May 10` | 84 | 92 | ✗ -13 | ~ +5 | ✓ +7 | ✓ +41 |
| Temp (icon) | `100 F` | 36 | 43 | ✓ +20 | ✓ +38 | ✓ +36 | ✓ +70 |
| Weather (icon) | `100 F` | 36 | 43 | ✓ +20 | ✓ +38 | ✓ +36 | ✓ +70 |
| Steps (icon) | `99,999` | 44 | 54 | ✓ +12 | ✓ +30 | ✓ +25 | ✓ +59 |
| Distance (icon) | `99.9mi` | 44 | 52 | ✓ +12 | ✓ +30 | ✓ +27 | ✓ +61 |
| Typical (so far) (icon) | `typ 99,999` | 70 | 83 | ✗ -14 | ~ +4 | ✗ -4 | ✓ +30 |
| Pace (icon) | `999%` | 38 | 47 | ✓ +18 | ✓ +36 | ✓ +32 | ✓ +66 |
| Calories (icon) | `9999` | 32 | 40 | ✓ +24 | ✓ +42 | ✓ +39 | ✓ +73 |
| Heart (icon) | `199` | 24 | 30 | ✓ +32 | ✓ +50 | ✓ +49 | ✓ +83 |
| Sunrise (icon) | `12:59pm` | 56 | 67 | ~ +0 | ✓ +18 | ✓ +12 | ✓ +46 |
| Sunset (icon) | `12:59pm` | 56 | 67 | ~ +0 | ✓ +18 | ✓ +12 | ✓ +46 |
| Daylight (icon) | `13h59m` | 52 | 63 | ~ +4 | ✓ +22 | ✓ +16 | ✓ +50 |
| Battery (icon) | `100% +` | 52 | 61 | ~ +4 | ✓ +22 | ✓ +18 | ✓ +52 |
| Bluetooth (icon) | `no bt` | 34 | 38 | ✓ +22 | ✓ +40 | ✓ +41 | ✓ +75 |
| Sun times (icon) | `12:59pm` | 56 | 67 | ~ +0 | ✓ +18 | ✓ +12 | ✓ +46 |
| UV (icon) | `UV 11` | 38 | 44 | ✓ +18 | ✓ +36 | ✓ +35 | ✓ +69 |
| Light left (icon) | `13h59m` | 52 | 63 | ~ +4 | ✓ +22 | ✓ +16 | ✓ +50 |
| Typical day (icon) | `typ 99,999` | 70 | 83 | ✗ -14 | ~ +4 | ✗ -4 | ✓ +30 |
| Cal total (icon) | `99999` | 40 | 50 | ✓ +16 | ✓ +34 | ✓ +29 | ✓ +63 |
| Sleep (icon) | `12h59m` | 52 | 63 | ~ +4 | ✓ +22 | ✓ +16 | ✓ +50 |
| AQI (icon) | `AQI 500` | 50 | 58 | ✓ +6 | ✓ +24 | ✓ +21 | ✓ +55 |

## TallBoy: wide mode (full-width lines, centered)
Available width = screen width - 2. Round screens are limited by the bezel at the line position (not modeled; upper bound). Rows are the longest forms; many are combined metrics.
| Slot | Text | w@18 | w@24 | rect 144 | chalk 180 | emery 200 | gabbro 260 |
|---|---|---|---|---|---|---|---|
| Day | `Wednesday` | 75 | 82 | ✓ +67 | ✓ +103 | ✓ +116 | ✓ +176 |
| Date | `September 10` | 93 | 106 | ✓ +49 | ✓ +85 | ✓ +92 | ✓ +152 |
| Day+Date | `Wednesday, September 10` | 176 | 196 | ✗ -34 | ~ +2 | ~ +2 | ✓ +62 |
| Temp (icon) | `100 F` | 36 | 43 | ✓ +91 | ✓ +127 | ✓ +135 | ✓ +195 |
| Weather (icon) | `100 F, partly cloudy` | 132 | 148 | ✗ -5 | ✓ +31 | ✓ +30 | ✓ +90 |
| Steps (icon) | `99,999 steps · 99.9mi` | 140 | 161 | ✗ -13 | ✓ +23 | ✓ +17 | ✓ +77 |
| Distance (icon) | `99.9mi` | 44 | 52 | ✓ +83 | ✓ +119 | ✓ +126 | ✓ +186 |
| Typical (so far) (icon) | `typ 99,999` | 70 | 83 | ✓ +57 | ✓ +93 | ✓ +95 | ✓ +155 |
| Pace (icon) | `typ 99,999 · 999%` | 120 | 142 | ✓ +7 | ✓ +43 | ✓ +36 | ✓ +96 |
| Calories (icon) | `9999 cal · 199 bpm` | 124 | 144 | ~ +3 | ✓ +39 | ✓ +34 | ✓ +94 |
| Heart (icon) | `199 bpm` | 56 | 66 | ✓ +71 | ✓ +107 | ✓ +112 | ✓ +172 |
| Sunrise (icon) | `12:59pm` | 56 | 67 | ✓ +71 | ✓ +107 | ✓ +111 | ✓ +171 |
| Sunset (icon) | `12:59pm` | 56 | 67 | ✓ +71 | ✓ +107 | ✓ +111 | ✓ +171 |
| Daylight (icon) | `13h59m` | 52 | 63 | ✓ +75 | ✓ +111 | ✓ +115 | ✓ +175 |
| Battery (icon) | `100% +` | 52 | 61 | ✓ +75 | ✓ +111 | ✓ +117 | ✓ +177 |
| Bluetooth (icon) | `no bt` | 34 | 38 | ✓ +93 | ✓ +129 | ✓ +140 | ✓ +200 |
| Sun times (icon) | `12:59pm · 12:59pm` | 124 | 146 | ~ +3 | ✓ +39 | ✓ +32 | ✓ +92 |
| Steps+Typ (icon) | `99,999 steps · typ 99,999` | 166 | 192 | ✗ -39 | ✗ -3 | ✗ -14 | ✓ +46 |
| Typ+Pace (icon) | `typ 99,999 · 999%` | 120 | 142 | ✓ +7 | ✓ +43 | ✓ +36 | ✓ +96 |
| Bat+BT (icon) | `100% + · no bt` | 98 | 111 | ✓ +29 | ✓ +65 | ✓ +67 | ✓ +127 |
| UV (icon) | `UV index 11` | 78 | 88 | ✓ +49 | ✓ +85 | ✓ +90 | ✓ +150 |
| Light left (icon) | `13h 59m daylight left` | 142 | 162 | ✗ -15 | ✓ +21 | ✓ +16 | ✓ +76 |
| UV+Light (icon) | `UV 11 · 13h 59m light` | 140 | 160 | ✗ -13 | ✓ +23 | ✓ +18 | ✓ +78 |
| Weather+UV (icon) | `100 F · UV 11` | 86 | 99 | ✓ +41 | ✓ +77 | ✓ +79 | ✓ +139 |
| Typical day (icon) | `typical 99,999 steps` | 134 | 152 | ✗ -7 | ✓ +29 | ✓ +26 | ✓ +86 |
| Cal total (icon) | `9999 active · 9999 resting` | 173 | 198 | ✗ -46 | ✗ -10 | ✗ -20 | ✓ +40 |
| Sleep (icon) | `12h 59m sleep` | 95 | 109 | ✓ +32 | ✓ +68 | ✓ +69 | ✓ +129 |
| AQI (icon) | `AQI 500` | 50 | 58 | ✓ +77 | ✓ +113 | ✓ +120 | ✓ +180 |
| Temp+UV+AQI (icon) | `100 F · UV 11 · AQI 500` | 148 | 169 | ✗ -21 | ✓ +15 | ✓ +9 | ✓ +69 |

## Open
- Model the round bezel for stacked columns and wide lines on chalk and gabbro.
- Build and device-test the ellipsis replacement and the forms above; check zero-slack cases (rect stacked `12:59pm` is exactly 0 px).
- Decide which duplicate options to merge in the picker.

## Emulator measurement, 2026-12-04
Built on all 7 platforms with worst-case fake data (Wednesday, September 30; 99,999 steps; 100 F partly cloudy; AQI 500; 10:59am sunrise) and logged each line's drawn width against its box. Round boxes were clipped to the bezel chord per row.

Usable width per line (px):
| Platform | Wide | Stacked |
|---|---|---|
| 144 px rects (aplite, basalt, diorite, flint) | 6 lines × 142 | 8 × 71 |
| emery | 6 × 198 | 8 × 99 |
| chalk | 2 lines drawn (top, bottom) × 74 | 5 rows: 66 / 78 / 83 / 78 / 66 |
| gabbro | 4 rows: 96 / 160 / 160 / 96 | 6 rows: 91 / 112 / 123 / 123 / 113 / 91 |

Results: 291 lines measured, 232 fit, 31 fit only by dropping the icon, 28 are cut with "...". Every cut is on a 144 px rect or chalk.
- Rect wide: `Wednesday, September 30` 176 vs 142; steps·typical 166; active·resting 173; temp·UV·AQI 148; steps·distance 148.
- Rect stacked: `Wed, Sep 30` 81 vs 71 (chalk edge rows 66).
- Emery wide: the long combos fit only without their icon. Gabbro fits everything; tightest is `Wed, Sep 30` with 1 px to spare.
- `typ 99,999` loses its icon in stacked on every platform except gabbro.
- Round wide draws fewer lines than the picker offers (chalk 2 of 6, gabbro 4 of 6).
- Stacked calories (`9999`, `19998`) carry no unit.

Proposed next step (not built, waiting on a decision): replace the wide/stacked text switch in `prv_slot_text` with "longest form that fits the measured box", up to three forms per option, 2 px overflow allowed, icon dropped last, never an ellipsis. With those forms every option fits every slot except "Typical day" in chalk's 66 px edge rows; combos fit only in boxes of about 105 px (Gothic 18) or 115 px (Gothic 24) and up.
