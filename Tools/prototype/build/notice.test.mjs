// The game's small print (web/notice.js) says what it has to, and the two places a player reads
// it show it: the title screen and Settings, About. Why these words:
// docs/research/laws-and-legal-protection.md. It reads the files, so it needs no browser.
//
// Usage: node notice.test.mjs <built web folder>

import { readFileSync } from 'node:fs';
import { join, resolve } from 'node:path';
import { pathToFileURL } from 'node:url';

const folder = resolve(process.argv[2] || 'Saved/Prototype/web');
const check = (true_, what) => { if (!true_) throw new Error(what); };
const load = (file) => import(pathToFileURL(join(folder, file)).href);
const { ABOUT_THIS_GAME, FOR_ADULTS } = await load('notice.js');
const { aboutPage } = await load('about.js');
const { escapeHtml } = await load('words.js');

// ---- The one line says all three things, and stays short enough for a small phone

const SAYS = [['adults', 'who the game is for'], ['made up', 'that it is fiction'], ['advice', 'that it is not advice']];
for (const [word, what] of SAYS) check(FOR_ADULTS.includes(word), `The title's line no longer says ${what} ("${word}"): ${FOR_ADULTS}`);
check(FOR_ADULTS.length <= 100, `The title's line grew to ${FOR_ADULTS.length} letters. Up to 100 fit in three lines of small print on the narrowest phone.`);
console.log(`  ✓ The one line says who it is for, that it is made up and that it is not advice, in ${FOR_ADULTS.length} letters`);

// ---- The About page's lines cover the points of DISCLAIMER.md

const POINTS = [ // a word the notice has to keep, and what would be missing without it
  ['18', 'the age'], ['invented', 'that it is fiction'], ['Nobody real', 'that nobody real is in it'], ['advice', 'that it is not advice'],
  ['break the law', 'that it asks nobody to break the law'], ['where you live', "that the player's own law counts"], ['Strain names', 'that strain names are plant names'],
];
const all = ABOUT_THIS_GAME.map(([what, line]) => `${what} ${line}`).join(' ');
for (const [word, what] of POINTS) check(all.includes(word), `The About page's notice no longer says ${what} ("${word}")`);
check(ABOUT_THIS_GAME.every((row) => row.length === 2 && row.every((text) => typeof text === 'string' && text.trim())), 'A row of the notice is not a heading and a line');
check(!/https?:|www\./.test(`${FOR_ADULTS} ${all}`), 'The notice names a website. The page may not lead anywhere else.');
console.log(`  ✓ The notice has ${ABOUT_THIS_GAME.length} lines and covers ${POINTS.length} points`);

// ---- Settings, About shows every line, whether or not it is asking about Delete everything

for (const asking of [false, true]) {
  const page = aboutPage(asking);
  const when = asking ? ' while it asks about deleting' : '';
  check(page.includes('About this game'), `Settings, About has no "About this game" part${when}`);
  for (const [what, line] of ABOUT_THIS_GAME) check(page.includes(escapeHtml(what)) && page.includes(escapeHtml(line)), `Settings, About doesn't show this line${when}: ${what} ${line}`);
  const [kept, notice, credits] = ['What this page keeps', 'About this game', 'Credits'].map((part) => page.indexOf(part));
  check(kept >= 0 && kept < notice && notice < credits, 'The notice moved: it belongs between what the page keeps and the credits');
}
console.log('  ✓ Settings, About shows every line of it, between what the page keeps and the credits');

// ---- The title screen shows the one line

const cards = readFileSync(join(folder, 'cards.js'), 'utf8');
const from = cards.indexOf('export function createTitle(');
check(from >= 0, "cards.js has no createTitle, so this test can't find the title screen");
const next = cards.indexOf('export function', from + 1);
const title = cards.slice(from, next < 0 ? cards.length : next);
check(/import \{[^}]*\bFOR_ADULTS\b[^}]*\} from '\.\/notice\.js';/.test(cards), "cards.js doesn't take the line from notice.js any more");
check(title.includes('${FOR_ADULTS}'), 'The title screen no longer shows the line that says who the game is for');
console.log('  ✓ The title screen shows the one line');
