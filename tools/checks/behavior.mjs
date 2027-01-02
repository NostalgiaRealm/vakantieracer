// SPDX-License-Identifier: GPL-3.0-or-later
// Writes what the menus do in the port to evidence/port/behavior/, for the "behavior" list of docs/screens.json.
//   quiet-audio node tools/checks/behavior.mjs        after career.mjs <edition> 01234 for each edition
import { existsSync, mkdirSync, readFileSync, writeFileSync } from 'node:fs';
import { chromium } from 'playwright';
import { serve } from './serve.mjs';

const out = 'evidence/port/behavior';
mkdirSync(out, { recursive: true });
const write = (name, value) => writeFileSync(`${out}/${name}.json`, `${JSON.stringify(value, null, 1)}\n`);
const assert = (ok, text) => { if (!ok) throw new Error(text); };

/** SaveGame<n>.rcr (src/menu/DataPlayer.pas): the five characters are the last 109 bytes. */
function decode(base64) {
  const b = Buffer.from(base64, 'base64');
  const characters = Array.from({ length: 5 }, (_, i) => {
    const at = b.length - 109 + i * 21;
    return { next: b.readInt32LE(at), points: b.readInt32LE(at + 4), won: !!b[at + 8], damage: b.readInt32LE(at + 9), turbo: b.readInt32LE(at + 13), tuneUps: [...b.subarray(at + 17, at + 21)] };
  });
  return { bytes: b.toString('hex'), name: b.toString('latin1', 1, 1 + b[0]), character: b.readInt32LE(37), characters, track: b.readInt32LE(b.length - 4) };
}
const ini = (base64, key) => new RegExp(`^${key}=(.*)$`, 'im').exec(Buffer.from(base64, 'base64').toString('latin1'))?.[1].trim();

const { url, close } = await serve(process.env.SITE || 'dist/web');
const browser = await chromium.launch({ channel: 'chromium', args: ['--use-gl=angle', '--use-angle=gl', '--enable-gpu', '--ignore-gpu-blocklist', '--autoplay-policy=no-user-gesture-required'] });
const names = {}, sounds = {}, once = {}, locks = {}, every = {};

async function edition(id) {
  const context = await browser.newContext({ viewport: { width: 800, height: 600 } });
  const page = await context.newPage();
  page.on('pageerror', (e) => { throw e; });
  await page.addInitScript({ path: 'tools/checks/drive.js' });
  await page.addInitScript(() => {
    window.heard = [];
    let app;
    // every .wav the menu reads is one it is about to play (PlayWaveFromFile)
    Object.defineProperty(window, 'vakantieracer', { get: () => app, set(a) { app = a; const get = a.files.get; a.files.get = function (name) { if (name.endsWith('.wav') && !name.startsWith('asset:') && heard.at(-1) !== name) heard.push(name); return get.call(this, name); }; } });
  });
  const open = async () => {
    await page.goto(`${url}?test-edition=${id}`);
    await page.waitForFunction(() => window.vakantieracer?.menu);
    await page.keyboard.press('Escape');
    await page.waitForFunction(() => vakantieracer.menu?.targets().length > 1);
    await page.waitForTimeout(500);
  };
  last = page;
  const press = async (name, ms = 600) => {
    await page.waitForFunction((n) => vakantieracer.menu?.targets().some(([k]) => k === n), name, { timeout: 20000 });
    await page.evaluate((n) => { heard.length = 0; const [, x, y, w, h] = vakantieracer.menu.targets().find(([k]) => k === n); for (const kind of ['move', 'down', 'up']) vakantieracer.menu?.mouse(kind, Math.round(x + w / 2), Math.round(y + h / 2)); }, name);
    await page.waitForTimeout(ms);
    return page.evaluate(() => [...heard]);
  };
  const state = async () => { await page.evaluate(() => vakantieracer.store()); const v = JSON.parse(await page.evaluate((e) => localStorage.getItem(`vakantieracer:save:${e}`) || '{}', id)); return v['savegame0.rcr'] ? decode(v['savegame0.rcr']) : null; };
  const has = (name) => page.evaluate((n) => !!vakantieracer.menu?.targets().some(([k]) => k === n), name);
  const race = async (first) => {
    await page.waitForFunction(() => vakantieracer.mode === 4, null, { timeout: 30000 });
    if (first && id === 'de') write('new-save', { de: decode(JSON.parse(await page.evaluate(() => localStorage.getItem('vakantieracer:save:de')))['savegame0.rcr']).bytes });
    if (first) await page.evaluate(() => drive(12, 120));
    await page.evaluate((f) => vakantieracer.race.engine._vr_finish(f), first);
    await page.waitForTimeout(1600);
    await page.evaluate(() => { heard.length = 0; });
    await page.keyboard.press('Enter');
    await page.waitForFunction(() => vakantieracer.mode < 2 && vakantieracer.menu, null, { timeout: 30000 });
    await page.waitForTimeout(900);
    return page.evaluate(() => [...heard]);
  };
  const drive = async () => { await press('btnOk'); if (await has('chkShowStartInfo') || await page.evaluate(() => vakantieracer.menu)) await press('btnOk').catch(() => {}); };

  await open();
  const asked = { asks: await has('txtPlayerName') };
  await page.keyboard.press('Enter');
  await page.keyboard.type('   ');
  await page.keyboard.press('Enter');
  await page.waitForTimeout(400);
  asked.emptyAccepted = !(await has('txtPlayerName'));
  await page.keyboard.press('Control+a');
  await page.keyboard.type('Test');
  await page.keyboard.press('Enter');
  await page.waitForTimeout(700);
  asked.name = (await state()).name;
  names[id] = asked;

  const file = { en: 'en', nl: 'nl', de: 'de' }[id];
  const list = {}; const lines = new Set(readNames(file));
  // "x0 or x1 or x2": one of the lines that are on the disc, drawn by chance
  const one = (heard, base, count) => { const all = Array.from({ length: count }, (_, i) => `${base}${i}`).filter((n) => lines.has(`${n}.wav`)); const got = heard.map((n) => n.slice(0, -4)).filter((n) => n !== 'menumsc'); return got.length === 1 && all.includes(got[0]) ? all.join(' or ') : `heard ${got.join()}`; };
  const plain = (heard) => heard.map((n) => n.slice(0, -4)).filter((n) => n !== 'menumsc').join();
  await press('btnVacRace');
  list.character = plain(await press('btnEasy', 2500)); // these two speak after a moment
  const chosen = await press('btnOk', 2500); // the line of the character, then that of the stage
  list.chosen = one(chosen.slice(0, 1), 'rac4s', 3);
  list.track = plain(chosen.slice(1));
  list.garage = plain(await press('btnOk'));
  const begin = (await state()).characters[4];
  const garage = { points: begin.points, turbo: begin.turbo, tuneUps: begin.tuneUps };
  await press('btnTUTires');
  await press('btnBuyTuneUp');
  garage.refused = !(await has('btnBuyTuneUp')); // the message that there is not enough money
  garage.afterBuying = (await state()).characters[4];
  await page.keyboard.press('Enter');
  await page.waitForTimeout(300);
  locks[id] = garage;
  await drive();
  list.result = plain(await race(1));
  await page.keyboard.press('Enter'); // the name for the lap record
  await page.waitForTimeout(500);
  await page.evaluate(() => { heard.length = 0; });
  await page.keyboard.press('Enter');
  await page.waitForFunction(() => vakantieracer.menu?.targets().some(([k]) => k === 'btnStartWheel'), null, { timeout: 10000 });
  await page.waitForTimeout(500);
  list.wheel = plain(await page.evaluate(() => [...heard]));
  const before = (await state()).characters[4];
  list.start = plain(await press('btnStartWheel'));
  list.stop = plain(await press('btnStopWheel'));
  await page.evaluate(() => { heard.length = 0; });
  await page.waitForFunction(() => vakantieracer.menu.targets().some(([k]) => k === 'btnOk'), null, { timeout: 30000 });
  await page.waitForTimeout(700);
  const prize = plain(await page.evaluate(() => [...heard]));
  list.prize = /^rac4(win|los)[0-3]$/.test(prize) ? 'rac4win or rac4los' : `heard ${prize}`;
  const after = (await state()).characters[4];
  list.next = plain(await press('btnOk'));
  const later = (await state()).characters[4];
  await open(); // closed and started again
  await press('btnVacRace');
  const again = (await state()).characters[4];
  once[id] = { stageAfterWin: before.next, prizeKeptOnNextScreen: JSON.stringify(after) === JSON.stringify(later), sameAfterRestart: JSON.stringify(again) === JSON.stringify(after), wheelAfterRestart: await has('btnStartWheel') };
  // the same stage lost
  await press('btnEasy'); await press('btnOk'); await press('btnOk'); await drive();
  list.lostResult = plain(await race(0));
  for (let i = 0; i < 3 && !list.lost; i++) { // past the lap record, if it is one
    await page.evaluate(() => { heard.length = 0; });
    await page.keyboard.press('Enter');
    await page.waitForTimeout(900);
    list.lost = plain(await page.evaluate(() => [...heard]));
  }
  sounds[id] = list;
  await context.close();

  const career = `build/checks/career-${id}`;
  if (existsSync(`${career}/states.json`)) {
    const states = JSON.parse(readFileSync(`${career}/states.json`)).map((s) => decode(JSON.parse(s)['savegame0.rcr']));
    const end = decode(JSON.parse(JSON.parse(readFileSync(`${career}/saved.json`))[`vakantieracer:save:${id}`])['savegame0.rcr']);
    // a race starts with what was won before it; what it gives is in the next
    every[id] = { stages: states.map((s) => [s.character, s.characters[s.character].next]), charactersWon: [...states.slice(1), end].map((s) => s.characters.filter((c) => c.won).length), ferrari: end.characters.every((c) => c.won) };
  }
}
function readNames(id) { return Object.keys(JSON.parse(readFileSync(`build/data/${id}.json`)).files); }

let last;
const failed = (await Promise.allSettled((process.argv[2] || 'nl,en,de').split(',').map(edition))).filter((r) => r.status === 'rejected');
if (failed.length) { await last.screenshot({ path: 'work/dev/s.png' }); console.log(await last.evaluate(() => [vakantieracer.mode, vakantieracer.menu?.targets().map((x) => x[0]).join(' ')])); }
for (const f of failed) console.log('FAIL', f.reason.stack.split('\n').slice(0, 3).join(' '));
write('player-name', names); write('sounds', sounds); write('given-once', once); write('shop-and-locks', locks);
if (Object.keys(every).length) write('every-win', every);
await browser.close(); close();
console.log(JSON.stringify({ names, sounds, once, locks, every }, null, 1).slice(0, 7000));
process.exit(failed.length ? 1 : 0);
