// Plant it and name it (step P5 of docs/proposals/your-own-cross.md): an envelope's seed goes into either
// pot, the first bag of a cross asks for a name, and the name belongs to the cross: two crosses keep two
// names, every later harvest and generation of one has it, and a bought strain never asks. A name typed
// by a run from before breeding stays where it was. And the family (step P6): a line taken to F4 shows its
// parents and its generation on its envelope and on the book's page of names, and still has one name.
//
// Usage: node crossname.test.mjs <built web folder>
// KEEP_SAVE=1 keeps a run with two named crosses as a saved game in old-saves, once.

import assert from 'node:assert/strict';
import { readFileSync, writeFileSync } from 'node:fs';
import { resolve } from 'node:path';
import { open } from './robot.mjs';
import { find, read, write } from './save-sections.mjs';

const folder = resolve(process.argv[2] || 'Saved/Prototype/web');
const rules = JSON.parse((await open(folder, 'sim.mjs'))('rules'));
const saved = (name) => readFileSync(new URL(`./old-saves/${name}.save`, import.meta.url), 'utf8').trim();
const MAUI = 'Maui Wowie x Afghan Kush';
const LIGHTS = 'Northern Lights Auto x Bagseed';

// Rent that can be paid from the first jar, so that nothing but the grow decides how long it lasts.
async function resumed(save) {
  const call = await open(folder, 'sim.mjs', { Rent: 1 });
  const view = {};
  const send = (line) => {
    const reply = JSON.parse(call(line));
    if (reply.view) Object.assign(view, reply.view);
    return reply;
  };
  const must = (line) => { const reply = send(line); assert.ok(reply.ok, `'${line}' was refused with ${reply.why} on day ${view.clock?.day}`); return reply; };
  const refused = (line, why) => { const reply = send(line); assert.equal(reply.ok ? 'yes' : reply.why, why, line); };
  must(`resume ${save}`);
  const pot = (number) => (view.pots ? view.pots[number - 1].pot : view.pot);
  return {
    send, must, refused, view, pot,
    save: () => send('save').save,
    truth: () => JSON.parse(call('truth')).plant,
    log: () => JSON.parse(call('log')).log,
  };
}

// The robot's care: the lamp over the tallest, and water with a little food when a pot runs low.
function tend(g) {
  const numbers = g.view.pots ? g.view.pots.map((_, i) => i + 1) : [1];
  const tallest = Math.max(0, ...numbers.map((n) => (g.pot(n).planted ? g.pot(n).heightCm : 0)));
  if (tallest) {
    g.must(`lamp ${Math.round(tallest + rules.lamp.bestGapCm)}`);
    g.must('lamp end');
  }
  for (const number of numbers) {
    const pot = () => g.pot(number);
    if (!pot().planted || pot().soilWater >= 0.6) continue;
    if (pot().feeding && !pot().capful && pot().yellowing > 0.05 && !['Seed', 'Seedling'].includes(pot().stage)) g.must('feed');
    for (let slices = 0; pot().soilWater < 0.75 && slices < 60; slices += 1) g.must(g.view.pots ? `pour 100 Pot${number}` : 'pour 100');
    g.must('pour end');
  }
}

const until = (g, minute) => { while (g.view.clock.minute < minute && g.view.phase === 'awake') g.must('tick 1000'); };

// Plays on, three looks a day, until `done` says so.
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
  throw new Error(`never happened: ${what} ${JSON.stringify({ day: g.view.clock.day, phase: g.view.phase, env: g.view.envelopes, pots: (g.view.pots || []).map((p) => p.pot), dial: g.view.dial })}`);
}

// Sows each pot's envelope and pulls every male at his first flowers, sowing the next seed in his place,
// until a female stands ripe in every pot.
function growFemales(g, lots) {
  const sow = () => lots.forEach((lot, i) => { if (!g.pot(i + 1).planted) g.must(`sow ${lot} Pot${i + 1}`); });
  sow();
  play(g, () => {
    lots.forEach((lot, i) => {
      if (g.pot(i + 1).joint?.male) {
        g.must(`pull Pot${i + 1}`);
        sow();
      }
    });
    return lots.every((lot, i) => g.pot(i + 1).harvest === 'ready');
  }, 'a ripe female in every pot');
}

function cut(g, number) {
  g.must(`cut Pot${number}`);
  for (let ms = 0; ms < 60000; ms += 1000) g.must('tick 1000');
  g.must('trim 8 8');
}

// Hangs what is in the basket, and takes it down once every stem snaps.
function dry(g) {
  const branches = () => g.view.drying.line.branches;
  const hung = branches().filter((b) => b.place === 'basket').map((b) => b.id);
  hung.forEach((id, i) => g.must(`clip ${id} line ${i * 200}`));
  for (let day = 0; day < 6 && branches().some((b) => hung.includes(b.id) && ['bends', 'creaks'].includes(b.stem)); day += 1) {
    g.must('sleep');
    g.must('wake');
  }
  for (const id of hung) g.must(`down ${id}`);
}

const harvest = (g) => g.view.trays.filter((t) => t.kind === 'harvest').pop();

// A pinch of this tray on the scale, and Seal.
function seal(g, key) {
  if (g.view.scale.tray !== key) g.must(`tray ${key}`);
  g.must('size Gram');
  g.must('add pinch');
  g.must('seal');
}
const bags = (g) => g.view.bags.map((bag) => bag.product);

// ---- Planting out of an envelope
const g = await resumed(saved('2026-12-24-envelopes'));
g.refused('cross', 'Unknown'); // the command from before there was breeding is gone
const [maui, bagseed, lights, spare] = g.view.envelopes.list.map((one) => one.lot);
g.refused(`sow ${maui} Pot1`, 'ShelfFull'); // one has to go first
g.must(`tip ${spare}`);
g.refused('sow', 'NoEnvelope');
g.refused('sow 99 Pot1', 'NoEnvelope');
g.refused(`sow ${maui} Pot9`, 'NoSuchPot');
{
  const shut = await resumed(saved('2026-12-24-envelopes')); // on its own: a closet once opened has nights to keep dark
  shut.must(`tip ${spare}`);
  shut.must('closet');
  shut.must('closet shut');
  shut.refused(`sow ${maui} Pot1`, 'ClosetShut');
}
const left = () => g.view.envelopes.list.map((one) => one.seeds);
const [mauiSeeds, , lightSeeds] = left();
g.must(`sow ${maui} Pot1`);
g.must(`sow ${lights} Pot2`);
g.refused(`sow ${maui} Pot1`, 'AlreadyPlanted');
assert.deepEqual(left().filter((n, i) => i !== 1), [mauiSeeds - 1, lightSeeds - 1], 'each gave one seed');
assert.deepEqual([g.pot(1).cross, g.pot(2).cross], [MAUI, LIGHTS], 'a cross in a pot is called by its parents, not by the plant it came off');
assert.deepEqual([g.truth().parents, g.truth().generation, g.truth().strain], [MAUI, 1, 'RentParty']);
{
  const again = await resumed(g.save());
  assert.equal(again.save(), g.save());
  assert.deepEqual([again.pot(1).cross, again.pot(2).cross], [MAUI, LIGHTS]);
}

// ---- Two crosses, two names
growFemales(g, [maui, lights]);
cut(g, 1);
cut(g, 2);
dry(g);
const [first, second] = g.view.trays.filter((t) => t.kind === 'harvest').slice(-2);
assert.deepEqual([first.product, second.product, first.named, second.named], [MAUI, LIGHTS, undefined, undefined], 'until it has a name');

// Kept as they are now: two crosses in the trays, neither with a name.
while (g.view.rent.daysUntil < 4) { g.must('sleep'); g.must('wake'); }
const UNNAMED = new URL('./old-saves/2026-12-24-crosses-unnamed.save', import.meta.url);
if (process.env.KEEP_SAVE) writeFileSync(UNNAMED, `${g.save()}\n`, { flag: 'wx' }); // made once, never again
{
  const old = await resumed(readFileSync(UNNAMED, 'utf8').trim());
  assert.deepEqual(old.view.trays.filter((t) => t.kind === 'harvest').slice(-2).map((t) => t.product), [MAUI, LIGHTS]);
}

seal(g, first.key);
assert.deepEqual(g.view.naming, { open: true, refused: false, of: MAUI });
assert.deepEqual(bags(g), [], 'the first bag waits for the name');
g.refused('name    ', 'NameEmpty');
g.refused('name ---', 'NameEmpty');
g.refused(`name ${'x'.repeat(rules.tuning.NameMaxLength + 1)}`, 'NameTooLong');
g.refused('name <b>Loud</b>', 'NameCharacters');
g.refused('name {Amount}', 'NameCharacters');
g.refused('name PLUMBER’S choice', 'NameRefused'); // the jar's own
g.refused('name Cookies', 'NameRefused'); // a real brand
g.refused('name maui wowie', 'NameTaken'); // a strain the shop sells
g.refused('name Afghan Kush', 'NameTaken');
{
  const [offered] = g.must('suggest').cues.filter((cue) => cue.cue === 'NameSuggested');
  assert.ok(offered.text.length > 0, 'a suggestion');
}
g.must('name  Harbor   Light ');
assert.deepEqual([bags(g), g.view.naming], [['Harbor Light'], { open: false, refused: false }]);
assert.ok(!g.log().includes('Harbor'), 'what somebody typed never goes into the log');

seal(g, second.key);
assert.deepEqual(g.view.naming, { open: true, refused: false, of: LIGHTS }, 'the other cross asks too');
g.refused('name harbor LIGHT', 'NameTaken');
g.must('name Night Bus');
assert.deepEqual(bags(g), ['Harbor Light', 'Night Bus'], 'two names on the table');
const trays = () => g.view.trays.filter((t) => t.named).map((t) => t.product);
assert.deepEqual(trays(), ['Harbor Light', 'Night Bus']);
const shelf = () => g.view.envelopes.list.find((one) => one.lot === maui);
assert.deepEqual([shelf().name, shelf().of], ['Harbor Light', MAUI], 'its envelope takes the name, and still says what it is of');
assert.equal(g.view.envelopes.list.find((one) => one.lot === bagseed).name, 'Bagseed');
seal(g, first.key);
assert.equal(g.view.naming.open, false, 'the next bag needs no name');

// Kept with both names, two bags of one and one of the other. Just after a rent day, so that a page with
// its own rent can still play two days of it.
while (g.view.rent.daysUntil < 4) { g.must('sleep'); g.must('wake'); }
const KEPT = new URL('./old-saves/2026-12-24-two-crosses.save', import.meta.url);
if (process.env.KEEP_SAVE) writeFileSync(KEPT, `${g.save()}\n`, { flag: 'wx' }); // made once, never again
{
  const kept = g.save();
  const again = await resumed(kept);
  assert.equal(again.save(), kept);
  assert.deepEqual(bags(again), ['Harbor Light', 'Night Bus', 'Harbor Light'], 'after a reload');
  const old = await resumed(readFileSync(KEPT, 'utf8').trim()); // the one kept from the day names were built
  assert.deepEqual(bags(old), ['Harbor Light', 'Night Bus', 'Harbor Light']);
}

// ---- At the door and by text, a regular asks by a name somebody gave
{
  const asked = () => (g.view.phone.threads || []).flatMap((t) => t.entries).map((e) => e.line.values?.ProductName?.text).filter(Boolean);
  const before = asked().length;
  play(g, () => {
    for (const thread of g.view.phone.threads) if (thread.unread) g.must(`read ${thread.contact}`);
    return asked().slice(before).includes('Night Bus'); // the newest harvest's
  }, 'a text that asks for the newest cross by its name');
}

// ---- A later harvest of a cross has its name, and doesn't ask
const had = g.view.trays.length;
growFemales(g, [maui]);
assert.equal(g.pot(1).cross, 'Harbor Light', 'the next seed out of the envelope');
cut(g, 1);
assert.equal(g.view.trays.length, had + 1);
dry(g);
assert.deepEqual([harvest(g).product, harvest(g).named], ['Harbor Light', true]);
seal(g, harvest(g).key);
assert.deepEqual([g.view.naming.open, bags(g).at(-1)], [false, 'Harbor Light']);

// ---- So does the generation after: a male of it left beside a female of it
{
  const two = await resumed(saved('2026-12-24-two-crosses'));
  const from = two.view.envelopes.list.find((one) => one.name === 'Harbor Light').lot;
  const sow = () => [1, 2].forEach((n) => two.must(`sow ${from} Pot${n}`));
  // This run's next three seeds of it are female and the fourth is male, so the first two go early.
  sow();
  play(two, () => [1, 2].every((n) => two.pot(n).harvest !== 'no'), 'the first two are cut early');
  assert.ok([1, 2].every((n) => !two.pot(n).joint.male));
  cut(two, 1);
  cut(two, 2);
  sow();
  play(two, () => two.pot(1).harvest === 'ready' && two.pot(1).seeded === 'dark', 'a female of the cross ripens beside her brother');
  assert.ok(two.pot(2).joint.male);
  cut(two, 1);
  const family = two.view.envelopes.list.at(-1);
  assert.deepEqual([family.name, family.of], ['Harbor Light', MAUI], 'the next generation is still that cross');
  while (two.view.envelopes.over > 0) two.must(`tip ${two.view.envelopes.list[0].lot}`);
  two.must(`sow ${family.lot} Pot1`);
  assert.deepEqual([two.pot(1).cross, two.truth().generation, two.truth().parents], ['Harbor Light', 2, MAUI]);
}

// ---- Two of one bought strain are that strain: no name to give
{
  const bag = await resumed(saved('2026-12-24-envelopes'));
  const lots = bag.view.envelopes.list.map((one) => one.lot);
  bag.must(`tip ${lots[3]}`);
  growFemales(bag, [lots[1]]);
  assert.equal(bag.pot(1).cross, undefined);
  cut(bag, 1);
  dry(bag);
  seal(bag, harvest(bag).key);
  assert.deepEqual([bag.view.naming.open, bags(bag)], [false, ['Bagseed']]);
}

// ---- A run that typed a name before there was breeding keeps it, on Northern Lights Auto
{
  const old = await resumed(saved('2026-12-23-before-stickers'));
  assert.ok(old.view.trays.some((t) => t.product === 'Fridge Note'));
  assert.deepEqual(old.view.book.names.map((one) => one.name), ['Fridge Note']);
  const before = old.view.trays.length;
  play(old, () => old.pot(1).harvest === 'ready', 'her plant ripens');
  old.must('cut');
  for (let ms = 0; ms < 60000; ms += 1000) old.must('tick 1000');
  old.must('trim 8 8');
  assert.equal(old.view.trays.length, before + 1);
  assert.deepEqual([harvest(old).product, harvest(old).named], ['Fridge Note', true]);
  if (old.view.drying) dry(old);
  seal(old, harvest(old).key);
  assert.deepEqual([old.view.naming.open, bags(old).at(-1)], [false, 'Fridge Note']);
  assert.equal((await resumed(old.save())).view.trays.at(-1).product, 'Fridge Note');
}

// ---- The family: a line taken to F4 shows its parents and its generation, and still has one name

// Two pots out of one envelope until one is male and one female, and she is cut with his seeds in her.
function nextGeneration(g, lot) {
  for (;;) {
    [1, 2].forEach((n) => g.must(`sow ${lot} Pot${n}`));
    play(g, () => [1, 2].every((n) => g.pot(n).joint), 'both show what they are');
    const males = [1, 2].filter((n) => g.pot(n).joint.male);
    if (males.length === 1) {
      const mother = 3 - males[0];
      play(g, () => g.pot(mother).harvest === 'ready' && g.pot(mother).seeded === 'dark', 'her seeds ripen');
      cut(g, mother);
      g.must(`pull Pot${males[0]}`);
      break;
    }
    if (males.length === 2) {
      males.forEach((n) => g.must(`pull Pot${n}`));
    } else {
      play(g, () => [1, 2].every((n) => g.pot(n).harvest !== 'no'), 'two females, cut early');
      cut(g, 1);
      cut(g, 2);
    }
  }
  while (g.view.envelopes.over > 0) g.must(`tip ${g.view.envelopes.list[0].lot}`);
  return g.view.envelopes.list.at(-1);
}

// The sticker book's section with its count turned on. Breeding is only in the Sandbox for now, where
// nothing goes in the book, so this is the only way to see what goes on its page of names.
function counting(text) {
  const save = read(text);
  const bytes = find(save, 60001).bytes;
  for (let at = 0; at < bytes.length; at += 7 + bytes.readUInt32LE(at + 3)) {
    if (bytes.readUInt16LE(at) === 6) bytes[at + 7] = 1; // Counts
  }
  return write(save);
}

async function toF4(save) {
  const g = await resumed(save);
  let lot = g.view.envelopes.list.find((one) => one.name === 'Harbor Light').lot;
  assert.equal(g.view.envelopes.list.find((one) => one.lot === lot).generation, undefined, 'the first cross says no number');
  for (const generation of [2, 3, 4]) {
    const family = nextGeneration(g, lot);
    assert.deepEqual([family.name, family.of, family.generation], ['Harbor Light', MAUI, generation], `the envelope at F${generation}`);
    lot = family.lot;
  }
  dry(g);
  assert.deepEqual([harvest(g).product, harvest(g).named], ['Harbor Light', true], 'its bud has the one name');
  seal(g, harvest(g).key);
  assert.deepEqual([g.view.naming.open, bags(g).at(-1)], [false, 'Harbor Light'], 'and nobody is asked again');
  return g;
}

{
  const sandbox = await toF4(saved('2026-12-24-two-crosses'));
  assert.equal(sandbox.view.book.counts, false);
  assert.deepEqual(sandbox.view.book.names, [], 'a Sandbox run puts nothing in the book');
  assert.deepEqual(sandbox.view.book.bred, [{ name: 'Harbor Light', of: MAUI, generation: 4 }, { name: 'Night Bus', of: LIGHTS, generation: 1 }],
    'and still shows what was bred in it');
  const again = await resumed(sandbox.save());
  assert.deepEqual(again.view.book.bred, sandbox.view.book.bred, 'after a reload');
}
{
  const g = await toF4(counting(saved('2026-12-24-two-crosses')));
  const family = (names) => names.map((one) => [one.name, one.of, one.generation]);
  assert.deepEqual(family(g.view.book.names), [['Harbor Light', MAUI, 4]], 'one name in the book, with its family');
  assert.equal(g.view.book.bred, undefined);
  const save = g.save();
  // An older page would drop the family, so a book that holds one is a newer book to it.
  assert.equal(find(read(save), 60001).version, 2, 'a book with a family');
  assert.equal(find(read(saved('2026-12-24-two-crosses')), 60001).version, 1, 'a book without one stays as it was');
  const again = await resumed(save);
  assert.deepEqual([again.save(), again.view.book.names], [save, g.view.book.names], 'after a reload');
  // The book lasts from run to run, where the cross itself doesn't.
  const { book } = g.send('book');
  again.must('new 9 T1');
  assert.deepEqual(again.view.book.names, []);
  again.must(`book new ${book}`);
  assert.deepEqual(again.view.book.names, g.view.book.names, 'the next run knows the family too');
}

// ---- The page: the shelf in the closet, and planting from it
{
  const { default: part } = await import('../web/parts/envelopes.js');
  const { reasonText } = await import('../web/words.js');
  for (const why of ['ShelfFull', 'NoEnvelope', 'NameCharacters', 'NameTaken']) assert.ok(reasonText(why) && reasonText(why) !== why, why);
  const app = { open: '', game: { open: (name) => { app.open = name; } } };
  const made = part(app);
  const view = { phase: 'awake', closet: { opened: true }, envelopes: { over: 0, list: [{ lot: 3, name: MAUI, seeds: 9 }] } };
  const scene = made.scenes.closet({ build: () => '', update() {}, things: () => [] });
  const names = (page = {}) => scene.things({ view, page }).map((thing) => thing.id);
  assert.deepEqual([names(), names({ held: 'can' })], [['envelopes'], []], 'on the ledge, to be looked at with empty hands');
  assert.equal(made.wants(view), null);
  made.game.openEnvelopes();
  assert.deepEqual([app.open, made.wants(view)], ['envelopes', 'envelopes'], 'and it stays up once tapped');
  assert.equal(made.wants({ ...view, phase: 'summary' }), null);
  made.runStarted();
  assert.equal(made.wants(view), null);
}
{
  const { default: screen } = await import('../web/envelopes.js');
  globalThis.document = { createElement: () => ({}), head: { append() {} } };
  const element = () => ({ listeners: {}, addEventListener(type, run) { this.listeners[type] = run; } });
  const parts = {};
  const root = { classList: { add() {} }, querySelector: (name) => (parts[name] ||= element()) };
  const log = [];
  const app = {
    send: (line) => { log.push(line); return { ok: true }; }, sound: { play() {} }, refuse() {}, seen: () => log.push('seen'),
    game: { back: () => log.push('back'), focusPot: (key) => log.push(`focus ${key}`) }, screens: { trim: { forget: (key) => log.push(`forget ${key}`) } }, draw() {},
  };
  const made = screen(app, root);
  const envelopes = { shelf: 3, over: 0, list: [{ lot: 3, name: 'Harbor Light', of: MAUI, seeds: 9 }] };
  const pot = (soil, planted) => ({ soil, planted });
  const two = (a, b) => ({ view: { envelopes, pot: a, pots: [{ key: 'Pot1', pot: a }, { key: 'Pot2', pot: b }] } });
  made.opened(two(pot(true, true), pot(false, false)));
  const list = parts['[data-list]'];
  assert.ok(list.innerHTML.includes('Harbor Light') && list.innerHTML.includes('Maui Wowie × Afghan Kush'));
  assert.ok(!list.innerHTML.includes('data-sow'), 'no pot is ready');
  assert.match(parts['[data-said]'].textContent, /needs soil and no plant/);
  made.update(two(pot(true, false), pot(true, false)));
  assert.ok(list.innerHTML.includes('Plant in pot 1') && list.innerHTML.includes('Plant in pot 2'), 'either pot');
  const press = () => list.listeners.click({ target: { closest: (what) => (what === '[data-sow]' ? { dataset: { sow: '3', pot: 'Pot2' } } : null) } });
  press();
  assert.deepEqual(log, ['sow 3 Pot2', 'forget Pot2', 'seen', 'back', 'focus Pot2']);
  log.length = 0;
  made.opened({ view: { envelopes, pot: pot(true, false) } }); // one pot
  assert.ok(list.innerHTML.includes('Plant one'));
  list.listeners.click({ target: { closest: (what) => (what === '[data-sow]' ? { dataset: { sow: '3', pot: 'Pot1' } } : null) } });
  assert.equal(log[0], 'sow 3');
  assert.ok(!/F\d/.test(list.innerHTML), 'a first cross says no number');
  envelopes.list[0].generation = 4;
  made.opened({ view: { envelopes, pot: pot(true, false) } });
  assert.match(list.innerHTML, /F4 · 9 seeds/);
}
// The book's page of names.
{
  const { createBook } = await import('../web/bookscreen.js');
  const body = { contains: () => false };
  globalThis.document = { createElement: () => ({ firstChild: body, addEventListener() {} }), activeElement: null };
  const made = createBook({});
  const show = (book) => {
    made.opened({ view: { book: { earned: [], new: [], have: {}, ...book } }, rules: { jobs: [] } });
    return body.innerHTML;
  };
  const kept = show({ counts: true, names: [{ name: 'Harbor Light', grams: 30, of: MAUI, generation: 4 }, { name: 'Fridge Note', grams: 0 }] });
  assert.match(kept, /Harbor Light<\/dt><dd>Maui Wowie × Afghan Kush · F4<br>Best harvest/);
  assert.match(kept, /Fridge Note<\/dt><dd>Harvest not recorded/);
  const sandbox = show({ counts: false, names: [], bred: [{ name: 'Night Bus', of: LIGHTS, generation: 1 }] });
  assert.match(sandbox, /Not kept in the book/);
  assert.match(sandbox, /Night Bus<\/dt><dd>Northern Lights Auto × Bagseed<\/dd>/);
  assert.ok(!sandbox.includes('When you breed'), 'it has been bred');
  assert.match(show({ counts: true, names: [] }), /When you breed/);
}
{
  const { namingThePot } = await import('../web/pots.js');
  const { PLAYER_VERBS } = await import('../web/friends/member.js');
  assert.equal(namingThePot('sow 3', { pots: [], potKey: 'Pot2' }), 'sow 3 Pot2');
  assert.ok(PLAYER_VERBS.has('sow'), 'a friend may plant one');
}

console.log('Plant it and name it: a seed from an envelope, two crosses with two names, a bought strain that never asks, and a line taken to F4 with its family: all pass');
