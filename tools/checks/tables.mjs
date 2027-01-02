// SPDX-License-Identifier: GPL-3.0-or-later
// Every stage of every edition, every car and both finishes, with the program that stops at each access outside a table:
//   MEMORY_CHECK=ON bash tools/build-engine.sh && quiet-audio node tools/checks/tables.mjs
import { readFileSync, writeFileSync } from 'node:fs';
import { chromium } from 'playwright';
import { serve } from './serve.mjs';

const { url, close } = await serve('dist/web');
const browser = await chromium.launch({ channel: 'chromium', args: ['--use-gl=angle', '--use-angle=gl', '--enable-gpu', '--ignore-gpu-blocklist', '--autoplay-policy=no-user-gesture-required'] });
// it goes on after a report, so that one run finds every place
const body = { js: readFileSync('build/engine-check/vakantieracer.js', 'utf8').replace(/var Module *= *moduleArg;/, '$&Module.ASAN_OPTIONS="halt_on_error=0:malloc_context_size=0:detect_stack_use_after_return=0";'), wasm: readFileSync('build/engine-check/vakantieracer.wasm') };
const cases = [];
for (const edition of ['nl', 'en', 'de']) for (let stage = 0; stage < 6; stage++) for (const car of edition === 'nl' ? [0, 1, 2, 3, 4, 5] : [(stage + 1) % 6]) cases.push({ edition, stage, car });
// the fault this check must find: the number of a stage that is not there
if (process.env.ONE) cases.splice(1); // a quick look
if (process.env.FAULT) cases.splice(0, cases.length, { edition: 'nl', stage: 0, car: 400 });
let failed = 0;
const places = new Map(); // each report by the functions that it names
async function worker() {
  for (let c; (c = cases.shift());) {
    const page = await browser.newPage({ viewport: { width: 640, height: 480 } });
    const said = [];
    page.on('pageerror', (e) => said.push(e.message));
    page.on('console', (m) => { if (/Sanitizer|#\d|^(READ|WRITE)|is located|Memory access/.test(m.text())) said.push(m.text()); });
    await page.route(/\/engine\/vakantieracer[^/]*\.(js|wasm)$/, (route) => { const wasm = route.request().url().endsWith('wasm'); return route.fulfill({ body: body[wasm ? 'wasm' : 'js'], contentType: wasm ? 'application/wasm' : 'text/javascript' }); });
    await page.addInitScript({ path: 'tools/checks/drive.js' });
    await page.addInitScript((v) => {
      sessionStorage.setItem('vakantieracer:developer', JSON.stringify({ edition: v.edition, stage: v.stage }));
      let app;
      Object.defineProperty(window, 'vakantieracer', { get: () => app, set(a) { app = a; const before = a.prepareDeveloper; a.prepareDeveloper = function () { before.call(this); this.files.set('game.ini', Uint8Array.from(this.files.text('game.ini').replace(/^(\s*CAR\s*=).*$/im, `$1${v.car}`), (x) => x.charCodeAt(0) & 255)); }; } });
    }, c);
    try {
      await page.goto(url);
      await page.waitForFunction(() => window.vakantieracer?.mode === 4, null, { timeout: 90000 });
      const t = await page.evaluate(async () => {
        const { race } = vakantieracer; const { t } = await drive(40, 60);
        race.engine._vr_finish(1);
        for (let i = 0; i < 120 && race.running; i++) race.frame(1 / 60);
        return t;
      });
      console.log(`ok ${c.edition} stage ${c.stage} car ${c.car}: ${t.toFixed(0)} s driven`);
    } catch (e) { failed++; console.log(`FAIL ${JSON.stringify(c)}: ${[...said, e.message].join('\n').slice(0, 1800)}`); }
    for (const report of said.join('\n').split(/(?===\d+==ERROR)/).filter((r) => r.includes('==ERROR'))) {
      const at = [...report.matchAll(/#[0-3] \S+ in (.*?)\+0x/g)].slice(0, 3).map((m) => m[1]).join(' < ');
      if (!places.has(at)) places.set(at, [0, report]);
      places.get(at)[0]++;
    }
    await page.close();
  }
}
await Promise.all(Array.from({ length: 4 }, worker));
await browser.close(); close();
writeFileSync('build/checks/tables-reports.txt', [...places.values()].map(([, r]) => r).join('\n\n'));
for (const [at, [n, report]] of places) console.log(`${n} times, ${/^(READ|WRITE)[^\n]*?size \d+/m.exec(report)?.[0] || '?'}: ${at}`);
console.log(failed ? `${failed} failed` : `${places.size} places read or write outside a table: docs/table-limits.md says which are known`);
process.exit(failed ? 1 : 0);
