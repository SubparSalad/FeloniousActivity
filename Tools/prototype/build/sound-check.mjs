// Measures how the browser game sounds. It plays about a minute by touch, records everything
// that reaches the speaker, and fails (exit 1) when the sound breaks a rule below.
//
//   node sound-check.mjs <built web folder>   (without one, Saved/Prototype/web)
//
// 1. Loudness of the minute (ITU-R BS.1770, gated): -18 LUFS, give or take 2.
// 2. Highest true peak: -1 dBTP at most.
// 3. Bare tones (oscillators started): none.
// 4. Putting the phone away fades the sound out, and coming back brings it in without a click.
// It also prints the loudness above 300 Hz (about what a phone speaker plays) and the sounds the
// game named in window.__soundLog. The minute is written to Saved/Sound/minute.wav to listen to.
//
// It needs node 22 and Chrome ($CHROME, or the usual names), and nothing else.

import { spawn } from 'node:child_process';
import { accessSync, constants, mkdirSync, mkdtempSync, readFileSync, readlinkSync, rmSync, statSync, writeFileSync } from 'node:fs';
import { createServer } from 'node:http';
import { tmpdir } from 'node:os';
import { delimiter, dirname, extname, join, relative, resolve, sep } from 'node:path';
import { fileURLToPath } from 'node:url';

const LOUDNESS = -18, LOUDNESS_GIVE = 2, PEAK = -1; // LUFS, LU, dBTP
const PHONE_HZ = 300;
const QUIET = 0.001, FADE_MS = 600, BACK_MS = 1500, SOFT = 0.03; // 0.001 is -60 dBFS, 0.03 is -30
const MINUTE_MS = 60000;
const SCREEN = { width: 390, height: 844, deviceScaleFactor: 1, mobile: true };
const WAV = resolve(dirname(fileURLToPath(import.meta.url)), '../../../Saved/Sound/minute.wav');
const sleep = (ms) => new Promise((done) => setTimeout(done, ms));
const wrong = []; // what went wrong in the page, or in playing it

// ---- Leaving nothing behind, however the run ends

let chrome = null, profile = null;
const remove = (path) => rmSync(path, { recursive: true, force: true, maxRetries: 10, retryDelay: 100 });
function cleanUp() {
  if (chrome?.pid) try { process.kill(-chrome.pid, 'SIGKILL'); } catch { /* already gone */ }
  if (profile) try { remove(dirname(readlinkSync(join(profile, 'SingletonSocket')))); } catch { /* Chrome never made one */ }
  if (profile) try { remove(profile); } catch (error) { console.error(`Couldn't remove ${profile}: ${error.message}`); }
  chrome = profile = null;
}
process.on('exit', cleanUp);
for (const [signal, number] of [['SIGHUP', 1], ['SIGINT', 2], ['SIGQUIT', 3], ['SIGTERM', 15]]) process.on(signal, () => process.exit(128 + number));
process.on('uncaughtException', (error) => { console.error(error); process.exit(1); });

// ---- The folder, its server, and Chrome (as in budget.mjs)

const folder = resolve(process.argv[2] || 'Saved/Prototype/web');
const isFile = (path) => { try { return statSync(path).isFile(); } catch { return false; } };
if (!isFile(join(folder, 'index.html'))) { console.error(`No index.html in ${folder}.\nUsage: node sound-check.mjs <built web folder>`); process.exit(2); }
const TYPES = { '.html': 'text/html; charset=utf-8', '.css': 'text/css', '.js': 'text/javascript', '.mjs': 'text/javascript', '.json': 'application/json', '.wasm': 'application/wasm', '.svg': 'image/svg+xml', '.png': 'image/png', '.jpg': 'image/jpeg', '.webp': 'image/webp', '.mp3': 'audio/mpeg', '.ogg': 'audio/ogg', '.wav': 'audio/wav', '.m4a': 'audio/mp4', '.woff2': 'font/woff2' };

function serve() {
  const server = createServer((request, response) => {
    let path = resolve(folder, `.${decodeURIComponent(request.url.split(/[?#]/)[0])}`);
    if (path === folder) path = join(folder, 'index.html');
    if (!path.startsWith(folder + sep) || !isFile(path)) {
      if (!path.endsWith('favicon.ico')) wrong.push(`404 for ${request.url}`);
      response.writeHead(404).end();
      return;
    }
    const body = readFileSync(path);
    // A sound still waiting in Git LFS won't play, and the game would fall back to a tone.
    if (body.length < 1024 && body.toString('latin1').startsWith('version https://git-lfs')) wrong.push(`${relative(folder, path)} is a Git LFS pointer: run "git lfs pull"`);
    response.writeHead(200, { 'Content-Type': TYPES[extname(path).toLowerCase()] ?? 'application/octet-stream', 'Content-Length': body.length });
    response.end(body);
  });
  return new Promise((done) => server.listen(0, '127.0.0.1', () => done(server)));
}

const runnable = (path) => { try { accessSync(path, constants.X_OK); return isFile(path); } catch { return false; } };
const command = (name) => (name.includes('/') ? [name] : (process.env.PATH ?? '').split(delimiter).filter(Boolean).map((dir) => join(dir, name))).find(runnable);
const LOOKED_FOR = ['google-chrome', 'google-chrome-stable', 'chromium', 'chromium-browser', '/opt/pw-browsers/chromium'];
const findChrome = () => (process.env.CHROME ? command(process.env.CHROME) : LOOKED_FOR.map(command).find(Boolean));

function startChrome(path) {
  profile = mkdtempSync(join(tmpdir(), 'sound-chrome-'));
  // The autoplay rule a phone has, so the game's own "no sound before a touch" is what's tested.
  const args = ['--headless=new', '--remote-debugging-port=0', `--user-data-dir=${profile}`, '--no-first-run', '--no-default-browser-check',
    '--disable-background-networking', '--disable-component-update', '--disable-default-apps', '--disable-extensions', '--disable-sync',
    '--disable-breakpad', '--disable-crash-reporter', '--disable-gpu', '--disable-dev-shm-usage', '--mute-audio',
    '--autoplay-policy=document-user-activation-required', 'about:blank'];
  if (process.getuid?.() === 0 || process.env.CI) args.unshift('--no-sandbox');
  chrome = spawn(path, args, { detached: true, stdio: ['ignore', 'ignore', 'pipe'] });
  return new Promise((done, fail) => {
    let said = '';
    const stop = (why) => fail(new Error(`Chrome ${why}. ${said.trim()}`));
    const timer = setTimeout(() => stop("wasn't ready after 30 seconds"), 30000);
    chrome.on('error', fail);
    chrome.on('exit', (code) => { clearTimeout(timer); stop(`stopped (code ${code}) before it was ready`); });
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
  const waiting = new Map(), listeners = new Set(), closed = () => new Error('Chrome closed in the middle of the check.');
  let count = 0;
  socket.onmessage = ({ data }) => {
    const message = JSON.parse(data);
    if (message.id === undefined) { for (const hear of listeners) hear(message); return; }
    const { done, fail, method } = waiting.get(message.id);
    waiting.delete(message.id);
    if (message.error) fail(new Error(`Chrome refused ${method}: ${message.error.message}`));
    else done(message.result);
  };
  socket.onclose = () => { for (const { fail } of waiting.values()) fail(closed()); };
  const send = (method, params = {}, sessionId = undefined) => new Promise((done, fail) => {
    if (socket.readyState !== WebSocket.OPEN) { fail(closed()); return; }
    waiting.set(++count, { done, fail, method });
    socket.send(JSON.stringify({ id: count, method, params, sessionId }));
  });
  return { send, listeners, close: () => socket.close() };
}

// ---- The ear: runs in the page before the page's own code

// Whatever is connected to a speaker is also connected to a mono recorder on the audio thread.
// The 128 samples of each turn of that thread arrive in order, with the clock time. The frame
// count only says how late the recorder joined: Chrome now and then repeats or skips a number.
function ear() {
  const WORKLET = `registerProcessor('fa-ear', class extends AudioWorkletProcessor {
    process(inputs) {
      const block = inputs[0][0] ? inputs[0][0].slice() : new Float32Array(128);
      this.port.postMessage([Date.now(), currentFrame, block], [block.buffer]);
      return true;
    }
  });`;
  const url = URL.createObjectURL(new Blob([WORKLET], { type: 'text/javascript' }));
  const ears = new Map();
  Object.assign(window, { __soundLog: [], __starts: { tones: 0, buffers: 0 }, __away: false });
  Object.defineProperty(document, 'hidden', { get: () => window.__away });
  Object.defineProperty(document, 'visibilityState', { get: () => (window.__away ? 'hidden' : 'visible') });
  const { connect, disconnect } = AudioNode.prototype;
  function earFor(context) {
    let it = ears.get(context);
    if (it) return it;
    const mono = { channelCount: 1, channelCountMode: 'explicit' };
    const input = new GainNode(context, mono);
    ears.set(context, it = { input, rate: context.sampleRate, chunks: [] });
    context.audioWorklet.addModule(url).then(() => {
      const node = new AudioWorkletNode(context, 'fa-ear', { numberOfOutputs: 0, ...mono });
      node.port.onmessage = ({ data }) => it.chunks.push(data);
      connect.call(input, node);
    }).catch((error) => console.error(`The recorder didn't start: ${error.message}`));
    return it;
  }
  AudioNode.prototype.connect = function (to, output) {
    const result = connect.apply(this, arguments);
    if (to instanceof AudioDestinationNode && this.context instanceof AudioContext) connect.call(this, earFor(this.context).input, output ?? 0);
    return result;
  };
  AudioNode.prototype.disconnect = function (to) {
    const result = disconnect.apply(this, arguments);
    if (to instanceof AudioDestinationNode && ears.has(this.context)) disconnect.call(this, ears.get(this.context).input);
    return result;
  };
  // The recorder is set up as soon as a context exists, so the first sound isn't missed.
  window.AudioContext = class extends AudioContext { constructor(...args) { super(...args); earFor(this); } };
  for (const [Kind, name] of [[OscillatorNode, 'tones'], [AudioBufferSourceNode, 'buffers']]) {
    const start = Kind.prototype.start;
    Kind.prototype.start = function (...args) { window.__starts[name] += 1; return start.apply(this, args); };
  }
  // Everything heard, as unbroken stretches: a new one starts after a gap in time.
  window.__heard = () => [...ears.values()].flatMap(({ rate, chunks }) => {
    const stretches = [];
    let now = null;
    for (const [ms, frame, block] of chunks) {
      if (!now || ms - (now.ms + (now.blocks.length * 128000) / rate) > 250) stretches.push(now = { rate, ms: ms - 128000 / rate, frame, blocks: [] });
      now.blocks.push(block);
    }
    return stretches.map(({ blocks, ...stretch }) => {
      const bytes = new Uint8Array(new Float32Array(blocks.length * 128).map((_, i) => blocks[i >> 7][i & 127]).buffer);
      let text = '';
      for (let i = 0; i < bytes.length; i += 32768) text += String.fromCharCode(...bytes.subarray(i, i + 32768));
      return { ...stretch, data: btoa(text) };
    });
  });
}

// ---- A minute of play, by touch

async function play(send) {
  const ask = async (code) => {
    const { result, exceptionDetails } = await send('Runtime.evaluate', { expression: code, returnByValue: true });
    if (exceptionDetails) throw new Error(exceptionDetails.exception?.description ?? exceptionDetails.text);
    return result.value;
  };
  // The middle of the first thing a finger could really press.
  const find = (selector) => ask(`(() => {
    for (const e of document.querySelectorAll(${JSON.stringify(selector)})) {
      const box = () => (e.dataset.thing ? e.querySelector('rect.hit') || e : e).getBoundingClientRect();
      if (box().bottom > innerHeight || box().top < 0) e.scrollIntoView({ block: 'nearest' });
      const r = box(), x = r.x + r.width / 2, y = r.y + r.height / 2, top = r.width && document.elementFromPoint(x, y);
      if (top && (e === top || e.contains(top) || top.contains(e))) return { x, y };
    }
    return null;
  })()`);
  const touch = (type, x, y) => send('Input.dispatchTouchEvent', { type, touchPoints: type === 'touchEnd' ? [] : [{ x, y }] });
  // Waits up to 4 s for it, then puts a finger on it (ms long, sliding dy). A step that can't
  // be done is reported, unless it is one that only may be there.
  async function press(selector, { ms = 60, dy = 0, after = 700, may = false } = {}) {
    let at = null;
    for (let n = 0; !(at = await find(selector)) && n < (may ? 3 : 40); n += 1) await sleep(100);
    if (!at) { if (!may) wrong.push(`couldn't press ${selector}`); return false; }
    await touch('touchStart', at.x, at.y);
    if (dy) for (let i = 1; i <= 40; i += 1) { await sleep(ms / 40); await touch('touchMove', at.x, at.y + (dy * i) / 40); }
    else await sleep(ms);
    await touch('touchEnd');
    await sleep(after);
    return true;
  }
  const thing = (name, how) => press(`[data-thing="${name}"]`, how);
  const act = (name, how) => press(`[data-act="${name}"]`, how);
  const spot = (name, after = 1500) => press(`#spotstrip [data-spot="${name}"]`, { after });

  await sleep(1000);
  if ((await ask('window.__heard()')).length) wrong.push('sound was running before the first touch');
  const started = Date.now();
  await act('new', { after: 2500 });
  // The closet: open it, fill the pot, plant, fetch the can and water, move the lamp.
  await thing('closet-door', { after: 1200 });
  await thing('soil'); await thing('pot', { after: 1500 });
  await thing('seeds'); await thing('pot', { after: 1500 });
  await spot('table', 700); await thing('can'); await spot('closet', 700);
  await thing('pot', { ms: 3000, after: 1500 });
  await act('down', { may: true });
  await thing('lamp', { ms: 800, dy: 70 }); await thing('lamp', { ms: 800, dy: -40, after: 1500 });
  // The table: carry the stash jar over, read Pruitt's note, then weigh and bag.
  await thing('stash'); await spot('table');
  if (await thing('note', { may: true, after: 2000 })) await act('back');
  await thing('scale'); await act('size');
  const grams = await ask('fa.core.rules.packages.find((p) => p.row === fa.view.scale.size)?.grams ?? 1');
  for (let n = 0; n < 40; n += 1) {
    const left = grams - (await ask('fa.view.scale.reading'));
    if (left <= 0.05) break;
    await press(`[data-act="grab"][data-row="${left > 1.6 ? 'handful' : left > 0.3 ? 'pinch' : 'crumb'}"]`, { after: 150, may: true });
    if (!(await press('button.btn[data-act="add"]', { after: 400 }))) break;
  }
  await press('[data-at="seal"]', { ms: 2200, after: 1500 });
  if (!(await ask('fa.view.bags.length'))) wrong.push('no bag got sealed');
  await act('done', { may: true }); await act('away', { may: true });
  // The phone: read what came in, then set a price.
  await thing('phone', { after: 1500 });
  if (await act('next', { may: true, after: 1800 })) { await act('accept', { may: true }); await act('back', { may: true }); await act('back', { may: true }); }
  await act('price');
  for (let i = 0; i < 3; i += 1) await act('more', { after: 350 });
  await act('set', { after: 1200 });
  await act('down');
  // The door (open it, shut it), the bed, and back. Then wait out the rest of the minute.
  await spot('door', 2000); await thing('door', { after: 2000, may: true }); await thing('door', { may: true, after: 1500 });
  await spot('bed', 3000); await spot('closet');
  await sleep(Math.max(0, MINUTE_MS - (Date.now() - started)));
  const ended = Date.now();
  const log = await ask('window.__soundLog');

  // Put away, the way a phone does it, then picked up again with one tap.
  const turn = (away) => ask(`window.__away = ${away}; document.dispatchEvent(new Event('visibilitychange')); Date.now()`);
  const awayAt = await turn(true);
  await sleep(2000);
  await turn(false);
  await sleep(500);
  const tapAt = Date.now();
  await act('resume');
  await sleep(2000);
  // Buffer.from can hand back an odd offset, which a Float32Array refuses: copy the bytes first.
  const stretches = (await ask('window.__heard()')).map((s) => ({ ...s, samples: new Float32Array(new Uint8Array(Buffer.from(s.data, 'base64')).buffer) }));
  return { started, ended, awayAt, tapAt, stretches, log, starts: await ask('window.__starts') };
}

async function run(path) {
  const server = await serve();
  let browser = null;
  const watchdog = setTimeout(cleanUp, 5 * MINUTE_MS);
  try {
    browser = await talkTo(await startChrome(path));
    const { targetId } = await browser.send('Target.createTarget', { url: 'about:blank' });
    const { sessionId } = await browser.send('Target.attachToTarget', { targetId, flatten: true });
    const send = (method, params) => browser.send(method, params, sessionId);
    browser.listeners.add(({ method, params }) => {
      if (method === 'Runtime.exceptionThrown') wrong.push((params.exceptionDetails.exception?.description ?? params.exceptionDetails.text).split('\n')[0]);
      if (method === 'Runtime.consoleAPICalled' && params.type === 'error') wrong.push(String(params.args[0]?.value));
    });
    await send('Page.enable');
    await send('Runtime.enable');
    await send('Emulation.setDeviceMetricsOverride', SCREEN);
    await send('Emulation.setTouchEmulationEnabled', { enabled: true, maxTouchPoints: 1 });
    await send('Page.addScriptToEvaluateOnNewDocument', { source: `(${ear})();` });
    await send('Page.navigate', { url: `http://127.0.0.1:${server.address().port}/index.html` });
    for (let n = 0; !(await send('Runtime.evaluate', { expression: '!!window.fa', returnByValue: true })).result.value; n += 1) {
      if (n > 300) throw new Error('The page never got to the title screen.');
      await sleep(100);
    }
    return await play(send);
  } finally {
    clearTimeout(watchdog);
    browser?.close();
    cleanUp();
    server.closeAllConnections();
    server.close();
  }
}

// ---- Measuring

// The part of the recording from one clock time to another. Silence where nothing was heard.
function cut(stretches, from, to, rate) {
  const out = new Float32Array(Math.round(((to - from) / 1000) * rate));
  for (const { ms, samples } of stretches) {
    const offset = Math.round(((ms - from) / 1000) * rate);
    for (let i = Math.max(0, -offset); i < samples.length && offset + i < out.length; i += 1) out[offset + i] += samples[i];
  }
  return out;
}

// A second-order filter run over the samples.
function filter(x, [b0, b1, b2], [a1, a2]) {
  const y = new Float64Array(x.length);
  for (let i = 0, x1 = 0, x2 = 0, y1 = 0, y2 = 0; i < x.length; i += 1) {
    const out = b0 * x[i] + b1 * x1 + b2 * x2 - a1 * y1 - a2 * y2;
    [x2, x1, y2, y1] = [x1, x[i], y1, out];
    y[i] = out;
  }
  return y;
}

// Integrated loudness, ITU-R BS.1770: the K weighting, 400 ms blocks every 100 ms, and two gates.
// One channel, as ffmpeg reads a mono file.
function loudness(samples, rate) {
  let K = Math.tan((Math.PI * 1681.974450955533) / rate), Q = 0.7071752369554196;
  const high = 10 ** (3.999843853973347 / 20), band = high ** 0.4996667741545416;
  let a0 = 1 + K / Q + K * K;
  const shelved = filter(samples, [(high + (band * K) / Q + K * K) / a0, (2 * (K * K - high)) / a0, (high - (band * K) / Q + K * K) / a0], [(2 * (K * K - 1)) / a0, (1 - K / Q + K * K) / a0]);
  [K, Q] = [Math.tan((Math.PI * 38.13547087602444) / rate), 0.5003270373238773];
  a0 = 1 + K / Q + K * K;
  const y = filter(shelved, [1, -2, 1], [(2 * (K * K - 1)) / a0, (1 - K / Q + K * K) / a0]);
  const block = Math.round(rate * 0.4), step = Math.round(rate * 0.1), powers = [];
  for (let start = 0; start + block <= y.length; start += step) powers.push(y.subarray(start, start + block).reduce((sum, v) => sum + v * v, 0) / block);
  const level = (power) => -0.691 + 10 * Math.log10(power);
  const mean = (list) => list.reduce((a, b) => a + b, 0) / list.length;
  const loud = powers.filter((p) => level(p) > -70);
  if (!loud.length) return -Infinity;
  const gate = level(mean(loud)) - 10;
  return level(mean(loud.filter((p) => level(p) > gate)));
}

// Everything under the given pitch taken away: a fourth-order Butterworth high-pass.
function above(samples, rate, hz) {
  const w = (2 * Math.PI * hz) / rate, cos = Math.cos(w);
  return [0.5411961, 1.306563].reduce((x, Q) => {
    const alpha = Math.sin(w) / (2 * Q), a0 = 1 + alpha;
    return filter(x, [(1 + cos) / 2 / a0, -(1 + cos) / a0, (1 + cos) / 2 / a0], [(-2 * cos) / a0, (1 - alpha) / a0]);
  }, samples);
}

// The highest point of the wave, also between samples: 4 times oversampled with a windowed sinc.
function truePeak(samples) {
  const HALF = 24;
  const phases = [1, 2, 3].map((p) => Array.from({ length: 2 * HALF }, (_, i) => {
    const t = i - HALF + 1 - p / 4;
    return (Math.sin(Math.PI * t) / (Math.PI * t)) * (0.5 + 0.5 * Math.cos((Math.PI * t) / HALF));
  }));
  let peak = 0;
  for (let n = 0; n < samples.length; n += 1) {
    peak = Math.max(peak, Math.abs(samples[n]));
    for (const taps of phases) {
      let sum = 0;
      for (let i = 0; i < taps.length; i += 1) sum += taps[i] * (samples[n + i - HALF + 1] ?? 0);
      peak = Math.max(peak, Math.abs(sum));
    }
  }
  return 20 * Math.log10(peak);
}

// A 16-bit mono WAV file.
function wav(samples, rate) {
  const file = Buffer.alloc(44 + samples.length * 2);
  file.write('RIFF'); file.write('WAVEfmt ', 8); file.write('data', 36);
  [[4, 36 + samples.length * 2, 4], [16, 16, 4], [20, 1, 2], [22, 1, 2], [24, rate, 4], [28, rate * 2, 4], [32, 2, 2], [34, 16, 2], [40, samples.length * 2, 4]].forEach(([at, value, size]) => file.writeUIntLE(value, at, size));
  samples.forEach((v, i) => file.writeInt16LE(Math.round(Math.max(-1, Math.min(1, v)) * 32767), 44 + i * 2));
  return file;
}

const loudestIn = (x) => x.reduce((most, v) => Math.max(most, Math.abs(v)), 0);
const dB = (v) => (v > 0 ? `${(20 * Math.log10(v)).toFixed(1)} dBFS` : 'silence');

// ---- The check

const failures = [];
function judge(ok, what, said) {
  console.log(`${ok ? 'OK  ' : 'FAIL'}  ${what}: ${said}`);
  if (!ok) failures.push(what[0].toLowerCase() + what.slice(1));
}

const chromePath = findChrome();
if (!chromePath) { console.error(`No Chrome was found. Looked for: ${LOOKED_FOR.join(', ')}. Set CHROME to the program's path.`); process.exit(2); }
console.log(`Sound of ${folder}\n`);
const began = Date.now();
const { started, ended, awayAt, tapAt, stretches, log, starts } = await run(chromePath);
const rate = stretches[0]?.rate;
if (!rate) { console.log(`FAIL  Nothing reached the speaker.\n${wrong.join('\n')}`); process.exit(1); }
if (stretches.some((s) => s.rate !== rate)) wrong.push('the audio streams have different sample rates, which this check can\'t mix');

const minute = cut(stretches, started, ended, rate);
mkdirSync(dirname(WAV), { recursive: true });
writeFileSync(WAV, wav(minute, rate));

const lufs = loudness(minute, rate);
judge(Math.abs(lufs - LOUDNESS) <= LOUDNESS_GIVE, 'Loudness of the minute', `${lufs.toFixed(1)} LUFS. Wanted ${LOUDNESS} +/- ${LOUDNESS_GIVE} LUFS.`);
const peak = truePeak(minute);
judge(peak <= PEAK, 'Highest true peak', `${peak.toFixed(1)} dBTP. At most ${PEAK} dBTP.`);
console.log(`      Loudness above ${PHONE_HZ} Hz, about what a phone speaker plays: ${loudness(above(minute, rate, PHONE_HZ), rate).toFixed(1)} LUFS.`);
judge(starts.tones === 0, 'Bare tones', `${starts.tones} oscillators started (and ${starts.buffers} recordings or noise). Wanted 0.`);
const names = new Map();
for (const name of log) names.set(String(name), (names.get(String(name)) ?? 0) + 1);
console.log(`      Different sounds named in __soundLog: ${names.size}${names.size ? ` (${[...names].map(([name, n]) => `${name} ${n}`).join(', ')})` : ''}.`);

// Put away: quiet within FADE_MS, no click, and no stream stopped while it was still sounding
// (a click is a stream that ends or begins in the middle of a sound, so that is what is measured: the step
// from one sample to the next says nothing, because a bright, loud sound takes big steps all the time).
const sounding = loudestIn(cut(stretches, awayAt - 300, awayAt - 20, rate));
const after = cut(stretches, awayAt - 20, awayAt + 1900, rate);
const lastLoud = after.findLastIndex((v) => Math.abs(v) > QUIET);
const quietMs = lastLoud < 0 ? 0 : Math.max(0, (lastLoud / rate) * 1000 - 20);
const stopped = stretches.filter((s) => { const end = s.ms + (s.samples.length / rate) * 1000; return end > awayAt - 100 && end < awayAt + 1900; });
const chopped = Math.max(0, ...stopped.map((s) => loudestIn(s.samples.slice(-Math.round(rate * 0.005)))));
judge(sounding > QUIET && quietMs <= FADE_MS && chopped <= QUIET, 'Putting the phone away',
  sounding <= QUIET ? 'nothing was sounding, so no fade could be seen.'
    : `quiet after ${quietMs.toFixed(0)} ms (at most ${FADE_MS})${chopped > QUIET ? `, CUT OFF while still at ${dB(chopped)}` : ''}. It was at ${dB(sounding)} before.`);
const back = cut(stretches, tapAt, tapAt + 2000, rate);
const first = back.findIndex((v) => Math.abs(v) > QUIET);
const backMs = first < 0 ? Infinity : (first / rate) * 1000;
const entry = first < 0 ? 0 : loudestIn(back.slice(first, first + Math.round(rate * 0.005)));
judge(backMs <= BACK_MS && entry <= SOFT, 'Coming back',
  first < 0 ? 'no sound within 2 s of the tap.' : `sound ${backMs.toFixed(0)} ms after the tap (at most ${BACK_MS}), beginning at ${dB(entry)} (at most ${dB(SOFT)}).`);

// Numbers from a game that wasn't played through mean nothing, so that fails too.
const problems = [...new Set(wrong)];
if (problems.length) judge(false, 'The minute of play', `${problems.length} problem(s): ${problems.slice(0, 6).join(' | ')}`);
const joined = (Math.min(...stretches.map((s) => s.frame)) / rate) * 1000;
console.log(`\n      ${((ended - started) / 1000).toFixed(1)} s of play in ${stretches.length} stream(s) at ${rate} Hz. The recorder joined ${joined.toFixed(0)} ms into the first.`);
console.log(`      The minute is in ${relative(process.cwd(), WAV)}. The run took ${((Date.now() - began) / 1000).toFixed(0)} s.`);
console.log(failures.length ? `\nFAILED: ${failures.join('; ')}.` : '\nThe sound is within the rules.');
process.exitCode = failures.length ? 1 : 0;
