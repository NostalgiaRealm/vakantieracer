// SPDX-License-Identifier: GPL-3.0-or-later
// Wins the holiday race: every stage in order, with one or all of the five characters, through the game's own results,
// prize wheel and ceremonies. Each race is really started and ends after some seconds (vr_finish). Writes a picture of
// every new screen and the list of them.
//   quiet-audio node tools/checks/career.mjs <edition> [characters, such as 01234] [folder for the pictures]
import { mkdirSync, writeFileSync } from 'node:fs';
import { join } from 'node:path';
import { chromium } from 'playwright';
import { serve } from './serve.mjs';

const [edition = 'nl', characters = '0', out = `build/checks/career-${edition}`] = process.argv.slice(2);
mkdirSync(out, { recursive: true });
const { url, close } = await serve(process.env.SITE || 'dist/web');
const browser = await chromium.launch({ channel: 'chromium', args: ['--use-gl=angle', '--use-angle=gl', '--enable-gpu', '--ignore-gpu-blocklist', '--autoplay-policy=no-user-gesture-required'] });
const page = await browser.newPage({ viewport: { width: 800, height: 600 } });
const errors = [];
page.on('pageerror', (e) => errors.push(e.message));
page.on('console', (m) => { if (m.type() === 'error' && !/404/.test(m.text())) errors.push(m.text()); });
await page.addInitScript({ path: 'tools/checks/drive.js' });
await page.goto(`${url}?test-edition=${edition}`);
await page.waitForFunction(() => window.vakantieracer?.menu);
// What is saved at the end of each race, before the menu sees it: the original shows the same results with these files.
await page.evaluate(() => {
  const app = vakantieracer, play = app.playMenu;
  window.states = [];
  app.playMenu = function (...rest) { states.push(Object.entries(localStorage).find(([key]) => key.startsWith('vakantieracer:save:'))[1]); return play.apply(this, rest); };
});
await page.keyboard.press('Escape');
await page.waitForFunction(() => vakantieracer.menu?.field());
await page.keyboard.type('Test');
await page.keyboard.press('Enter');

const look = () => page.evaluate(() => {
  const app = vakantieracer;
  if (app.stopped) return { stopped: true };
  if (app.race?.running) return { race: app.race.plan.stage, state: app.race.state };
  if (!app.menu) return { wait: true };
  return { film: app.menu.film(), buttons: Object.fromEntries(app.menu.targets().map(([name, x, y, w, h]) => [name, [x + w / 2, y + h / 2]])) };
});
const click = (at) => page.evaluate(([x, y]) => { for (const kind of ['move', 'down', 'up']) vakantieracer.menu?.mouse(kind, Math.round(x), Math.round(y)); }, at);
const seen = new Map();
const story = [];
const note = async (text) => {
  if (story.at(-1) !== text) { story.push(text); if (process.env.TELL) console.log(text); }
  if (seen.has(text)) return;
  seen.set(text, seen.size);
  await page.waitForTimeout(/^film (?!intro)/.test(text) ? 1200 : 250);
  await page.screenshot({ path: join(out, `${String(seen.get(text)).padStart(2, '0')}.png`) });
};
const order = ['btnStopWheel', 'btnStartWheel', 'btnOk', 'btnNext', 'btnClose', 'btnExit', 'btnMain'];
let won = 0;
let idle = 0;
const wins = [];
for (const character of characters) {
  let races = 0;
  let chosen = false;
  const until = Date.now() + 300000;
  while (Date.now() < until && !(chosen && races >= 6 && won)) {
    const now = await look();
    if (now.stopped) throw new Error(`the game stopped: ${await page.textContent('#problem')}`);
    if (now.race !== undefined) {
      if (now.state === 3) {
        await page.waitForTimeout(1600);
        await note(`finish ${now.race}`);
        await page.keyboard.press('Enter');
        await page.waitForFunction(() => vakantieracer.menu, null, { timeout: 15000 });
        races++;
        if (now.race === 5) won = 1;
      } else {
        await note(`race ${now.race}`);
        await page.evaluate(() => drive(12, 120).then(() => vakantieracer.race.engine._vr_finish(1)));
      }
      continue;
    }
    if (now.wait) { await page.waitForTimeout(100); continue; }
    const names = Object.keys(now.buttons);
    await note(`${now.film ? `film ${now.film}: ` : ''}${names.join()}`);
    if (now.film?.startsWith('intro')) { await page.keyboard.press('Escape'); continue; }
    const field = now.buttons.btnHelp && now.buttons.txtPlayerName;
    if (now.buttons.btnVacRace) await click(now.buttons.btnVacRace);
    else if (now.buttons.btnEasy) await click(now.buttons.btnEasy);
    else if (now.buttons.btnPrevChar && !now.buttons.btnPrevTrack && !chosen) {
      for (let i = 0; i < Number(character) - Number(characters[characters.indexOf(character) - 1] ?? 0); i++) await click(now.buttons.btnNextChar);
      chosen = true;
      await page.waitForTimeout(150);
      await page.screenshot({ path: join(out, `character-${character}.png`) });
      await click(now.buttons.btnOk);
    } else {
      const next = order.find((name) => now.buttons[name] && !(name === 'btnExit' && names.length > 1));
      if (next) { await click(now.buttons[next]); idle = 0; } else if (++idle > 60) throw new Error(`nothing to press: ${names}`);
      if (next === 'btnStartWheel') await page.waitForTimeout(700);
    }
    await page.waitForTimeout(field ? 300 : 150);
  }
  if (!won) throw new Error(`character ${character} did not win in time; last: ${story.slice(-6).join(' | ')}`);
  // What follows the last race: to the main screen.
  for (let i = 0; i < 40; i++) {
    const now = await look();
    const names = Object.keys(now.buttons || {});
    await note(`${now.film ? `film ${now.film}: ` : ''}${names.join()}`);
    if (now.buttons?.btnVacRace) break;
    const next = ['btnMain', ...order].find((name) => now.buttons?.[name]);
    if (next) await click(now.buttons[next]);
    await page.waitForTimeout(250);
  }
  wins.push(character);
  won = 0;
  console.log(`${edition}: character ${character} won ${races} races`);
}
await page.evaluate(() => vakantieracer.store());
writeFileSync(join(out, 'saved.json'), await page.evaluate(() => JSON.stringify({ ...localStorage })));
writeFileSync(join(out, 'states.json'), await page.evaluate(() => JSON.stringify(states)));
writeFileSync(join(out, 'screens.txt'), `${[...seen].map(([text, i]) => `${String(i).padStart(2, '0')} ${text}`).join('\n')}\n\n${story.join('\n')}\n`);
await browser.close();
close();
console.log(`${edition}: ${wins.length} characters, ${seen.size} screens, ${errors.length} errors`);
for (const error of errors.slice(0, 10)) console.log('  ', error.slice(0, 300));
process.exit(errors.length ? 1 : 0);
