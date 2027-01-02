// SPDX-License-Identifier: GPL-3.0-or-later
// Keys by the numbers of Windows, which the browser gives as keyCode and the game's settings use, to those of SDL,
// which the race knows.
const SCAN = { 8: 42, 9: 43, 13: 40, 16: 225, 17: 224, 18: 226, 20: 57, 27: 41, 32: 44, 33: 75, 34: 78, 35: 77, 36: 74, 37: 80, 38: 82, 39: 79, 40: 81, 45: 73, 46: 76, 48: 39,
  106: 85, 107: 87, 109: 86, 110: 99, 111: 84, 96: 98, 186: 51, 59: 51, 187: 46, 61: 46, 188: 54, 189: 45, 173: 45, 190: 55, 191: 56, 192: 53, 219: 47, 220: 49, 221: 48, 222: 52 };
for (let i = 0; i < 26; i++) SCAN[65 + i] = 4 + i;
for (let i = 1; i <= 9; i++) {
  SCAN[48 + i] = 29 + i;
  SCAN[96 + i] = 88 + i;
}
for (let i = 0; i < 12; i++) SCAN[112 + i] = 58 + i;

export const scanOf = (keyCode) => SCAN[keyCode] || 0;
export const KEY = { BACKSPACE: 8, TAB: 9, ENTER: 13, ESCAPE: 27, LEFT: 37, UP: 38, RIGHT: 39, DOWN: 40 };

/** The number of a letter in the character set of the game (Windows-1252), 0 when it has none. */
export function letterCode(text) {
  const code = [...text].length === 1 ? text.codePointAt(0) : 0;
  return (code >= 32 && code < 127) || (code >= 160 && code < 256) ? code : 0;
}
