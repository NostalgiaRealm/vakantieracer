// SPDX-License-Identifier: GPL-3.0-or-later
// The files of the game: the packs of tools/build-assets.mjs, loaded when something needs them, and what the game
// wrote over them. Also the Map of files for the menu (port/web/menu.js).
import { fetchBytes } from './fetch-retry.js';
import { decode } from './engine/codec.js';

async function unzip(bytes, length) {
  const stream = new Blob([bytes]).stream().pipeThrough(new DecompressionStream('gzip'));
  const out = new Uint8Array(length);
  let at = 0;
  for (const reader = stream.getReader(); ;) {
    const { done, value } = await reader.read();
    if (done) break;
    if (at + value.length > length) throw new Error('a pack is too long');
    out.set(value, at);
    at += value.length;
  }
  if (at !== length) throw new Error(`a pack has ${at} bytes instead of ${length}`);
  return out;
}

export class Files {
  /** base: the address of the folder of the packs. saved: what the game wrote before, by name; null: removed. */
  constructor(manifest, base, saved = {}) {
    this.manifest = manifest;
    this.base = base;
    this.packs = new Map(); // by number: the data, or a promise of it
    this.written = new Map(Object.entries(saved));
    this.later = new Map(); // sounds that were asked for before they were here
  }

  load(index) {
    let pack = this.packs.get(index);
    if (!pack) {
      const { file, size, bytes } = this.manifest.packs[index];
      pack = fetchBytes(this.base + file, undefined, { size })
        .then((data) => unzip(data, bytes))
        .then((data) => { if (this.packs.get(index) === pack) this.packs.set(index, data); return data; })
        .catch((e) => { this.packs.delete(index); throw e; });
      this.packs.set(index, pack);
    }
    return pack;
  }

  /** Everything of these groups, such as 'menu', 'race' and 'stage 3'. */
  async group(names, progress) {
    const wanted = [...new Set(names.flatMap((name) => this.manifest.groups[name] || []))].filter((i) => !(this.packs.get(i) instanceof Uint8Array));
    const total = wanted.reduce((n, i) => n + this.manifest.packs[i].size, 0);
    let done = 0;
    await Promise.all(wanted.map(async (i) => {
      await this.load(i);
      done += this.manifest.packs[i].size;
      progress?.(done, total);
    }));
  }

  /** Lets go of what only these groups have. The browser's cache keeps it. */
  drop(names, keep) {
    const kept = new Set(keep.flatMap((name) => this.manifest.groups[name] || []));
    for (const i of names.flatMap((name) => this.manifest.groups[name] || [])) if (!kept.has(i) && this.packs.get(i) instanceof Uint8Array) this.packs.delete(i);
  }

  // What the menu sees.
  has(name) {
    return this.written.has(name) ? this.written.get(name) !== null : name in this.manifest.files || name in this.manifest.films || name === 'vracer.hlp';
  }

  /** The bytes, or for a sound that isn't here yet a { later } that gives them. */
  get(name) {
    if (this.written.has(name)) return this.written.get(name) ?? undefined;
    const place = this.manifest.files[name];
    if (!place) return undefined;
    const pack = this.packs.get(place[0]);
    if (pack instanceof Uint8Array) return this.later.get(name) || decode(pack.subarray(place[1], place[1] + place[2]), place[3]);
    if (!name.endsWith('.wav')) throw new Error(`${name} isn't loaded`);
    if (!this.later.has(name)) this.later.set(name, { later: async () => { const data = await this.load(place[0]); return decode(data.subarray(place[1], place[1] + place[2]), place[3]); } });
    return this.later.get(name);
  }

  set(name, bytes) { this.written.set(name, bytes); }

  delete(name) { this.written.set(name, null); }

  keys() {
    return [...new Set([...Object.keys(this.manifest.files), ...this.written.keys()])].filter((name) => this.has(name));
  }

  text(name) {
    return new TextDecoder('windows-1252').decode(this.get(name));
  }

  json(name) {
    return JSON.parse(new TextDecoder().decode(this.get(name)));
  }
}

/** A value of an .ini file of the game. */
export function iniValue(text, section, key) {
  const part = text.split(new RegExp(`^\\s*\\[${section}\\]`, 'im'))[1]?.split(/^\s*\[/m)[0] || '';
  return new RegExp(`^\\s*${key}\\s*=\\s*([^;\\r\\n]*?)\\s*(?:;.*)?$`, 'im').exec(part)?.[1];
}
