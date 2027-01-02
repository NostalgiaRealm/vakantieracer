// SPDX-License-Identifier: GPL-3.0-or-later
// One race: its files, its picture and its sound. Every race is a fresh start of the program (port/web/host.cpp), as in
// the original, where VRacer.exe starts the game anew each time.
import { fetchBytes, fetchWasm } from './fetch-retry.js';
import { iniValue } from './files.js';
import { scanOf } from './input/keyboard.js';

export const STATE = { DRIVE: 0, PAUSE: 1, QUESTION: 2, OVER: 3 };

let program = null;
/** The program itself, once for all races. */
export function loadProgram(urls) {
  program ||= Promise.all([
    fetchWasm(urls.wasm),
    // Through the gate for busy servers first; import() would remember a refusal.
    fetchBytes(urls.script).then(() => import(urls.script)),
  ]).catch((e) => { program = null; throw e; });
  return program;
}

/** What a race needs, from the settings that the menu wrote. */
export function plan(files) {
  const game = files.text('game.ini');
  const stage = Number(iniValue(game, 'ETAPPE', 'etappe'));
  const { songs } = files.manifest;
  // load_music_info of gm_ini.cpp: the next one each time
  const last = Number(iniValue(files.text('raser.ini'), 'MUSIC', 'LAST') ?? -1) + 1;
  const song = songs[last >= 0 && last < songs.length ? last : 0];
  const key = (name) => Number(iniValue(game, 'INPUT', name));
  return {
    stage, song, groups: ['race', `stage ${stage}`, `wait ${stage}`, `song ${song}`],
    keys: { turbo: key('EXTRA1'), handbrake: key('EXTRA2'), horn: key('EXTRA3') },
  };
}

// A short silence, for the songs that the game loads and doesn't play.
const SILENCE = Uint8Array.of(82, 73, 70, 70, 100, 0, 0, 0, 87, 65, 86, 69, 102, 109, 116, 32, 16, 0, 0, 0, 1, 0, 1, 0, 34, 86, 0, 0, 34, 86, 0, 0, 1, 0, 8, 0, 100, 97, 116, 97, 64, 0, 0, 0, ...new Array(64).fill(128));

export class Race {
  /** Everything in race has to be loaded. seed: for the checks. */
  static async create({ canvas, files, race, urls, seed = 0 }) {
    const [module, { default: createEngine }] = await loadProgram(urls);
    const lines = [];
    const engine = await createEngine({
      canvas,
      print: (text) => { if (/error/i.test(text)) console.warn(text); },
      printErr: (text) => { lines.push(text); console.warn(text); },
      instantiateWasm: (imports, done) => { WebAssembly.instantiate(module, imports).then((instance) => done(instance, module)); return {}; },
    });
    const { FS } = engine;
    FS.mkdir('/game');
    FS.mkdir('/save');
    const { names, music } = files.manifest;
    for (const name of music) FS.writeFile(`/game/${name}`, SILENCE);
    for (const group of race.groups) {
      for (const name of names[group]) FS.writeFile(`/game/${name.replace('race:', '')}`, files.get(name), { canOwn: true });
    }
    for (const name of files.keys()) if (name.endsWith('.ini')) FS.writeFile(`/game/${name}`, files.get(name));
    // The game wants an archive; this one has a single empty file, and everything else is loose.
    const index = new Uint8Array(26);
    index[0] = 1;
    index[2] = 33;
    FS.writeFile('/game/rcs.ind', index);
    FS.writeFile('/game/rcs.img', new Uint8Array(1));
    return new Race(engine, files, race, seed, lines);
  }

  constructor(engine, files, race, seed, lines) {
    Object.assign(this, { engine, files, plan: race, seed, lines });
    this.time = 0;
    this.fresh = new Set(); // pressed since the last picture
    this.released = []; // and released
  }

  /** Loads the race: blocks for seconds. */
  start() {
    const { engine } = this;
    if (!engine._vr_start(engine.stringToNewUTF8('/game'), engine.stringToNewUTF8('/save'), this.seed)) throw new Error(this.lines.at(-1) || 'the race did not start');
    this.running = true;
  }

  get state() { return this.running ? this.engine._vr_state() : STATE.DRIVE; }

  /** One picture, seconds after the last one. False when the race is over. */
  frame(seconds) {
    if (seconds <= 0) return true; // the game takes no time for a tenth of a second
    this.time += seconds * 1000;
    this.running = Boolean(this.engine._vr_frame(this.time));
    const released = this.released.splice(0);
    this.fresh.clear();
    for (const code of released) this.key(code, false);
    return this.running;
  }

  /** code: a key as Windows numbers it. The game looks once per picture, so a key stays down for at least one. */
  key(code, down) {
    if (down) this.fresh.add(code);
    else if (this.fresh.has(code)) {
      this.released.push(code);
      return;
    }
    this.engine._vr_key(scanOf(code), down);
  }

  pulse(code) {
    this.key(code, true);
    this.key(code, false);
  }

  stick(used, steer = 0, throttle = 0, brake = 0) { this.engine._vr_stick(used, steer, throttle, brake); }

  sound(count) {
    const at = this.engine._vr_sound(Math.min(2048, count)) >> 2;
    return this.engine.HEAPF32.slice(at, at + Math.min(2048, count) * 2);
  }

  /** The settings files it wrote, for the menu. */
  finish() {
    const { FS } = this.engine;
    for (const file of FS.readdir('/save')) if (/\.ini$/i.test(file)) this.files.set(file.toLowerCase(), FS.readFile(`/save/${file}`));
    this.engine.canvas?.getContext('webgl2')?.getExtension('WEBGL_lose_context')?.loseContext();
  }
}
