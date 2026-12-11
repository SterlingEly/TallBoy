# TallBoy — design history from the original development notes

Written 2026-12-04 for anyone polishing TallBoy (and its sibling Radium 2) who has the code but not the history. It covers what the original TallBoy development notes (April–August 2026, with a docs pass in December) say about color, info lines, layouts, settings and naming. Quotes are Sterling's design feedback, dated where the date is known. Dates marked "about" are matched to the commits that followed and may be off by a day or two.

**How complete this is.** The development notes run to about 600 exchanges. Their start (April) and end (August) were read closely. The middle (May–July) was sampled, and gaps were filled from commit messages and the retired context documents in this repo's history (`git show 7bd4961:CLAUDE_CONTEXT.md`, `git show 4d9c9b0:CONTEXT_TALLBOY.md`). Items marked **(unsure)** or **(not in the notes)** should be checked before relying on them. For the version-by-version story see `docs/history.md`. For the November info-line fit plan see `docs/info-line-overflow-plan.md`; that plan came from later Radium/TallBoy work, not these notes.

---

## 1. Pace-based color

**What it does.** On color watches with health data, the background color shows how today's steps compare with a typical day *up to this time of day*. It is a percentage: steps so far ÷ typical steps by now × 100. With no health data or no history the background is black. Since 2026-12-07 it also stays black (and the pace line hides) until today's steps or typical-by-now reaches 300, and below 300 typical, 300 is the yardstick: puttering after midnight stays neutral, while an early walk shows its color at once (Sterling likes the face turning blue when he's active a bit earlier than usual). Black-and-white watches don't use pace color (see §2).

**How "typical" was computed, in order:**

- **Early May 2026 (about v3.12–v3.21).** A rough average of the last 7 days, using up to 120 minutes of minute history per day and scaling it up to the time of day. Colors were nearer a traffic light: under 60 % red, under 80 % orange, under 90 % yellow, 90–110 % green, up to 130 % cyan, up to 160 % blue, above that white. Text turned black on white, yellow and cyan.
- **About 2026-05-18 (v3.30–v3.37).** The scale became a **ROYGBIV spectrum** with wide bands, and the thresholds have not changed since: ≤ 30 % red, ≤ 60 % orange, ≤ 90 % yellow, ≤ 200 % green, ≤ 400 % blue, ≤ 700 % indigo, ≤ 1000 % violet. Above 1000 % the background goes **black again** on purpose, as an easter egg. Text turned black on yellow and green.
- **June 2026 (v3.59).** Typical steps became the average for the **same weekday** over recent weeks from the Pebble Health API (the README said the last 4 weeks; the exact window should be checked in code). The "Typical Steps" slot names come from this.

**Palettes (v3.62, 2026-08-10).** Sterling asked for three palettes: "do all 3 pace color scales have the same number of steps? (% under/over) They should... medium should be the same as what we had before and light and dark should be the closest we can get to each hue but lighter and darker". All three have the same 7 thresholds. Values are Pebble 64-color indexes (index = 16·R + 4·G + B, each channel 0–3 → 00/55/AA/FF).

| Pace ≤ | Dark (white text) | Medium (white text) | Light (black text) |
|---|---|---|---|
| 30 % | 32 `#AA0000` | 48 `#FF0000` | 53 `#FF5555` |
| 60 % | 36 `#AA5500` | 52 `#FF5500` | 57 `#FFAA55` |
| 90 % | 40 `#AAAA00` | 56 `#FFAA00` | 61 `#FFFF55` |
| 200 % | 8 `#00AA00` | 25 `#55AA55` | 45 `#AAFF55` |
| 400 % | 2 `#0000AA` | 3 `#0000FF` | 27 `#55AAFF` |
| 700 % | 18 `#5500AA` | 18 `#5500AA` | 23 `#5555FF` |
| 1000 % | 34 `#AA00AA` | 34 `#AA00AA` | 55 `#FF55FF` |

- **Medium changed slightly from the old scale:** yellow `#FFFF00` became `#FFAA00` and green `#00FF00` became `#55AA55`. That removed the black-text flip, so medium and dark always use white text and light always uses black. Sterling, the same day: "colors were good, but the foreground flip was not ideal". The flip to black text on yellow and green was the part he disliked, not the hues.
- **Indigo and violet are identical in dark and medium,** because the palette has no other indigo or violet dark enough for white text.
- **Open idea, never decided:** the light palette's top two steps (`#5555FF`, `#FF55FF`) read as bright blue and pink rather than indigo and violet. Claude suggested 43 `#AAAAFF` and 59 `#FFAAFF`, and Sterling said he might suggest replacements himself. **Still open.**
- **Static** is the fourth choice in the same selector: no pace color, the user's own colors instead (§5).
- **Default:** "this isn't just debug: I want a few options. we'll figure out which should be default later... let's stick with medium for now." (2026-08-10.) Settled on 2026-12-04 at the pace level: Sterling, "Tallboy should still default to pace based coloring"; the code default palette is medium.
**Palettes (v3.74, 2026-12-04).** Part of the shared color rules across the faces (Radium 2 first, then TallBoy, Bar Graph 2 and Monogram). The hues follow Radium 2's pace ring, and each tier's digits read on every step: the v3.62 tiers had white on `#AAAA00` (dark, 2.5:1) and `#FFAA00` (medium, 1.9:1), and the light tier's top steps read as blue and pink. Thresholds, tiers and the default (medium) are unchanged. This settles the open idea above with Radium's violet and magenta.

| Pace ≤ | Dark (white text) | Medium (white text) | Light (black text) |
|---|---|---|---|
| 30 % | 32 `#AA0000` | 48 `#FF0000` | 53 `#FF5555` |
| 60 % | 36 `#AA5500` | 52 `#FF5500` | 57 `#FFAA55` |
| 90 % | 20 `#555500` | 40 `#AAAA00` | 61 `#FFFF55` |
| 200 % | 4 `#005500` | 8 `#00AA00` | 45 `#AAFF55` |
| 400 % | 2 `#0000AA` | 7 `#0055FF` | 27 `#55AAFF` |
| 700 % | 18 `#5500AA` | 35 `#AA00FF` | 39 `#AA55FF` |
| 1000 % | 34 `#AA00AA` | 51 `#FF00FF` | 55 `#FF55FF` |

White on the dark tier: 6.4:1 to 13:1. White on medium: 3:1 or more except yellow (2.5:1; no palette yellow does better with white). Black on light: 5.4:1 to 19:1.

**Palettes (2026-12-09).** After two rounds of trial builds on emery (light, bold and dark candidates, with dithered yellows tried for the dark tier), Sterling picked: "Medium now looks good, Vivid looks good, Dark now looks good, Bold swap is good colors but does the flip that's questionable, Light soft probably better than now", and olive for dark yellow. So Dark and Medium stay as above, Light becomes the softer pastels, and Vivid joins as a fourth tier: bold colors like the old bold candidates, but black digits on every step, so no flip.

| Pace ≤ | Vivid (black text) | Light (black text) |
|---|---|---|
| 30 % | 48 `#FF0000` | 58 `#FFAAAA` |
| 60 % | 52 `#FF5500` | 57 `#FFAA55` |
| 90 % | 60 `#FFFF00` | 61 `#FFFF55` |
| 200 % | 28 `#55FF00` | 46 `#AAFFAA` |
| 400 % | 11 `#00AAFF` | 27 `#55AAFF` |
| 700 % | 39 `#AA55FF` | 43 `#AAAAFF` |
| 1000 % | 51 `#FF00FF` | 59 `#FFAAFF` |

Black on vivid: 5.3:1 or more. Black on the new light: 8.6:1 or more. Settings value 5 is Vivid (added after Light's 4).

- **Color names:** the table Claude produced in the session used some wrong Pebble color names (it called index 32 "Melon"; in the SDK, Melon is `#FFAAAA`). **Trust the index and hex, not names from those notes.**
- **On a real watch:** Sterling said he'd try the v3.62 palettes before deciding; **the notes don't record a device verdict (unsure).** Treat the palettes as emulator- and phone-checked only.
- **Sterling on customization (about 2026-06-04):** "We may allow customization of that too at some point, but for now think we're good to have our own lil black box + basic customization." He considered a user-editable pace mapping and deferred it.

## 2. Other color themes and rules

- **Custom (Static) colors (v3.58, 2026-06-05).** Sterling asked for a hierarchical picker "like we used in Radium 2": digits (hours, minutes), shadow, info text, background. In v3.62 the colon got its own color. The default custom scheme is background 32 (`#AA0000`), black shadow, white digits. Since v3.74 (2026-12-04) the custom colors open with the 32 presets every face shares (settings kit `THEMES`), Classic white on black among them.
- **Digit shadow (v3.48, 2026-05-29).** Sterling: "oh snap, I really like the shadow! works well!" He immediately asked that it be optional in settings, "both it's existence in general as well as color."
- **Background shape.** Color backgrounds are a rounded rectangle inset from the screen edge, radius 2 units (16 px on emery), to echo the digit curves. A 3-unit radius was tried at Sterling's request (about 2026-06-04): "I feel like it's "double wrong" instead of a good compromise, but I want to see it". It was not kept. Around 2026-06-24 he said: "I still want the curved rectangle background we had... just no need for the radius switch on button press". The radius switch on the button was an evaluation tool only. On round watches the fill is plain, because the screen itself clips to the circle.
- **Black-and-white watches** (aplite, diorite, flint):
  - There is no pace color. An **Invert** setting (v3.57, 2026-06-04) offers "White on black" (default) or "Black on white", shown only on black-and-white watches.
  - The June config page also listed **gabbro** as black-and-white. That was wrong: gabbro is a color round watch. It was fixed in v3.62 ("gabbro color support"). Never group gabbro with the black-and-white watches.
  - **(Not in the notes)** No specific complaints about readability on black-and-white screens survive. The rules that apply came from Radium 2 work: avoid mid-grey text on black-and-white, so dim text becomes full white. (These screens are reflective memory LCDs, not e-paper, but the readability concern is the same.)
- **Text and color rules that held throughout:**
  - The info text color follows the background: white on dark, black on light. The light palette is black-text-only by design.
  - Icons are drawn in the text color, so they recolor automatically.
  - Keep strings ASCII. A degree sign (0xB0) made the weather text silently fail to draw, so temperatures render as `72 F`.

## 3. Info lines

**Philosophy.** Sterling, late April or early May 2026: "Info lines are, by definition the opposite of that. Pure data. Not even an icon in many cases. Just lots of data. That can be useful too… but we can be mindful of when we use each… and/or when we combine them to give a fuller, multi-modal picture of things." "That" was the ambient pace color. Weather and sun times were flagged as material for "fun stuff", possibly in the next watchface.

**Wide and stacked are configured separately** (spec of about 2026-05-28, built v3.52, 2026-05-30):

- **Wide** lines sit centered above and below the time, and each line is a **predefined combination**. The earlier code merged adjacent slots automatically (e.g. steps + distance). That was dropped as "too clever — confusing for users".
- **Stacked** lines form a column beside stacked digits: up to 8 single items.

**Sterling's option lists, in his order (about 2026-06-04),** with the note "better & more consistent naming than we have so far, but it's still not gospel: I welcome better terms, especially for things like expected & pace":

- Stacked: Empty, Day, Date, Day & Date, Weather, Steps, Distance, Expected Steps, Step Pace %, Active Calories, Heart Rate, Sunrise, Sunset, Daylight, Battery, Bluetooth.
- Wide: Empty, Day & Date, Weather, Steps & Distance, Steps & Expected Steps, Steps & Pace %, Expected Steps & Pace %, Active Calories & Heart Rate, Sunrise & Sunset, Daylight, Battery & Bluetooth.

**Later additions:**

- UV index, light remaining, UV + light and temp + UV (wide)
- Typical full-day steps, total calories (active + resting), sleep (June)
- AQI (2026-08-11): Sterling wanted it alone in stacked, and in wide "maybe we can triple up weather icon, temp, uv index & aqi". That became slot 30 (temp · UV · AQI), which drops whichever parts are missing. On the stacked label: "we have room for "aqi ##" (and dont we do that for UV?)", so stacked shows `AQI 42`.
- "Expected" was later renamed "Typical" in the config (June).

**Data rule: "hide > mislead"** (v3.59j, June). A line with no data or stale data disappears rather than showing 0 or old values:

- Weather and UV expire after 3 hours without a phone update.
- Sunrise and sunset don't expire.
- UV 0 is real, so −1 marks "never received".
- Heart rate is the one exception: it shows `--` when the sensor exists but has no reading.
- In wide layout, empty lines collapse and the digits take the space.
- Sterling also agreed that info only needs to refresh on the minute tick (about 2026-06): "on the tick is fine too".

**Spacing and fit (Sterling, about 2026-06-04):**

- "there is a screen margin of 1 unit and a digit margin of 1 unit. So... the digits should be 2 units from the screen edges, but can be 1 unit from quick look or info lines."
- "large spaces are as much as 2 units, most spaces are 1 unit, small spaces can be half a unit... or even smaller, but ideally are not."
- Info lines may run to **half a unit from the side edge**, "since we're justifying at the other side and want to avoid truncating long text".
- In stacked layouts, icons should start at least 1 unit from the digits (2 if it fits), with about 1 unit between icon and text. Left and right stacked layouts should be exact mirrors.

**Font metrics** (measured 2026-05-18, v3.37): Gothic 24 Bold on emery has a 28 px cell, about 18 px of glyph, and 10 px of blank space above the glyph. The line step is 26 px, which gives 1 unit between glyphs. The values for 144 px watches were estimates at the time; the later measurements in `docs/info-line-overflow-plan.md` replace them.

**Truncation:** the notes predate the fit-or-shrink plan. What they establish is Sterling's preference: use the space up to half a unit from the edge rather than truncate early. Later work recorded that he prefers a slight overflow to "..." or a hard cut (see the overflow plan).

**Parked ideas:**

- Info lines on round screens. In July the decision was still open. Since then round watches gained some layout support; check the current code.
- An icon redesign sprint: Sterling draws at 4× (64×64) in Photoshop on a strict grid, and the pixels are translated to drawing calls. The sun icon is shared by sunrise, sunset, daylight, light remaining and sleep, and was flagged as worth redesigning.
- A step-history browser companion app (discussed, not started).
- User-editable pace colors (§1).
- Weather and sun visuals for a future watchface.

## 4. Layouts, shake and Quick View

**Layouts:**

- **Full** is the time only, with the squish animation every minute.
- **Wide** has info lines above and below the time, and the digits fill the space left. Its minute change is a quick blink. Sterling (about 2026-06-04): "It should be a quick linear blink, similar to what it does when it goes from wide info line mode back to full digit mode. The text from top & bottom should slide in at same speed." A bug where the last frame of the slide-in didn't match the resting position was reported then; it was probably fixed with v3.57's "fast blink entry/exit" **(unsure)**.
- **Stacked left / right** put the digits stacked on one side and the info column on the other. They differ in their minute animation: left squishes symmetrically, right folds toward the centre. **Which Sterling prefers was still pending a device comparison in July (open).**

**Full ↔ stacked transition** (Sterling's spec, about 2026-05-29, built v3.51):

1. Shake (or tap, as a setting).
2. About 1 s: the lower part of the hour digits moves up and the upper part of the minute digits moves down to their stacked positions. The colon dots meet at the screen centre.
3. About 1 s: the hours slide right (right-stacked) or the minutes slide left (left-stacked). The info lines slide in from the screen edge, and the colon dot slides off in the same direction.
4. Another shake reverses it.

Layout changes ease without overshoot. Overshoot is kept for the minute blink only.

**What shake does, over time:**

- **April 2026:** cycled digit sizes (demo).
- **v3.32–v3.51a (May):** cycled through every layout.
- **v3.51b (2026-05-29):** toggles between Full and the configured info layout. A separate **Debug** mode cycles every layout, always returning to Full.
- **Sterling's spec (about 2026-05-28)** listed four display modes:
  1. Always on
  2. Always off
  3. Toggle on shake ("current behavior — default for now")
  4. **Shake shows info for 1 minute then auto-hides ("future default")**

  The settings page (June) offered Always On, Always Off, Shake, **Shake - 1 min**, Debug, and **Debug was the default** while testing. Debug was for testing, never meant for users. "1 min" was always meant to be the eventual default; v3.72 (2026-12-04) made it so.

**Quick View** (the timeline peek):

- **April 2026:** in stacked layouts the digits squish down when Quick View is up (Sterling: "vertical stacked layout should squish to size 1 when quick look is up").
- **About 2026-06-04:** keep 2 units from the screen bottom normally but only 1 unit from the Quick View bar, for both digits and the bottom info line.
- **Round watches (v3.70, October, from later work):** full mode keeps the digit tops fixed and shortens the bottoms. Wide and stacked ignore the peek. The December emulator QA flagged that as a problem on gabbro wide; see PROJECT_CONTEXT.

**Touch:** Sterling (about 2026-05-20): "the touch stuff isn't working (never did: forgot to mention)", and "Still no touch" in later builds. All touch code was removed in v3.59k. If touch returns, it needs testing on emery and gabbro hardware first.

## 5. Settings page

- **Custom inline HTML page, not Clay** (v3.45, 2026-05-27), following Radium 2: full control over layout and pickers, and the two faces' settings stay alike.
- **Structure** (spec about 2026-05-28, built v3.52–v3.54, 2026-05-30 to 06-01), with what Sterling asked for in each area:
  1. **Display mode** (always on / off / shake / shake 1 min).
  2. **Layout** (wide / stacked left / stacked right).
  3. **Wide lines** (predefined combinations).
  4. **Stacked lines** (up to 8 single items, each picked from a list).
  5. **Colors.** Dynamic (Pace) or Standard (§1 and §2; named 2026-12-11). On black-and-white watches, the Invert setting.
  6. **Units.**
- **Cleanup pass (v3.54, 2026-06-01):** plain ASCII labels, no example data in the labels, no time divider.
- **Color picker (v3.58–v3.59):** a collapsed picker that opens on click, laid out like Radium 2's.
- **v3.62 (2026-08-10):** the pace palette selector (Dark / Medium / Light / Static) and a colon color picker. This came after Sterling noted "there's no dark/medium/light selector in the step pace progression section". The section was then called **Step Pace Progression**.
- **Platform-aware page:** the page shows only the options that apply to the watch (color pickers on color watches, Invert on black-and-white).
- **Reordering:** the early page had up/down arrows to reorder lines. A webview bug (setting `.value` alone didn't redraw the selection) was fixed in v3.47d by also setting `option.selected`.
- **Saved settings:** the phone keeps them under a versioned storage key (`tallboy_settings_v3xx`), which changed whenever the shape of the settings changed. Don't rename message keys or persist keys; existing users would lose their settings.

## 6. TallBoy and Monogram, and other things newcomers get wrong

- **Monogram (not in the notes).** These notes say little about Monogram beyond listing it as a sibling face with its own drawn digits, aimed at gabbro. Later design notes (October 2026) record Sterling's view: TallBoy's round layout achieves about 90 % of what Monogram was attempting, so TallBoy effectively supersedes it. If Monogram is revived, it would likely be rebuilt as a branch of TallBoy, not developed separately. **Check with Sterling before acting on this.**
- **TallBoy is the readable face.** Early TallBoy docs carried the shared design tenet "Artfully vague > precisely readable". For TallBoy that applies to the background color only; the digits are meant to be as large and plain as possible. Don't make the digits more stylized in the name of the tenet.
- **The digits are Sterling's drawings on a unit grid:** 8 px per unit on emery and 6 px on 144 px watches, with fixed curves and stretching straights. The 8 has no crossbar; it is two overlapping 4-unit circles. Check any glyph change against that rule.
- **Gabbro is a round color watch.** The June config page and some early docs got this wrong.
- **HR sensors** are on emery (every Pebble Time 2) and on the Pebble 2 HR model of diorite only; the Pebble Round 2 (gabbro) has none. Since 2026-12-07 the face checks the model at start and hides the heart line on a watch without one. Store copy says "on supported models".
- **"Expected" and "Typical" mean the same thing** (typical steps by this time of day). The config page says Typical.
- **Black above 1000 % pace is intentional,** not a bug. It went missing in the code for a while (the top step was magenta for everything above 700 %) and was restored on 2026-12-07, when Sterling confirmed it: "seems reasonable to have it end where it started. Plus, black looks great." On black the digits are always white, the light palette included.
- **Spacing questions:** the answer is almost always "units": 2 for large gaps, 1 normally, half a unit only when space is tight. Sterling expects math first and then checks by eye on a device.
