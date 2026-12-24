// The testers' tools stay out of the player's way (docs/browser/mobile-quality.md, R1): the title,
// pause and eviction screens offer no Sandbox and no report and use no testers' words, and one
// button at the foot of Settings, About still opens them. It reads the files, so it needs no browser.
//
// Usage: node testers.test.mjs <built web folder>

import { readFileSync } from 'node:fs';
import { join, resolve } from 'node:path';
import { pathToFileURL } from 'node:url';

const folder = resolve(process.argv[2] || 'Saved/Prototype/web');
const check = (true_, what) => { if (!true_) throw new Error(what); };
const read = (file) => readFileSync(join(folder, file), 'utf8');
const cards = read('cards.js');
const menus = read('menus.js'); // settings and the testers' page
const screen = (name, file = 'cards.js') => {
  const code = file === 'menus.js' ? menus : cards;
  const from = code.indexOf(`export function ${name}(`);
  check(from >= 0, `${file} has no ${name}, so this test can't find that screen`);
  const next = code.indexOf('export function', from + 1);
  return code.slice(from, next < 0 ? code.length : next);
};

const TOOLS = /data-act="(sliders|playtest|testers)"|open\('(sliders|playtest)'\)/;
const WORDS = /playtest|prototype|gray box|simulat/i;
for (const name of ['createTitle', 'createPause', 'createEviction']) {
  const code = screen(name).replace(/^\s*\/\/.*$/gm, '');
  check(!TOOLS.test(code), `${name} offers a testers' tool again: ${code.match(TOOLS)?.[0]}`);
  check(!WORDS.test(code), `${name} uses a testers' word again: ${code.match(WORDS)?.[0]}`);
}
console.log("  ✓ The title, pause and eviction screens have no testers' tools and no testers' words");

const title = read('index.html').match(/<title>(.*)<\/title>/)?.[1] ?? '';
check(title && !WORDS.test(title), `The browser tab is named with a testers' word, or not at all: "${title}"`);

const { aboutPage } = await import(pathToFileURL(join(folder, 'about.js')).href);
const about = aboutPage(false);
check(about.includes('data-act="testers"'), 'Settings, About has no way to the testers\' tools');
check(!WORDS.test(about), `Settings, About uses a testers' word: ${about.match(WORDS)?.[0]}`);
check(menus.includes("testers: () => game.open('playtest')"), 'The button on Settings, About opens nothing');
check(screen('createPlaytest', 'menus.js').includes('data-act="sliders"'), 'The testers\' page no longer opens the Sandbox');
console.log('  ✓ Settings, About leads to them, and the page there opens the Sandbox');
