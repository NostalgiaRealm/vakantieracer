#!/usr/bin/env python3
# Unpacks the discs to loose files: work/files/<edition>/race and /menu. The race finds what is in the archive
# rcs.img before a loose file with the same name, so the archive goes on top here as well.
#   tools/unpack-discs.py EDITION=FOLDER_OF_THE_DISC...
import pathlib, shutil, struct, sys

root = pathlib.Path(__file__).resolve().parent.parent
SKIP = {'.exe', '.chk', '.scc', '.img', '.ind', '.ibi', '.hbp', '.mpg'}  # .ibi and .hbp: of the level editor

for argument in sys.argv[1:]:
    edition, disc = argument.split('=', 1)
    data = next(p for p in pathlib.Path(disc).iterdir() if p.name.lower() == 'data')
    out = root / 'work/files' / edition
    shutil.rmtree(out, ignore_errors=True)
    for part in ('race', 'menu'):
        (out / part).mkdir(parents=True)
    for file in data.iterdir():
        if file.is_file() and file.suffix.lower() not in SKIP and file.name.lower() != 'spel.dat':
            shutil.copyfile(file, out / 'race' / file.name.lower())
    for file in data.iterdir():  # the pictures of the in-game menu, in an archive of their own
        if file.name.lower() in ('rc.img', 'rc.ind'):
            shutil.copyfile(file, out / 'race' / file.name.lower())
    menu = next(p for p in data.iterdir() if p.name.lower() == 'menudata')
    for file in menu.iterdir():
        if file.is_file() and file.suffix.lower() not in SKIP:
            shutil.copyfile(file, out / 'menu' / file.name.lower())
    lower = {p.name.lower(): p for p in data.iterdir()}
    index, image = lower['rcs.ind'].read_bytes(), lower['rcs.img'].read_bytes()
    count, = struct.unpack_from('<h', index)
    entries = []
    for i in range(count):
        name, offset = struct.unpack_from('<20si', index, 2 + 24 * i)
        entries.append((name.split(b'\0')[0].decode('cp1252').lower(), offset))
    assert len(index) == 2 + 24 * count, 'the list of the archive has another form'
    seen = set()
    for i, (name, offset) in enumerate(entries):
        end = entries[i + 1][1] if i + 1 < count else len(image)
        assert 0 <= offset <= end <= len(image), name
        if name not in seen:  # the game takes the first one
            (out / 'race' / name).write_bytes(image[offset:end])
        seen.add(name)
    print(edition, count, 'in the archive,', len(list((out / 'race').iterdir())), 'for the race,', len(list((out / 'menu').iterdir())), 'for the menu')
