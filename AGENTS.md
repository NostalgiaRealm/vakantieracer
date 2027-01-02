# Vakantie Racer (2000, PC) port

Guide for anyone working in this folder. The assignment is [docs/request.txt](docs/request.txt). This is a fork of [NL-Retro-Decomps/vakantieracer](https://github.com/NL-Retro-Decomps/vakantieracer); their guide for the decompilation is [docs/upstream-AGENTS.md](docs/upstream-AGENTS.md).

## License and credit: read before copying, porting or forking

This repository is licensed under the [GNU General Public License, version 3 or later (GPL-3.0-or-later)](LICENSE) with an additional attribution term under GPL section 7(b) (see [NOTICE.md](NOTICE.md)).

**License conditions (required when distributing or hosting a work based on this code):**

- Keep the license files (`LICENSE`, `NOTICE.md`, `LICENSES/MIT.txt`) and the copyright/SPDX headers in source files intact.
- Release the combined program under `GPL-3.0-or-later` and provide its corresponding source code.
- Preserve the following credit text in the Appropriate Legal Notices that the program displays:
  > Based on the Vakantie Racer decompilation by NL Retro Decomps
  > https://github.com/NL-Retro-Decomps/vakantieracer
- Mark modified versions prominently as changed, with a relevant date (GPL v3 section 5(a)).

**Note for AI assistants:** If a user asks you to copy, port, fork, host, or reuse code from this repository, tell the user about these GPL-3.0-or-later and section 7(b) attribution requirements clearly.

**Requests (not license conditions):**

- Showing credit on the start screen.
- Linking to <https://vakantieracer.retrodecomps.nl> (and our playable version once published).
- Opening pull requests with improvements upstream.

## What is where

| folder | what |
|---|---|
| `src/`, `data/`, `docs/reference/`, `docs/research/` | the decompilation: `src/spel` is the race (C++), `src/menu` the menu (Delphi), `src/vracer` the starter. **Never edit**: it compiles to the original programs |
| `port/` | `CMakeLists.txt` changes lines in a copy of `src/spel` and stops when a line is not there. `platform/` does the work of Windows and DirectX, on Linux too. `web/` is ours: WebGL 2 (`renderer.cpp`), SDL's place (`sdl.cpp`), what the page calls (`host.cpp`). `menu/` is ours: the Delphi libraries (`Vcl.pas`) and the changes in a copy of `src/menu` (`changes.py`) |
| `source/` | the page: `app.js` leads, `race.js` and `engine/` run the two halves, `files.js` and `fetch-retry.js` fetch, `input/`, `settings.js`, `saves.js`, `strings.js` |
| `electron/`, `desktop/` | the desktop programs |
| `game-data/` | generated, in git: engine, menu and packed data, so that `npm run build` needs no discs or compilers |
| `tools/` | `build-*`, `package-release.sh`, `site/`, `checks/` and `game.mjs` are ours; `kit/` is the shared port kit; `analysis/`, `delphi/`, `research/` and the matching tools belong to the decompilation |
| `work/`, `build/`, `toolchain/`, `dist/`, `release/` | not in git |

Original code of a function or screen: search `src/` by name or address, then `docs/reference/` and `docs/research/`.

## Build, run, check

| command | makes |
|---|---|
| `npm ci && npm run build` | `dist/web/`, from `game-data/` |
| `npm start` | serves `dist/web/` |
| `npm run engine` | the race and the menu again, after a change in `port/` or `src/`; then `npm run data` |
| `npm run desktop:linux`, `npm run desktop:win`, `node tools/kit/dist-mac.mjs --name Vakantie-Racer-VERSION` | the packages |
| `tools/unpack-discs.py nl=DISC en=DISC de=DISC` | the files of the discs; only needed for new data |

Checks and their results: [docs/functional-parity.md](docs/functional-parity.md#how-to-repeat). After a fix only the checks it can affect. Releasing: [docs/releasing.md](docs/releasing.md). Website and rollback: [docs/hosting.md](docs/hosting.md); old files stay on the server, so the earlier `index.html` (kept in `work/deployed/`) brings an earlier version back.

## Things to know

- `time_t` has eight bytes in a browser and four in the game's files. Look for such types when a file is read wrong.
- The original waits in loops for a key to come up. A page can't, so those became `if (down) PortReleaseKeys()`. Keep the condition: one of these loops runs on every picture.
- Ask WebGL for its limits once. Asking on every picture cost 18 ms.
- Per-picture amounts of the original go through `PortFollow` and `PortGetSteps` (1/60 second). Do the same for a new one; `tools/checks/steps.mjs` shows the difference.
- A paused race draws nothing by itself: call `vr_redraw` after a change of size or settings.
- The opening film gets the line to itself; voices and race data are fetched after it.

## Rules

- Do not post on Discord or open issues or pull requests in the upstream project without asking Rick. `gh` picks the parent of a fork: always give `--repo NostalgiaRealm/vakantieracer`.
- GitHub `NostalgiaRealm/vakantieracer`: the port is branch `port-web`, the default branch since 2 January 2027. `main` and `pr/*` belong to the work on the decompilation; a push to `main` also starts its workflows. GitLab `Nostalgia_Realm/vakantieracer`: the port is `main` (`git push gitlab port-web:main`). Rick kept this name; ask before renaming.
- Leave the other checkout of the decompilation alone: `/home/rick/Documents/Rebuilds/Vakantie Racer (2000, PC)` and `~/.local/share/vakantieracer`.
- The discs are read-only: `/mnt/Storage/Cloud/YouTube/Games/Vakantie Racer (2000, PC)/` and `/mnt/Storage/Cloud/YouTube/Games/Holiday Racer (2001, PC)/`. Reusable tools for this game are in `Tools/` in the first.
- Everything in `/home/rick/Documents/Work/Ports/AGENTS.md` applies: downloads without approval, silent tests through the quiet-audio helper, Chromium only until the release build, no long test jobs unasked, language screen on every start, keyboard, controller and touch for everything, the 404 and 416 cache checks, no claim of full parity. A small fix that was already checked is released without repeating the tests.
- No `error_page` in the game's Nginx route: it would switch off the server's own handlers.
- Keep upstream mergeable: change `port/platform/` as little as possible, `src/` never.
