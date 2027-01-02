// SPDX-License-Identifier: GPL-3.0-or-later
// The port's settings, behind the cogwheel. The race stands still while they are open, and every
// change shows at once.
import { t, decimal } from '../strings.js';
import { MSAA_LEVELS, RESOLUTIONS, SCALE_MAX, SCALE_MIN, SCALE_STEP } from '../settings.js';
import { change, moveRow, Repeat } from './focus.js';
import { PAD } from '../input/gamepad.js';

const scaleText = (percent) => `${decimal(percent / 100)}×`;

/** What is drawn now, and why it is less than the player asked. */
export function describe(size, limits) {
  const samples = size.samples ? `MSAA ${size.samples}×` : t('noMsaa');
  const lines = [t('drawnAt', { w: size.width, h: size.height, s: scaleText(Math.round(size.scale * 100)), m: samples })];
  if (size.reason === 'size') lines.push(t('limitSize', { n: limits.size }));
  if (size.reason === 'memory') lines.push(t('limitMemory'));
  if (size.samples < size.asked) lines.push(t('limitSamples', { a: size.asked, b: size.samples ? `${size.samples}×` : t('off').toLowerCase() }));
  return lines.join(' ');
}

const KEYS = () => [
  [t('steer'), '← → ↑ ↓ *', 'L · RT · LT · ✚'],
  [t('turbo'), 'Ctrl *', 'A'],
  [t('handbrake'), 'Alt *', 'B'],
  [t('horn'), '␣ *', 'X'],
  [t('lookBack'), '3', 'RB'],
  [t('camera'), '1 2 4', 'Y'],
  [t('pause'), 'P', 'Start'],
  [t('leave'), 'Esc', `Back · B`],
  [t('choose'), 'Tab · Enter', 'L · ✚ · A'],
  [t('skip'), 'E', 'X'],
  [t('settings'), '⚙', 'L3'],
  [t('hide'), 'F9', `R3 · ${t('hideTouch')}`],
];

export class SettingsPanel {
  /** actions: closed(), otherVersion(), developer: { stages, open(stage, tweak) }. */
  constructor(root, settings, actions) {
    this.root = root;
    this.settings = settings;
    this.actions = actions;
    this.repeat = new Repeat();
    root.addEventListener('keydown', (e) => {
      if (e.code === 'F9') return; // for the whole page
      e.stopPropagation();
      if (e.code === 'Escape' && !e.repeat) {
        e.preventDefault();
        this.close();
      }
    });
    root.addEventListener('keyup', (e) => e.stopPropagation());
    root.addEventListener('input', (e) => this.read(e.target));
    root.addEventListener('change', (e) => this.read(e.target));
  }

  get isOpen() { return !this.root.hidden; }

  build() {
    const s = this.settings;
    const select = (key, label, options) => `<label><span>${label}</span><select data-key="${key}">${options.map(([v, text]) => `<option value="${v}"${String(s.get(key)) === String(v) ? ' selected' : ''}>${text}</option>`).join('')}</select></label>`;
    const range = (key, label, min, max, step) => `<label><span>${label}</span><input type="range" data-key="${key}" min="${min}" max="${max}" step="${step}" value="${s.get(key)}"><output data-of="${key}"></output></label>`;
    const check = (key, label) => `<label class="check"><input type="checkbox" data-key="${key}"${s.get(key) ? ' checked' : ''}><span>${label}</span></label>`;
    const page = document.documentElement;
    const canFill = page.requestFullscreen || page.webkitRequestFullscreen;
    this.root.innerHTML = `
      <header><h2>${t('settings')}</h2><button type="button" class="close" data-do="close">${t('close')}</button></header>
      <div class="rows">
      <section><h3>${t('picture')}</h3>
        ${select('resolution', t('resolution'), RESOLUTIONS.map((r) => [r, r === 'auto' ? t('auto') : `${r}p`]))}
        ${range('scale', t('scale'), SCALE_MIN, SCALE_MAX, SCALE_STEP)}
        ${select('msaa', t('msaa'), MSAA_LEVELS.map((n) => [n, n ? `${n}×` : t('off')]))}
        <p class="note" id="drawn" aria-live="polite"></p>
        ${check('fps', t('fps'))}
        ${canFill ? check('fullscreen', t('fullscreen')) : ''}
      </section>
      <section><h3>${t('sound')}</h3>
        ${range('volume', t('volume'), 0, 100, 5)}
        ${check('mute', t('mute'))}
        <h3>${t('controls')}</h3>
        ${select('touch', t('touch'), [['auto', t('automatic')], ['on', t('on')], ['off', t('off')]])}
        ${range('deadzone', t('deadzone'), 0, 50, 5)}
        ${check('touchCursor', t('touchCursor'))}
        ${check('skipButton', t('skipButton'))}
        <details><summary>${t('keys')}</summary><table><tr><th>${t('action')}</th><th>${t('keyboard')}</th><th>${t('controller')}</th></tr>
        ${KEYS().map((row) => `<tr>${row.map((cell) => `<td>${cell}</td>`).join('')}</tr>`).join('')}</table><p class="note">* ${t('keysNote')}</p></details>
      </section>
      <section class="full">
        <button type="button" data-do="other">${t('otherVersion')}</button>
        ${check('developer', t('developer'))}
        <div id="developer"></div>
        <details><summary>${t('about')}</summary><p class="note">${t('aboutText')} <a href="assets/licenses.txt" target="_blank" rel="license">${t('licence')}</a></p></details>
      </section></div>`;
    for (const button of this.root.querySelectorAll('[data-do]')) {
      button.addEventListener('click', () => {
        this.close();
        if (button.dataset.do === 'other') this.actions.otherVersion();
      });
    }
    this.show();
  }

  buildDeveloper() {
    const box = this.root.querySelector('#developer');
    if (!this.settings.get('developer')) {
      box.replaceChildren();
      return;
    }
    if (box.children.length) return;
    const { developer } = this.actions;
    box.innerHTML = `<p class="note">${t('developerNote')}</p>
      <label><span>${t('openStage')}</span><select id="dev-stage">${developer.stages.map((name, i) => `<option value="${i}">${name}</option>`).join('')}</select></label>
      <label class="check"><input type="checkbox" id="dev-tweak"><span>${t('tweak')}</span></label>
      <div class="buttons"><button type="button">${t('play')}</button></div>`;
    box.querySelector('button').addEventListener('click', () => {
      const stage = Number(box.querySelector('#dev-stage').value);
      const tweak = box.querySelector('#dev-tweak').checked;
      this.close();
      developer.open(stage, tweak);
    });
  }

  read(input) {
    const { key } = input.dataset;
    if (!key) return;
    const before = this.settings.get(key);
    this.settings.set(key, input.type === 'checkbox' ? input.checked : typeof before === 'number' ? Number(input.value) : input.value);
    this.show();
  }

  /** drawn: what Settings.renderSize gave. */
  show(drawn = this.drawn, limits = this.limits) {
    this.drawn = drawn;
    this.limits = limits;
    if (!this.root.querySelector('#drawn')) return;
    this.root.querySelector('#drawn').textContent = drawn ? describe(drawn, limits) : '';
    const s = this.settings;
    this.root.querySelector('[data-of=scale]').textContent = scaleText(s.get('scale'));
    this.root.querySelector('[data-of=volume]').textContent = `${s.get('volume')}%`;
    this.root.querySelector('[data-of=deadzone]').textContent = `${s.get('deadzone')}%`;
    for (const input of this.root.querySelectorAll('[data-key]')) { // two of them can be about one thing
      if (input.type === 'checkbox') input.checked = s.get(input.dataset.key);
      else if (input !== document.activeElement) input.value = s.get(input.dataset.key);
    }
    this.buildDeveloper();
  }

  open() {
    if (this.isOpen) return;
    this.root.hidden = false;
    this.build();
    this.repeat.clear();
    this.root.querySelector('select').focus({ preventScroll: true });
  }

  close() {
    if (!this.isOpen) return;
    this.root.hidden = true;
    this.root.replaceChildren();
    this.actions.closed();
  }

  pad(pad, now) {
    if (pad.pressed(PAD.B) || pad.pressed(PAD.L3) || pad.pressed(PAD.START)) {
      this.close();
      return;
    }
    const step = this.repeat.step(pad.x, pad.y, now);
    const at = document.activeElement;
    if (step && step[1]) moveRow(this.root, step[1]);
    else if (step && this.root.contains(at)) change(at, step[0]);
    if (pad.pressed(PAD.A) && this.root.contains(at)) at.click();
  }
}
