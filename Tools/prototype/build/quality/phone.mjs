// The pretend phone that the quality score (../quality.mjs) is measured on: it serves the built
// game, opens it in Chrome at a phone's size, and touches it the way a finger does. It also takes
// pictures and films, and says which points of the screen changed.
//
// It needs node 22 and Chrome ($CHROME, or the usual names), and nothing else.

import { spawn } from 'node:child_process';
import { accessSync, constants, mkdtempSync, readFileSync, readlinkSync, rmSync, statSync } from 'node:fs';
import { createServer } from 'node:http';
import { tmpdir } from 'node:os';
import { delimiter, dirname, extname, join, resolve, sep } from 'node:path';
import { inflateSync } from 'node:zlib';

export const sleep = (ms) => new Promise((done) => setTimeout(done, ms));
export const PHONE = { width: 390, height: 844 }; // the size everything is judged at first
export const SMALL = { width: 320, height: 568 }; // the smallest phone the game promises to fit
export const SLOW = 4; // how many times slower the processor is made for the lines about speed

// ---- Leaving nothing behind, however the run ends

const running = new Set(); // every Chrome that is up: { process, profile }
function stop(one) {
  try { process.kill(-one.process.pid, 'SIGKILL'); } catch { /* already gone */ }
  const remove = (path) => { try { rmSync(path, { recursive: true, force: true, maxRetries: 10, retryDelay: 100 }); } catch { /* the system clears it */ } };
  try { remove(dirname(readlinkSync(join(one.profile, 'SingletonSocket')))); } catch { /* Chrome never made one */ }
  remove(one.profile);
  running.delete(one);
}
process.on('exit', () => { for (const one of [...running]) stop(one); });
for (const [signal, number] of [['SIGHUP', 1], ['SIGINT', 2], ['SIGTERM', 15]]) process.on(signal, () => process.exit(128 + number));

// ---- The folder and its server

const TYPES = {
  '.html': 'text/html; charset=utf-8', '.css': 'text/css; charset=utf-8', '.js': 'text/javascript; charset=utf-8', '.mjs': 'text/javascript; charset=utf-8',
  '.json': 'application/json', '.webmanifest': 'application/manifest+json', '.wasm': 'application/wasm', '.svg': 'image/svg+xml', '.png': 'image/png',
  '.jpg': 'image/jpeg', '.webp': 'image/webp', '.avif': 'image/avif', '.mp3': 'audio/mpeg', '.ogg': 'audio/ogg', '.wav': 'audio/wav', '.woff2': 'font/woff2',
};
export const isFile = (path) => { try { return statSync(path).isFile(); } catch { return false; } };

// `late` holds back every file whose name it matches by so many ms, as a slow connection would.
function serve(folder, state) {
  const server = createServer(async (request, response) => {
    let name = '';
    try { name = decodeURIComponent(request.url.split(/[?#]/)[0]); } catch { /* an address that makes no sense is not found */ }
    const path = resolve(folder, `.${name.endsWith('/') ? `${name}index.html` : name}`);
    state.asked.push(name);
    if (state.late && state.late.match.test(name)) await sleep(state.late.ms);
    if (!path.startsWith(folder + sep) || !isFile(path)) { response.writeHead(404).end(); return; }
    const body = readFileSync(path);
    response.writeHead(200, { 'Content-Type': TYPES[extname(path).toLowerCase()] ?? 'application/octet-stream', 'Content-Length': body.length, 'Cache-Control': 'no-store' });
    response.end(body);
  });
  return new Promise((done) => server.listen(0, '127.0.0.1', () => done(server)));
}

// ---- Chrome

const runnable = (path) => { try { accessSync(path, constants.X_OK); return isFile(path); } catch { return false; } };
const command = (name) => (name.includes('/') ? [name] : (process.env.PATH ?? '').split(delimiter).filter(Boolean).map((dir) => join(dir, name))).find(runnable) ?? null;
const LOOKED_FOR = ['google-chrome', 'google-chrome-stable', 'chromium', 'chromium-browser', '/opt/pw-browsers/chromium'];
export const findChrome = () => (process.env.CHROME ? command(process.env.CHROME) : LOOKED_FOR.map(command).find(Boolean) ?? null);

function startChrome() {
  const path = findChrome();
  if (!path) throw new Error(`No Chrome was found (looked for ${LOOKED_FOR.join(', ')}). Set CHROME to the program's path.`);
  const profile = mkdtempSync(join(tmpdir(), 'quality-chrome-'));
  const args = ['--headless=new', '--remote-debugging-port=0', `--user-data-dir=${profile}`, '--no-first-run', '--no-default-browser-check',
    '--disable-background-networking', '--disable-component-update', '--disable-default-apps', '--disable-extensions', '--disable-sync',
    '--disable-breakpad', '--disable-crash-reporter', '--disable-gpu', '--disable-dev-shm-usage', '--mute-audio', '--hide-scrollbars',
    '--enable-precise-memory-info', 'about:blank'];
  if (process.getuid?.() === 0 || process.env.CI) args.unshift('--no-sandbox'); // it only opens our own page
  const one = { process: spawn(path, args, { detached: true, stdio: ['ignore', 'ignore', 'pipe'] }), profile };
  running.add(one);
  return new Promise((done, fail) => {
    let said = '';
    const timer = setTimeout(() => fail(new Error(`Chrome wasn't ready after 30 seconds. It said: ${said.trim()}`)), 30000);
    one.process.on('error', (error) => { clearTimeout(timer); fail(error); });
    one.process.on('exit', () => { clearTimeout(timer); fail(new Error(`Chrome stopped before it was ready. It said: ${said.trim()}`)); });
    one.process.stderr.setEncoding('utf8').on('data', (text) => {
      said = (said + text).slice(-4000);
      const found = said.match(/DevTools listening on (ws:\/\/\S+)\s/);
      if (found) { clearTimeout(timer); done({ one, address: found[1] }); }
    });
  });
}

// Chrome's remote control: each command gets one answer, and news arrives by itself.
async function talkTo(address) {
  const socket = new WebSocket(address);
  await new Promise((done, fail) => { socket.onopen = done; socket.onerror = () => fail(new Error("Couldn't connect to Chrome.")); });
  const waiting = new Map(), listeners = new Set();
  let count = 0;
  socket.onmessage = ({ data }) => {
    const message = JSON.parse(data);
    if (message.id === undefined) { for (const hear of [...listeners]) hear(message); return; }
    const { done, fail, method } = waiting.get(message.id);
    waiting.delete(message.id);
    if (message.error) fail(new Error(`Chrome refused ${method}: ${message.error.message}`)); else done(message.result);
  };
  socket.onclose = () => { for (const { fail } of waiting.values()) fail(new Error('Chrome closed in the middle of the check.')); waiting.clear(); };
  const send = (method, params = {}, sessionId = undefined) => new Promise((done, fail) => {
    if (socket.readyState !== WebSocket.OPEN) { fail(new Error('Chrome closed in the middle of the check.')); return; }
    count += 1;
    waiting.set(count, { done, fail, method });
    socket.send(JSON.stringify({ id: count, method, params, sessionId }));
  });
  return { send, listeners, close: () => socket.close() };
}

// ---- Pictures

// A PNG from Chrome as plain numbers: { width, height, data }, four for each point (red, green, blue, 255).
export function readPicture(png) {
  let at = 8, width = 0, height = 0, channels = 0;
  const parts = [];
  while (at < png.length) {
    const size = png.readUInt32BE(at), kind = png.toString('latin1', at + 4, at + 8), body = png.subarray(at + 8, at + 8 + size);
    if (kind === 'IHDR') { width = body.readUInt32BE(0); height = body.readUInt32BE(4); channels = { 2: 3, 6: 4 }[body[9]]; if (body[8] !== 8 || !channels || body[12]) throw new Error('A kind of PNG this can\'t read.'); }
    if (kind === 'IDAT') parts.push(body);
    at += 12 + size;
  }
  const raw = inflateSync(Buffer.concat(parts)), row = width * channels;
  const data = new Uint8Array(width * height * 4);
  let above = new Uint8Array(row), line = new Uint8Array(row);
  for (let y = 0; y < height; y += 1) {
    const filter = raw[y * (row + 1)], from = y * (row + 1) + 1;
    for (let x = 0; x < row; x += 1) {
      const left = x >= channels ? line[x - channels] : 0, up = above[x], corner = x >= channels ? above[x - channels] : 0;
      let guess = 0;
      if (filter === 1) guess = left;
      else if (filter === 2) guess = up;
      else if (filter === 3) guess = (left + up) >> 1;
      else if (filter === 4) { const p = left + up - corner, a = Math.abs(p - left), b = Math.abs(p - up), c = Math.abs(p - corner); guess = a <= b && a <= c ? left : b <= c ? up : corner; }
      line[x] = raw[from + x] + guess;
    }
    for (let x = 0, to = y * width * 4; x < width; x += 1, to += 4) { data[to] = line[x * channels]; data[to + 1] = line[x * channels + 1]; data[to + 2] = line[x * channels + 2]; data[to + 3] = 255; }
    [above, line] = [line, above];
  }
  return { width, height, data };
}

// How many points differ between two pictures, by more than `by` of 255 in any color. `box` is the
// part to look at and `skip` the parts to leave out, each { x, y, width, height } in px.
export function changed(a, b, { box = null, skip = [], by = 8 } = {}) {
  const x0 = Math.max(0, Math.floor(box?.x ?? 0)), y0 = Math.max(0, Math.floor(box?.y ?? 0));
  const x1 = Math.min(a.width, Math.ceil(box ? box.x + box.width : a.width)), y1 = Math.min(a.height, Math.ceil(box ? box.y + box.height : a.height));
  let count = 0;
  for (let y = y0; y < y1; y += 1) {
    const out = skip.filter((s) => y >= s.y && y < s.y + s.height);
    for (let x = x0; x < x1; x += 1) {
      const i = (y * a.width + x) * 4;
      if (Math.abs(a.data[i] - b.data[i]) <= by && Math.abs(a.data[i + 1] - b.data[i + 1]) <= by && Math.abs(a.data[i + 2] - b.data[i + 2]) <= by) continue;
      if (!out.some((s) => x >= s.x && x < s.x + s.width)) count += 1;
    }
  }
  return count;
}

// ---- The phone

// Runs in the page before its own code. The day can be moved on (__phone.ahead), and the page can be
// told that it's hidden (__phone.hidden), as when another app comes to the front.
const BEFORE = `(() => {
  const now = Date.now.bind(Date), Old = Date;
  window.__phone = { ahead: Number(sessionStorage.getItem('__ahead') || 0), hidden: false };
  window.Date = class extends Old { constructor(...a) { if (a.length) super(...a); else super(Date.now()); } static now() { return now() + window.__phone.ahead; } };
  Object.defineProperty(document, 'hidden', { get: () => window.__phone.hidden });
  Object.defineProperty(document, 'visibilityState', { get: () => (window.__phone.hidden ? 'hidden' : 'visible') });
})();`;

// Starts Chrome and the server. `phone()` then opens a phone of its own each time, with nothing stored.
export async function startLab(folder) {
  const state = { asked: [], late: null };
  const server = await serve(resolve(folder), state);
  const origin = `http://127.0.0.1:${server.address().port}`;
  const { one, address } = await startChrome();
  const browser = await talkTo(address);

  // Options: width, height, scale (points of the picture for each px), slow (how many times slower the
  // processor), calm (a phone set to reduce motion), init (code to run before the page's own), open (false
  // leaves the page unopened), context (another phone's `context`, to open a second tab on it).
  async function phone({ width = PHONE.width, height = PHONE.height, scale = 1, slow = 1, calm = false, init = '', open = true, context = null } = {}) {
    const browserContextId = context ?? (await browser.send('Target.createBrowserContext')).browserContextId;
    const { targetId } = await browser.send('Target.createTarget', { url: 'about:blank', browserContextId, newWindow: true });
    const { sessionId } = await browser.send('Target.attachToTarget', { targetId, flatten: true });
    const send = (method, params) => browser.send(method, params, sessionId);
    const errors = []; // what went wrong in the page
    const listeners = new Set();
    const hear = (message) => {
      if (message.sessionId !== sessionId) return;
      if (message.method === 'Runtime.exceptionThrown') errors.push((message.params.exceptionDetails.exception?.description ?? message.params.exceptionDetails.text).split('\n')[0]);
      for (const each of [...listeners]) each(message.method, message.params);
    };
    browser.listeners.add(hear);
    for (const domain of ['Page', 'Runtime', 'Network', 'Performance']) await send(`${domain}.enable`);
    const size = (w, h) => send('Emulation.setDeviceMetricsOverride', { width: w, height: h, deviceScaleFactor: scale, mobile: true, screenOrientation: w > h ? { type: 'landscapePrimary', angle: 90 } : { type: 'portraitPrimary', angle: 0 } });
    await size(width, height);
    await send('Emulation.setTouchEmulationEnabled', { enabled: true, maxTouchPoints: 5 });
    if (slow > 1) await send('Emulation.setCPUThrottlingRate', { rate: slow });
    if (calm) await send('Emulation.setEmulatedMedia', { features: [{ name: 'prefers-reduced-motion', value: 'reduce' }] });
    await send('Page.addScriptToEvaluateOnNewDocument', { source: BEFORE });
    if (init) await send('Page.addScriptToEvaluateOnNewDocument', { source: init });

    // Runs a function in the page, with plain values handed over, and gives back what it returns.
    const run = async (what, ...values) => {
      const expression = typeof what === 'function' ? `(${what})(...${JSON.stringify(values)})` : what;
      const { result, exceptionDetails } = await send('Runtime.evaluate', { expression, awaitPromise: true, returnByValue: true, userGesture: true });
      if (exceptionDetails) throw new Error(`In the page: ${exceptionDetails.exception?.description ?? exceptionDetails.text}`);
      return result.value;
    };
    // Waits until a function in the page gives something true.
    const until = async (what, ms = 10000, ...values) => {
      for (const end = Date.now() + ms; ;) {
        const got = await run(what, ...values).catch((error) => { if (Date.now() > end) throw error; return false; });
        if (got) return got;
        if (Date.now() > end) throw new Error(`Waited ${ms / 1000} s for: ${String(what).slice(0, 120)}`);
        await sleep(50);
      }
    };
    const title = () => until(() => Boolean(window.fa) && document.getElementById('boot')?.hidden !== false, 30000).catch(() => until(() => Boolean(window.fa)));

    // Where the first thing on screen that a selector names is: { x, y, box }, or null. A thing in a room is as
    // big as the area that hears a touch. One that has to be scrolled to is brought into view.
    const find = (selector) => run((wanted) => {
      const sized = [...document.querySelectorAll(wanted)].map((e) => [e, (e.dataset.thing ? e.querySelector('rect.hit') || e : e).getBoundingClientRect()])
        .filter(([e, r]) => r.width && r.height && getComputedStyle(e).visibility !== 'hidden');
      const across = ([, r]) => r.x + r.width / 2 > 0 && r.x + r.width / 2 < innerWidth;
      const down = ([, r]) => r.y + r.height / 2 > 0 && r.y + r.height / 2 < innerHeight;
      let pick = sized.find((one) => across(one) && down(one));
      if (!pick) {
        pick = sized.find(across);
        if (!pick) return null;
        pick[0].scrollIntoView({ block: 'center' });
        pick[1] = pick[0].getBoundingClientRect();
      }
      const r = pick[1];
      return { x: r.x + r.width / 2, y: r.y + r.height / 2, box: { x: r.x, y: r.y, width: r.width, height: r.height } };
    }, selector);
    const spotOf = async (where) => {
      if (typeof where !== 'string') return where;
      const found = await find(where);
      if (!found) throw new Error(`Nothing on screen to touch: ${where}`);
      return found;
    };
    const touch = (type, points = []) => send('Input.dispatchTouchEvent', { type, touchPoints: points.map(({ x, y }) => ({ x, y })) });

    const picture = async () => readPicture(Buffer.from((await send('Page.captureScreenshot', { format: 'png' })).data, 'base64'));
    const one = {
      context: browserContextId, origin, send, run, until, find, touch, picture, errors, listeners, size,
      asked: state.asked, // every file the server was asked for, by any phone
      late: (match, ms) => { state.late = match ? { match, ms } : null; }, // hold files back; late(null) stops that
      wait: sleep,
      async open(path = '/index.html') { await send('Page.navigate', { url: origin + path }); await title(); await sleep(300); },
      // The page is told that it's hidden first, as every browser does when a page goes away.
      async reload() { await run(() => { __phone.hidden = true; }).catch(() => {}); await send('Page.reload'); await sleep(200); await title(); await sleep(300); },
      // A finger: down for `ms`, then up. Takes a selector or { x, y }.
      async tap(where, ms = 40) { const p = await spotOf(where); await touch('touchStart', [p]); await sleep(ms); await touch('touchEnd'); return p; },
      // A finger that slides by (dx, dy) in `ms`, and lifts unless `keep`.
      async drag(where, dx, dy, ms = 300, keep = false) {
        const p = await spotOf(where), steps = Math.max(4, Math.round(ms / 16));
        await touch('touchStart', [p]);
        for (let i = 1; i <= steps; i += 1) { await touch('touchMove', [{ x: p.x + (dx * i) / steps, y: p.y + (dy * i) / steps }]); await sleep(ms / steps); }
        if (!keep) await touch('touchEnd');
      },
      // Everything the screen shows while `act` runs and for `ms` after it: [{ at, picture }], `at` in ms. A still screen sends nothing.
      async film(act, ms = 1000) {
        const shots = [];
        const catchShot = (method, params) => {
          if (method !== 'Page.screencastFrame') return;
          shots.push({ at: params.metadata.timestamp * 1000, png: params.data });
          send('Page.screencastFrameAck', { sessionId: params.sessionId }).catch(() => {});
        };
        listeners.add(catchShot);
        await send('Page.startScreencast', { format: 'png', everyNthFrame: 1 });
        await sleep(150);
        const from = Date.now();
        try {
          await act?.();
          await sleep(Math.max(0, ms - (Date.now() - from)));
        } finally {
          await send('Page.stopScreencast');
          listeners.delete(catchShot);
        }
        return shots.map(({ at, png }) => ({ at: Math.round(at - from), picture: readPicture(Buffer.from(png, 'base64')) }));
      },
      // Another app comes to the front, and leaves again after so many real minutes.
      async hide() { await run(() => { __phone.hidden = true; document.dispatchEvent(new Event('visibilitychange')); }); },
      async show(minutes = 0) { await run((ms) => { __phone.ahead += ms; sessionStorage.setItem('__ahead', __phone.ahead); __phone.hidden = false; document.dispatchEvent(new Event('visibilitychange')); }, minutes * 60000); },
      async close() { browser.listeners.delete(hear); await browser.send('Target.closeTarget', { targetId }).catch(() => {}); if (!context) await browser.send('Target.disposeBrowserContext', { browserContextId }).catch(() => {}); },
    };
    if (open) await one.open();
    return one;
  }

  return {
    folder: resolve(folder), origin, phone,
    async stop() { browser.close(); stop(one); server.closeAllConnections(); server.close(); },
  };
}
