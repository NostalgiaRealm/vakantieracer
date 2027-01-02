// SPDX-License-Identifier: GPL-3.0-or-later
// From the language screen to a race and back with nothing but a (simulated) controller.
//   quiet-audio node tools/checks/pad.mjs [edition]
import { chromium } from 'playwright';
import { serve } from './serve.mjs';

const edition = process.argv[2] || 'nl';
const B = { A: 0, B: 1, X: 2, Y: 3, LT: 6, RT: 7, BACK: 8, START: 9, L3: 10, R3: 11, UP: 12, DOWN: 13, LEFT: 14, RIGHT: 15 };
const M = { MENU: 0, NAME: 1, FILM: 2, WAIT: 3, DRIVE: 4, PAUSE: 5, QUESTION: 6 };
const { url, close } = await serve(process.env.SITE || 'dist/web');
const browser = await chromium.launch({ channel: 'chromium', args: ['--use-gl=angle', '--use-angle=gl', '--enable-gpu', '--ignore-gpu-blocklist', '--autoplay-policy=no-user-gesture-required'] });
const page = await browser.newPage({ viewport: { width: 1000, height: 600 } });
const errors = [];
page.on('pageerror', (e) => errors.push(e.message));
await page.addInitScript(() => {
  window.pad = { axes: [0, 0, 0, 0], buttons: Array.from({ length: 17 }, () => ({ pressed: false, value: 0, touched: false })), index: 0, id: 'check', connected: true, mapping: 'standard', timestamp: 0 };
  navigator.getGamepads = () => [window.pad];
});
let failed = 0;
const check = (name, ok, detail = '') => { if (!ok) failed++; console.log(ok ? 'PASS' : 'FAIL', name, detail); };
const sleep = (ms) => page.waitForTimeout(ms);
const hold = (n, on) => page.evaluate(([i, v]) => { pad.buttons[i] = { pressed: v, value: Number(v), touched: v }; }, [n, on]);
const press = async (n, wait = 250) => { await hold(n, true); await sleep(90); await hold(n, false); await sleep(wait); };
const stick = (x, y) => page.evaluate(([a, b]) => { pad.axes[0] = a; pad.axes[1] = b; }, [x, y]);
const mode = () => page.evaluate(() => window.vakantieracer?.mode ?? -1);
const until = async (m, ms, what) => { for (const end = Date.now() + ms; Date.now() < end; await sleep(100)) if (await mode() === m) return check(what, true); check(what, false, `mode ${await mode()}`); throw new Error(what); };
const under = () => page.evaluate(() => { const { x, y } = vakantieracer.pointer; return vakantieracer.menu?.targets().find(([, a, b, w, h]) => x >= a && x < a + w && y >= b && y < b + h)?.[0]; });
/** With the D-pad to a button of the menu, and A. */
const go = async (name, keys) => {
  for (let i = 0; i < 12 && await under() !== name; i++) await press(keys[i % keys.length], 120);
  check(`the D-pad reaches ${name}`, await under() === name, await under());
  await press(B.A, 500);
};
const road = () => page.evaluate(() => { const { engine } = vakantieracer.race; const i = engine._vr_road(1, 0) >> 2; return [...engine.HEAPF32.slice(i, i + 2)]; });
try {
  await page.goto(url);
  await page.waitForSelector('#chooser button');
  await sleep(500);
  for (let i = 0; i < 2; i++) await press(B.LEFT);
  for (let i = 0; i < ['nl', 'en', 'de'].indexOf(edition); i++) await press(B.RIGHT);
  check('the D-pad chooses the language', await page.evaluate(() => document.activeElement.dataset.edition) === edition);
  await press(B.A);
  await until(M.FILM, 30000, 'the film');
  await sleep(500);
  await press(B.X);
  await until(M.NAME, 5000, 'one press of X skips it');
  await press(B.RIGHT); await press(B.A); await press(B.DOWN); await press(B.A);
  await page.screenshot({ path: 'build/checks/pad-name.png' });
  await press(B.START, 800);
  await until(M.MENU, 8000, 'the name is in');
  await go('btnQuickRace', [B.RIGHT, B.UP, B.LEFT]);
  await go('btnEasy', [B.LEFT, B.UP, B.DOWN]);
  await go('btnOk', [B.DOWN, B.RIGHT]);
  await go('btnOk', [B.LEFT, B.DOWN, B.UP]); // the window about the start
  await until(M.DRIVE, 30000, 'the race');
  await sleep(5500);
  await hold(B.RT, true); await sleep(2500);
  const [straight, speed] = await road();
  check('the right trigger drives', speed > 5, speed.toFixed(1));
  await stick(0.6, 0); await sleep(600);
  check('the stick steers', Math.abs((await road())[0] - straight) > 50, ((await road())[0] - straight).toFixed(3));
  await stick(0, 0);
  await hold(B.RT, false); await hold(B.LT, true); await sleep(1500);
  check('the left trigger brakes', (await road())[1] < speed, (await road())[1].toFixed(1));
  await hold(B.LT, false);
  await press(B.Y); check('Y changes the camera', await page.evaluate(() => vakantieracer.camera) === 1);
  await press(B.R3); check('R3 hides what the port added', await page.evaluate(() => vakantieracer.hidden) === true);
  await press(B.R3);
  await press(B.START, 400); await until(M.PAUSE, 2000, 'Start pauses');
  await press(B.START, 400); await until(M.DRIVE, 2000, 'and goes on');
  await press(B.L3, 400); check('L3 opens the settings', await page.locator('#settings').isVisible());
  for (let i = 0; i < 4; i++) await press(B.DOWN, 120);
  await page.screenshot({ path: 'build/checks/pad-settings.png' });
  await press(B.B, 400); check('B closes them', !await page.locator('#settings').isVisible());
  await press(B.BACK, 400); await until(M.QUESTION, 2000, 'Back asks whether to stop');
  await press(B.B, 400); await until(M.DRIVE, 2000, 'B: no');
  await press(B.BACK, 400); await press(B.A, 400);
  await until(M.MENU, 15000, 'A: yes, to the menu');
} catch (e) { failed++; console.log('FAIL', e.message); await page.screenshot({ path: 'build/checks/pad-stuck.png' }); }
check('no errors', !errors.length, errors.slice(0, 3).join(' | '));
await browser.close(); close();
process.exit(failed ? 1 : 0);
