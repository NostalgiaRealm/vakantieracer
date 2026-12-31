# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (C) 2026 The vakantieracer contributors
# Additional attribution term under GPL section 7(b): see NOTICE.md
"""Write data/spel.csv and data/vracer.csv: every function of the C++ programs.

Usage: .venv/bin/python -I tools/inventory.py [spel|vracer ...]

Columns: address|size|region|hint|symbol|type|near|calls|twin|suggested|purpose
  region   "game", or "library" for Microsoft's runtime, which does not count
  hint     the original source file, where a path string in the program places the function
           (data/spel_source_files.txt)
  symbol, type   the name of a library function, found by comparing Microsoft's libraries
           (tools/analysis/libmatch.py); reccmp reads these to name the calls to it
  near     without a hint: the known files before and after the function. It is in one of those, or in a
           file between them that no path string names
  calls    how many different functions of the game it calls
  twin     the first function with the same code, apart from the addresses in it
  suggested, purpose   from data/spel_names.txt
Exception handling funclets behind the code are left out: they belong to their functions.
Needs orig/ and toolchain/vs6sp3. Menu.exe has its own: tools/delphi/inventory.py.
"""
import re
import sys
from bisect import bisect_right
from concurrent.futures import ProcessPoolExecutor
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'tools' / 'analysis'))
import libmatch  # noqa: E402
from functions import Analyzer  # noqa: E402

LIB = ROOT / 'toolchain' / 'vs6sp3' / 'VC98' / 'LIB'
# library: where the linker put Microsoft's code, behind the game's objects.
# funclets: where the exception handling code starts.
# data: variables of the runtime that the game uses by name.
PROGRAMS = {
    'spel': {'file': 'spel.dat', 'library': 0x4b90d0, 'funclets': 0x4d7d00, 'libs': ['LIBC.LIB', 'LIBCP.LIB']},
    'vracer': {'file': 'VRacer.exe', 'library': 0x4014e0, 'funclets': 0x406000, 'libs': ['LIBC.LIB'],
               'data': [(0x407f44, 4, '_errno')]},
}


def source_files(name):
    path = ROOT / 'data' / f'{name}_source_files.txt'
    text = path.read_text() if path.exists() else ''
    return [(int(a, 16), int(b, 16), f) for a, b, f in re.findall(r'^(0x\w+)-(0x\w+)\t(\S+)', text, re.M)]


def known_names(name):
    path = ROOT / 'data' / f'{name}_names.txt'
    lines = path.read_text().splitlines() if path.exists() else []
    return {int(address, 16): (suggested, purpose)
            for address, suggested, _, purpose in (line.split('|') for line in lines if line[:1] not in ('', '#'))}


def shape(analyzer, start, size):
    """(the code of a function with its addresses left out, the functions it calls)."""
    out, calls, at = [], set(), start
    while at < start + size and (ins := analyzer.insn(at)) is not None:
        text = f'{ins.mnemonic} {ins.op_str}'
        if ins.mnemonic == 'call' or ins.mnemonic[0] == 'j':
            if m := re.fullmatch(r'0x([0-9a-f]+)', ins.op_str):
                target = int(m[1], 16)
                inside = start <= target < start + size
                text = f'{ins.mnemonic} {target - start if inside else "function"}'
                if not inside:
                    calls.add(target)
        out.append(re.sub(r'0x[4-9a-f][0-9a-f]{5}\b', 'address', text))
        at += ins.size
    return '\n'.join(out), calls


def inventory(name):
    conf = PROGRAMS[name]
    image = str(ROOT / 'orig' / conf['file'])
    symbols = {}
    for lib in conf['libs']:
        for addr, size, _, names in libmatch.match(image, str(LIB / lib)):
            if addr >= conf['library'] and names:
                symbols.setdefault(addr, (size, names[0]))
    # The library's sizes and starts are exact, so they replace what following the code found.
    analyzer = Analyzer(image)
    found = {a: e - a for a, e in analyzer.run([]).items() if a < conf['funclets']}
    exact = sorted(symbols)
    funcs = {}
    for a, size in found.items():
        i = bisect_right(exact, a) - 1
        # What runs on into a library function is the bytes in front of it, such as the tag of exsup3.obj.
        if (i < 0 or a >= exact[i] + symbols[exact[i]][0]) and not any(a < b < a + size for b in exact[i + 1:i + 2]):
            funcs[a] = size
    funcs.update({a: s for a, (s, _) in symbols.items() if a < conf['funclets']})

    known, first = known_names(name), {}
    if missing := [f'{a:08x}' for a in known if a not in funcs or a >= conf['library']]:
        sys.exit(f'data/{name}_names.txt: not a function of the game: {", ".join(missing)}')
    files, rows, count = source_files(name), [], {'game': [0, 0], 'library': [0, 0]}
    for a in sorted(funcs):
        region = 'game' if a < conf['library'] else 'library'
        hint = next((f for lo, hi, f in reversed(files) if lo <= a <= hi), '') if region == 'game' else ''
        symbol = symbols.get(a, (0, ''))[1] if region == 'library' else ''
        extra = ''
        if region == 'game':
            code, calls = shape(analyzer, a, funcs[a])
            twin = first.setdefault(code, a)
            near = '' if hint or not files else '-'.join(
                [*(f for _, hi, f in files[::-1] if hi < a), ''][:1] + [*(f for lo, _, f in files if lo > a), ''][:1])
            extra = '|'.join([near, str(len({c for c in calls if c < conf['library']})),
                              f'{twin:08x}' if twin != a else '', *known.get(a, ('', ''))])
        else:
            extra = '||||'
        rows.append(f'{a:08x}|{funcs[a]}|{region}|{hint}|{symbol}|{"library" if symbol else ""}|{extra}')
        count[region][0] += 1
        count[region][1] += funcs[a]
    rows += [f'{a:08x}|{size}|library||{symbol}|global|||||' for a, size, symbol in conf.get('data', [])]
    out = ROOT / 'data' / f'{name}.csv'
    out.write_text('# Generated by tools/inventory.py. Do not edit by hand.\n'
                   'address|size|region|hint|symbol|type|near|calls|twin|suggested|purpose\n' + '\n'.join(rows) + '\n')
    return (f'{name}: {count["game"][0]} game functions, {count["game"][1]} bytes; '
          f'{count["library"][0]} library functions, {len(symbols)} of them named')


if __name__ == '__main__':
    with ProcessPoolExecutor() as pool:
        print(*pool.map(inventory, sys.argv[1:] or PROGRAMS), sep='\n')
