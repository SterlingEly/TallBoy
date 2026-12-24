# Settings page live preview

The settings page draws the face at the top of the page and redraws it as the settings change. It doesn't redo the
face's layout in JavaScript: the face's own C source is built for the browser as WebAssembly, so the preview is the
face's own drawing code.

- `face.c` includes the face's `main.c` (`build.sh` passes its path) and then `shim.c`.
- `shim.c` stands in for the parts of the Pebble SDK the face calls (graphics, fonts, time, timers, health, persist,
  AppMessage dictionaries, layers, the frame buffer) and draws into an 8-bit framebuffer, one GColor8 byte a pixel.
  Text is drawn from PebbleOS's own font files, so it matches the watch; round ends and diagonals are simple
  rasterizers and can differ from the watch by a pixel at their edges.
- `gen_fonts.py` copies the system fonts the face names (`FONT_KEY_...`) from the PebbleOS source into `fonts.inc`.
- `build.sh` compiles one module per watch and writes `src/pkjs/preview_faces.js`: each module gzipped, then
  base64, with its screen size and the message key numbers it was built with. The page undoes the gzip with the
  browser's `DecompressionStream`; a phone whose browser lacks it gets the page without a preview, and a note.
- `src/pkjs/preview.js` puts the canvas and its script into the page (`config.js` calls `previewParts(platform)`).
  The page reads its settings with `collect()` (the object Save sends), turns them into the watch's message with
  `src/pkjs/message.js` (the same function index.js sends with, copied into the page as source), and passes that
  through the face's own inbox handler. `message.js` also says what the preview shows that a still picture can't
  wait for (info that appears after a shake shows at once).

These files are the same in every face's repo (`shim.c`, `face.c`, `gen_fonts.py`, `build.sh`, `src/pkjs/preview.js`);
`message.js` and `preview_faces.js` are each face's own. A fix to a shared file goes into each repo.

Sample data is fixed (8:40 on Wed Sep 30, 6,234 steps, 72 F) and the page labels it.

## Rebuilding

After `pebble build` (build.sh reads each watch's defines and the message keys from `build/`):

```
tools/preview/build.sh /path/to/pebbleos-source   # first time: writes fonts.inc from the PebbleOS font files
tools/preview/build.sh                            # after that: every watch
PLATFORMS="emery gabbro" tools/preview/build.sh   # some watches only
```

Then run `pebble build` again so the new `preview_faces.js` goes into the app. Rebuild after any change to the
face's C source, or the preview shows the old face. Needs clang with the wasm32 target and wasm-ld. `fonts.inc` and
the `.wasm` files are not kept in the repo.

Each watch's build is about 35 to 50 KB in the app (gzip, then base64), and the page carries only the one for the
watch it is opened for. The app's JavaScript carries all seven.

## Credits

The fonts are PebbleOS's system fonts (Gothic and Leco), from the PebbleOS source, Apache License 2.0.
