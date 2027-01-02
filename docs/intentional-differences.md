# What the port does differently on purpose

Differences in single screens: `difference` in [screens.json](screens.json). Faults that were corrected: [functional-parity.md](functional-parity.md#faults-of-the-original-that-were-corrected).

## Picture

- Races fill the window, upright too; the menu and the films keep their 4:3 in the middle. The original had fixed sizes from 320×200.
- The original starts without a 3D card; the port starts with 3D on, and the choice is still in its options.
- 24-bit depth, 16× anisotropic filtering where the device has it, any render scale from 0.25× to 5×, MSAA.
- As many pictures a second as the screen shows. The driving follows the clock.
- The instruments go to the edges of the window.

## Controls

- Touch and controllers work everywhere; the original has neither in its menu.
- E, a tap or X skips a film. F9 or three fingers hide everything that the port adds.
- No vibration: the original has no force feedback.

## Names and saves

- A new player types a name. The original had *Speler*, *Player* or *Spieler* ready. A name of only spaces is refused.
- Saves are in the browser, or in the program's own folder, a set for each language, in the original's file format. They are written after every change; the original writes at the end of its menu.

## Sound

- The menu draws a line of speech by number. For three Dutch and English lines the file is not on the disc, and the original then says nothing; the port draws again.

## Choosing and leaving

- The first screen asks for the language, at every start.
- Leaving the game goes back to that screen on the web and closes the window in the desktop program.
- The game pauses when the window loses the focus.
- The German help window of the lap records has a Help button, as the two newer editions have.

## Left out

- The installer, the check for the disc and the choice of a DirectX driver.
- Files that belong to older games and that nothing asks for (782 in the Dutch edition; `left` in `build/data/nl.json` after `npm run data`).
