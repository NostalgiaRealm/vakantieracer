// SPDX-License-Identifier: GPL-3.0-or-later
// Sound on a slow line: a new player watches the films, waits in the menu and drives, with an empty cache. Counts what
// the speakers missed while the game had sound to give, and how long the films stood still.
//   quiet-audio node tools/checks/slow.mjs [4g|3g] [chromium|firefox|webkit]
import { readFileSync } from 'node:fs';
import * as playwright from 'playwright';
import { serve } from '../kit/serve.mjs';
import game from '../game.mjs';

const [line = '4g', engine = 'chromium'] = process.argv.slice(2);
const { url, close, counts } = await serve(process.env.SITE || 'dist/web', line === '3g' ? { delay: 200, rate: 3e6 / 8 } : { delay: 70, rate: 12e6 / 8 });
const browser = await playwright[engine].launch(engine === 'chromium' ? { channel: 'chromium', args: ['--use-gl=angle', '--use-angle=gl', '--enable-gpu', '--ignore-gpu-blocklist'] } : engine === 'firefox' ? { firefoxUserPrefs: { 'media.autoplay.default': 0, 'webgl.force-enabled': true } } : {});
const page = await browser.newPage({ viewport: { width: 1000, height: 750 }, locale: 'nl-NL' });
const errors = []; page.on('pageerror', (e) => errors.push(e.message));
const original = readFileSync('source/engine/speaker.js', 'utf8');
const speaker = original.replace('if (!block) {', '$& this.hole = (this.hole || 0) + 1;').replace('this.port.postMessage(this.ready);', '$& if (this.hole) { this.port.postMessage({ hole: this.hole }); this.hole = 0; }');
if (speaker.length < original.length + 100) throw new Error('speaker.js changed');
await page.addInitScript((speaker) => {
  window.slow = { mixed: 0, lost: 0, late: 0, film: 0, stops: 0, starts: [], where: [] }; let app, waits = 0;
  const add = AudioWorklet.prototype.addModule;
  AudioWorklet.prototype.addModule = function () { return add.call(this, URL.createObjectURL(new Blob([speaker], { type: 'text/javascript' }))); };
  // a message about a hole is not for the page's own handler
  const set = Object.getOwnPropertyDescriptor(MessagePort.prototype, 'onmessage').set;
  Object.defineProperty(MessagePort.prototype, 'onmessage', { configurable: true, set(f) { set.call(this, (e) => {
    if (!e.data?.hole) { if (window.vakantieracer?.audio?.rate()) { slow.since ||= performance.now(); slow.mixed++; } f.call(this, e); return; }
    const audio = window.vakantieracer?.audio, sounds = !!audio?.rate() && !audio.paused;
    if (!sounds) { slow.since = 0; return; }
    slow.since ||= performance.now();
    if (performance.now() - slow.since < 300) return; // from the loading screen, before there was anything to hear
    const ms = e.data.hole / audio.context.sampleRate * 1000;
    const now = performance.now(), last = slow.where.at(-1);
    slow.lost += ms;
    if (last && now - last.at < 250) { last.ms += ms; last.at = now; } else { slow.late++; slow.where.push({ mode: window.vakantieracer.mode, state: window.vakantieracer.race?.state, began: Math.round(now), at: now, ms }); }
  }); } });
  // the films are not in the document: watch each one from its first play
  const play = HTMLMediaElement.prototype.play, seen = new WeakSet();
  HTMLMediaElement.prototype.play = function () {
    if (!seen.has(this)) {
      seen.add(this); const asked = performance.now(); let first = true;
      this.addEventListener('waiting', () => { if (!first && !this.ended) waits = performance.now(); });
      this.addEventListener('playing', () => { if (first) { first = false; slow.starts.push(Math.round(performance.now() - asked)); } else if (waits) { slow.film += performance.now() - waits; slow.stops++; waits = 0; } });
    }
    return play.call(this);
  };
}, speaker);
const t0 = Date.now(), say = (...a) => console.log(((Date.now() - t0) / 1000).toFixed(1), ...a);
const until = (f, a, ms = 300000) => page.waitForFunction(f, a, { timeout: ms, polling: 100 });
const mode = (m) => until((l) => l.includes(window.vakantieracer?.mode), m);
const click = async (name) => { const at = await (await until((n) => { const b = vakantieracer.menu?.targets().find(([k]) => k === n), r = vakantieracer.menuBox; return b && [r.left + (b[1] + b[3] / 2) * r.width / 800, r.top + (b[2] + b[4] / 2) * r.height / 600]; }, name)).jsonValue(); await page.mouse.click(...at); await page.waitForTimeout(400); };
await page.goto(url); await until(game.ready); say('the language screen');
await page.click('#chooser button[data-edition=nl]'); await until(() => window.vakantieracer?.menu); say('the film is asked for'); await until(() => slow.starts.length); say('the film plays');
if (process.env.SKIP) { await page.waitForTimeout(3000); await page.keyboard.press('e'); }
await mode([1]); say('after the films'); await page.keyboard.type('Ada'); await page.keyboard.press('Enter'); await mode([0]);
await page.waitForTimeout(12000); say('the menu', JSON.stringify(await page.evaluate(() => ({ ...slow, where: undefined }))));
await click('btnQuickRace');
for (let i = 0; i < 12 && await page.evaluate(() => vakantieracer.mode) === 0; i++) { const n = await page.evaluate(() => vakantieracer.menu?.targets().map(([k]) => k) || []); const next = ['btnEasy', 'btnOk'].find((k) => n.includes(k)); if (next) await click(next); else await page.waitForTimeout(300); }
await mode([4]); say('the race'); await page.keyboard.down('ArrowUp');
for (let i = 0; i < 10; i++) { await page.waitForTimeout(3000); await page.keyboard.press(i % 2 ? 'ArrowLeft' : 'ArrowRight', { delay: 120 }); await page.keyboard.press('Space', { delay: 200 }); }
if (process.env.FAULT) { await page.evaluate(() => { const end = performance.now() + 700; while (performance.now() < end); }); await page.waitForTimeout(500); } // this check must find it
await page.keyboard.up('ArrowUp'); await page.keyboard.press('Escape', { delay: 150 }); await mode([6]); await page.keyboard.press('j', { delay: 150 }); await mode([0]); say('back in the menu'); await page.waitForTimeout(6000);
const s = await page.evaluate(() => ({ ...slow }));
await browser.close(); close();
console.log(`${engine} ${line}: ${s.lost.toFixed(0)} ms of sound lost in ${s.late} holes of ${(s.mixed * 128 / 48000).toFixed(0)} s, films stood still ${s.film.toFixed(0)} ms in ${s.stops} stops, started after ${s.starts} ms; ${counts.all} requests, ${(counts.bytes / 1e6).toFixed(1)} MB`, s.where.map((w) => `\n  mode ${w.mode} state ${w.state} at ${w.began}: ${w.ms.toFixed(0)} ms`).join(''), errors.join());
process.exit(s.mixed > 5000 && s.lost < 200 && s.late < 3 && s.film < 500 && !errors.length ? 0 : 1);
