// SPDX-License-Identifier: GPL-3.0-or-later
// This game's own steps for the shared checks in tools/kit: a new player, a quick race, a save. EDITION=nl, en or de.
const ED = process.env.EDITION || 'nl';
const M = { MENU: 0, NAME: 1, FILM: 2, WAIT: 3, DRIVE: 4, PAUSE: 5, QUESTION: 6, OVER: 7 }; // MODE of source/app.js
const mode = (p) => p.page.evaluate(() => window.vakantieracer?.mode ?? -1);
const at = (p, list, ms, what) => p.until((l) => l.includes(window.vakantieracer?.mode), [list].flat(), ms, what);
const names = (p) => p.page.evaluate(() => window.vakantieracer?.menu?.targets().map(([name]) => name) ?? []);
const saved = (p) => p.page.evaluate((ed) => {
  const files = JSON.parse(localStorage.getItem(`vakantieracer:save:${ed}`) || '{}');
  const player = files['savegame0.rcr'] && atob(files['savegame0.rcr']);
  return player ? { name: player.slice(1, 1 + player.charCodeAt(0)), progress: btoa(player.slice(33)) } : null;
}, ED);
const road = (p) => p.page.evaluate(() => { const { engine } = vakantieracer.race; const i = engine._vr_road(1, 0) >> 2; return [...engine.HEAPF32.slice(i, i + 7)]; });

/** Presses a button of the game's menu by its name: with the mouse where it is, or by sliding the finger's cursor there. */
async function button(p, name) {
  const [x, y] = await p.until((n) => { const b = vakantieracer.menu?.targets().find(([k]) => k === n); return b && [b[1] + b[3] / 2, b[2] + b[4] / 2]; }, name, 15000, name);
  if (p.touch) {
    await p.page.evaluate(([a, b]) => { const app = vakantieracer; app.movePointer(a - app.pointer.x, b - app.pointer.y); }, [x, y]);
    await p.press('#game', 0.5, 0.6); // a tap clicks where the cursor is, wherever the finger is
  } else {
    const box = await p.page.evaluate(() => vakantieracer.menuBox);
    await p.press([box.left + (x * box.width) / 800, box.top + (y * box.height) / 600]);
  }
  await p.sleep(450);
}
async function choose(p) { await p.press(`#chooser button[data-edition=${ED}]`); await at(p, [M.FILM, M.MENU, M.NAME], 90000, 'the game after the chooser'); await p.sleep(400); }
async function film(p) { if (await mode(p) === M.FILM) { if (p.touch) await p.press('#skip'); else await p.key('e'); } await at(p, [M.MENU, M.NAME], 30000, 'the menu after the film'); await p.sleep(400); }
async function newPlayer(p) {
  await film(p); await at(p, M.NAME, 10000, 'the name window');
  if (p.touch) { for (const n of [0, 1, 2]) await p.press(`#name-keyboard button >> nth=${n}`); await p.shot('name'); await p.press('#name-keyboard button >> nth=-1'); } else { await p.type('Ada'); await p.key('Enter'); }
  await p.until(() => vakantieracer.menu?.targets().some(([n]) => n === 'btnQuickRace'), null, 20000, 'the main menu'); await at(p, M.MENU, 5000, 'the main menu');
}
async function race(p) {
  await at(p, M.MENU, 5000, 'the menu');
  for (let i = 0; i < 15 && await mode(p) === M.MENU; i++) {
    const now = await names(p), next = ['btnQuickRace', 'btnEasy', 'btnOk'].find((n) => now.includes(n));
    if (next) await button(p, next); else await p.sleep(300);
  }
  await at(p, M.DRIVE, 90000, 'the race');
  await p.sleep(5500); // the lights
}
/** How far the car comes, in pieces of road and by its speed. */
async function drive(p, ms = 3500, wheel = p.touch) {
  if (wheel) await p.hold('#wheel', ms, 0.5, 0.06); else { await p.page.keyboard.down('ArrowUp'); await p.sleep(ms); }
  const [, speed] = await road(p); if (!wheel) await p.page.keyboard.up('ArrowUp');
  return speed;
}
async function leave(p) {
  if (p.touch) await p.press('#back'); else await p.key('Escape', 400);
  await at(p, M.QUESTION, 5000, 'the question'); await p.shot('question');
  if (p.touch) await p.press('#yes'); else await p.key({ nl: 'j', en: 'y', de: 'j' }[ED], 400);
  await at(p, M.MENU, 30000, 'the menu after the race'); await p.sleep(700);
}

export default {
  title: 'Vakantie Racer', github: 'NostalgiaRealm/Vakantie-Racer', gitlab: 'Nostalgia_Realm/Vakantie-Racer',
  site: 'dist/web', path: '/vakantieracer/', live: 'https://games.nostalgiarealm.com/vakantieracer/', locale: 'nl-NL',
  host: { immutable: /\/(src|engine|data)\// },
  app: { linux: 'vakantieracer', windows: 'vakantieracer.exe', scheme: 'vakantieracer', profile: 'VAKANTIERACER_USER_DATA' },
  expected: /disallowed MIME type|input is ended without reaching the stream end/, // Firefox's words for refused scripts and short packs
  ready: () => !!document.querySelector('#chooser button')?.offsetParent,
  version: () => JSON.parse(document.getElementById('release').textContent).version,
  busy: () => /server is druk|server is busy|Server ist/.test((document.getElementById('loading-text')?.textContent || '') + (document.getElementById('notice')?.textContent || '')),
  memory: () => vakantieracer.race.engine.HEAPU8.length,
  async first(p, check) {
    await choose(p); await newPlayer(p); await p.shot('menu');
    await p.page.evaluate(() => vakantieracer.settings.set('fps', true));
    await race(p); const speed = await drive(p); await p.shot('race'); check('the car drives', speed > 5, speed.toFixed(1));
    if (p.turn) { await p.turn(); const more = await drive(p); await p.shot('race-turned'); check('after turning the phone it still drives', more > 5, more.toFixed(1)); }
    await leave(p); await p.sleep(600); const s = await saved(p); check('the player is saved', !!s?.name, JSON.stringify(s)); return s;
  },
  async again(p, check, was) {
    check('progress is kept', JSON.stringify(await saved(p)) === JSON.stringify(was), JSON.stringify(await saved(p)));
    await choose(p); check('the setting is kept', await p.page.evaluate(() => vakantieracer.settings.get('fps')) === true);
    await film(p); await p.sleep(500);
    check('the menu knows the player', (await names(p)).includes('btnQuickRace'));
  },
  async scene(p) { await choose(p); await newPlayer(p); await race(p); await p.page.keyboard.down('ArrowUp'); },
  async repeat(p) { await p.page.keyboard.up('ArrowUp'); if (p.touch) { await p.press('#game', 0.5, 0.6); await p.sleep(300); } await leave(p); await race(p); await drive(p, 1500, false); },
};
