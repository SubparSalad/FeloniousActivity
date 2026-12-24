// The door of a friends room (web/friends/door.js in web/friends/room.js): a code alone
// never opens it, whoever was let in once is known again, and names are typed.
//
// Usage: node door.test.mjs <built web folder>

import assert from 'node:assert/strict';
import { createHash } from 'node:crypto';
import { resolve } from 'node:path';
import { pathToFileURL } from 'node:url';

const folder = resolve(process.argv[2] || 'Saved/Prototype/web');
const web = (name) => import(pathToFileURL(`${folder}/friends/${name}`));
const { createRoom } = await web('room.js');
const { cleanName, scramble } = await web('door.js');

let failures = 0;
function check(what, test) {
  try {
    test();
    console.log(`  ✓ ${what}`);
  } catch (error) {
    failures += 1;
    console.log(`  ✗ ${what}: ${error.message.split('\n').slice(0, 6).join(' ')}`);
  }
}

// A room and its windows, with nothing late.
function world(members) {
  const w = { time: 0, kept: members, windows: 0 };
  w.room = createRoom({ now: () => w.time, members, save: (list) => { w.kept = list; } });
  w.come = (key, name = key, more = {}) => {
    const at = { id: `w${(w.windows += 1)}`, got: [] };
    at.say = (msg) => w.room.receive(at.id, msg);
    at.last = (type) => at.got.filter((msg) => msg.t === type).at(-1);
    at.hello = (as = name) => w.room.join(at.id, { key, name: as, ...more }, (msg) => {
      at.got.push(msg);
      if (msg.t === 'alive' && !at.silent) at.say({ t: 'here' });
    });
    at.hello();
    return at;
  };
  w.answer = (player, ok = true) => { for (const { who } of player.last('who').knocks) player.say({ t: 'letin', who, ok }); };
  w.run = (ms) => { for (const end = w.time + ms; w.time < end;) { w.time += 500; w.room.beat(); } };
  return w;
}
const inside = (at) => at.got.some((msg) => msg.t === 'welcome');

console.log('The door of a room:');

check('the first to open a new room is in, and the next one has to knock', () => {
  const w = world();
  const [a, b] = [w.come('A'), w.come('B')];
  assert.ok(inside(a) && !inside(b));
  assert.deepEqual(a.last('who').knocks.map((one) => one.name), ['B']);
  w.answer(a);
  assert.ok(inside(b));
  assert.deepEqual(a.last('who').knocks, []);
  assert.deepEqual(a.last('who').here, [{ seat: 1, name: 'A', founder: true }, { seat: 2, name: 'B', founder: false }]);
});

check('somebody with only the code is told nothing, and nothing they say counts', () => {
  const w = world();
  const a = w.come('A');
  a.say({ t: 'did', term: 1, fresh: true, run: 'r', lines: ['new 1'], seat: 1, n: 0 });
  const b = w.come('B');
  for (const msg of [{ t: 'resync' }, { t: 'cmd', n: 1, line: 'look' }, { t: 'takeover' }, { t: 'yield', term: 1 }, { t: 'did', term: 1, lines: ['x'] },
    { t: 'letin', who: b.id, ok: true }, { t: 'remove', seat: 1 }, { t: 'name', name: 'Boss' }, { t: 'history', entries: [], run: 'z', num: 9 }]) b.say(msg);
  w.run(30000);
  assert.deepEqual([...new Set(b.got.map((msg) => JSON.stringify(msg)))].sort(), ['{"t":"alive"}', '{"t":"knocking","named":true,"home":true}']);
  assert.equal(w.room.log.length, 1);
  assert.ok(!a.got.some((msg) => msg.t === 'cmd' || msg.t === 'ask'));
  assert.equal(w.room.players.length, 1);
});

check('nobody without a name is shown to the players', () => {
  const w = world();
  const [a, b] = [w.come('A'), w.come('B', ' \u200b ')];
  assert.deepEqual(a.last('who').knocks, []);
  assert.equal(b.last('knocking').named, false);
  a.say({ t: 'letin', who: b.id, ok: true });
  assert.ok(!inside(b));
  b.hello('Sam');
  assert.deepEqual(a.last('who').knocks.map((one) => one.name), ['Sam']);
});

check('told no KnocksAllowed times, they can ask no more', () => {
  const w = world();
  const a = w.come('A');
  const b = w.come('B');
  for (const left of [2, 1, 0]) {
    w.answer(a, false);
    assert.equal(b.last('notin').left, left);
    b.hello();
  }
  assert.deepEqual(a.last('who').knocks, []);
  assert.ok(!inside(b));
});

check('knocking again on a new connection is the same knock', () => {
  const w = world();
  const a = w.come('A');
  const older = w.come('B');
  w.come('B');
  assert.equal(a.last('who').knocks.length, 1);
  assert.ok(older.last('replaced'), 'the older tab was not told');
});

check('three may wait at once, and one who goes quiet waits no longer', () => {
  const w = world();
  const a = w.come('A');
  for (const key of ['X', 'Y', 'Z']) w.come(key, ''); // still typing their names
  const waiting = ['B', 'C', 'D'].map((key) => w.come(key));
  assert.ok(w.come('E').last('full'));
  waiting[0].silent = true;
  w.run(10000);
  assert.deepEqual(a.last('who').knocks.map((one) => one.name), ['C', 'D']);
});

check('a room that starts again knows its members, whoever comes first', () => {
  const before = world();
  const a = before.come('A');
  before.come('B');
  before.answer(a);
  const w = world(before.kept);
  const stranger = w.come('S');
  assert.equal(stranger.last('knocking').home, false);
  const b = w.come('B', '');
  assert.ok(inside(b) && !inside(stranger));
  assert.equal(b.last('who').here[0].name, 'B');
  assert.deepEqual(b.last('who').knocks.map((one) => one.name), ['S']);
  assert.equal(stranger.last('knocking').home, true);
});

check('only the one who opened the room can take somebody out, who then has to knock', () => {
  const w = world();
  const [a, b, c] = [w.come('A'), w.come('B'), w.come('C')];
  w.answer(a);
  b.say({ t: 'remove', seat: 3 });
  b.say({ t: 'remove', seat: 1 });
  a.say({ t: 'remove', seat: 1 });
  assert.equal(w.room.players.length, 3);
  a.say({ t: 'remove', seat: 3 });
  assert.ok(c.last('removed'));
  assert.deepEqual(a.last('who').here.map((one) => one.name), ['A', 'B']);
  const again = w.come('C');
  assert.ok(!inside(again) && again.last('knocking'));
});

check('names are cleaned, kept, and can be changed', () => {
  const w = world();
  const a = w.come('A', '  Dee\n\u202e  B  ');
  assert.equal(a.last('who').here[0].name, 'Dee B');
  a.say({ t: 'name', name: 'x'.repeat(50) });
  assert.equal(a.last('who').here[0].name, 'x'.repeat(20));
  a.say({ t: 'name', name: { toString: 1 } });
  a.say({ t: 'name', name: '' });
  assert.equal(a.last('who').here[0].name, 'x'.repeat(20));
  assert.equal(w.kept[0].name, 'x'.repeat(20));
  assert.equal(cleanName(null), '');
});

check('a dropped player\'s seat waits SeatKeptMinutes, and one who closed the page gives it up', () => {
  const members = ['A', 'B', 'C', 'D', 'E'].map((key) => ({ key: scramble(key), name: key }));
  const w = world(members);
  const [, b] = ['A', 'B', 'C', 'D'].map((key) => w.come(key));
  b.silent = true;
  w.run(10000);
  assert.equal(w.room.players.length, 3);
  assert.ok(w.come('E').last('full'));
  w.run(10 * 60 * 1000);
  assert.equal(w.come('E').last('welcome').seat, 2);
  const y = world(members);
  const [, two] = ['A', 'B', 'C', 'D'].map((key) => y.come(key));
  y.room.leave(two.id, true);
  const e = y.come('E');
  assert.equal(e.last('welcome').seat, 2);
  e.silent = true;
  y.run(10000);
  assert.ok(y.come('B').last('full'), 'the seat of somebody who dropped was given to who had it before');
  const x = world(members);
  const [, , c] = ['A', 'B', 'C', 'D'].map((key) => x.come(key));
  x.room.leave(c.id, true);
  assert.equal(x.come('E').last('welcome').seat, 3);
});

check('odd keys and answers do no harm', () => {
  const w = world();
  for (const key of [undefined, '', 7, { a: 1 }, null, 'k'.repeat(65)]) assert.ok(!inside(w.come(key, 'Odd')));
  const a = w.come('A');
  for (const who of [undefined, 'nobody', { a: 1 }]) a.say({ t: 'letin', who, ok: true });
  a.say({ t: 'remove' });
  assert.equal(w.room.players.length, 1);
  const x = world([{ key: scramble('A'), name: 'A' }, { key: scramble('B'), name: 'B' }]);
  x.come('B', 'B', { holds: {} });
  x.run(10000);
  assert.ok(Number.isFinite(x.room.term) && x.room.host, 'a copy that is none left the room without a host');
});

check('keys are scrambled as everybody else does it (SHA-256), and never kept as they are', () => {
  for (let i = 0; i < 130; i += 1) {
    const text = 'ñ€😀'.repeat(i % 7) + 'x'.repeat(i);
    assert.equal(scramble(text), createHash('sha256').update(text).digest('hex'));
  }
  const w = world();
  w.come('SECRETKEY', 'Dee');
  assert.ok(!JSON.stringify(w.kept).includes('SECRETKEY'));
});

console.log(failures ? `${failures} failed` : 'All passed.');
process.exit(failures ? 1 : 0);
