# Parity report

**No claim of full parity.** One activity was played through, the rest was opened and driven for a short time.

## What was tested

Version 1.0.0, 2 January 2027, all with test programs that press the keys.

| what | how | result |
|---|---|---|
| Representative activity | new player types a name, quick race, back to the menu, browser page closed and opened: the kit's checks, in Dutch everywhere and in English and German in Chromium | pass: player, progress and settings kept |
| The holiday race | `tools/checks/career.mjs`: all five characters through all six stages in each language, with the game's own results, prize wheel and ceremonies. Each race really starts and ends after some seconds | 90 races won, every prize given, 0 errors |
| Screens | [screens.json](screens.json), against the running originals under Wine | 136 of 137 compared, 1 from the code only, 0 problems |
| Behavior against the originals | the save of a new player, every win in order, prizes, shop, sounds | 5 cases the same, 1 different on purpose |
| All stages, all cars | `tools/checks/tables.mjs`: 40 s of driving and the finish, with a program that reports every access outside a table | 28 races, 0 reports: [table-limits.md](table-limits.md) |
| The same driving at 30, 60, 120 and 240 pictures a second, with dropped and uneven pictures | `tools/checks/steps.mjs` | until the first contact the speed differs by at most 0.7 (the car drives about 20); the distance of the camera is the same, without jumps |
| Window sizes, upright to 3440×900, changed during play, in a pause and behind the settings; 20 render scales, 5 resolutions, 4 levels of MSAA | `tools/checks/picture.mjs` | Chromium, Firefox, WebKit: pass |
| Controller, simulated | `tools/checks/pad.mjs`: a name, the menus and a race without keyboard or mouse | pass |
| Browsers | kit: Playwright Chromium, Firefox, WebKit, each as a desktop and as a phone; installed Chrome 159 and Firefox 162 | pass |
| Android | emulator, Android 15, Chrome 159, real taps, turned during the race, Chrome closed and opened | pass |
| Processor time | kit, a phone's picture of 800×360 at 2 pixels | 1.5 ms per picture on a busy computer (4 or less is the aim) |
| Memory | 64 MB for the race, and it may grow. Five minutes of each stage, and four races in one session | never grew; the page stays at 7.9 MB |
| Sound on a slow line | `tools/checks/slow.mjs`: films, menu and a race with an empty cache, at 12 and 3 Mbit/s | 0 ms lost, films don't stop. The check does see a stop made on purpose |
| Request limit | server that answers 429 or 503 after 8 requests in 4 s, or ends answers halfway | waits, says so, goes on; the files are right |
| Website update | stand-in 0.9.0 to 1.0.0, Chromium and Firefox: returning player, open tab, new visitor | player and settings kept |
| Linux | program and AppImage | pass |
| Windows | installer and zip in new Wine prefixes: two cold starts each, first screen seen before any input, race, restart | pass |

**Not tested:** Windows itself, macOS (the packages were built and their signatures checked, never started), real phones and controllers, a career driven by hand to the finish, older browsers, printing on paper.

There is no flicker between two steps to look for: the game makes one step for each picture.

Firefox keeps films out of its cache, so a returning player who watches the opening film there downloads it again (11 MB).

## Faults of the original that were corrected

| fault | now | check |
|---|---|---|
| The camera behind the car went a fixed part of its way in every picture: it hung further back at low rates and jumped when pictures were uneven | follows the clock; at 60 pictures a second as it was | `steps.mjs` |
| Smoke, skid marks, the flag, trains, planes, helicopters and the camera of the start counted pictures, so one slow picture changed their speed | steps of 1/60 second | `steps.mjs` covers the clock; the rest by reading the code |
| Cars after a hit and loose objects slowed down per picture | per time | the same |
| The clock was a number that gets coarser while the computer stays on, which makes motion uneven | double precision | `steps.mjs` |
| Values from bonus scripts were written 4 bytes past their place | one size on both sides | `tables.mjs` |
| The last of the traffic, the end of the road and the finish camera were looked up outside their tables | looks inside | `tables.mjs` |
| Lines of speech that are not on the disc stayed silent | see [intentional-differences.md](intentional-differences.md) | |
| A name of nothing or only spaces was accepted | asks again | |
| Stopping before the script was loaded ended in a crash | ends normally | |

## How to repeat

`tools/game.mjs` has this game's steps for the checks in `tools/kit/`; each file there says how it is started. The game's own checks are in `tools/checks/`, with the same note at the top. `MEMORY_CHECK=ON bash tools/build-engine.sh` is needed before `tables.mjs`.
