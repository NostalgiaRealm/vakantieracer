// SPDX-License-Identifier: GPL-3.0-or-later
// Walks a list of menu screens in the port at the original's 800x600 and photographs each, without the page's own
// buttons. Writes the same walk in coordinates, for the original on the Windows 98 PC (docs/functional-parity.md).
//   quiet-audio node tools/checks/route.mjs <edition> <route.json> <folder> [saved.json]
// A step is [id, action...]: a button's name, "key:Code", "type:text", "at:x,y", "wait:ms", "hold:Code,ms",
// "race:3" (that mode of the page, in the race's 640x480), "finish:1" (the finish at once, 1: as winner), "menu:" (back in the menu); an id of "" takes no picture.
import { mkdirSync, readFileSync, writeFileSync } from 'node:fs';
import { join } from 'node:path';
import { chromium } from 'playwright';
import { serve } from './serve.mjs';

const [edition, file, out, saved] = process.argv.slice(2);
const route = JSON.parse(readFileSync(file));
mkdirSync(out, { recursive: true });
const { url, close } = await serve(process.env.SITE || 'dist/web');
const browser = await chromium.launch({ channel: 'chromium', args: ['--use-gl=angle', '--use-angle=gl', '--enable-gpu', '--ignore-gpu-blocklist', '--autoplay-policy=no-user-gesture-required'] });
const page = await browser.newPage({ viewport: { width: 800, height: 600 } });
let failed = 0;
page.on('pageerror', (e) => { failed++; console.log('!', e.message); });
if (saved) await page.addInitScript((s) => { for (const [k, v] of Object.entries(s)) if (!localStorage.getItem(k)) localStorage.setItem(k, v); }, JSON.parse(readFileSync(saved)));
// RESULT=1: the save is from the end of a race (career.mjs, states.json), so the menu starts as it does after one.
if (process.env.RESULT) await page.addInitScript(() => { let app; Object.defineProperty(window, 'vakantieracer', { get: () => app, set(a) { app = a; const play = a.playMenu; a.playMenu = () => play.call(a, false); } }); });
await page.goto(`${url}?test-edition=${edition}`);
await page.waitForFunction(() => window.vakantieracer?.menu);
await page.addStyleTag({ content: '#port { visibility: hidden !important; }' });
if (!process.env.RESULT) await page.keyboard.press('Escape'); // the intro
await page.waitForTimeout(600);
const walk = [];
for (const [id, ...actions] of route) {
  for (const action of actions) {
    const [, kind, value] = /^(\w+):(.*)$/.exec(action) || [null, 'button', action];
    if (kind === 'key') { await page.keyboard.press(value); walk.push(['key', { Enter: 'Return', ArrowDown: 'Down', ArrowUp: 'Up' }[value] || value]); }
    else if (kind === 'type') { await page.keyboard.type(value); walk.push(['type', value]); }
    else if (kind === 'hold') { const [key, ms] = value.split(','); await page.keyboard.down(key); await page.waitForTimeout(Number(ms)); await page.keyboard.up(key); }
    else if (kind === 'race') { await page.setViewportSize({ width: 640, height: 480 }); await page.waitForFunction((m) => vakantieracer.mode === m, Number(value), { timeout: 30000 }); }
    else if (kind === 'finish') { await page.evaluate((first) => vakantieracer.race.engine._vr_finish(first), Number(value)); await page.waitForTimeout(1600); }
    else if (kind === 'menu') { await page.waitForFunction(() => vakantieracer.mode < 2 && vakantieracer.menu, null, { timeout: 30000 }); await page.setViewportSize({ width: 800, height: 600 }); }
    else if (kind === 'wait') { await page.waitForTimeout(Number(value)); walk.push(['sleep', String(Number(value) / 1000)]); }
    else {
      const point = kind === 'at' ? value.split(',').map(Number) : await page.evaluate((n) => { const b = vakantieracer.menu?.targets().find(([k]) => k === n); return b && [Math.round(b[1] + b[3] / 2), Math.round(b[2] + b[4] / 2)]; }, value);
      if (!point) { failed++; console.log(`FAIL ${id}: no ${value}; there are`, await page.evaluate(() => vakantieracer.menu?.targets().map((x) => x[0]).join(' '))); await page.screenshot({ path: join(out, 'stuck.png') }); process.exit(1); }
      await page.mouse.click(...point, { delay: 90 });
      walk.push(['click', ...point.map(String)]);
    }
    await page.waitForTimeout(350);
  }
  if (!id) continue;
  await page.mouse.move(798, 300);
  await page.waitForTimeout(450);
  await page.screenshot({ path: join(out, `${id}.png`) });
  walk.push(['shot', id]);
  if (process.env.TELL) console.log(id, await page.evaluate(() => vakantieracer.menu?.targets().map((x) => x[0]).join(' ')));
}
writeFileSync(join(out, 'walk.json'), JSON.stringify(walk));
writeFileSync(join(out, 'save.json'), await page.evaluate((e) => localStorage.getItem(`vakantieracer:save:${e}`) || 'null', edition));
await browser.close(); close();
process.exit(failed ? 1 : 0);
