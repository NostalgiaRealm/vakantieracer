// SPDX-License-Identifier: GPL-3.0-or-later
// Starts the page: which language first, always, then the game.
import { App, problem, showBusy, showProgress } from './app.js';
import { Audio } from './engine/audio.js';
import { fetchBytes, fetchJson, onServerBusy } from './fetch-retry.js';
import { Files } from './files.js';
import { loadProgram } from './race.js';
import { loadSaves } from './saves.js';
import { Settings } from './settings.js';
import { LANGUAGES, setLanguage, t } from './strings.js';
import { choose } from './ui/chooser.js';

const RELEASE = JSON.parse(document.getElementById('release').textContent); // written by tools/build-web.mjs
const settings = new Settings();
const query = new URLSearchParams(location.search);
const isDesktop = !/^https?:$/.test(location.protocol);
const DEVELOPER = 'vakantieracer:developer';

/** What the developer tools left for this start only (App.develop). */
function takeDeveloper() {
  try {
    const text = sessionStorage.getItem(DEVELOPER);
    sessionStorage.removeItem(DEVELOPER);
    return text ? JSON.parse(text) : null;
  } catch {
    return null;
  }
}

async function run(edition, developer) {
  setLanguage(edition.language);
  document.title = edition.title;
  showProgress(0);
  onServerBusy(showBusy);
  const url = (file) => new URL(file, document.baseURI).href;
  const urls = { ...Object.fromEntries(Object.entries(RELEASE.engine).map(([name, file]) => [name, url(file)])), data: url('data/') };
  const files = new Files(await fetchJson(url(edition.manifest)), urls.data, developer ? {} : loadSaves(edition.id));
  const audio = new Audio(urls.speaker, { mix: (count) => audio.source?.sound(count) ?? null, rate: () => (audio.source ? 48000 : 0) });
  const loadMenu = async () => {
    await fetchBytes(urls.menu); // through the gate for busy servers first; import() would remember a refusal
    return (await import(urls.menu)).startMenu;
  };
  const app = new App({
    edition, settings, files, audio, urls, developer, loadMenu, fetchBytes, seed: Number(query.get('test-seed')) || 0,
    loadProgram: () => loadProgram(urls),
    leave: () => (isDesktop && !developer ? window.close() : location.assign(location.pathname)),
    otherVersion: () => location.assign(location.pathname),
    develop: (wish) => {
      sessionStorage.setItem(DEVELOPER, JSON.stringify({ edition: edition.id, ...wish }));
      location.assign(location.pathname);
    },
  });
  window.vakantieracer = app; // for the checks
  await Promise.all([files.group(['menu'], (done, total) => showProgress(done / total)), developer ? null : loadMenu()]);
  onServerBusy((ms) => { showBusy(ms); app.notice(t('busy'), ms + 1500); });
  await app.start();
}

async function start() {
  const { editions } = RELEASE;
  const mine = settings.get('edition');
  const own = (navigator.languages || []).map((l) => l.slice(0, 2)).find((l) => LANGUAGES.includes(l)) || 'en';
  setLanguage(own);
  if (!document.createElement('canvas').getContext('webgl2')) {
    problem(t('noWebGL'));
    return;
  }
  const developer = takeDeveloper();
  // ?test-edition= is for the checks only: no link of ours has it.
  let edition = editions.find((e) => e.id === (developer?.edition || query.get('test-edition')));
  if (!edition) {
    document.getElementById('loading').hidden = true;
    const asked = query.get('edition') || query.get('lang');
    const focus = editions.find((e) => e.id === asked || e.language === asked)?.id || mine || editions.find((e) => e.language === own)?.id;
    edition = await choose(document.getElementById('chooser'), editions, focus);
    document.getElementById('loading').hidden = false;
  }
  settings.set('edition', edition.id);
  await run(edition, developer);
}

start().catch((error) => {
  console.error(error);
  problem(`${t('loadFailed')} (${String(error.message || error).split('\n')[0].slice(0, 200)})`, t('retry'), () => location.reload());
});
