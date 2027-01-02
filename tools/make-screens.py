#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Writes docs/screens.json for tools/screens.mjs from the pictures in evidence/, and names every difference that is
not on text, a lamp, the cursor or a film. Run it after tools/checks/route.mjs: make-screens.py (needs pillow, numpy)."""
import json, pathlib, re, sys
import numpy as np
from PIL import Image
R = pathlib.Path(__file__).resolve().parent.parent; E = R / 'evidence'
FORMS = {'name': 'FormPlayerName', 'main': 'FormMainScreen', 'player': 'FormPlayer', 'options': 'FormOptions', 'difficulty': 'FormDifficulty', 'character': 'FormCharacter', 'track': 'FormTrack', 'garage': 'FormGarage', 'start': 'FormStartInfo', 'quick': 'FormQuickRace', 'result': 'FormResults', 'wheel': 'FormWheelOfFortune', 'next': 'FormTrackIntro', 'winner': 'FormWinRace', 'ferrari': 'FormFerrari2', 'lost': 'FormHost', 'race': 'src/spel (the race)'}
LAMPS = {'box': [160, 90, 620, 24], 'why': 'the row of lamps blinks: another moment'}
WHEEL = {'box': [176, 124, 258, 264], 'why': 'the lamp that runs around the wheel: another moment'}
PRIZE = {'box': [550, 280, 84, 90], 'why': 'the prize is drawn by chance'}
FILM = {'box': [386, 134, 262, 204], 'why': 'the film of the stage: the original shows another moment'}
WINNER = {'box': [206, 126, 352, 268], 'why': 'the film of the winner: another moment'}
CURSOR = {'box': [780, 270, 20, 60], 'why': 'the mouse cursor, which the original draws and a browser does not photograph'}
TEXT = 'only the letters: the browser smooths them, Windows 98 does not; place, width and line breaks are the same'
SPECIAL = {
    '..-race-.*': 'another moment of the race: cars, clock and places move on',
    '..-(name|player-new)': 'the port leaves the name empty instead of filling in Speler, Player or Spieler',
    'nl-options.*': 'the original PC stood on 2D, the port starts on 3D: the picture beside the choice; the letters',
    'de-result-record': 'Urlaubs Raser 1.00 has no Help button in this window, the later versions and the port do; the cursor; the letters',
}
CODE = {'evidence': 'the original from its code and static.ini: tools/original-behavior.py'}
BEHAVIOR = [
    ('new-save', 'TSaveGame.CreateNewPlayer', 'Urlaubs Raser on Windows 98: a new player Test starts the first race; SaveGame0.rcr, every byte', {}),
    ('player-name', 'FormPlayerName, MainForm', 'the first window: Enter without a name, with only spaces, then Test', {**CODE, 'difference': 'the original fills in Speler, Player or Spieler; the port asks for a name and takes no empty one'}),
    ('sounds', 'PlayWaveFromFile and PlayRandomWave in the forms', 'a new holiday race, won, the wheel, the next stage; the sounds each screen starts', CODE),
    ('given-once', 'TfrmWheelOfFortune.GivePrize', 'the prize of the wheel, on the next screen and after closing and starting again', CODE),
    ('every-win', 'TfrmMain.FillRaceResultsVR', 'tools/checks/career.mjs: every stage won in order with all five characters', CODE),
    ('shop-and-locks', 'TfrmGarage.btnBuyTuneUpClick', 'a new player without points wants tyres', CODE)]
screens, odd = [], []
for f in sorted([*(E / 'original/screens').glob('*.png'), E / 'original/screens/nl-next-round.png']):
    i = f.stem; kind = i[3:]; form = FORMS[kind.split('-')[0]]
    if kind == 'lost-winner': form = 'FormTrackWinner'
    if not (E / 'port/screens' / f.name).exists(): odd.append(f'{i}: no picture of the port'); continue
    if i == 'nl-next-round':
        screens.append({'id': i, 'source': 'src/menu/FormTrackIntro.pas', 'how': 'after the wheel', 'evidence': 'one bitmap; the same window is compared in English and German'}); continue
    a, b = (np.asarray(Image.open(p).convert('RGB'), int) for p in (f, E / 'port/screens' / f.name))
    ignore = [LAMPS, CURSOR] if a.shape[1] == 800 and kind not in ('next-round', 'name') else []
    if kind.startswith('wheel'): ignore += [WHEEL]
    if kind == 'wheel-won': ignore += [PRIZE]
    if kind.startswith('track-'): ignore += [FILM]
    if kind.startswith('winner'): ignore += [WINNER]
    s = {'id': i, 'source': form if ' ' in form else f'src/menu/{form}.pas', 'how': f'tools/checks/route.mjs, the step "{kind}"', 'reference': f'../evidence/original/screens/{f.name}', 'port': f'../evidence/port/screens/{f.name}', 'ignore': ignore}
    if a.shape != b.shape: odd.append(f'{i}: {a.shape} {b.shape}'); continue
    d = np.abs(a - b).max(axis=2) > 48
    for x, y, w, h in (g['box'] for g in ignore): d[y:y+h, x:x+w] = False
    h, w = d.shape; cells = d[:h // 16 * 16, :w // 16 * 16].reshape(h // 16, 16, w // 16, 16).sum(axis=(1, 3))
    if cells.max() > 32 or d.mean() > .005: s['difference'] = next((why for k, why in SPECIAL.items() if re.fullmatch(k, i)), TEXT)
    # more than half of a cell is no smoothed letter
    for cy, cx in zip(*np.where(cells > 110)): odd.append(f'{i}: {cells[cy, cx]} at {cx * 16},{cy * 16}')
    screens.append(s)
ids = [s['id'] for s in screens]; pick = lambda *k: [i for i in ids if any(re.fullmatch(x, i[3:]) for x in k)]
old = R / 'docs/screens.json'
out = {'reference': 'Vakantie Racer 1.01, Holiday Racer 1.01 and Urlaubs Raser 1.00 on Windows 98 SE (86Box), menu 800x600, race 640x480 with a 3D card',
       'port': 'dist/web in Chromium at the same size through tools/checks/route.mjs, without the buttons of the page', 'gamma': 1, 'screens': screens,
       'replaced': [{'original': 'text, buttons and windows of Delphi’s library (the program brings its own)', 'port': 'port/menu/Vcl.pas', 'screens': pick('main', 'options')},
                    {'original': 'Direct3D and DirectDraw', 'port': 'port/web/renderer.cpp', 'screens': pick('race-start', 'race-pause')}],
       'behavior': [{'id': i, 'source': src, 'how': how, 'reference': f'../evidence/original/behavior/{i}.json', 'port': f'../evidence/port/behavior/{i}.json', **more} for i, src, how, more in BEHAVIOR],
       'cases': {'first-start': pick('name', 'main', 'player'), 'every-menu': ids, 'settings': pick('options.*'), 'in-game-menu': pick('race-pause'), 'quit': pick('race-stop'),
                 'failure': pick('result-lost', 'lost-host', 'lost-winner'), 'result': pick('result', 'result-record', 'wheel', 'wheel-won', 'next-round'), 'finished-game': pick('.*-won', 'result-all'),
                 'reward': pick('winner', 'winner-all', 'ferrari-won'), 'full-list': {'none': 'no list scrolls: five players, five results, six stages'}, 'longest-text': pick('player-two', 'player-delete'),
                 'control-states': pick('garage', 'garage-motor', 'quick-5', 'wheel-turn', 'options-2d'),
                 'new-save': ['new-save'], 'player-name': ['player-name'], 'sounds': ['sounds'], 'given-once': ['given-once'], 'every-win': ['every-win'], 'shop-and-locks': ['shop-and-locks'],
                 'old-save': {'none': 'there is no earlier release'}, 'unused-files': {'none': 'menu and race load their files with the original code; what is left out is named nowhere in the code or the ini files: docs/hidden-content.md'}}}
old.write_text(json.dumps(out, indent=1, ensure_ascii=False) + '\n'); print(len(screens), 'screens;', len(odd), 'places to look at'); print('\n'.join(odd)); sys.exit(0)
