// A bud tells its story and the price follows the bud: what the page is told about each harvest,
// at the table, at the door and at night, and whether the numbers add up. And the rules a run is
// played by: a new one follows the bud, a save from before that goes on as it was.
//
// Tools/test-prototype.sh runs it. By hand, on a folder made by Tools/build-prototype.sh:
//   node Tools/prototype/build/bud.test.mjs Saved/Prototype/web [part of a name]

import { readFileSync } from 'node:fs';
import { pathToFileURL } from 'node:url';
import { resolve } from 'node:path';
import { crc32 } from 'node:zlib';

const folder = resolve(process.argv[2] || 'Saved/Prototype/web');
const { loadCore } = await import(pathToFileURL(`${folder}/core.js`));
const core = await loadCore();
const { priceChips, priceStack } = await import(pathToFileURL(`${folder}/receipt.js`));
// By the rules from before the price followed the bud: a harvest cut and named, and a haggle over a bag of it.
const OLD_SAVE = readFileSync(new URL('./old-saves/2026-12-23-harvest.save', import.meta.url), 'utf8').trim();
// By the rules that follow the bud, from the page before jars had labels: day 4, a harvest cut too early, Kai has
// said it's weak, and a gram bag of it is on the table.
const UNLABELED_SAVE = readFileSync(new URL('./old-saves/2026-12-23-before-labels.save', import.meta.url), 'utf8').trim();
// The lines for the first time a run meets a fault or a finish, such as Kai_BudWeak_First.
const PLAIN = new Set(readFileSync(new URL('../../../Data/Story/DT_Barks.csv', import.meta.url), 'utf8').match(/^\w+_Bud[A-Za-z]+_First(?=_\d+,)/gm));

// ---- A pair of hands

let view = null;
let heard = []; // every cue since the run or the last forget()
let spoken = []; // every line somebody said or thought since the run began
let tape = null; // while sameFromSave() plays: everything the page was told, step by step

const check = (isTrue, what) => { if (!isTrue) throw new Error(what); };
const same = (got, wanted, what) => check(JSON.stringify(got) === JSON.stringify(wanted), `${what}: ${JSON.stringify(got)}, not ${JSON.stringify(wanted)}`);
const take = (reply) => {
  view = reply.view;
  heard.push(...reply.cues);
  spoken.push(...reply.cues.filter((cue) => cue.cue === 'Say').map((cue) => cue.line.row));
  tape?.push(pageSees(reply.cues));
  return reply;
};
// All a page has to go by, but for three things that start over when a save opens: the numbers of the bags, the
// count of saves, and the buzzing for a text nobody has read.
const pageSees = (news = []) => JSON.stringify({ view, news: news.filter((cue) => cue.cue !== 'PhoneBuzz') }, (key, value) => (key === 'number' || key === 'saves' ? 0 : value));
const forget = () => { heard = []; };
const cues = (name) => heard.filter((cue) => cue.cue === name);
const send = (command) => { const reply = take(core.send(command)); check(reply.ok, `"${command}" was refused: ${reply.why}`); };
const wait = (seconds) => { for (let i = 0; i < seconds; i += 1) take(core.tick(1000)); };
const hour = () => view.clock.hour + view.clock.minuteOfHour / 60;
function until(done, what, mostSeconds = 2400) {
  for (let i = 0; i < mostSeconds && !done(); i += 1) take(core.tick(1000));
  check(done(), `waited ${mostSeconds} seconds for ${what}`);
}

// The game's own pace, with enough of a purse to live on while the plant grows. Seed 14's resin turns
// cloudy in the daytime, so a careful player is awake to cut it.
const start = (seed = 14) => { forget(); spoken = []; take(core.newGame({ seed, tester: 'P1', numbers: { Rent: 100 } })); };
const harvest = () => view.trays.findLast((tray) => tray.kind === 'harvest');
const minuteOf = (day, onTheHour) => (day - 1) * 1440 + onTheHour * 60; // the game's minute at that hour
const EARLY = minuteOf(4, 8); // too early to cut, and there is enough on the plant for three customers
const lost = (story, cause) => story.price.steps.find((step) => step.cause === cause);
const bare = (row) => row.replace(/_\d+$/, '');
// Every text on the phone, in the order they came: { who, minute, row, about, isOrder }.
const texts = () => view.phone.threads.flatMap(({ contact, entries }) => entries.map(({ minute, line, about, order }) => ({ who: contact, minute, row: bare(line.row), about, isOrder: Boolean(order) })))
  .sort((a, b) => a.minute - b.minute);
// What customers said at the door and texted later about the bud, such as Kai_BudLeafy, or
// Kai_BudWeak_First from the first one to meet it.
const remarks = () => [...spoken.map(bare), ...texts().map((text) => text.row)].filter((row) => /_Bud(Leafy|Loose|Burnt|Good|Weak|Sleepy|Great)(_First)?$/.test(row));

// Goes through a run's remarks in their order. The first to name a thing says it plainly, where they have
// such a line, and nobody does after that.
function plainOnlyOnce(rows) {
  const met = new Set();
  for (const row of rows) {
    const [, who, thing, plain] = row.match(/^(\w+?)_(Bud[A-Za-z]+)(_First)?$/);
    same(Boolean(plain), !met.has(thing) && PLAIN.has(`${who}_${thing}_First`), `${row}, ${met.has(thing) ? 'heard before' : 'the first time'}, among ${rows}: said plainly`);
    met.add(thing);
  }
}

// Closes the page and opens the run again from its save, in a page that had another run on.
function reopen(save = core.exportSave()) {
  start(9);
  check(take(core.importSave(save)).ok, 'the save opens');
}

// Where two of anything first differ, in words.
function unlike(one, other, path = '') {
  if (one === null || other === null || typeof one !== 'object' || typeof other !== 'object') return one === other ? '' : `${path}: ${JSON.stringify(one)} became ${JSON.stringify(other)}`;
  for (const key of new Set([...Object.keys(one), ...Object.keys(other)])) {
    const found = unlike(one[key], other[key], path ? `${path}.${key}` : key);
    if (found) return found;
  }
  return '';
}

// Plays on from here, and then once more from a save made here. The page has to be told the same at once and
// at every step after it, so nothing that matters later is missing from the save either.
function sameFromSave(what, playOn) {
  const { minute } = view.clock;
  while (view.clock.minute === minute) take(core.tick(10)); // a save keeps whole minutes, so one has just begun
  const save = core.exportSave();
  const [played, again] = [() => {}, () => reopen(save)].map((open) => {
    open();
    tape = [pageSees()];
    try { take(core.tick(60)); playOn(); return tape; } finally { tape = null; }
  });
  check(played.length > 2, `${what}: something was played`);
  const step = played.findIndex((line, index) => line !== again[index]);
  check(step < 0 && played.length === again.length, `${what}, ${step === 0 ? 'as the save opens' : `${step} steps after the save opened`}: ${step < 0 ? 'more happened' : unlike(JSON.parse(played[step]), JSON.parse(again[step] ?? '{}'))}`);
}

// The lamp where it should hang, and water once the soil is this dry. food is a plant's one capful,
// given when its lower leaves first pale or on the evening of day `fedBy`, whichever comes first (left
// until they pale, they can do it in the night, and that costs a dollar). false once it has had it.
function tend({ gap, waterBelow, waterTo, wet, food, fedBy }) {
  send(`lamp ${(view.pot.heightCm + gap).toFixed(1)}`);
  send('lamp end');
  const pale = food && !['Seed', 'Seedling'].includes(view.pot.stage) && (view.pot.yellowing > 0 || (view.clock.day >= fedBy && hour() >= 19));
  if (view.pot.soilWater < waterBelow || (pale && view.pot.soilWater < waterTo)) {
    if (pale) send('feed');
    for (let i = 0; i < 40 && (wet || view.pot.soilWater < waterTo); i += 1) { send('pour 250'); take(core.tick(250)); }
    send('pour end');
    return food && !pale;
  }
  return food;
}

const basket = () => (view.drying?.line.branches ?? []).filter((branch) => branch.place === 'basket').map((branch) => branch.id);
const hanging = (ids) => view.drying.line.branches.filter((branch) => ids.includes(branch.id));
// Buds come off wet: these branches go on the line, well apart, and come down when the stems snap.
function hangAndDry(ids) {
  check(ids.length > 0, 'the harvest is in the basket');
  ids.forEach((id, i) => send(`clip ${id} line ${i * 250}`));
  until(() => {
    if (hour() >= 22) night();
    return hanging(ids).every((branch) => branch.stem === 'snaps' || branch.stem === 'crumbles');
  }, 'the stems to snap', 8000);
  for (const id of ids) send(`down ${id}`);
}

// A careful player looks through the loupe and cuts when the resin has turned cloudy.
const ripeByTheLoupe = (pot) => (pot.loupe ? pot.cloudyShare >= 0.99 || pot.amberShare > 0 : pot.harvest !== 'early');

// Grows one plant and cuts it. care: how far under the lamp, how wet, when to cut (a number is the game's
// minute the last leaf comes off), how clean. dry: hang it and take it down too, as far as the tray.
function grow({ gap = core.rules.lamp.bestGapCm, waterBelow = 0.5, waterTo = 0.85, wet = false, cutAt = 'ready', trim = '8 8', dry = true, feeds = true } = {}) {
  let food = feeds;
  const fedBy = view.clock.day + 2; // the plant's third day
  send('closet');
  if (!view.can.soil) send('soil'); // the pot keeps it after a harvest
  send('seed');
  let lateDays = 0;
  const isTime = () => (cutAt === 'early' ? view.clock.day >= 3 && hour() > 14 : cutAt === 'late' ? lateDays > 1
    : typeof cutAt === 'number' ? view.clock.minute >= cutAt - 100 : ripeByTheLoupe(view.pot));
  for (let days = 0; days < 12; days += 1) {
    while (hour() < 21) {
      food = tend({ gap, waterBelow, waterTo, wet, food, fedBy });
      if (!view.can.cut && isTime()) {
        send('cut');
        wait(8);
        if (typeof cutAt === 'number') {
          while (view.clock.minute < cutAt) take(core.tick(100));
          same(view.clock.minute, cutAt, 'the minute of the cut');
        }
        const others = basket(); // the Plumber's branch stays where it is
        send(`trim ${trim}`);
        if (dry) hangAndDry(basket().filter((id) => !others.includes(id)));
        return harvest();
      }
      const before = hour();
      until(() => hour() >= before + 1 || hour() < before || view.phase !== 'awake' || (view.pot.loupe && isTime()), 'an hour');
      check(view.phase === 'awake', `the run ended on day ${view.clock.day}`);
    }
    if (view.pot.harvest === 'late') lateDays += 1;
    send('sleep');
    check(view.phase === 'summary', `the night of day ${view.clock.day} became ${view.phase}`);
    send('wake');
  }
  throw new Error(`nothing to cut: the plant is ${view.pot.stage}, harvest ${view.pot.harvest}`);
}

const careful = () => { start(); return grow(); };
const careless = () => { start(); return grow({ waterBelow: 0.1, waterTo: 0.3, cutAt: 'early', trim: '2 8', feeds: false }); };

const DEAR = 1200; // cents a gram: more than rough bud is worth, and still less than sends everybody away

// Burnt under the lamp and trimmed roughly, but heavy enough to sell for days.
const rough = () => { start(); return grow({ gap: core.rules.lamp.bestGapCm * 0.35, trim: '1 8' }); };

function addsUp(story, what) {
  const { bestCents, worthCents, usualCents, perGramCents, steps } = story.price;
  same(steps.map((step) => step.cause), story.stash ? [] : ['Grow', 'Cut', 'Trim'], `${what}: the steps, in the order they happened`);
  same(bestCents + steps.reduce((sum, step) => sum + step.cents, 0), worthCents, `${what}: the best price and every step`);
  check(steps.every((step) => step.cents % 100 === 0) && worthCents % 100 === 0, `${what}: whole dollars`);
  check(usualCents > 0 && perGramCents > 0, `${what}: a usual price and a price a gram`);
  check(!story.flawless || worthCents === bestCents, `${what}: flawless, and yet it cost money`);
}

// Fills the pan with this many grams of the harvest, or of another tray, and seals the bag.
function bag(size, from = harvest().key, over = 0) { // over: grams more than the size
  send(`size ${size}`);
  send(`tray ${from}`);
  for (let i = 0; i < 400; i += 1) {
    const short = view.scale.targetGrams + over - view.scale.reading;
    if (Math.abs(short) < core.rules.scale.stepGrams / 2) break;
    const much = Math.abs(short);
    send(`${short > 0 ? 'add' : 'take'} ${much > 2 ? 'handful' : much > 0.45 ? 'pinch' : 'crumb'}`);
  }
  send('seal');
  return view.bags.at(-1);
}

// Sells the harvest until it runs out, the bed takes over or enough customers came. haggle picks
// an answer to an offer. told is called on every Priced cue. only: the one customer who gets a yes.
function sell({ haggle = () => 'middle', visits = 1, days = 6, only = '' } = {}) {
  const priced = [];
  for (let day = 0; day < days && priced.length < visits; day += 1) {
    while (view.phase === 'awake' && hour() < 22 && priced.length < visits) {
      for (const order of view.orders.filter((entry) => entry.status === 'Texted')) send(`${!only || order.customer === only ? 'accept' : 'decline'} ${order.id}`);
      if (view.door.knocking && !view.door.open) send('door open');
      const { caller } = view.door;
      if (view.door.open && !caller) send('door close');
      else if (caller && caller.status === 'Haggling') {
        const answer = haggle(caller);
        forget();
        send(answer);
        const names = heard.map((cue) => cue.cue);
        same(cues('Priced').length, 1, `one Priced cue among ${names.join(', ')}`);
        const cue = cues('Priced')[0];
        if (cue.result === 'Sold') same(names.indexOf('Priced') > names.indexOf('Cash'), true, 'the price is told after the cash');
        else check(names.indexOf('Priced') < names.indexOf('CallerLeft'), 'the price is told before they go');
        priced.push({ cue, caller });
      } else if (caller) {
        const size = core.rules.packages.find((entry) => entry.row === caller.package);
        if (harvest().grams < size.grams) send('door close');
        else {
          forget();
          send(`offer ${bag(caller.package).number}`);
          if (view.door.caller?.status !== 'Haggling' && cues('Cash').length) priced.push({ cue: cues('Priced')[0], caller });
        }
      } else wait(1);
    }
    if (priced.length < visits) { if (view.phase === 'awake') send('sleep'); check(view.phase === 'summary', `the night became ${view.phase}`); send('wake'); }
  }
  check(priced.length >= visits, `only ${priced.length} of ${visits} customers came`);
  return priced;
}

// A bag that is short by more than they let pass: all the buds there are, or most of a gram under.
function lightBag(size, from = harvest().key, by = 0.5) {
  send(`size ${size}`);
  send(`tray ${from}`);
  for (let i = 0; i < 400; i += 1) {
    const short = view.scale.targetGrams - view.scale.reading;
    if (Math.abs(short - by) < 0.1 || !take(core.send(`${short > by ? 'add' : 'take'} ${Math.abs(short - by) > 2 ? 'handful' : Math.abs(short - by) > 0.45 ? 'pinch' : 'crumb'}`)).ok) break;
  }
  return take(core.send('seal')).ok;
}

// Waits for this one customer, lets nobody else come, and sells them a bag from the harvest or another tray.
// fill makes the bag. If it answers with one that is on the table already, they get that.
function sellTo(who, { from = harvest().key, fill = bag, answer = 'middle' } = {}) {
  until(() => {
    for (const order of view.orders) if (order.status === 'Texted' && order.customer === who) send(`accept ${order.id}`);
    if (hour() >= 21 && !view.door.knocking) { send('sleep'); check(view.phase === 'summary', `waiting for ${who}, the run ended on day ${view.clock.day}`); send('wake'); }
    return view.door.knocking;
  }, `${who} to knock`, 8000);
  send('door open');
  same(view.door.caller.customer, who, 'who is at the door');
  const given = fill(view.door.caller.package, from);
  forget();
  send(`offer ${given?.number ?? view.bags.at(-1).number}`);
  if (view.door.caller?.status === 'Haggling') send(answer);
  same(cues('Cash').length, 1, `${who} buys it`);
  if (view.door.open) send('door close');
}
const night = () => { send('sleep'); send('wake'); };
const later = () => wait(20); // what they found out at home comes as a text, 20 of the game's minutes later

// Sells the whole harvest, cheap. The last buds, too few for a full bag, go in a light one or
// are kept. Answers with every last line a night told, over two more nights. close closes the
// page on every card, and opens it again.
function sellOut({ lastBuds, close = false }) {
  send(`price ${core.rules.price.minCents}`);
  const told = [];
  let nightsAfter = 0;
  for (let day = 0; day < 30 && nightsAfter < 2; day += 1) {
    while (view.phase === 'awake' && hour() < 22) {
      for (const order of view.orders.filter((entry) => entry.status === 'Texted')) send(`accept ${order.id}`);
      if (view.door.knocking && !view.door.open) send('door open');
      const { caller } = view.door;
      if (!caller) { if (view.door.open) send('door close'); else wait(1); continue; }
      const size = core.rules.packages.find((entry) => entry.row === caller.package);
      const left = harvest()?.grams ?? 0;
      if (caller.status === 'Haggling') send('middle');
      else if (left >= size.grams) send(`offer ${bag(caller.package).number}`);
      else if (lastBuds !== 'light' || left <= 0.05 || !lightBag(caller.package) || !take(core.send(`offer ${view.bags.at(-1).number}`)).ok) send('door close');
    }
    if (view.phase === 'awake') send('sleep');
    if (view.phase !== 'summary') break;
    told.push(...view.summary.harvests);
    if (close) {
      if (told.length && !view.summary.harvests.length) nightsAfter += 1;
      const save = core.exportSave();
      start(9);
      check(take(core.importSave(save)).ok, 'the save opens');
    } else {
      if (told.length) nightsAfter += 1;
      send('wake');
    }
  }
  check(told.length, 'the harvest sold out');
  return told;
}

// ---- What a bud says

const tests = {
  'A new run follows the bud, and the stash jar has a price but no story of yours'() {
    start();
    same(core.rules.gameRules, 'GrowersCut', 'the rules');
    send('closet');
    send('stash');
    const { story } = view.trays[0];
    same([story.stash, story.flawless, story.harvestGrams, story.bestGrams], [true, false, 0, 0], 'the jar');
    addsUp(story, 'the jar');
    same(story.price.worthCents, story.price.bestCents, 'nothing was taken off the jar');
  },

  'A careful grow, cut on time and trimmed clean, is worth more than ordinary bud'() {
    const { story } = careful();
    addsUp(story, 'the harvest');
    same([story.flawless, story.price.steps.map((step) => step.kind)], [true, ['Fine', 'Fine', 'Fine']], 'what went wrong');
    check(story.price.worthCents > story.price.usualCents, `worth ${story.price.worthCents}, usual ${story.price.usualCents}`);
    same(story.lines.length, 1, 'one good line');
    check(core.text(story.lines[0]).length > 10, 'the line can be read');
    check(story.harvestGrams > 0 && story.harvestGrams < story.bestGrams * 1.02, `${story.harvestGrams} g of ${story.bestGrams} g`);
  },

  'A careless grow is worth less, and every mistake is named with what it cost'() {
    const good = careful().story;
    const bad = careless().story;
    addsUp(bad, 'the careless harvest');
    same(bad.price.steps.map((step) => step.kind), ['Dry', 'Early', 'Rough'], 'what went wrong');
    check(bad.price.steps.every((step) => step.cents < 0), `every mistake costs: ${JSON.stringify(bad.price.steps)}`);
    check(bad.price.worthCents < bad.price.usualCents && bad.price.usualCents < good.price.worthCents, 'careless, ordinary, careful');
    same([bad.look.trouble, bad.look.ripeness, bad.flawless], ['dry', 'early', false], 'the picture shows it');
    same(bad.lines.length, 3, 'a line for each');
    check(bad.lines.every((line) => core.text(line).length > 10), 'the lines can be read');
  },

  'Each mistake alone is told as itself'() {
    for (const [mistake, cause, kind] of [
      [{ waterBelow: 0.12, waterTo: 0.3 }, 'Grow', 'Dry'],
      [{ waterBelow: 0.95, waterTo: 0.97 }, 'Grow', 'Soaked'], // kept sopping
      [{ waterBelow: 0.95, wet: true }, 'Grow', 'Hungry'], // flooded: the food washes out, and that hurts more
      [{ gap: core.rules.lamp.bestGapCm * 0.35 }, 'Grow', 'Burnt'],
      [{ gap: core.rules.lamp.bestGapCm * 2.6 }, 'Grow', 'Dim'],
      [{ cutAt: 'early' }, 'Cut', 'Early'],
      [{ cutAt: 'late' }, 'Cut', 'Late'],
      [{ trim: '1 8' }, 'Trim', 'Rough'],
    ]) {
      start();
      const { story } = grow(mistake);
      const step = lost(story, cause);
      addsUp(story, kind);
      same([step.kind, step.cents < 0], [kind, true], `${JSON.stringify(mistake)}: ${JSON.stringify(story.price.steps)}`);
      for (const other of story.price.steps) if (other !== step) check(other.kind === 'Fine' || other.cents > step.cents, `${kind}: ${other.cause} went ${other.kind} and cost more`);
    }
  },

  'A bag remembers its harvest, and the door tells the price as it was made'() {
    const { key, story } = careful();
    const [{ cue, caller }] = sell();
    addsUp(cue.story, 'at the door');
    same(cue.story.price.package, caller.package, 'the price is for the bag they came for');
    same(cue.story.price.steps.map((step) => step.kind), story.price.steps.map((step) => step.kind), 'the same story at the table and at the door');
    same([cue.result, cue.customer, cue.askCents > 0, cue.paidCents > 0], ['Sold', caller.customer, true, true], 'the sale');
    const made = bag('Gram');
    same([made.from, made.grade], [key, story.grade], 'a bag of it');
  },

  'Bud worth far less than you ask: one last offer, and holding out loses the sale'() {
    rough();
    send(`price ${DEAR}`);
    const [{ cue, caller }] = sell({ only: 'Kai', haggle: (at) => (at.final ? 'hold' : 'middle') });
    same([caller.final, caller.middleCents], [true, caller.offerCents], 'they named their price once');
    check(caller.offerCents < caller.askCents, 'below what you asked');
    same([cue.result, cue.askCents], ['WalkedAway', caller.askCents], 'holding out');
    addsUp(cue.story, 'the one that got away');
    rough();
    send(`price ${DEAR}`);
    const [sold] = sell({ only: 'Kai', haggle: () => 'middle' });
    same([sold.cue.result, sold.cue.paidCents], ['Sold', sold.caller.offerCents], 'taking the last offer');
  },

  'A regular who would have paid more says so, once a harvest, and only of a bud with nothing wrong'() {
    const who = () => spoken.map(bare).filter((row) => /_BudUnderpriced$/.test(row));
    const { story } = careful();
    const made = bag('Gram');
    const written = core.text(story.label.lines[0]);
    check(made.cutDay > 0 && written.includes(`day ${made.cutDay},`), `the bag says day ${made.cutDay}, the jar's label "${written}"`);
    send(`price ${core.rules.price.minCents}`);
    const sold = sell({ visits: 4 });
    const said = who();
    check(said.length > 0, `nobody said they would have paid more: ${spoken}`);
    same(said.length, new Set(said).size, `each of them once: ${said}`);
    check(sold.every(({ cue }) => cue.paidCents <= core.rules.price.minCents * 14), 'saying so changes nothing that is paid');
    rough();
    send(`price ${core.rules.price.minCents}`);
    sell({ visits: 4 });
    same(who(), [], 'nobody says it of a rough bud');
    careful();
    send(`price ${DEAR}`);
    sell({ visits: 4, haggle: () => 'middle' });
    same(who(), [], 'nobody says it of a price they argued over, or at a dear one');
  },

  'One who has just turned down paying for extra never says they would have paid more'() {
    careful();
    send(`price ${core.rules.price.minCents}`);
    let refused = 0;
    for (let day = 0; day < 8 && refused === 0; day += 1) {
      while (view.phase === 'awake' && hour() < 22 && refused === 0) {
        for (const order of view.orders.filter((entry) => entry.status === 'Texted')) send(`accept ${order.id}`);
        if (view.door.knocking && !view.door.open) send('door open');
        const { caller } = view.door;
        if (!caller) { if (view.door.open) send('door close'); else wait(1); continue; }
        const size = core.rules.packages.find((entry) => entry.row === caller.package);
        if (!(harvest()?.grams >= size.grams + 1)) { send('door close'); continue; }
        const { number } = bag(caller.package, harvest().key, 0.6);
        send(`offer ${number} weighed`);
        if (view.door.caller?.status !== 'AtDoor') continue; // this one took the extra
        refused += 1;
        forget();
        send(`offer ${number}`);
        same(cues('Cash').length, 1, 'sold at the price agreed');
        same(cues('Say').map((cue) => bare(cue.line.row)).filter((row) => /_BudUnderpriced$/.test(row)), [], 'their money was just spoken for');
      }
      if (refused === 0) { if (view.phase === 'awake') send('sleep'); send('wake'); }
    }
    check(refused > 0, 'nobody turned the extra down');
  },

  'Customers say what is wrong with a bud, or that nothing is, each of them once a harvest'() {
    for (const [make, wanted, never, visits = 4] of [
      [rough, /_Bud(Leafy|Burnt)$/, /_Bud(Good|Great)$/],
      [careful, /_Bud(Good|Great)$/, /_Bud(Leafy|Loose|Burnt|Weak|Sleepy)$/],
      // Watered well and trimmed clean, but cut far too early: worth less than ordinary bud, and nobody says "wow" first.
      [() => { start(); const made = grow({ cutAt: 'early' }); check(made.story.price.worthCents < made.story.price.usualCents, 'worth less'); send(`price ${DEAR}`); return made; }, /_BudWeak$/, /_Bud(Good|Great)$/, 1],
      // (Cut late on day 6 and no later, so it is dry and sold before the landlord comes.)
      [() => { start(); return grow({ cutAt: minuteOf(6, 8) }); }, /_BudSleepy$/, /_Bud(Great|Weak|Leafy|Loose|Burnt)$/],
    ]) {
      make();
      sell({ visits, days: 8 });
      wait(60); // what they found out comes as a text
      const rows = remarks();
      const things = rows.map((row) => row.replace(/_First$/, ''));
      check(things.some((row) => wanted.test(row)) && !things.some((row) => never.test(row)), `what they said: ${rows}`);
      same(new Set(things).size, things.length, `nobody repeats themselves, in other words either: ${rows}`);
      plainOnlyOnce(rows);
    }
  },

  'The first to meet a fault says it plainly. After that, and at every later harvest, they only use their own words'() {
    const cutAtWrongHour = () => remarks().filter((row) => /_Bud(Weak|Sleepy)/.test(row));
    for (const [second, wanted] of [
      [() => grow({ cutAt: minuteOf(view.clock.day + 3, 8) }), 'Kai_BudWeak'], // too early again
      [() => grow({ cutAt: 'late' }), 'Kai_BudSleepy_First'], // a fault nobody has met yet
    ]) {
      start();
      grow({ cutAt: EARLY });
      sellTo('Nadia');
      reopen(); // with Nadia's text still on its way: that it was said is in the save
      sellTo('Kai');
      sellTo('Lenny', { fill: lightBag }); // the last buds, and somebody else's complaint comes with it
      later();
      same(cutAtWrongHour(), ['Nadia_BudWeak_First', 'Kai_BudWeak', 'Lenny_BudWeak'], 'the first harvest');
      send('sleep');
      same(view.summary.harvests.map((lines) => lines.map((line) => bare(line.row))), [['Narrator_HarvestMade', 'Narrator_HeardWeak']], 'its last lines');
      send('wake');
      second();
      sellTo('Kai');
      later();
      same(cutAtWrongHour().slice(3), [wanted], 'the second harvest');
      plainOnlyOnce(remarks());
    }
  },

  'The night counts a fault that was only ever said plainly'() {
    for (const [trim, wanted] of [['8 8', ['HarvestMade', 'HeardWeak']], ['1 8', ['HarvestMade', 'HeardLeafy', 'HeardWeak']]]) {
      start();
      grow({ cutAt: 'early', trim }); // so little that one customer takes it all
      sellTo('Lenny', { fill: lightBag });
      later();
      same(remarks().filter((row) => /Weak/.test(row)), ['Lenny_BudWeak_First'], 'all that was said about the cut');
      send('sleep');
      same(view.summary.harvests.map((lines) => lines.map((line) => bare(line.row))), [wanted.map((line) => `Narrator_${line}`)], 'the last lines');
    }
  },

  'A harvest that sells out gets its last lines at night, once'() {
    careful();
    const told = sellOut({ lastBuds: 'light' });
    same(told.length, 1, 'one harvest, told once');
    const spoken = told[0].map((line) => core.text(line));
    check(spoken.length >= 1 && spoken.length <= 3 && spoken.every((text) => text && !/[{}]/.test(text)), `the lines: ${JSON.stringify(spoken)}`);
    check(/\d/.test(spoken[0]) && !/g g/.test(spoken[0]), `the first says what it made: ${spoken[0]}`);
  },

  'It counts as sold out when what is left fills nobody\'s bag, and a page closed on that card tells it again'() {
    careful();
    const told = sellOut({ lastBuds: 'kept', close: true });
    check(harvest().grams > 0.05, `buds left over: ${harvest().grams} g`);
    same(told.length, 2, 'once, and once more because the page was closed before it was read, but not every night');
    same(told[1].map((line) => line.values), told[0].map((line) => line.values), 'the same numbers');
  },

  'A light bag gets a complaint, not praise in the same breath'() {
    careful();
    send(`price ${core.rules.price.minCents}`);
    until(() => { for (const order of view.orders.filter((entry) => entry.status === 'Texted')) send(`accept ${order.id}`); if (hour() >= 21) { send('sleep'); send('wake'); } return view.door.knocking; }, 'a knock', 6000);
    send('door open');
    const { caller } = view.door;
    const full = bag(caller.package).number;
    lightBag(caller.package);
    send(`offer ${view.bags.at(-1).number}`);
    check(cues('Cash').length === 1, 'a light bag still sells');
    until(() => [...spoken, ...view.phone.threads.flatMap((thread) => thread.entries.map((entry) => entry.line?.row))].some((row) => /_LightBag(Home)?_/.test(row)), 'the complaint', 600);
    wait(120);
    check(!remarks().some((row) => /BudGreat/.test(row)), `what they said: ${remarks()}`);
    check(view.bags.some((made) => made.number === full), 'the full bag is still there');
  },

  'Small slips that cost money are never called flawless, on time or nothing'() {
    let slips = null;
    for (const trim of ['7 8', '6 8']) { // the trim is always 8 cuts
      start();
      const { story } = grow({ trim });
      addsUp(story, trim);
      if (story.price.steps.every((step) => step.kind === 'Fine') && story.price.steps.some((step) => step.cents < 0)) { slips = story; break; }
    }
    check(slips, 'a harvest with only small slips');
    same(slips.flawless, false, 'flawless');
    check(/Small slips −\$\d/.test(priceChips(slips, core)) && !/Nothing went wrong/.test(priceChips(slips, core)), priceChips(slips, core));
    check(/Nearly (right|on time|clean)/.test(priceStack(slips, core, core.rules)), 'the step says so too');
    const { story } = careful();
    check(/Nothing went wrong/.test(priceChips(story, core)), 'and a flawless one still is');
  },

  'What you asked is what they were told, whatever the phone says by now'() {
    rough();
    send(`price ${DEAR}`);
    const [{ cue, caller }] = sell({ haggle: () => { send(`price ${DEAR + 300}`); return 'middle'; } });
    same([cue.result, cue.askCents], ['Sold', caller.askCents], 'the ask');
  },

  'Closing the page in between changes nothing about the story'() {
    rough();
    send(`price ${DEAR}`);
    for (let knocks = 0; knocks < 6 && view.door.caller?.status !== 'Haggling'; knocks += 1) { // some just pay
      if (view.door.open) send('door close');
      until(() => { for (const order of view.orders.filter((entry) => entry.status === 'Texted')) send(`accept ${order.id}`); if (hour() >= 21) { send('sleep'); send('wake'); } return view.door.knocking; }, 'a knock', 6000);
      send('door open');
      send(`offer ${bag(view.door.caller.package).number}`);
    }
    same(view.door.caller?.status, 'Haggling', 'the haggle');
    const before = JSON.stringify([view.trays, view.bags, view.door]);
    const save = core.exportSave();
    start(9);
    check(take(core.importSave(save)).ok, 'the save opens');
    same(JSON.stringify([view.trays, view.bags, view.door]) === before, true, `the same story after opening the save: ${JSON.stringify(view.door)}`);
  },

  // ---- The label on a jar

  'The stash jar has a label in Plumber\'s hand, from the first minute'() {
    start();
    const { label } = view.trays[0].story;
    same([label.hand, label.name, label.lines.map((line) => line.row)], ['Plumber', view.trays[0].product, ['Plumber_Label_Cut_01']], 'the label');
    check(core.text(label.lines[0]).length > 10, 'it can be read');
  },

  'A harvest\'s label says in your hand when it was cut, and keeps saying it'() {
    const says = ({ product, story: { label } }) => {
      const { day, minute } = view.clock;
      same([label.hand, label.name, label.lines.map((line) => line.row)], ['Player', product, ['Player_Label_Cut_01']], 'the label');
      same([label.lines[0].values.OnDay.text, label.lines[0].values.Time.minute], [String(day), minute], 'the day and the time');
      check(core.text(label.lines[0]).includes(`day ${day}`) && !/[{}]/.test(core.text(label.lines[0])), core.text(label.lines[0]));
      return JSON.stringify(label);
    };
    start();
    grow({ cutAt: EARLY, dry: false }); // the label is written at the cut
    const first = harvest();
    const label = says(first);
    hangAndDry(basket().slice(-4));
    sellTo('Nadia');
    same(cues('Priced').map((cue) => JSON.stringify(cue.story.label)), [label], 'at the door');
    sellTo('Kai'); // for the rent
    says(grow({ cutAt: minuteOf(view.clock.day + 3, 11), dry: false }));
    same(JSON.stringify(view.trays.find((tray) => tray.key === first.key).story.label), label, 'the first one, with a second beside it');
    // An hour after midnight, when the day has just changed and nobody has slept.
    start();
    for (const command of ['closet', 'soil', 'seed']) send(command);
    while (view.clock.day < 4) {
      tend({ gap: core.rules.lamp.bestGapCm, waterBelow: 0.5, waterTo: 0.85 });
      if (view.clock.day < 3 && hour() >= 21) { send('sleep'); send('wake'); } else wait(30);
    }
    until(() => hour() >= 1, 'the small hours');
    send('cut');
    wait(8);
    send('trim 8 8');
    same([view.clock.day, view.clock.hour], [4, 1], 'the small hours of day 4');
    says(harvest());
  },

  'A label never says how the bud turned out'() {
    const cutAt = minuteOf(5, 10);
    start();
    const good = grow({ cutAt }).story;
    start();
    const bad = grow({ cutAt, waterBelow: 0.1, waterTo: 0.3, trim: '2 8' }).story;
    check(bad.price.worthCents < good.price.worthCents && good.grade !== bad.grade, `${good.grade}, ${bad.grade}`);
    same(good.price.steps.map((step) => step.kind), ['Fine', 'Fine', 'Fine'], 'the careful one');
    same(bad.label, good.label, 'the label of a careless grow, cut at the same minute');
  },

  // ---- What a text is about

  'A text about a bag knows the jar it was filled from, and no other text does'() {
    const about = () => texts().filter((text) => text.about).map((text) => [text.row, text.about]);
    const heavyBag = (size, from) => {
      send(`size ${size}`);
      send(`tray ${from}`);
      while (view.scale.reading < view.scale.targetGrams + 1.2) send('add pinch');
      send('seal');
    };
    start();
    const { key } = grow({ cutAt: EARLY });
    send('stash');
    const jar = view.trays.find((tray) => tray.kind === 'stash').key;
    check(key && jar && key !== jar, `two jars: ${key}, ${jar}`);
    sellTo('Nadia', { fill: lightBag });
    same(about(), [], 'nothing yet: Nadia is still on the way home');
    later();
    sellTo('Kai', { from: jar });
    later();
    sellTo('Kai');
    later();
    same(about(), [['Nadia_LightBag', key], ['Nadia_BudWeak_First', key], ['Kai_BudUsual', jar], ['Kai_BudWeak', key]], 'which jar');
    check(texts().some((text) => text.isOrder) && texts().every((text) => Boolean(text.about) === /_(Bud|LightBag|HeavyBag)/.test(text.row)), `no other text: ${JSON.stringify(texts())}`);
    careful();
    sellTo('Kai', { fill: heavyBag });
    later();
    same(about(), [['Kai_HeavyBag', harvest().key], ['Kai_BudGreat', harvest().key]], 'a heavy bag');
  },

  'The usual: each of them says so once in a run, about a full bag from the stash jar'() {
    const usual = () => texts().filter((text) => /_BudUsual/.test(text.row)).map((text) => text.row);
    const jar = () => view.trays.find((tray) => tray.kind === 'stash').key;
    start();
    send('closet');
    send('stash');
    sellTo('Kai', { from: jar() });
    check(!usual().length && !spoken.some((row) => /_BudUsual/.test(row)), 'not at the door');
    later();
    same(usual(), ['Kai_BudUsual'], 'once Kai is home');
    reopen();
    sellTo('Kai', { from: jar() });
    later();
    same(usual(), ['Kai_BudUsual'], 'the second bag, after the page was closed');

    // So short that it shows in the hand. They say so and pay for what it weighs, and aren't put off
    // ordering, as they would be after finding it out on their own scales.
    const shows = (size, from) => lightBag(size, from, 0.9); // a quarter short
    const complaints = () => [...spoken, ...texts().map((text) => text.row)].filter((row) => /_(Light|Thin)Bag/.test(row));
    start();
    send('closet');
    send('stash');
    sellTo('Kai', { from: jar(), fill: shows, answer: 'theirs' });
    later();
    same([usual().length, complaints().length], [0, 1], 'a light bag gets the complaint alone');
    sellTo('Kai', { from: jar() });
    reopen(); // with the text still on its way
    same(usual(), [], 'still on its way');
    later();
    same(usual(), ['Kai_BudUsual'], 'the next bag, a full one');

    start();
    send('closet');
    send('stash');
    sellTo('Nadia', { from: jar() });
    sellTo('Kai', { from: jar() });
    later();
    same(usual(), ['Nadia_BudUsual', 'Kai_BudUsual'], 'each of them for themselves');
  },

  // ---- What a save keeps

  'A run goes on from its save as if the page had never closed: after a harvest, with bags sealed, with a lesson half done'() {
    const lessons = () => [view.lessons.up.map((lesson) => lesson.name), view.lessons.done];
    start();
    grow({ cutAt: EARLY });
    sameFromSave('right after a harvest', () => { sellTo('Nadia'); later(); night(); sellTo('Kai'); later(); });

    // A bag from the jar and one of your own, which is what the lesson about prices is about.
    const twoBags = () => {
      careful();
      send('stash');
      bag('Eighth', view.trays.find((tray) => tray.kind === 'stash').key);
      bag('Gram');
      same(lessons(), [['Price'], []], 'the lesson');
    };
    const firstBag = () => view.bags[0];
    twoBags();
    sameFromSave('two bags sealed', () => {
      for (const what of ['line Price', 'bud own', 'prices']) send(`saw ${what}`);
      same(lessons(), [[], ['Price']], 'learned');
      sellTo('Kai', { fill: firstBag });
      night();
    });
    twoBags();
    sellTo('Kai', { fill: firstBag }); // what is left is the second bag that was made, and the first on the table
    send('saw line Price');
    sameFromSave('a lesson read', () => {
      same(view.lessons.up, [{ name: 'Price', tray: harvest().key, shown: true }], 'the lesson is about your own bag');
      night();
      same(lessons(), [[], []], 'left alone, it goes in the morning');
    });
    twoBags();
    send('saw line Price');
    send('saw bud own');
    sameFromSave('a lesson half done', () => {
      send('saw prices');
      same(lessons(), [[], ['Price']], 'learned');
      night();
    });
  },

  'A text about a bag still knows its jar after the page was closed, on its way and once it is read'() {
    start();
    const { key } = grow({ cutAt: EARLY });
    send('stash');
    sellTo('Nadia');
    sameFromSave('a text on its way', () => {
      later();
      same(texts().filter((text) => /_Bud/.test(text.row)).map((text) => [text.row, text.about]), [['Nadia_BudWeak_First', key]], 'the text');
    });
    send('read Nadia');
    same(view.lessons.up.map((lesson) => lesson.name), ['Look'], 'the text is read, so the strip says to look at the jar');
    sameFromSave('a text read', () => {
      send('saw line Look');
      send('saw bud stash');
      same(view.lessons.done, ['Look'], 'the lesson is learned');
    });
  },

  // ---- The rules a run is played by

  'A harvest from before jars had labels has nothing written on its own, and the run goes on with everything new'() {
    reopen(UNLABELED_SAVE);
    same(core.rules.gameRules, 'GrowersCut', 'its rules');
    const old = harvest().key;
    const written = () => view.trays.map(({ story: { label } }) => [label.hand, label.lines.map((line) => bare(line.row))]);
    same(written(), [['Plumber', ['Plumber_Label_Cut']], ['Player', []]], 'the labels');
    same([view.bags.map((made) => made.from), view.lessons, texts().filter((text) => text.about).length], [[old], { up: [], done: [] }, 0], 'the bag on the table, no lesson yet, and old texts that are about nothing');
    same(remarks().filter((row) => /Weak/.test(row)), ['Kai_BudWeak'], 'what was said by then');
    sellTo('Nadia');
    later();
    same(texts().filter((text) => text.about).map((text) => [text.row, text.about]), [['Nadia_BudWeak', old]], 'the run has met this fault, so nobody says it plainly any more');
    grow({ cutAt: 'late' });
    same(written().slice(1), [['Player', []], ['Player', ['Player_Label_Cut']]], 'the next harvest has its label');
    sellTo('Kai');
    later();
    same(remarks().filter((row) => /Sleepy/.test(row)), ['Kai_BudSleepy_First'], 'a fault the run had not met');
    const before = JSON.parse(pageSees());
    reopen();
    const lostNow = unlike(before, JSON.parse(pageSees()));
    check(!lostNow, `saved again, by this page: ${lostNow}`);
  },

  'A save from before goes on by its own rules, and the next new run follows the bud'() {
    start();
    check(take(core.importSave(OLD_SAVE)).ok, 'the old save opens');
    same(core.rules.gameRules, 'VersionOne', 'its rules');
    check(view.trays.every((tray) => !tray.story) && view.bags.every((made) => !made.grade) && !view.door.caller.story && !view.door.caller.final, 'no story in it');
    forget();
    send('middle');
    same([cues('Cash').length, cues('Priced').length], [1, 0], 'a sale as it always was');
    send('sleep');
    same(view.summary.harvests ?? [], [], 'the night as it always was');
    send('wake');
    const save = core.exportSave();
    start();
    same(core.rules.gameRules, 'GrowersCut', 'a new run');
    check(take(core.importSave(save)).ok, 'and back');
    same(core.rules.gameRules, 'VersionOne', 'the old run, saved again');
    check(core.log().split('\n')[0].includes('rules=VersionOne'), `its log says so: ${core.log().split('\n')[0]}`);
  },

  'A save that can\'t be opened is refused with its reason, and the run you have goes on'() {
    // Writes over a word in a save and seals it again, as if the game had saved it like that.
    const rewrite = (save, from, to) => {
      const bytes = Buffer.from(save, 'base64url');
      const at = bytes.indexOf(from);
      check(at > 0 && from.length === to.length, `the save has ${from}`);
      bytes.write(to, at);
      bytes.writeUInt32LE(crc32(bytes.subarray(0, -4)), bytes.length - 4);
      return bytes.toString('base64url');
    };
    forget();
    take(core.newGame({ seed: 3, tester: 'P1' }));
    send('closet');
    wait(3);
    const before = JSON.stringify(view);
    // An old save that is itself in order, and holds a number no old game could have reached.
    const broken = Buffer.from(OLD_SAVE, 'base64url');
    for (let at = broken.length - 40; at > 60; at -= 1) broken[at] ^= at % 97 === 0 ? 0x80 : 0;
    broken.writeUInt32LE(crc32(broken.subarray(0, -4)), broken.length - 4);
    for (const [save, why, what] of [
      [rewrite(core.exportSave(), 'GrowersCut', 'GrowersCuX'), ['NewerSave'], 'rules this page never heard of'],
      [broken.toString('base64url'), ['BadSave', 'NewerSave'], 'an old save with nonsense in it'],
      [OLD_SAVE.slice(0, 400), ['BadSave'], 'half a save'],
    ]) {
      const reply = core.importSave(save);
      check(!reply.ok && why.includes(reply.why), `${what}: ${reply.why || 'opened'}`);
      same([core.rules.gameRules, JSON.stringify(core.tick(0).view) === before], ['GrowersCut', true], `the run you have, after ${what}`);
    }
    wait(1);
    same(view.phase, 'awake', 'and it goes on');
    // A run by the old rules, and a new one asked for with nonsense.
    check(take(core.importSave(OLD_SAVE)).ok, 'the old save opens');
    const old = JSON.stringify(view);
    const reply = core.send('new abc');
    same([reply.ok, reply.why, JSON.stringify(reply.view) === old], [false, 'BadNumber', true], 'the old run goes on');
  },
};

let failed = 0;
const chosen = Object.entries(tests).filter(([name]) => name.includes(process.argv[3] ?? ''));
for (const [name, play] of chosen) {
  try {
    play();
    console.log(`  ✓ ${name}`);
  } catch (error) {
    failed += 1;
    console.log(`  ✗ ${name}\n      ${error.message}${process.env.TRACE ? `\n${error.stack}` : ''}`);
  }
}
if (failed || chosen.length === 0) { console.log(`\n${failed} of ${chosen.length} went wrong.`); process.exit(1); }
