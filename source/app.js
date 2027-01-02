// SPDX-License-Identifier: GPL-3.0-or-later
// The game on the page: menu and race in turns, the size of the picture, every way to steer, and the buttons.
import { HEIGHT, runMenu, WIDTH } from '../port/web/menu.js';
import { iniValue } from './files.js';
import { Gamepads, PAD } from './input/gamepad.js';
import { KEY } from './input/keyboard.js';
import { bindHold, Wheel } from './input/touch.js';
import { createTouchCursor } from './input/touch-cursor.js';
import { plan, Race, STATE } from './race.js';
import { memoryBudget } from './settings.js';
import { storeSaves } from './saves.js';
import { t } from './strings.js';
import { Repeat } from './ui/focus.js';
import { Help } from './ui/help.js';
import { NameKeyboard } from './ui/name-keyboard.js';
import { safeAreaInsets } from './ui/safe-area.js';
import { SettingsPanel } from './ui/settings-panel.js';

const $ = (id) => document.getElementById(id);
export const MODE = { MENU: 0, NAME: 1, FILM: 2, WAIT: 3, DRIVE: 4, PAUSE: 5, QUESTION: 6, OVER: 7 };
const START_RACE = 40; // EXITCODE of menu.ini, for VRacer.exe
const CAMERAS = ['4', '1', '2'].map((key) => key.charCodeAt(0)); // behind the car comes first
const LOOK_BACK = 51; // 3
const LETTER = { YES: 74, NO: 78, PAUSE: 80 }; // J, N, P

const icon = (paths) => `<svg viewBox="0 0 24 24" aria-hidden="true">${paths}</svg>`;
const ICONS = {
  gear: icon('<circle cx="12" cy="12" r="3.2"/><path d="M12 2.8v3M12 18.2v3M2.8 12h3M18.2 12h3M5.5 5.5l2.1 2.1M16.4 16.4l2.1 2.1M5.5 18.5l2.1-2.1M16.4 7.6l2.1-2.1"/><circle cx="12" cy="12" r="6.6"/>'),
  back: icon('<path d="M10 5l-6 6 6 6M4 11h10a6 6 0 0 1 6 6v2"/>'),
  pause: icon('<path d="M8 5v14M16 5v14"/>'),
  camera: icon('<path d="M3 8h4l2-3h6l2 3h4v11H3z"/><circle cx="12" cy="13" r="3.5"/>'),
  look: icon('<path d="M12 4v13M6 12l6 6 6-6M5 21h14"/>'),
  brake: icon('<circle cx="12" cy="12" r="6.5"/><path d="M12 8.5v4M12 15.3v.2M4 5.5a10.5 10.5 0 0 0 0 13M20 5.5a10.5 10.5 0 0 1 0 13"/>'),
  turbo: icon('<path d="M5 5l7 7-7 7M12 5l7 7-7 7"/>'),
  horn: icon('<path d="M3 10v4h4l8 5V5l-8 5zM18.5 9a4 4 0 0 1 0 6"/>'),
};

/** The part of the world that is shown, in pixels of the game's own 640x480 picture (vr_view in port/web/host.cpp). */
export function viewOf(w, h) {
  const aspect = w / h;
  const width = aspect >= 4 / 3 ? 480 * aspect : 640;
  const height = width / aspect;
  return { left: (640 - width) / 2, top: -(height - 480) * 0.55, width, height }; // what is added is mostly sky
}

export class App {
  /** options: { edition, settings, files, audio, urls, loadMenu(), developer: null or { stage, tweak }, seed, leave(), otherVersion(), develop(wish) }. */
  constructor(options) {
    Object.assign(this, options);
    this.port = $('port');
    this.game = $('game');
    this.input = matchMedia('(pointer: coarse)').matches ? 'touch' : 'keys'; // what was used last
    this.camera = 0;
    this.dirty = true;
    this.hidden = false; // F9
    this.running = true;
    this.mode = -1;
    this.releases = [];
    this.held = new Set(); // keys that are down for the game
    this.pointer = { x: WIDTH / 2, y: HEIGHT / 2, shown: false, down: false }; // of the menu, moved by a finger or a controller
    this.limits = { size: 4096, samples: 0, memory: memoryBudget() };
  }

  async start() {
    this.setMaster();
    const gl = document.createElement('canvas').getContext('webgl2');
    this.limits.size = Math.min(gl.getParameter(gl.MAX_TEXTURE_SIZE), gl.getParameter(gl.MAX_RENDERBUFFER_SIZE), 8192);
    this.limits.samples = gl.getParameter(gl.MAX_SAMPLES);
    gl.getExtension('WEBGL_lose_context')?.loseContext();
    this.buildButtons();
    this.bind();
    this.settings.listeners.add((key) => this.settingChanged(key));
    requestAnimationFrame((now) => this.look(now));
    if (this.developer) this.prepareDeveloper();
    else {
      await this.playMenu(true);
    }
    while (!this.stopped) {
      if (!this.developer && Number(iniValue(this.files.text('menu.ini'), 'GENERAL', 'EXITCODE')) !== START_RACE) break;
      await this.playRace();
      if (this.stopped || this.developer) break;
      await this.playMenu(false);
    }
    if (this.stopped) return;
    this.stopped = true;
    this.leave();
  }

  /** A race of its own, from which nothing is kept (store). */
  prepareDeveloper() {
    const change = (name, key, value) => this.files.set(name, Uint8Array.from(this.files.text(name).replace(new RegExp(`^(\\s*${key}\\s*=).*$`, 'im'), `$1${value}`), (c) => c.charCodeAt(0) & 255));
    change('game.ini', 'etappe', this.developer.stage);
    if (this.developer.tweak) change('raser.ini', 'TWEAK_MODE', 1);
  }

  async playMenu(firstTime) {
    const { files, audio } = this;
    const canvas = $('menu');
    this.dirty = true;
    this.layout();
    const startMenu = await this.loadMenu();
    await new Promise((resolve) => {
      runMenu({
        start: startMenu, canvas, overlay: $('field'), files, forms: files.json('forms.json'), firstTime,
        assets: { get: (name) => files.get(`asset:${name}`) },
        audio: audio.context, output: audio.gain,
        changed: () => { this.unsaved = true; },
        filmURL: (name) => this.urls.data + files.manifest.films[name][0],
        filmAgain: (name) => this.filmAgain(name),
        letters: () => this.input === 'keys',
        settings: () => this.openPanel(),
        help: (context) => this.openHelp(context),
        message: (text) => this.notice(text, 6000),
        error: (e) => this.fail(new Error(e?.FMessage || e?.message || String(e))),
        exit: resolve,
      }).then((menu) => {
        this.menu = menu;
        canvas.hidden = false;
        $('loading').hidden = true;
        this.dirty = true;
      }, (e) => this.fail(e));
    });
    this.menu = null;
    this.releaseAll();
    this.placePointer(false);
    this.store();
  }

  async playRace() {
    const { files } = this;
    const race = plan(files);
    this.waiting = true;
    this.releaseAll();
    const others = Object.keys(files.manifest.groups).filter((g) => /^(stage|song|wait) /.test(g));
    files.drop(others, [...race.groups, 'menu']);
    showProgress(0);
    const share = (from, to) => (done, total) => showProgress(from + (to - from) * (done / total));
    const ready = await this.insist(() => files.group([`wait ${race.stage}`]).then(() => {
      this.showWaitPicture(race.stage);
      return Promise.all([files.group(race.groups, share(0, 0.9)), this.loadProgram()]);
    }));
    if (!ready || this.stopped) return;
    showProgress(0.9);
    // A canvas of its own, so that the graphics card lets go of everything afterwards.
    const canvas = document.createElement('canvas');
    canvas.id = 'canvas'; // the engine looks for this name, in the page
    this.game.prepend(canvas); // under the picture of the stage
    canvas.addEventListener('webglcontextlost', () => { if (this.race?.canvas === canvas && this.race.running) this.fail(new Error('the graphics card was lost')); });
    const made = await Race.create({ canvas, files, race, urls: this.urls, seed: this.seed });
    made.canvas = canvas;
    this.race = made;
    this.dirty = true;
    this.layout();
    showProgress(0.95);
    await twoPictures(); // the start of a race stops the page for a moment
    made.start();
    if (this.stopped) return;
    $('menu').hidden = true;
    $('loading').hidden = true;
    this.waiting = false;
    this.camera = 0;
    this.audio.source = made;
    await new Promise((resolve) => { this.raceOver = resolve; });
    this.audio.source = null;
    this.releaseAll();
    made.finish();
    this.race = null;
    this.unsaved = true;
    this.store();
    this.drawOn($('menu'), (context, w, h) => context.drawImage(canvas, 0, 0, w, h));
    canvas.remove();
  }

  /** Tries until it works: the player says when to go on. */
  async insist(action) {
    for (;;) {
      try {
        await action();
        return true;
      } catch (e) {
        if (this.stopped) return false;
        console.warn(e);
        await new Promise((again) => { problem(t('loadFailed'), t('retry'), again); });
      }
    }
  }

  drawOn(canvas, draw) {
    draw(canvas.getContext('2d'), canvas.width, canvas.height);
  }

  /** The picture of the stage, that the original shows while it loads: an uncompressed 24-bit TGA. */
  showWaitPicture(stage) {
    const tga = this.files.get(`e0${stage}_w_hi.tga`);
    const v = new DataView(tga.buffer, tga.byteOffset);
    const [w, h] = [v.getUint16(12, true), v.getUint16(14, true)];
    const image = new ImageData(w, h);
    const fromTop = tga[17] & 32;
    for (let y = 0, at = 18 + tga[0]; y < h; y++) {
      for (let x = 0, to = (fromTop ? y : h - 1 - y) * w * 4; x < w; x++, at += 3, to += 4) {
        image.data[to] = tga[at + 2];
        image.data[to + 1] = tga[at + 1];
        image.data[to + 2] = tga[at];
        image.data[to + 3] = 255;
      }
    }
    const small = document.createElement('canvas');
    [small.width, small.height] = [w, h];
    small.getContext('2d').putImageData(image, 0, 0);
    this.waitPicture = small;
    $('menu').hidden = false;
    this.drawOn($('menu'), (context, cw, ch) => context.drawImage(small, 0, 0, cw, ch));
  }

  async filmAgain(name) {
    const [file, size] = this.files.manifest.films[name];
    return URL.createObjectURL(new Blob([await this.fetchBytes(this.urls.data + file, undefined, { size })], { type: 'video/webm' }));
  }

  // What the player keeps.
  store() {
    if (this.developer) return;
    try { this.menu?.save(); } catch (e) { console.warn(e); }
    if (!this.unsaved) return;
    this.unsaved = false;
    if (!storeSaves(this.edition.id, Object.fromEntries(this.files.written)) && !this.saidNotSaved) {
      this.saidNotSaved = true;
      this.notice(t('notSaved'), 9000);
    }
  }

  setMaster() {
    this.audio.setMaster(this.settings.get('volume') / 100, this.settings.get('mute'));
  }

  settingChanged(key) {
    if (key === 'volume' || key === 'mute') this.setMaster();
    if (key === 'fullscreen') this.fillScreen();
    if (key === 'touch' && this.settings.get('touch') === 'on') this.input = 'touch';
    if (key === 'touchCursor') this.placePointer(false);
    this.dirty = true;
    this.stale = true;
  }

  fillScreen() {
    const page = document.documentElement;
    const now = document.fullscreenElement || document.webkitFullscreenElement;
    const wanted = this.settings.get('fullscreen');
    try {
      if (wanted && !now) (page.requestFullscreen || page.webkitRequestFullscreen)?.call(page, { navigationUI: 'hide' })?.catch?.(() => {});
      if (!wanted && now) (document.exitFullscreen || document.webkitExitFullscreen)?.call(document)?.catch?.(() => {});
    } catch { /* not possible here */ }
  }

  get touch() {
    const choice = this.settings.get('touch');
    return choice === 'on' || (choice === 'auto' && this.input === 'touch');
  }

  modeNow() {
    if (this.waiting) return MODE.WAIT;
    if (this.race) return { [STATE.PAUSE]: MODE.PAUSE, [STATE.QUESTION]: MODE.QUESTION, [STATE.OVER]: MODE.OVER }[this.race.state] ?? MODE.DRIVE;
    if (!this.menu) return MODE.WAIT; // loading
    if (this.menu.field()) return MODE.NAME;
    return this.menu.film()?.startsWith('intro') ? MODE.FILM : MODE.MENU;
  }

  // The menu keeps its 4:3; the race fills the page, and its instruments make room for the buttons.
  layout() {
    this.dirty = false;
    const w = Math.max(1, innerWidth);
    const h = Math.max(1, innerHeight);
    const ratio = devicePixelRatio || 1;
    const k = Math.min(w / WIDTH, h / HEIGHT);
    const box = { left: (w - WIDTH * k) / 2, top: (h - HEIGHT * k) / 2, width: WIDTH * k, height: HEIGHT * k };
    if (this.names?.isOpen && w >= h * 1.25) box.left -= h * 0.25; // the letters stand to the right of the game's window
    for (const id of ['menu', 'field']) for (const side in box) $(id).style[side] = `${box[side]}px`;
    this.menuBox = box;
    const menu = $('menu');
    const sharp = Math.min(2, k * ratio);
    if (menu.width !== Math.round(WIDTH * sharp)) {
      menu.width = Math.round(WIDTH * sharp);
      menu.height = Math.round(HEIGHT * sharp);
      if (this.waiting && this.waitPicture) this.drawOn(menu, (context, cw, ch) => context.drawImage(this.waitPicture, 0, 0, cw, ch));
    }
    this.menu?.resized();
    this.placePointer();

    const outW = Math.min(this.limits.size, Math.max(1, Math.round(w * ratio)));
    const outH = Math.min(this.limits.size, Math.max(1, Math.round(h * ratio)));
    const size = this.settings.renderSize(outW, outH, this.limits);
    this.drawn = size;
    this.panel?.show(size, this.limits);
    this.port.classList.toggle('tall', h > w * 1.15);
    if (!this.race) return;
    const { canvas, engine } = this.race;
    if (canvas.width !== outW) canvas.width = outW;
    if (canvas.height !== outH) canvas.height = outH;
    engine._vr_picture(size.width, size.height, outW, outH, size.samples);

    const safe = safeAreaInsets();
    const rect = (id) => {
      const r = $(id).getBoundingClientRect();
      return r.width && !this.hidden ? r : null;
    };
    const tall = h > w * 1.15;
    const [corner, wheel, actions] = ['corner', 'wheel', 'actions'].map(rect);
    const room = tall
      ? { left: safe.left, top: Math.max(safe.top, corner ? corner.bottom + 2 : 0), right: w - safe.right, bottom: Math.min(h - safe.bottom, wheel ? wheel.top - 4 : h, actions ? actions.top - 4 : h) }
      : { left: wheel ? wheel.right + 4 : safe.left, top: safe.top, right: actions ? actions.left - 4 : w - safe.right, bottom: h - safe.bottom };
    // A pause leaves the instruments where the buttons left them.
    const still = [MODE.PAUSE, MODE.QUESTION].includes(this.mode) && this.roomFor === `${w}x${h}` && !this.hidden;
    if (!still) this.room = room;
    this.roomFor = `${w}x${h}`;
    const view = viewOf(w, h);
    const u = view.width / w;
    engine._vr_view(view.left, view.top, view.width, view.height, view.left + this.room.left * u, view.top + this.room.top * u, view.left + this.room.right * u, view.top + this.room.bottom * u);
    this.redraws = 3; // WebKit loses what is drawn in the same picture as the new size
  }

  // Keys, for the menu or the race: as Windows numbers them.
  key(code, down) {
    if (!down && !this.held.has(code)) return;
    if (down) this.held.add(code);
    else this.held.delete(code);
    if (this.menu) this.menu.key(code, down);
    else this.race?.key(code, down);
  }

  pulse(code) {
    if (this.menu) {
      this.menu.key(code, true);
      this.menu?.key(code, false);
    } else this.race?.pulse(code);
  }

  nextCamera() {
    this.camera = (this.camera + 1) % CAMERAS.length;
    this.pulse(CAMERAS[this.camera]);
  }

  skip() { this.pulse(KEY.ESCAPE); }

  buildButtons() {
    const names = { gear: 'settings', back: 'back', pause: 'pause', camera: 'camera', look: 'lookBack', brake: 'handbrake', turbo: 'turbo', horn: 'horn' };
    for (const [id, word] of Object.entries(names)) {
      $(id).innerHTML = ICONS[id];
      $(id).setAttribute('aria-label', t(word));
      $(id).title = t(word);
    }
    $('wheel').setAttribute('aria-label', t('wheel'));
    for (const id of ['skip', 'yes', 'no']) $(id).textContent = t(id);
    this.wheel = new Wheel($('wheel'));
    const hold = (id, code) => this.releases.push(bindHold($(id), (down) => { if (this.race) this.key(code(), down); }));
    hold('turbo', () => this.race.plan.keys.turbo);
    hold('brake', () => this.race.plan.keys.handbrake);
    hold('horn', () => this.race.plan.keys.horn);
    hold('look', () => LOOK_BACK);
    // On the way up, so that the same finger doesn't press what comes next.
    const press = (id, action) => $(id).addEventListener('click', (e) => { e.preventDefault(); $(id).blur(); action(); });
    press('gear', () => this.openPanel());
    press('back', () => this.pulse(KEY.ESCAPE));
    press('pause', () => this.pulse(LETTER.PAUSE));
    press('camera', () => this.nextCamera());
    press('skip', () => this.skip());
    press('yes', () => this.pulse(LETTER.YES));
    press('no', () => this.pulse(LETTER.NO));
    this.names = new NameKeyboard($('name-keyboard'), {
      letter: (text) => this.menu?.insert(text),
      key: (code) => (code === KEY.BACKSPACE ? this.menu?.erase() : this.pulse(code)),
    });
    const closed = () => {
      this.settlePad();
      this.game.focus({ preventScroll: true });
      this.updateRunning();
    };
    this.panel = new SettingsPanel($('settings'), this.settings, {
      closed, otherVersion: this.otherVersion,
      developer: { stages: this.edition.stages, open: (stage, tweak) => this.develop({ stage, tweak }) },
    });
    this.help = new Help($('help'), closed);
    this.repeat = new Repeat();
    this.pads = new Gamepads(() => this.settings.get('deadzone') / 100);
  }

  get dialog() { return this.panel?.isOpen ? this.panel : this.help?.isOpen ? this.help : null; }

  openPanel() {
    if (this.dialog) return;
    this.showPort();
    this.panel.open();
    this.panel.show(this.drawn, this.limits);
    this.updateRunning();
  }

  openHelp(context) {
    this.insist(() => this.files.group(['help'])).then(() => {
      if (this.dialog || !this.menu) return;
      this.showPort();
      this.help.open(this.files.json('help.json'), context);
      this.updateRunning();
    });
  }

  showPort() {
    this.hidden = false;
    this.port.hidden = false;
    this.releaseAll();
    this.settlePad();
    this.store();
  }

  toggleOverlays() {
    this.hidden = !this.hidden;
    if (this.hidden) {
      this.dialog?.close();
      if (this.port.contains(document.activeElement)) document.activeElement.blur();
      this.releaseAll();
    }
    this.port.hidden = this.hidden;
    this.stale = true;
    this.dirty = true;
  }

  releaseAll() {
    for (const release of this.releases) release();
    this.wheel?.release();
    this.finger?.cancel();
    for (const code of [...this.held]) this.key(code, false);
    if (this.pointer.down) this.press(false);
    this.looking = false;
    this.race?.stick(false);
  }

  settlePad() {
    this.pads?.settle();
    this.repeat?.clear();
    if (this.pointer.down) this.press(false);
  }

  updateRunning() {
    const running = this.visible !== false && !this.dialog && !this.stopped;
    if (running === this.running) return;
    this.running = running;
    this.audio.pause(!running);
    this.menu?.pause(!running);
    if (running) this.audio.unlock();
  }

  use(input) {
    if (this.input === input) return;
    this.input = input;
    if (input === 'keys') this.placePointer(false);
    this.stale = true;
    this.dirty = true;
  }

  bind() {
    const { game } = this;
    // While typing, only these are for the menu and not for the field.
    const inField = new Set([KEY.TAB, KEY.ENTER, KEY.ESCAPE, KEY.UP, KEY.DOWN]);
    window.addEventListener('keydown', (e) => {
      if (this.specialKey(e)) {
        e.preventDefault();
        return;
      }
      // the window's own keys: Alt+F4 closes, F5 loads again, F11 is full screen
      if (!this.running || e.metaKey || (e.altKey && e.code === 'F4') || e.code === 'F5' || e.code === 'F11') return;
      if (e.target.closest?.('#port')) return; // one of the port's buttons
      this.use('keys');
      if (e.target === this.menu?.field()) {
        if (!inField.has(e.keyCode)) return;
      }
      if (this.race || inField.has(e.keyCode) || [32, 33, 34, 35, 36, 37, 39].includes(e.keyCode)) e.preventDefault();
      if (!e.repeat || this.menu) this.key(e.keyCode, true);
    });
    window.addEventListener('keyup', (e) => {
      if (this.race) e.preventDefault(); // Alt alone would go to the menu of the browser
      this.key(e.keyCode, false);
    });
    const gesture = () => { if (this.running) this.audio.unlock(); };
    for (const type of ['pointerdown', 'pointerup', 'keydown', 'touchend']) window.addEventListener(type, gesture, { capture: true, passive: true });

    this.finger = createTouchCursor({
      move: (dx, dy) => {
        const k = WIDTH / this.menuBox.width;
        this.movePointer(dx * k, dy * k);
        if (!this.settings.get('touchTaught')) {
          this.settings.set('touchTaught', true);
          this.notice(t('touchHint'), 3000);
        }
      },
      press: () => this.press(true),
      release: () => this.press(false),
    });
    // Three fingers bring the hidden buttons back.
    const fingers = new Set();
    let most = 0;
    let first = null;
    const at = (e) => [Math.floor(((e.clientX - this.menuBox.left) * WIDTH) / this.menuBox.width), Math.floor(((e.clientY - this.menuBox.top) * HEIGHT) / this.menuBox.height)];
    const isPad = (e) => e.pointerType === 'touch' && this.settings.get('touchCursor');
    game.addEventListener('pointerdown', (e) => {
      if (e.target === this.menu?.field() || (e.pointerType === 'mouse' && e.button !== 0)) return;
      this.use(e.pointerType === 'touch' ? 'touch' : 'keys');
      fingers.add(e.pointerId);
      most = Math.max(most, fingers.size);
      e.preventDefault();
      if (fingers.size > 1) this.finger.cancel();
      if (!this.running || fingers.size > 1) return;
      game.setPointerCapture?.(e.pointerId);
      first = e.pointerId;
      const { mode } = this;
      if (mode !== MODE.MENU && mode !== MODE.NAME) this.pressed = true;
      else if (isPad(e)) {
        if (!this.pointer.shown) this.placePointer(true);
        if (!this.settings.get('touchTaught')) this.notice(t('touchHint'), 8000);
        this.finger.down(e.clientX, e.clientY, e.timeStamp);
      } else {
        this.placePointer(false);
        this.menu.mouse('move', ...at(e));
        this.menu?.mouse('down', ...at(e));
      }
    });
    game.addEventListener('pointermove', (e) => {
      if (!this.running || (e.pointerType === 'touch' && e.pointerId !== first)) return;
      document.body.classList.remove('still');
      clearTimeout(this.stillTimer);
      this.stillTimer = setTimeout(() => document.body.classList.add('still'), 2500);
      if (!this.menu || this.pressed) return;
      if (isPad(e)) this.finger.slide(e.clientX, e.clientY, e.timeStamp);
      else {
        this.placePointer(false);
        this.menu.mouse('move', ...at(e));
      }
    });
    const up = (e) => {
      if (!fingers.delete(e.pointerId) || fingers.size) return;
      const count = most;
      const tapped = this.pressed;
      most = 0;
      first = null;
      this.pressed = false;
      if (e.type === 'pointercancel') this.finger.cancel();
      else if (count >= 3) this.toggleOverlays();
      else if (!this.running) return;
      else if (tapped) { if (count === 1) this.tap(); } else if (isPad(e)) { if (count === 1) this.finger.up(e.clientX, e.clientY, e.timeStamp); } else this.menu?.mouse('up', ...at(e));
    };
    window.addEventListener('pointerup', up);
    window.addEventListener('pointercancel', up);
    window.addEventListener('contextmenu', (e) => { if (!e.target.closest?.('#settings, #help')) e.preventDefault(); });
    window.addEventListener('pointerdown', (e) => { if (e.pointerType === 'touch') this.use('touch'); }, { capture: true });

    const resized = () => { this.dirty = true; };
    window.addEventListener('resize', resized);
    window.visualViewport?.addEventListener('resize', resized);
    screen.orientation?.addEventListener?.('change', () => { this.releaseAll(); resized(); });
    document.addEventListener('fullscreenchange', () => {
      resized();
      const on = Boolean(document.fullscreenElement);
      // Leaving it with Esc is a choice too.
      if (this.settings.get('fullscreen') !== on) this.settings.set('fullscreen', on);
    });
    const seen = () => {
      this.visible = document.visibilityState === 'visible' && document.hasFocus();
      if (!this.visible) {
        this.releaseAll();
        this.store();
      }
      this.updateRunning();
    };
    document.addEventListener('visibilitychange', seen);
    window.addEventListener('blur', seen);
    window.addEventListener('focus', seen);
    window.addEventListener('pagehide', () => { if (!this.stopped) this.store(); });
    setInterval(() => { if (this.running && this.menu) this.store(); }, 5000);
    game.focus({ preventScroll: true });
  }

  specialKey(e) {
    if (e.code === 'F9') {
      if (!e.repeat) this.toggleOverlays();
      return true;
    }
    if (this.running && e.code === 'KeyE' && this.mode === MODE.FILM) {
      if (!e.repeat) this.skip();
      return true;
    }
    return false;
  }

  /** A tap or click on the picture outside the menus. */
  tap() {
    if (this.mode === MODE.FILM) this.skip();
    if (this.mode === MODE.PAUSE || this.mode === MODE.OVER) this.pulse(KEY.ENTER);
  }

  // The pointer of the menu, for a finger and a controller. shown: undefined keeps it as it is.
  placePointer(shown = this.pointer.shown) {
    const { pointer, menuBox } = this;
    pointer.shown = shown;
    const cursor = $('pointer');
    cursor.hidden = !shown || !this.menu;
    cursor.classList.toggle('down', pointer.down);
    cursor.style.left = `${menuBox.left + (pointer.x * menuBox.width) / WIDTH}px`;
    cursor.style.top = `${menuBox.top + (pointer.y * menuBox.height) / HEIGHT}px`;
  }

  movePointer(dx, dy) {
    const { pointer } = this;
    pointer.x = Math.max(0, Math.min(WIDTH - 1, pointer.x + dx));
    pointer.y = Math.max(0, Math.min(HEIGHT - 1, pointer.y + dy));
    this.placePointer(true);
    this.menu?.mouse('move', Math.round(pointer.x), Math.round(pointer.y));
  }

  press(down) {
    const { pointer } = this;
    pointer.down = down;
    if (down) this.movePointer(0, 0);
    this.menu?.mouse(down ? 'down' : 'up', Math.round(pointer.x), Math.round(pointer.y));
    this.placePointer();
  }

  /** To the nearest button in this direction. */
  hop(dx, dy) {
    const { pointer } = this;
    let best = null;
    let least = Infinity;
    for (const [, x, y, w, h] of this.menu.targets()) {
      const [tx, ty] = [x + w / 2 - pointer.x, y + h / 2 - pointer.y];
      const along = dx ? tx * dx : ty * dy;
      const distance = along + Math.abs(dx ? ty : tx) * 3;
      if (along >= 4 && distance < least) [best, least] = [[tx, ty], distance];
    }
    if (best) this.movePointer(...best);
    else this.placePointer(true);
  }

  /** What B does in the menu: its own button to go back, or Escape. */
  goBack() {
    const button = ['btnCancel', 'btnBack', 'btnMain', 'btnClose'].map((name) => this.menu.targets().find(([n]) => n === name)).find(Boolean);
    if (!button) {
      this.pulse(KEY.ESCAPE);
      return;
    }
    const [, x, y, w, h] = button;
    this.movePointer(x + w / 2 - this.pointer.x, y + h / 2 - this.pointer.y);
    this.press(true);
    this.press(false);
  }

  // The controller, once per picture.
  readPad(now, seconds) {
    const pad = this.pads.read();
    if (!pad) return null;
    if (pad.lost) {
      this.releaseAll();
      if (this.running && this.input === 'pad' && this.mode === MODE.DRIVE) this.pulse(LETTER.PAUSE);
      return null;
    }
    if (pad.used) this.use('pad');
    if (this.dialog) {
      this.dialog.pad(pad, now);
      return pad;
    }
    if (!this.running) return pad;
    if (pad.pressed(PAD.R3)) this.toggleOverlays();
    if (pad.pressed(PAD.L3)) {
      this.openPanel();
      return pad;
    }
    const { mode } = this;
    const yes = pad.pressed(PAD.A) || pad.pressed(PAD.START);
    const no = pad.pressed(PAD.B) || pad.pressed(PAD.BACK);
    const step = this.repeat.step(pad.x, pad.y, now);
    if (mode === MODE.DRIVE) {
      const { keys } = this.race.plan;
      for (const [button, code] of [[PAD.A, keys.turbo], [PAD.B, keys.handbrake], [PAD.X, keys.horn], [PAD.RB, LOOK_BACK]]) {
        if (pad.pressed(button)) this.key(code, true);
        else if (!pad.held(button) && this.padHeld?.has(button)) this.key(code, false);
      }
      this.padHeld = new Set([PAD.A, PAD.B, PAD.X, PAD.RB].filter((n) => pad.held(n)));
      if (pad.pressed(PAD.Y)) this.nextCamera();
      if (pad.pressed(PAD.START)) this.pulse(LETTER.PAUSE);
      if (pad.pressed(PAD.BACK)) this.pulse(KEY.ESCAPE);
    } else if (mode === MODE.NAME) {
      if (!this.names.isOpen) return pad;
      if (step) this.names.move(...step);
      if (pad.pressed(PAD.A)) this.names.press();
      if (pad.pressed(PAD.X) || pad.pressed(PAD.B)) this.names.erase();
      if (pad.pressed(PAD.START)) this.pulse(KEY.ENTER);
      if (pad.pressed(PAD.BACK)) this.goBack();
    } else if (mode === MODE.QUESTION) {
      if (yes) this.pulse(LETTER.YES);
      if (no) this.pulse(LETTER.NO);
    } else if (mode === MODE.PAUSE || mode === MODE.OVER) {
      if (yes || no || pad.pressed(PAD.X)) this.pulse(KEY.ENTER);
    } else if (mode === MODE.FILM) {
      if (yes || no || pad.pressed(PAD.X)) this.skip();
    } else if (mode === MODE.MENU && this.menu) {
      const [x, y] = pad.rx || pad.ry ? [pad.rx, pad.ry] : pad.cross ? [0, 0] : [pad.x, pad.y];
      if (x || y) this.movePointer(x * Math.abs(x) * 650 * seconds, y * Math.abs(y) * 650 * seconds);
      if (pad.cross && step) this.hop(...step);
      if (pad.held(PAD.A) !== this.pointer.down) this.press(pad.held(PAD.A));
      if (pad.pressed(PAD.START)) this.pulse(KEY.ENTER);
      if (no) this.goBack();
    }
    return pad;
  }

  // Which buttons there are now.
  showButtons(mode) {
    this.stale = false;
    const { touch } = this;
    const drives = mode === MODE.DRIVE;
    document.body.classList.toggle('drives', drives || mode === MODE.FILM || mode === MODE.WAIT);
    $('corner').hidden = mode === MODE.FILM || mode === MODE.WAIT;
    $('back').hidden = $('pause').hidden = $('camera').hidden = $('drive').hidden = !touch || !drives;
    $('answers').hidden = mode !== MODE.QUESTION || this.input === 'keys';
    $('skip').hidden = mode !== MODE.FILM || !this.settings.get('skipButton');
    $('fps').hidden = !this.settings.get('fps') || !this.race;
    if (mode === MODE.NAME && this.input !== 'keys') this.names.open(this.input === 'pad', this.menu.targets().some(([name]) => name === 'btnCancel'));
    else this.names.close();
    const field = this.menu?.field();
    if (field) field.inputMode = this.input === 'keys' ? 'text' : 'none';
    if (!touch || !drives) this.wheel.release();
    if (mode === MODE.MENU) this.loadAhead();
    this.dirty = true; // the buttons say where the instruments go
  }

  /** While the player is in the menu: what every race needs. Not earlier: the film at the start needs the line. */
  loadAhead() {
    if (this.ahead || navigator.connection?.saveData) return;
    this.ahead = true;
    this.files.group(['voices']).then(() => this.files.group(['race'])).then(() => this.loadProgram()).catch(() => { this.ahead = false; }); // when it is needed it is asked again
  }

  countFrames(now) {
    this.pictures = (this.pictures || 0) + (this.race && !this.waiting ? 1 : 0);
    this.countedAt ||= now;
    if (now - this.countedAt < 500) return;
    this.fps = (this.pictures * 1000) / (now - this.countedAt);
    $('fps').textContent = this.race ? `${Math.round(this.fps)} FPS` : '';
    this.pictures = 0;
    this.countedAt = now;
  }

  look(now) {
    if (this.stopped) return;
    requestAnimationFrame((next) => this.look(next));
    const seconds = Math.min(0.25, Math.max(0, (now - (this.lookedAt ?? now)) / 1000));
    this.lookedAt = now;
    try {
      const pad = this.readPad(now, seconds);
      const mode = this.modeNow();
      if (mode !== this.mode) {
        if (this.mode >= 0) this.settlePad();
        if (this.mode === MODE.DRIVE) this.releaseAll();
        this.mode = mode;
        this.stale = true;
      }
      if (this.stale) this.showButtons(mode);
      if (this.dirty) this.layout();
      if (this.race && !this.waiting && this.running) {
        const { race } = this;
        if (mode !== MODE.DRIVE) race.stick(false);
        else if (this.touch && this.input === 'touch') race.stick(true, this.wheel.x, Math.max(0, -this.wheel.y), Math.max(0, this.wheel.y));
        else if (pad && this.input === 'pad') race.stick(true, pad.x, Math.max(0, -pad.drive), Math.max(0, pad.drive));
        else race.stick(false);
        if (!race.frame(seconds)) this.raceOver();
        this.audio.fill();
      }
      if (this.redraws > 0) {
        this.redraws--;
        if (this.race && !this.waiting && (!this.running || mode === MODE.PAUSE || mode === MODE.QUESTION)) this.race.engine._vr_redraw();
      }
      this.countFrames(now);
    } catch (error) {
      this.fail(error);
    }
  }

  notice(text, ms) {
    $('notice').textContent = text;
    $('notice').hidden = false;
    clearTimeout(this.noticeTimer);
    this.noticeTimer = setTimeout(() => { $('notice').hidden = true; }, ms);
  }

  fail(error) {
    if (this.stopped) return;
    console.error(error);
    this.store();
    this.stopped = true;
    this.audio.pause(true);
    problem(`${t('failed')} (${String(error.message || error).split('\n')[0].slice(0, 200)})`, t('restart'), () => location.reload());
  }
}

const twoPictures = () => new Promise((done) => { requestAnimationFrame(() => requestAnimationFrame(done)); });

let busyUntil = 0;
/** The server refuses requests: say so under the bar for this long. */
export function showBusy(ms) { busyUntil = performance.now() + ms; }

export function showProgress(part) {
  $('loading').hidden = false;
  $('loading-text').textContent = performance.now() < busyUntil ? t('busy') : `${t('loading')} ${Math.round(part * 100)}%`;
  $('loading-bar').firstElementChild.style.width = `${part * 100}%`;
}

export function problem(text, action, handler) {
  const box = $('problem');
  const line = document.createElement('p');
  line.textContent = text;
  box.replaceChildren(line);
  if (action) {
    const button = document.createElement('button');
    button.type = 'button';
    button.textContent = action;
    button.addEventListener('click', () => {
      box.hidden = true;
      handler();
    });
    box.append(button);
  }
  box.hidden = false;
  box.querySelector('button')?.focus();
}
