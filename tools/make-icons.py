# SPDX-License-Identifier: GPL-3.0-or-later
"""The original icon of VRacer.exe in the formats of the desktop systems: larger by whole pixels, nothing drawn.

  uv run --no-project --with pillow --with pefile python tools/make-icons.py work/discs/nlx/data/VRacer.exe
"""
import io
import struct
import sys
from pathlib import Path

import pefile
from PIL import Image

pe = pefile.PE(sys.argv[1])
kinds = {entry.id: entry for entry in pe.DIRECTORY_ENTRY_RESOURCE.entries}
read = lambda leaf: pe.get_data(leaf.directory.entries[0].data.struct.OffsetToData, leaf.directory.entries[0].data.struct.Size)
pictures = {leaf.id: read(leaf) for leaf in kinds[3].directory.entries}
group = read(kinds[14].directory.entries[0])
count = struct.unpack_from('<H', group, 4)[0]
entries = [struct.unpack_from('<BBBBHHIH', group, 6 + 14 * i) for i in range(count)]
print('in the program:', [(e[0], e[1], e[5]) for e in entries])
ico, offset, body = struct.pack('<HHH', 0, 1, count), 6 + 16 * count, b''
for *head, size, number in entries:
    ico += struct.pack('<BBBBHHII', *head, size, offset + len(body))
    body += pictures[number]
icon = Image.open(io.BytesIO(ico + body))
icon.size = max(icon.info['sizes'])
src = icon.convert('RGBA')
Path('desktop/icons').mkdir(parents=True, exist_ok=True)
big = lambda n: src.resize((n, n), Image.NEAREST if n % src.width == 0 else Image.LANCZOS)
big(512).save('desktop/icons/icon.png', optimize=True)
big(256).save('desktop/icons/icon.ico', sizes=[(32, 32), (48, 48), (64, 64), (128, 128), (256, 256)], append_images=[big(n) for n in (32, 48, 64, 128)])
big(1024).save('desktop/icons/icon.icns', append_images=[big(n) for n in (32, 64, 128, 256, 512)])
big(32).save('source/favicon.ico', sizes=[(32, 32)])
