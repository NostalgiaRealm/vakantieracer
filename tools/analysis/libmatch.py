#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (C) 2026 The vakantieracer contributors
# Additional attribution term under GPL section 7(b): see NOTICE.md
"""libmatch.py: find the modules of a COFF library (VC 5.0's LIBC.LIB, ...) in a game's .text.

usage: libmatch.py PROG LIB [-v] [--tsv FILE]

A library module is linked whole, so each code section of a member is searched for as one
block: the bytes must be equal everywhere except the 4 bytes of each relocation. A match
must also be unique in .text, and blocks under 8 bytes are left out (too short to place).
A block found more than once (a small wrapper like operator delete, which the game's own code
can equal) is taken in a second pass when exactly one of its hits lies in a gap the unique
matches leave inside the library's range, on a 16-byte boundary, and its calls reach the
functions the first pass placed under those names (atoi and operator delete are both
`push [esp+4]; call x; add esp, 4; ret`).
Prints each match and, at the end, the count and bytes. --tsv writes
'address<TAB>size<TAB>member<TAB>function names' rows.
"""
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import coff                 # noqa: E402
from pe import PE           # noqa: E402

MIN = 8


def blocks(libpath):
    """Every code section of every member: (member, section name, bytes, reloc mask, function
    names, [(offset, symbol name) of each rel32 relocation]). A block starts at its first function:
    strchr.obj and exsup3.obj have other bytes in front of it."""
    for member, data in coff.lib_members(open(libpath, 'rb').read()):
        try:
            ob = coff.Obj(data)
        except ValueError:
            continue
        funcs = ob.functions()
        for k, sec in enumerate(ob.sections):
            if not sec or not sec.code or len(sec.data) < MIN:
                continue
            start = min((f[2] for f in funcs if f[1] == k), default=0)
            data = sec.data[start:]
            mask = bytearray(len(data))
            calls = []
            for off, si, typ in sec.relocs:
                if (off := off - start) < 0:
                    continue
                for j in range(4):
                    if off + j < len(mask):
                        mask[off + j] = 1
                if typ == coff.REL_REL32:
                    calls.append((off, ob.symbols[si].name))
            names = [f[0] for f in funcs if f[1] == k]
            yield member, sec.name, bytes(data), bytes(mask), names, calls


def anchor(buf, mask):
    """The longest run of unmasked bytes (where to search from) as (offset, length)."""
    best, start = (0, 0), None
    for i in range(len(buf) + 1):
        if i < len(buf) and not mask[i]:
            start = i if start is None else start
        elif start is not None:
            if i - start > best[1]:
                best = (start, i - start)
            start = None
    return best


def find(text, buf, mask):
    off, n = anchor(buf, mask)
    if n < 6:
        return []
    key = buf[off:off + min(n, 32)]
    hits = []
    for m in re.finditer(re.escape(key), text):
        s = m.start() - off
        if s < 0 or s + len(buf) > len(text):
            continue
        cand = text[s:s + len(buf)]
        if all(mask[i] or cand[i] == buf[i] for i in range(len(buf))):
            hits.append(s)
    return hits


def match(prog, libpath):
    img = PE(prog)
    _, tva, _, rp, rs = img.section('.text')
    text = img.raw[rp:rp + rs]
    found, multi = [], []
    for member, sname, buf, mask, names, calls in blocks(libpath):
        hits = find(text, buf, mask)
        if len(hits) == 1:
            found.append((tva + hits[0], len(buf), member, names, calls))
        elif hits:
            multi.append(([tva + h for h in hits], len(buf), member, names, calls))
    found.sort()
    # the libraries are linked after the game's own objects, as one block: a lone hit far before
    # the next one is a short game function that happens to equal a library one (spel.dat
    # 0x448d70 = stdexcpt.obj's 32-byte exception::exception)
    while len(found) > 1 and found[1][0] - found[0][0] > 0x4000:
        found.pop(0)
    if found:
        lo, hi = found[0][0], found[-1][0] + found[-1][1]

        def call_target(a, off):
            rel = int.from_bytes(text[a - tva + off:a - tva + off + 4], 'little', signed=True)
            return a + off + 4 + rel

        # When several library members have the exact same bytes (e.g. operator new and _iswupper
        # are both `push 1; push [esp+8]; call X; pop ecx; pop ecx; ret`), pick the one whose call
        # targets match the symbols already placed unambiguously.
        by_addr = {}
        for f in found:
            by_addr.setdefault(f[0], []).append(f)
        addr_names = {a: set(cands[0][3]) for a, cands in by_addr.items() if len(cands) == 1}
        placed = {nm: a for a, nms in addr_names.items() for nm in nms}

        def call_score(f):
            a, _, _, _, calls = f
            bad = good = 0
            for off, sym in calls:
                target = call_target(a, off)
                if target in addr_names:
                    if sym in addr_names[target]:
                        good += 1
                    else:
                        bad += 1
                elif sym in placed and placed[sym] != target:
                    bad += 1
            return (bad, -good)

        for _ in range(4):
            changed = False
            for a, cands in by_addr.items():
                if len(cands) <= 1 or a in addr_names:
                    continue
                scored = sorted((call_score(c), i, c) for i, c in enumerate(cands))
                if scored[0][0] < scored[1][0]:
                    winner = scored[0][2]
                    by_addr[a] = [winner]
                    addr_names[a] = set(winner[3])
                    for nm in winner[3]:
                        placed[nm] = a
                    changed = True
            if not changed:
                break
        found = [c for a in sorted(by_addr) for c in by_addr[a]]

        def free(a, n):
            return all(a + n <= f[0] or a >= f[0] + f[1] for f in found)
        placed = {nm: f[0] for f in found for nm in f[3]}

        def calls_ok(a, calls):
            for off, sym in calls:
                target = call_target(a, off)
                if placed.get(sym, target) != target:
                    return False
            return True
        extra = []
        for hits, n, member, names, calls in multi:
            inside = [a for a in hits if lo <= a < hi and a % 16 == 0 and free(a, n)
                      and calls_ok(a, calls)]
            if len(inside) == 1:
                extra.append((inside[0], n, member, names, calls))
        found = sorted(found + extra)
    # two members can claim overlapping bytes (one a copy of the other): keep the first
    out, last = [], 0
    for a, n, member, names, _ in found:
        if a >= last:
            out.append((a, n, member, names))
            last = a + n
    return out


def main():
    if len(sys.argv) < 3:
        print(__doc__)
        return 2
    prog, lib = sys.argv[1], sys.argv[2]
    found = match(prog, lib)
    for a, n, member, names in found:
        if '-v' in sys.argv:
            print('0x%06x %6d  %-40s %s' % (a, n, os.path.basename(member.replace('\\', '/')), ' '.join(names)))
    if '--tsv' in sys.argv:
        with open(sys.argv[sys.argv.index('--tsv') + 1], 'w') as f:
            for a, n, member, names in found:
                f.write('0x%06x\t%d\t%s\t%s\n' % (a, n, os.path.basename(member.replace('\\', '/')), ' '.join(names)))
    print('%s: found %d (%d bytes)%s' % (os.path.basename(lib), len(found), sum(f[1] for f in found),
          ', 0x%06x-0x%06x' % (found[0][0], found[-1][0] + found[-1][1]) if found else ''))


if __name__ == '__main__':
    sys.exit(main())
