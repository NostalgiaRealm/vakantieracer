// SPDX-License-Identifier: GPL-3.0-or-later
// What the player chose in the port's own settings. The game's own options are in its menu.
export const SCALE_MIN = 25;
export const SCALE_MAX = 500;
export const SCALE_STEP = 25; // 20 stops
export const MSAA_LEVELS = [0, 2, 4, 8];
export const RESOLUTIONS = ['auto', '360', '480', '600', '720', '900', '1080', '1440'];
const KEY = 'vakantieracer:settings';

const DEFAULTS = {
  resolution: 'auto', scale: 100, msaa: 0, fps: false, fullscreen: false,
  volume: 100, mute: false, touch: 'auto', deadzone: 15, skipButton: true, touchCursor: true, touchTaught: false, developer: false, edition: null,
};

/** GPU memory for the picture's own buffers: more could make the browser drop the whole context. */
export function memoryBudget() {
  return (matchMedia('(pointer: coarse)').matches ? 320 : 1024) * 1024 * 1024;
}

const isValid = {
  resolution: (v) => RESOLUTIONS.includes(v),
  scale: (v) => Number.isInteger(v / SCALE_STEP) && v >= SCALE_MIN && v <= SCALE_MAX,
  msaa: (v) => MSAA_LEVELS.includes(v),
  touch: (v) => ['auto', 'on', 'off'].includes(v),
  volume: (v) => v >= 0 && v <= 100,
  deadzone: (v) => v >= 0 && v <= 50,
};

export class Settings {
  constructor() {
    this.values = { ...DEFAULTS };
    this.listeners = new Set();
    this.keeps = true;
    try {
      const saved = JSON.parse(localStorage.getItem(KEY) || '{}');
      for (const key of Object.keys(DEFAULTS)) {
        const v = saved[key];
        const plain = DEFAULTS[key] === null ? typeof v === 'string' : typeof v === typeof DEFAULTS[key];
        if (plain && (!isValid[key] || isValid[key](v))) this.values[key] = v;
      }
      localStorage.setItem(KEY, JSON.stringify(this.values));
    } catch {
      this.keeps = false; // no storage: this session only
    }
  }

  get(key) { return this.values[key]; }

  set(key, value) {
    if (this.values[key] === value) return;
    this.values[key] = value;
    try {
      localStorage.setItem(KEY, JSON.stringify(this.values));
    } catch { /* as above */ }
    for (const listener of this.listeners) listener(key, value);
  }

  /**
   * The size of the picture in pixels, for a page of w by h at 1x, and the samples of each.
   * limits: { size, samples, memory } of the graphics card.
   */
  renderSize(w, h, limits) {
    const { resolution, scale, msaa } = this.values;
    if (resolution !== 'auto') {
      w = (Number(resolution) * w) / h;
      h = Number(resolution);
    }
    const asked = scale / 100;
    let factor = Math.min(asked, limits.size / w, limits.size / h);
    let reason = factor < asked ? 'size' : null;
    if (w * h * factor * factor * 8 > limits.memory) { // colour and depth, 4 bytes each
      factor = Math.sqrt(limits.memory / (w * h * 8));
      reason = 'memory';
    }
    const width = Math.max(16, Math.round(w * factor));
    const height = Math.max(16, Math.round(h * factor));
    let samples = msaa;
    while (samples && (samples > limits.samples || width * height * (samples * 8 + 4) > limits.memory)) samples = samples > 2 ? samples / 2 : 0;
    return { width, height, samples, asked: msaa, scale: factor, reason };
  }
}
