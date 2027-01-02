// Controllers. The standard layout: A 0, B 1, X 2, Y 3, LB 4, RB 5, LT 6, RT 7, Back 8, Start 9,
// L3 10, R3 11, D-pad 12 to 15. Others drive with their first two axes and buttons.
import { axisDeadzone } from './touch.js';

export const PAD = { A: 0, B: 1, X: 2, Y: 3, LB: 4, RB: 5, LT: 6, RT: 7, BACK: 8, START: 9, L3: 10, R3: 11, UP: 12, DOWN: 13, LEFT: 14, RIGHT: 15 };

export class Gamepads {
  constructor(deadzone) {
    this.deadzone = deadzone; // gives the setting now
    this.index = null;
    this.before = [];
    this.waits = new Set(); // buttons that count only after they were up
  }

  /** The controller that was used last. */
  find() {
    let pads = [];
    try {
      pads = [...(navigator.getGamepads?.() || [])].filter((p) => p && p.connected);
    } catch { /* not allowed here */ }
    const active = pads.find((p) => p.index !== this.index && (p.buttons.some((b) => b.value > 0.5) || p.axes.slice(0, 2).some((a) => Math.abs(a) > 0.6)));
    const pad = active || pads.find((p) => p.index === this.index) || null;
    if (pad && pad.index !== this.index) {
      this.index = pad.index;
      this.before = [];
    }
    return pad;
  }

  /** null without one; lost is true once, when the one in use went away. */
  read() {
    const had = this.index !== null;
    const pad = this.find();
    if (!pad) {
      this.index = null;
      this.before = [];
      return had ? { lost: true } : null;
    }
    const down = pad.buttons.map((b) => b.value > 0.5);
    const standard = pad.mapping === 'standard';
    const zone = this.deadzone();
    const value = (n) => (standard && pad.buttons[n] ? pad.buttons[n].value : 0);
    for (const n of this.waits) if (!down[n]) this.waits.delete(n);
    const held = (n) => !!down[n] && !this.waits.has(n);
    let x = axisDeadzone(pad.axes[0] || 0, zone);
    let y = axisDeadzone(pad.axes[1] || 0, zone);
    const cross = standard && [PAD.UP, PAD.DOWN, PAD.LEFT, PAD.RIGHT].some(held); // the D-pad
    if (standard) {
      if (held(PAD.LEFT) || held(PAD.RIGHT)) x = Number(held(PAD.RIGHT)) - Number(held(PAD.LEFT));
      if (held(PAD.UP) || held(PAD.DOWN)) y = Number(held(PAD.DOWN)) - Number(held(PAD.UP));
    }
    const pedals = value(PAD.LT) - value(PAD.RT);
    const result = {
      standard, x, y, held, cross,
      rx: standard ? axisDeadzone(pad.axes[2] || 0, zone) : 0, ry: standard ? axisDeadzone(pad.axes[3] || 0, zone) : 0,
      drive: Math.abs(pedals) > 0.05 ? pedals : y,
      pressed: (n) => held(n) && !this.before[n],
      used: down.some(Boolean) || x !== 0 || y !== 0 || (standard && [2, 3].some((n) => Math.abs(pad.axes[n] || 0) > 0.3)) || Math.abs(pedals) > 0.05,
    };
    const before = down;
    queueMicrotask(() => { this.before = before; });
    return result;
  }

  /** What is down now counts only after it went up: on the way to and from another screen. */
  settle() {
    const pad = this.find();
    if (pad) pad.buttons.forEach((b, n) => { if (b.value > 0.5) this.waits.add(n); });
  }
}
