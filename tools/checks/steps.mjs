// SPDX-License-Identifier: GPL-3.0-or-later
// The same keys at the same times at 30 to 240 pictures a second, and with dropped pictures: the car has to do the same.
//   quiet-audio node tools/checks/steps.mjs [stage]
import { chromium } from 'playwright';
import { serve } from './serve.mjs';

const { url, close } = await serve(process.env.SITE || 'dist/web');
const browser = await chromium.launch({ channel: 'chromium', args: ['--use-gl=angle', '--use-angle=gl', '--enable-gpu', '--ignore-gpu-blocklist', '--autoplay-policy=no-user-gesture-required'] });
const stage = Number(process.argv[2] || 0);
// Windows key, from, to (seconds after the lights). A small bend to both sides, rolling, the brake, and on again, before the first bend of the road.
const KEYS = [[38, 0, 4.5], [37, 2, 2.1], [39, 2.1, 2.3], [37, 2.3, 2.4], [40, 5, 5.5], [38, 6, 8]];
async function run(name, step) {
  const page = await browser.newPage({ viewport: { width: 640, height: 480 } });
  await page.addInitScript((s) => sessionStorage.setItem('vakantieracer:developer', JSON.stringify({ edition: 'nl', stage: s })), stage);
  await page.goto(`${url}?test-seed=7`);
  await page.waitForFunction(() => window.vakantieracer?.mode === 4, null, { timeout: 90000 });
  const rows = await page.evaluate(async ([keys, kind]) => {
    const app = vakantieracer, { race } = app, { engine } = race; app.running = false;
    const road = () => { const at = engine._vr_road(1, 0) >> 2; return [...engine.HEAPF32.slice(at, at + 13)]; };
    // a picture is drawn before the car takes its step
    let was = road(); const behind = () => { const r = road(), d = Math.hypot(r[7] - was[10], r[8] - was[11], r[9] - was[12]); was = r; return d; };
    const dt = (i) => (kind === 'dropped' ? (i % 10 === 9 ? 0.1 : 1 / 60) : kind === 'uneven' ? [0.008, 0.025, 0.017][i % 3] : 1 / kind);
    let t = 0; for (let i = 0; t < 7; i++) { race.frame(dt(i)); t += dt(i); } // the lights
    const rows = {}, far = []; t = 0; const down = new Set(); let next = 1;
    for (let i = 0; t < 8; i++) {
      for (const [key, from, to] of keys) { const on = t >= from - 1e-6 && t < to - 1e-6; if (on !== down.has(`${key}${from}`)) { race.key(key, on); down[on ? 'add' : 'delete'](`${key}${from}`); } }
      race.frame(dt(i)); t += dt(i); const d = behind(); if (t > 3 && t < 4.3) far.push(d);
      if (t >= next - 1e-6) { const r = road(); rows[next] = { speed: +(r[1]).toFixed(2), angle: Math.round(r[0] * 360 / 4096 * 10) / 10, chunk: r[2], damage: r[5], camera: +d.toFixed(1) }; next++; }
      if (i % 60 === 0) await new Promise((f) => setTimeout(f));
    }
    // how much the camera jumps against the car from one picture to the next, in full throttle
    const jumps = far.slice(1).map((d, i) => Math.abs(d - far[i]));
    return Object.assign(rows, { jump: Math.max(...jumps) });
  }, [KEYS, step]);
  await page.close();
  return [name, rows];
}
const runs = await Promise.all([['30', 30], ['60', 60], ['120', 120], ['240', 240], ['dropped', 'dropped'], ['uneven', 'uneven']].map((r) => run(...r)));
await browser.close(); close();
const base = Object.fromEntries(runs)['60'];
console.log('second', runs.map(([n]) => n.padStart(22)).join(''));
let worst = 0;
for (const s of Object.keys(base).filter(Number)) {
  console.log(String(s).padStart(6), runs.map(([, r]) => `${r[s].speed} ${r[s].angle} ${r[s].chunk} ${r[s].camera}`.padStart(22)).join(''));
  if (s <= 4) for (const [, r] of runs) worst = Math.max(worst, Math.abs(r[s].speed - base[s].speed));
}
console.log('jump  ', runs.map(([, r]) => r.jump.toFixed(2).padStart(22)).join(''));
// after that the car touches something, and then every small difference grows
console.log(`speed, angle to the road, pieces of road, distance of the camera; until the first contact the speed differs at most ${worst.toFixed(2)}`);
process.exit(worst < 1 && runs.every(([, r]) => r.jump < 0.5) ? 0 : 1);
