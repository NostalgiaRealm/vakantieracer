// SPDX-License-Identifier: GPL-3.0-or-later
// Runs the menu (build/menu/menu.js, from the game's own Delphi source) on a canvas. This is the Host of port/menu/Vcl.pas.

import { gdiFont } from './gdi-font.js';

// Sizes the original menu was drawn for.
export const WIDTH = 800, HEIGHT = 600;

// A Delphi colour; the negative ones are system colours: window text and window.
const colour = (c) => c < 0 ? ((c & 255) === 8 ? '#000' : '#fff') : `rgb(${c & 255},${c >> 8 & 255},${c >> 16 & 255})`;

/** Plain PCM, 8 or 16 bits; the packer turns the two ADPCM files into that. */
export function readWave(bytes, audio) {
  const v = new DataView(bytes.buffer, bytes.byteOffset, bytes.byteLength);
  let format, data;
  for (let at = 12; at + 8 <= bytes.length;) {
    const name = v.getUint32(at), size = Math.min(v.getUint32(at + 4, true), bytes.length - at - 8);
    if (name === 0x666d7420) format = at + 8; // "fmt "
    if (name === 0x64617461) data = [at + 8, size]; // "data"
    at += 8 + size + (size & 1);
  }
  if (!format || !data || v.getUint16(format, true) !== 1) throw new Error('not a PCM wave');
  const channels = v.getUint16(format + 2, true), wide = v.getUint16(format + 14, true) === 16;
  const count = Math.floor(data[1] / channels / (wide ? 2 : 1));
  const buffer = audio.createBuffer(channels, Math.max(1, count), v.getUint32(format + 4, true));
  for (let c = 0; c < channels; c++) {
    const out = buffer.getChannelData(c);
    for (let i = 0; i < count; i++) {
      const n = i * channels + c;
      out[i] = wide ? v.getInt16(data[0] + n * 2, true) / 32768 : (bytes[data[0] + n] - 128) / 128;
    }
  }
  return buffer;
}

/**
 * files: Map of lower case name → bytes; changed(name) is called for every file the menu writes or removes.
 * start: the function of menu.js. forms, assets: what tools/menu-forms.py made.
 */
export async function runMenu({ start, canvas, overlay, files, forms, assets, audio, output, firstTime, changed, filmURL, filmAgain,
  settings, help, message, error, exit, letters = () => true }) {
  const context = canvas.getContext('2d');
  const playing = new Set(), films = new Set(), waves = new WeakMap();
  const gdi = new Map(); // what Windows makes of the forms' fonts
  let menu, field, edited, asked = 0, over = false;

  const repaint = () => {
    asked = 0;
    if (over) return;
    try { menu.Paint(context, canvas.width / WIDTH); } catch (e) { error(e); }
  };
  const invalidate = () => { if (!asked && !over && menu) asked = requestAnimationFrame(repaint); };
  const call = (name, ...args) => { if (!over) try { menu[name](...args); } catch (e) { error(e); } };

  const host = {
    forms, firstTime, invalidate, error, help, message, settings,
    asset: (name) => assets.get(name),
    has: (name) => files.has(name),
    read: (name) => files.get(name) ?? null,
    write(name, bytes) { files.set(name, bytes); changed(name); },
    remove(name) { files.delete(name); changed(name); },
    list: () => [...files.keys()].sort(),
    // bytes: a wave, or { later } that gives one; then it plays as soon as it is here.
    sound(bytes) {
      if (!bytes.later && !waves.has(bytes)) waves.set(bytes, readWave(bytes, audio));
      const gain = audio.createGain();
      gain.connect(output);
      let source;
      const sound = {
        playing: () => !!source,
        play(loop) {
          sound.stop();
          playing.add(sound);
          if (waves.has(bytes)) { begin(loop); return; }
          const mine = source = { stop() {} };
          const give = (wave) => {
            if (wave && !waves.has(bytes)) waves.set(bytes, readWave(wave, audio));
            if (source !== mine) return;
            if (wave) begin(loop); else sound.stop();
          };
          bytes.later().then(give, () => give(null)); // without its sound the menu goes on
        },
        stop() { const was = source; source = null; playing.delete(sound); was?.stop(); },
        volume(hundredths) { gain.gain.value = hundredths <= -10000 ? 0 : 10 ** (hundredths / 2000); },
      };
      const begin = (loop) => {
        const mine = source = audio.createBufferSource();
        source.buffer = waves.get(bytes);
        source.loop = loop;
        source.connect(gain);
        source.onended = () => { if (source === mine) { source = null; playing.delete(sound); } };
        source.start();
      };
      return sound;
    },
    film(name) {
      const video = document.createElement('video');
      video.playsInline = true;
      video.src = filmURL(name);
      const source = audio.createMediaElementSource(video);
      source.connect(output);
      const film = {
        name,
        play() {
          const lost = () => filmAgain(name).then((url) => { video.onerror = ended; video.src = url; return video.play(); }).catch(ended);
          const ended = () => film.onended?.();
          video.onended = ended;
          video.onerror = lost;
          video.play().catch((e) => { if (e.name !== 'AbortError' && !video.error) ended(); }); // without a film the menu goes on
          const next = () => { if (films.has(film)) { invalidate(); requestAnimationFrame(next); } };
          films.add(film);
          next();
        },
        stop() { video.pause(); },
        pause(on) { if (on) video.pause(); else if (!video.ended) video.play().catch(() => {}); },
        close() { video.pause(); films.delete(film); source.disconnect(); video.removeAttribute('src'); video.load(); },
        // Without a rectangle of its own a film has its own size, as in Windows.
        draw(target, x, y, w, h) { if (video.readyState >= 2) target.drawImage(video, x, y, w || video.videoWidth, h || video.videoHeight); },
      };
      return film;
    },
    font() { /* loaded below, before the first picture */ },
    /** What Windows makes of a font, by its CSS; null: as the browser draws it. */
    metrics(css) {
      const [, size, name] = /^(\d+)px "menu ([^"]+)"/.exec(css) || [];
      return (name && gdi.get(name)?.(Number(size))) || null;
    },
    edit(control) {
      edited = control;
      if (!control) { field?.remove(); field = null; return; }
      if (!field) {
        field = document.createElement('input');
        field.autocomplete = 'off';
        field.spellcheck = false;
        field.inputMode = letters() ? 'text' : 'none'; // the port's own keys on a touch screen
        field.setAttribute('aria-label', control.FHint || 'Name');
        field.oninput = () => call('Typed', control, field.value);
        overlay.append(field);
      }
      const at = control.Origin(), scale = overlay.clientWidth / WIDTH;
      Object.assign(field.style, { position: 'absolute', boxSizing: 'border-box', border: 0, outline: 0, padding: '0 2px',
        left: at.X * scale + 'px', top: at.Y * scale + 'px', width: control.FWidth * scale + 'px',
        height: control.FHeight * scale + 'px', font: control.FFont.CSS().replace(/(\d+)px/, (_, n) => n * scale + 'px'),
        color: colour(control.FFont.FColor), background: colour(control.FColor) });
      field.maxLength = control.FMaxLength > 0 ? control.FMaxLength : 524288;
      if (field.value !== control.FText) field.value = control.FText;
      field.focus({ preventScroll: true });
      if (control.Selected) field.select();
    },
    exit() { finish(); exit(); },
  };

  // Every font the forms carry, under its own name so that a font of the system never comes first.
  const loading = [];
  const look = (node) => {
    const props = Object.fromEntries(node.p);
    if (node.c === 'TDaviEmbeddedFont') {
      const font = new FontFace('menu ' + props.FaceName, assets.get(props.Data.b));
      document.fonts.add(font);
      gdi.set(props.FaceName, gdiFont(assets.get(props.Data.b)));
      loading.push(font.load());
    }
    node.k.forEach(look);
  };
  Object.values(forms).forEach(look);
  await Promise.all(loading);

  function finish() {
    over = true;
    field?.remove();
    for (const sound of [...playing]) sound.stop();
    for (const film of [...films]) film.close();
  }

  menu = start(host);
  invalidate();
  return {
    resized() { if (edited) host.edit(edited); repaint(); },
    targets: () => menu.Targets(),
    key: (code, down) => call('Key', code, down),
    mouse: (kind, x, y) => call('Mouse', kind, x, y),
    save: () => call('Save'),
    field: () => field,
    /** Letters from the page's own keys, at the place of the cursor. */
    insert(text) {
      if (!field || field.value.length - (field.selectionEnd - field.selectionStart) >= field.maxLength) return;
      field.setRangeText(text, field.selectionStart, field.selectionEnd, 'end');
      field.oninput();
    },
    erase() {
      if (!field) return;
      if (field.selectionStart === field.selectionEnd && field.selectionStart) field.selectionStart--;
      field.setRangeText('', field.selectionStart, field.selectionEnd, 'end');
      field.oninput();
    },
    film: () => [...films].at(-1)?.name || null,
    pause(on) { for (const film of films) film.pause(on); },
    finish,
  };
}
