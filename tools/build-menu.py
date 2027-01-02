#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Compiles the decompiled menu (src/menu, Delphi) to JavaScript: build/menu/menu.js.

src/menu stays as it is. The copy in build/menu/src gets the changes below; a change whose text is not there stops the
build. Delphi's own units are port/menu/Vcl.pas, and so are the units in LEFT_OUT.
"""
import pathlib
import re
import subprocess
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
OUT = ROOT / 'build/menu'
PAS2JS = ROOT / 'toolchain/pas2js'

LEFT_OUT = {
    'DIB', 'DIBUtils', 'DIBBltTransparent', 'DaviLinkedDIB', 'DaviWave', 'DaviWavPlayer', 'DaviEmbeddedFont',
    'DaviContextHelp', 'DaviGraphicHint', 'TransparentControl', 'DirectX', 'GameMenuExceptionLogger', 'unit_0045b77c',
    'FormNoCd',
    'FormDisplaySettings',  # resolution and video card: the port's own settings have those
}
DELPHI = {'Windows', 'Messages', 'Graphics', 'Controls', 'Forms', 'Dialogs', 'ExtCtrls', 'StdCtrls', 'ComCtrls',
          'IniFiles', 'MPlayer', 'MMSystem', 'Registry', 'ActiveX', 'ComObj', 'Consts'}

# unit: [(text, replacement)...]
CHANGES = {}
# unit: methods that only speak to Windows
DROP = {
    'DaviGraphicButton': ['CNMeasureItem', 'CreateParams', 'CreateWnd', 'DoShowHint', 'WMEraseBkgnd', 'WMDefRemove'],
    'DaviGraphicDefinition': ['CreateRegion'],
    'MainForm': ['AskForCd'],
}
exec((ROOT / 'port/menu/changes.py').read_text())


def strip_comments(text):
    return re.sub(r'(?m)^\s*//.*$|(?<=[;,]) +//.*$', '', text)


def change_uses(text):
    """Takes out what Vcl.pas replaces and adds Vcl and what goes with it once."""
    seen = []

    def uses(match):
        names = [n.strip() for n in match[1].split(',')] + ['JS', 'Types', 'Vcl']
        names = [n for n in names if n not in LEFT_OUT and n not in DELPHI and n not in seen]
        seen.extend(names)
        return 'uses\n  ' + ', '.join(names) + ';' if names else ''

    return re.sub(r'\buses\s+([^;]+);', uses, text)


def drop(text, method):
    if method == 'CreateRegion':  # no method, so without a declaration
        return re.sub(r'(?ms)^function CreateRegion\b.*?^end;\n', '', text)
    new, n = re.subn(rf'(?m)^ +(procedure|function) {method}\b[^;]*?(\([^)]*\))?[^;]*;( *(message \w+|override|virtual);)*\n', '', text)
    assert n == 1, f'{method}: {n} declarations'
    new, n = re.subn(rf'(?ms)^(procedure|function) T\w+\.{method}\b.*?^end;\n', '', new)
    assert n == 1, f'{method}: {n} bodies'
    return new


def main():
    src = OUT / 'src'
    src.mkdir(parents=True, exist_ok=True)
    for old in src.glob('*.pas'):
        old.unlink()
    problems = []
    for path in sorted((ROOT / 'src/menu').glob('*.pas')):
        unit = path.stem
        if unit in LEFT_OUT or unit in OWN:
            continue
        text = strip_comments(path.read_text())
        text = change_uses(text)
        text = re.sub(r'(?ms)^finalization\b.*?^end\.', 'end.', text)  # the page goes away as a whole
        # a cast to a range of numbers, which pas2js does not have
        text = re.sub(r'\b(TCharacterIndex|TTuneUpIndex)\((\w+)\)', r'\2', text)
        # Vcl.pas has these published already
        text = re.sub(r'(?m)^ +property \w+( default \w+)?;\n', '', text)
        for method in DROP.get(unit, []):
            text = drop(text, method)
        text = re.sub(r'\n\s*\n+', '\n', text)
        for old, new in CHANGES.get(unit, []):
            if old not in text:
                problems.append(f'{unit}: not found: {old!r}')
            text = text.replace(old, new)
        # pas2js wants a variable before .Free
        text = re.sub(r'(?m)^(\s*)(\S.*)\.Free;$', r'\1FreeObject(\2);', text)
        (src / path.name).write_text(text)
    if problems:
        sys.exit('\n'.join(problems))
    for path in (ROOT / 'port/menu').glob('*.pas'):
        (src / path.name).write_text(path.read_text())
    done = subprocess.run([PAS2JS / 'bin/pas2js', '-n', f'-Fu{PAS2JS}/packages/*/src', f'-Fu{PAS2JS}/packages/rtl/src', f'-Fu{src}', '-Jc',
                           '-Jirtl.js', '-Tbrowser', *(['-Cr'] if '--range' in sys.argv else []), '-OoRemoveNotUsedPrivates-', '-OoRemoveNotUsedDeclarations-', '-Mdelphi', '-vewnh' if '-v' in sys.argv else '-ve', f'-o{OUT}/program.js',
                           src / 'MenuProgram.pas'], capture_output=True, text=True)
    lines = [l for l in done.stdout.splitlines() if re.search('Error|Fatal|Warning', l)]
    print('\n'.join(lines[:60]))
    if done.returncode:
        sys.exit(done.returncode)
    program = (OUT / 'program.js').read_text()
    (OUT / 'menu.js').write_text('// Made by tools/build-menu.py from src/menu and port/menu. GPL-3.0-or-later, see NOTICE.md\n'
                                 'export function startMenu($host) {\n' + program + '\nrtl.run();\nreturn pas.Vcl.ForPage;\n}\n')
    print(f'{OUT}/menu.js: {(OUT / "menu.js").stat().st_size} bytes')


main()
