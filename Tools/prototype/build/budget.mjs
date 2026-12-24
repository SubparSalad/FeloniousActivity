// Keeps the browser prototype quick to start on a phone. It fails (exit 1) when the built
// page breaks one of four rules about its start, and prints every number whether it fails or not.
//
//   node budget.mjs <built web folder>        (without one, Saved/Prototype/web)
//
// 1. Before the title screen: every file the page asks for until the game is ready, added up
//    zipped, as a server sends it.
// 2. Time to the title screen: a few first visits on a slow phone connection with a slow
//    processor. The middle time counts.
// 3. What waits for the first touch: music, the close-up drawings, the rendered places and the
//    screens no title needs (first-touch.mjs lists those). The page may not ask for any of it
//    before the title screen.
// 4. Fonts: a browser fetches a whole font for the first letter drawn in it. Only the fonts that
//    fonts/fonts.json puts with the title may be asked for before the title screen.
//
// What comes after the first touch has no limit: the owner lifted it on 23 December 2026. The
// check still prints how much there is, pictures, sounds and fonts on one line and music on
// another, and how long a slow phone takes to fetch each.
//
// It needs node 22 and nothing else. It serves the folder itself and drives Chrome: the one
// $CHROME names, or else google-chrome, google-chrome-stable, chromium, chromium-browser or
// /opt/pw-browsers/chromium. Without Chrome only the sizes are checked, and the time is
// skipped with a loud note. That fails the run when $CI is set.

import { spawn } from 'node:child_process';
import { randomBytes } from 'node:crypto';
import { accessSync, constants, mkdtempSync, readdirSync, readFileSync, readlinkSync, rmSync, statSync } from 'node:fs';
import { createServer } from 'node:http';
import { tmpdir } from 'node:os';
import { delimiter, dirname, extname, join, resolve, sep } from 'node:path';
import { gzipSync } from 'node:zlib';
import { atFirstTouch } from './first-touch.mjs';

// ---- The budgets

const BEFORE_TITLE_BYTES = 450 * 1024; // zipped, everything asked for before the title screen
const TITLE_MS = 4000; // the middle time of the visits
// Nothing else has a budget. Until 23 December 2026 pictures, sounds and fonts had one, and for
// an afternoon music had too. Why they went: docs/browser/mobile-quality.md, "The old-phone limits".

// ---- The phone the time is measured on: a slow connection and a slow processor

const VISITS = 3;
const DOWN_BYTES_PER_S = 1.6e6 / 8; // 1.6 Mbps
const UP_BYTES_PER_S = 750e3 / 8;
const WAIT_MS = 150; // for every answer to come back
const CPU_SLOWDOWN = 4;
const SCREEN = { width: 390, height: 844, deviceScaleFactor: 3, mobile: true };
const GIVE_UP_MS = 30000; // a visit that takes this long is broken

// Files that are code. Everything else in the folder is a picture, a sound or a font, or music
// when it's in the music folder.
const CODE = new Set(['.html', '.htm', '.js', '.mjs', '.cjs', '.css', '.json', '.map', '.wasm']);
const MUSIC_FOLDER = 'music/'; // from the top of the built folder
const CLOSEUPS_FOLDER = 'closeups/'; // the drawings of a bud, a jar and the like, which a screen fetches when it opens
// What the server calls each kind of file. A browser won't run a script that is called anything else.
const TYPES = {
  '.html': 'text/html; charset=utf-8', '.htm': 'text/html; charset=utf-8', '.css': 'text/css; charset=utf-8', '.txt': 'text/plain; charset=utf-8',
  '.js': 'text/javascript; charset=utf-8', '.mjs': 'text/javascript; charset=utf-8', '.cjs': 'text/javascript; charset=utf-8',
  '.json': 'application/json', '.map': 'application/json', '.wasm': 'application/wasm', '.webmanifest': 'application/manifest+json',
  '.svg': 'image/svg+xml', '.png': 'image/png', '.jpg': 'image/jpeg', '.jpeg': 'image/jpeg', '.gif': 'image/gif', '.webp': 'image/webp', '.avif': 'image/avif', '.ico': 'image/x-icon',
  '.mp3': 'audio/mpeg', '.ogg': 'audio/ogg', '.wav': 'audio/wav', '.m4a': 'audio/mp4', '.mp4': 'video/mp4', '.webm': 'video/webm',
  '.woff': 'font/woff', '.woff2': 'font/woff2', '.ttf': 'font/ttf', '.otf': 'font/otf',
};

const kb = (bytes) => `${(bytes / 1024).toFixed(1)} KB`;
const seconds = (ms) => `${(ms / 1000).toFixed(2)} s`;

// ---- Leaving nothing behind, however the run ends

let chrome = null; // the browser, while it runs
let profile = null; // its throwaway folder

function cleanUp() {
  // Chrome starts helpers of its own. They're all in its group, so the group is stopped.
  if (chrome?.pid) try { process.kill(-chrome.pid, 'SIGKILL'); } catch { /* already gone */ }
  chrome = null;
  if (profile) try { rmSync(dirname(readlinkSync(join(profile, 'SingletonSocket'))), { recursive: true, force: true }); } catch { /* Chrome never made one */ }
  if (profile) try { rmSync(profile, { recursive: true, force: true, maxRetries: 10, retryDelay: 100 }); } catch (error) { console.error(`Couldn't remove ${profile}: ${error.message}`); }
  profile = null;
}
process.on('exit', cleanUp);
for (const [signal, number] of [['SIGHUP', 1], ['SIGINT', 2], ['SIGQUIT', 3], ['SIGTERM', 15]]) process.on(signal, () => process.exit(128 + number));
process.on('uncaughtException', (error) => { console.error(error); process.exit(1); });

// ---- The folder and its server

const folder = resolve(process.argv[2] || 'Saved/Prototype/web');
const isFile = (path) => { try { return statSync(path).isFile(); } catch { return false; } };
if (!isFile(join(folder, 'index.html'))) {
  console.error(`No index.html in ${folder}.\nUsage: node budget.mjs <built web folder>`);
  process.exit(2);
}

// A sound or picture kept in Git LFS is a few lines of text until "git lfs pull" fetches it, and
// GitHub's check doesn't fetch it. It's weighed and served as the size it says it is, filled with
// noise. A real one zips a little smaller, so a placeholder can read a little high, never low.
const LFS = /^version https:\/\/git-lfs\.github\.com\/spec\/v1\n(?:[^\n]*\n)*?size (\d+)\n?$/;
const contents = new Map(); // each file is read once
function contentOf(name) {
  if (!contents.has(name)) {
    const data = readFileSync(join(folder, name));
    const pointer = data.length < 1024 ? data.toString('latin1').match(LFS) : null;
    contents.set(name, pointer ? randomBytes(Number(pointer[1])) : data);
  }
  return contents.get(name);
}
const zips = new Map(); // and zipped once
function zipped(name) {
  if (!zips.has(name)) zips.set(name, gzipSync(contentOf(name)));
  return zips.get(name);
}
// Every file in the folder and the folders inside it, by its name from the top.
const allFiles = () => readdirSync(folder, { recursive: true }).map((name) => name.split(sep).join('/')).filter((name) => isFile(join(folder, name)));
// "/pictures/a%20b.png?v=2" is the file "pictures/a b.png". Null for an address that makes no sense.
function fileName(address) {
  try {
    const path = decodeURIComponent(address.split(/[?#]/)[0]);
    return join(path, path.endsWith('/') ? 'index.html' : '').replace(/^\/+/, '');
  } catch {
    return null;
  }
}

const asked = []; // the files the server was asked for, in order
function serve() {
  const server = createServer((request, response) => {
    const name = fileName(request.url);
    if (name === null || !resolve(folder, name).startsWith(folder + sep) || !isFile(join(folder, name))) {
      response.writeHead(404).end();
      return;
    }
    asked.push(name);
    const zip = /\bgzip\b/.test(request.headers['accept-encoding'] ?? '');
    const body = zip ? zipped(name) : contentOf(name);
    response.writeHead(200, { 'Content-Type': TYPES[extname(name).toLowerCase()] ?? 'application/octet-stream', 'Content-Length': body.length, ...(zip ? { 'Content-Encoding': 'gzip' } : {}) });
    response.end(body);
  });
  return new Promise((done) => server.listen(0, '127.0.0.1', () => done(server)));
}

// ---- Chrome

function runnable(path) {
  try { accessSync(path, constants.X_OK); } catch { return false; }
  return isFile(path);
}
// A path as it is, or a command's name looked up as a terminal would.
function command(name) {
  const places = name.includes('/') ? [name] : (process.env.PATH ?? '').split(delimiter).filter(Boolean).map((dir) => join(dir, name));
  return places.find(runnable) ?? null;
}
const LOOKED_FOR = ['google-chrome', 'google-chrome-stable', 'chromium', 'chromium-browser', '/opt/pw-browsers/chromium'];
const findChrome = () => (process.env.CHROME ? command(process.env.CHROME) : LOOKED_FOR.map(command).find(Boolean) ?? null);

// Starts Chrome without a window, and gives the address it can be talked to at.
function startChrome(path) {
  profile = mkdtempSync(join(tmpdir(), 'budget-chrome-'));
  const args = ['--headless=new', '--remote-debugging-port=0', `--user-data-dir=${profile}`, '--no-first-run', '--no-default-browser-check',
    '--disable-background-networking', '--disable-component-update', '--disable-default-apps', '--disable-extensions', '--disable-sync',
    '--disable-breakpad', '--disable-crash-reporter', '--disable-gpu', '--disable-dev-shm-usage', '--mute-audio', 'about:blank'];
  // Chrome won't start its sandbox as root, or on many build servers. It only opens our own page here.
  if (process.getuid?.() === 0 || process.env.CI) args.unshift('--no-sandbox');
  chrome = spawn(path, args, { detached: true, stdio: ['ignore', 'ignore', 'pipe'] });
  return new Promise((done, fail) => {
    let said = '';
    const itSaid = () => (said.trim() ? ` It said:\n${said.trim()}` : ' It said nothing.');
    const timer = setTimeout(() => fail(new Error(`Chrome wasn't ready after 30 seconds.${itSaid()}`)), 30000);
    const stop = (error) => { clearTimeout(timer); fail(error); };
    chrome.on('error', stop);
    chrome.on('exit', (code, signal) => stop(new Error(`Chrome stopped (${signal ?? `code ${code}`}) before it was ready.${itSaid()}`)));
    chrome.stderr.setEncoding('utf8').on('data', (text) => {
      said = (said + text).slice(-4000);
      const found = said.match(/DevTools listening on (ws:\/\/\S+)\s/);
      if (found) { clearTimeout(timer); done(found[1]); }
    });
  });
}

// Chrome's remote control: each command gets one answer, and news arrives by itself.
async function talkTo(address) {
  const socket = new WebSocket(address);
  await new Promise((done, fail) => { socket.onopen = done; socket.onerror = () => fail(new Error("Couldn't connect to Chrome.")); });
  const waiting = new Map();
  const listeners = new Set();
  let count = 0;
  socket.onmessage = ({ data }) => {
    const message = JSON.parse(data);
    if (message.id === undefined) { for (const hear of listeners) hear(message); return; }
    const { done, fail, method } = waiting.get(message.id);
    waiting.delete(message.id);
    if (message.error) fail(new Error(`Chrome refused ${method}: ${message.error.message}`));
    else done(message.result);
  };
  socket.onclose = () => {
    for (const { fail } of waiting.values()) fail(new Error('Chrome closed in the middle of the check.'));
    for (const hear of listeners) hear({ method: 'closed' });
  };
  const send = (method, params = {}, sessionId = undefined) => new Promise((done, fail) => {
    if (socket.readyState !== WebSocket.OPEN) { fail(new Error('Chrome closed in the middle of the check.')); return; }
    count += 1;
    waiting.set(count, { done, fail, method });
    socket.send(JSON.stringify({ id: count, method, params, sessionId }));
  });
  return { send, listeners, close: () => socket.close() };
}

// ---- One first visit

// Runs in the page before the page's own code. It notes the moment window.fa is set, then waits
// for two screen redraws, so what the title screen's own drawing asks for is counted too.
const WATCH = `{
  let game;
  Object.defineProperty(window, 'fa', {
    configurable: true,
    enumerable: true,
    get: () => game,
    set: (value) => {
      if (game === undefined && value !== undefined) {
        const ms = performance.timeOrigin + performance.now();
        requestAnimationFrame(() => requestAnimationFrame(() => window.titleIsUp(String(ms))));
      }
      game = value;
    },
  });
}`;

// A visit by a browser that has nothing stored: the time, and every file asked for up to then.
async function visit(browser, origin) {
  const { browserContextId } = await browser.send('Target.createBrowserContext');
  const { targetId } = await browser.send('Target.createTarget', { url: 'about:blank', browserContextId, newWindow: true });
  const { sessionId } = await browser.send('Target.attachToTarget', { targetId, flatten: true });
  const send = (method, params) => browser.send(method, params, sessionId);
  await send('Page.enable');
  await send('Runtime.enable');
  await send('Network.enable');
  await send('Target.setAutoAttach', { autoAttach: true, waitForDebuggerOnStart: false, flatten: true });
  await send('Emulation.setDeviceMetricsOverride', SCREEN);
  await send('Emulation.setCPUThrottlingRate', { rate: CPU_SLOWDOWN });
  await send('Network.emulateNetworkConditions', { offline: false, latency: WAIT_MS, downloadThroughput: DOWN_BYTES_PER_S, uploadThroughput: UP_BYTES_PER_S });
  await send('Runtime.addBinding', { name: 'titleIsUp' });
  await send('Page.addScriptToEvaluateOnNewDocument', { source: WATCH });

  const urls = new Map(); // what the page asked for, by the request's number
  const wrong = []; // what went wrong in the page
  let received = 0; // bytes that had fully arrived
  let byTheTitle = 0; // and how many of them when the title came up
  let hear;
  let timer;
  let worker = null;
  asked.length = 0;
  const title = new Promise((done, fail) => {
    const stuck = (why) => fail(new Error(`${why}${wrong.length ? `\nThe page reported:\n  ${wrong.slice(0, 5).join('\n  ')}` : ''}`));
    timer = setTimeout(() => stuck(`window.fa still didn't exist after ${seconds(GIVE_UP_MS)}: the page never got to the title screen.`), GIVE_UP_MS);
    hear = ({ method, params, sessionId: from }) => {
      if (method === 'closed') stuck('Chrome closed in the middle of a visit.');
      if (from !== sessionId) return;
      if (method === 'Target.attachedToTarget' && params.targetInfo.type === 'worker') worker = params.targetInfo.url;
      if (method === 'Network.requestWillBeSent') urls.set(params.requestId, params.request.url);
      if (method === 'Network.loadingFinished') received += params.encodedDataLength;
      if (method === 'Network.loadingFailed' && !params.canceled) wrong.push(`couldn't load ${urls.get(params.requestId)} (${params.errorText})`);
      if (method === 'Network.responseReceived' && params.response.status >= 400 && !params.response.url.endsWith('/favicon.ico')) wrong.push(`${params.response.status} for ${params.response.url}`);
      if (method === 'Runtime.exceptionThrown') wrong.push((params.exceptionDetails.exception?.description ?? params.exceptionDetails.text).split('\n')[0]);
      if (method === 'Runtime.bindingCalled' && params.name === 'titleIsUp') {
        byTheTitle = received;
        done({ titleAt: Number(params.payload) });
      }
    };
    browser.listeners.add(hear);
  });
  // If the visit fails while the page is still being opened, the error is picked up below.
  title.catch(() => {});
  try {
    const started = Date.now();
    await send('Page.navigate', { url: `${origin}/index.html` });
    const { titleAt } = await title;
    // Whatever the page asks for just after the title counts too: wait for a quiet second.
    for (let n = -1, turn = 0; n !== asked.length && turn < 10; turn += 1) { n = asked.length; await new Promise((done) => setTimeout(done, 1000)); }
    if (worker) throw new Error(`A worker (${worker}) ran before the title: its time and requests aren't measured.`);
    const tally = (names) => names.reduce((m, name) => (name !== null && isFile(join(folder, name)) ? m.set(name, (m.get(name) ?? 0) + 1) : m), new Map());
    const server = tally(asked);
    const page = tally([...urls.values()].filter((url) => url.startsWith(`${origin}/`)).map((url) => fileName(url.slice(origin.length))));
    const files = [...new Set([...server.keys(), ...page.keys()])].flatMap((name) => Array(Math.max(server.get(name) ?? 0, page.get(name) ?? 0)).fill(name));
    const elsewhere = [...urls.values()].filter((url) => /^(https?|wss?):/.test(url) && !url.startsWith(`${origin}/`));
    const result = { ms: titleAt - started, files, elsewhere, received: byTheTitle, wrong };
    // Chrome does the slowing down. If more had arrived by the title than the slow connection can
    // carry, it didn't. What arrives in the quiet second after the title is no part of that sum.
    if (result.ms < (result.received / DOWN_BYTES_PER_S) * 1000 * 0.9) throw new Error(`The slow network didn't take hold: ${kb(result.received)} arrived in ${seconds(result.ms)}, so the time means nothing.`);
    await browser.send('Target.disposeBrowserContext', { browserContextId });
    return result;
  } finally {
    clearTimeout(timer);
    browser.listeners.delete(hear);
  }
}

async function visits(path) {
  if (typeof WebSocket !== 'function') throw new Error(`Timing needs node 22 or newer, and this is ${process.version}.`);
  const server = await serve();
  let browser = null;
  // If Chrome ever stops answering, it gets stopped, and that ends the wait.
  const watchdog = setTimeout(cleanUp, (VISITS + 1) * GIVE_UP_MS);
  try {
    browser = await talkTo(await startChrome(path));
    const origin = `http://127.0.0.1:${server.address().port}`;
    const results = [];
    for (let i = 0; i < VISITS; i += 1) results.push(await visit(browser, origin));
    return results;
  } finally {
    clearTimeout(watchdog);
    browser?.close();
    cleanUp();
    server.closeAllConnections();
    server.close();
  }
}

// ---- The check

const chromePath = findChrome();
let results = null;
let broke = null;
if (chromePath) {
  try { results = await visits(chromePath); } catch (error) { broke = error; }
}

const failures = [];
function judge(what, got, allowed, show, detail) {
  const over = got > allowed;
  console.log(`${over ? 'OVER' : 'OK  '}  ${what}: ${show(got)}. The budget is ${show(allowed)}.`);
  console.log(`      ${detail}`);
  if (over) failures.push(what[0].toLowerCase() + what.slice(1));
}
// For what has no budget: how much there is, and what that costs the slow phone above.
function tell(what, bytes, detail) {
  console.log(`SIZE  ${what}: ${kb(bytes)}. No budget: a slow phone fetches it in about ${Math.round(bytes / DOWN_BYTES_PER_S)} s.`);
  console.log(`      ${detail}`);
}
const sizeOf = (names) => names.reduce((sum, name) => sum + zipped(name).length, 0);
const biggest = (names, size) => [...names].sort((a, b) => size(b) - size(a)).slice(0, 3).map((name) => `${name} ${kb(size(name))}`).join(', ');

console.log(`Budgets for ${folder}\n`);

// 1. Before the title screen: the visit that asked for the most.
// With no visit to count it's a guess: index.html and what it links to, which the build's
// preload lines make every script the title screen needs.
function guess() {
  const linked = [...readFileSync(join(folder, 'index.html'), 'utf8').matchAll(/(?:href|src)="([^":]+)"/g)].map((match) => fileName(match[1]));
  // A file that index.html names twice, once to fetch it early and once to run it, is fetched once.
  return [...new Set(['index.html', ...linked])].filter((name) => name !== null && isFile(join(folder, name)));
}
const before = results ? results.map((result) => result.files).sort((a, b) => sizeOf(b) - sizeOf(a))[0] : guess();
judge(results ? 'Files before the title screen, zipped' : 'Files before the title screen, zipped (only a guess from index.html)', sizeOf(before), BEFORE_TITLE_BYTES, kb,
  `${before.length} files. The biggest: ${biggest(before, (name) => zipped(name).length)}.`);
// Every one of them, so that whoever has to make room sees where it is. A file asked for twice costs twice.
const times = (name) => before.filter((other) => other === name).length;
console.log(`      All of them: ${[...new Set(before)].sort((a, b) => zipped(b).length - zipped(a).length).map((name) => `${name} ${kb(zipped(name).length)}${times(name) > 1 ? ` (asked for ${times(name)} times)` : ''}`).join(', ')}.`);
const elsewhere = [...new Set((results ?? []).flatMap((result) => result.elsewhere))];
if (elsewhere.length) {
  console.log(`OVER  The page also gets files from somewhere else, which can't be counted: ${elsewhere.slice(0, 3).join(', ')}`);
  failures.push('files from somewhere else');
}

// 2. Time to the title screen.
if (results) {
  const times = results.map((result) => result.ms);
  const middle = [...times].sort((a, b) => a - b)[Math.floor(times.length / 2)];
  judge('Time to the title screen on a slow phone', middle, TITLE_MS, seconds,
    `The middle of ${VISITS} first visits (${times.map(seconds).join(', ')}): ${(DOWN_BYTES_PER_S * 8) / 1e6} Mbps, ${WAIT_MS} ms wait, processor ${CPU_SLOWDOWN}x slower.`);
  const wrong = [...new Set(results.flatMap((result) => result.wrong))];
  if (wrong.length) console.log(`      The page also reported: ${wrong.slice(0, 3).join(' | ')}`);
} else if (broke) {
  console.log(`FAIL  Time to the title screen: not measured. The budget is ${seconds(TITLE_MS)}.\n      ${broke.message.replaceAll('\n', '\n      ')}`);
  failures.push('the time could not be measured');
} else if (process.env.CHROME) {
  console.log(`FAIL  Time to the title screen: not measured. $CHROME is ${process.env.CHROME}, which can't be run.`);
  failures.push('the time could not be measured');
} else {
  console.log(`\n!!!!  TIME NOT CHECKED: no Chrome was found. The budget is ${seconds(TITLE_MS)}, and nobody knows if the page meets it.`);
  console.log(`!!!!  Looked for: ${LOOKED_FOR.join(', ')}. Set CHROME to the program's path.\n`);
  if (process.env.CI) failures.push('the time was not checked, and $CI is set');
}

// 3. What has to wait for the first touch, however little it weighs. With no visit to count,
// "before the title screen" is the same guess as above.
const isMusic = (name) => name.startsWith(MUSIC_FOLDER) && !CODE.has(extname(name).toLowerCase());
const waits = (name) => name.startsWith(MUSIC_FOLDER) || name.startsWith(CLOSEUPS_FOLDER) || atFirstTouch(name);
const early = [...new Set((results ? results.flatMap((result) => result.files) : before).filter(waits))];
if (early.length) {
  console.log(`OVER  Asked for before the title screen, where it has to wait for the first touch: ${early.slice(0, 6).join(', ')}${early.length > 6 ? ` and ${early.length - 6} more` : ''}`);
  failures.push('files that have to wait for the first touch');
}

// 4. Fonts. One letter in another font on the title screen costs that font's whole file, and
// nobody would see why the start grew. The list beside the fonts (Tools/prototype/build/
// make-fonts.py writes it) says which ones the title needs. A page with no such list has none.
const FONT_FILES = new Set(['.woff2', '.woff', '.ttf', '.otf']);
const withTheTitle = (() => {
  try {
    const listed = JSON.parse(readFileSync(join(folder, 'fonts', 'fonts.json'), 'utf8')).fonts;
    return new Set(Object.keys(listed).filter((name) => listed[name].with_the_title === true).map((name) => `fonts/${name}`));
  } catch {
    return new Set();
  }
})();
const earlyFonts = [...new Set((results ? results.flatMap((result) => result.files) : before).filter((name) => FONT_FILES.has(extname(name).toLowerCase()) && !withTheTitle.has(name)))];
if (earlyFonts.length) {
  console.log(`OVER  Fonts asked for before the title screen that fonts/fonts.json doesn't put with the title: ${earlyFonts.join(', ')}.`);
  failures.push("fonts the title doesn't need");
}

// What comes after the first touch: printed, and never a failure.
const notCode = allFiles().filter((name) => !CODE.has(extname(name).toLowerCase()) && !isMusic(name));
const diskSize = (name) => contentOf(name).length;
const inline = allFiles().filter((name) => CODE.has(extname(name).toLowerCase())).reduce((sum, name) => sum + [...contentOf(name).toString('latin1').matchAll(/data:(?:image|audio|video|font)\/[\w.+-]+;base64,([A-Za-z0-9+\/=]{256,})/g)].reduce((n, m) => n + Math.floor(m[1].length * 0.75), 0), 0);
console.log('');
tell('Pictures, sounds and fonts in the folder', notCode.reduce((sum, name) => sum + diskSize(name), inline),
  notCode.length ? `${notCode.length} files. The biggest: ${biggest(notCode, diskSize)}.` : 'There are none.');
const music = allFiles().filter(isMusic);
tell('Music in the folder', music.reduce((sum, name) => sum + diskSize(name), 0),
  music.length ? `${music.length} files in ${MUSIC_FOLDER}. The biggest: ${biggest(music, diskSize)}.` : `There is none: no files in ${MUSIC_FOLDER}.`);

console.log(failures.length ? `\nFAILED: ${failures.join('; ')}.` : results ? '\nAll within budget.' : '\nThe sizes are within budget. THE TIME WAS NOT CHECKED.');
process.exitCode = failures.length ? 1 : 0;
