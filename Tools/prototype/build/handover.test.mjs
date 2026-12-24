// The room (web/friends/room.js) hands the hosting from player to player, over and over, on
// a bad network: messages come late but in order, players are cut off, reload, all drop at
// once, and the room itself starts again. After each stretch of that, everything settles
// and every window has to show the same game. Everything is wired here, with a clock of
// its own and seeded dice, so a failure comes back the same.
//
// Usage: node handover.test.mjs <built web folder> [seed] [host changes]

import { pathToFileURL } from 'node:url';
import { resolve } from 'node:path';
import { isDeepStrictEqual } from 'node:util';

const folder = resolve(process.argv[2] || 'Saved/Prototype/web');
const SEED = Number(process.argv[3] ?? 1);
const CHANGES = Number(process.argv[4] ?? 1000);
const web = (name) => import(pathToFileURL(`${folder}/${name}`));
const { loadCore } = await web('core.js');
const { createRoom } = await web('friends/room.js');
const { createMember } = await web('friends/member.js');
console.warn = () => {}; // the member says a mismatch out loud; they are counted here

// ---- Seeded dice

let state = SEED >>> 0;
function random() {
  state = (state + 0x6d2b79f5) >>> 0;
  let x = state;
  x = Math.imul(x ^ (x >>> 15), x | 1);
  x ^= x + Math.imul(x ^ (x >>> 7), x | 61);
  return ((x ^ (x >>> 14)) >>> 0) / 4294967296;
}
const under = (limit) => Math.floor(random() * limit);
const between = (low, high) => low + under(high - low + 1);
const one = (list) => list[under(list.length)];
const chance = (p) => random() < p;

// ---- What went wrong, the first few of each kind

const wrong = new Map(); // kind → { count, first }
function fail(kind, detail = '') {
  const seen = wrong.get(kind);
  if (seen) seen.count += 1;
  else wrong.set(kind, { count: 1, first: `at ${time} ms, stretch ${counts.stretches}: ${detail}` });
}

const counts = {
  stretches: 0, changes: 0, yields: 0, asked: 0, behind: 0, behindHosted: 0, restarts: 0, allDropped: 0,
  reloads: 0, midRequest: 0, cuts: 0, removed: 0, runs: 0, accepted: 0, answered: 0, commands: 0, aside: 0, days: 0, picks: 0,
};

// ---- The clock, the room and the wires

let time = 0;
const clock = { now: () => time, every: () => {} };
let room;
let forwarded; // "seat:n" → how many times the room passed it to a host, less the answers taken
let lastTerm;
let hostOfTerm;
let acceptedNums; // the num of every line this room took → how many times
const clone = (msg) => structuredClone(msg);

function openRoom() {
  room = createRoom({ anyone: true, now: () => time });
  forwarded = new Map();
  lastTerm = 0;
  hostOfTerm = new Map();
  acceptedNums = new Map();
}

// Each with a storage of its own, where its game keeps the save.
let storage;
Object.defineProperty(globalThis, 'localStorage', { configurable: true, get: () => storage });
function openStorage() {
  const map = new Map();
  return {
    getItem: (key) => (map.has(key) ? map.get(key) : null),
    setItem: (key, value) => { map.set(key, String(value)); },
    removeItem: (key) => { map.delete(key); },
    key: (i) => [...map.keys()][i] ?? null,
    get length() { return map.size; },
  };
}
const devices = [1, 2, 3, 4].map((i) => ({ key: `key${i}`, name: `P${i}`, copy: null, page: null, back: 0, storage: openStorage() }));
let pages = 0;
const gone = []; // events of pages that were closed

// The screens' side of one window, as far as the friends code touches it.
function screen(core) {
  const at = {
    view: { phase: 'title' },
    take(reply) { at.view = reply.view; },
    game: {
      resume() { const reply = core().resume(); if (reply.ok) at.take(reply); },
      refuse() {},
      close() {},
    },
  };
  return at;
}

function send(queue, msg) {
  // Mostly quick, now and then badly late. Never out of order.
  const delay = chance(0.01) ? between(500, 2500) : between(0, 120);
  const at = Math.max(queue.at(-1)?.at ?? 0, time + delay);
  queue.push({ at, msg: clone(msg) });
}

function hello(page) {
  page.greeting = true;
  send(page.up, { t: 'hello', name: page.device.name, key: page.device.key, holds: page.member.holds(), copy: page.member.copy(), times: page.times });
}

// Opens a window on a device: a new game, a new connection, the copy the device kept.
async function open(device, hosting = false) {
  storage = device.storage;
  const real = await loadCore();
  const page = { device, real, id: `page${(pages += 1)}`, up: [], down: [], cutUntil: 0, heard: time, pinged: time, sent: 0, waiting: new Set(), greeting: false };
  let member;
  page.screen = screen(() => member.core);
  member = createMember(real, () => page.screen, {
    hosting,
    clock,
    keep: { read: () => clone(device.copy), write: (copy) => { device.copy = clone(copy); }, saved: () => device.saved, save: (copy) => { device.saved = clone(copy); }, setAside: () => { counts.aside += 1; return true; } },
  });
  page.member = member;
  const { GoneMs, HostSilentMs, ReadyMs, GatherMs } = real.rules.tuning;
  page.times = Object.fromEntries(Object.entries({ GoneMs: GoneMs ?? 5000, HostSilentMs, ReadyMs, GatherMs }));
  member.connect({
    send: (msg) => { if (msg.t === 'cmd') page.sent = Math.max(page.sent, msg.n); send(page.up, msg); },
    quiet: () => time - page.heard,
  });
  device.page = page;
  hello(page);
  return page;
}

function close(page, keep = true) {
  if (keep) page.member.keep();
  gone.push(...page.member.events);
  page.device.page = null;
}

const live = () => devices.map((device) => device.page).filter(Boolean);

// One message reaches the room.
function arrive(page, msg) {
  if (msg.t === 'hello') {
    room.join(page.id, msg, (out) => {
      if (out.t === 'cmd') { const key = `${out.seat}:${out.n}`; forwarded.set(key, (forwarded.get(key) ?? 0) + 1); }
      if (out.t === 'host' && page.member.log().num < out.num) { counts.behind += 1; page.behindFor = out.term; }
      if (out.t === 'who') page.copies = out.copies;
      send(page.down, out);
    });
    return;
  }
  if (!room.has(page.id)) { send(page.down, { t: 'gone' }); return; }
  const before = room.log.at(-1);
  const host = room.host;
  room.receive(page.id, msg);
  if (msg.t === 'ready' && room.host === page.id && host !== page.id) {
    counts.changes += 1;
    if (page.behindFor === msg.term) counts.behindHosted += 1;
  }
  if (msg.t === 'yield' && room.host !== host) counts.yields += 1;
  const did = room.log.at(-1);
  if (msg.t === 'did' && did && did !== before) {
    counts.accepted += 1;
    if (did.term < lastTerm) fail('a line of an older term was accepted', `term ${did.term} after ${lastTerm}`);
    if (hostOfTerm.has(did.term) && hostOfTerm.get(did.term) !== page.id) fail('two hosts accepted in one term', `term ${did.term}`);
    lastTerm = Math.max(lastTerm, did.term);
    hostOfTerm.set(did.term, page.id);
    acceptedNums.set(did.num, (acceptedNums.get(did.num) ?? 0) + 1);
    // (A restarted room's list begins with players' copies, which carry no numbers.)
    if (before?.num !== undefined && !did.fresh && did.num !== before.num + 1) fail('the room\'s numbers skip', `${before.num} then ${did.num}`);
    // A request of a friend's is in the list at most as often as the room passed it on.
    if (did.n > 0) {
      const key = `${did.seat}:${did.n}`;
      if (!(forwarded.get(key) > 0)) fail('a request is in the list twice', `seat ${did.seat}, n ${did.n}`);
      else forwarded.set(key, forwarded.get(key) - 1);
    }
  }
}

function deliver(page) {
  if (time < page.cutUntil) return;
  while (page.device.page === page && page.up[0]?.at <= time) arrive(page, page.up.shift().msg);
  while (page.device.page === page && page.down[0]?.at <= time) {
    const { msg } = page.down.shift();
    page.heard = time;
    if (msg.t === 'gone') {
      if (!page.greeting) { counts.removed += 1; hello(page); }
      continue;
    }
    if (msg.t === 'welcome') page.greeting = false;
    if (msg.t === 'replaced') continue;
    // A request this window sent, answered by a line in the list.
    if (msg.t === 'did' && msg.n > 0 && msg.seat === page.member.seat() && page.waiting.delete(msg.n)) {
      counts.answered += 1;
      const found = acceptedNums.get(msg.num) ?? 0;
      if (found !== 1) fail('an answered request is not in the list once', `n ${msg.n} is there ${found} times`);
    }
    page.member.onMessage(msg);
  }
}

let lastBeat = 0;
function step() {
  time += 100;
  for (const page of live()) deliver(page);
  if (time - lastBeat >= 500) { lastBeat = time; room.beat(); }
  for (const page of live()) {
    page.member.beat();
    if (time - page.pinged >= 1000) { page.pinged = time; send(page.up, { t: 'here' }); }
  }
}
const run = (ms) => { for (let left = ms; left > 0; left -= 100) step(); };

// ---- What the players do

const LINES = ['closet', 'soil', 'seed', 'look', 'pour 250', 'pour 250', 'pour end', 'pour end', 'lamp 60.0', 'lamp end', 'cut',
  'trim 3 8', 'clear', 'stash', 'phone', 'read Lenny', 'accept', 'decline', 'count', 'door open', 'door close', 'size Gram',
  'tray Tray1', 'add handful', 'add pinch', 'take crumb', 'seal', 'name Fog', 'suggest', 'offer 20', 'hold', 'middle', 'theirs',
  'letgo scale', 'letgo door', 'sleep', 'wake'];

function command(page) {
  counts.commands += 1;
  const before = page.sent;
  page.screen.take(page.member.core.send(one(LINES)));
  if (page.sent > before) page.waiting.add(page.sent);
  return page.sent > before;
}

const hostPage = () => live().find((page) => page.member.hosting());

function startRun(page) {
  counts.runs += 1;
  page.screen.take(page.member.core.newGame({ seed: under(100000), tester: 'P1' }));
}

async function reload(page, midRequest) {
  counts.reloads += 1;
  if (midRequest && !page.member.hosting() && command(page)) counts.midRequest += 1;
  const { device } = page;
  close(page, chance(0.5));
  await open(device);
}

function restartRoom() {
  counts.restarts += 1;
  openRoom();
  // What was on the wire is lost with the old room; everybody knocks again.
  for (const page of live()) {
    page.up = [];
    page.down = [];
    page.waiting.clear();
    hello(page);
  }
}

async function tomorrow() {
  counts.days += 1;
  for (const page of live()) close(page);
  for (const device of devices) device.copy = null;
  const [first, ...others] = [...devices].sort(() => random() - 0.5);
  // Two of them have played on in between, each alone, so their copies went different ways.
  for (const device of [first, others[0]]) {
    openRoom();
    const alone = await open(device, true);
    run(500);
    alone.screen.game.resume();
    for (let i = 0; i < 600; i += 1) { alone.member.core.tick(100); step(); }
    close(alone);
    device.copy = null;
  }
  openRoom();
  const page = await open(first, true);
  run(500);
  page.screen.game.resume();
  for (const device of others) if (chance(0.6)) await open(device); else device.back = time + between(5000, 60000);
}

async function chaos() {
  const here = live();
  if (!here.length) return;
  const page = one(here);
  if (chance(0.25)) command(one(here));
  if (chance(0.12)) { // somebody asks to host
    const other = one(here.filter((p) => !p.member.hosting()));
    if (other) { counts.asked += 1; other.member.takeover(); }
  }
  // A follower is held back a little and asks for the hosting meanwhile.
  if (chance(0.01)) { page.cutUntil = time + between(200, 1500); counts.cuts += 1; }
  const host = hostPage();
  if (host && chance(0.008)) { host.cutUntil = time + between(2000, 9000); counts.cuts += 1; }
  if (chance(0.002)) { page.cutUntil = time + between(5000, 12000); counts.cuts += 1; }
  if (chance(0.006)) await reload(page, chance(0.7));
  if (chance(0.003) && host) { // the host's window is closed for a while
    close(host);
    host.device.back = time + between(500, 8000);
  }
  if (chance(0.0015)) {
    counts.allDropped += 1;
    const until = time + between(5500, 11000);
    for (const each of live()) each.cutUntil = until;
  }
  if (chance(0.0015)) restartRoom();
  // Now and then everybody goes home for the day: the lists are too old by tomorrow, and the
  // run goes on from a save, perhaps an old one.
  if (chance(0.0008)) await tomorrow();
  if (page.copies?.length && chance(0.02)) {
    counts.picks += 1;
    page.member.pick(one(page.copies).seat);
  }
  const playing = hostPage();
  if (playing && (playing.real.view().phase === 'title' || playing.real.view().phase === 'evicted' || chance(0.0015))) startRun(playing);
  // A pause doesn't last.
  if (chance(0.004)) page.screen.take(page.member.core.send('pause'));
  if (page.member.paused() && chance(0.1)) page.screen.take(page.member.core.send('unpause'));
  for (const device of devices) if (!device.page && time >= device.back) await open(device);
}

// ---- After things settle

const differing = (a, b) => [...new Set([...Object.keys(a), ...Object.keys(b)])].filter((part) => !isDeepStrictEqual(a[part], b[part]));
const show = (a, b) => differing(a, b).map((part) => `${part}: ${JSON.stringify(a[part])?.slice(0, 120)} / ${JSON.stringify(b[part])?.slice(0, 120)}`).slice(0, 4).join(' | ');

async function replayed() {
  const fresh = await loadCore();
  for (const entry of room.log) {
    for (const line of entry.lines) {
      if (typeof line === 'string') fresh.follow.line(line);
      else fresh.follow.restart(line.restart);
    }
  }
  return fresh.view();
}

async function settle() {
  for (const device of devices) if (!device.page) await open(device);
  for (const page of live()) page.cutUntil = 0;
  run(15000);
  // Everything has arrived, so every window has heard the same about the pause.
  const pauses = new Set(live().map((page) => page.member.paused()));
  if (pauses.size > 1) fail('windows disagree on the pause', live().map((page) => `${page.id} says ${page.member.paused()}`).join(', '));
  // A hand-over asked for earlier may be on its way just now: let it arrive.
  const handedOver = () => { for (let tries = 0; tries < 20 && hostPage()?.id !== room.host; tries += 1) run(500); };
  handedOver();
  let host = hostPage();
  if (host && ['title', 'evicted'].includes(host.real.view().phase)) { startRun(host); run(5000); }
  handedOver();
  host = hostPage();
  if (!host) { fail('no host after settling', `room's host "${room.host}"`); return; }
  // The clock stops, so that nothing is left on the way.
  host.screen.take(host.member.core.send('unpause'));
  run(1000);
  // (A host that hasn't heard the room for a moment takes no command, and in the middle of a
  // hand-over there is none: ask until one does.)
  for (let tries = 0; tries < 100 && !hostPage()?.member.paused(); tries += 1) {
    const now = hostPage();
    if (now) now.screen.take(now.member.core.send('pause'));
    step();
  }
  run(5000);
  handedOver();

  const hosts = live().filter((page) => page.member.hosting());
  if (hosts.length !== 1 || hosts[0].id !== room.host) {
    fail('not one host after settling', `${hosts.map((p) => p.id)} host, the room says "${room.host}"`);
    return;
  }
  const [leader] = hosts;
  const view = leader.real.view();
  const last = room.log.at(-1)?.num;
  const bad = new Set();
  for (const page of live()) {
    const own = page.member.log().num;
    if (own !== last) { fail('a window is not at the end of the list', `${page.id} at ${own} of ${last}`); bad.add(page); }
    if (page.member.paused() !== leader.member.paused()) fail('windows disagree on the pause', `${page.id} says ${page.member.paused()}, the host ${leader.member.paused()}`);
    if (!isDeepStrictEqual(page.real.view(), view)) {
      fail('a window\'s view differs from the host\'s', `${page.id} (theirs / host's) ${show(page.real.view(), view)}`);
      bad.add(page);
    }
  }
  const played = await replayed();
  if (!isDeepStrictEqual(played, view)) {
    fail('a fresh replay of the list differs from the host\'s view', `(replay / host) ${show(played, view)}`);
    bad.add(leader);
  }
  const told = view.room?.players;
  if (told && !isDeepStrictEqual([...told].sort(), room.players.map((p) => p.seat))) {
    fail('the rules and the room disagree on who is here', `rules ${told}, room ${room.players.map((p) => p.seat)}`);
  }
  hostPage().screen.take(hostPage().member.core.send('unpause'));
  run(500);
  // A game that has gone wrong stays wrong: begin again with new windows, to go on looking.
  if (bad.size) {
    for (const page of live()) close(page, false);
    for (const device of devices) device.copy = null;
    openRoom();
    await open(devices[0], true);
    run(500);
    for (const device of devices.slice(1)) await open(device);
    run(2000);
    startRun(devices[0].page);
  }
}

// ---- The run

const started = Date.now();
let checked = 0; // events already looked at
function mismatches() {
  const all = [...gone, ...live().flatMap((page) => page.member.events)];
  return all.filter((event) => event.what === 'mismatch').length;
}

openRoom();
await open(devices[0], true);
run(500);
for (const device of devices.slice(1)) await open(device);
run(2000);
startRun(devices[0].page);

const LIMIT_MS = 100000;
try {
  while (counts.changes < CHANGES && Date.now() - started < LIMIT_MS) {
    counts.stretches += 1;
    const length = between(150, 450);
    for (let i = 0; i < length; i += 1) { await chaos(); step(); }
    await settle();
    const now = mismatches();
    if (now > checked) { fail('mismatch in member.events', `${now - checked} this stretch`); checked = now; }
  }
} catch (error) {
  fail('something threw', String(error.stack).split('\n').slice(0, 6).join('\n'));
}

console.log('The host hand-over, on a bad network:');
console.log(`  seed ${SEED}, ${counts.stretches} stretches, ${Math.round(time / 1000)} s of game, ${Math.round((Date.now() - started) / 1000)} s to run`);
console.log(`  ${Object.entries(counts).map(([name, value]) => `${name} ${value}`).join(', ')}`);
if (counts.changes < CHANGES) fail('too few host changes', `${counts.changes} of ${CHANGES}`);
for (const name of ['yields', 'behind', 'restarts', 'allDropped', 'midRequest', 'answered', 'picks', 'aside']) {
  if (!counts[name]) fail('a case never happened', name);
}
for (const [kind, { count, first }] of wrong) console.log(`  ✗ ${kind} (${count}×)\n      ${first}`);
if (!wrong.size) console.log('  ✓ every window ends with the same game, and no two hosts ever counted');
process.exit(wrong.size ? 1 : 0);
