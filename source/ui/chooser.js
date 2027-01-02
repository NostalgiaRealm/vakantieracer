// SPDX-License-Identifier: GPL-3.0-or-later
// Before the game: which language. The stage of the game's own lottery show, as its film opens: a prize wheel for each
// language, with the name of its show, its car and its title (tools/make-chooser-art.py), and the presenter. The wheel
// that is pointed at turns to the front; the chosen one spins and its car drives up. Added by the port; the originals
// were separate discs. It comes at every start: what was chosen before only has the focus. Mouse, touch, keyboard
// (arrows, Enter) and controller work.
import { t } from '../strings.js';

export function choose(root, editions, preferred) {
  return new Promise((resolve) => {
    root.innerHTML = `<div class="rays"></div><div class="bulbs">${'<i></i>'.repeat(24)}</div><h1></h1><div class="wheels"></div><img class="host" src="assets/chooser/host.webp" alt="" draggable="false">`;
    root.querySelector('h1').textContent = t('chooseVersion');
    root.setAttribute('role', 'dialog');
    root.setAttribute('aria-label', t('chooseVersion'));
    const list = root.querySelector('.wheels');
    let done = false;
    let focus = 0;
    const buttons = editions.map((edition) => {
      const button = document.createElement('button');
      button.type = 'button';
      button.lang = edition.language;
      button.dataset.edition = edition.id;
      button.setAttribute('aria-label', `${edition.title}, ${edition.label}`);
      button.innerHTML = ['wheel', 'car', 'title'].map((part) => `<img class="${part}" src="assets/chooser/${edition.id}-${part}.webp" alt="" draggable="false">`).join('') + '<span></span>';
      button.querySelector('span').textContent = edition.label;
      button.addEventListener('click', () => finish(edition, button));
      list.append(button);
      return button;
    });
    const setFocus = (i) => {
      focus = Math.max(0, Math.min(buttons.length - 1, i));
      buttons[focus].focus({ preventScroll: true });
    };
    // A mouse at rest also enters what appears under it, and must not take the choice from a controller or the
    // keyboard: only one that moved counts.
    let mouse = null;
    buttons.forEach((button, i) => {
      button.addEventListener('pointermove', (e) => {
        const was = mouse;
        mouse = [e.clientX, e.clientY];
        if (was && (was[0] !== mouse[0] || was[1] !== mouse[1]) && focus !== i) setFocus(i);
      });
      button.addEventListener('focus', () => { focus = i; });
    });
    const finish = (edition, button) => {
      if (done) return;
      done = true;
      root.classList.add('away');
      button.classList.add('chosen');
      const still = matchMedia('(prefers-reduced-motion: reduce)').matches;
      setTimeout(() => {
        root.hidden = true;
        root.classList.remove('away');
        root.replaceChildren();
        resolve(edition);
      }, still ? 0 : 800);
    };
    root.onkeydown = (e) => {
      if (['ArrowLeft', 'ArrowUp'].includes(e.key)) setFocus(focus - 1);
      else if (['ArrowRight', 'ArrowDown'].includes(e.key)) setFocus(focus + 1);
      else return;
      e.preventDefault();
    };
    // Only what is newly pressed counts, so that nothing held from before chooses.
    let was = { step: 0, a: true };
    const poll = () => {
      if (done) return;
      const pad = [...(navigator.getGamepads?.() || [])].find((p) => p && p.connected);
      if (pad) {
        const down = (i) => Boolean(pad.buttons[i]?.pressed);
        const [x, y] = [pad.axes[0] || 0, pad.axes[1] || 0];
        const step = down(14) || down(12) || x < -0.5 || y < -0.5 ? -1 : down(15) || down(13) || x > 0.5 || y > 0.5 ? 1 : 0;
        const now = { step, a: down(0) || down(9) };
        if (step && step !== was.step) setFocus(focus + step);
        if (now.a && !was.a) buttons[focus].click();
        was = now;
      }
      requestAnimationFrame(poll);
    };
    root.hidden = false;
    setFocus(Math.max(0, editions.findIndex((e) => e.id === preferred)));
    requestAnimationFrame(poll);
  });
}
