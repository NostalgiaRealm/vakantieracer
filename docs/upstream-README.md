<div align="center">

# Vakantie Racer

[![Build and compare](https://github.com/NL-Retro-Decomps/vakantieracer/actions/workflows/build.yml/badge.svg)](https://github.com/NL-Retro-Decomps/vakantieracer/actions/workflows/build.yml)
[![CI](https://github.com/NL-Retro-Decomps/vakantieracer/actions/workflows/ci.yml/badge.svg)](https://github.com/NL-Retro-Decomps/vakantieracer/actions/workflows/ci.yml)
[![License: GPL-3.0-or-later](https://img.shields.io/badge/License-GPL--3.0--or--later-blue.svg)](../LICENSE)

<!-- status -->
| Matching | Port | Progress |
|---|---|---|
| 4,804 of 4,804 functions, 100.00% of the bytes | Not started | [Progress and scoreboard](https://vakantieracer.retrodecomps.nl) |
<!-- /status -->

<img src="media/cover.jpg" width="220" alt="Box cover of Vakantie Racer: six cartoon holidaymakers behind a camper van, with the Eiffel Tower on the left and a palm beach on the right">

</div>

> [!IMPORTANT]
> **The game is not included.** You need your own copy of the Vakantie Racer CD. Nothing here changes or redistributes the original files.

A matching decompilation of **Vakantie Racer** (Davilex, 2000, Windows): its source code, written again until it compiles to exactly the same machine code as the programs on the CD.

In the game you race campers, caravans and cars from Maastricht to the Côte d'Azur, by way of Paris, Lyon and Marseille. It runs on a later version of the engine of [A2 Racer II](https://github.com/NL-Retro-Decomps/a2racer2).

It consists of three programs, and all three count:

| Program | What it does | Written in |
|---|---|---|
| `VRacer.exe` | Starts the menu, then the race, then the menu again | Visual C++ 6.0 |
| `spel.dat` | The race. It is an ordinary program under another name | Visual C++ 6.0 |
| `Menu.exe` | Everything around the race: characters, garage, wheel of fortune, results | Delphi 5 |

## Play

The port can't replace the game yet: you can drive a race, but there is no menu. It is being made from the decompiled source, for Linux, Windows and the browser: see [the plan](PLAN.md#the-port).

The original runs under Wine: [docs/reference/runtime-wine.md](reference/runtime-wine.md).

## How it works

```mermaid
flowchart LR
    VR["src/vracer/ (C++)"] --> VC6["Visual C++ 6.0 (Wine)"]
    SP["src/spel/ (C++)"] --> VC6
    VC6 --> REC["reccmp vs VRacer.exe & spel.dat"]

    MN["src/menu/ (Delphi)"] --> D5["Delphi 5 (Wine)"]
    D5 --> DCMP["tools/delphi/compare.py vs Menu.exe"]
```

## Matching decompilation

Each function is compiled with the original compiler and compared with the original, instruction by instruction. It counts when nothing differs. [How matching works](https://github.com/NL-Retro-Decomps/.github/blob/main/docs/HOW-MATCHING-WORKS.md) explains the idea, [docs/MATCHING.md](MATCHING.md) the workflow here and [docs/COMPILER.md](COMPILER.md) the compilers.

```sh
tools/check.sh                               # build, compare, print the progress
tools/reccmp.sh spel --nolib                 # the score of every function in src/spel
tools/reccmp.sh spel --verbose 0x4773c0      # where one function differs
```

`VRacer.exe` is finished. `Menu.exe` has its own comparison, `tools/delphi/compare.py`. Code of Microsoft and Borland inside the programs does not count, and neither does the DelphiX library.

## Setup

You need Linux, Wine with its 32-bit part, Python 3.10 or newer, the CD and the compilers. The compilers are not included: [docs/COMPILER.md](COMPILER.md) says which ones and where they go.

```sh
mkdir -p orig
cp "<CD>/data/spel.dat" "<CD>/data/VRacer.exe" "<CD>/data/MenuData/Menu.exe" orig/
python3 -m venv .venv && .venv/bin/pip install -r requirements.txt
.venv/bin/reccmp-project detect --search-path orig
tools/setup.sh      # says what is still missing, and checks that your version of the game is ours
```

Run `tools/setup.sh` again when a `git pull` changed `requirements.txt`: it says whether you need a newer reccmp, and how to get it.

## Layout

| Path | Contents |
|---|---|
| `src/spel/`, `src/vracer/` | The decompiled C++ of `spel.dat` and `VRacer.exe` |
| `src/menu/` | The decompiled Delphi of `Menu.exe` |
| `tools/` | Setup and checks; `build/` compiles, `analysis/` reads the programs, `delphi/` is for `Menu.exe`, `research/` holds the older research scripts |
| `data/` | The function lists, the functions that match, checksums; `captures/` has recordings of the running original |
| `docs/` | [The plan](PLAN.md), [a worked example](EXAMPLE.md), [matching](MATCHING.md), [the compilers](COMPILER.md) |
| `docs/research/` | [What has been established](research/README.md) about the game, and what is open |
| `docs/reference/` | File formats, physics, AI, police, traffic, the menu, running the original |
| `port/` | [The port](../port/README.md): you can drive a race, without a menu yet |

## Contributing

[CONTRIBUTING.md](../CONTRIBUTING.md) says how to help, and [docs/PLAN.md](PLAN.md) what is next.

## Credits

<details>
<summary>Credits</summary>

- The game and its box cover: Davilex, 2000. The cover shown is that of the later "The Ultimate Race Collection" edition.
- [reccmp](https://github.com/isledecomp/reccmp), from the LEGO Island decompilation, compares our build with the original. We use [our fork](https://github.com/NL-Retro-Decomps/reccmp).
- The build, the function finder and the library matching come from [Grachten Racer](https://github.com/NL-Retro-Decomps/grachtenracer) and [A2 Racer II](https://github.com/NL-Retro-Decomps/a2racer2).
- [Capstone](https://www.capstone-engine.org) disassembles, and [Wine](https://www.winehq.org) runs the compilers of 1999.

</details>

## License

Our code and notes are under the [GNU General Public License, version 3 or later (GPL-3.0-or-later)](../LICENSE), with an additional attribution term under GPL section 7(b) (see [NOTICE.md](../NOTICE.md)). Any work containing this material must preserve the credit text ("Based on the Vakantie Racer decompilation by NL Retro Decomps / https://github.com/NL-Retro-Decomps/vakantieracer") in its Appropriate Legal Notices. New contributions come in under GPL-3.0-or-later with this term.

Earlier versions published under the MIT License retain their notice in [LICENSES/MIT.txt](../LICENSES/MIT.txt). The license does not cover the game: Vakantie Racer, its data and its box cover are the property of their rights holders. This repository contains no game data and is meant for people who own the game. It is a fan project, not affiliated with Davilex or its successors.
