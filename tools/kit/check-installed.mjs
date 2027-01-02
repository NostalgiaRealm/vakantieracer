#!/usr/bin/env node
// The play-through in the installed Google Chrome or Firefox of this computer instead of Playwright's builds: headless, muted,
// with its own throwaway profile; closed and started again. From a distrobox the browsers of the host are used.
//   quiet-audio node tools/kit/check-installed.mjs chrome|firefox [--url LIVE] [--site dist]
// Chrome is driven over CDP. Firefox is driven over WebDriver BiDi, since Playwright only supports its own Firefox.
import fs from 'node:fs';
import { createServer } from 'node:net';
import path from 'node:path';
import { spawn, spawnSync } from 'node:child_process';
import { OUT, SITE, game, opt, own, player, pw, ready, results, sleep } from './lib.mjs';
import { serve } from './serve.mjs';

const which = process.argv[2]; if (!['chrome', 'firefox'].includes(which)) { console.error('chrome or firefox?'); process.exit(2); }
const out = path.resolve(OUT, 'installed-' + which), profile = path.join(out, 'profile'), port = await new Promise((r) => { const s = createServer().listen(0, '127.0.0.1', () => { const { port: n } = s.address(); s.close(() => r(n)); }); });   // a free one: with a fixed port two projects drove, and closed, each other's browser
const server = opt('url') ? null : await serve(SITE, { ...game.host, path: game.path }), url = opt('url') || server.url, { check, log, finish } = results('installed ' + which);
fs.rmSync(out, { recursive: true, force: true }); fs.mkdirSync(profile, { recursive: true });
if (which === 'firefox') fs.writeFileSync(path.join(profile, 'user.js'), 'user_pref("media.volume_scale", "0.0");\nuser_pref("webgl.force-enabled", true);\nuser_pref("browser.shell.checkDefaultBrowser", false);\nuser_pref("datareporting.policy.dataSubmissionEnabled", false);\n');
const host = fs.existsSync('/run/.containerenv') ? ['distrobox-host-exec'] : [];
// Firefox only has WebGL with a screen: a hidden one of its own.
const command = [...host, 'sh', '-c', 'echo $$; exec Xvfb -displayfd 1 -screen 0 1280x1024x24 -nolisten tcp'];
const screen = which === 'firefox' ? spawn(command[0], command.slice(1), { stdio: ['ignore', 'pipe', 'ignore'] }) : null;
const [screenId, number] = screen ? await new Promise((r) => { let all = ''; screen.stdout.on('data', (d) => { all += d; const n = all.trim().split(/\s+/); if (n.length > 1 && all.endsWith('\n')) r(n); }); }) : [];
const display = screen && ':' + number;
process.on('exit', () => { if (screen) spawnSync([...host, 'kill', screenId][0], [...host, 'kill', screenId].slice(1)); });
const launch = () => {
  const cmd = [...host, 'env', '-u', 'WAYLAND_DISPLAY', ...(display ? ['DISPLAY=' + display] : ['-u', 'DISPLAY']), ...(which === 'chrome'
    ? ['google-chrome', '--headless=new', '--use-angle=gl-egl', '--enable-gpu', '--ignore-gpu-blocklist', '--mute-audio', '--no-first-run', '--window-size=1024,900', '--user-data-dir=' + profile, '--remote-debugging-port=' + port, 'about:blank']
    : ['firefox', '--no-remote', '--profile', profile, '--remote-debugging-port', String(port), 'about:blank'])];
  return spawn(cmd[0], cmd.slice(1), { stdio: 'ignore' });
};

async function chrome() {
  let b; for (let i = 0; i < 40 && !b; i++) { b = await pw.chromium.connectOverCDP(`http://127.0.0.1:${port}`).catch(() => null); if (!b) await sleep(500); }
  const context = b.contexts()[0], page = context.pages()[0] || await context.newPage();
  const cdp = await b.newBrowserCDPSession(); log((await cdp.send('Browser.getVersion')).product);
  return { context, page, close: () => cdp.send('Browser.close').catch(() => {}) };
}

/** The part of Playwright's page that the play-through uses, over BiDi. */
async function firefox() {
  let ws; for (let i = 0; i < 40 && !ws; i++) { ws = await new Promise((r) => { const w = new WebSocket(`ws://127.0.0.1:${port}/session`); w.onopen = () => r(w); w.onerror = () => r(null); }); if (!ws) await sleep(500); }
  let id = 0; const wait = new Map();
  ws.onmessage = (m) => { const d = JSON.parse(m.data); const w = wait.get(d.id); if (w) { wait.delete(d.id); d.type === 'error' ? w[1](new Error(d.error + ': ' + d.message)) : w[0](d.result); } else if (d.method === 'log.entryAdded' && d.params.type === 'javascript' && d.params.level === 'error') handlers.pageerror?.(new Error(d.params.text)); };
  const send = (method, params = {}) => new Promise((a, b) => { wait.set(++id, [a, b]); ws.send(JSON.stringify({ id, method, params })); });
  const handlers = {};
  const { capabilities } = await send('session.new', { capabilities: {} }); log(capabilities.browserName, capabilities.browserVersion);
  await send('session.subscribe', { events: ['log.entryAdded'] });
  const context = (await send('browsingContext.getTree')).contexts[0].context;
  await send('browsingContext.setViewport', { context, viewport: { width: 1024, height: 768 } });
  const evaluate = async (fn, arg) => {
    const r = await send('script.evaluate', { expression: `(async () => JSON.stringify(await (${fn})(${JSON.stringify(arg) ?? ''})))()`, target: { context }, awaitPromise: true, userActivation: false });
    if (r.type === 'exception') throw new Error(r.exceptionDetails.text); return r.result.value === undefined ? undefined : JSON.parse(r.result.value);
  };
  const KEYS = { KeyE: 'e', Enter: '\uE006', Escape: '\uE00C', Space: ' ', ArrowLeft: '\uE012', ArrowUp: '\uE013', ArrowRight: '\uE014', ArrowDown: '\uE015' };
  let at = { x: 0, y: 0 };
  const pointer = (...actions) => send('input.performActions', { context, actions: [{ type: 'pointer', id: 'mouse', actions }] });
  const keys = (...actions) => send('input.performActions', { context, actions: [{ type: 'key', id: 'keys', actions }] });
  const tap = (value) => keys({ type: 'keyDown', value }, { type: 'pause', duration: 40 }, { type: 'keyUp', value });
  const mouse = {
    move: (x, y) => { at = { x: Math.round(x), y: Math.round(y) }; return pointer({ type: 'pointerMove', ...at }); },
    click: async (x, y) => { await mouse.move(x, y); await mouse.down(); await sleep(60); await mouse.up(); },
    down: () => pointer({ type: 'pointerDown', button: 0 }), up: () => pointer({ type: 'pointerUp', button: 0 }),
  };
  const box = (sel) => evaluate((s) => { const r = document.querySelector(s).getBoundingClientRect(); return { x: r.x, y: r.y, width: r.width, height: r.height }; }, sel);
  const page = {
    on: (e, f) => { handlers[e] = f; }, evaluate, mouse,
    goto: (u) => send('browsingContext.navigate', { context, url: u, wait: 'complete' }),
    waitForFunction: async (fn, arg, { timeout }) => { const end = Date.now() + timeout; while (Date.now() < end) { if (await evaluate(fn, arg).catch(() => false)) return; await sleep(150); } throw new Error('timeout: ' + fn); },
    locator: (sel) => { const l = { first: () => l, isChecked: () => evaluate((s) => document.querySelector(s).checked, sel), setChecked: (on) => evaluate(([s, on]) => { const c = document.querySelector(s); if (c.checked !== on) c.click(); }, [sel, on]), boundingBox: () => box(sel), isVisible: () => evaluate((s) => !!document.querySelector(s)?.getClientRects().length, sel), scrollIntoViewIfNeeded: () => evaluate((s) => document.querySelector(s).scrollIntoView({ block: 'nearest' }), sel) }; return l; },
    keyboard: { press: async (k, { delay = 40 } = {}) => { await page.keyboard.down(k); await sleep(delay); await page.keyboard.up(k); }, down: (k) => keys({ type: 'keyDown', value: KEYS[k] ?? k }), up: (k) => keys({ type: 'keyUp', value: KEYS[k] ?? k }), type: async (t, { delay = 50 } = {}) => { for (const c of t) { await tap(c); await sleep(delay); } } },
    screenshot: async ({ path: f, clip }) => { const b = Buffer.from((await send('browsingContext.captureScreenshot', { context, ...(clip && { clip: { type: 'box', ...clip } }) })).data, 'base64'); if (f) fs.writeFileSync(f, b); return b; },
  };
  return { context: {}, page, close: () => send('browser.close').catch(() => {}) };
}

let was;
for (const visit of ['first', 'again']) {
  const child = launch(), gone = new Promise((r) => child.on('exit', r)); let c, p;
  try {
    c = await (which === 'chrome' ? chrome() : firefox()); p = player(c.page, { out });
    await c.page.goto(url); await ready(p);
    if (visit === 'first') was = await game.first(p, check); else await game.again(p, check, was);
    await p.shot(visit + '-end'); const e = own(p.errors); check(`${visit} visit: no errors`, !e.length, e.slice(0, 3).join(' | '));
  } catch (e) { await p?.shot('stuck').catch(() => {}); check('run', false, e.message); }
  await sleep(1000); await Promise.race([c?.close(), sleep(3000)]); await Promise.race([gone, sleep(8000)]);
}
server?.close(); finish({ url }); process.exit();
