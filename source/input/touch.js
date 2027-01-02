// The buttons on the screen. The steering wheel, its picture and how it reads a finger come from
// RedCat SuperKarts and A2 Racer 4 (source/input/touch.js there).
export function axisDeadzone(value, deadzone) {
  if (!Number.isFinite(value)) return 0;
  const size = Math.min(1, Math.abs(value));
  return size <= deadzone ? 0 : (Math.sign(value) * (size - deadzone)) / (1 - deadzone);
}

const DEADZONE = 0.1;
const STEER_SENSITIVITY = 0.2;
const DRIVE_SENSITIVITY = 0.65;

/** Where the finger is on the wheel: x to the right, y down, as on a joystick. */
export function wheelInput(clientX, clientY, { left, top, width, height }) {
  if (!(width > 0 && height > 0)) return { x: 0, y: 0 };
  const factor = (value, sensitivity) => Math.max(-1, Math.min(1, axisDeadzone(value, DEADZONE) / (1 - sensitivity)));
  return { x: factor(((clientX - left) / width) * 2 - 1, STEER_SENSITIVITY), y: factor(((clientY - top) / height) * 2 - 1, DRIVE_SENSITIVITY) };
}

/** press(true) at the first finger on it, press(false) when the last one is gone. */
export function bindHold(element, press) {
  const fingers = new Set();
  const end = (e) => {
    if (!fingers.delete(e.pointerId) || fingers.size) return;
    element.classList.remove('held');
    press(false);
  };
  element.addEventListener('pointerdown', (e) => {
    if (e.pointerType === 'mouse' && e.button !== 0) return;
    e.preventDefault();
    if (fingers.size === 0) {
      element.classList.add('held');
      press(true);
    }
    fingers.add(e.pointerId);
    element.setPointerCapture(e.pointerId);
  });
  for (const type of ['pointerup', 'pointercancel', 'lostpointercapture']) element.addEventListener(type, end);
  element.addEventListener('contextmenu', (e) => e.preventDefault());
  return () => {
    if (!fingers.size) return;
    fingers.clear();
    element.classList.remove('held');
    press(false);
  };
}

export class Wheel {
  constructor(element) {
    this.element = element;
    this.finger = null;
    this.x = 0;
    this.y = 0;
    element.addEventListener('pointerdown', (e) => {
      if (this.finger !== null || (e.pointerType === 'mouse' && e.button !== 0)) return;
      e.preventDefault();
      this.finger = e.pointerId;
      element.setPointerCapture(e.pointerId);
      this.follow(e);
    });
    element.addEventListener('pointermove', (e) => {
      if (e.pointerId !== this.finger) return;
      e.preventDefault();
      this.follow(e);
    });
    for (const type of ['pointerup', 'pointercancel', 'lostpointercapture']) {
      element.addEventListener(type, (e) => { if (e.pointerId === this.finger) this.release(); });
    }
    element.addEventListener('contextmenu', (e) => e.preventDefault());
  }

  get held() { return this.finger !== null; }

  follow(e) { this.set(wheelInput(e.clientX, e.clientY, this.element.getBoundingClientRect())); }

  set({ x, y }) {
    this.x = x;
    this.y = y;
    this.element.style.setProperty('--turn', `${x * 90}deg`);
    this.element.dataset.drive = y < 0 ? 'forward' : y > 0 ? 'reverse' : '';
    this.element.classList.toggle('held', this.held);
  }

  release() {
    this.finger = null;
    this.set({ x: 0, y: 0 });
  }
}
