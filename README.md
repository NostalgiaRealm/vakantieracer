# Vakantie Racer, Holiday Racer and Urlaubs Raser

Davilex's holiday racing game from 2000, with its three languages in one port for the browser, phones, Windows, Linux and macOS:

- *Vakantie Racer* 1.01, Dutch
- *Holiday Racer* 1.01, English
- *Urlaubs Raser* 1.00, German

Six stages with campers, caravans and holiday cars, from Maastricht to Monaco. The garage, the wheel of fortune, the films, the voices and the help are in it, each in its own language.

**Play: <https://games.nostalgiarealm.com/vakantieracer/>** · Downloads: [GitHub](https://github.com/NostalgiaRealm/Vakantie-Racer/releases/latest), [GitLab](https://gitlab.com/Nostalgia_Realm/Vakantie-Racer/-/releases) · [Changelog](CHANGELOG.md)

This is a fork of [NL-Retro-Decomps/vakantieracer](https://github.com/NL-Retro-Decomps/vakantieracer) (GPL-3.0-or-later), the matching decompilation of the game by Berobloom and the other contributors, and of the Linux port in it. Both parts of the game run from that source: the race is its C++ compiled to WebAssembly, the menu is its Delphi compiled to JavaScript. This fork adds the browser, the menu's drawing library, the English and German editions, touch, controllers, settings and desktop programs. Their own introduction is in [docs/upstream-README.md](docs/upstream-README.md). Made with AI-assisted reverse engineering.

## Controls

| action | keyboard | controller | touch |
|---|---|---|---|
| steer, throttle, brake and reverse | arrow keys | left stick or D-pad; RT and LT | steering wheel |
| turbo | Ctrl | A | turbo button |
| handbrake | Alt | B | brake button |
| horn | space | X | horn button |
| look back | hold 3 | RB | button |
| camera | 1, 2, 4 | Y | camera button |
| pause | P | Start | pause button |
| stop, back | Esc | Back; B in menus | back button |
| choose in menus | mouse, or Tab and Enter | a stick moves the pointer, A clicks; or D-pad | slide to move the pointer, tap to click |
| type a name | keys | letters on the screen | letters on the screen |
| skip a film | E or Esc | X | tap |
| port settings | cogwheel | L3 | cogwheel |
| hide the port's buttons | F9 | R3 | three fingers |

The driving keys can be changed in the game's own options.

## What was tested

See [docs/functional-parity.md](docs/functional-parity.md).

A test program played a new player's quick race in each language, went back to the menu, and found the player again after a restart. It also took all five characters through all six stages in each language, with races that end after some seconds. Each stage was driven for 40 seconds; no race was driven by hand to the finish. Browsers: Playwright's Chromium, Firefox and WebKit, installed Chrome and Firefox, Chrome on the Android emulator. The Windows packages ran under Wine, not on Windows; the Mac packages were built but not started on a Mac. **No claim of full parity.**

Different on purpose: [docs/intentional-differences.md](docs/intentional-differences.md). Hidden and unused things: [docs/hidden-content.md](docs/hidden-content.md).

## Run it yourself

You need Node.js 24. Everything else, the packed game files and the compiled programs too, is in this repository.

```bash
npm ci
```

```bash
npm run build
```

```bash
npm start
```

Then open the address it prints. The website is the folder `dist/web/`; [docs/hosting.md](docs/hosting.md) says how to put it on your own server.

Desktop packages, into `release/`:

```bash
npm run desktop:linux
```

```bash
npm run desktop:win
```

```bash
npm run desktop:mac
```

The last one needs a Mac; `node tools/kit/dist-mac.mjs` makes the Mac packages on Linux. The packages are not signed by a known company, so Windows and macOS ask before the first start.

## Change the game

`npm run engine` compiles the race and the menu ([docs/reuse.md](docs/reuse.md) says with what). `npm run data` packs the game's files again; that needs your own copy of the discs. The decompiled source in `src/` stays as it is; changes for the port are in `port/` and `source/`.

## Rights

The game and its pictures, sounds and texts belong to their owners. The decompilation and this port are under the GNU GPL 3.0 or later: [LICENSE](LICENSE), [NOTICE.md](NOTICE.md). The texts are in the website and in every download.
