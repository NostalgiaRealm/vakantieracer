#!/usr/bin/env node
// SPDX-License-Identifier: GPL-3.0-or-later
// Puts the website together in dist/web, from game-data/ (tools/update-game-data.mjs) and source/.
// Every file but index.html has its content in its name, so an update never mixes with what a
// browser or an open tab still has.
//   node tools/build-web.mjs            FROM=build takes the engine and packs just built
import { build, transform } from 'esbuild';
import { createHash } from 'node:crypto';
import { cpSync, existsSync, linkSync, mkdirSync, readdirSync, readFileSync, rmSync, statSync, writeFileSync } from 'node:fs';
import { basename, dirname, extname, join } from 'node:path';

const root = join(import.meta.dirname, '..');
const out = join(root, process.env.OUT || 'dist/web'); // OUT: while a check still uses the other
const from = join(root, process.env.FROM || 'game-data');
const all = JSON.parse(readFileSync(join(root, 'tools/editions.json')));
// OLDER=0.9.0 makes a stand-in for an older release, for tools/check-upgrade.mjs: other names for the
// program, the page's script and the data list, with the same content.
const older = process.env.OLDER;
const version = older || JSON.parse(readFileSync(join(root, 'package.json'))).version;

const hash = (data) => createHash('sha256').update(data).digest('hex').slice(0, 12);
rmSync(out, { recursive: true, force: true });
for (const folder of ['src', 'engine', 'data/packs', 'data/films']) mkdirSync(join(out, folder), { recursive: true });

/** Writes it under its hash; gives the address from index.html. */
function put(folder, name, data) {
  if (older && /\.(js|json)$/.test(name)) data = Buffer.concat([Buffer.from(data), Buffer.from('\n')]);
  const extension = extname(name);
  const file = `${folder}/${basename(name, extension)}-${hash(data)}${extension}`;
  writeFileSync(join(out, file), data);
  return file;
}
const link = (a, b) => { if (!existsSync(b)) try { linkSync(a, b); } catch { cpSync(a, b); } };

const editions = Object.entries(all).map(([id, { title, language, label, stages }]) => {
  const text = readFileSync(join(from, 'data', `${id}.json`));
  const manifest = JSON.parse(text);
  for (const file of [...manifest.packs.map((p) => p.file), ...Object.values(manifest.films).map((f) => f[0])]) {
    mkdirSync(join(out, 'data', dirname(file)), { recursive: true });
    link(join(from, 'data', file), join(out, 'data', file));
  }
  return { id, title, language, label, stages, manifest: put('data', `${id}.json`, text) };
});

const minified = async (entry, format) => (await build({
  entryPoints: [join(root, entry)], bundle: true, format, target: 'es2022', minify: true,
  external: ['module'], legalComments: 'none', write: false, logLevel: 'warning',
})).outputFiles[0].contents;
const engine = {
  script: put('engine', 'vakantieracer.js', readFileSync(join(from, 'engine/vakantieracer.js'))),
  wasm: put('engine', 'vakantieracer.wasm', readFileSync(join(from, 'engine/vakantieracer.wasm'))),
  menu: put('engine', 'menu.js', (await transform(readFileSync(join(from, 'menu/menu.js'), 'utf8'), { minify: true, format: 'esm', target: 'es2022', legalComments: 'none' })).code),
  speaker: put('src', 'speaker.js', await minified('source/engine/speaker.js', 'esm')),
};
const script = put('src', 'main.js', await minified('source/main.js', 'esm'));
const style = put('src', 'style.css', readFileSync(join(root, 'source/style.css')));
cpSync(join(root, 'source/assets'), join(out, 'assets'), { recursive: true });
// The license asks for its text in every copy: the website, and through it each package.
writeFileSync(join(out, 'assets/licenses.txt'), ['NOTICE.md', 'LICENSE', 'LICENSES/MIT.txt', 'LICENSES/emscripten.txt', 'LICENSES/SDL3.txt'].map((file) => `${readFileSync(join(root, file), 'utf8').trim()}\n`).join(`\n${'='.repeat(78)}\n\n`));
const icon = join(root, 'source/favicon.ico');
if (existsSync(icon)) cpSync(icon, join(out, 'favicon.ico'));

const release = JSON.stringify({ version, engine, editions }).replace(/</g, '\\u003c');
writeFileSync(join(out, 'index.html'), readFileSync(join(root, 'source/index.html'), 'utf8')
  .replace('src/style.css', style)
  .replace('<script type="module" src="src/main.js"', `<script type="application/json" id="release">${release}</script>\n<script type="module" src="${script}"`));

const files = readdirSync(out, { recursive: true, withFileTypes: true }).filter((e) => e.isFile());
const size = files.reduce((n, e) => n + statSync(join(e.parentPath, e.name)).size, 0);
console.log(`${out.slice(root.length + 1)}: version ${version}, ${editions.map((e) => e.id).join(', ')}, ${files.length} files, ${size} bytes`);
