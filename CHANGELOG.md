# TallBoy changelog

Version-by-version history: `docs/history.md` (v0.1–v3.61) and the version sections in `PROJECT_CONTEXT.md` (v3.62 onward). This file logs fixes and cleanup from handoff passes that do not bump the version.

## Unreleased

### Quick View fit (2026-12-03)
- Rect wide mode no longer draws the digits over the info lines when Quick View is up: the peek covers the bottom lines, and the digits squish only once it reaches them (then a crop of at most one UNIT, then the innermost top lines drop). Round wide follows the same rule. The rect stacked column keeps its line pitch under the peek. The day slot reads "Wed" in stacked and round columns. The wide minute blink can squish further when the digits are already small. Full-screen layouts are unchanged. Details in `PROJECT_CONTEXT.md` ("2026-12-03 Quick View fit").

### License (2026-12-03)
- Added `LICENSE`: the code is GPL-3.0-or-later. Images and written material are CC BY-SA 4.0. Details in the README's "License" section.

- 2026-12-03 — Comments only, `[unbuilt]` (no watch code touched): header comments for `src/pkjs/index.js` (what the phone side does, the fetch schedule, the missing-field rule, settings storage) and `tests/weather.test.cjs`. `node tests/weather.test.cjs` passes (4/4).
- 2026-12-03 — Build repair (commit `9e95b76`): `wscript`, manifest `usesPermissions`, the light-palette no-data fallback, separate UV freshness, and JS handling of missing fields; off-by-default emulator QA hooks (`0886f6f`). Built on all 7 platforms (SDK 4.47.3). Details in `PROJECT_CONTEXT.md`.
