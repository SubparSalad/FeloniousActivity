// The part of Tools/package-web.sh that reads files: it puts the website's values into a copy of
// the built page and says whether that folder can be uploaded. Not meant to be run by itself.
//
// Usage: node package-web.mjs values <online.js> <values.json>
//        node package-web.mjs folder <copy of the built page> <values.json> <summary to write> <1 with a zip> <folder of head.html and its pictures>

import { copyFileSync, existsSync, readdirSync, readFileSync, rmSync, statSync, writeFileSync } from 'node:fs';
import { homedir } from 'node:os';
import { join, resolve } from 'node:path';
import { pathToFileURL } from 'node:url';

const MOST_FILES = 1000; // Cloudflare's limit for a folder that is dragged in, and itch.io's too
const BIGGEST_FILE = 25 * 1024 * 1024; // Cloudflare's limit for one file. itch.io's is higher
const MOST_FOR_ITCH = 500 * 1000 * 1000; // itch.io's limit for everything in the zip together

// What is in the built page but not for players. Each is left out only while nothing else names it
// as a file to load. friends.html and friends/ stay: a page of their own that players can open.
const LEFT_OUT = [
  // The hand games being tried. Their page, hands.html, is never built.
  { path: 'hands', named: /["'`](?:\.{0,2}\/)*(?:[\w-]+\/)*hands\// },
  // The gallery of close-up drawings, and the notes for whoever draws them.
  { path: 'closeups/preview.html', named: /["'`](?:\.{0,2}\/)*(?:closeups\/)?preview\.html["'`?#]/ },
  { path: 'closeups/README.md', named: /["'`](?:\.{0,2}\/)*(?:closeups\/)?README\.md["'`?#]/ },
];

const stop = (...sentences) => {
  console.error(sentences.join('\n'));
  process.exit(1);
};
const load = (file, tag = '') => import(pathToFileURL(resolve(file)).href + tag);

function readValues(file) {
  let values;
  try {
    values = JSON.parse(readFileSync(file, 'utf8'));
  } catch (trouble) {
    stop(`Can't read the values in ${file}: ${trouble.message}`, 'Compare it with Tools/prototype/website.json: every name and text needs double quotes.');
  }
  if (!values || typeof values !== 'object' || Array.isArray(values)) stop(`${file} has to hold the switches between { and }, like Tools/prototype/website.json.`);
  return values;
}

function mustPass(problems, values, file) {
  const wrong = problems(values);
  if (wrong.length) stop(`The values in ${file} can't go out:`, ...wrong.map((what) => `  ${what}`), 'Change them in that file and run this again.');
}

// Every file in the folder, as paths from it.
const filesIn = (folder, under = '') => readdirSync(join(folder, under), { withFileTypes: true }).flatMap((entry) => {
  const name = under ? `${under}/${entry.name}` : entry.name;
  return entry.isDirectory() ? filesIn(folder, name) : [name];
});

const size = (bytes) => (bytes < 1024 * 1024 ? `${(bytes / 1024).toFixed(0)} KiB` : `${(bytes / 1024 / 1024).toFixed(1)} MiB`);

// Puts the values into the copy's online.js. They are only ever data: JSON.stringify writes each
// one as a finished piece of text, so a quote or a tag in it stays a quote or a tag.
async function writeValues(folder, values, valuesFile) {
  const file = join(folder, 'online.js');
  if (!existsSync(file)) stop("online.js is missing, so this isn't a whole built page. Build it again with: bash Tools/build-prototype.sh");
  const before = await load(file);
  mustPass(before.problems, values, valuesFile);
  const block = /^export const ONLINE = Object\.freeze\(\{$[\s\S]*?^\}\);$/m;
  const source = readFileSync(file, 'utf8');
  if (!block.test(source)) stop("Can't find the list of switches in online.js. If its shape changed, Tools/prototype/build/package-web.mjs has to follow.");
  const lines = Object.keys(before.ONLINE).map((name) => `  ${name}: ${JSON.stringify(values[name]).replace(/</g, '\\u003c')},`);
  writeFileSync(file, source.replace(block, () => ['export const ONLINE = Object.freeze({', ...lines, '});'].join('\n')));
  // Read it back, as a browser would.
  const after = await load(file, '?written');
  mustPass(after.problems, after.ONLINE, valuesFile);
  if (Object.keys(after.ONLINE).some((name) => after.ONLINE[name] !== values[name])) stop("online.js doesn't hold the values that were written into it.");
  return after.turnedOn();
}

// The title, the description and the card for shared links, for a page that has an address. A card needs
// full addresses, so these lines only go into the copy. problems() lets nothing but a plain address
// through as "site", so it can't close the quotes it's put between.
const PICTURES = ['share.png', 'icon.png'];
function dress(folder, site, page) {
  if (!site) return ['Title: still the prototype\'s. The website\'s own goes in once "site" has an address'];
  for (const name of ['head.html', ...PICTURES]) if (!existsSync(join(page, name))) stop(`${name} is missing from ${page}. The page's title and its card for shared links need it.`);
  const file = join(folder, 'index.html');
  if (!existsSync(file)) return []; // check() says so
  const lines = readFileSync(join(page, 'head.html'), 'utf8').replace(/<!--[\s\S]*?-->\s*/g, '').replaceAll('{{SITE}}', site).trim();
  const before = readFileSync(file, 'utf8');
  const bare = before.replace(/^<title>.*<\/title>\n/m, '').replace(/^<meta name="(?:description|claude:search)".*>\n/gm, '');
  if (/<title>|<meta name="description"/.test(bare) || !bare.includes('</head>')) stop("Can't find where the title goes in index.html. If its top changed shape, Tools/prototype/build/package-web.mjs has to follow.");
  writeFileSync(file, bare.replace('</head>', () => `${lines}\n</head>`));
  for (const name of PICTURES) copyFileSync(join(page, name), join(folder, name));
  return [`Title: ${lines.match(/<title>(.*)<\/title>/)?.[1] ?? 'none in head.html'}`];
}

function leaveOut(folder) {
  const left = [];
  const kept = [];
  for (const { path, named } of LEFT_OUT) {
    if (!existsSync(join(folder, path))) continue;
    const asks = filesIn(folder).find((name) => !name.startsWith(`${path}/`) && name !== path
      && /\.(html|js|mjs|css|json)$/.test(name) && named.test(readFileSync(join(folder, name), 'utf8')));
    if (asks) kept.push(`Kept ${path}, because ${asks} names it.`);
    else {
      rmSync(join(folder, path), { recursive: true });
      left.push(path);
    }
  }
  return [...(left.length ? [`Left out, as nothing in the page loads it: ${left.join(', ')}`] : []), ...kept];
}

// Everything that would make the upload fail, or put something on the web that shouldn't be there.
function check(folder, zipped) {
  const files = filesIn(folder).map((name) => ({ name, bytes: statSync(join(folder, name)).size }));
  const total = files.reduce((sum, file) => sum + file.bytes, 0);
  const wrong = [];
  if (!files.some((file) => file.name === 'index.html')) wrong.push('index.html is missing, so a website would have no first page. Build it again with: bash Tools/build-prototype.sh');
  if (files.length > MOST_FILES) wrong.push(`There are ${files.length} files, and Cloudflare takes ${MOST_FILES} in a folder that is dragged in. Look for what doesn't belong in the build.`);
  for (const file of files.filter((one) => one.bytes > BIGGEST_FILE)) wrong.push(`${file.name} is ${size(file.bytes)}, and Cloudflare takes files up to 25 MiB. Make it smaller or take it out of the game.`);
  if (zipped && total > MOST_FOR_ITCH) wrong.push(`All files together are ${size(total)}, and itch.io takes 500 MB. Run this without --zip, or make the game smaller.`);
  const home = (process.env.HOME || homedir()).replace(/\/+$/, '');
  const pointers = [];
  for (const file of files.filter((one) => one.bytes <= BIGGEST_FILE)) {
    const inside = readFileSync(join(folder, file.name));
    if (inside.subarray(0, 23).toString() === 'version https://git-lfs') pointers.push(file.name);
    // /home/sam is found, and /home/samples is something else.
    for (let at = home ? inside.indexOf(home) : -1; at >= 0; at = inside.indexOf(home, at + 1)) {
      if (!/[A-Za-z0-9_-]/.test(String.fromCharCode(inside[at + Buffer.byteLength(home)] || 0))) {
        wrong.push(`${file.name} names your home folder, which often holds your name. Take that line out of the file it's built from, then build again.`);
        break;
      }
    }
  }
  if (pointers.length) wrong.push(`${pointers.length} sounds, pictures or fonts were never downloaded, such as ${pointers[0]}. Run: git lfs pull   then build again.`);
  if (wrong.length) stop('This folder is not ready to upload, and nothing was changed:', ...wrong.map((what) => `  ${what}`));
  return { files, total };
}

const [mode, target, valuesFile, summaryFile, zipped, page] = process.argv.slice(2);
const values = readValues(valuesFile);
// The piece each switch turns on. main.js puts them into the game.
const PIECES = { counter: 'count.js', adSpot: 'adspot.js', ageQuestion: 'age.js' };

if (mode === 'values') {
  mustPass((await load(target)).problems, values, valuesFile);
} else {
  const left = leaveOut(target);
  const on = await writeValues(target, values, valuesFile);
  const dressed = dress(target, values.site, page);
  const { files, total } = check(target, zipped === '1');
  const biggest = files.reduce((most, file) => (file.bytes > most.bytes ? file : most));
  const main = readFileSync(join(target, 'main.js'), 'utf8');
  const asleep = on.filter((name) => PIECES[name] && !main.includes(`'./${PIECES[name]}'`));
  writeFileSync(summaryFile, [
    `Files: ${files.length}`,
    `Total size: ${size(total)}`,
    `Biggest file: ${biggest.name}, ${size(biggest.bytes)}`,
    `Switches on: ${on.length ? on.join(', ') : 'none: this folder counts nothing and shows no ads'}`,
    ...(asleep.length ? [`Not in the game yet, so these don't count, show or ask anything: ${asleep.join(', ')}`] : []),
    ...dressed,
    ...left,
  ].join('\n') + '\n');
}
