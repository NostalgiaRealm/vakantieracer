// SPDX-License-Identifier: GPL-3.0-or-later
// A TrueType font carries the line height (VDMX) and the letter widths (hdmx) that Windows uses at each size in
// pixels. With them text breaks and sits where the original put it. Sizes that are not in the tables give null.
export function gdiFont(bytes) {
  const view = new DataView(bytes.buffer, bytes.byteOffset, bytes.byteLength);
  const tables = {};
  for (let i = 0, n = view.getUint16(4); i < n; i++) {
    const at = 12 + i * 16;
    tables[String.fromCharCode(...bytes.subarray(at, at + 4))] = view.getUint32(at + 8);
  }
  const { cmap, hdmx, VDMX } = tables;
  if (!cmap || !hdmx || !VDMX) return () => null;

  const glyphs = new Map();
  for (let i = 0, n = view.getUint16(cmap + 2); i < n; i++) {
    const at = cmap + view.getUint32(cmap + 4 + i * 8 + 4);
    if (view.getUint16(cmap + 4 + i * 8) !== 3 || view.getUint16(at) !== 4) continue;
    const segments = view.getUint16(at + 6) / 2;
    const end = at + 14, start = end + segments * 2 + 2, delta = start + segments * 2, range = delta + segments * 2;
    for (let s = 0; s < segments; s++) {
      const from = range + s * 2, offset = view.getUint16(from);
      for (let c = view.getUint16(start + s * 2); c <= view.getUint16(end + s * 2) && c < 0xffff; c++) {
        let glyph = c;
        if (offset) { glyph = view.getUint16(from + offset + (c - view.getUint16(start + s * 2)) * 2); if (!glyph) continue; }
        glyphs.set(c, (glyph + view.getUint16(delta + s * 2)) & 0xffff);
      }
    }
  }
  const sizes = new Map();
  const record = view.getUint32(hdmx + 4);
  for (let i = 0, n = view.getUint16(hdmx + 2); i < n; i++) sizes.set(bytes[hdmx + 8 + i * record], hdmx + 8 + i * record + 2);
  // the first ratio is that of square pixels
  const group = VDMX + view.getUint16(VDMX + 6 + view.getUint16(VDMX + 4) * 4);
  const heights = new Map();
  for (let i = 0, n = view.getUint16(group); i < n; i++) {
    const at = group + 4 + i * 6;
    heights.set(view.getUint16(at), [view.getInt16(at + 2), -view.getInt16(at + 4)]);
  }
  return (size) => {
    const widths = sizes.get(size), height = heights.get(size);
    return widths && height ? { ascent: height[0], descent: height[1],
      width: (text) => [...text].reduce((sum, c) => sum + bytes[widths + (glyphs.get(c.codePointAt(0)) || 0)], 0) } : null;
  };
}
