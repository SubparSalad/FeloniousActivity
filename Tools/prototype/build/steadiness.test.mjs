// How the room (web/friends/room.js, with steadiness.js) picks its host by how even each
// player's link is. Light players that only do what the room asks of a game, over a network
// that delays and cuts each one in its own way (late, never lost, in order), on a clock of
// its own with seeded dice, so a failure comes back the same.
//
// Usage: node steadiness.test.mjs <built web folder>

import { spawnSync } from 'node:child_process';
import { resolve } from 'node:path';
import { fileURLToPath, pathToFileURL } from 'node:url';

const folder = resolve(process.argv[2] || 'Saved/Prototype/web');
const { createRoom, ROOM_ROWS } = await import(pathToFileURL(`${folder}/friends/room.js`).href);

let failures = 0;
const check = (what, ok, detail = '') => {
  if (!ok) failures += 1;
  console.log(`  ${ok ? '✓' : '✗'} ${what}${ok || !detail ? '' : `: ${detail}`}`);
};

const SECOND = 1000;
const MINUTE = 60 * SECOND;
const BEAT = 500; // as worker.js beats

// ---- Seeded dice

function dice(seed) {
  let state = seed >>> 0;
  return () => {
    state = (state + 0x6d2b79f5) >>> 0;
    let x = state;
    x = Math.imul(x ^ (x >>> 15), x | 1);
    x ^= x + Math.imul(x ^ (x >>> 7), x | 61);
    return ((x ^ (x >>> 14)) >>> 0) / 4294967296;
  };
}

// ---- Links: how long one message takes each way, and when nothing gets through

const even = (ms) => () => ms;
function jittery(seed, low, high) {
  const random = dice(seed);
  // One message in a hundred is badly late.
  return () => (random() < 0.01 ? 300 + random() * 600 : low + random() * (high - low));
}
// Cuts from now to an hour and more: one about every `every` ms, `low` to `high` ms long.
function cutsEvery(seed, every, low, high) {
  const random = dice(seed);
  const cuts = [];
  for (let at = every * (0.5 + random()); at < 70 * MINUTE; at += every * (0.6 + 0.8 * random())) {
    cuts.push([at, at + low + random() * (high - low)]);
  }
  return cuts;
}

// ---- The world: one room, its players and the wires between

function world({ times, opened = true } = {}) {
  const w = { time: 0, pages: [], asks: [], moves: [], alive: null };
  const room = createRoom({ anyone: true, now: () => w.time });
  w.room = room;
  let count = 0;
  let nextBeat = BEAT;
  let was = '';

  // Who hosts, each time it becomes somebody else.
  function watch() {
    const page = room.host && w.pages.find((p) => p.id === room.host);
    if (page && page.name !== was) {
      was = page.name;
      w.moves.push({ at: w.time, name: page.name });
    }
  }

  function carry(page, queue, msg) {
    let at = Math.max(queue.at(-1)?.at ?? 0, w.time + page.delay());
    for (const [from, to] of page.cuts) if (at >= from && at < to) at = to;
    queue.push({ at, msg: structuredClone(msg) });
  }

  // `link`: { delay(), cuts, status, times, yields, key }
  w.join = (name, { delay = even(20), cuts = [], status = {}, hello = times, key = name, yields = true } = {}) => {
    const page = {
      name, key, delay, cuts: [...cuts], yields, id: `${name}#${(count += 1)}`, up: [], down: [],
      seat: 0, term: 0, hosting: false, open: true,
      status: { hidden: false, phone: false, willing: true, keep: false, ...status },
    };
    page.say = (msg) => carry(page, page.up, msg);
    page.hello = () => page.say({ t: 'hello', name, key, status: page.status, ...(hello ? { times: hello } : {}) });
    page.set = (part) => { Object.assign(page.status, part); page.say({ t: 'status', ...page.status }); };
    page.cut = (ms) => page.cuts.push([w.time, w.time + ms]);
    page.takeover = () => page.say({ t: 'takeover' });
    page.close = () => { page.say({ t: 'bye' }); page.open = false; };
    w.pages.push(page);
    page.hello();
    return page;
  };

  const toPage = (page) => (msg) => {
    if (msg.t === 'ask' && msg.to) w.asks.push({ at: w.time, of: page.name, to: w.pages.find((p) => p.id === msg.to)?.name });
    if (msg.t === 'alive' && msg.links) w.alive = msg.links;
    carry(page, page.down, msg);
  };

  function arrive(page, msg) {
    if (msg.t === 'hello') room.join(page.id, msg, toPage(page));
    else if (msg.t === 'bye') room.leave(page.id, true);
    else if (!room.has(page.id)) toPage(page)({ t: 'unknown' });
    else room.receive(page.id, msg);
    watch();
  }

  // What member.js answers, without a game.
  function hear(page, msg) {
    const stop = () => {
      page.hosting = false;
      if (page.status.keep) page.set({ keep: false });
    };
    if (msg.t === 'welcome') {
      page.seat = msg.seat;
      page.term = msg.term;
      if (msg.host === msg.seat) {
        page.hosting = true;
        if (opened && !room.log.length) page.say({ t: 'did', term: msg.term, fresh: true, run: 'run', lines: [], seat: page.seat, n: 0 });
      } else if (page.hosting) stop();
    } else if (msg.t === 'alive') page.say({ t: 'here', ping: msg.ping });
    else if (msg.t === 'unknown') page.hello();
    else if (msg.t === 'who' || msg.t === 'hosting') {
      const seat = msg.t === 'who' ? msg.host : msg.seat;
      if (page.hosting && msg.term > page.term && seat !== page.seat) stop();
      page.term = Math.max(page.term, msg.term);
    } else if (msg.t === 'host') {
      page.term = msg.term;
      page.hosting = true;
      page.say({ t: 'ready', term: msg.term });
    } else if (msg.t === 'ask') {
      if (page.hosting && msg.term === page.term && page.yields) {
        page.say({ t: 'yield', term: page.term, to: msg.to });
        stop();
      }
    }
  }

  w.run = (ms) => {
    const end = w.time + ms;
    for (;;) {
      let next = nextBeat;
      for (const p of w.pages) {
        if (p.up.length && p.up[0].at < next) next = p.up[0].at;
        if (p.open && p.down.length && p.down[0].at < next) next = p.down[0].at;
      }
      if (next > end) break;
      w.time = next;
      for (const p of w.pages) {
        while (p.up[0]?.at <= w.time) arrive(p, p.up.shift().msg);
        while (p.open && p.down[0]?.at <= w.time) hear(p, p.down.shift().msg);
      }
      if (w.time >= nextBeat) {
        nextBeat += BEAT;
        room.beat();
        watch();
      }
    }
    w.time = end;
  };

  // The room's own computer sleeps, and everything on its way waits with it.
  w.nap = (ms) => {
    w.time += ms;
    nextBeat += ms;
    for (const p of w.pages) for (const queue of [p.up, p.down]) for (const one of queue) one.at += ms;
  };
  w.host = () => w.pages.find((p) => p.id === room.host)?.name ?? '';
  // What the players are shown about a player's link.
  w.link = (page) => w.alive?.find((l) => l.seat === page.seat) ?? {};
  // The players arrive one after another, so they sit in this order.
  w.seat = (name, link) => { const page = w.join(name, link); w.run(SECOND); return page; };
  return w;
}

const hosts = (w) => w.moves.map((m) => `${m.name}@${Math.round(m.at / SECOND)}s`).join(' ') || 'none';
const asked = (w) => w.asks.slice(0, 6).map((a) => `${a.of}→${a.to}@${Math.round(a.at / SECOND)}s`).join(' ') + (w.asks.length > 6 ? ` … ${w.asks.length} in all` : '') || 'never asked';

// ---- Bad numbers, in a process of its own: a loop that never ends must not end the test

const BAD = [
  ['a negative PingWindow', { PingWindow: -1 }],
  ['numbers that aren\'t', { PingEveryMs: NaN, PingWindow: Infinity, GapMs: 'x', PingsToJudge: null, SteadierForSeconds: '5', GoneMs: {}, HostSilentMs: -Infinity }],
  ['zeros', Object.fromEntries(['PingEveryMs', 'PingWindow', 'GapMs', 'PingsToJudge', 'SteadierForSeconds', 'ClearlyFewerGaps', 'ClearlySlowerMs'].map((row) => [row, 0]))],
  ['negative numbers', { PingEveryMs: -1, GapMs: -1, PingsToJudge: -1, SteadierForSeconds: -1, ClearlyFewerGaps: -1, ClearlySlowerMs: -1 }],
  ['a times that is no list', 7],
];

if (process.argv[3] === '--bad') {
  const which = Number(process.argv[4]);
  const w = world();
  w.seat('A', { hello: BAD[which][1] });
  w.seat('B', { hello: null });
  w.run(2 * MINUTE);
  const before = w.alive;
  w.run(5 * SECOND);
  const goes = Boolean(w.host()) && w.alive !== before && w.room.players.length === 2;
  // Numbers that aren't numbers are left out, so the links are still measured as ever.
  const measured = which !== 1 || w.alive.every((l) => l.known && l.gaps === 0 && l.ms === 40);
  if (!goes || !measured) console.log(`host "${w.host()}", ${JSON.stringify(w.alive)}`);
  process.exit(goes && measured ? 0 : 1);
}

const started = Date.now();

// ---- Picking and moving

console.log('The steadiest hosts:');
{
  const w = world();
  const a = w.seat('A');
  w.seat('B', { delay: even(200) });
  w.seat('C');
  w.run(75 * SECOND);
  a.cut(60 * MINUTE);
  w.run(15 * SECOND);
  check('the steadier of two takes over from a host that drops, whatever the seats', w.host() === 'C', `${hosts(w)}`);
}
{
  const w = world();
  w.seat('A', { delay: even(200) });
  w.seat('B', { delay: even(200) });
  w.seat('C', { delay: even(200) });
  w.seat('D');
  w.run(115 * SECOND);
  check('no move while everybody is connected before SteadierForSeconds', w.host() === 'A' && !w.asks.length, asked(w));
  w.run(20 * SECOND);
  check('then to the clearly steadier one, in the last seat', w.host() === 'D' && w.asks.length === 1 && w.asks[0].at >= 119 * SECOND && w.asks[0].at <= 130 * SECOND, `${asked(w)}; ${hosts(w)}`);
  w.run(10 * MINUTE);
  check('and it stays there', w.host() === 'D' && w.moves.length === 2 && w.asks.length === 1, `${hosts(w)}; ${asked(w)}`);
}
{
  const w = world();
  w.seat('A', { delay: even(26) });
  w.seat('B', { delay: even(20) });
  w.run(10 * MINUTE);
  check('a few ms of difference never moves the host', w.moves.length === 1 && !w.asks.length, `${hosts(w)}; ${asked(w)}`);
}
{
  const w = world();
  const handovers = (seed) => cutsEvery(seed, 15 * SECOND, 100, 200); // Starlink's short ones
  w.seat('A', { delay: jittery(11, 20, 90), cuts: handovers(12) });
  w.seat('B', { delay: jittery(13, 20, 90), cuts: handovers(14) });
  w.run(60 * MINUTE);
  check('an hour of ordinary jitter moves nothing', w.moves.length === 1 && !w.asks.length, `${hosts(w)}; ${asked(w)}`);
}
{
  const w = world();
  ['A', 'B', 'C', 'D'].forEach((name, i) => w.seat(name, { delay: jittery(20 + i, 25, 100) }));
  w.run(30 * MINUTE);
  const names = w.moves.map((m) => m.name);
  check('nor among four players with links alike', new Set(names).size === names.length, `${hosts(w)}; ${asked(w)}`);
}
{
  const w = world();
  w.seat('Dish', { delay: jittery(31, 25, 60), cuts: cutsEvery(32, 2 * MINUTE, SECOND, 3 * SECOND) });
  w.seat('Cable', { delay: jittery(33, 15, 25) });
  w.run(60 * MINUTE);
  check('a link with a 1 to 3 s gap every few minutes loses the hosting to a steady one, once',
    w.moves.map((m) => m.name).join() === 'Dish,Cable' && w.host() === 'Cable' && w.asks.length === 1, `${hosts(w)}; ${asked(w)}`);
}

{
  // The same against a link with no gaps but one message in a hundred 0.3 to 0.9 s late,
  // and dice that bring a long quiet spell to the gappy one.
  const w = world();
  w.seat('Dish', { delay: jittery(60, 25, 60), cuts: cutsEvery(61, 2 * MINUTE, SECOND, 3 * SECOND) });
  w.seat('Cable', { delay: jittery(62, 15, 25) });
  w.run(60 * MINUTE);
  check('and doesn\'t get it back when the steady one is only now and then late',
    w.moves.map((m) => m.name).join() === 'Dish,Cable', `${hosts(w)}; ${asked(w)}`);
}
{
  // Two dishes: each is now and then the better one, but they don't take turns.
  const w = world();
  w.seat('Dish', { delay: jittery(71, 25, 60), cuts: cutsEvery(72, 2 * MINUTE, SECOND, 3 * SECOND) });
  w.seat('Other', { delay: jittery(73, 25, 60), cuts: cutsEvery(74, 2 * MINUTE, SECOND, 3 * SECOND) });
  w.run(60 * MINUTE);
  const soonest = Math.min(...w.moves.slice(2).map((m, i) => m.at - w.moves[i + 1].at));
  check('two links as bad as each other move the hosting at most every MoveAgainMinutes', soonest >= 15 * MINUTE, hosts(w));
}
{
  const w = world({ opened: false });
  const a = w.seat('A');
  w.seat('B');
  a.set({ hidden: true });
  w.run(5 * MINUTE);
  check('nothing moves before a run is open', w.host() === 'A' && !w.asks.length, `${hosts(w)}; ${asked(w)}`);
}

// ---- Who would rather not, or can't well

console.log('Phones, hidden tabs and the unwilling:');
const UNFIT = [['a phone', { phone: true }], ['a hidden tab', { hidden: true }], ['somebody unwilling', { willing: false }]];
for (const [what, status] of UNFIT) {
  const w = world();
  const a = w.seat('A');
  w.seat('Unfit', { status });
  const c = w.seat('C', { delay: even(200), cuts: cutsEvery(41, 40 * SECOND, 3 * SECOND, 3500) });
  w.run(2 * MINUTE);
  a.cut(60 * MINUTE);
  w.run(15 * SECOND);
  const other = w.host();
  c.cut(60 * MINUTE);
  w.run(15 * SECOND);
  check(`${what} hosts only when nobody else can`, other === 'C' && w.host() === 'Unfit', `${hosts(w)}`);
}
for (const [what, part] of [['a phone', { phone: true }], ['a hidden tab', { hidden: true }]]) {
  const w = world();
  const a = w.seat('A');
  w.seat('B');
  w.run(MINUTE);
  a.set(part);
  w.run(55 * SECOND);
  const early = w.host();
  w.run(10 * SECOND);
  check(`a host that becomes ${what} hands over after SteadierForSeconds`, early === 'A' && w.host() === 'B', `${hosts(w)}; ${asked(w)}`);
}
{
  const w = world();
  const a = w.seat('A');
  w.seat('B', { delay: even(60) });
  w.run(MINUTE);
  const at = w.time;
  a.set({ willing: false });
  w.run(2 * SECOND);
  check('an unwilling host is asked at once', w.asks.length === 1 && w.asks[0].at - at <= SECOND && w.host() === 'B', `${asked(w)}; ${hosts(w)}`);
}
{
  const w = world();
  const a = w.seat('A');
  w.seat('No', { status: { willing: false } });
  w.seat('Phone', { status: { phone: true } });
  w.run(MINUTE);
  a.cut(60 * MINUTE);
  w.run(15 * SECOND);
  check('a phone that is willing hosts before somebody unwilling', w.host() === 'Phone', `${hosts(w)}`);
}
{
  const w = world();
  const a = w.seat('A');
  w.seat('Phone', { status: { phone: true } });
  w.run(MINUTE);
  a.set({ willing: false });
  w.run(2 * MINUTE);
  check('an unwilling host hands over to a phone that is willing', w.host() === 'Phone', `${hosts(w)}; ${asked(w)}`);
}

// ---- Keep me as host

console.log('Keep me as host:');
{
  const w = world();
  const a = w.seat('A', { delay: even(200) });
  const b = w.seat('B');
  a.set({ keep: true });
  w.run(5 * MINUTE);
  check('holds against a clearly steadier player', w.host() === 'A' && !w.asks.length, asked(w));
  b.takeover();
  w.run(5 * SECOND);
  check('holds against "take over"', w.host() === 'A' && !w.asks.length, asked(w));
  a.cut(20 * SECOND);
  w.run(10 * SECOND);
  check('ends when they drop', w.host() === 'B', hosts(w));
  w.run(2 * MINUTE);
  check('and they come back as anybody else', w.host() === 'B' && w.room.players.length === 2 && w.link(a).keep === false, `${hosts(w)}; ${JSON.stringify(w.link(a))}`);
}
{
  const w = world();
  w.seat('A');
  const b = w.seat('B');
  b.takeover();
  w.run(5 * SECOND);
  check('without it, "take over" asks the host', w.host() === 'B' && w.asks.length === 1, `${asked(w)}; ${hosts(w)}`);
}

// ---- The records

console.log('What is remembered of a link:');
{
  const w = world();
  const a = w.seat('A');
  w.seat('Gone');
  const b = w.seat('B', { delay: even(30) });
  w.run(MINUTE);
  w.pages.find((p) => p.name === 'Gone').close();
  w.run(SECOND);
  const fresh = w.seat('New', { delay: even(2) });
  check('(the newcomer sits before the measured one)', fresh.seat === 2 && b.seat === 3, `seats ${fresh.seat} and ${b.seat}`);
  a.close();
  w.run(5 * SECOND);
  check('a newcomer not yet measured doesn\'t beat a measured good link', w.host() === 'B', hosts(w));
}
{
  const w = world();
  w.seat('A');
  const b = w.seat('B');
  w.run(MINUTE);
  b.cut(4500);
  w.run(10 * SECOND);
  check('late answers in a row are one gap', w.link(b).gaps === 1, JSON.stringify(w.link(b)));
  b.cut(30 * SECOND);
  w.run(40 * SECOND);
  check('a long dropout is one more', w.room.players.length === 2 && w.link(b).gaps === 2 && w.link(b).known, JSON.stringify(w.link(b)));
  b.close();
  w.run(SECOND);
  const again = w.seat('B again', { key: 'B' });
  check('a reload keeps the record', again.seat === b.seat && w.link(again).gaps === 2 && w.link(again).known, `seat ${again.seat}: ${JSON.stringify(w.link(again))}`);
  again.close();
  w.run(SECOND);
  const other = w.seat('Someone else');
  check('another player in the same seat starts afresh', other.seat === b.seat && w.link(other).gaps === 0 && !w.link(other).known, JSON.stringify(w.link(other)));
}

// ---- Bad messages
{
  const w = world();
  w.seat('A');
  const b = w.seat('B');
  w.run(MINUTE);
  w.nap(MINUTE);
  w.run(10 * SECOND);
  check("the room's own sleep is nobody's gap, and everybody is still there", w.host() === 'A' && w.room.players.length === 2 && w.link(b).gaps === 0, `${hosts(w)}; ${w.room.players.length} here; ${JSON.stringify(w.link(b))}`);
}
{
  // Too slow to answer in time that they are ready.
  const w = world();
  const a = w.seat('A');
  w.seat('B', { delay: even(1700) });
  w.run(20 * SECOND);
  a.set({ willing: false });
  w.run(MINUTE);
  check("a host who would rather not isn't asked over and over when nobody can", w.asks.length >= 1 && w.asks.length <= 2, asked(w));
}

console.log('Bad numbers and messages:');
const self = fileURLToPath(import.meta.url);
BAD.forEach(([what], which) => {
  const child = spawnSync(process.execPath, [self, folder, '--bad', String(which)], { timeout: 1500, encoding: 'utf8' });
  check(`lives through ${what} in hello.times`, child.status === 0, child.error?.code === 'ETIMEDOUT' ? 'the room never comes back from a beat or a message' : `${child.stdout}${child.stderr}`.trim().slice(0, 300));
});
{
  const w = world();
  const a = w.seat('A');
  const b = w.seat('B', { status: { hidden: 'yes', phone: 1, willing: 'no', keep: 'yes' } });
  let error = '';
  try {
    w.run(30 * SECOND);
    for (const msg of [{ t: 'status' }, { t: 'status', hidden: {}, willing: null, keep: 'x', phone: [] }, { t: 'here' }, { t: 'here', ping: 'x' }, { t: 'here', ping: -1 }, { t: 'yield', term: 'x', to: {} }]) {
      a.say(msg);
      b.say(msg);
    }
    w.run(30 * SECOND);
  } catch (thrown) {
    error = String(thrown.stack).split('\n').slice(0, 3).join(' ');
  }
  const link = w.link(b);
  check('a bad status or answer changes nothing', !error && w.host() === 'A' && link.why === '' && link.keep === false && link.gaps === 0 && !w.asks.length, error || JSON.stringify(link));
}
{
  const w = world();
  w.seat('A', { delay: even(26) });
  const tight = { GapMs: 10, PingsToJudge: 1, SteadierForSeconds: 1, ClearlyFewerGaps: 0, ClearlySlowerMs: 0, PingEveryMs: 500 };
  const b = w.seat('B', { hello: tight });
  w.run(2 * MINUTE);
  check('a second player can\'t change the times', w.link(b).gaps === 0 && !w.asks.length && w.host() === 'A', `${JSON.stringify(w.link(b))}; ${asked(w)}`);
  const own = world();
  own.seat('A', { delay: even(200), hello: { SteadierForSeconds: 5, PingsToJudge: 5 } });
  own.seat('B');
  own.run(20 * SECOND);
  check('(the first player\'s do count)', own.host() === 'B' && ROOM_ROWS.includes('SteadierForSeconds'), asked(own));
}

console.log(`${failures ? `${failures} failed` : 'all passed'} in ${((Date.now() - started) / 1000).toFixed(1)} s`);
process.exit(failures ? 1 : 0);
