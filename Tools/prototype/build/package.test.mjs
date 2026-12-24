// Tools/package-web.sh makes a folder that can go on a website: the switches hold exactly the values
// it was given, a folder that can't be uploaded is refused, and nobody else's files are ever deleted.
// With the counter on, the folder also gets a privacy page, made from docs/legal/privacy-notice.md.
// It copies the built page (--from), so nothing is compiled and nothing goes online.
//
// Usage: node package.test.mjs <built web folder>

import { spawnSync } from 'node:child_process';
import { cpSync, existsSync, mkdirSync, mkdtempSync, readdirSync, readFileSync, rmSync, statSync, truncateSync, writeFileSync } from 'node:fs';
import { tmpdir } from 'node:os';
import { join, resolve } from 'node:path';
import { fileURLToPath, pathToFileURL } from 'node:url';
import { escapeHtml } from '../web/words.js';

const built = resolve(process.argv[2] || 'Saved/Prototype/web');
const repo = fileURLToPath(new URL('../../../', import.meta.url));
const script = join(repo, 'Tools/package-web.sh');
const scratch = mkdtempSync(join(tmpdir(), 'package-test-'));
process.on('exit', () => rmSync(scratch, { recursive: true, force: true }));
const check = (true_, what) => { if (!true_) throw new Error(what); };
const same = (a, b) => JSON.stringify(a) === JSON.stringify(b);

// ---- A copy of the built page to work from. GitHub builds without the sounds and pictures, which
// ---- come through Git LFS, so each pointer in the copy gets a few bytes to stand in for the file.

const filesIn = (folder) => readdirSync(folder, { recursive: true, withFileTypes: true }).filter((entry) => !entry.isDirectory()).map((entry) => join(entry.parentPath, entry.name));
const base = join(scratch, 'built');
cpSync(built, base, { recursive: true });
for (const file of filesIn(base)) {
  if (statSync(file).size < 1000 && readFileSync(file, 'utf8').startsWith('version https://git-lfs')) writeFileSync(file, 'stands in for a sound or a picture');
}

let copies = 0;
const copyOfBase = () => { const made = join(scratch, `from-${++copies}`); cpSync(base, made, { recursive: true }); return made; };
const valuesFile = (values) => { const file = join(scratch, `values-${++copies}.json`); writeFileSync(file, typeof values === 'string' ? values : JSON.stringify(values)); return file; };
// The real lines for the top of the page, with stand-ins for its two pictures.
const kit = join(scratch, 'page');
mkdirSync(kit);
cpSync(join(repo, 'docs/marketing/phone-page/head.html'), join(kit, 'head.html'));
for (const name of ['share.png', 'icon.png']) writeFileSync(join(kit, name), `stand-in for ${name}`);
function run(args, env = {}) {
  const done = spawnSync('bash', [script, '--page', kit, ...args], { encoding: 'utf8', env: { ...process.env, NODE: process.execPath, ...env } });
  return { ok: done.status === 0, said: `${done.stdout}${done.stderr}` };
}
function works(args, env) {
  const result = run(args, env);
  check(result.ok, `package-web.sh ${args.join(' ')} failed:\n${result.said}`);
  return result.said;
}
function refuses(args, words, env) {
  const result = run(args, env);
  check(!result.ok, `package-web.sh ${args.join(' ')} should have been refused. It said:\n${result.said}`);
  for (const word of [words].flat()) check(result.said.includes(word), `The refusal should say "${word}". It said:\n${result.said}`);
}
let reads = 0;
const switchesOf = async (folder) => (await import(`${pathToFileURL(join(folder, 'online.js')).href}?${++reads}`));
const snapshot = (folder) => filesIn(folder).sort().map((file) => `${file} ${readFileSync(file).toString('base64')}`).join('\n');

const OFF = { site: '', maker: '', contact: '', counter: '', adSpot: 'off', pcGame: '', ageQuestion: false };
const FULL = { site: 'https://example.com', maker: 'Sam Example', contact: 'hello@example.com', counter: 'https://count.example.com/count', adSpot: 'ours', pcGame: 'https://store.example.com/app/1', ageQuestion: true };
const inRepo = join(repo, 'Tools/prototype/web/online.js');
const untouched = readFileSync(inRepo, 'utf8');

// ---- All off

const out = join(scratch, 'upload');
let said = works(['--from', base, '--values', valuesFile(OFF), out]);
check(said.includes('none: this folder counts nothing and shows no ads'), `It didn't say that every switch is off:\n${said}`);
for (const word of ['Files: ', 'Total size: ', 'Biggest file: ', 'Cloudflare']) check(said.includes(word), `The last words lack "${word}":\n${said}`);
check(same((await switchesOf(out)).ONLINE, OFF), 'The switches in the folder are not all off');
for (const gone of ['hands', 'closeups/preview.html', 'closeups/README.md']) check(!existsSync(join(out, gone)), `${gone} is in the upload folder`);
for (const here of ['index.html', 'friends.html', 'friends/start.js', 'closeups/bud.js', 'closeups/kit.js', 'sim-js.mjs', 'report.mjs']) {
  check(!existsSync(join(base, here)) || existsSync(join(out, here)), `${here} is missing from the upload folder`);
}
check(readFileSync(join(out, 'index.html'), 'utf8') === readFileSync(join(base, 'index.html'), 'utf8') && !existsSync(join(out, 'share.png')), 'Without an address the page has to stay as it was built');
check(existsSync(`${out}.made-by-package-web`) && !filesIn(out).some((file) => file.includes('made-by')), 'The note has to be beside the folder, not in it');
works(['--from', base, out]); // the file in the repository, and a second run into the same folder
const shipped = JSON.parse(readFileSync(join(repo, 'Tools/prototype/website.json'), 'utf8'));
check(same(Object.keys(shipped), Object.keys(OFF)), 'Tools/prototype/website.json does not have the same switches as online.js');
console.log('  ✓ All switches off: the folder is made, and made again, without what nothing loads');

// ---- A full set, and values that try to break out of their quotes

works(['--from', base, '--values', valuesFile(FULL), out]);
check(same((await switchesOf(out)).ONLINE, FULL), 'A full set did not arrive as it was written');

// The counter's Off switch has to be in the settings of a page that counts, and an Off has to hold.
const kept = new Map();
globalThis.window = {};
globalThis.document = { documentElement: { style: { setProperty() {} }, classList: { toggle() {} } } };
globalThis.localStorage = { getItem: (key) => kept.get(key) ?? null, setItem: (key, value) => kept.set(key, value) };
const { ROWS, createSettings } = await import(pathToFileURL(join(out, 'settings.js')).href);
check(ROWS.some((row) => row.key === 'CountVisits'), 'A page that counts has no Off switch in its settings');
const [here, otherTab] = [createSettings(), createSettings()];
check(here.mayCount() && otherTab.mayCount(), 'A page that counts starts with counting off');
here.set('CountVisits', false);
check(!here.mayCount() && !otherTab.mayCount(), 'Off pressed in one tab has to hold in the other');
for (const tab of [here, otherTab]) {
  tab.reset();
  check(!tab.mayCount() && !createSettings().mayCount(), '"Put everything back" switched counting on again');
}
const odd = {
  ...FULL,
  maker: '</p><script>alert(1)</script> $& **[NOT A BLANK]**',
  contact: 'o\'b"`${x}</script>\\@example.com',
  counter: 'https://example.com/c?a="\'`;</script>${1}$&$\'\\n',
  pcGame: 'https://example.com/});alert(1)//',
};
works(['--from', base, '--values', valuesFile(odd), out]);
const written = await switchesOf(out);
check(same(written.ONLINE, odd), `Odd values changed on the way: ${JSON.stringify(written.ONLINE)}`);
check(written.problems().length === 0 && !readFileSync(join(out, 'online.js'), 'utf8').includes('</script>'), 'online.js is not as it should be');
const oddPage = readFileSync(join(out, 'privacy.html'), 'utf8');
check(!oddPage.includes('<script') && oddPage.includes(escapeHtml(odd.maker)) && oddPage.includes(escapeHtml(odd.contact)), `A name or an address changed the privacy page instead of standing in it:\n${oddPage}`);
console.log('  ✓ A full set arrives, and quotes and </script> stay plain text');

// ---- A switch that is on, while main.js hasn't been given the piece it is for, changes nothing.
// ---- Somebody who turned it on has to hear that.

const NOT_YET = "Not in the game yet, so these don't count, show or ask anything: ";
const asleep = join(scratch, 'asleep');
const unwired = copyOfBase();
const mainFile = join(unwired, 'main.js');
rmSync(join(unwired, 'parts', 'website.js')); // the file that puts all three in
writeFileSync(mainFile, readFileSync(mainFile, 'utf8').replace(/^import .*(count|adspot|age)\.js.*$/gm, ''));
said = works(['--from', unwired, '--values', valuesFile(FULL), asleep]);
check(said.includes(`${NOT_YET}counter, adSpot, ageQuestion`), `It didn't say which switches do nothing:\n${said}`);
writeFileSync(mainFile, `import { createCounter } from './count.js';\n${readFileSync(mainFile, 'utf8')}`);
said = works(['--from', unwired, '--values', valuesFile(FULL), asleep]);
check(said.includes(`${NOT_YET}adSpot, ageQuestion`), `It still says the counter does nothing:\n${said}`);
mkdirSync(join(unwired, 'parts'), { recursive: true });
writeFileSync(join(unwired, 'parts', 'ads.js'), "import { createAdSpot } from '../adspot.js';\n");
said = works(['--from', unwired, '--values', valuesFile(FULL), asleep]);
check(said.includes(`${NOT_YET}ageQuestion`) && !said.includes(`${NOT_YET}adSpot`), `A file in parts/ didn't count as putting the ad spot in:\n${said}`);
said = works(['--from', unwired, '--values', valuesFile(OFF), asleep]);
check(!said.includes(NOT_YET), `It talks about switches that are off:\n${said}`);
console.log('  ✓ It says which switches are on but not in the game yet');

// ---- With an address, the page gets its own title and a card for shared links

const top = readFileSync(join(out, 'index.html'), 'utf8').split('</head>')[0];
for (const [what, times] of [['<title>', 1], ['name="description"', 1], ['prototype', 0], ['{{', 0], ['property="og:image" content="https://example.com/share.png"', 1], ['property="og:url" content="https://example.com/"', 1], ['name="viewport"', 1], ['rel="stylesheet"', (readFileSync(join(base, 'index.html'), 'utf8').match(/rel="stylesheet"/g) || []).length]]) {
  check(top.split(what).length - 1 === times, `The top of the page should have ${what} ${times} times:\n${top}`);
}
const [, title] = top.match(/<title>(.*)<\/title>/);
const [, line] = top.match(/name="description" content="([^"]*)"/);
check(title.length <= 60 && line.length <= 155, `Search pages cut off a title over 60 characters and a description over 155. These have ${title.length} and ${line.length}`);
for (const name of ['share.png', 'icon.png']) check(readFileSync(join(out, name), 'utf8') === `stand-in for ${name}`, `${name} didn't come along`);
const words = readFileSync(join(repo, 'docs/marketing/phone-game-page.md'), 'utf8');
for (const said_ of [title, line, top.match(/og:description" content="([^"]*)"/)[1]]) check(words.includes(said_), `docs/marketing/phone-game-page.md doesn't have these words, which are in phone-page/head.html: ${said_}`);
console.log('  ✓ With an address, the page gets its title, its description and a picture for shared links');

// ---- With the counter on, the folder gets a privacy page. The words are in one place, the legal notice.

const HEADING = '### On its own website, with the counter on';
const notice = readFileSync(join(repo, 'docs/legal/privacy-notice.md'), 'utf8');
const quote = notice.slice(notice.indexOf(HEADING)).match(/^(?:>.*\n)+/m)[0];
const headings = [...quote.matchAll(/^> \*\*([^*]+)\*\*$/gm)].map((found) => escapeHtml(found[1]));
const links = [...quote.matchAll(/\]\((https:[^)]+)\)/g)].map((found) => found[1]);
const paged = join(scratch, 'paged');
said = works(['--from', base, '--values', valuesFile(FULL), paged]);
check(said.includes('privacy.html') && said.includes('privacy-notice.md'), `It didn't say where the privacy page came from:\n${said}`);
const privacy = readFileSync(join(paged, 'privacy.html'), 'utf8');
for (const what of ['<!doctype html>', '<html lang="en">', 'name="viewport"', '<title>Privacy in Felonious Activity</title>', FULL.maker, FULL.contact, '<li><strong>Your run,</strong>', '<a href="index.html">Back to the game</a>']) {
  check(privacy.includes(what), `The privacy page lacks ${what}:\n${privacy}`);
}
check(headings.length > 1 && privacy.includes(`<h1>${headings[0]}</h1>`), `The first heading of the notice isn't the page's h1:\n${privacy}`);
for (const heading of headings.slice(1)) check(privacy.includes(`<h2>${heading}</h2>`), `The privacy page lacks the heading ${heading}`);
check(links.length === 2, `The notice should have two outside links, and this test found ${links.length}`);
for (const link of links) check(privacy.includes(`<a href="${link}" target="_blank" rel="noopener noreferrer">`), `The privacy page lacks the link to ${link}`);
check(!/\*\*|`|\]\(|\[[A-Z]|<script|<link|<img|src=|@import|url\(/.test(privacy), `The privacy page has leftover Markdown, a blank, a script or an outside file:\n${privacy}`);
said = works(['--from', base, '--values', valuesFile(OFF), paged]);
check(!existsSync(join(paged, 'privacy.html')) && !said.includes('privacy.html'), `With the counter off there is no privacy page:\n${said}`);
const stale = copyOfBase();
writeFileSync(join(stale, 'privacy.html'), 'words from an earlier run');
works(['--from', stale, '--values', valuesFile(OFF), paged]);
check(!existsSync(join(paged, 'privacy.html')), 'An old privacy page came along with the counter off');
console.log('  ✓ The counter on gives a privacy page from the legal notice, and off gives none');

// ---- A notice that can't be turned into the whole page is refused. --notice reads another document.

const otherNotice = (text) => { const file = join(scratch, `notice-${++copies}.md`); writeFileSync(file, text); return file; };
const changed = (from, to) => { check(notice.includes(from), `The notice no longer says "${from}", so this test has to follow`); return otherNotice(notice.replace(from, () => to)); };
const spot = 'I keep the totals for as long as the game is online.';
works(['--from', base, '--values', valuesFile(FULL), paged]);
const lastPage = snapshot(paged);
for (const [file, words_] of [
  [changed(spot, 'I keep the totals until `[DATE]`.'), '[DATE]'],
  [changed(spot, 'I keep **the totals.'), '**'],
  [changed(spot, 'I keep `the totals`.'), '`'],
  [changed(spot, 'I keep [the totals](README.md).'), ']('],
  [changed(HEADING, '### Something else'), 'On its own website, with the counter on'],
  // The next quote block in the document is another notice, so it must not be taken instead.
  [otherNotice(`${HEADING}\n\nNo words yet.\n\n### Next\n\n> Another notice.\n`), 'quote block'],
  [join(scratch, 'no-such-notice.md'), "Can't read"],
]) refuses(['--from', base, '--notice', file, '--values', valuesFile(FULL), paged], words_);
check(snapshot(paged) === lastPage, 'A refused notice changed the folder');
works(['--from', base, '--notice', join(scratch, 'no-such-notice.md'), '--values', valuesFile(OFF), paged]); // no page, no need for words
console.log('  ✓ A notice with another blank, unknown Markdown or no words for this page is refused');

// ---- Refused, and the last good folder stays as it was

const good = snapshot(out);
refuses(['--from', base, '--values', valuesFile({ ...FULL, contact: '' }), out], ['contact', 'privacy notice']);
refuses(['--from', base, '--values', valuesFile({ ...OFF, popups: true }), out], 'popups');
refuses(['--from', base, '--values', valuesFile('{ site: nothing'), out], "Can't read the values");
refuses(['--from', base, '--values', valuesFile('null'), out], 'between { and }');

const big = copyOfBase();
writeFileSync(join(big, 'huge.bin'), '');
truncateSync(join(big, 'huge.bin'), 25 * 1024 * 1024 + 1);
refuses(['--from', big, out], ['huge.bin', '25 MiB']);

const many = copyOfBase();
mkdirSync(join(many, 'extra'));
for (let one = 0; one < 1001; one++) writeFileSync(join(many, 'extra', `${one}.txt`), '');
refuses(['--from', many, out], ['files, and Cloudflare takes 1000']);

const pointer = copyOfBase();
writeFileSync(join(pointer, 'sounds', 'knock.mp3'), 'version https://git-lfs.github.com/spec/v1\noid sha256:0\nsize 1\n');
refuses(['--from', pointer, out], ['sounds/knock.mp3', 'git lfs pull']);

const headless = copyOfBase();
rmSync(join(headless, 'index.html'));
refuses(['--from', headless, out], 'index.html is missing');

const telling = copyOfBase();
writeFileSync(join(telling, 'note.js'), '// built in /home/somebody-testing/game\n');
refuses(['--from', telling, out], ['note.js', 'home folder'], { HOME: '/home/somebody-testing' });
works(['--from', telling, join(scratch, 'other-home')], { HOME: '/home/somebody' }); // a longer name is somebody else
check(snapshot(out) === good, 'A refused run changed the folder');
console.log('  ✓ A bad set, a file too big, too many files, an LFS pointer, no index.html and a home folder are refused');

// ---- Somebody else's files

const theirs = join(scratch, 'theirs');
mkdirSync(theirs);
writeFileSync(join(theirs, 'holiday.txt'), 'keep me');
refuses(['--from', base, theirs], "didn't make");
check(readFileSync(join(theirs, 'holiday.txt'), 'utf8') === 'keep me' && readdirSync(theirs).length === 1, 'Somebody else\'s folder was changed');

writeFileSync(join(out, 'ads.txt'), 'added by hand');
refuses(['--from', base, out], 'ads.txt');
check(readFileSync(join(out, 'ads.txt'), 'utf8') === 'added by hand', 'A file added by hand was deleted');
rmSync(join(out, 'ads.txt'));
writeFileSync(join(out, 'style.css'), 'changed by hand');
refuses(['--from', base, out], 'style.css');
rmSync(out, { recursive: true });
mkdirSync(out); // the note is still there, and the folder is somebody's own now
writeFileSync(join(out, 'index.html'), 'my own page');
refuses(['--from', base, out], 'index.html');
rmSync(out, { recursive: true });
console.log("  ✓ A folder with somebody else's files, or with files changed by hand, is left alone");

// ---- The zip for itch.io

const zip = `${out}.zip`;
works(['--from', base, '--zip', out]);
const listed = spawnSync('python3', ['-I', '-m', 'zipfile', '-l', zip], { encoding: 'utf8' }).stdout.split('\n').map((line) => line.split(' ')[0]);
check(listed.includes('index.html') && listed.includes('sounds/knock.mp3'), 'The zip does not have index.html at its top');
works(['--from', base, '--zip', out]);
works(['--from', base, out]);
check(!existsSync(zip), 'A zip with old values was left behind');
writeFileSync(zip, 'mine');
refuses(['--from', base, '--zip', out], 'already there');
check(readFileSync(zip, 'utf8') === 'mine', "Somebody else's zip was replaced");
console.log('  ✓ The zip has index.html at its top, and only a zip the script made is replaced or removed');

// ---- A file the page does name stays

const named = copyOfBase();
writeFileSync(join(named, 'later.js'), "import('./hands/pick.js');\n");
mkdirSync(join(named, 'hands'), { recursive: true });
writeFileSync(join(named, 'hands', 'pick.js'), '');
said = works(['--from', named, join(scratch, 'named')]);
check(existsSync(join(scratch, 'named', 'hands', 'pick.js')) && said.includes('Kept hands'), 'hands/ was left out although a script loads it');
console.log('  ✓ What a script of the page loads is kept');

check(readFileSync(inRepo, 'utf8') === untouched, 'web/online.js in the repository was changed');
