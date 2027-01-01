# TallBoy changelog

Version-by-version history: `docs/history.md` (v0.1–v3.61) and the version sections in `PROJECT_CONTEXT.md` (v3.62 onward). This file logs fixes and cleanup from handoff passes that do not bump the version.

## Unreleased

### Settings page: switches keep their size (2027-01-01; internal v3.98; build 23)
- **Every on/off switch on the settings page had stretched across its row**, with the knob left near the middle whether it was on or off: a row label's style (`flex:1`) outranked the switch's own. Found by rendering the pages in a real browser during the round 3 self test; fixed in settings kit 12, the copy all three faces ship.

### Settings page: a pace line under the name (2027-01-01; internal v3.97; build 22)
- **TallBoy's line under the name now evokes its pace colors**: on-pace green with the Medium palette's neighbors at the ends, yellow (just behind) on the left and blue (just ahead) on the right (Sterling: "mostly green with yellow and blue on the sides"). Plain teal on black-and-white watches.

### Settings page: a line under the name (2027-01-01; internal v3.96; build 21)
- **Every settings page now has a full-width line between the name and the preview**, the same 3 px line on all three faces, each in its own color and treatment (Sterling: "let's do the full width lines for all… keep them simple with the same size line for all and differentiate by color / treatment"). Here it is TallBoy's teal, plain. It comes from settings kit 11, the copy all three faces ship.

### Self review before round 3 (2027-01-01; internal v3.95)
- **Bluetooth goes through `connection_service`**, the API Radium and Bar Graph use, instead of the older `bluetooth_connection_service` alias; the handler and what it does are unchanged (aplite heap 1,864 B free, 8 B less).
- **Tidier notes:** the pace palette comment says what each tier is and leaves its history to `PROJECT_CONTEXT.md`. The preview build came out the same.

### Preview: smaller package (2026-12-31; internal v3.94; preview, not on main)
- **The .pbw no longer carries `pebble-js-app.js.map`**, the source map the SDK writes next to the phone code. It only maps phone-side error traces back to source lines, and since the live settings preview it was about 360 KB, close to half the package; the package is now about 0.72 MB, was 1.2 MB. `wscript` drops it from the bundle (`leave_out_js_source_map`); the map is still written to `build/` for debugging. The watch code is unchanged, and the build installs and runs on the Classic and Time Round emulators (Pebble's 2016 firmware).

### Preview: Weather shows its fit, like the watch (2026-12-25; internal v3.93; preview, not on main)
- **The preview's sample weather is now clear, not partly cloudy.** Sterling, comparing the preview with his Round 2: "Can the live preview use the same truncation rules as the face?" It already ran the face's own fit code, but "72 F, partly cloudy" never fits a stacked line, so the Weather line always fell back to "72 F" and looked the same as Temperature. "72 F, clear" now shows where a line has room and drops to "72 F" on the shorter top and bottom lines of the Round 2, as his watch does with "60 F, rainy". A sweep of every info option on four watches found no other line whose sample text hides a form. Bluetooth shows nothing because the preview's phone is connected, as on the watch.
- The SDK stand-in now logs every string drawn (`sh_text_log`), so a test can read which form of each line the face chose.

### Live preview on every watch (2026-12-24; internal v3.92; preview, not on main)
- **The settings page's live preview now works on all seven watches** (Sterling: "we should roll out live config to all faces"), not only Time 2 and Round 2. Each watch's build is gzipped before it goes into the app (about 50 KB a watch, was 118), so the app carries all seven for about the size two took before; the page undoes the gzip with the phone browser's `DecompressionStream`, and a phone too old for it gets the page without a preview, and a note.
- **The preview kit is now shared with Radium and Bar Graph** (`tools/preview/`, `src/pkjs/preview.js`, the same files in each repo): `face.c` builds whichever face's source, `gen_fonts.py` picks up the system fonts the source names, and the SDK stand-in gained what Radium and Bar Graph call (the frame buffer, paths, a small heap, a few services). On Classic (aplite) the SDK's own macros stand for health and Quick View.
- **`src/pkjs/message.js`:** the settings-to-watch message, moved out of `index.js` so the preview runs the very function the phone sends with (copied into the page as source). It also says what the preview shows that a still picture can't wait for: the info lines appear at once in Shake and 1 min.

### Settings page: smaller pinned preview, clearer sections (2026-12-24; internal v3.91; preview, not on main)
- **The live preview opens and updates in the Pebble app** (Sterling, on build 16: "Wow, the live configurator is awesome!"). Since it stays pinned, it now takes less room ("zero internal margin/padding and move disclaimer out of pinned box", "black background on pinned box"): no padding, on black, round faces with clear corners so the black shows as the bezel, and "Preview with sample data." below the box, where it scrolls away.
- **A button at the bottom left switches the preview between 1:1 pixels and half size** (Sterling: "1:1 pixels vs either half size and/or a fixed (smaller) height"); half size is smoothed, so the text stays readable, and halves the pinned box's height. The page remembers the choice where the phone lets it store one.
- **Wide and stacked lines each get their own section**, Wide Lines and Stacked Lines, with Units (temperature, distance) after them, in place of one Info Lines card with two captions (Sterling: "wide vs stacked mode config get lost with each other"). Each section shows only when its layout is in use; Debug shows both.

### Live preview on the settings page (2026-12-24; internal v3.90; test build, not on main)
- **The settings page shows the face at the top and redraws it as you change things.** Sterling: "I'd also be very interested to see the live preview in the config page." The preview is TallBoy's own `src/main.c` built as WebAssembly with a small stand-in for the SDK (`tools/preview/`), so it is the watch's own layout and text, not a copy (on the emulator's shots it matched to within a pixel at round edges). It uses fixed sample data, labelled on the page, and stays in view at the top while the settings below it change.
- **This build is a test of whether the Pebble app's settings page can load it.** Only Time 2 and Round 2 carry a preview (about 118 KB each in the page); other watches get the page as before. If the phone can't run it, the page says so and works as before.
- `config.js`: the page's `save()` is split into `collect()` (the settings object) and `save()`, so the preview draws exactly what Save would send.

### Main plus extra on wide lines (2026-12-24; internal v3.89; preview, not on main)
- **Each wide line now picks a main value and, optionally, an extra** ("+ if there's room") that joins it, "6,234 steps · 115%", only when the pair fits; when it doesn't, the extra drops and the main value fits on its own as before. Sterling, on the mock: "I think that picker really has legs... It also allows us more combos without a huge picker", with extras from "similar/related categories", and pairs that "work 2-way". The settings kit (version 10) lists the pairs once (`EXTRA_PAIRS`): steps with distance, pace, typical by now, typical day or active calories; distance with pace; typical by now with pace; active or total calories with heart rate; day & date with temperature; temperature, UV and air quality with each other; weather with UV or air quality (weather is never an extra: too long); UV or day length with day/night left; battery with Bluetooth. Each value offers the other as its extra.
- **Nine combos split into a main and an extra and leave the wide pickers:** day & date · temp, steps · distance, steps · pace, steps · typical, typical · pace (now pace + typical, so the pace is still what stays), calories · heart, temp · UV, UV · day/night left and battery · Bluetooth. Saved settings move over once, when the settings page loads (`loadSettings`, format v3). Day & date, Sunrise · sunset, Active · resting cal and Temp · UV · AQI stay single options: each shrinks as a whole. The old combo IDs still draw, so a watch whose settings page hasn't been opened looks the same.
- **Watch:** `build_lines()` builds the extra's forms into `InfoLine.xtext`; `draw_info_line()` tries each pairing of the two values' forms, the main value shortening first, before falling back to the main value alone. The extra keeps its own wording ("72 F · UV index 6", "412 cal · 72 bpm") and shortens only when the main value can't make room. It never shrinks to a bare number: next to another value it has no icon, so "412 · 72" would say nothing; its last form with a unit or label is as short as it goes. Free heap on Classic: 1,872 B (12 B less; it draws no extras). New message key `CfgWideExtra` (41, a 6-byte array) and persist key 10. A large line takes no extra. The stacked column has no extra picker (too narrow). First-run wide lines: steps + distance below, as the old steps · distance combo drew.
- **Classic (aplite) keeps the combos** and draws no extras (`HAS_EXTRA` 0): it is short of memory. Its settings page is unchanged.
- Settings saved by an older page reset nothing; a saved split combo just becomes its pair.

### More room between small lines and the time (2026-12-24; internal v3.88; preview, not on main)
- **Small info lines in the wide layout now sit half a unit further from the digits** (4 px on Time 2 and Round 2, 3 px on Time Round and the 144 px rects), with no change to the spacing between the lines themselves. Sterling, on the wrist: "I do wish there were just a bit more margin around small info lines… but not necessity more between them, just them and time." A large side keeps its own margin (`LG_MARGIN`), and an empty side adds nothing. Round and rect alike; the digits give up the gap's height (8 px shorter on the Round 2 with small lines above and below).
- **Round sizing settled on build 13's rule** after a mock where each digit sized on its own (Sterling: "kinda cool, but feels chaotic. Seems best to expand to fill the circle and compress evenly as if being pushed by a full line “plate”"). The digits fill the circle; info lines push them as a flat plate the full width of the face, so the middle columns are as tall as the outer ones or taller, and once the plate reaches the outer columns all four compress evenly.

### Round: the time fills the room the lines leave (2026-12-24; internal v3.87; preview, not on main)
- **On the round watches the digits now grow into whatever space the info lines leave.** Sterling, on the wrist: "Tallboy time should always expand to fill available space: so a single small info line should provide for larger digits." Since 2026-12-17 a side with lines had one flat digit edge pulled in to the outer columns' bezel bound, so the digits stopped there (158 px on the Round 2) however few lines there were. Now the inner columns reach the lines, and the outer columns go as far as the bezel lets them. Round 2 with one line above and one below: 186 px, was 158; one line above: 206, was 190. Two and two, large lines and Quick View are unchanged (there the lines already set the height). Rect watches already filled the space.

### Large lines: None means none, combos hidden (2026-12-24; internal v3.86; preview, not on main)
- **Fixed: None on a large line showed the next slot.** Sterling, on the wrist: "Top large line: picking "none" gives temp." A large side fell through to its second slot (hidden on the page, still holding Weather). It now shows only Above 1 or Below 1, and nothing when that is None; the other slots keep their values for Small. Above and below alike, on every watch with large lines.
- **A Large side's picker hides the combos** instead of greying them out, as the rest of the page hides what a watch can't show (Sterling: "Can you just hide unavailable options for large?"). A combo already chosen stays, marked "(too wide here)".

### Large lines: short and simple, more margin (2026-12-24; internal v3.85; preview, not on main)
- **Sterling's calls on the build 10 preview:** "Combos or anything that doesn't fit can be dropped for large. Large should be short & simple. But the large text needs more margin. Maybe a unit? A large line should take less than two lines". On round, the line moves "so that the worst case day/date fits within 2px. Then that's essentially our character limit." Defaults: "I'll spec defaults per platform later, but thinking just large date & day at bottom", so they stay Small for now.
- **A large side shows only its first chosen slot**, and nothing when that slot is a combo or none of its forms fits; the digits then take the room. The settings page greyed combos out in a Large side's picker (hidden since v3.86).
- **A full unit of margin** above and below a large line (it was half a unit): 29 px a block on the 144 px watches (two small lines take 31) and 28 px on the Time 2 and Round 2 (40).
- **Round 2:** the large line moved out from 34 px to 28 px from the edge, where the widest day & date has 2 px to spare at each end of its capitals; that width is the large line's limit there.

### Large wide info lines (2026-12-23; internal v3.84; preview, not on main)
- **Each side of the wide layout can show one large line instead of its small ones** (settings: Wide layout > Above size / Below size, Small or Large; Small by default). Sterling's rules: picked per side, never automatic ("you'd pick large and get 1 slot or small and get 2"); small and large never mix on one side; it "should def fit Wed Dec 13 on all applicable platforms" and "should look more like bar graph and the widgets".
- **Fonts:** Leco 26 Bold, Bar Graph's own date font, on the Time 2 and Round 2, written in capitals ("when using leco, all caps"); Gothic 28 Bold on the Time, Time Steel, Pebble 2 and Pebble 2 Duo, where nothing bigger fits "WED MAY 28". Large lines use the 16 px icons. A large day & date always reads "WED DEC 16".
- **Not on the Classic** (short of memory; the settings and the code for it are compiled out there, so its free memory is unchanged) **or the Time Round** ("Chalk stays at 1/1 small").
- **Round 2:** a large line sits 34 px in from the bezel (small lines 13), where the circle is wide enough for the widest date with a unit to spare at each end.
- **Combos on a large line** show their first value only where both don't fit (Day & date · temp reads as the date; Steps · pace as the steps).
- New message key `CfgWideLarge` (40), saved in bits 10 and 11 of the flags key, so older settings read as Small on both sides. QA scenarios `large_*` in `tools/qa/tallboy_qa.py`; page and message test in `tests/weather.test.cjs`.

### Wrist-set move times, and the times now hold on a watch (2026-12-22; internal v3.83)
- **Sterling's times from the wrist** ("Maybe .6 sec? (So .3 x 2 for wide and .4 & .2 for stacked??) Tallboy time change should be a bit faster. Maybe .5?"): the stacked switch is 0.6 s (0.4 s vertical, 0.2 s sideways; was 0.8 s), the wide and shake layout moves 0.6 s (0.3 s down, 0.3 s up; was 0.8 s), the wide info lines slide in over 0.3 s, and the minute change 0.5 s down and back up (was 0.86 s).
- **The times are now what the watch shows (TB-LUM2-06).** Each move's timer now wakes once per frame, and a frame is never drawn before the clock says it is due. Before, layout moves woke every 16 ms with frames 33 ms apart and drew a frame on every wake, so the wide move could finish in about half its set time. A wide move may feel a touch slower than the last build even though its set time dropped, because it no longer runs early.

### Quicker stacked switch and minute change (2026-12-22; internal v3.82)
- **The split into a stacked layout and the merge back now take about 0.8 s** (510 + 290 ms), down from 0.94 s. Sterling, on the wrist: "Tallboy stacked switch def could be a lil bit faster."
- **The minute change now takes about 0.86 s down and back up** (13 frames of 33 ms each way), down from 1 s. Sterling: "Time change too." Other moves keep their timing.

### Permissions explained; rounded position for weather (2026-12-22; internal v3.81)
- **Store listing and README now say what each permission is for** (Health, Location, Internet). Sterling asked for "a user-friendly note as to what each is used for"; the Pebble phone app has no field for a note per permission (the SDK's manifest only takes a label for permissions a plugin defines), so the note lives in the listing and README.
- **Nothing dropped:** all three are used (health metrics on the watch; location and Internet only for Open-Meteo weather, UV, air quality and sun times). Internet was already limited to the two Open-Meteo hosts.
- **Open-Meteo now gets a rounded position** (two decimals, about 1 km) instead of the exact fix. Weather and sun times are unchanged at that scale.

### Time section moved lower in the settings (2026-12-22; internal v3.80)
- **The Time section (the one Leading zero switch) now sits just above Alerts**, near the bottom of the settings page, instead of first. Sterling: "I don't totally hate killing the leading zero, but I don't love it either: let's move it lower in the menu." Same setting and saved value; still shown only on 12-hour watches.

### Simpler leading zero control, tidier picker headings (2026-12-22; settings kit 9; internal v3.79)
- **Leading zero is now one switch** ("Leading zero", on by default: on shows 08:04, off shows 8:04) instead of two buttons labelled "08:04" and "8:04". Sterling: "The leading zero selector could be simpler/clearer". Same setting and saved value as before.
- **Info line picker headings are now "── ACTIVITY"**, with no rule after the name: the trailing rule ended at a different place for each group and wrapped onto its own line after "SUN & LIGHT" in the iPhone picker. Sterling liked the separators; this keeps them and stops the wrap.

### The colon is never the most prominent part (2026-12-22; internal v3.78)
- **On the two-tone Special presets (Inferno to Fire & Ice), the colon now takes a third, quieter color** instead of white: the mix of the hour and minute colors, a step or two darker, so it always reads less strongly than either digit (for example dark red on Inferno, grey on Fire & Ice). Sterling's rule: "the colon should not be the most prominent element on the faces (that should be the digits… or digits and colon)"; with two digit colors, "that color can use a third theme color that's less prominent than the digits".

### Faster split into stacked (2026-12-22; internal v3.77)
- **The split from the full time to a stacked layout, and the merge back, now take about 0.94 s instead of 1.26 s** (600 + 340 ms, 25 ms a frame). Sterling, on the wrist: "the tallboy stacked transition animation should be a bit faster, closer to old version." Other moves keep their timing.

### Presets: the digits match the colon (2026-12-22; internal v3.76)
- **Picking a preset now colors both digits and the colon in the theme's time color** (white on dark themes, black on light ones). Sterling, comparing the themes on the faces page: "the digits should stand out and be the same color as the colon. White colons with muted digits is weird." Before, the digits took the theme's lit colors (pale or dark shades on most themes) beside a white colon. The Special row (Inferno to Fire & Ice), built on two bright accents, keeps its two-tone digits. Only what a preset sets changes; saved colors stay until you pick a preset.

### Settings page: presets four across, clearer color tree (2026-12-22; settings kit 8; internal v3.76)
- **Presets show four to a row** (two rows per group), so names like "Scarlet" and "Midnight" fit; eight across cut them short. Sterling, comparing the old and new pages on his phone: "color themes def should be a 4 column x 2 row grid".
- **The color tree combines the two earlier looks**, at his word: the +/- box is back on the left of each row that folds (it reads "−" when open) and an open group draws a thin line down its side, from the older page; the capital top-level rows on their own shade and the diagonal split swatches stay, from the newer one. The kit is shared, so Radium 2, TallBoy and Bar Graph 2 change together.

### Install from the phone (2026-12-21; build check, docs)
- **`wscript` now stops the build if the manifest has no `resources` block.** The Pebble app on iPhone refuses such a `.pbw` with "error side loading app" (Bar Graph hit it; an empty block fixed it). PROJECT_CONTEXT notes how to install a `.pbw` straight from the phone.

### Round: each side pushes its own digit edge (2026-12-17; built 7/7, emulator only)
- Wide mode on Round 2 and Time Round: a side with info lines next to it, or the Quick View peek below, now gets one flat digit edge for all four columns. Before, each column was centred and capped at its own bezel bound, so the shorter outer digits ended early and the edge stepped along the curve (most visible on Time Round with a line each side). A side with nothing next to it still follows the curve. Top and bottom are pushed separately, as on the rects (Sterling: "the digits don't need to distort symmetrically top and bottom"). Round 2 Quick View already cut every digit at the peek and looks the same.

### Narrow lines always read "SUN 14" (2026-12-15; built 7/7, emulator only, JS tests pass)
- **Sterling: "Always SUN 14".** Day & date's "SUN AUG 14" fits a 144 px stacked line on only about one date in eight, because capitals run wider than lower case ("MON MAY 28" is 85 px in Gothic 18 bold, "FRI JUL 10" 69 px, against a 73 px line). So the line used to switch between "SUN AUG 14" and "SUN 14" from day to day. That form is now fitted by the widest date it can ever show, worked out once from the font (`prv_date_worst_w()`), so a box shows the same form every day: "SUN 14" on TallBoy stacked on the 144 px rects and on Chalk's outer stacked lines and its wide lines; the month everywhere it always fits (the two widest middle lines of Chalk's stacked column, the wide layout on rects, emery and gabbro). Day & date · temp follows the same rule when the temperature doesn't fit beside the date. The longer forms ("Friday, July 10") still go by today's date where they fit. New QA scenarios `stack_sun14` and `wide_sun14` (Friday, July 10, one of the dates that used to squeeze in). Against the code before on all 7 platforms: those two change only where intended (144 px rects stacked, Chalk), the Chalk stacked worst case shows "WED 30" on its second line, and six other scenarios (wide, stacked and combos) are identical.
- **Classic (aplite) memory:** about 220 bytes of code; the free heap at link time is 1,904 bytes (was 2,120), still above the 1,412 before the launch fix. The new per-line field sits in padding the line struct already had.

### Fewer wakeups, flash writes and fetches (2026-12-13; built 7/7, emulator only, JS tests pass; screenshots match the code before)
- **Settings are written to flash only when they change.** The phone already resends every saved setting each time the face starts, so a watch whose settings an update reset gets them back by itself; the watch now compares each value with what it has stored and skips the write when nothing changed, and drops the pre-v3.71 keys only if they are still there (open item 7: Arlo, Lumen and Claude Duet all picked this).
- **The weather cache is written when a shown value changes**, or when its stored times are two hours old: about a dozen writes a day instead of one per delivery and per start. Skipped writes keep the older times, so a cached reading ages out a little early after a relaunch, never late (TB-CDU-06).
- **The minute change wakes every 33 ms instead of every 16 ms**, the same 1 s down and back up in half the wakeups and redraws (TB-CDU-02). Layout moves keep their timers until the wrist test (TB-LUM2-06). Between minutes nothing runs: the face redraws once a minute, and shake, Quick View, battery and Bluetooth redraw on their own events.
- **One full-screen fill fewer per frame** on round watches and on black backgrounds, where the black base was painted over at once (TB-LUM2-04).
- **Typical steps for the whole day are right on the days the clocks change, and read once a day.** The average now ends at the real next midnight, so the 23- and 25-hour days count the right hours (TB-CDU-07); it is an average of past weeks, so it is read once a day instead of every minute (TB-LUM2-03).
- **A start no longer refetches the weather when the last refresh is recent.** Each start (back from the timeline, the menu or an app, after a settings save) ran a location fix and both requests. Now a start within 30 minutes of the last refresh resends that refresh from the phone's memory, and the next refresh comes 30 minutes after the last one (TB-CDU-04). A resent reading can look up to 30 minutes newer than it is, well inside the three-hour limit.
- **With Info set to Off the phone fetches nothing.** No info line can show, and nothing else uses weather, air quality or sun times, so no location fix or request runs; turning Info back on refreshes at once (TB-LUM2-01).
- **An old last-known position is no longer used.** When the phone can't get a fix it falls back on its last one only if that is under three hours old, so weather from before a trip no longer arrives as if current (TB-LUM2-02). A position saved before this update has no time and is not used.
- **An unknown saved line ID keeps its default instead of turning into None** on the next Save; line colors are range-checked the same way (AR2-TAL-06).
- **Classic (aplite) memory:** these changes take about 360 bytes of code, so the free heap at link time is 2,120 bytes, still well above the 1,412 before the launch fix.
- **Docs and listing:** the round stacked line counts (chalk 6, gabbro 8), settled items struck in PROJECT_CONTEXT, the aplite heap figure with its basis (AR2-TAL-04, AR2-TAL-05, TB-CDU-09); the listing says missing data is hidden or shown as "--", and that on round the stacked layout lets Quick View cover part of the time (TB-LUM2-05).

### More room on the Classic at launch (2026-12-13; built 7/7, emulator only; screenshots match the code before)
- **Reviewers saw the face fault at launch on the Classic (aplite)** on the 4.44 SDK: the canvas layer couldn't be made and the face crashed setting its draw function (Lumen confirmed it with a breakpoint; TB-LUM2-08, TB-CDU-01). On aplite the code shares one 24 KB block with the heap, so shrinking code makes room. The Bluetooth and haze icons, drawn by about 1.4 KB of draw calls, are now small pixel tables with the picture written beside each row; aplite's free heap at link time goes from 1,412 to 2,484 bytes. Screenshots of six scenarios on all seven platforms are identical to the face before the change.
- **The face no longer faults if the canvas layer can't be made**: it logs a warning and draws straight on the window's own layer. A failed message inbox open is logged too.
- **The digit diagonals no longer create and destroy a path each draw** (digits 1, 2 and 7): a path on the stack is enough. Drawing a filled path still borrows a little scratch heap inside the system (TB-CDU-03).
- **Removed the empty button handlers**, left over from a touch experiment the face no longer uses (TB-CDU-08).

### One weather refresh, one message (2026-12-13; built 7/7, JS tests pass)
- **Weather and air quality now arrive together.** The phone used to run two separate half-hourly refreshes, each with its own location fix and its own message to the watch, so the watch woke and wrote its weather cache to flash twice per refresh. `fetchEnvironment()` in `src/pkjs/index.js` now takes one fix, asks the forecast and air-quality APIs in parallel, and sends one message with whatever arrived, as Radium does. A request that fails just leaves its fields out. No watch code changed (aplite heap still 1,412 bytes free). `tests/weather.test.cjs` follows the new function and checks that both halves land in one message.

### Cleanup pass on main.c (2026-12-12; built 7/7)
- **One shared pool of info lines.** Wide mode's three lines above and three below now borrow the first six slots of the stacked column's eight, since a frame draws only one layout and `build_lines()` refills every line it draws. A `_Static_assert` keeps the two wide blocks inside the pool. This was review item TB-CD-15. **Aplite heap: 1,412 bytes free, up from 880.**
- **The file header is an overview now:** what the face is, its layouts, and a map of the file's sections. The running version log it carried (v3.59j to v3.74, 75 lines) moved word for word to `docs/history.md`, section 7, because its v3.59j to v3.59u notes are recorded nowhere else.
- **Lint clean apart from documentary names.** A build with `-Wshadow -Wunused-macros` on all seven platforms found one shadowed name (the round split's stacked height and centre were called `s_h` / `s_cy`, the same as a global; now `st_h` / `st_cy`) and one unused macro (`ICON_TEXT_GAP`, removed). The macros it still lists are unused on some platforms only, or name the color modes the phone sends.

### Stacked column: more lines on round, centered when there are fewer (2026-12-12; built 7/7, emulator only)
- **Sterling: stacked "should fit as many lines as it can properly, and handle fewer lines well via recentering".** Round watches now draw as many stacked lines as fit at the wide-layout pitch: 6 on chalk (was 5) and all 8 on gabbro (was 6). Rect watches keep 8: the 144 px ones fit exactly 8, and emery would fit 9 but has 8 slots. Set by `ROUND_STACK_LINES` in `src/main.c` and the matching map in `src/pkjs/config.js`.
- **Fewer lines sit centered beside the digits** at the roomy wide pitch (`INFO_LINE_STEP`) instead of spreading to the top and bottom of the column; a full column still spreads over the whole height. This covers slots left empty and lines with no data yet. One function places the lines on every watch: `prv_stack_line_y`.

### Shake transitions back at the wrist's old pace (2026-12-12; built 7/7, emulator only)
- **Sterling: the info transitions were "way too fast (and faster than what existed/is on my wrist) especially the stacked".** When the animations moved onto the clock (Dec 11), their times came from emulator previews, which draw frames faster than a watch. Before that, each frame drew as fast as the watch could, about 30 a second. The times now match that old pace: the split to stacked is 800 ms apart and 460 ms across (was 480 + 280), a wide layout move is 400 ms each way (was 192) and the wide info slide is 400 ms (was 192). The minute change keeps its 1 s. Set by `SPLIT_V_MS`, `SPLIT_H_MS`, `LAYOUT_MOVE_MS` and `INFO_SLIDE_MS` in `src/main.c`.
- The Dec 11 store GIFs showed these transitions as a single frame: the capture froze the clock between frames, and a transition still moved one frame per timer tick, so it ran out while the clock stood still. The GIFs are rebuilt with the clock driving every frame.

### AGENTS.md for coding agents (2026-12-12; docs only)
- New `AGENTS.md`: a short entry point for AI coding agents, following the open AGENTS.md convention. It points to `PROJECT_CONTEXT.md`, the build and test commands and the store listings, and states the working rules. No code change.

### Shipping defaults: eight stacked lines on rect, wide on round (2026-12-11; built 7/7)
- **Sterling set the defaults** (his words: "Left stacked view with all 8 info lines", "Wide view with 1 above and 1 below on round"). A shake on a rect watch now opens Stacked Left with all eight lines filled: day & date, steps, distance, pace, active calories, weather, day/night left, battery. Heart rate is left out of the defaults so every health watch fills all eight (it hid on watches without a sensor). All eight fit at full screen on every rect watch, the 144 px ones included.
- **Aplite's eight:** day, date, weather, UV, sunrise, sunset, day/night left, battery (no Pebble Health there).
- **Wide shows two lines above the digits and two below** on rect watches and gabbro (Sterling: "Rect wide mode should be 2/2 default with 3/3 possible on emery"): day & date, weather / steps · distance, sun times. Chalk fits one each way: day & date / steps · distance.
- **Round watches open the wide view on shake.** Their stacked column holds only 5 lines on chalk and 6 on gabbro, so it stays a choice, not the default. A damaged saved layout falls back to the same per-platform default.
- The lost-phone line (Bluetooth) left the defaults; it stays a choice. Set in `src/main.c` (`s_cfg_stack`, `s_cfg_wide`, `s_cfg_info_layout`) and `src/pkjs/index.js` (`DEFAULT_SETTINGS`, `APLITE_LINES`, `ROUND_INFO_LAYOUT`, `CHALK_WIDE`), which must match.

### Color modes renamed: Dynamic (Pace) and Standard (2026-12-11; page script checked)
- **Sterling named the two modes** (his words: "How about “Dynamic (Pace)” and “Standard” since standard includes themes and the custom color tree"). Pace is now **Dynamic (Pace)** and Theme is **Standard**. Only the page labels change; `colorMode` values and appKeys are the same.
- **Dynamic explains itself:** under its palettes, a note says the background color changes with your steps so far today, compared with your typical steps by this time of day (his ask).
- **Info Lines is one heading with each line under it**, like Radium's tree: Info Lines sets every line at once, and opening it lists the lines of the layout in use (Above 1-3 and Below 1-3 for Wide, Line 1-8 for Stacked, all of them in Debug). The Wide layout and Stacked layout sub-headings are gone. Its swatch shows the first and last line of the layout in use.

### Pace or Theme colors (now Dynamic and Standard, see above), laid out like Radium's (2026-12-11; built 7/7, emulator and page script checked)
- **The Colors section now starts with one choice, Pace or Theme**, at Sterling's word: "dynamic pace based is still the preferred default, but I see some cool color combos could be possible. / So dynamic vs static (or call it something better)". Pace (the default) shows only its four palettes (Dark, Medium, Vivid, Light). Theme shows the 32 shared presets and a color tree in Radium's order ("Time - hours - colon - minutes / Shadow - hours - colon - minutes / Info lines - line 1 - line 2 - (etc) / Background"); each "set all" row sets its parts at once. Theme is the old Custom mode (`colorMode` 1), so saved custom colors carry over.
- **New in Theme:** the shadow has its own hour, colon and minute colors, and every info line has its own color. The line colors follow the layout in use: the Wide layout rows (Above 1-3, Below 1-3, as many as the watch draws) or the Stacked layout rows (Line 1-8); Debug shows both. A line keeps its slot's color when empty slots above it collapse. Presets set every line to the preset's info color, as before.
- **Watch side:** new appKeys `CfgColorShColon` (37), `CfgColorShM` (38) and `CfgColorLines` (39, one byte per line slot, wide then stacked). `CfgColorInfo` (30) is no longer sent; old saves on the phone and the watch fill every line from it, and the colon and minute shadows from the old shadow color. The new colors persist in key 9 (color watches only). Aplite is unchanged apart from a few bytes (heap 904 free, from 948); black & white watches keep their White on black / Black on white choice.
- QA: `tools/qa/tallboy_qa.py` scenarios `theme_full`, `theme_wide` and `theme_stack` (the last with an empty slot, to check the colors stay with their lines).

### Dates match Radium's, animations run on the clock, aplite memory (2026-12-11; built 7/7, emulator only)
- **Short dates are all caps with a two-digit day, the same as Radium's**, at Sterling's word: "Let's keep the same format. Guess all caps and double digits for short mode sounds right." "WED SEP 30", "WED 08", "DEC 08", and "WED" for the day. Long forms keep their spelled-out title case and plain day ("Wednesday, September 30", then "Wednesday, Sep 30" with the month shortened first). The title-case "Sep" is printed from the long name (`%.3s`), so it costs no table. "Wednesday, September 30" still runs about 2 px past the tightest wide lines, which Sterling accepts.
- **Every animation now keeps time by the clock**, at Sterling's word: "all timing, whenever possible, should be time and percentage based, not pixel based. The same animation on a face should have the same timing on all platforms." Moves already took a set number of frames however far they went; now the frame shown comes from the time since the move started (`AnimClock`, `prv_clock_frame()`), so a watch that draws slowly skips frames and still lands on time instead of stretching the move. The split and merge get explicit times, `SPLIT_V_MS` 480 and `SPLIT_H_MS` 280 (what the 2026-12-09 split previews showed), and the wide info slide `INFO_SLIDE_MS` 192 (one layout move). The launch already ran on the clock. On a fast watch nothing changes; check the feel on the wrist.
- **Aplite memory:** the heart-rate and calories icons are left off aplite, which has no Pebble Health, so those lines never show there anyway. That frees about a kilobyte, and the watch's 12/24-hour report for the settings page now runs on aplite too, so the Classic's page also hides the "08:04 / 8:04" choice on a 24-hour watch. Aplite heap 948 bytes free (from 156).

### The 12-hour choice hides on 24-hour watches (2026-12-11; built 7/7, emulator and page script checked)
- **The Time section ("08:04" or "8:04") leaves the settings page when the watch is set to 24-hour**, where it does nothing, at Sterling's word: "Hide it". The phone can't see the watch's clock setting, so the watch reports it once per launch, after the settings the phone sends on `ready` (new appKey `Clock24h`, 36). The phone keeps the last report; until there is one, the page shows the choice as before. A hidden choice keeps its saved value. Aplite joined on 2026-12-11, once the heart and calories icons (which aplite never shows) were compiled out there and freed about 1 KB.

### Double buzz on Bluetooth loss (2026-12-10; built 7/7, emulator only)
- **TallBoy now double-buzzes when the phone disconnects**, like Radium, with a switch in a new Alerts section ("Buzz on Bluetooth loss", on by default), at Sterling's word: "Let's give them all the same double buzz on BT loss. (Maybe that should be an option?)" Skipped during Quiet Time, and never at launch (init only peeks at the connection). Saved as bit 9 of the flags key ("no buzz"), so saved settings read as buzz on; new appKey `CfgBtBuzz` (35). Aplite heap 156 bytes free (from 288). The buzz itself can't be felt in the emulator: check it on the wrist.

### Shake is the default info mode (2026-12-10; built 7/7, emulator only)
- **The default is Shake, not 1 min**, at Sterling's word: "the latter reads as a bug if you don't know what's up". The face opens on the full time after the launch and a shake toggles the info layout; On still moves into the info layout after the launch. 1 min stays an option. `main.c` and `index.js` hold the same default; saved settings carry over, so only new installs (or a reset) see the change.

### Lost-phone mark dropped (2026-12-10; built 7/7, emulator only)
- **No standalone lost-phone mark any more**, at Sterling's word: "Drop from all. Looks ugly floating alone and BT disconnects a lot in my experience. Folks can add an info line or keep wondering". `prv_draw_lost_phone()` and `draw_bt_rune()` are gone; a lost phone shows only as "no bt" on a Bluetooth or Battery · Bluetooth line (both in the first-run lines). Aplite gains the bytes back (heap 288 from 16).
- QA scenarios `lost_full`, `lost_flat2` and `lost_wide_top` stay, now to check that nothing shows.

### "Day/night left" (2026-12-10)
- **"Light left" is now "Day/night left"** in the info line pickers (and "UV · day/night left"), at Sterling's word: after sunset the line counts the time to sunrise. Settings kit 7; the line itself draws as before ("daylight left" by day, "til sunrise" by night).

### Lost-phone rune moves to the corner, aplite defaults, picker headings (2026-12-10; built 7/7, emulator only)
- **The Bluetooth rune left the colon**, at Sterling's word: "kill the Bluetooth icon in the center. (Maybe bottom right?)". `prv_draw_lost_phone()` draws it in the bottom-right corner (on round, on the bezel's inner edge a little below 45 degrees), on a small patch of background so it reads over a digit that reaches the corner. It shows when no bottom lines are drawn: full view, or wide with lines above only. With lines showing, the Bluetooth and Battery · Bluetooth lines say "no bt". Aplite draws it without the shadow (out of memory).
- **Aplite has its own first-run lines**, at Sterling's word ("pick some good aplite defaults"), since its health lines always hide: wide day & date, weather / sun times, battery · Bluetooth; stacked day, date, weather, sunrise, sunset, battery, Bluetooth. `main.c` and `index.js` (`APLITE_LINES`) hold the same lists.
- **Info line pickers have section headings**: settings kit 6 starts each group with a greyed, unselectable line such as "── ACTIVITY ──" instead of an `<optgroup>`, whose labels the Pebble app's picker doesn't draw on every phone.
- QA: scenarios `lost_wide_top`, `lost_flat2`, `aplite_wide` and `aplite_stack`.

### Wide lines capped per watch, two new combos, a pace icon (2026-12-10; built 7/7, emulator only)
- **Each watch draws only the wide lines that fit**, at Sterling's word: "emery can do the full 3/3, gabbro gets 2/2, all low res rects get 2/2, and chalk gets 1/1". `WIDE_LINES` in `main.c` replaces the round-only `ROUND_WIDE_LINES`; on 144 px rects a third line above or below now drops instead of squeezing the digits. The settings page hides the rows past the cap (they keep their values).
- **Quick View still slides over the bottom lines** and squishes the digits only once it reaches them, checked under the new caps on emery, diorite, gabbro and chalk.
- **New combos** for the wide lines, at Sterling's word ("include appropriate combos that will fit"): "Day & date · temp" (`Wed, Sep 30 · 72 F`) and "Steps · pace" (`6,234 steps · 115%`), IDs 34 and 35, shared with Radium. Each falls back to its first value where the line is too narrow, or when there is no temperature or pace yet. Aplite has no memory left for "Day & date · temp", so it is compiled out there and its settings page doesn't offer it. Chalk's one short line never fits either combo, so its picker doesn't offer them; gabbro keeps them, since both fit on its inner lines (its outer lines fall back).
- **Pace has its own icon**, a small gauge, instead of the steps footprints. Combos keep the icon of their first value.
- QA: scenarios `combos_wide`, `combos_worst` and `combos_inner` in `tools/qa/tallboy_qa.py`. If the emulator keeps refusing connections after a crashed run, `pebble wipe` resets its flash.

### Round wide digits stay inside the bezel (2026-12-09; built 7/7, emulator only, gabbro and chalk checked)
- **Uneven info blocks no longer push the digits off the screen.** Each round digit column's height bound is measured for a digit centred on the screen, but the wide layout centres the digits between its info blocks, which is off the middle when the blocks differ. With lines above and none below, the digit bottoms ran past the bezel (gabbro 1/0, 2/0, 3/0); with none above, the tops touched it. `prv_round_bezel_clamp()` now keeps each column's height up to the safe band and trims only the end that leaves it. Full mode, centred on the screen, is unchanged.
- **QA commands time out** after 3 minutes, so a hung emulator install no longer stalls a whole run.

### Settings that don't apply are hidden (2026-12-09; page script tested in jsdom)
- **The settings page hides what can't show**, at Sterling's word: "options that are not relevant for a particular face should be hidden". With info lines Off, the layout picker and the Info Lines section hide; the wide layout shows only the wide lines and the stacked layouts only the stacked lines (Debug, which cycles through all of them, shows both). Hidden settings keep their values and are still saved.
- **QA: wide line splits.** `tools/qa/tallboy_qa.py` has scenarios `split_A_B` (A lines above the digits, B below, 0 to 3 each) for checking how the wide layout spaces any mix.

### Fire & Ice preset (2026-12-09; built 7/7, page script tested)
- **Fire & Ice replaces Prism** as the last preset in the Special row, at Sterling's request: orange hours and amber battery against cyan minutes and blue steps, white time, no purple. Prism was already red against cyan, so the two were merged into one. A preset only fills in colors, so anyone using Prism keeps their colors.

### Settings page keyboard use, kit 4 (2026-12-09; page script parsed, not browser-tested)
- **Every color control works from a keyboard:** presets, row swatches, fold rows and the 64 palette cells are now focusable buttons with labels. Enter or Space picks, Escape closes the picker, and focus goes back to the swatch that opened it. Fold rows report open or closed (BG2-LUM-02, C11).

### Cleanups (2026-12-09; built 7/7, emulator only)
- **Digit 1's shadow** is now the same shape as the digit, moved down and right. Its diagonal flag used to be drawn half a unit shorter in the shadow pass, because the flag's length subtracted the shadow offset (ARLO-TAL-11).
- **Dead code removed:** the second copy of the palette-index color helper (pace colors use the shared one) and `prv_info_slide_out()`, whose slide the full view never drew; returning to full now just stops any slide still running (TB-CD-08).
- **Stale comments fixed:** chalk's digit-height note (inner 150 px since v3.67) and the pointer for the touch note (ARLO-TAL-09, TB-CD-09).
- **Two `#` image files deleted** (`tallboy_#-0.png`, `tallboy_#-0-l.png`): CloudPebble can't take `#` in a file name, and the `x` copies are the ones in use (TB-CD-13).

### Docs pass and settings notes (2026-12-09)
On Sterling's go-ahead for a full docs pass. No version bump.
- **Known issues brought current:** `PROJECT_CONTEXT.md` replaces "Known active bugs: None known" with the real list (not yet on a watch, round stacked under Quick View, Medium yellow, `main.c` leftovers, the two `#` image files, aplite heap, settings keyboard focus). Repo tree and code map now match the files and line numbers; README and store listing fixed (round Quick View, magenta, v3.74).
- **Round stacked under Quick View is settled:** it stays as is. A wide switch under the panel was considered and rejected, since it would break the stacked layout's Always on intent.
- **Settings page, round:** the stacked layout note now says how many lines the watch shows (Pebble Time Round 5, Pebble Round 2 6), like the wide note does.
- **Settings kit v3** (shared with Radium 2, Bar Graph 2 and Monogram): a platform the page doesn't recognize is no longer offered heart rate; it is still offered color and Health. diorite stays a heart-rate platform on purpose, since the phone can't tell a Pebble 2 HR from a Pebble 2 SE.

### Live settings, 1 min return, no-data health (2026-12-09; built 7/7, emulator only)
Fixes from the 2026-12-05 review, on Sterling's go-ahead. No version bump.
- **Settings apply at once (TB-LUM-03):** changing Info's Show or Layout on the phone now replays the launch, so the face lands on the new view straight away instead of only after it is reopened (`prv_relaunch`). Other settings (colors, units, lines) already redrew in place. Checked on emery: full, then Always on wide, stacked right, 1 min and off, each from the phone.
- **1 min return (TB-LUM-01):** when the 1 min timer ran out during an animation, most often the minute blink, the return was dropped and the info layout stayed up until the next shake. It now tries again every 0.25 s until the animation ends. Reproduced on emery with a shortened timer: the old code stayed on wide past the minute, the new code returns to full.
- **No Health data (TB-LUM-08):** steps, distance and calories read "--" when Health can't give them (permission off), instead of a made-up 0; a real 0 still reads 0. Totals and splits that would be half-known hide. Pace already hid without data.
- **Old pulse (TB-LUM-04):** a heart rate shows only while it is under 20 minutes old (the watch measures about every 10 minutes when worn), then reads "-- bpm" until a fresh one arrives. Before, the last good reading stayed up all day.
- QA: new `nodata_health` scenario in `tools/qa/tallboy_qa.py` (basalt, diorite, emery, chalk checked).

### Pace colors: Vivid joins, Light softens (2026-12-09; built 7/7, emulator only)
Sterling's picks from the pace trials. No version bump.
- **Vivid:** a fourth pace palette, the boldest colors with black digits on every step, so nothing flips mid-day: #FF0000 #FF5500 #FFFF00 #55FF00 #00AAFF #AA55FF #FF00FF (black 5.3:1 or more). Settings value 5; the page lists Dark, Medium, Vivid, Light, Custom.
- **Light:** now the softer pastels: #FFAAAA #FFAA55 #FFFF55 #AAFFAA #55AAFF #AAAAFF #FFAAFF (black 8.6:1 or more). Before, red, green, violet and magenta were a step stronger.
- **Medium** (still the default) and **Dark** are unchanged; Dark keeps olive #555500 for yellow, the only solid yellow-ish color that keeps white digits readable.

### Minute change: about 1 s, every digit together (2026-12-09; built 7/7, emulator only)
Sterling's call after side-by-side previews ("Duration all the way"). No version bump.
- **Set steps, not pixels:** every height move now takes a set number of 16 ms steps on a smooth ease in and out, however far it goes (`prv_move_step`). A minute change is about 1 s down and back up on every watch and layout (`MINUTE_CHANGE_MS`, 31 steps each way); a layout change (shake, return to full, Always on after launch) is 12 steps each way, about 0.4 s. Before, the steps were fixed pixels (the `EASE` table and `BLINK_STEP`), so chalk, the 144 px rects and stacked finished well before gabbro's tall full digits, and long moves crawled at 4 px a step once the table ran out.
- **Same duration on round:** during a minute change every digit column moves between the floor and its own rest height in the same time, so all digits start and land together and the tall middle ones move fastest (`prv_round_col_h`). Before, every column took min(animation height, its bound), so the tall ones moved first and the outer ones joined later. Layout changes keep the old capping, since their start and end heights differ.
- Wide and stacked now ease down too (they used to drop at a steady 8 px a step). Full keeps its small rise before and bounce after.

### Stacked left folds to the center (2026-12-08; built 7/7, emulator only)
Sterling's call after side-by-side previews. No version bump.
- **Stacked minute change:** stacked left now folds toward the screen center like stacked right: the hour row keeps its bottom edge and the minute row its top edge as they shrink, so the time pulls together and springs back as one move. Before, stacked left squished each pair around its own center, which opened a gap in the middle. Rect and round.

### Launch animation (2026-12-08; built 7/7, emulator only)
Sterling's design, after mockups. No version bump.
- **One launch for every setting:** the four full-time digits grow up from small, overshoot a little and settle, in about 0.6 s, on full time. The launch is the same whatever the Info setting.
- **Always on:** after the launch lands, a short beat (0.3 s), then the face makes the same move a shake makes into the wide or stacked layout. The beat makes it read as two steps, not a doubled animation. Before, Always on started already in its layout.
- **Same rule as Radium:** Radium's launch lands on the art, holds a beat, then grows the info circle unless Info is off. TallBoy lands on full time and moves to info only for Always on.
- Frames are placed by real elapsed time, so a slow watch skips frames instead of running long. A shake during the launch is ignored. The shake and launch share one entry into the info layouts (`prv_enter_info_layout`).

### Design calls (2026-12-07; built 7/7, emulator only)
Sterling's answers to the open design questions after the peer review. No version bump.
- **Pace after midnight:** just after midnight both today's steps and typical-by-now are tiny, so the color swung wildly. The background and the pace line now wait until either number reaches 300 steps, and until typical-by-now reaches 300, 300 is the yardstick. So an early walk still turns the face blue at once (900 steps at 6:10 reads 300%), and once typical-by-now passes 300 nothing changes. Same rule as Radium 2.
- **Black above 1000%:** past 1000% the face goes black again in every palette, with white digits: the spectrum ends where the day started. The code had drifted to magenta for everything above 700%.
- **Sun times follow the watch:** sunrise and sunset read "06:42" and "18:42" on a 24-hour watch, like the big time. Before, they were always 12-hour. The face never forces either setting.
- **Weather survives a relaunch:** the last weather, UV, AQI and sun times are saved with the time they arrived (persist key 8), so after a notification, the app menu or a settings save they show again at once instead of blank lines until the next fetch. Weather, UV and AQI still hide 3 hours after they arrived; sun times keep their 3-day limit.
- **Lost phone at rest:** with the info lines hidden (the "1 min" mode at rest), nothing showed that the phone was gone. A small Bluetooth mark now sits between the colon's two dots, in the colon's color, while the phone is disconnected. It is skipped when a squish leaves no room.
- **Heart rate only where there is a sensor:** only the Pebble Time 2 (emery) and the Pebble 2 HR have one. The face checks the model at start and hides the heart line elsewhere instead of showing "-- bpm" forever. A real reading always shows.
- **First-run info lines:** stacked starts with Day & date, steps, pace, heart rate, weather, battery and Bluetooth (which shows only when the phone is lost); it showed both Day and Day & date before. Wide ends with battery and "no bt". Watch and phone defaults match. Sterling will set the shipping defaults himself.
- **Weather without a fresh fix:** when the phone can't get a location (indoors, location briefly off), weather, AQI and sun times are fetched for the last position that worked instead of not at all. Test in `tests/weather.test.cjs`.
- **Settings page contrast:** helper notes, captions and section titles are lighter grey (#999 to #aaa, about 6:1 on the dark cards). Shared settings kit, identical in all four faces.
- **Housecleaning:** the countdown and shake-bounce animation phases were never entered and are removed. The Debug shake mode (cycling layouts) is unchanged.
- **Checked:** built on all 7 platforms (SDK 4.47.3); `node tests/weather.test.cjs` passes; QA harness scenarios `lost_full`, `defaults_stack`, `pace_floor`, `pace_early`, `pace_black` and `sun_24h` on all 7 emulators. Not yet tried on a watch.

### Option: 8:04 or 08:04 (2026-12-06; built 7/7, emulator only)
Sterling's call after the review: the leading zero stays the default, and dropping it is an option.
- **Settings → Time → 12-hour time:** "08:04" (default) or "8:04". With "8:04" a one-digit hour loses its tens digit and the time recenters instead of leaving a gap on the left. 24-hour time always shows two digits.
- How it recenters (the LEADING ZERO block in `main.c`): in the four-across row (full and wide) the three digits and the colon move left by half a digit pitch; in the stacked layouts the lone hour digit sits centred over the minute pair; the split and merge animations carry the same shifts so nothing jumps. On round, a moved digit sits halfway between an outer and an inner column and takes the height halfway between their bounds, so it still clears the bezel.
- Message key 9 was `CfgClockFormat`, never sent or read (finding TB-CD-08); it is now `CfgLeadingZero` (1 keeps the zero, 0 drops it). The watch saves the choice as bit 8 of the flags key, so settings saved before this read it as off.

### Review fixes, batch 1 (2026-12-06; tested in `tests/weather.test.cjs`, built 7/7, emulator only)
From the 2026-12-05 peer review. No version bump; behavior changes only where something was wrong.
- **Weather words:** showers (WMO 80-82) read "rainy", snow showers (85-86) "snowy", thunderstorms (95-99) "stormy" and overcast (3) "cloudy". Showers used to fall through to a generic word.
- **Sunrise and sunset in the right zone:** the forecast is asked for with `timeformat=unixtime`, so the times come back as plain seconds. Before, they came as local strings with no offset, which the phone read in its own zone, so a phone set to another zone (travel, VPN) shifted them.
- **Solar times expire and follow the date:** the watch stores each sunrise and sunset as a full timestamp with the time it arrived, rolls them forward a day at a time past midnight, and stops using them after three days without an update. Before, it kept minutes of the day only, so just after midnight the countdown used yesterday's sunrise. Only a coherent set is sent: sunset after sunrise, and tomorrow's sunrise after today's sunset.
- **Fetches can't hang:** one `getJSON` helper for weather and AQI with a 15 s timeout, an error handler and a status check; a send error of any shape is logged without throwing.
- **Settings arrive checked:** the info mode, layout and color mode are range-checked on receipt and on load, and an out-of-range value falls back to the shipping default ("1 min", stacked left) instead of Debug. A legacy color mode 0 and short slot arrays saved by old versions are normalized on the phone.
- **Fewer flash writes:** settings are saved only when a settings key arrives, not on every weather message.

### A real app ID (2026-12-05)
- The UUID is now `526b3750-3c97-444d-bde3-ad89829833af`, a random (version 4) UUID, at Sterling's request. The old one, `b5c2d3e4-f6a7-4890-bcde-f12345678901`, was a hand-typed placeholder.
- On a watch this is a new app: a build with the new ID installs beside any copy with the old one (remove the old TallBoy by hand), and settings start from the defaults, on the watch and on the phone, because both are stored per app ID.

### v3.74: the shared color rules (2026-12-04)
- **Pace colors** keep their seven steps and thresholds, and pace (medium) stays the default. The hues now follow Radium 2's pace ring: red, orange, yellow, green, blue, violet, magenta (violet and magenta were dim purples before). Each palette keeps one digit color all day, and the digits read on every step: dark has white digits at 6:1 or more (the safest on e-paper), light has black digits at 5:1 or more, medium has white digits at 3:1 or more except on yellow (2.5:1, up from 1.9:1; no palette color does better). Full table in `docs/design-history.md` §1.
- **Custom colors** get presets: the 32 color schemes every face now shares (settings kit version 2), in four rows (Dark, Light, Color, Special), above the color rows. Classic is white on black. Each scheme maps onto TallBoy's six colors, with the digits and info lines falling back to white or black where the scheme's color would read under 3:1 on its background.
- Housecleaning: builds without compiler warnings (rect-only digit helpers, the color-index helper and the Quick View handler are compiled only on the watches that use them).
- Built on all 7 platforms (SDK 4.47.3); checked in the emulator: the default on all seven, every preset on emery, and the three pace palettes behind, on and ahead of pace with fake data on all seven. Not yet tried on a watch.

### v3.73: wide digits clear three lines above and below (2026-12-04)
- On 144×168 rect watches, the wide layout with three info lines above and three below drew the digits over the third line above. The digits now shrink to fit between the two blocks at full screen, as they already did under Quick View (no H_MIN floor there). Other layouts are unchanged.
- Checked in the emulator: worst-case wide scenarios on aplite, basalt, diorite and emery; nothing overlaps. Built on all 7 platforms (SDK 4.47.3). Not yet tried on a watch.

### v3.72: sibling settings page and "1 min" default (2026-12-04)
- The settings page moved out of `index.js` into `src/pkjs/config.js`, built on `src/pkjs/settings_kit.js`, the same kit Radium 2 uses (Bar Graph 2 and Monogram adopted it on 2026-12-04). Same section order as Radium: Info Display, Info Lines, Colors (or Display on black & white watches). Custom colors show only when Custom is picked.
- The Show setting reads On / Off / Shake / 1 min, as on Radium, with Debug offered again as the last choice.
- "1 min" is the default info mode, on the watch and on the phone: the time alone at rest, the info lines for a minute after a shake. Debug was the default before. Saved settings are unchanged.
- The phone code is split into modules (`enableMultiJS`; `wscript` bundles `src/pkjs/**/*.js`).
- Checked: the new page returns the same settings as the old one for 16 saved-settings cases, apart from the intended changes (a `v:2` marker; values the page doesn't show, such as invert on color watches, are sent back as saved). Built on all 7 platforms (SDK 4.47.3); `node tests/weather.test.cjs` passes 4/4. Emulator only.

### v3.71: info lines fit to their space (2026-12-04)
- Each info option has up to four lengths of text, and a line draws the longest that fits (then without its icon, then the shortest, slightly overflowing). No more "…" on 144 px rect or chalk, and right / centered lines keep their alignment. Layouts that fitted before look the same.
- Wide and stacked lines use the same text. The four options that showed extra on wide lines are combos now: Steps · distance (31), Calories · heart (32), Active · resting cal (33) and Typical · pace (19). Saved settings move to them on both the watch and the phone, so existing layouts are unchanged.
- Slot settings are stored as bytes (persist key 7, `CFG_VERSION` 7); v6 settings are converted once.
- Settings page: one grouped option list; combos only on wide lines; health options hidden on aplite, heart rate only on watches with the sensor; round watches show only the wide rows they draw; Debug is no longer offered.
- Day length can read "13h 59m daylight"; light left gains a "13h 59m" length; sleep and night-time light left use a moon icon.
- QA: four worst-case scenarios in `tools/qa/tallboy_qa.py`. Built on all 7 platforms (SDK 4.47.3); emulator only.

### Quick View fit (2026-12-03)
- Rect wide mode no longer draws the digits over the info lines when Quick View is up: the peek covers the bottom lines, and the digits squish only once it reaches them (then a crop of at most one UNIT, then the innermost top lines drop). Round wide follows the same rule. The rect stacked column keeps its line pitch under the peek. The day slot reads "Wed" in stacked and round columns. The wide minute blink can squish further when the digits are already small. Full-screen layouts are unchanged. Details in `PROJECT_CONTEXT.md` ("2026-12-03 Quick View fit").

### License (2026-12-03)
- Added `LICENSE`: the code is GPL-3.0-or-later. Images and written material are CC BY-SA 4.0. Details in the README's "License" section.

- 2026-12-03 — Comments only, `[unbuilt]` (no watch code touched): header comments for `src/pkjs/index.js` (what the phone side does, the fetch schedule, the missing-field rule, settings storage) and `tests/weather.test.cjs`. `node tests/weather.test.cjs` passes (4/4).
- 2026-12-03 — Build repair (commit `9e95b76`): `wscript`, manifest `usesPermissions`, the light-palette no-data fallback, separate UV freshness, and JS handling of missing fields; off-by-default emulator QA hooks (`0886f6f`). Built on all 7 platforms (SDK 4.47.3). Details in `PROJECT_CONTEXT.md`.
