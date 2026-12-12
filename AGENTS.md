# AGENTS.md: TallBoy

Instructions for AI coding agents working on this Pebble watchface. This file follows the open [AGENTS.md](https://agents.md/) convention. It is a short signpost: the details live in the files it names, and those files win if this one disagrees with them.

## Start here

- Read [`PROJECT_CONTEXT.md`](PROJECT_CONTEXT.md) in full before changing code. It is the authoritative handoff: design intent, current state, code map, known issues and rejected approaches.
- [`README.md`](README.md) is the public overview, credits and build guide. [`CHANGELOG.md`](CHANGELOG.md) records each change. [`STORE_LISTING.md`](STORE_LISTING.md) holds the store text.

## Build and check

- Run `pebble build` from the repository root with a current Pebble SDK. The build targets all seven Pebble platforms (aplite, basalt, chalk, diorite, emery, flint, gabbro); exact SDK notes are in the README and PROJECT_CONTEXT.md.
- `node --test tests/weather.test.cjs` checks the phone-side weather mapping.
- `python3 tools/qa/tallboy_qa.py OUT_DIR` screenshots fake-data scenarios in the emulator on every platform (QA builds only).
- Look at every platform you touched in the emulator. Say plainly what was only checked in the emulator and what ran on a real watch.

## Store listings

Not published yet. [`STORE_LISTING.md`](STORE_LISTING.md) is the listing text until it is; add the live store links here and in the README once it ships.

## Working rules

- Code must explain itself: clear, clean and well commented, readable by anyone with or without other documentation.
- Keep PROJECT_CONTEXT.md, CHANGELOG.md, README.md and STORE_LISTING.md in step with any change that affects them.
- This is a public repository and its docs must stand alone. Link only to public pages: this repository, its sibling repositories, the store listings and credited upstream work.
- Keep the design lineage and credits in the README intact.
- Changes land on `main` in small commits that can each be reverted. Leave other contributors' branches alone.
