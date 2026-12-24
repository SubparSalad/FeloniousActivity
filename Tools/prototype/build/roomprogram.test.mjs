// The room program (room-program/server.mjs), run for real: the files it hands out, what it
// turns away, its WebSocket with large and broken messages, and two players' games sharing
// a run through it while the host drops and comes back.
//
// Usage: node roomprogram.test.mjs <built web folder>

import { spawn } from 'node:child_process';
import { mkdtempSync, readFileSync, rmSync, writeFileSync } from 'node:fs';
import { tmpdir } from 'node:os';
import { randomBytes } from 'node:crypto';
import { readFile } from 'node:fs/promises';
import { request } from 'node:http';
import { connect } from 'node:net';
import { join, resolve } from 'node:path';
import { fileURLToPath, pathToFileURL } from 'node:url';
import { isDeepStrictEqual } from 'node:util';
import { goodHost, isPrivate } from '../room-program/server.mjs';

const folder = resolve(process.argv[2] || 'Saved/Prototype/web');
const web = (name) => import(pathToFileURL(`${folder}/${name}`).href);
const { loadCore } = await web('core.js');
const { createMember } = await web('friends/member.js');
console.warn = () => {};

let failures = 0;
const check = (what, ok, detail = '') => {
  if (!ok) failures += 1;
  console.log(`  ${ok ? '✓' : '✗'} ${what}${ok || !detail ? '' : `: ${detail}`}`);
};
const sleep = (ms) => new Promise((done) => setTimeout(done, ms));
async function until(test, ms = 8000) {
  const end = Date.now() + ms;
  while (!test() && Date.now() < end) await sleep(20);
  return Boolean(test());
}

// ---- The program

const script = fileURLToPath(new URL('../room-program/server.mjs', import.meta.url));
const scratch = mkdtempSync(join(tmpdir(), 'rooms-'));
const kept = join(scratch, 'friends', 'rooms.json');
const program = spawn(process.execPath, [script, folder, '--port', '0', '--keep', kept], { stdio: ['ignore', 'pipe', 'pipe'] });
process.on('exit', () => { program.kill(); rmSync(scratch, { recursive: true, force: true }); });
let said = '';
let complained = '';
program.stdout.on('data', (data) => { said += data; });
program.stderr.on('data', (data) => { complained += data; });
setTimeout(() => { console.log('  ✗ the test took too long'); process.exit(1); }, 60000).unref();

await until(() => /localhost:\d+/.test(said));
const port = Number(/localhost:(\d+)/.exec(said)?.[1]);
console.log('The room program:');
check('says the link for this PC', port > 0, said + complained);
if (!port) process.exit(1);
const host = `127.0.0.1:${port}`;

// ---- Addresses

check('takes home addresses only', ['127.0.0.1', '::1', '::ffff:192.168.1.5', '10.1.2.3', '172.16.0.1', '172.31.9.9', '169.254.1.1', 'fd12::1', 'fe80::1%eth0'].every(isPrivate)
  && ['8.8.8.8', '::ffff:8.8.8.8', '172.32.0.1', '192.169.0.1', '2001:db8::1', 'fd.example.com', '', undefined].every((a) => !isPrivate(a)));
check('takes home names only', ['localhost', 'localhost:8787', '192.168.1.5:80', '[::1]:8787'].every(goodHost)
  && ['evil.com', 'localhost.evil.com', '8.8.8.8:8787', '127.0.0.1.evil.com', 'a@127.0.0.1', '', undefined].every((h) => !goodHost(h)));

// ---- Files

const get = (path, headers = {}) => new Promise((done, failed) => {
  request({ host: '127.0.0.1', port, path, headers }, (response) => {
    const parts = [];
    response.on('data', (part) => parts.push(part));
    response.on('end', () => done({ status: response.statusCode, type: response.headers['content-type'], body: Buffer.concat(parts) }));
  }).on('error', failed).end();
});

const page = await get('/friends.html?join=ABCDE');
check('serves the page', page.status === 200 && page.type.startsWith('text/html') && page.body.equals(await readFile(`${folder}/friends.html`)));
const module_ = await get('/friends/member.js');
check('serves scripts as scripts', module_.status === 200 && module_.type.startsWith('text/javascript'), module_.type);
check('serves the rules as a script', (await get('/sim.mjs')).type?.startsWith('text/javascript'));
check('gives the folder its index', (await get('/')).body.equals(await readFile(`${folder}/index.html`)));
const outside = ['/../../../etc/passwd', '/%2e%2e/%2e%2e/etc/passwd', '/friends/..%2f..%2f..%2fetc/passwd', '/..%5c..%5cwindows', '/%00', '/%zz', '/nothing.js'];
const answers = await Promise.all(outside.map((path) => get(path)));
check('gives nothing from outside the folder', answers.every((a) => a.status === 404), answers.map((a) => a.status).join(' '));
check('turns away another name for this PC', (await get('/', { Host: 'evil.com' })).status === 403);
const told = await get('/friends/room-here');
const { links } = JSON.parse(told.body);
check('tells the links for the others', told.status === 200 && Array.isArray(links) && links.every((l) => l.endsWith(`:${port}`) && l.startsWith('http://')), String(told.body));

// ---- The WebSocket

const open = (code, origin = `http://${host}`, path = `/room?code=${code}`) => {
  const socket = new WebSocket(`ws://${host}${path}`, { headers: origin ? { origin } : {} });
  socket.got = [];
  socket.answers = true; // says yes to whoever knocks
  socket.addEventListener('message', ({ data }) => {
    const msg = JSON.parse(data);
    socket.got.push(msg);
    if (msg.t === 'who' && socket.answers) for (const { who } of msg.knocks) socket.say({ t: 'letin', who, ok: true });
  });
  socket.addEventListener('close', (event) => { socket.code = event.code; });
  socket.addEventListener('error', () => { socket.failed = true; });
  socket.say = (msg) => socket.send(typeof msg === 'string' ? msg : JSON.stringify(msg));
  socket.has = (type) => socket.got.find((msg) => msg.t === type);
  socket.ready = new Promise((done) => {
    socket.addEventListener('open', () => done(true));
    socket.addEventListener('error', () => done(false));
  });
  return socket;
};

check('refuses another website\'s page', !(await open('AAAAA', 'http://evil.com').ready));
check('refuses a page that says nothing of itself', !(await open('AAAAA', '').ready));
check('refuses a bad room code', !(await open('x', `http://${host}`, '/room?code=abc').ready));

const one = open('BBBBB');
check('opens for its own page', await one.ready);
one.say({ t: 'cmd', n: 1, line: 'look' });
check('says unknown to a window not in the room', await until(() => one.has('unknown')));
one.say({ t: 'hello', name: 'One', key: 'k1' });
check('lets a player in', await until(() => one.has('welcome')) && one.has('welcome').seat === 1);
check('beats', await until(() => one.has('alive'), 2000));
const two = open('BBBBB');
await two.ready;
two.say({ t: 'hello', name: 'Two', key: 'k2' });
await until(() => two.has('welcome'));
check('puts one code in one room', two.has('welcome')?.seat === 2);

// Lines of a megabyte, so that both directions cross every length a frame can say.
for (const size of [100, 1000, 70000, 3 * 1024 * 1024]) {
  const line = 'é'.repeat(size);
  one.say({ t: 'did', term: one.has('welcome').term, lines: [line], seat: 1, n: 0, paused: 0 });
  const there = await until(() => two.got.some((m) => m.t === 'did' && m.lines[0] === line));
  check(`passes on a message of ${size} letters`, there);
}

for (const bad of ['', 'nonsense', 'null', '7', '[]', '{}', '{"t":"hello","name":{"toString":1,"valueOf":1},"key":"k9"}',
  '{"t":"cmd","line":{"toString":1,"valueOf":1}}', '{"t":"history","entries":5}', '['.repeat(100000) + ']'.repeat(100000)]) one.say(bad);
two.say({ t: 'resync' });
check('lives through bad messages', await until(() => two.has('history')) && program.exitCode === null);

const big = open('CCCCC');
await big.ready;
big.say('x'.repeat(17 * 1024 * 1024));
check('closes on a message too large', await until(() => big.code !== undefined || big.failed) && program.exitCode === null, `code ${big.code}`);

two.close();
check('takes a closed connection out of the room', await until(() => one.got.some((m) => m.t === 'who' && m.here.length === 1)));
one.close();
await sleep(200);
const later = open('BBBBB');
await later.ready;
later.say({ t: 'hello', name: 'One', key: 'k1' });
await until(() => later.has('welcome'));
await sleep(100);
check('drops an empty room', later.has('welcome')?.seat === 1 && !later.has('history'));

// ---- Who may come in

later.answers = false;
const stranger = open('BBBBB');
await stranger.ready;
stranger.say({ t: 'hello', name: 'Stranger', key: 'k9' });
await until(() => later.got.some((m) => m.t === 'who' && m.knocks.some((k) => k.name === 'Stranger')));
for (const msg of [{ t: 'resync' }, { t: 'cmd', n: 1, line: 'look' }, { t: 'takeover' }, { t: 'letin', who: 'w1', ok: true }]) stranger.say(msg);
await sleep(700);
check('tells a stranger with the code nothing', stranger.got.length > 0 && stranger.got.every((m) => m.t === 'knocking' || m.t === 'alive'), JSON.stringify(stranger.got));
later.close();
await until(() => stranger.got.at(-1)?.t === 'alive' && stranger.got.some((m) => m.t === 'knocking' && !m.home));
stranger.close();
await sleep(200);
const alone = open('BBBBB');
await alone.ready;
alone.say({ t: 'hello', name: 'Stranger', key: 'k9' });
await sleep(500);
check('keeps them out of an empty room too', alone.has('knocking') && !alone.has('welcome'), JSON.stringify(alone.got));
alone.close();
const list = readFileSync(kept, 'utf8');
check('remembers who was let in, with their keys scrambled', JSON.parse(list).BBBBB.map((m) => m.name).join() === 'One,Two' && !/"k[12]"/.test(list), list);
{
  // Started again, as tomorrow.
  const { startRoomProgram } = await import(pathToFileURL(script).href);
  const next = await startRoomProgram({ folder, port: 0, keep: kept });
  const at = (key) => {
    const socket = new WebSocket(`ws://127.0.0.1:${next.port}/room?code=BBBBB`, { headers: { origin: `http://127.0.0.1:${next.port}` } });
    socket.got = [];
    socket.addEventListener('open', () => socket.send(JSON.stringify({ t: 'hello', name: key, key })));
    socket.addEventListener('message', ({ data }) => socket.got.push(JSON.parse(data).t));
    return socket;
  };
  const outsider = at('k9');
  await until(() => outsider.got.length);
  const friend = at('k2');
  check('knows them again tomorrow, and still nobody else', await until(() => friend.got.includes('welcome')) && !outsider.got.includes('welcome'), `${friend.got} / ${outsider.got}`);
  await next.close();
  // Two programs on one list: neither forgets the other's rooms.
  const [left, right] = [await startRoomProgram({ folder, port: 0, keep: kept }), await startRoomProgram({ folder, port: 0, keep: kept })];
  for (const [{ port: at_ }, code] of [[left, 'LLLLL'], [right, 'RRRRR']]) {
    const socket = new WebSocket(`ws://127.0.0.1:${at_}/room?code=${code}`, { headers: { origin: `http://127.0.0.1:${at_}` } });
    socket.addEventListener('open', () => socket.send(JSON.stringify({ t: 'hello', name: code, key: code })));
    await until(() => readFileSync(kept, 'utf8').includes(code));
  }
  check("two programs keep each other's rooms", ['BBBBB', 'LLLLL', 'RRRRR'].every((code) => code in JSON.parse(readFileSync(kept, 'utf8'))));
  await left.close();
  await right.close();
  const stops = [];
  for (const bad of ['broken', '', '[]', '{"CCCCC":"x"}', '{"CCCCC":[null]}', '{"CCCCC":[{"key":1}]}']) {
    writeFileSync(kept, bad);
    stops.push(await startRoomProgram({ folder, port: 0, keep: kept }).then((it) => it.close().then(() => false), (error) => error.message.includes("can't be read")));
  }
  check('stops rather than open every room when its list is damaged', stops.every(Boolean), stops.join());
}

// ---- Frames by hand: what Node's WebSocket never sends

function raw() {
  const socket = connect(port, '127.0.0.1');
  const at = { socket, data: Buffer.alloc(0), over: false };
  socket.on('data', (data) => { at.data = Buffer.concat([at.data, data]); });
  socket.on('error', () => {});
  socket.on('close', () => { at.over = true; });
  socket.write(`GET /room?code=DDDDD HTTP/1.1\r\nHost: ${host}\r\nOrigin: http://${host}\r\nUpgrade: websocket\r\nConnection: Upgrade\r\nSec-WebSocket-Version: 13\r\nSec-WebSocket-Key: ${randomBytes(16).toString('base64')}\r\n\r\n`);
  return at;
}
function masked(first, text) {
  const body = Buffer.from(text);
  const mask = randomBytes(4);
  const head = body.length < 126 ? Buffer.from([first, 0x80 | body.length]) : Buffer.from([first, 0xfe, body.length >> 8, body.length & 255]);
  return Buffer.concat([head, mask, Buffer.from(body.map((byte, i) => byte ^ mask[i % 4]))]);
}
const has = (at, bytes) => at.data.includes(Buffer.from(bytes));

const hand = raw();
await until(() => has(hand, '\r\n\r\n'));
const hello = JSON.stringify({ t: 'hello', name: 'Hand', key: 'h', holds: null, pad: 'x'.repeat(300) });
const pieces = Buffer.concat([masked(0x01, hello.slice(0, 7)), masked(0x89, 'are you there'), masked(0x00, hello.slice(7, 9)), masked(0x80, hello.slice(9))]);
for (let i = 0; i < pieces.length; i += 5) { hand.socket.write(pieces.subarray(i, i + 5)); if (i % 50 === 0) await sleep(1); }
check('puts a message in pieces back together', await until(() => has(hand, '"t":"welcome"')));
check('answers a ping in the middle of it', has(hand, Buffer.concat([Buffer.from([0x8a, 13]), Buffer.from('are you there')])));
hand.socket.write(masked(0x88, ''));
check('answers a close and hangs up', await until(() => hand.over) && has(hand, [0x88, 2, 0x03, 0xe8]));

for (const [what, bytes, code] of [
  ['an unmasked frame', Buffer.from([0x81, 2, 0x68, 0x69]), 1002],
  ['a piece with no beginning', masked(0x80, 'x'), 1002],
  ['a binary message', masked(0x82, 'x'), 1003],
  ['text that isn\'t UTF-8', masked(0x81, Buffer.from([0xff, 0xfe])), 1007],
  ['a length past the limit', Buffer.from([0x81, 0xff, 0, 0, 0, 1, 0, 0, 0, 0]), 1009],
]) {
  const at = raw();
  await until(() => has(at, '\r\n\r\n'));
  at.socket.write(bytes);
  check(`closes on ${what}`, await until(() => at.over) && has(at, [0x88, 2, code >> 8, code & 255]));
}

// ---- Two players share a run

const TIMES = ['GoneMs', 'HostSilentMs', 'ReadyMs', 'GatherMs'];
async function player(name, hosting, copy = { kept: null }) {
  const real = await loadCore();
  const at = { real, copy };
  const screen = {
    view: { phase: 'title' },
    take(reply) { screen.view = reply.view; },
    game: { resume() { const reply = at.member.core.resume(); if (reply.ok) screen.take(reply); }, refuse() {}, close() {} },
  };
  at.screen = screen;
  at.member = createMember(real, () => screen, {
    hosting,
    keep: { read: () => structuredClone(copy.kept), write: (value) => { copy.kept = structuredClone(value); }, saved: () => copy.saved, save: (its) => { copy.saved = its; }, setAside: () => true },
    clock: { now: () => performance.now(), every: (fn, ms) => { at.timer = setInterval(fn, ms); } },
  });
  at.socket = open('EEEEE');
  await at.socket.ready;
  let heard = performance.now();
  at.member.connect({ send: (msg) => { if (at.socket.readyState === 1) at.socket.say(msg); }, quiet: () => performance.now() - heard });
  at.socket.addEventListener('message', ({ data }) => { heard = performance.now(); at.member.onMessage(JSON.parse(data)); });
  const times = Object.fromEntries(TIMES.filter((t) => real.rules.tuning[t] !== undefined).map((t) => [t, real.rules.tuning[t]]));
  at.socket.say({ t: 'hello', name, key: name, holds: at.member.holds(), times });
  return at;
}
const leave = (at) => { at.member.keep(); clearInterval(at.timer); at.socket.close(); };
const do_ = (at, line) => at.screen.take(at.member.core.send(line));
async function same(a, b) {
  const leader = a.member.hosting() ? a : b;
  do_(leader, 'pause');
  const ok = await until(() => a.member.paused() && b.member.paused() && a.member.log().num === b.member.log().num
    && isDeepStrictEqual(a.real.view(), b.real.view()), 5000);
  do_(leader, 'unpause');
  await sleep(200);
  return ok;
}

const first = await player('P1', true);
await until(() => first.member.seat() === 1);
first.screen.take(first.member.core.newGame({ seed: 7, tester: 'P1' }));
let second = await player('P2', false);
check('seats two players', await until(() => second.member.seat() === 2 && second.real.view().phase !== 'title'));
do_(second, 'closet');
do_(first, 'look');
await sleep(500);
check('both see the same run', await same(first, second));
const before = second.member.log().num;
check('the run is under way', before > 2 && second.member.log().run === first.member.log().run);

leave(first);
check('the other takes over when the host drops', await until(() => second.member.hosting()));
do_(second, 'soil');
await sleep(500);
check('and the run goes on', second.member.log().num > before);
const back = await player('P1', false, first.copy);
check('the one who dropped sits down again', await until(() => back.member.seat() === 1 && back.member.log().num > before));
check('and sees the same run', await same(second, back));
check('no game drifted', ![...first.member.events, ...second.member.events, ...back.member.events].some((e) => e.what === 'mismatch'));
leave(second);
leave(back);

check('the program is still running', program.exitCode === null, complained);
console.log(failures ? `${failures} failed` : 'All passed.');
process.exit(failures ? 1 : 0);
