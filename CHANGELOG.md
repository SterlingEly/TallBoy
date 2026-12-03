# TallBoy changelog

Version-by-version history: `docs/history.md` (v0.1–v3.61) and the version sections in `PROJECT_CONTEXT.md` (v3.62 onward). This file logs fixes and cleanup from handoff passes that do not bump the version.

## Unreleased

### License (2026-12-03)
- Added `LICENSE`: the code is GPL-3.0-or-later. Images and written material are CC BY-SA 4.0. Details in the README's "License" section.

- 2026-12-03 — Comments only, `[unbuilt]` (no watch code touched): header comments for `src/pkjs/index.js` (what the phone side does, the fetch schedule, the missing-field rule, settings storage) and `tests/weather.test.cjs`. `node tests/weather.test.cjs` passes (4/4).
- 2026-12-03 — Build repair (commit `9e95b76`): `wscript`, manifest `usesPermissions`, the light-palette no-data fallback, separate UV freshness, and JS handling of missing fields; off-by-default emulator QA hooks (`0886f6f`). Built on all 7 platforms (SDK 4.47.3). Details in `PROJECT_CONTEXT.md`.
