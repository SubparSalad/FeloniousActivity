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
    const page = { name, id: `${name}#${w.pages.length}`, up: [], down: [], open: true, busy: false, heard: 0, real, storage };
    const core = Object.defineProperties({}, Object.getOwnPropertyDescriptors(real));
    core.view = () => (page.busy ? { ...real.view(), door: { open: true } } : real.view());
    const screens = {
      view: { phase: 'title' },
      take(reply) { screens.view = reply.view; },
      game: { resume() { const reply = page.member.core.resume(); if (reply.ok) screens.take(reply); }, refuse() {}, close() {} },
    };
    let saved = storage.getItem('test.saved');
    page.member = createMember(core, () => screens, {
      hosting,
      clock: { now: () => w.time, every() {} },
      keep: { read: () => null, write() {}, aside() {}, erase() {}, saved: () => saved, save: (run) => { storage.setItem('test.saved', saved = run); } },
    });
    page.member.say(status);
    const put = (queue, msg) => queue.push({ at: w.time + delay, msg: structuredClone(msg) });
    page.say = (msg) => put(page.up, msg);
    page.hear = (msg) => {
      if (msg.links) w.links = msg.links;
      put(page.down, msg);
    };
    page.hello = () => page.say({ t: 'hello', name, key: name, seat: page.member.seat(), holds: page.member.holds(), status: page.member.status() });
    page.close = () => { page.say({ t: 'bye' }); page.open = false; };
    page.member.connect({ send: page.say, quiet: () => w.time - page.heard });
    page.hello();
    w.pages.push(page);
    return page;
  };

  function step() {
    w.time += STEP;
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
      if (w.time % 100 === 0) p.member.beat();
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
  // Its game writes by the clock on the wall, which hardly moved here, so this is from the move itself.
  check('and so does the new host, from the move on', theirs >= before, `minute ${theirs} of ${now}`);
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

console.log(failures ? `${failures} failed` : 'All passed.');
process.exit(failures ? 1 : 0);
