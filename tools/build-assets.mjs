#!/usr/bin/env node
// SPDX-License-Identifier: GPL-3.0-or-later
// Puts the files of the game in packs for the page: build/data/<edition>.json says where each file is, and
// build/data/packs/ has them, once for all editions. From work/files (the discs), build/menu/forms, build/help and
// build/films.
//   node tools/build-assets.mjs       FFMPEG: another ffmpeg, for the menu sounds that are ADPCM
import { createHash } from 'node:crypto';
import { execFileSync } from 'node:child_process';
import { copyFileSync, existsSync, mkdirSync, readdirSync, readFileSync, rmSync, statSync, writeFileSync } from 'node:fs';
import { join } from 'node:path';
import { promisify } from 'node:util';
import { gzip } from 'node:zlib';
import { encodeSound } from '../source/engine/codec.js';

const root = join(import.meta.dirname, '..');
const out = join(root, 'build/data');
const editions = JSON.parse(readFileSync(join(root, 'tools/editions.json')));
const LARGEST = 3 * 1024 * 1024; // of a pack, before gzip
const hash = (data) => createHash('sha256').update(data).digest('hex').slice(0, 16);

// Who needs a file of the race. Music and the picture of the wait screen apart: each race plays one song.
const stages = new Map();
for (const [group, names] of Object.entries(JSON.parse(readFileSync(join(root, 'tools/stage-files.json'))))) {
  if (group !== 'about') for (const name of names) stages.set(name, group);
}
const text = (path) => readFileSync(path, 'latin1');

/** sound.ini: all files with music, and by number those that raser.ini has a race play in turn. */
function songsOf(folder) {
  const files = new Map([...text(join(folder, 'sound.ini')).matchAll(/^\d+=([^,]+),([^,]+),.*MUSIC\s*$/gm)].map(([, name, file]) => [name.toUpperCase(), file.toLowerCase()]));
  const list = text(join(folder, 'raser.ini')).split(/^\[MUSIC\]/m)[1].split(/^\[/m)[0];
  return { all: [...files.values()], played: [...list.matchAll(/^\d+=(\S+)/gm)].map(([, name]) => files.get(name.toUpperCase())) };
}

/** A sound as plain PCM: the menu has two in MS-ADPCM, and its wheel another. */
function plainSound(data, path) {
  if (data.length < 44 || data.toString('latin1', 8, 12) !== 'WAVE' || data.readUInt16LE(20) === 1) return data;
  const folder = join(root, 'build/sounds');
  const file = join(folder, `${hash(data)}.wav`);
  if (!existsSync(file)) {
    mkdirSync(folder, { recursive: true });
    const [program, ...args] = (process.env.FFMPEG || 'ffmpeg').split(' ');
    execFileSync(program, [...args, '-nostdin', '-v', 'error', '-i', path, '-map_metadata', '-1', '-fflags', '+bitexact', '-c:a', 'pcm_s16le', file]);
  }
  return readFileSync(file);
}

function encode(name, data) {
  if (name.endsWith('.wav') && data.length > 44 && data.readUInt16LE(34) === 16 && data.toString('latin1', 36, 40) === 'data') {
    const channels = data.readUInt16LE(22);
    return { data: Buffer.from(encodeSound(data, 44, channels)), coding: [44, channels] };
  }
  return { data };
}

mkdirSync(join(out, 'packs'), { recursive: true });
mkdirSync(join(out, 'films'), { recursive: true });
const blobs = new Map();
const plans = [];
const filmFiles = new Map();
const film = (name) => {
  if (!filmFiles.has(name)) {
    const data = readFileSync(join(root, 'build/films', `${name}.webm`));
    const file = `films/${name}-${hash(data).slice(0, 12)}.webm`;
    writeFileSync(join(out, file), data);
    filmFiles.set(name, [file, data.length]);
  }
  return filmFiles.get(name);
};
let given = 0;
for (const [id, edition] of Object.entries(editions)) {
  const race = join(root, 'work/files', id, 'race');
  const menu = join(root, 'work/files', id, 'menu');
  const forms = join(root, 'build/menu/forms', id);
  const songs = songsOf(race);
  const plan = { id, files: {}, films: { 'intro1.mpg': film(edition.intro) }, groups: new Map(), songs: songs.played, music: songs.all, left: [] };
  const add = (name, data, group) => {
    given += data.length;
    const key = `${hash(data)}-${data.length}`;
    if (plan.files[name] && plan.files[name] !== key) throw new Error(`${id}: two files ${name}`);
    if (!blobs.has(key)) blobs.set(key, { ...encode(name, data), users: new Set() });
    blobs.get(key).users.add(`${id} ${group}`);
    if (!plan.groups.has(group)) plan.groups.set(group, new Set());
    plan.groups.get(group).add(key);
    plan.files[name] = key;
  };
  for (const file of readdirSync(menu).sort()) {
    const name = file.toLowerCase();
    if (name.endsWith('.avi')) plan.films[name] = film(name.slice(0, -4));
    // The menu starts without its speech and music, which come while it runs (source/files.js).
    else add(name, plainSound(readFileSync(join(menu, file)), join(menu, file)), name.endsWith('.wav') ? 'voices' : 'menu');
  }
  for (const file of readdirSync(forms).sort()) add(file === 'forms.json' ? file : `asset:${file}`, plainSound(readFileSync(join(forms, file)), join(forms, file)), 'menu');
  add('help.json', readFileSync(join(root, 'build/help', `${id}.json`)), 'help');
  const names = readdirSync(race).sort();
  const mentioned = new Set(names.filter((n) => n.endsWith('.ini')).flatMap((n) => text(join(race, n)).toLowerCase().match(/[a-z0-9_&.-]+/g)));
  for (const file of names) {
    const name = file.toLowerCase();
    const song = songs.played.includes(name) ? `song ${name}` : null;
    if (!song && songs.all.includes(name)) {
      plan.left.push(name); // the race opens it and never plays it: source/race.js gives it silence
      continue;
    }
    const wait = /^e0([0-5])_w_hi\.tga$/.exec(name);
    // A sound that no race opened yet can still be one the game asks for; the rest is from older games.
    const group = song || (wait && `wait ${wait[1]}`) || (name.endsWith('.ini') ? 'menu' : stages.get(name)) || (mentioned.has(name) && /\.(wav|d3d|tga)$/.test(name) ? 'race' : null);
    if (!group) plan.left.push(name);
    // Menu and race each have a rac3p0.wav of their own, and the German race folder an unused piece of a menu.ini.
    else if (!(name in plan.files)) add(name, readFileSync(join(race, file)), group);
    else if (!name.endsWith('.ini')) add(`race:${name}`, readFileSync(join(race, file)), group);
  }
  plans.push(plan);
}

// Blobs that the same screens of the same editions use go together.
const kinds = new Map();
for (const [key, blob] of blobs) {
  const kind = [...blob.users].sort().join('|');
  if (!kinds.has(kind)) kinds.set(kind, []);
  kinds.get(kind).push(key);
}
const packs = [];
for (const keys of kinds.values()) {
  let pack = null;
  for (const key of keys) {
    const blob = blobs.get(key);
    if (!pack || pack.length + blob.data.length > LARGEST) packs.push(pack = { keys: [], length: 0 });
    Object.assign(blob, { pack, offset: pack.length });
    pack.keys.push(key);
    pack.length += blob.data.length;
  }
}
const names = new Set([...filmFiles.values()].map(([file]) => file));
await Promise.all(packs.map(async (pack) => {
  const data = Buffer.concat(pack.keys.map((key) => blobs.get(key).data));
  pack.file = `packs/${hash(data)}.gz`;
  names.add(pack.file);
  const path = join(out, pack.file);
  if (!existsSync(path)) writeFileSync(path, await promisify(gzip)(data, { level: 9 })); // the name says what is in it
  pack.size = statSync(path).size;
}));
for (const folder of ['packs', 'films']) for (const name of readdirSync(join(out, folder))) if (!names.has(`${folder}/${name}`)) rmSync(join(out, folder, name));

for (const plan of plans) {
  const mine = [...new Set(Object.values(plan.files).map((key) => blobs.get(key).pack))];
  const place = (key) => {
    const { pack, offset, data, coding } = blobs.get(key);
    return [mine.indexOf(pack), offset, data.length, ...(coding ? [coding] : [])];
  };
  const manifest = {
    packs: mine.map(({ file, size, length }) => ({ file, size, bytes: length })),
    groups: Object.fromEntries([...plan.groups].map(([group, keys]) => [group, [...new Set([...keys].map((key) => mine.indexOf(blobs.get(key).pack)))].sort((a, b) => a - b)])),
    names: Object.fromEntries([...plan.groups.keys()].filter((g) => /^(race|stage|wait|song)/.test(g)).map((group) => [group, Object.keys(plan.files).filter((n) => plan.groups.get(group).has(plan.files[n]))])),
    songs: plan.songs,
    music: plan.music,
    films: plan.films,
    left: plan.left,
    files: Object.fromEntries(Object.entries(plan.files).map(([name, key]) => [name, place(key)])),
  };
  writeFileSync(join(out, `${plan.id}.json`), JSON.stringify(manifest));
  console.log(`${plan.id}: ${mine.length} packs, ${mine.reduce((n, p) => n + p.size, 0)} bytes, ${plan.left.length} files left out`);
  for (const [group, list] of Object.entries(manifest.groups).sort()) console.log(`  ${String(list.reduce((n, i) => n + manifest.packs[i].size, 0)).padStart(10)}  ${String(list.length).padStart(3)}  ${group}`);
}
console.log(`together: ${given} bytes of files, ${packs.reduce((n, p) => n + p.length, 0)} once shared, ${packs.reduce((n, p) => n + p.size, 0)} packed in ${packs.length}; films ${[...filmFiles.values()].reduce((n, f) => n + f[1], 0)}`);
