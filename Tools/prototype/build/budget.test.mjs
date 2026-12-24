// The size check itself (budget.mjs): that it fails for what it must, and for nothing else.
//
// Each test makes a small made-up page in a scratch folder and runs the check on it, the way
// Tools/test-prototype.sh runs it on the real page. Where there is a Chrome the check visits the
// page, and where there is none it guesses from index.html. Most made-up pages say the same to
// both: the title is up at once, and what the page asks for by itself is a line in its index.html.
// A few tests are about what only a browser can see, such as how long the title takes. Without a
// Chrome those are skipped, and they say so.
//
// Usage: node budget.test.mjs [the built page's folder, which isn't used] [a part of one test's name]

import { spawnSync } from 'node:child_process';
import { randomBytes } from 'node:crypto';
import { copyFileSync, mkdirSync, mkdtempSync, readFileSync, rmSync, writeFileSync } from 'node:fs';
import { tmpdir } from 'node:os';
import { dirname, join } from 'node:path';
import { fileURLToPath } from 'node:url';

const BUDGET = join(dirname(fileURLToPath(import.meta.url)), 'budget.mjs');
const KB = 1024;
const MB = 1024 * KB;

const scratch = mkdtempSync(join(tmpdir(), 'budget-test-'));
process.on('exit', () => rmSync(scratch, { recursive: true, force: true }));

// The same check with no browser to find, as on a PC without Chrome: a copy whose list of places
// to look for one is empty. It is the real check in every other line.
function withoutChrome() {
  const copy = join(scratch, 'no-chrome');
  mkdirSync(copy, { recursive: true });
  const real = readFileSync(BUDGET, 'utf8');
  const blind = real.replace(/^const LOOKED_FOR = \[.*\];$/m, 'const LOOKED_FOR = [];');
  if (blind === real) throw new Error("budget.mjs no longer keeps its list of browsers on one line that starts with \"const LOOKED_FOR = [\", so this test can't empty it.");
  writeFileSync(join(copy, 'budget.mjs'), blind);
  copyFileSync(join(dirname(BUDGET), 'first-touch.mjs'), join(copy, 'first-touch.mjs'));
  return join(copy, 'budget.mjs');
}

// Makes a page and runs the check on it. `files` gives each file's size in bytes: they are
// filled with noise, which doesn't zip, so a file weighs what it says. A file given as words
// holds those words instead. `early` names the ones the
// page asks for by itself, before anybody touches it. A page can also get more lines in its head,
// or another script than the one that puts the title up at once. `blind` runs the check with no
// browser to find.
let pages = 0;
function checked(files, early = [], { head = '', script = 'window.fa = {};', blind = false } = {}) {
  pages += 1;
  const folder = join(scratch, `page-${pages}`);
  for (const [name, bytes] of Object.entries(files)) {
    mkdirSync(dirname(join(folder, name)), { recursive: true });
    writeFileSync(join(folder, name), typeof bytes === 'string' ? bytes : randomBytes(bytes));
  }
  const asks = early.map((name) => `<link rel="preload" as="fetch" crossorigin href="${name}">`).join('');
  mkdirSync(folder, { recursive: true });
  writeFileSync(join(folder, 'index.html'), `<!doctype html><html><head><meta charset="utf-8"><title>A made-up page</title>${asks}${head}</head><body><script>${script}</script></body></html>`);
  // The check gets this run's own surroundings, so it starts Chrome just as the real page's check
  // does at the end of Tools/test-prototype.sh: on GitHub that is with $CI set, which makes a
  // missing Chrome a failure and starts Chrome without its sandbox. A blind run has no $CI or
  // $CHROME, as on a PC without Chrome, where a missing one is a loud note and no failure.
  const { CI: _, CHROME: __, ...bare } = process.env;
  const run = spawnSync(process.execPath, [blind ? withoutChrome() : BUDGET, folder], { encoding: 'utf8', env: blind ? bare : process.env, timeout: 120000 });
  const said = `${run.stdout}${run.stderr}`;
  return { code: run.status, said, guessed: said.includes('only a guess from index.html') };
}

const check = (true_, what) => { if (!true_) throw new Error(what); };
const told = (said) => `The check said:\n${said.trim().split('\n').map((line) => `        ${line}`).join('\n')}`;
// What a test answers when the check had no browser and the test is about what only one can see.
const NO_BROWSER = 'no Chrome was found, and only a browser can see this';
// What Git LFS leaves in a file's place where the file was never downloaded, as in GitHub's checks.
const lfsPointer = (bytes) => `version https://git-lfs.github.com/spec/v1\noid sha256:${'a'.repeat(64)}\nsize ${bytes}\n`;

const tests = {
  'pictures, sounds, fonts and music have no limit: a page with 5 MB of pictures and 6 MB of music passes'() {
    const { code, said } = checked({ 'rooms/closet.webp': 5 * MB, 'music/day.ogg': 6 * MB });
    check(code === 0, `the check failed (it ended with ${code}), and it should only print these sizes. ${told(said)}`);
    check(!/^OVER/m.test(said), `nothing is over. ${told(said)}`);
  },

  'and it still says how much there is, and how long a slow phone takes to fetch it'() {
    const { said } = checked({ 'rooms/closet.webp': 5 * MB, 'music/day.ogg': 6 * MB });
    // 1.6 Mbps is 200,000 bytes a second: 5 MB takes 26 seconds and 6 MB takes 31.
    check(/^SIZE  Pictures, sounds and fonts in the folder: 5120\.0 KB\. No budget: a slow phone fetches it in about 26 s\.$/m.test(said), `the pictures' line is missing or says something else. ${told(said)}`);
    check(/^SIZE  Music in the folder: 6144\.0 KB\. No budget: a slow phone fetches it in about 31 s\.$/m.test(said), `the music's line is missing or says something else. ${told(said)}`);
  },

  'the start keeps its limit: a page that asks for 500 KB by itself fails'() {
    const { code, said } = checked({ 'game.js': 500 * KB }, ['game.js']);
    check(code === 1, `the check ended with ${code}, and a start of 500 KB is over the 450. ${told(said)}`);
    check(/^OVER  Files before the title screen, zipped/m.test(said), `it doesn't say the start is over. ${told(said)}`);
    check(/^FAILED: .*files before the title screen/m.test(said), `its last line doesn't name the start. ${told(said)}`);
  },

  'a page whose title is up before its pictures have arrived is still timed'() {
    // The title of this page comes up at once, and 80 KB arrive in the quiet second after it.
    const { code, said, guessed } = checked({ 'title.js': 2 * KB, 'late.webp': 80 * KB }, ['title.js', 'late.webp']);
    if (guessed && !/didn't take hold/.test(said)) return NO_BROWSER;
    check(!/didn't take hold/.test(said), `what arrived after the title was held against the time to the title. ${told(said)}`);
    check(code === 0 && /^OK    Time to the title screen on a slow phone: \d\.\d\d s\./m.test(said), `the check ended with ${code}, and it should have timed this page and passed it. ${told(said)}`);
    return undefined;
  },

  'a file that is only its place in Git LFS, as on GitHub, weighs what the real file does'() {
    const { code, said } = checked({ 'title.js': 2 * KB, 'title/room.webp': lfsPointer(80 * KB) }, ['title.js', 'title/room.webp']);
    const line = said.match(/^ {6}All of them: (.*)$/m)?.[1] ?? '';
    check(code === 0, `the check failed (it ended with ${code}), and 82 KB is within the start. ${told(said)}`);
    check(/title\/room\.webp 80\.\d KB/.test(line), `the picture should be listed at the 80 KB its place in Git LFS states, and the line is "${line}". ${told(said)}`);
    const over = checked({ 'title/room.webp': lfsPointer(500 * KB) }, ['title/room.webp']);
    check(over.code === 1 && /^OVER  Files before the title screen, zipped/m.test(over.said), `a picture of 500 KB that was never downloaded should put the start over, and the check ended with ${over.code}. ${told(over.said)}`);
  },

  'a font waits for the screen that shows it, unless the list of fonts says it comes with the title'() {
    const list = JSON.stringify({ fonts: { 'game.woff2': { with_the_title: true }, 'hand.woff2': { with_the_title: false } } });
    const files = { 'fonts/fonts.json': list, 'fonts/game.woff2': 20 * KB, 'fonts/hand.woff2': 40 * KB };
    const fine = checked(files, ['fonts/game.woff2']);
    check(fine.code === 0, `the check failed (it ended with ${fine.code}), and the page asks only for the font that comes with the title. ${told(fine.said)}`);
    const { code, said } = checked(files, ['fonts/game.woff2', 'fonts/hand.woff2']);
    check(code === 1, `the check ended with ${code}, and a font that should wait was asked for before the title. ${told(said)}`);
    check(/^OVER  Fonts asked for before the title screen that fonts\/fonts\.json doesn't put with the title: fonts\/hand\.woff2\./m.test(said), `it doesn't name the font. ${told(said)}`);
    check(/^FAILED: .*fonts the title doesn't need/m.test(said), `its last line doesn't name the fonts. ${told(said)}`);
  },

  'a font asked for before the title fails in a page that has no list of fonts'() {
    const { code, said } = checked({ 'fonts/game.woff2': 20 * KB }, ['fonts/game.woff2']);
    check(code === 1 && /^OVER  Fonts asked for before the title screen that fonts\/fonts\.json doesn't put with the title: fonts\/game\.woff2\./m.test(said), `the check ended with ${code}, and no list says this font comes with the title. ${told(said)}`);
  },

  'music waits for the first touch: a page that asks for a music file by itself fails, however small the file'() {
    const { code, said } = checked({ 'music/day.ogg': 20 * KB }, ['music/day.ogg']);
    check(code === 1, `the check ended with ${code}, and music was asked for before the title. ${told(said)}`);
    check(/^OVER  Asked for before the title screen, where it has to wait for the first touch: music\/day\.ogg$/m.test(said), `it doesn't name the music file. ${told(said)}`);
  },

  'so do a close-up drawing and a rendered place: a page that asks for either by itself fails, and the check names them'() {
    const { code, said } = checked({ 'closeups/bud.js': 2 * KB, 'pictures/closet/back.webp': 30 * KB, 'title.js': 2 * KB }, ['closeups/bud.js', 'pictures/closet/back.webp', 'title.js']);
    check(code === 1, `the check ended with ${code}, and two files were asked for that have to wait for the first touch. ${told(said)}`);
    const line = said.match(/^OVER  Asked for before the title screen, where it has to wait for the first touch: (.*)$/m)?.[1] ?? '';
    check(line.split(', ').sort().join() === 'closeups/bud.js,pictures/closet/back.webp', `it should name closeups/bud.js and pictures/closet/back.webp, and nothing else. ${told(said)}`);
  },

  'a page that leaves them for the first touch passes'() {
    const { code, said } = checked({ 'closeups/bud.js': 2 * KB, 'pictures/closet/back.webp': 30 * KB, 'music/day.ogg': 20 * KB, 'title.js': 2 * KB }, ['title.js']);
    check(code === 0, `the check failed (it ended with ${code}), and the page asks for none of them by itself. ${told(said)}`);
  },

  'the check lists everything the start is made of, the biggest first'() {
    const { said } = checked({ 'title.js': 30 * KB, 'look.css': 10 * KB, 'later.js': 50 * KB }, ['title.js', 'look.css']);
    const line = said.match(/^ {6}All of them: (.*)$/m)?.[1] ?? '';
    const names = line.split(', ').map((part) => part.replace(/ [\d.]+ KB\.?$/, ''));
    check(names.join() === 'title.js,look.css,index.html', `it should list title.js, look.css and index.html in that order, and it lists "${line}". ${told(said)}`);
    check(/title\.js 30\.\d KB, look\.css 10\.\d KB/.test(line), `each should come with its zipped size, and the line is "${line}". ${told(said)}`);
  },

  'everything in the music folder waits, a list of the pieces as much as a recording'() {
    const { code, said } = checked({ 'music/list.json': 1 * KB }, ['music/list.json']);
    check(code === 1, `the check ended with ${code}, and a file in the music folder was asked for before the title. ${told(said)}`);
    check(/^OVER  Asked for before the title screen, where it has to wait for the first touch: music\/list\.json$/m.test(said), `it doesn't name music/list.json. ${told(said)}`);
  },

  "a page whose own script fetches a close-up as it starts fails, though its index.html doesn't name the file"() {
    // This is how the bud's drawing used to arrive: main.js asked for it the moment the title was up.
    const { code, said, guessed } = checked({ 'closeups/bud.js': 2 * KB }, [], { script: "fetch('closeups/bud.js'); window.fa = {};" });
    if (guessed) return NO_BROWSER;
    check(code === 1, `the check ended with ${code}, and the page's script asked for closeups/bud.js before anybody touched it. ${told(said)}`);
    check(/^OVER  Asked for before the title screen, where it has to wait for the first touch: closeups\/bud\.js$/m.test(said), `it doesn't name closeups/bud.js. ${told(said)}`);
  },

  'the title has to be up within 4 seconds: a page that takes 4.3 fails, however little it downloads'() {
    const { code, said, guessed } = checked({}, [], { script: 'setTimeout(() => { window.fa = {}; }, 4300);' });
    if (guessed) return NO_BROWSER;
    check(code === 1, `the check ended with ${code}, and the title took over 4 seconds. ${told(said)}`);
    check(/^OVER  Time to the title screen on a slow phone: [4-9]\.\d\d s\. The budget is 4\.00 s\.$/m.test(said), `it doesn't say the time is over. ${told(said)}`);
    check(/^OK    Files before the title screen, zipped/m.test(said), `only the time is over, and it says the start is too. ${told(said)}`);
  },

  "a page that asks another site for a file fails, because nobody can weigh what isn't in the folder"() {
    // Nothing listens at this address, so the request ends at once. The check only has to see it was made.
    const { code, said, guessed } = checked({}, [], { head: '<link rel="preload" as="fetch" crossorigin href="http://127.0.0.1:9/far.js">' });
    if (guessed) return NO_BROWSER;
    check(code === 1, `the check ended with ${code}, and the page asked another site for a file. ${told(said)}`);
    check(/^OVER  The page also gets files from somewhere else, which can't be counted: http:\/\/127\.0\.0\.1:9\/far\.js$/m.test(said), `it doesn't name the file from the other site. ${told(said)}`);
  },

  'with no browser the check guesses from index.html and says so, and a file that is named there twice counts once'() {
    // The real index.html names main.js twice: once to fetch it early and once to run it. A browser fetches it once.
    const { code, said, guessed } = checked({ 'main.js': 40 * KB }, ['main.js'], { head: '<link rel="modulepreload" href="main.js">', blind: true });
    check(guessed, `it should say that the start is only a guess from index.html. ${told(said)}`);
    check(code === 0, `the check failed (it ended with ${code}), and without a browser and without $CI nothing here is over. ${told(said)}`);
    check(/TIME NOT CHECKED/.test(said), `it should say loudly that the time wasn't checked. ${told(said)}`);
    const line = said.match(/^ {6}All of them: (.*)$/m)?.[1] ?? '';
    check(/^main\.js 40\.\d KB, index\.html 0\.\d KB\.?$/.test(line), `it should list main.js once, at 40 KB, and it lists "${line}". ${told(said)}`);
    check(/zipped \(only a guess from index\.html\): 40\.\d KB\./.test(said), `the start should be 40 KB, with main.js counted once. ${told(said)}`);
  },
};

// Tools/test-prototype.sh hands every test in this folder the built page's folder. This one makes
// its own pages and has no use for it, so a word after it picks the tests to play: a part of one's
// name. A run that plays nothing fails, so a word that fits no test can't look like a pass.
let failed = 0;
let played = 0;
const only = process.argv[3] ?? '';
for (const [name, play] of Object.entries(tests)) {
  if (!name.includes(only)) continue;
  played += 1;
  try {
    const skipped = play();
    console.log(skipped ? `  – ${name}\n      Skipped: ${skipped}.` : `  ✓ ${name}`);
  } catch (error) {
    failed += 1;
    console.log(`  ✗ ${name}\n      ${error.message}`);
  }
}
if (!played) {
  failed += 1;
  console.log(`  ✗ No test here has "${only}" in its name, so nothing was tested.`);
}
process.exit(failed ? 1 : 0);
