# What the next port can use

## The Delphi menu in a browser

`src/menu` is Delphi 5. pas2js compiles it to JavaScript as it is, with two additions:

| file | what |
|---|---|
| `port/menu/Vcl.pas` | the part of Delphi's library that the menu uses, drawn on a canvas: forms, buttons, images, labels, lists, edit fields, tabs, timers, `TCanvas`, `TBitmap` |
| `port/menu/changes.py` | changes to lines of the Delphi text, per unit, as pairs of old and new text. A pair that isn't found stops the build |
| `tools/menu-forms.py` | the forms (DFM) out of `Menu.exe` as data |
| `tools/build-menu.py` | copies, changes, compiles |

What cost time:

- Delphi waits in `ShowModal`; a page can't. The units that show a window get `async` and `await` in `changes.py`.
- Every start of the menu is a new process. Global variables keep nothing between two visits; what has to stay is in the save.
- Letters must be as wide as in Windows or lines break elsewhere. The menu asks the page (`metrics` in `source/`) for the font's own numbers and measures with those, not with the canvas.
- `WriteBuffer(Value, SizeOf(Value))` has no meaning in JavaScript; the stream classes in `Vcl.pas` have `PutInteger` and the like, and `changes.py` uses those.

## The C++ race in a browser

- `port/platform` stands in for DirectDraw, Direct3D 5, DirectInput and DirectSound; `port/web` replaces its SDL side by WebGL 2 and a page. Grachten Racer and A2 Racer II by NL Retro Decomps have the same engine family.
- The game can't wait in a loop, so the page calls `vr_frame` for each picture. Every loop that waits (pause, start lights, questions) became a state.
- WebAssembly checks the type of a function at every indirect call. The script engine calls through `void*`: see `ScriptPointer` in `port/CMakeLists.txt`.
- `patch_source(file old new)` changes one place in a copy of a source file and stops when the text is not there.
- `MEMORY_CHECK=ON bash tools/build-engine.sh` builds with AddressSanitizer, and `tools/checks/tables.mjs` drives every stage with it. Three options matter: `halt_on_error=0` finds all places in one run, `malloc_context_size=0` makes loading take seconds and not minutes, and `-fsanitize-recover=address` allows both.

## Editions

`tools/compare-editions.py` compares the functions of two builds of the same program with addresses taken out. The English and German `spel.dat` are one newer build; the few places where it does something else are patches that also hold for Dutch.

## Checks

| file | what |
|---|---|
| `tools/checks/drive.js` | drives a race along the road, on a faster clock |
| `tools/checks/career.mjs` | all characters, all stages, through the real menu |
| `tools/checks/route.mjs` with `route-*.json` | walks the menu and photographs each screen, for `tools/screens.mjs` |
| `tools/checks/behavior.mjs`, `tools/original-behavior.py` | prizes, locks, sounds and a new save, against the original |
| `tools/checks/steps.mjs` | the same keys at 30 to 240 pictures a second |
| `tools/checks/pad.mjs` | play with only a controller |

Tools: Emscripten in `toolchain/emsdk`, pas2js in `toolchain/pas2js`, SDL3's headers in `toolchain/dl`. They are not in the repository; the compiled programs are, in `game-data/`.
