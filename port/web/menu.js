// SPDX-License-Identifier: GPL-3.0-or-later
// Runs the menu (build/menu/menu.js, from the game's own Delphi source) on a canvas. This is the Host of port/menu/Vcl.pas.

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
export async function runMenu({ start, canvas, overlay, files, forms, assets, audio, output, firstTime, changed, filmURL,
  settings, help, message, error, exit }) {
  const context = canvas.getContext('2d');
  const playing = new Set(), films = new Set(), waves = new WeakMap();
  let menu, field, asked = 0, over = false;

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
    sound(bytes) {
      if (!waves.has(bytes)) waves.set(bytes, readWave(bytes, audio));
      const gain = audio.createGain();
      gain.connect(output);
      let source;
      const sound = {
        playing: () => !!source,
        play(loop) {
          sound.stop();
          const mine = source = audio.createBufferSource();
          source.buffer = waves.get(bytes);
          source.loop = loop;
          source.connect(gain);
          source.onended = () => { if (source === mine) { source = null; playing.delete(sound); } };
          source.start();
          playing.add(sound);
        },
        stop() { const was = source; source = null; playing.delete(sound); was?.stop(); },
        volume(hundredths) { gain.gain.value = hundredths <= -10000 ? 0 : 10 ** (hundredths / 2000); },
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
        play() {
          video.onended = video.onerror = () => film.onended?.();
          video.play().catch(() => film.onended?.()); // without a film the menu goes on
          const next = () => { if (films.has(film)) { invalidate(); requestAnimationFrame(next); } };
          films.add(film);
          next();
        },
        stop() { video.pause(); },
        close() { video.pause(); films.delete(film); source.disconnect(); video.removeAttribute('src'); video.load(); },
        draw(target, x, y, w, h) { if (video.readyState >= 2) target.drawImage(video, x, y, w, h); },
      };
      return film;
    },
    font() { /* loaded below, before the first picture */ },
    edit(control) {
      if (!control) { field?.remove(); field = null; return; }
      if (!field) {
        field = document.createElement('input');
        field.autocomplete = 'off';
        field.spellcheck = false;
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
      loading.push(font.load());
    }
    node.k.forEach(look);
  };
  Object.values(forms).forEach(look);
  await Promise.all(loading);

  const listeners = new AbortController(), { signal } = listeners;
  const mouse = (kind) => (event) => {
    const box = canvas.getBoundingClientRect();
    call('Mouse', kind, Math.floor((event.clientX - box.left) * WIDTH / box.width),
      Math.floor((event.clientY - box.top) * HEIGHT / box.height));
  };
  canvas.addEventListener('pointermove', mouse('move'), { signal });
  canvas.addEventListener('pointerdown', (event) => {
    if (event.button !== 0) return;
    event.preventDefault();
    canvas.setPointerCapture(event.pointerId);
    mouse('move')(event);
    mouse('down')(event);
  }, { signal });
  canvas.addEventListener('pointerup', (event) => { if (event.button === 0) mouse('up')(event); }, { signal });
  canvas.addEventListener('pointerleave', mouse('leave'), { signal });
  const ours = new Set([9, 13, 27, 32, 33, 34, 35, 36, 37, 38, 39, 40]);
  const key = (down) => (event) => {
    if (event.target === field && ![9, 13, 27, 38, 40].includes(event.keyCode)) return;
    if (ours.has(event.keyCode)) event.preventDefault();
    call('Key', event.keyCode, down);
  };
  addEventListener('keydown', key(true), { signal });
  addEventListener('keyup', key(false), { signal });

  function finish() {
    over = true;
    listeners.abort();
    field?.remove();
    for (const sound of [...playing]) sound.stop();
    for (const film of [...films]) film.close();
  }

  menu = start(host);
  invalidate();
  return {
    resized() { if (field) host.edit(menu.Focus()); repaint(); },
    targets: () => menu.Targets(),
    key: (code, down) => call('Key', code, down),
    mouse: (kind, x, y) => call('Mouse', kind, x, y),
    save: () => call('Save'),
    finish,
  };
}
