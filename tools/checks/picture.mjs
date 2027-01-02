// SPDX-License-Identifier: GPL-3.0-or-later
// During one race: the window changes its size, and every render scale, resolution and MSAA level is chosen. The race must
// go on, fill the page to its edges and have the size that was asked for.
//   quiet-audio node tools/checks/picture.mjs [chromium|firefox|webkit]
import { mkdirSync } from 'node:fs';
import * as playwright from 'playwright';
import { serve } from './serve.mjs';

const engine = process.argv[2] || 'chromium';
const out = `build/checks/picture-${engine}`; mkdirSync(out, { recursive: true });
const { url, close } = await serve(process.env.SITE || 'dist/web');
const browser = await playwright[engine].launch(engine === 'chromium' ? { channel: 'chromium', args: ['--use-gl=angle', '--use-angle=gl', '--enable-gpu', '--ignore-gpu-blocklist'] } : engine === 'firefox' ? { firefoxUserPrefs: { 'webgl.force-enabled': true } } : {});
const page = await browser.newPage({ viewport: { width: 1280, height: 720 } });
const errors = []; page.on('pageerror', (e) => errors.push(e.message));
await page.addInitScript(() => {
  // the size of the buffers that the race makes for its picture; they come with a depth buffer
  for (const name of ['renderbufferStorage', 'renderbufferStorageMultisample']) {
    const was = WebGL2RenderingContext.prototype[name];
    WebGL2RenderingContext.prototype[name] = function (...a) { const [w, h] = a.slice(-2); window.drawn = [w, h]; window.samples = name.endsWith('e') && a.length > 4 ? a[1] : 0; return was.apply(this, a); };
  }
});
await page.addInitScript(() => sessionStorage.setItem('vakantieracer:developer', JSON.stringify({ edition: 'nl', stage: 0 })));
await page.goto(url);
await page.waitForFunction(() => window.vakantieracer?.mode === 4, null, { timeout: 90000 });
let failed = 0; const check = (ok, what) => { if (!ok) failed++; console.log(`${ok ? 'ok  ' : 'FAIL'} ${what}`); };
const look = () => page.evaluate(async () => {
  // the largest buffer that the race draws in
  const target = () => window.drawn || [0, 0];
  const app = vakantieracer, c = app.race.canvas;
  await new Promise((f) => requestAnimationFrame(() => requestAnimationFrame(() => setTimeout(f, 120))));
  const box = c.getBoundingClientRect(), gl = app.race.engine.GLctx || c.getContext('webgl2');
  const paint = target(gl);
  const want = app.settings.renderSize(box.width * (app.settings.get('resolution') === 'auto' ? devicePixelRatio : 1), box.height * (app.settings.get('resolution') === 'auto' ? devicePixelRatio : 1), app.limits);
  return { fills: Math.abs(box.left) < 1 && Math.abs(box.top) < 1 && Math.abs(box.right - innerWidth) < 1 && Math.abs(box.bottom - innerHeight) < 1, size: paint, samples: window.samples, canvas: [c.width, c.height], want, error: gl.getError(), lost: gl.isContextLost(), running: app.race.running && !app.stopped };
});
/** The share of the page's outer columns and rows that is pure black: bars. */
const bars = async (name) => {
  const png = (await page.screenshot({ path: `${out}/${name}.png` })).toString('base64');
  return page.evaluate(async (data) => {
    const i = new Image(); i.src = `data:image/png;base64,${data}`; await i.decode();
    const c = document.createElement('canvas'); [c.width, c.height] = [i.width, i.height]; const x = c.getContext('2d'); x.drawImage(i, 0, 0);
    const black = (...a) => { const d = x.getImageData(...a).data; let n = 0; for (let k = 0; k < d.length; k += 4) if (d[k] + d[k + 1] + d[k + 2] < 6) n++; return n / (d.length / 4); };
    return Math.max(black(0, 0, 1, c.height), black(c.width - 1, 0, 1, c.height), black(0, 0, c.width, 1), black(0, c.height - 1, c.width, 1));
  }, png);
};
for (const [w, h] of [[1280, 720], [390, 844], [844, 390], [390, 844], [2560, 1080], [800, 600], [3440, 900], [1280, 720]]) {
  await page.setViewportSize({ width: w, height: h });
  const s = await look(), black = await bars(`${w}x${h}`);
  check(s.fills && s.running && !s.error && black < 0.5 && Math.abs(s.size[0] / s.size[1] - w / h) < 0.02, `${w}x${h}: picture ${s.size.join('x')}, black at an edge ${(black * 100).toFixed(0)}%`);
}
await page.evaluate(() => vakantieracer.pulse(80)); await page.waitForTimeout(300); // P
for (const [w, h] of [[390, 844], [1280, 720]]) { await page.setViewportSize({ width: w, height: h }); const s = await look(); check(s.fills && s.running && await bars(`pause-${w}x${h}`) < 0.5, `paused at ${w}x${h}`); }
await page.evaluate(() => vakantieracer.openPanel()); await page.setViewportSize({ width: 600, height: 800 }); { const s = await look(); check(s.fills && s.running && await bars('settings-600x800') < 0.5, 'the settings open over the race at 600x800'); } await page.keyboard.press('Escape'); await page.waitForTimeout(300);
await page.evaluate(() => vakantieracer.pulse(80)); await page.waitForTimeout(300);
await page.setViewportSize({ width: 800, height: 450 });
const set = (key, value) => page.evaluate(([k, v]) => vakantieracer.settings.set(k, v), [key, value]);
for (let scale = 25; scale <= 500; scale += 25) {
  await set('scale', scale); const s = await look();
  check(s.size[0] === s.want.width && s.size[1] === s.want.height && (s.want.reason || Math.abs(s.size[0] - 800 * scale / 100) <= 1) && !s.error && !s.lost, `scale ${scale / 100}x: ${s.size.join('x')}${s.want.reason ? ` (limit: ${s.want.reason})` : ''}`);
  if (scale === 25 || scale === 500) await page.screenshot({ path: `${out}/scale-${scale}.png` });
}
await set('scale', 100);
for (const msaa of [0, 2, 4, 8]) { await set('msaa', msaa); const s = await look(); check(s.size[0] === 800 && !s.error && !s.lost && s.samples === s.want.samples, `MSAA ${msaa}: ${s.samples} samples given`); await page.screenshot({ path: `${out}/msaa-${msaa}.png` }); }
for (const lines of ['480', '720', '1080', '1440', '2160']) { await set('resolution', lines); const s = await look(); check(s.size[1] === Number(lines) || !!s.want.reason, `resolution ${lines}: ${s.size.join('x')}`); }
check(!errors.length, `no errors ${errors.join()}`);
await browser.close(); close(); console.log(failed ? `${failed} failed` : 'all ok'); process.exit(failed ? 1 : 0);
