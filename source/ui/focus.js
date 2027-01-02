// Moves through a panel with a controller: up and down between rows, left and right in one.
const rowsOf = (root) => [...root.querySelectorAll('button, select, input, summary')].filter((e) => e.offsetParent !== null && !e.disabled);

export function change(element, direction) {
  if (element.tagName === 'SELECT') {
    const next = Math.max(0, Math.min(element.options.length - 1, element.selectedIndex + direction));
    if (next === element.selectedIndex) return;
    element.selectedIndex = next;
    element.dispatchEvent(new Event('change', { bubbles: true }));
  } else if (element.type === 'range') {
    if (direction > 0) element.stepUp();
    else element.stepDown();
    element.dispatchEvent(new Event('input', { bubbles: true }));
  }
}

/** By place on the page, for grids of buttons. */
export function moveFocus(root, dx, dy) {
  const all = rowsOf(root);
  const from = all.includes(document.activeElement) ? document.activeElement : null;
  if (!from) return all[0]?.focus();
  const middle = (e) => {
    const r = e.getBoundingClientRect();
    return [r.left + r.width / 2, r.top + r.height / 2];
  };
  const [x, y] = middle(from);
  let best = null;
  let least = Infinity;
  for (const e of all) {
    const [ex, ey] = middle(e);
    const along = dx ? (ex - x) * dx : (ey - y) * dy;
    if (e === from || along < 4) continue;
    const across = Math.abs(dx ? ey - y : ex - x);
    const distance = along + across * 3;
    if (distance < least) [best, least] = [e, distance];
  }
  best?.focus();
}

export function moveRow(root, direction) {
  const all = rowsOf(root);
  const at = all.indexOf(document.activeElement);
  const next = all[at < 0 ? 0 : (at + direction + all.length) % all.length];
  next?.focus();
  next?.scrollIntoView({ block: 'nearest' });
}

/** A direction that is held repeats. */
export class Repeat {
  constructor() { this.clear(); }

  clear() { Object.assign(this, { x: 0, y: 0, at: 0 }); }

  /** The step to take now: [dx, dy], or null. */
  step(x, y, now) {
    const dx = Math.abs(x) > 0.5 && Math.abs(x) >= Math.abs(y) ? Math.sign(x) : 0;
    const dy = !dx && Math.abs(y) > 0.5 ? Math.sign(y) : 0;
    const same = dx === this.x && dy === this.y;
    if (same && now < this.at) return null;
    this.at = now + (same ? 110 : 380);
    this.x = dx;
    this.y = dy;
    return dx || dy ? [dx, dy] : null;
  }
}
