# Settings page live preview

The settings page draws the face at the top of the page and redraws it as the settings change. It doesn't redo
TallBoy's layout in JavaScript: `src/main.c` itself is built for the browser as WebAssembly, so the preview is the
face's own drawing code.

- `tb.c` includes `../../src/main.c` and then `shim.c`.
- `shim.c` stands in for the parts of the Pebble SDK that main.c calls (graphics, fonts, time, timers, health,
  persist, AppMessage dictionaries, layers) and draws into an 8-bit framebuffer, one GColor8 byte a pixel. Text is
  drawn from PebbleOS's own font files, so it matches the watch; round ends and diagonals are simple rasterizers and
  can differ from the watch by a pixel at their edges.
- `build.sh` compiles one module per watch and writes `src/pkjs/preview_faces.js`: each module as base64, with its
  screen size and the message key numbers it was built with.
- `src/pkjs/preview.js` puts the canvas and its script into the page (`config.js` calls `previewParts(platform)`).
  The page sends its settings to the module through main.c's own inbox handler, the way the phone sends them, using
  the same `collect()` object that Save sends.

Sample data is fixed (10:08 on Wed Sep 30, 6,234 steps, 72 F) and the page labels it.

## Rebuilding

After `pebble build` (build.sh reads each watch's defines and the message keys from `build/`):

```
tools/preview/build.sh /path/to/pebbleos-source   # first time: writes fonts.inc from the PebbleOS font files
tools/preview/build.sh                            # after that
PLATFORMS="emery gabbro basalt" tools/preview/build.sh
```

Then run `pebble build` again so the new `preview_faces.js` goes into the app. Needs clang with the wasm32 target
and wasm-ld. `fonts.inc` and the `.wasm` files are not kept in the repo.

Each module is about 90 KB (118 KB as base64), and the page carries only the one for the watch it is opened for.
This first version builds Time 2 (emery) and Round 2 (gabbro) only, as a test of whether the Pebble app's settings
page loads it; other watches get the page without a preview.

## Credits

The fonts are PebbleOS's system fonts (Gothic and Leco), from the PebbleOS source, Apache License 2.0.
