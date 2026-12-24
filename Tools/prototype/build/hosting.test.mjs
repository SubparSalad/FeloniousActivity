// Moving the hosting between real games (web/friends/member.js with the built core) through a
// real room, on a clock of its own: what a player ticks holds, and the device that had the
// hosting goes on keeping the run's save.
//
// Usage: node hosting.test.mjs <built web folder>

import { resolve } from 'node:path';
import { pathToFileURL } from 'node:url';

const folder = resolve(process.argv[2] || 'Saved/Prototype/web');
const web = (name) => import(pathToFileURL(`${folder}/${name}`));

const SECOND = 1000;
const STEP = 20;
let failures = 0;
const check = (what, ok, detail = '') => {
  if (!ok) failures += 1;
  console.log(`  ${ok ? '✓' : '✗'} ${what}${ok || !detail ? '' : `: ${detail}`}`);
};

// The game writes its save every so often by the clock on the wall, so that is this one too.
let wall = 0;
performance.now = () => wall;

// ---- Devices: each has a storage of its own

let device = null;
Object.defineProperty(globalThis, 'localStorage', { configurable: true, get: () => device });
function openStorage() {
  const map = new Map();
  return {
    getItem: (key) => (map.has(key) ? map.get(key) : null),
    setItem: (key, value) => { map.set(key, String(value)); },
    removeItem: (key) => { map.delete(key); },
    clear: () => map.clear(),
    key: (i) => [...map.keys()][i] ?? null,
    get length() { return map.size; },
  };
}

const { loadCore } = await web('core.js');
const { createMember } = await web('friends/member.js');
const { createRoom } = await web('friends/room.js');

// The save on a device, opened as Continue opens it tomorrow.
async function tomorrow(storage) {
  device = storage;
  const core = await loadCore();
  return core.hasSave() && core.resume().ok ? core.view().clock : null;
}
const minutes = (clock) => (clock ? clock.day * 1440 + clock.minute : -1);

// ---- The world

function world() {
  const w = { time: 0, pages: [], links: [] };
  const room = createRoom({ anyone: true, now: () => w.time });
  w.room = room;

  // `busy`: somebody is at this player's door, so it isn't a calm moment.
  w.join = async (name, { hosting = false, status = {}, delay = 20, storage = openStorage() } = {}) => {
    device = storage;
    const real = await loadCore();
    const page = { name, id: `${name}#${w.pages.length}`, up: [], down: [], aside: [], copies: [], open: true, busy: false, heard: 0, real, storage };
    const core = Object.defineProperties({}, Object.getOwnPropertyDescriptors(real));
    core.view = () => (page.busy ? { ...real.view(), door: { open: true } } : real.view());
    const screens = {
      view: { phase: 'title' },
      take(reply) { screens.view = reply.view; },
      game: { resume() { const reply = page.member.core.resume(); if (reply.ok) screens.take(reply); }, refuse() {}, close() {} },
    };
    page.member = createMember(core, () => screens, {
      hosting,
      clock: { now: () => w.time, every() {} },
      keep: { read: () => null, write() {}, aside() {}, erase() {}, saved: () => JSON.parse(storage.getItem('test.saved')), save: (copy) => { storage.setItem('test.saved', JSON.stringify(copy)); }, setAside: (copy, save) => { if (!page.full) page.aside.push({ copy, save }); return !page.full; } },
    });
    page.member.say(status);
    const put = (queue, msg) => queue.push({ at: w.time + delay, msg: structuredClone(msg) });
    page.say = (msg) => put(page.up, msg);
    page.hear = (msg) => {
      if (msg.links) w.links = msg.links;
      if (msg.t === 'who') page.copies = msg.copies;
      put(page.down, msg);
    };
    page.hello = () => page.say({ t: 'hello', name, key: name, seat: page.member.seat(), holds: page.member.holds(), copy: page.member.copy(), status: page.member.status() });
    page.close = () => { page.say({ t: 'bye' }); page.open = false; };
    page.member.connect({ send: page.say, quiet: () => w.time - page.heard });
    page.hello();
    w.pages.push(page);
    return page;
  };

  function step() {
    w.time += STEP;
    wall += STEP;
    for (const p of w.pages) {
      while (p.up[0]?.at <= w.time) {
        const { msg } = p.up.shift();
        if (msg.t === 'hello') room.join(p.id, msg, p.hear);
        else if (msg.t === 'bye') room.leave(p.id);
        else room.receive(p.id, msg);
      }
    }
    for (const p of w.pages) {
      if (!p.open) continue;
      device = p.storage;
      while (p.down[0]?.at <= w.time) { p.heard = w.time; p.member.onMessage(p.down.shift().msg); }
      if (w.time % 100 === 0) {
        p.member.core.tick(100); // the screens' clock, for somebody alone
        p.member.beat();
      }
    }
    if (w.time % 500 === 0) room.beat();
  }
  w.run = (ms) => { for (let left = ms; left > 0; left -= STEP) step(); };
  w.host = () => w.pages.find((p) => p.id === room.host)?.name ?? 'nobody';
  w.why = (page) => w.links.find((link) => link.seat === page.member.seat())?.why;
  return w;
}

// A opens a run in a room, and the others come in.
async function playing(first = {}, ...others) {
  const w = world();
  const pages = [await w.join('A', { hosting: true, ...first })];
  w.run(SECOND);
  if (!pages[0].member.core.newGame({ seed: 5, tester: 'P1' }).ok) throw new Error('no new game');
  for (const [name, options] of others) pages.push(await w.join(name, options));
  w.run(5 * SECOND);
  return [w, ...pages];
}

console.log('What a player ticks:');
{
  const [w, a, b] = await playing({}, ['B'], ['C', { status: { phone: true } }]);
  a.busy = true;
  b.member.takeover();
  w.run(SECOND);
  b.close();
  w.run(SECOND);
  a.busy = false;
  w.run(5 * SECOND);
  check('somebody asked for who leaves first: the host stays the host', w.host() === 'A', w.host());
}
{
  const [w, a] = await playing({}, ['B']);
  a.busy = true;
  a.member.say({ willing: false });
  w.run(2 * SECOND);
  a.member.say({ willing: true });
  w.run(2 * SECOND);
  a.busy = false;
  w.run(5 * SECOND);
  check('"I can host" unticked and ticked again: the host stays the host', w.host() === 'A', w.host());
}
{
  const [w, a, b] = await playing({ delay: 100 }, ['B', { delay: 100 }]);
  b.member.takeover();
  w.run(140); // the room has asked, and the question is on its way
  a.member.say({ keep: true, willing: true });
  w.run(5 * SECOND);
  check('"Keep me as host" ticked while being asked: the host stays the host', w.host() === 'A', w.host());
}
{
  const [w, , b] = await playing({}, ['B', { delay: 100 }]);
  b.member.core.forget();
  b.member.say({ willing: false });
  w.run(3 * SECOND);
  check('a tick after deleting everything still reaches the room', w.why(b) === 'unwilling', w.why(b));
  const c = await w.join('C', { delay: 100 });
  w.run(60);
  c.member.say({ hidden: true });
  w.run(3 * SECOND);
  check('and so does what changed on the way in', w.why(c) === 'hidden', w.why(c));
}

for (const told of ['knocking', 'full', 'oldbuild']) {
  const [w, a] = await playing({});
  a.member.onMessage({ t: told });
  const kept = () => JSON.stringify([...Array(a.storage.length).keys()].map((i) => [a.storage.key(i), a.storage.getItem(a.storage.key(i))]));
  const [minute, saved] = [minutes(a.real.view().clock), kept()];
  a.member.core.newGame({ seed: 6 });
  a.member.core.tick(60 * SECOND);
  w.run(60 * SECOND);
  a.member.keep();
  check(`a host told "${told}" stops: its clock and its save stand still`, !a.member.hosting() && minutes(a.real.view().clock) === minute && kept() === saved);
}

console.log('The save, when the hosting moves:');
{
  const [w, a, b] = await playing({}, ['B']);
  const before = minutes(a.real.view().clock);
  b.member.takeover();
  w.run(10 * 60 * SECOND);
  const now = minutes(a.real.view().clock);
  a.member.keep();
  const [mine, theirs] = [minutes(await tomorrow(a.storage)), minutes(await tomorrow(b.storage))];
  check('the hosting moved and the game went on', w.host() === 'B' && now > before + 60, `${w.host()}, ${before} to ${now}`);
  check('whoever opened the run still has it, up to date', mine > before + 60 && now - mine <= 60, `minute ${mine} of ${now}`);
  check('and so does the new host', theirs > before + 60 && now - theirs <= 60, `minute ${theirs} of ${now}`);
}
{
  // Another run's save, from before.
  const storage = openStorage();
  device = storage;
  (await loadCore()).newGame({ seed: 9, tester: 'P1' });
  const had = storage.getItem([...Array(storage.length).keys()].map((i) => storage.key(i)).find((key) => /save$/.test(key)));
  const [w, , b] = await playing({}, ['B', { storage }]);
  w.run(2 * 60 * SECOND);
  b.member.keep();
  const has = storage.getItem([...Array(storage.length).keys()].map((i) => storage.key(i)).find((key) => /save$/.test(key)));
  check("a friend's run never lands on the save of another run", Boolean(had) && has === had);
}

console.log('Copies of a run that went different ways:');
const saveIn = (storage) => storage.getItem([...Array(storage.length).keys()].map((i) => storage.key(i)).find((key) => /save$/.test(key)));
// One evening: who comes, in this order, plays on, and goes home. The first opens the run.
async function evening(open, ms, ...names) {
  const w = world();
  const pages = [];
  for (const [name, storage] of names) {
    pages.push(await w.join(name, { hosting: !pages.length, storage }));
    w.run(2 * SECOND);
  }
  if (open) {
    device = pages[0].storage;
    if (!pages[0].member.core[open]({ seed: 5, tester: 'P1' }).ok) throw new Error(`no ${open}`);
  }
  w.run(ms);
  w.leave = () => {
    for (const p of pages) {
      device = p.storage;
      p.member.keep();
      p.close();
    }
  };
  return [w, ...pages];
}
const MINUTE = 60 * SECOND;
const rows = (page) => page.copies.map(({ seat, name, live }) => (live ? 'now' : `${name}${seat}`)).join();
// Two devices with the first evening in common, and then one each on their own.
async function twoWays() {
  const [a, b] = [['A', openStorage()], ['B', openStorage()]];
  (await evening('newGame', 4 * MINUTE, a, b))[0].leave();
  const [again, first] = await evening('', SECOND, a, b);
  check('after an evening together there is nothing to choose', first.copies.length === 0, JSON.stringify(first.copies));
  again.leave();
  (await evening('resume', 5 * MINUTE, b))[0].leave();
  return [a, b];
}
{
  const [a, b] = [['A', openStorage()], ['B', openStorage()]];
  (await evening('newGame', 2 * MINUTE, a, b))[0].leave();
  (await evening('resume', 5 * SECOND, b))[0].leave();
  const [, first] = await evening('resume', MINUTE, a, b);
  check('a copy that was opened and hardly played is no other way', first.copies.length === 0, rows(first));
}
{
  const [a, b] = await twoWays();
  const [w, first] = await evening('resume', 4 * MINUTE, a);
  const second = await w.join('B', { storage: b[1] });
  const theirs = saveIn(b[1]);
  w.run(30 * SECOND);
  check('the one being played and the other are both shown', rows(first) === 'now,B2' && rows(second) === 'now,B2', `${rows(first)} / ${rows(second)}`);
  check("nothing of the other copy is touched before anybody picks", saveIn(b[1]) === theirs && !second.aside.length);
  const [day, was] = [second.copies[1].day, minutes(second.real.view().clock)];
  const copy = second.member.copy();
  first.member.say({ keep: true });
  first.member.pick(2);
  w.run(5 * SECOND);
  check("picking it: its player hosts, and both play it", w.host() === 'B' && minutes(first.real.view().clock) > was && Math.abs(first.real.view().clock.minute - copy.minute) <= 60
    && Math.abs(first.real.view().clock.minute - second.real.view().clock.minute) <= 1, `${w.host()}, day ${day}: ${was}, ${copy.minute}, ${first.real.view().clock.minute}, ${second.real.view().clock.minute}`);
  w.run(10 * SECOND);
  check('the copy not picked is set aside on its own device, whose save goes on with the other', first.aside.length === 1 && Boolean(first.aside[0].save) && !second.aside.length
    && first.member.copy().leg === second.member.copy().leg, `${first.aside.length} ${second.aside.length}`);
  check('and nobody is asked again', !first.copies.length && !second.copies.length);
  w.leave();
  const [, one] = await evening('', SECOND, a, b);
  check('the next evening either', one.copies.length === 0, rows(one));
}
{
  const [a, b] = await twoWays();
  const [w, first] = await evening('resume', 4 * MINUTE, a);
  const second = await w.join('B', { storage: b[1] });
  w.run(5 * SECOND);
  const was = first.real.view().clock.minute;
  second.member.pick(1);
  w.run(20 * SECOND);
  check('keeping the one being played: it goes on, and the other is set aside', w.host() === 'A' && first.real.view().clock.minute >= was && !first.copies.length
    && second.aside.length === 1 && !first.aside.length && second.member.copy().leg === first.member.copy().leg, `${w.host()} ${second.aside.length} ${rows(first)}`);
}
for (const [seat, winner] of [[1, 'A'], [2, 'B']]) {
  const [a, b] = await twoWays();
  (await evening('resume', 4 * MINUTE, a))[0].leave();
  const [w, first, second] = await evening('', SECOND, a, b);
  check('at the title both copies are shown', rows(first) === 'A1,B2', rows(first));
  const copy = [first, second][seat - 1].member.copy();
  second.member.pick(seat);
  w.run(20 * SECOND);
  const now = [first, second].map((p) => p.real.view().clock?.minute);
  check(`picking ${winner}'s opens it for both`, w.host() === winner && Math.abs(now[0] - now[1]) <= 1 && now[0] >= copy.minute - 60 && now[0] <= copy.minute + 90, `${w.host()} ${now} ${copy.minute}`);
  check('and the other is set aside', [first, second].map((p) => p.aside.length).join() === (seat === 1 ? '0,1' : '1,0'), [first, second].map((p) => p.aside.length).join());
}

{
  // The link of a host playing alone drops: both the host and a friend in the room go on.
  const [a, b] = [['A', openStorage()], ['B', openStorage()]];
  const [w, first, early] = await evening('newGame', MINUTE, a, b);
  device = early.storage;
  early.member.keep();
  early.close();
  w.run(10 * SECOND);
  for (const way of [first.up, first.down]) way.push = () => 0;
  const second = await w.join('B', { storage: b[1] });
  w.run(4 * MINUTE);
  const alone = saveIn(a[1]);
  for (const way of [first.up, first.down]) delete way.push;
  device = first.storage;
  first.hello();
  w.run(3 * MINUTE);
  check('a host who played on while cut off: both ways are shown, and theirs is kept', rows(second) === 'now,A1' && saveIn(a[1]) === alone && !first.aside.length, `${rows(second)} ${first.aside.length}`);
}
{
  const [a, b] = await twoWays();
  const [w, , second] = await evening('resume', MINUTE, a, b);
  const theirs = saveIn(b[1]);
  second.full = true;
  second.member.pick(1);
  w.run(20 * SECOND);
  check("with no room to set a save aside, it stays where it is", saveIn(b[1]) === theirs && !second.aside.length);
  w.pages[0].close();
  w.run(20 * SECOND);
  check('also when that player has to host', w.host() === 'B' && saveIn(b[1]) === theirs, w.host());
}
{
  const [a, b] = await twoWays();
  const [w, first, second, third] = await evening('resume', MINUTE, a, b, ['C', openStorage()]);
  const theirs = saveIn(b[1]);
  second.member.takeover();
  w.run(5 * SECOND);
  first.close();
  w.run(10 * SECOND);
  check('somebody whose copy can still be picked hosts last of all', w.host() === 'C' && rows(third) === 'now,B2' && saveIn(b[1]) === theirs, `${w.host()} ${rows(third)}`);
}
{
  const [a, b] = await twoWays();
  (await evening('resume', 4 * MINUTE, a))[0].leave();
  const c = ['C', openStorage()];
  (await evening('newGame', 2 * MINUTE, c))[0].leave();
  const [w, first, second] = await evening('resume', MINUTE, a, b);
  const other = await w.join('C', { storage: c[1] });
  const others = saveIn(c[1]);
  w.run(5 * SECOND);
  check('a save of another run is no copy of this one', rows(first) === 'now,B2', rows(first));
  first.busy = true;
  second.member.pick(2);
  w.run(SECOND);
  second.member.pick(1);
  w.run(SECOND);
  first.busy = false;
  w.run(10 * SECOND);
  check('the last word counts, when the host was busy for the first', w.host() === 'A' && !first.copies.length && second.aside.length === 1, `${w.host()} ${second.aside.length}`);
  check('and a save nobody was asked about stays', saveIn(c[1]) === others || other.aside.length === 1, `${other.aside.length}`);
}
{
  const [a, b] = await twoWays();
  const [w, first, second] = await evening('resume', MINUTE, a, b);
  const was = minutes(first.real.view().clock);
  first.busy = true;
  second.member.pick(2);
  w.run(SECOND);
  first.member.say({ keep: true });
  w.run(SECOND);
  first.busy = false;
  w.run(10 * SECOND);
  check('a pick holds, whatever the host ticks meanwhile', w.host() === 'B' && minutes(second.real.view().clock) > was && !first.copies.length, w.host());
}
{
  const [a, b] = await twoWays();
  const [w, first, second] = await evening('resume', MINUTE, a, b);
  first.member.pick(1);
  w.run(5 * SECOND);
  const c = ['C', openStorage()];
  for (let i = 0; i < b[1].length; i++) c[1].setItem(b[1].key(i), b[1].getItem(b[1].key(i)));
  c[1].setItem([...Array(c[1].length).keys()].map((i) => c[1].key(i)).find((key) => /save$/.test(key)), second.aside[0].save);
  c[1].setItem('test.saved', JSON.stringify(second.aside[0].copy));
  const late = await w.join('C', { storage: c[1] });
  w.run(10 * SECOND);
  check('a copy that comes after the pick is asked about, not set aside', rows(first) === 'now,C3' && !late.aside.length, `${rows(first)} ${late.aside.length}`);
  for (const past of [[null], 'no', [{}]]) w.room.receive(first.id, { t: 'did', term: w.room.term, lines: [], fresh: true, run: 'odd', leg: 'odd', past });
  w.room.receive(second.id, { t: 'name', name: 'Bo' });
  check('odd words about the past break nothing', w.host() === 'A');
}
{
  const { choices } = await web('friends/copies.js');
  const at = (seat, minute, leg = 'one', past = []) => ({ seat, copy: { leg, minute, day: 1, cents: 0, past } });
  const shown = (...held) => choices(held, null, 1, 60).map(({ seat }) => seat).join();
  check('each a little further than the last: the furthest is not left out', shown(at(1, 612), at(2, 672), at(3, 732)) === '1,3', shown(at(1, 612), at(2, 672), at(3, 732)));
  const past = [{ leg: 'one', upto: 600 }];
  check('two that went on by themselves are both shown', shown(at(1, 900, 'two', past), at(2, 800, 'three', past)) === '1,2');
  check('one that went on by itself for a moment is not', shown(at(1, 900, 'two', past), at(2, 640, 'three', past)) === '');
}

console.log(failures ? `${failures} failed` : 'All passed.');
process.exit(failures ? 1 : 0);
