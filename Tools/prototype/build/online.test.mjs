// The switches for a website of the game's own (web/online.js) are all off in the page we build,
// and the page has no way to talk to anybody else: no address of another site in its files, and
// none of the browser's tools for a line that stays open. It reads the files, so it needs no browser.
//
// Usage: node online.test.mjs <built web folder>

import { readdirSync, readFileSync } from 'node:fs';
import { extname, join, resolve } from 'node:path';
import { pathToFileURL } from 'node:url';

const folder = resolve(process.argv[2] || 'Saved/Prototype/web');
const check = (true_, what) => { if (!true_) throw new Error(what); };
const { AD_SPOTS, ONLINE, problems, turnedOn } = await import(pathToFileURL(join(folder, 'online.js')).href);

// ---- Off, and nobody can turn one on while the page runs

check(turnedOn().length === 0, `These are on in web/online.js, and have to be off there: ${turnedOn().join(', ')}`);
check(Object.isFrozen(ONLINE), 'The switches can be changed while the page runs');
check(ONLINE.adSpot === 'off' && AD_SPOTS.includes('off'), 'The ad spot is not off');
check(problems().length === 0, `The switches as they are have a problem: ${problems().join(' ')}`);
console.log(`  ✓ All ${Object.keys(ONLINE).length} switches are off: ${Object.keys(ONLINE).join(', ')}`);

// ---- A set that can't go out is refused, with the reason

const ready = { site: 'https://example.com', maker: 'Somebody', contact: 'hello@example.com', counter: 'https://count.example.com/count', adSpot: 'ours', pcGame: 'https://store.example.com/app/1', ageQuestion: true };
check(problems(ready).length === 0, `A complete set was refused: ${problems(ready).join(' ')}`);
check(turnedOn(ready).length === Object.keys(ONLINE).length, 'A complete set has a switch that reads as off');
check(problems({ ...ONLINE, adSpot: 'ours', pcGame: ready.pcGame }).length === 0, 'Our own card was refused, although it knows what to open');
const REFUSED = [ // what is changed in the complete set, and a word of the reason
  [{ site: 'http://example.com' }, 'site'], [{ site: 'https://example.com/play' }, 'site'], [{ site: '' }, 'site'],
  [{ contact: 'example.com' }, 'contact'], [{ contact: '' }, 'contact'], [{ maker: ' ' }, 'maker'], [{ adSpot: 'off', ageQuestion: false }, 'ageQuestion'], [{ counter: 'count.example.com' }, 'counter'],
  [{ adSpot: 'everywhere' }, 'adSpot'], [{ adSpot: 'google' }, 'adSpot'], [{ adSpot: 'ours', pcGame: '' }, 'pcGame'], [{ pcGame: 'steam' }, 'pcGame'],
  [{ ageQuestion: false }, 'ageQuestion'], [{ ageQuestion: 'yes' }, 'ageQuestion'], [{ counter: undefined }, 'counter'], [{ popups: true }, 'popups'],
];
for (const [change, word] of REFUSED) {
  const said = problems({ ...ready, ...change });
  check(said.some((what) => what.includes(`"${word}"`)), `${JSON.stringify(change)} should be refused for "${word}". It said: ${said.join(' ') || 'nothing'}`);
}
console.log(`  ✓ ${REFUSED.length} sets that can't go out are refused, each with its reason`);

// ---- Nothing in the page's files leads to somebody else

const READ = new Set(['.html', '.js', '.mjs', '.css', '.json', '.svg', '.webmanifest']);
const NAMES_ONLY = /^http:\/\/www\.w3\.org\//; // the name of a drawing's language. No browser ever asks for it
// Notes in the code may name a page to read. Every note has a space or nothing in front of it, and no address does.
const withoutNotes = (text) => text.replace(/\/\*[\s\S]*?\*\//g, ' ').replace(/<!--[\s\S]*?-->/g, ' ').replace(/(^|\s)\/\/.*$/gm, '$1');
const ADDRESS = /\b(?:https?|wss?):\/\/[^\s'"`)<>\\]+|(?:\b(?:src|href|action)\s*=\s*["']?|url\(\s*["']?|["'`])\/\/[a-z0-9-]+(?:\.[a-z0-9-]+)+/gi;
const OPEN_LINE = /\b(?:WebSocket|EventSource|RTCPeerConnection|WebTransport|sendBeacon)\b/g;
// The one open line there is: the friends page's, to the room program on a home PC that served
// the page itself. It may be there only while its address is made from the page's own.
const ownRoomOnly = (name, bare) => name.replace('\\', '/') === 'friends/wire.js'
  && (bare.match(/new WebSocket\([^;]*/g) || []).join() === 'new WebSocket(ownRoom(code))'
  && bare.includes('new URL(`../room?code=${code}`, import.meta.url)');
const leadsAway = (text, name = '') => {
  const bare = withoutNotes(text);
  const lines = ownRoomOnly(name, bare) ? [] : bare.match(OPEN_LINE) || [];
  return [...(bare.match(ADDRESS) || []).filter((found) => !NAMES_ONLY.test(found)), ...lines];
};

// First that it sees what it should, or a clean result would say nothing.
for (const bad of ["fetch('https://count.example.com/count')", '<script src="//ads.example.com/ads.js"></script>', "a.src = '//ads.example.com/x.png'", 'background: url(https://example.com/a.png)', 'new WebSocket(at)', 'navigator.sendBeacon(at, what)']) {
  check(leadsAway(bad).length, `The search misses this: ${bad}`);
}
for (const fine of ["createElementNS('http://www.w3.org/2000/svg', 'g')", '  // read https://example.com/page', "fetch('sounds/knock.mp3')", 'const half = a / 2; // a note', '/* https://example.com */ let a;']) {
  check(!leadsAway(fine).length, `The search takes this for an address: ${fine}`);
}

const files = readdirSync(folder, { recursive: true }).map(String).filter((name) => READ.has(extname(name).toLowerCase()));
check(files.length > 30, `Only ${files.length} files to read in ${folder}. Is it the built page?`);
// The exception is that one line and no other.
const socket = 'const url = new URL(`../room?code=${code}`, import.meta.url); new WebSocket(ownRoom(code));';
check(!leadsAway(socket, 'friends/wire.js').length, 'The friends page may reach the program that served it');
check(leadsAway(`${socket} new WebSocket(at);`, 'friends/wire.js').length, 'but nobody else');
check(leadsAway(socket, 'main.js').length, 'and only from the friends page');
const away = files.flatMap((name) => leadsAway(readFileSync(join(folder, name), 'utf8'), name).map((what) => `${name}: ${what.slice(0, 120)}`));
check(!away.length, `The page can reach somebody else while every switch is off:\n    ${away.join('\n    ')}`);
console.log(`  ✓ ${files.length} files read, and none leads to another site`);
