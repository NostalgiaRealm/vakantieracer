#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Writes the forms in a Menu.exe as JSON, with their pictures, sounds and fonts apart.

  uv run --no-project --with pefile tools/menu-forms.py MENU.EXE OUT

OUT/forms.json: {"TFRMGARAGE": {c: class, n: name, p: [[property, value]...], k: [children]}}
A value is a number, string or boolean, {"i": identifier}, {"s": [set]}, {"l": [list]} or {"b": file in OUT}.
Equal pictures are written once, under their hash.
"""
import hashlib
import json
import pathlib
import sys

sys.path.insert(0, str(pathlib.Path(__file__).parent / 'research'))
import dfm  # noqa: E402


def payload(raw):
    """The file inside a binary property: Delphi puts a class name and sizes in front."""
    for mark in (b'BM', b'RIFF', b'\0\1\0\0\0'):
        at = raw.find(mark, 0, 24)
        if at >= 0:
            return raw[at:]
    return raw if len(raw) > 4 else b''


def value(s, out):
    kind = s.d[s.o]
    if kind == 10:
        s.u8()
        raw = payload(s.take(s.unpack('I')))
        if not raw:
            return None
        name = hashlib.sha256(raw).hexdigest()[:16]
        (out / name).write_bytes(raw)
        return {'b': name}
    if kind == 1:
        s.u8()
        items = []
        while s.d[s.o]:
            items.append(value(s, out))
        s.o += 1
        return {'l': items}
    if kind in (6, 12):
        s.u8()
        return s.sstr() if kind == 6 else s.take(s.unpack('I')).decode('cp1252')
    if kind == 11:
        s.u8()
        items = []
        while item := s.sstr():
            items.append(item)
        return {'s': items}
    if kind == 7:
        s.u8()
        return {'i': s.sstr()}
    if kind in (8, 9):
        s.u8()
        return kind == 9
    if kind in (2, 3, 4):
        return int(dfm.value(s, ''))
    raise ValueError(f'value type {kind} at {s.o:#x}')


def component(s, out):
    node = {}
    if s.d[s.o] & 0xf0 == 0xf0:
        flags = s.u8() & 15
        if flags & 2:
            dfm.value(s, '')
        if flags & 1:
            node['h'] = 1
    node['c'], node['n'] = s.sstr(), s.sstr()
    node['p'] = []
    while s.d[s.o]:
        name = s.sstr()
        node['p'].append([name, value(s, out)])
    s.o += 1
    node['k'] = []
    while s.d[s.o]:
        node['k'].append(component(s, out))
    s.o += 1
    return node


def main(exe, out):
    out = pathlib.Path(out)
    out.mkdir(parents=True, exist_ok=True)
    forms = {}
    for name, data in dfm.forms(exe):
        s = dfm.Stream(data)
        s.o = 4
        forms[name] = component(s, out)
        assert s.o == len(data), f'{name}: {len(data) - s.o} bytes left'
    (out / 'forms.json').write_text(json.dumps(forms, separators=(',', ':'), ensure_ascii=False))
    files = [f for f in out.iterdir() if f.name != 'forms.json']
    print(f'{len(forms)} forms, {len(files)} pictures and sounds, {sum(f.stat().st_size for f in files)} bytes')


if __name__ == '__main__':
    main(*sys.argv[1:])
