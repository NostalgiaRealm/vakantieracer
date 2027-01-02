#!/usr/bin/env python3
# Finds the functions of spel.dat that another edition has in another form, and prints what is not the same in them.
#   uv run --no-project --with capstone,pefile tools/compare-editions.py OUR_SPEL.DAT OTHER_SPEL.DAT OUT.txt
# Addresses are left out of the comparison; numbers, offsets in objects and the order of the code are not.
import bisect, collections, csv, pathlib, re, struct, sys
import capstone, pefile

root = pathlib.Path(__file__).resolve().parent.parent

def load(path):
    pe = pefile.PE(path)
    text = pe.sections[0]
    return pe.OPTIONAL_HEADER.ImageBase + text.VirtualAddress, text.get_data()[:text.Misc_VirtualSize], \
        pe.OPTIONAL_HEADER.ImageBase, pe.OPTIONAL_HEADER.SizeOfImage, pe

md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
md.detail = True
base, ours, image, size, our_pe = load(sys.argv[1])
other_base, other, other_image, other_size, other_pe = load(sys.argv[2])
rows = []
for row in csv.DictReader((l for l in open(root / 'data/spel.csv') if l[0] != '#'), delimiter='|'):
    address = int(row['address'], 16)
    if base <= address < base + len(ours):
        rows.append((address, row['symbol'] + ' ' + row['near']))
rows = sorted(dict(rows).items())

def pattern(address, end):
    parts, text = [], []
    for i in md.disasm(ours[address - base:end - base], address):
        raw = bytes(i.bytes)
        wild = set()
        if i.group(capstone.CS_GRP_CALL) or i.group(capstone.CS_GRP_JUMP):
            if i.imm_size == 4 and not address <= i.operands[0].imm < end:
                wild |= set(range(i.imm_offset, i.imm_offset + 4))
        for offset, width in ((i.disp_offset, i.disp_size), (i.imm_offset, i.imm_size)):
            if width == 4 and offset and image <= int.from_bytes(raw[offset:offset + 4], 'little') < image + size:
                wild |= set(range(offset, offset + 4))
        parts.append(b''.join(b'[\\s\\S]' if k in wild else re.escape(raw[k:k + 1]) for k in range(len(raw))))
    return parts

place, found, changed = 0, [], []
for n, (address, name) in enumerate(rows):
    end = rows[n + 1][0] if n + 1 < len(rows) else base + len(ours)
    code = ours[address - base:end - base].rstrip(b'\x90\xcc')
    parts = pattern(address, address + len(code))
    if not parts:
        continue
    match = re.compile(b''.join(parts)).search(other, place, place + 0x8000)
    if match and (len(parts) > 5 or match.start() - place < 64):
        found.append((address, match.start()))
        place = match.end()
    else:
        changed.append((n, address, address + len(code), name, place))
print(len(rows), 'functions,', len(found), 'the same,', len(changed), 'changed')

# What a piece of code is about: numbers, offsets in objects, texts, floats and how often it calls.
def facts(pe, data, start, at, end):
    low, high = pe.OPTIONAL_HEADER.ImageBase, pe.OPTIONAL_HEADER.ImageBase + pe.OPTIONAL_HEADER.SizeOfImage
    result = collections.Counter()
    for i in md.disasm(data[at:end], start + at):
        if i.group(capstone.CS_GRP_JUMP) or i.mnemonic == 'nop':
            continue
        if i.mnemonic == 'call':
            result['call'] += 1
            continue
        for o in i.operands:
            value = o.imm if o.type == capstone.x86.X86_OP_IMM else o.mem.disp if o.type == capstone.x86.X86_OP_MEM else None
            if value is None:
                continue
            if low <= value < high:
                raw = pe.get_data(value - low, 200)
                text = raw.split(b'\0')[0]
                if i.mnemonic[0] == 'f' and i.mnemonic != 'fld' or 'fld' == i.mnemonic:
                    section = next((x.Name[:6] for x in pe.sections if x.contains_rva(value - low)), b'')
                    result['float ' + (struct.pack('<4s', raw[:4]).hex() if section == b'.rdata' else 'variable')] += 1
                elif len(text) > 2 and all(31 < c < 127 or c == 10 for c in text):
                    result['text ' + text.decode()[:90]] += 1
            elif o.type == capstone.x86.X86_OP_IMM:
                if i.mnemonic not in ('add', 'sub') or i.operands[0].type != capstone.x86.X86_OP_REG or i.reg_name(i.operands[0].reg) != 'esp':
                    result['number %d' % value] += 1
            elif i.reg_name(o.mem.base) not in ('esp', 'ebp') and value:
                result['offset 0x%x' % (value & 0xffffffff)] += 1
    return result

groups = []
for item in changed:
    if groups and groups[-1][-1][0] == item[0] - 1:
        groups[-1].append(item)
    else:
        groups.append([item])
starts = sorted(at for _, at in found)
count = 0
with open(sys.argv[3], 'w') as out:
    for group in groups:
        first, last = group[0][1], group[-1][2]
        k = bisect.bisect_left(starts, group[0][4])
        stop = starts[k] if k < len(starts) else len(other)
        a = facts(our_pe, ours, base, first - base, last - base)
        b = facts(other_pe, other, other_base, group[0][4], stop)
        gone = {k: v for k, v in (a - b).items()}
        new = {k: v for k, v in (b - a).items()}
        if gone or new:
            count += 1
            out.write(f"\n=== {' '.join('0x%08x' % g[1] for g in group)} {group[0][3].strip()}; other 0x{other_base + group[0][4]:08x}-0x{other_base + stop:08x}\n  ours:  {gone}\n  other: {new}\n")
print(count, 'of', len(groups), 'places have other facts')
