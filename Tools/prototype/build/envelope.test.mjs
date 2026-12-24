// The envelope (step P4 of docs/proposals/your-own-cross.md): a seeded mother's ripe seeds go into an
// envelope at the cut, ten of them, marked with the parents' names; pale ones don't; the shelf holds
// three and a fourth asks which one to tip out; and a reload at any moment gives the same seeds, once.
//
// Usage: node envelope.test.mjs <built web folder>
// KEEP_SAVE=1 keeps a run with a full shelf as a saved game in old-saves, once.

import assert from 'node:assert/strict';
import { readFileSync, writeFileSync } from 'node:fs';
import { resolve } from 'node:path';
import { pathToFileURL } from 'node:url';
import { open, ordinaryHour } from './robot.mjs';
import { find, read } from './save-sections.mjs';

const folder = resolve(process.argv[2] || 'Saved/Prototype/web');
const CROSS_BOOK = 13;
const REGULAR = 'QuietNeighborRegular';
const rules = JSON.parse((await open(folder, 'sim.mjs'))('rules'));

// Rent that can be paid from the first jar, so that nothing but the grow decides how long it lasts, and
// every seed with the same ordinary hour (pollen.test.mjs does the same).
async function game() {
  const call = await open(folder, 'sim.mjs', { Rent: 1 }, ordinaryHour);
  const view = {};
  const cues = [];
  const send = (line) => {
    const reply = JSON.parse(call(line));
    if (reply.view) Object.assign(view, reply.view);
    cues.push(...(reply.cues || []));
    return reply;
  };
  const must = (line) => { const reply = send(line); assert.ok(reply.ok, `'${line}' was refused with ${reply.why} on day ${view.clock?.day}`); return reply; };
  const refused = (line, why) => { const reply = send(line); assert.equal(reply.ok ? 'yes' : reply.why, why, line); };
  const save = () => send('save').save;
  const pot = (number) => (number === 1 && !view.pots ? view.pot : view.pots[number - 1].pot);
  const pots = () => (view.pots ? view.pots.length : 1);
  return { send, must, refused, view, cues, save, pot, pots };
}

async function resumed(save) {
  const g = await game();
  g.must(`resume ${save}`);
  return g;
}

// The robot's care: the lamp at its best height over the tallest, food once the lower leaves pale, and
// water when a pot runs low.
function tend(g) {
  const numbers = Array.from({ length: g.pots() }, (_, i) => i + 1);
  const tallest = Math.max(0, ...numbers.map((n) => (g.pot(n).planted ? g.pot(n).heightCm : 0)));
  if (tallest) {
    g.must(`lamp ${Math.round(tallest + rules.lamp.bestGapCm)}`);
    g.must('lamp end');
  }
  for (const number of numbers) {
    const pot = () => g.pot(number);
    if (!pot().planted || pot().soilWater >= 0.6) continue;
    if (pot().feeding && !pot().capful && pot().yellowing > 0.05 && !['Seed', 'Seedling'].includes(pot().stage)) g.must('feed');
    for (let slices = 0; pot().soilWater < 0.75 && slices < 60; slices += 1) g.must(`pour 100 Pot${number}`);
    g.must('pour end');
  }
}

const until = (g, minute) => { while (g.view.clock.minute < minute && g.view.phase === 'awake') g.must('tick 1000'); };

// Plays on, four looks a day, until `done` says so.
function play(g, done, what) {
  for (let day = 0; day < 60; day += 1) {
    for (let look = 0; look < 3 && g.view.phase === 'awake'; look += 1) {
      tend(g);
      if (done(g)) return;
      until(g, g.view.clock.minute + 240);
    }
    if (g.view.phase === 'awake') {
      tend(g);
      if (done(g)) return;
      g.must('sleep');
    }
    g.must('wake');
    if (done(g)) return;
  }
  throw new Error(`never happened: ${what}`);
}

// A loose-seeds run on day 3 at noon, soil in every pot, the second packet in and the lamp on 12 and 12.
async function started(pots = 2) {
  const g = await game();
  g.must('new 7 T1');
  g.must('sandbox');
  g.must(`own Pot_11L ${pots - 1}`);
  g.must('breeding');
  for (let n = 1; n <= pots; n += 1) g.must(`soil Pot${n}`);
  for (let day = 0; day < 2; day += 1) { g.must('sleep'); g.must('wake'); }
  until(g, 2 * 1440 + 12 * 60);
  g.must('packet');
  g.must('dial 6 18');
  return g;
}

function cut(g, number = 1) {
  g.must(`cut Pot${number}`);
  for (let ms = 0; ms < 60000; ms += 1000) g.must('tick 1000');
  g.cues.length = 0;
  g.must('trim 8 8');
}

const seedCues = (g) => g.cues.filter((cue) => cue.cue === 'Seeds');
const book = (g) => find(read(g.save()), CROSS_BOOK, '')?.bytes;
const list = (g) => g.view.envelopes.list;
const names = (g) => list(g).map((e) => e.name);
// Ripe by the loupe, not the hairs: seeds go dark at the true peak, which comes after the last hair turns.
const ripe = (number) => (g) => { const p = g.pot(number); return p.loupe ? p.cloudyShare >= 0.99 || p.amberShare > 0 : p.harvest === 'ready'; };

// ---- A female that seeded herself has no seeds that can sprout, so hers never look dark
{
  const g = await started(1);
  g.must('dial 8 20');
  g.must('seed RentParty');
  play(g, () => g.pot(1).stage === 'Flowering', 'she flowers');
  // Two nights running with the door open and the light on, and her male flowers are left to open.
  for (let night = 0; night < 2; night += 1) {
    tend(g);
    if (g.view.closet.opened) g.must('closet shut');
    until(g, (g.view.clock.day - 1) * 1440 + 21 * 60);
    g.must('switch on');
    g.must('closet');
    until(g, g.view.clock.minute + 60);
    g.must('closet shut');
    g.must('sleep');
    g.must('wake');
    g.must('closet');
  }
  play(g, () => g.pot(1).seeded, 'she seeds herself');
  play(g, ripe(1), 'she ripens');
  const stood = g.view.clock.day + 3; // well past the four weeks seeds need
  play(g, () => g.view.clock.day >= stood, 'she is left standing');
  assert.equal(g.pot(1).harvest, 'late');
  assert.equal(g.pot(1).seeded, 'pale', 'seeds that can never sprout are not the colour of those that can');
  cut(g);
  assert.deepEqual([list(g), seedCues(g)], [[], []], 'and none are kept');
}

// ---- Pale seeds, cut too young, are not kept
{
  const g = await started();
  assert.deepEqual(g.view.envelopes, { shelf: 3, over: 0, list: [] }, 'an empty shelf');
  g.must('seed RentParty Pot1');
  g.must('loose male');
  g.must(`seed ${REGULAR} Pot2`);
  play(g, () => g.pot(1).seeded && g.pot(1).harvest !== 'no', 'she is seeded');
  assert.equal(g.pot(1).seeded, 'pale');
  cut(g);
  assert.deepEqual([list(g), seedCues(g), g.pot(1).planted], [[], [], false], 'no envelope');
}

// ---- A ripe seeded mother: ten dark seeds in an envelope with both names, once, whenever it is reloaded
const first = await started();
first.must('seed RentParty Pot1');
first.must('loose male');
first.must(`seed ${REGULAR} Pot2`);
play(first, ripe(1), 'she ripens beside him');
assert.equal(first.pot(1).seeded, 'dark');
assert.deepEqual(list(first), [], 'nothing before the cut');
const before = first.save();
first.must('cut Pot1');
for (let ms = 0; ms < 30000; ms += 1000) first.must('tick 1000');
const midTrim = first.save();
for (let ms = 0; ms < 30000; ms += 1000) first.must('tick 1000');
first.cues.length = 0;
first.must('trim 8 8');
const [envelope] = list(first);
assert.deepEqual(list(first), [{ lot: envelope.lot, name: 'Maui Wowie x Afghan Kush', seeds: 10 }]);
assert.deepEqual(seedCues(first), [{ cue: 'Seeds', lot: envelope.lot, seeds: 10 }], 'told once');
const kept = book(first);

for (const [when, save] of [['before the cut', before], ['in the middle of the trim', midTrim]]) {
  const g = await resumed(save);
  assert.deepEqual(list(g), [], `${when}: nothing yet`);
  g.refused('trim 8 8', 'NotTrimming');
  cut(g);
  assert.deepEqual(list(g), [envelope], when);
  assert.ok(book(g).equals(kept), `${when}: the same seeds`);
}
{
  const g = await resumed(before);
  g.must('cut Pot1');
  g.must('trim cancel');
  assert.deepEqual(list(g), [], 'the scissors put down: her seeds are still in her');
  cut(g);
  assert.ok(book(g).equals(kept), 'and the same ones come out');
}
{
  const g = await resumed(first.save());
  assert.ok(book(g).equals(kept), 'after the cut: they are saved');
  g.refused('trim 8 8', 'NotTrimming');
  g.refused('cut Pot1', 'NothingToCut');
  assert.deepEqual(list(g), [envelope], 'once');
  g.refused(`tip ${envelope.lot}`, 'ShelfNotFull');
  g.refused('tip 99', 'NoEnvelope');
  g.refused('tip', 'NoEnvelope');
}

// ---- The shelf holds three, and a fourth asks which one to tip out
// Four mothers one after another, each beside a male of her own sown the same day.
const shelf = await started();
const ROUNDS = [
  [['seed RentParty Pot1'], REGULAR],
  [['loose female', 'seed Bagseed Pot1'], 'Bagseed'],
  [['seed ShortNotice Pot1'], 'Bagseed'],
  [['seed RentParty Pot1'], REGULAR],
];
for (const [mother, male] of ROUNDS) {
  for (const line of [...mother, 'loose male', `seed ${male} Pot2`]) shelf.must(line);
  play(shelf, () => shelf.pot(1).harvest !== 'no' && shelf.pot(1).seeded === 'dark', `${mother.at(-1)} beside ${male} ripens with dark seeds`);
  cut(shelf, 1);
  shelf.must('pull Pot2');
}
assert.equal(list(shelf).length, 4);
assert.deepEqual([shelf.view.envelopes.shelf, shelf.view.envelopes.over], [3, 1], 'one too many');
assert.deepEqual(names(shelf), ['Maui Wowie x Afghan Kush', 'Bagseed', 'Northern Lights Auto x Bagseed', 'Maui Wowie x Afghan Kush'],
  'a cross is called by its parents, mother first, and two of one strain are that strain');
assert.ok(list(shelf).every((e) => e.seeds > 0 && e.seeds <= 10), 'ten at the most');

// Kept just after a rent day, so that a page with its own rent can still play two days of it.
while (shelf.view.rent.daysUntil < 4) { shelf.must('sleep'); shelf.must('wake'); }
const KEPT = new URL('./old-saves/2026-12-24-envelopes.save', import.meta.url);
if (process.env.KEEP_SAVE) writeFileSync(KEPT, `${shelf.save()}\n`, { flag: 'wx' }); // made once, never again

const full = shelf.save();
const asked = await resumed(full);
assert.deepEqual(asked.view.envelopes, shelf.view.envelopes, 'a reload still asks, about the same four');
assert.equal(asked.save(), full);
const [tipped, ...others] = list(asked);
asked.must(`tip ${tipped.lot}`);
assert.deepEqual([asked.view.envelopes.over, list(asked)], [0, others], 'the one picked is gone');
asked.refused(`tip ${tipped.lot}`, 'NoEnvelope');
assert.deepEqual(list(await resumed(asked.save())), others, 'for good');

// ---- A run kept from the day envelopes were built always opens
const old = await resumed(readFileSync(KEPT, 'utf8').trim());
assert.deepEqual([old.view.envelopes.over, list(old).length], [1, 4]);
old.must(`tip ${list(old)[3].lot}`);

// ---- A run without loose seeds has no shelf, and it takes the last run's away: the page keeps any part
// of the view that it isn't told about again
const real = await resumed(readFileSync(KEPT, 'utf8').trim());
assert.equal(real.view.envelopes.over, 1);
real.must('new 7 T1');
assert.equal(real.view.envelopes, null, 'a new run is told the old shelf is gone');

// ---- With friends: the envelope is shown to whoever cut her, and a friend can tip one out
const web = (name) => import(pathToFileURL(`${folder}/${name}`));
const { loadCore } = await web('core.js');
const { createRoom } = await web('friends/room.js');
const { createMember } = await web('friends/member.js');

// A host who opens this saved run, and a friend who joins it.
async function friends(save) {
  let time = 0;
  const clock = { now: () => time, every: () => {} };
  const room = createRoom({ anyone: true, now: () => time });
  const players = [];
  for (const id of ['host', 'friend']) {
    const page = { view: { phase: 'title' }, cues: [], refused: [], take(reply) { this.view = reply.view; this.cues.push(...reply.cues); } };
    const side = createMember(await loadCore(), () => page, { hosting: id === 'host', clock });
    page.game = { resume: () => page.take(side.core.resume()), refuse: (why) => page.refused.push(why) };
    side.connect({ send: (msg) => room.receive(id, msg) });
    room.join(id, { name: id, key: `k${id}` }, side.onMessage);
    if (id === 'host') page.take(side.core.importSave(save));
    players.push({ page, side, play: (line) => page.take(side.core.send(line)) });
  }
  const wait = (ms) => { for (let n = 0; n < ms; n += 1000) { time += 1000; players[0].side.beat(); } };
  return { players, wait };
}

for (const cutter of [0, 1]) {
  const { players, wait } = await friends(before);
  players[cutter].play('cut Pot1');
  wait(60000);
  players[cutter].play('trim 8 8');
  assert.deepEqual(players.map((p) => p.page.view.envelopes.list.length), [1, 1], 'both have the one shelf');
  assert.deepEqual(players.map((p) => seedCues(p.page).length), cutter === 0 ? [1, 0] : [0, 1], 'only the one who cut is shown it');
}
{
  const { players: [host, friend] } = await friends(full);
  friend.play(`tip ${friend.page.view.envelopes.list[0].lot}`);
  assert.deepEqual(friend.page.refused, [], 'a friend may tip one out');
  assert.deepEqual([host.page.view.envelopes.over, friend.page.view.envelopes.over], [0, 0]);
}

// ---- The page's side: when the shelf screen opens, and what it says
const { default: part } = await import('../web/parts/envelopes.js');
const { reasonText } = await import('../web/words.js');
assert.ok(reasonText('NoEnvelope') && reasonText('ShelfNotFull'));
{
  const app = { open: '' };
  const made = part(app);
  const awake = (over) => ({ phase: 'awake', envelopes: { over } });
  assert.equal(made.wants(awake(0)), null);
  assert.equal(made.wants(awake(1)), 'envelopes', 'a fourth asks, also after a reload');
  made.cues.Seeds({ cue: 'Seeds', lot: 1, seeds: 10 });
  assert.equal(made.wants(awake(0)), 'envelopes', 'a new envelope is shown');
  app.open = 'bud';
  assert.equal(made.wants(awake(0)), null, 'after the bud has had its look');
  app.open = '';
  assert.equal(made.wants({ ...awake(0), phase: 'summary' }), null);
  made.runStarted();
  assert.equal(made.wants(awake(0)), null, 'another run starts with nothing new');
}
{
  const { default: screen } = await import('../web/envelopes.js');
  globalThis.document = { createElement: () => ({}), head: { append() {} } };
  const element = () => ({ listeners: {}, addEventListener(type, run) { this.listeners[type] = run; } });
  const parts = {};
  const root = { classList: { add() {} }, querySelector: (name) => (parts[name] ||= element()) };
  const log = [];
  const app = { send: (line) => { log.push(line); return { ok: true }; }, sound: { play() {} }, refuse() {}, seen: () => log.push('seen'), game: { back: () => log.push('back') }, draw() {} };
  const made = screen(app, root);
  const four = [1, 2, 3, 4].map((lot) => ({ lot, name: lot === 4 ? '<b>x</b>' : 'Maui Wowie x Afghan Kush', seeds: 10 }));
  made.opened({ view: { envelopes: { shelf: 3, over: 1, list: four } } });
  const body = parts['[data-list]'];
  const done = parts['[data-done]'];
  assert.ok(body.innerHTML.includes('Maui Wowie × Afghan Kush') && body.innerHTML.includes('10 seeds'));
  assert.ok(!body.innerHTML.includes('<b>x'), 'a name is only text');
  assert.equal(done.hidden, true, 'one has to go first');
  const press = (lot) => body.listeners.click({ target: { closest: () => ({ dataset: { tip: String(lot) } }) } });
  press(2);
  assert.deepEqual(log, [], 'one tap only asks');
  press(2);
  assert.deepEqual(log, ['tip 2']);
  made.update({ view: { envelopes: { shelf: 3, over: 0, list: four.slice(1) } } });
  assert.equal(done.hidden, false);
  assert.ok(!body.innerHTML.includes('data-tip'), 'nothing left to tip');
  done.listeners.click();
  assert.deepEqual(log, ['tip 2', 'seen', 'back']);
}
// ---- The screen's code doesn't arrive: back to the room, not a blank screen with no way out, and not
// round and round
{
  let fetched = 0;
  const app = { open: '' };
  const made = part(app, () => { fetched += 1; return Promise.reject(new Error('offline')); });
  const screen = made.screens.envelopes;
  const view = { phase: 'awake', envelopes: { over: 1 } };
  app.game = { back() { app.open = ''; screen.el.parentNode = null; } };
  // As main.js does after every answer from the game.
  const follow = async () => {
    const wanted = made.wants(view);
    if (wanted && app.open !== wanted) {
      app.open = wanted;
      screen.el.parentNode = { id: 'full' };
      screen.opened({ view });
    }
    await new Promise((done) => setTimeout(done, 0));
  };
  await follow();
  assert.deepEqual([app.open, fetched], ['', 1], 'back in the room');
  await follow();
  assert.deepEqual([app.open, fetched], ['', 1], 'and left there');
  made.cues.Seeds({ cue: 'Seeds', lot: 5, seeds: 10 });
  await follow();
  assert.deepEqual([app.open, fetched], ['', 2], 'the next cut tries again');
  made.runStarted();
  await follow();
  assert.equal(fetched, 3, 'so does opening a run');
}

console.log('The envelope: pale seeds, ten in an envelope, the same after any reload, three on the shelf: all pass');
