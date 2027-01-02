// SPDX-License-Identifier: GPL-3.0-or-later
// The help of the game: its own texts and pictures (tools/make-help.py), which Windows showed in a window of its own.
import { t } from '../strings.js';
import { change, Repeat } from './focus.js';
import { PAD } from '../input/gamepad.js';

export class Help {
  constructor(root, closed) {
    Object.assign(this, { root, closed, repeat: new Repeat() });
    root.addEventListener('keydown', (e) => {
      if (e.code === 'F9') return; // for the whole page
      e.stopPropagation();
      if (e.code === 'Escape') this.close();
    });
    root.addEventListener('keyup', (e) => e.stopPropagation());
  }

  get isOpen() { return !this.root.hidden; }

  /** pages: what the packer made; context: the number the game asks for. */
  open({ contexts, topics }, context) {
    const { root } = this;
    root.innerHTML = `<header><select aria-label="${t('help')}"></select><button type="button" class="print">${t('print')}</button><button type="button" class="close">${t('close')}</button></header><article tabindex="0"></article>`;
    const list = root.querySelector('select');
    list.append(...topics.map(({ id, title }) => new Option(title, id)));
    const show = () => {
      const { title, html } = topics.find((topic) => topic.id === list.value);
      root.querySelector('article').innerHTML = `<h2></h2>${html}`; // our own file
      root.querySelector('h2').textContent = title;
      root.querySelector('article').scrollTop = 0;
    };
    list.value = contexts[context] || topics[0].id;
    list.addEventListener('change', show);
    root.querySelector('.print').addEventListener('click', () => window.print()); // the page on show, see @media print
    root.querySelector('.close').addEventListener('click', () => this.close());
    show();
    root.hidden = false;
    root.querySelector('article').focus();
  }

  close() {
    if (!this.isOpen) return;
    this.root.hidden = true;
    this.root.replaceChildren();
    this.closed();
  }

  pad(pad, now) {
    if (pad.pressed(PAD.A) || pad.pressed(PAD.B) || pad.pressed(PAD.START)) { this.close(); return; }
    if (pad.pressed(PAD.X)) { window.print(); return; }
    const step = this.repeat.step(pad.x, pad.y, now);
    if (step?.[0]) change(this.root.querySelector('select'), step[0]);
    if (step?.[1]) this.root.querySelector('article').scrollBy(0, step[1] * 80);
  }
}
