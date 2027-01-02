// SPDX-License-Identifier: GPL-3.0-or-later
// For the checks: drives the race that runs in the page, faster than real time. Returns what happened.
window.drive = async (most = 400, slice = 60, k = {}) => {
  const { gain = 250, near = 2, far = 5, top = 38, limit = 150, lane = 1, damp = 0.15 } = k;
  const app = vakantieracer, r = app.race, e = r.engine; let back = 0, before = null, slow = 0, t = 0, log = [], stuck = 0;
  const road = (n) => { const at = e._vr_road(n, lane) >> 2; return e.HEAPF32.slice(at, at + 7); };
  const real = app.running; app.running = false; // the page doesn't draw meanwhile
  if (k.win) r.pulse(122);
  while (r.running && t < most && e._vr_state() === 0) {
    for (let i = 0; i < slice && r.running && e._vr_state() === 0; i++, t += 1 / 60) {
      const a = road(near), b = road(far), v = a[1];
      const turn = before === null || Math.abs(a[0] - before) > 200 ? 0 : (a[0] - before) * 60; before = a[0];
      const bend = Math.max(Math.abs(a[0]), Math.abs(b[0]));
      const want = bend > limit ? Math.max(11, top * limit / bend) : 99;
      if (back > 0) { back--; e._vr_stick(true, a[0] > 0 ? 1 : -1, 0, 1); slow = 0; }
      else {
        slow = Math.abs(v) < 1.5 && t > 8 ? slow + 1 : 0;
        if (slow > 60) { back = 150; stuck++; }
        e._vr_stick(true, Math.max(-1, Math.min(1, -(a[0] + turn * damp) / gain)), v < want ? 1 : 0, v > want * 1.25 ? 1 : 0);
      }
      r.frame(1 / 60);
    }
    log.push([Math.round(t), ...Array.from(road(near), (n) => Math.round(n))].join());
    await new Promise((f) => setTimeout(f));
  }
  e._vr_stick(false, 0, 0, 0); app.running = real;
  return { t, stuck, state: r.running && e._vr_state(), log: log.filter((_, i) => i % Math.ceil(log.length / 12) === 0), last: log.at(-1) };
};
