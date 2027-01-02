// SPDX-License-Identifier: GPL-3.0-or-later
// The files the game writes, kept in the browser (or in the desktop app's own profile). null: removed.
const key = (edition) => `vakantieracer:save:${edition}`;

const toLatin = (bytes) => {
  let text = '';
  for (let i = 0; i < bytes.length; i += 0x8000) text += String.fromCharCode(...bytes.subarray(i, i + 0x8000));
  return text;
};
const toText = (bytes) => btoa(toLatin(bytes));
const toBytes = (text) => Uint8Array.from(atob(text), (c) => c.charCodeAt(0));

export function loadSaves(edition) {
  try {
    const files = JSON.parse(localStorage.getItem(key(edition)) || '{}');
    return Object.fromEntries(Object.entries(files).map(([name, text]) => [name, text === null ? null : toBytes(text)]));
  } catch {
    return {};
  }
}

/** False when the browser doesn't keep it. */
export function storeSaves(edition, files) {
  try {
    localStorage.setItem(key(edition), JSON.stringify(Object.fromEntries(Object.entries(files).map(([name, bytes]) => [name, bytes && toText(bytes)]))));
    return true;
  } catch {
    return false;
  }
}
