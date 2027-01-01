# Releasing TallBoy

The standard release steps for Sterling's Pebble faces were written up from the Bar Graph 2 v2.0 release
(2027-01-01), and Sterling wants every release done the same way: see
[Bar Graph 2's RELEASING.md](https://github.com/SterlingEly/BarGraph2/blob/main/docs/RELEASING.md) for the full steps
(settle the build, make the store assets, write the listing, publish on Rebble then import to the Pebble store,
then keep both stores in step). The store tools are in
[Bar Graph 2's tools/store](https://github.com/SterlingEly/BarGraph2/tree/main/tools/store); copy them into this
repo's `tools/store/` when they're needed here.

## What's particular to TallBoy

- **A new app:** TallBoy 1.0 is its first store release, with its own UUID (`526b3750-…`, set 2026-12-04). The older TallBoy builds used another UUID; that one must be removed from the watch by hand.
- **Store GIFs cycle into the info views:** launch, plain, info mode, Quick View, info mode, plain (Sterling, 2026-12-12). Lab: pass the tap handler to `lab_patch.py`; capture with `STEPS="L28 S T50 Q1 Q0 S T50" TAPWAIT=0.5`, demo health data from `build/qa_scenario.h`.
- **Permissions** (Health, Location, Internet) are all used and explained in the listing.
- Open before 1.0 (from round 3): release notes, the story at the end of the listing, a check of the round layouts on a watch.

## Rules that apply to every release

- Store assets are made only from the final build, after the peer review's fixes land.
- The public version moves only on a store release; the build table in `PROJECT_CONTEXT.md` records the store build.
- Store GIFs (Sterling, 2027-01-01): "start with 1 frame of the end state, then do the intro animation, then hold for
  a while before repeating." Every shot shows 8:40 AM, Wed Sep 30.
- Both stores are updated separately: each release and each listing change goes to Rebble and to the Pebble store.
- If Rebble's publish button shows an error, check the app list before pressing it again (for Bar Graph 2 the first
  press had created the app, and the retry failed with "UUID already exists").
