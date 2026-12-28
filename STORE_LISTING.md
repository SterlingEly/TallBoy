# TallBoy — Store Listing

> **Not yet published.** While TallBoy is unpublished, this file *is* the listing. Once it is published, edits to this file become update drafts for the next release. Open pre-release items are under "Notes" at the bottom.

## Name
TallBoy

## Short Description
Squishy time, colored by your movement. Huge vector-drawn digits that fill your screen, squish on every minute, and sit on a background color that shows how your day is going.

## Full Description

TallBoy is a watchface that makes the time as big as the screen allows.

The digits are drawn as vectors, not fonts, so they stretch to use all the height there is. Every minute they anticipate, squish and expand into the new time. Choose a full-screen time, a wide layout with info lines above and below, or a stacked layout with the time on one side and a column of info on the other. All three layouts work on round watches too. By default the time has the screen to itself and a shake of the wrist toggles your info lines; you can also keep them always on, or have a shake show them for a minute.

Behind the digits, the background color is a pace indicator: it compares your steps so far today with what you typically have done by this time of day, and shifts from red through the spectrum to magenta as you fall behind or pull ahead. Color is mood, not a number. The watch is the barometer; the phone is the app.

Pick what you want to see: day, date, weather, UV index, air quality, steps, distance, calories, sleep, heart rate (on supported models), sunrise, sunset, daylight remaining, battery, Bluetooth status, and more. Anything that is missing or out of date is hidden or shown as "--", never as a wrong number.

TallBoy is an original design by Sterling Ely.

---
FEATURES:
- Oversized vector-drawn digits that fill the available height and animate on every minute change
- Three layouts: full-screen time, wide (info lines above and below), and stacked left/right (time on one side, info column on the other), on every platform including round
- In the wide layout, either side can show one large line instead of the small ones (all but the Classic and Time Round)
- Shake to show or hide your info lines, show them for a minute, or keep them always on
- Pace-based background color: today's steps compared with your typical steps at this time of day, shown as a color spectrum
- Four pace palettes (dark, medium, vivid, light), or a fixed theme: 32 presets, then your own colors for the time, shadow, each info line and the background
- Opens with a quick grow-and-settle of the digits, and every move takes the same time on every Pebble
- "08:04" or "8:04" for 12-hour time (hidden when the watch is set to 24-hour)
- Separately colorable colon, and independent color choices for digits, info text and background
- Weather, UV index and air quality from Open-Meteo (no account or API key needed)
- Steps, distance, active and total calories, sleep, and heart rate on supported models
- Sunrise, sunset, daylight duration and daylight remaining
- Hide, don't mislead: stale or unavailable data is hidden or shown as "--" rather than as zeros
- Info lines fit their space: each shows the longest version of its text that fits, never cut off
- Round-screen geometry measured against the bezel for Pebble Time Round and Pebble Round 2
- Makes room for Quick Look (the notification peek); on round watches the stacked layout lets the panel cover part of the time
- Double buzz when your phone disconnects (can be switched off; never during Quiet Time)

PERMISSIONS (what each one is for):
- Health: steps, distance, calories, heart rate and sleep for the info lines and the pace colors. Read on the watch.
- Location: finds your weather, UV, air quality, sunrise and sunset. Only a rounded position (about 1 km) goes to Open-Meteo, about every 30 minutes, and never with Info set to Off.
- Internet: reaches only Open-Meteo, for weather and air quality. No account, no ads, no tracking.

PLATFORMS:
Pebble Classic/Steel · Pebble Time/Steel · Pebble Time Round · Pebble 2 · Pebble Time 2 · Pebble 2 Duo · Pebble Round 2

---
2026: TallBoy designed by Sterling Ely, digits and all
2026: Built by Sterling Ely & Claude (Anthropic)

Weather, UV and air quality data from Open-Meteo. Air quality data is CAMS ENSEMBLE (Copernicus Atmosphere Monitoring Service) via Open-Meteo.

Feedback is appreciated: please hit me up at @sterlingely on Twitter/X with any bugs or feature requests!

---

## Release Notes

### 1.0 (first public release)
- First public release.

---

## Notes (not part of the listing — for Sterling/Claude)

- **Template:** new listings and future update drafts start from the live Radium 2 listing on repebble (https://apps.repebble.com/radium-2-radial-bar-graph_69a6531826cc4f0009c65926): tagline, description, features, platforms, credits, feedback line. It is the best listing so far, not a perfect one. The repo copy at `SterlingEly/Radium2` STORE_LISTING.md mirrors it.
- **Status of this file:** unpublished, so no "DRAFT" label (Sterling, 2026-10-24). After publication this file holds update drafts only.
- **Pre-release status:** internal version v3.74. v3.65–v3.74 were first compiled on 2026-12-03 (SDK 4.47.3, all 7 platforms, emulator only) and have not been tested on a device; feature claims come from `README.md` and `PROJECT_CONTEXT.md`, so re-check them against the build before submitting. Public version number, screenshots and banner are still to do.
- **Framing (decided 2026-10-24):** TallBoy is more original work than Radium 2 or Bar Graph 2. It is not a rebuild of an older face, so there is no "rebuilt from" timeline. Credits read: design by Sterling, implementation by Sterling & Claude.
- **Monogram relationship:** Monogram is **deferred** (superseded by TallBoy on round, which covers about 90% of what Monogram was meant to be). Revival only if bounds can someday be pushed dynamically to fit the circle; then branch Monogram off TallBoy. The public listing need not mention Monogram.
- **Version label:** `appinfo.json` has `versionLabel` 1.0; internal builds are v3.xx. Collapse the internal history into one first-release note.
- **UUID:** `526b3750-3c97-444d-bde3-ad89829833af` in `appinfo.json`, a random (version 4) UUID set 2026-12-05 at Sterling's request, replacing the hand-typed placeholder `b5c2d3e4-…`.
- **Hardware claims:** heart rate is only on emery and diorite (HR model); say "on supported models", never list platforms in store copy.
- **Attribution:** the CAMS/Open-Meteo acknowledgement is already in the credits above; keep it in the shipped store copy and README (see PROJECT_CONTEXT, Source of Truth).
- **Not yet verified on device:** v3.65–v3.74 and every fix since (round spacing, stacked/wide on round, Quick Look, fitted info lines). The "all three layouts on round" claim depends on that device test.
- **Plugins (preview, announced 2026-10-23):** future-only. TallBoy fetches weather in PebbleKit JS today and keeps doing so; replicating existing capabilities in plugins is not useful because backward compatibility must be maintained. Consider plugins only for future faces or upgrades that truly gain new opportunities, and never publish a plugin-using build until the API stabilizes.
