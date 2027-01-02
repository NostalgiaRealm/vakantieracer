// Makes the 16-bit sounds of the game smaller before gzip, without loss (from the Grachten Racer port).
// tools/build-assets.mjs encodes them and the page decodes one when the game reads it.
// The encoded data is as long as the original.

/** 16-bit sound from byte `start` on: how much each sample bends away from the line of the two before it. */
export function encodeSound(data, start, channels) {
  const out = new Uint8Array(data);
  const n = (data.length - start) >> 1;
  const view = new DataView(data.buffer, data.byteOffset, data.length);
  const s = (i) => (i < 0 ? 0 : view.getInt16(start + i * 2, true));
  for (let i = 0; i < n; i++) {
    const bend = ((s(i) - 2 * s(i - channels) + s(i - 2 * channels)) << 16) >> 16;
    const v = (bend << 1) ^ (bend >> 15);
    out[start + i] = v;
    out[start + n + i] = v >> 8;
  }
  return out;
}

export function decodeSound(data, start, channels) {
  const out = new Uint8Array(data);
  const n = (data.length - start) >> 1;
  const samples = new Int16Array(n);
  for (let i = 0; i < n; i++) {
    const v = data[start + i] | (data[start + n + i] << 8);
    const bend = (v >>> 1) ^ -(v & 1);
    samples[i] = bend + 2 * (i >= channels ? samples[i - channels] : 0) - (i >= 2 * channels ? samples[i - 2 * channels] : 0);
    out[start + i * 2] = samples[i];
    out[start + i * 2 + 1] = samples[i] >> 8;
  }
  return out;
}

/** coding: undefined, or [start, channels] of a 16-bit sound. */
export const decode = (data, coding) => (coding ? decodeSound(data, ...coding) : data);
