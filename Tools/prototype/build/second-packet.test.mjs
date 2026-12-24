// The second seed packet, as the game core plays it: two Maui Wowie seeds and the lamp's timer wait
// on the door handle from noon on day 3, once in a run, until 'packet' takes them in. Then 'seed
// RentParty' plants one. Every kind of seed, what grew from it and what was bagged from it is saved
// by its own name, and a run whose player never takes the packet in plays and saves as it always did.
//
// Usage: node second-packet.test.mjs <built web folder>

import { readFileSync } from 'node:fs';
import { resolve } from 'node:path';
import { open } from './robot.mjs';
import { find, read, write } from './save-sections.mjs';

const folder = resolve(process.argv[2] || 'Saved/Prototype/web');
const check = (true_, what) => { if (!true_) throw new Error(what); };
const same = (got, want, what) => check(JSON.stringify(got) === JSON.stringify(want), `${what}: got ${JSON.stringify(got)?.slice(0, 400)}, wanted ${JSON.stringify(want)?.slice(0, 400)}`);
const old = (name) => readFileSync(new URL(`./old-saves/${name}`, import.meta.url), 'utf8').trim();

const PLANT = 10;
const BATCH = 11;
const PRODUCT = 20;
const SUPPLIES = 21;
const BAGS = 22;
const EXTRAS = 60000;
const STICKERS = 60001;
const BEST_GRAMS = 11; // in the sticker book
const QUICK = 'ShortNotice';
const BIG = 'RentParty';
const NOON_DAY_3 = 2 * 1440 + 12 * 60;

async function game(file = 'sim.mjs') {
  const call = await open(folder, file, null);
  const view = {};
  const send = (line) => {
    const reply = JSON.parse(call(line));
    if (reply.view) Object.assign(view, reply.view);
    return reply;
  };
  const must = (line) => { const reply = send(line); check(reply.ok, `'${line}' was refused with ${reply.why}`); return reply; };
  const refused = (line, why) => { const reply = send(line); check(!reply.ok && reply.why === why, `'${line}' gave ${reply.ok ? 'yes' : reply.why}, wanted ${why}`); };
  const save = () => send('save').save;
  const night = () => { must('sleep'); must('wake'); };
  const until = (minute) => { while (view.clock.minute < minute) must('tick 250'); };
  // Buds come off wet: hung on the line, taken down once no stem bends, and then they are in the tray.
  const dry = () => {
    const branches = () => view.drying.line.branches;
    const ids = branches().filter((branch) => branch.place === 'basket').map((branch) => branch.id);
    ids.forEach((id, i) => must(`clip ${id} line ${i * 220}`));
    for (let nights = 0; nights < 4 && branches().some((branch) => branch.stem === 'bends' || branch.stem === 'creaks'); nights += 1) night();
    ids.forEach((id) => must(`down ${id}`));
  };
  return { send, must, refused, view, save, night, until, dry, rules: JSON.parse(call('rules')) };
}

const { rules } = await game();
// The loose seeds after them are only the Sandbox's (loose-seeds.test.mjs).
same(rules.seeds.map((kind) => [kind.seed, kind.displayName, kind.flowersBy]), [[QUICK, 'Northern Lights Auto', 'age'], [BIG, 'Maui Wowie', 'light'],
  ['QuietNeighborRegular', 'Afghan Kush Regular', 'light'], ['Bagseed', 'Bagseed', 'light']], 'the packets this game knows');
check(rules.seeds.every((kind) => kind.lineage && kind.peopleReport && kind.blurb), 'every packet has its words');

// ---- It comes at noon on day 3, and waits
for (const pace of ['', ' phone']) {
  const one = await game();
  one.must(`new 7 T1${pace}`);
  same(one.view.packets, { atDoor: null, kinds: [{ seed: QUICK, left: 3, can: 'NeedsSoil' }], gear: [] }, 'day 1');
  one.refused('packet', 'NoPacket');
  one.must('soil');
  one.refused(`seed ${BIG}`, 'NoSeeds');
  one.refused('seed Nonsense', 'NoSeeds');
  one.night();
  one.night();
  one.until(NOON_DAY_3 - 1);
  if (one.view.clock.minute < NOON_DAY_3) same(one.view.packets.atDoor, null, 'a minute before noon on day 3');
  one.until(NOON_DAY_3);
  same(one.view.packets.atDoor, { seed: BIG, seeds: 2, gear: 'Timer_Outlet' }, 'noon on day 3');
  one.refused(`seed ${BIG}`, 'NoSeeds'); // still on the handle
  one.night(); // nobody has to be awake for it, and it doesn't go away
  const waited = await game();
  waited.must(`resume ${one.save()}`);
  same(waited.view.packets.atDoor?.seed, BIG, 'it waits, also over a reload');
  const taken = waited.must('packet');
  same(taken.cues, [{ cue: 'Packet', seed: BIG }], 'what the page hears');
  same(waited.view.packets, { atDoor: null, kinds: [{ seed: QUICK, left: 3, can: '' }, { seed: BIG, left: 2, can: '' }], gear: ['Timer_Outlet'] }, 'taken in');
  waited.refused('packet', 'NoPacket');
  // A page from before the packet would play its plant as the starter's and save it that way, so once it
  // is taken in the save says it needs a newer page. Until then the save is as it always was.
  same([one.save(), waited.save()].map((text) => find(read(text), EXTRAS, '').version), [2, 3], 'the version the save asks for');
  waited.night();
  const again = await game();
  again.must(`resume ${waited.save()}`);
  same(again.view.packets.atDoor, null, 'it comes once, also after a reload');
  same(again.view.packets.gear, ['Timer_Outlet'], 'the timer is still theirs');
}

// ---- Either seed can be planted, and each keeps its own count and its own plant
const grow = await game();
grow.must(`resume ${old('2026-12-24-growers-cut.save')}`); // a run from before the packet, on day 7: it gets it too
if (grow.view.door.caller) grow.must('middle');
same(grow.view.packets.atDoor?.seed, BIG, 'an old run gets the packet');
const before = grow.view.pot.seeds;
same(grow.view.pot.strain, QUICK, 'the plant that was growing');
grow.must('packet');
while (grow.view.pot.harvest === 'no') {
  for (let ms = 0; ms < 3000 && grow.view.pot.soilWater < 0.6; ms += 250) grow.must('pour 250');
  grow.send('pour end');
  grow.night();
  check(grow.view.clock.day < 14, 'the old run\'s plant can be cut');
}
const cut = () => { grow.must('cut'); for (let ms = 0; ms < 60000; ms += 250) grow.must('tick 250'); grow.must(`trim ${rules.tuning.TrimCuts} ${rules.tuning.TrimCuts}`); };
cut();
const autoTray = grow.view.trays.at(-1);
same(autoTray.product, 'Northern Lights Auto', 'the starter strain\'s buds');
grow.must(`seed ${BIG}`);
same([grow.view.pot.strain, grow.view.pot.seeds], [BIG, before], 'a Maui Wowie in the pot, and no starter seed gone');
same(grow.view.packets.kinds.map((kind) => [kind.seed, kind.left, kind.can]), [[QUICK, before, 'AlreadyPlanted'], [BIG, 1, 'AlreadyPlanted']], 'one Maui Wowie seed left');

// A reload in the middle changes nothing: the same lines, the same plant and the same saves.
const twin = await game();
twin.must(`resume ${grow.save()}`);
for (const one of [grow, twin]) {
  for (let night = 0; night < 2; night += 1) {
    for (let ms = 0; ms < 2000; ms += 250) one.send('pour 250');
    one.send('pour end');
    one.night();
  }
}
same(twin.view.pot, grow.view.pot, 'the plant after a reload and two nights');
const inPot = read(grow.save());
check(find(inPot, PLANT, 'Pot1').bytes.includes(BIG), 'the save says which strain is in the pot');
const supplies = find(inPot, SUPPLIES, '').bytes;
check([QUICK, BIG, 'Timer_Outlet', 'Baggies_100'].every((row) => supplies.includes(row)), 'the save holds both kinds of seed, the timer and the baggies');

// ---- Buds of the second strain are a product of their own: on the tray, in the bag and in the save.
// Nothing on this page turns the lamp's timer yet, so the tray of a run is made a Maui Wowie's here, as
// the core itself writes one: the tray and its bags name the strain, and the strain has a product.
const field = (number, text) => { // a text field as SaveFields.cpp writes it, taken from the plant that has one
  const sample = find(inPot, PRODUCT, 'Product1').bytes; // name (empty) and strain
  const at = sample.indexOf(QUICK);
  const head = Buffer.from(sample.subarray(at - 7, at));
  head.writeUInt16LE(number, 0);
  head.writeUInt32LE(text.length, head.length - 4);
  return Buffer.concat([head, Buffer.from(text, 'latin1')]);
};
grow.dry();
const cured = read(grow.save());
const tray = find(cured, BATCH, autoTray.key);
tray.bytes = Buffer.concat([tray.bytes, field(300, BIG)]);
const maui = await game();
const opened = maui.send(`resume ${write(cured)}`);
check(opened.ok, `a save with a tray of Maui Wowie opens: ${opened.why}`);
const shown = () => maui.view.trays.find((one) => one.key === autoTray.key);
same(shown().product, 'Maui Wowie', 'the tray\'s name');
check(shown().story.bestGrams > autoTray.story.bestGrams, 'it is held against the best a Maui Wowie can give');
if (maui.view.scale.tray !== autoTray.key) maui.must(`tray ${autoTray.key}`);
maui.must('size Gram');
while (!maui.view.scale.exact && maui.view.scale.reading < 1) maui.must('add crumb');
maui.must('seal');
same(maui.view.bags.at(-1).product, 'Maui Wowie', 'the bag\'s name');
const kept = read(maui.save());
check(find(kept, PRODUCT, BIG).bytes.includes(BIG) && find(kept, BAGS, 'Shelf').bytes.includes(BIG) && find(kept, BATCH, autoTray.key).bytes.includes(BIG), 'the save names the strain on the tray, the bag and the product');
const reopened = await game();
reopened.must(`resume ${maui.save()}`);
same([reopened.view.trays, reopened.view.bags], [maui.view.trays, maui.view.bags], 'trays and bags after a reload');

// ---- A name typed later is for the starter's buds, so the sticker book doesn't give it a Maui Wowie's harvest
const book = await game();
book.must('new 7 T1');
book.must('soil');
book.must('seed');
while (book.view.pot.harvest !== 'ready') {
  for (let ms = 0; ms < 3000 && book.view.pot.soilWater < 0.6; ms += 250) book.must('pour 250');
  book.send('pour end');
  book.night();
}
const best = async (strain) => { // the harvest a name would be given
  const ripe = read(book.save());
  const plant = find(ripe, PLANT, 'Pot1');
  const at = plant.bytes.indexOf(QUICK);
  const size = Buffer.alloc(4);
  size.writeUInt32LE(strain.length);
  plant.bytes = Buffer.concat([plant.bytes.subarray(0, at - 4), size, Buffer.from(strain), plant.bytes.subarray(at + QUICK.length)]);
  const one = await game();
  one.must(`resume ${write(ripe)}`);
  one.must('cross'); // as a player who bred their own, who gets to name it
  one.must('cut');
  for (let ms = 0; ms < 60000; ms += 250) one.must('tick 250');
  one.must('trim 8 8');
  const { bytes } = find(read(one.save()), STICKERS);
  for (let from = 0; from < bytes.length; from += 7 + bytes.readUInt32LE(from + 3)) { // number, type, size, value
    if (bytes.readUInt16LE(from) === BEST_GRAMS) return [one.view.trays.at(-1).product, bytes.readFloatLE(from + 7) > 0];
  }
  throw new Error('the sticker book keeps no best harvest');
};
same([await best(QUICK), await best(BIG)], [['Northern Lights Auto', true], ['Maui Wowie', false]], 'whose harvest a new name gets');

// ---- A strain this page can't grow isn't played as another one
const cross = read(maui.save());
find(cross, BATCH, autoTray.key).bytes = Buffer.from(find(cross, BATCH, autoTray.key).bytes.toString('latin1').replace(BIG, 'CrossNine'), 'latin1');
reopened.refused(`resume ${write(cross)}`, 'NewerSave');

console.log('  ✓ The second packet comes once, waits, and either seed is planted, saved and sold by its own name.');
