#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Writes evidence/original/behavior/: what the original does, for the "behavior" list of docs/screens.json.
new-save is the save that Urlaubs Raser 1.00 wrote on Windows 98; the rest is read from static.ini on the discs and from
src/menu, which compiles to the same code as Menu.exe. Needs work/files (tools/unpack-discs.py)."""
import configparser, json, pathlib
R = pathlib.Path(__file__).resolve().parent.parent; OUT = R / 'evidence/original/behavior'; OUT.mkdir(parents=True, exist_ok=True)
E = ('nl', 'en', 'de')
def write(name, value): (OUT / f'{name}.json').write_text(json.dumps(value, indent=1, ensure_ascii=False) + '\n')
sounds = {}
for e in E:
    folder = R / 'work/files' / e / 'menu'; have = {p.name.lower() for p in folder.iterdir()}
    ini = configparser.ConfigParser(strict=False, interpolation=None, inline_comment_prefixes=(';',), allow_no_value=True)
    ini.read_string(next(p for p in folder.iterdir() if p.name.lower() == 'static.ini').read_text('latin1'))
    low = {s.lower(): {k.lower(): v for k, v in ini[s].items()} for s in ini.sections()}
    char = next(v for v in low.values() if v.get('chosenwav', '').lower() == 'rac4s'); track = next(v for v in low.values() if v.get('introwav', '').lower() == 'printr0')
    def one(base, n): return ' or '.join(f'{base}{i}' for i in range(n) if f'{base}{i}.wav' in have)
    sounds[e] = {
        'character': char['introwav'].lower(),              # FormCharacter.tmrSoundTimer
        'chosen': one(char['chosenwav'].lower(), 3),         # FormCharacter.btnOkClick
        'track': track['introwav'].lower(),                  # FormTrack.tmrSoundTimer
        'garage': low['wavs']['0'].lower(),                  # FormGarage.PlayWelcome, PrevState 0
        'result': 'applaus', 'wheel': 'prf1tr0', 'start': 'startrad', 'stop': 'stoprad', # FormResults, FormWheelOfFortune
        'prize': f"{char['rndwinprizewav']} or {char['rndwinnothingwav']}".lower(), # FormWheelOfFortune.GivePrize
        'next': 'nexttrck', 'lostResult': 'applaus', 'lost': 'prf2tr1', # FormTrackIntro, FormResults, FormHost (second, which is enough to go on)
    }
write('sounds', sounds)
# MainForm.FillRaceResultsVR: the prize comes with the wheel and nowhere else; the wheel opens from a race's result only
write('given-once', {e: {'stageAfterWin': 1, 'prizeKeptOnNextScreen': True, 'sameAfterRestart': True, 'wheelAfterRestart': False} for e in E})
# DataCharResult.Create: all fields 0; FormGarage.btnBuyTuneUpClick refuses when the price is more than the points
zero = {'points': 0, 'turbo': 0, 'tuneUps': [0] * 4}
write('shop-and-locks', {e: {**zero, 'refused': True, 'afterBuying': {'next': 0, 'points': 0, 'won': False, 'damage': 0, 'turbo': 0, 'tuneUps': [0] * 4}} for e in E})
# FillRaceResultsVR: NextUndrivenTrack goes up with each stage; HasWon stays for good; all five give the Ferrari
# the player is free to choose; this is the order in which tools/checks/career.mjs clicks
write('every-win', {e: {'stages': [[c, t] for c in (4, 0, 1, 2, 3) for t in range(6)], 'charactersWon': [c + (t == 5) for c in range(5) for t in range(6)], 'ferrari': True} for e in E})
write('player-name', {e: {'asks': True, 'emptyAccepted': False, 'name': {'nl': 'Speler', 'en': 'Player', 'de': 'Spieler'}[e]} for e in E})
save = R / 'work/dev/orig-new/savegame0.rcr'
if save.exists(): write('new-save', {'de': save.read_bytes().hex()})
