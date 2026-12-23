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

// ---- A pair of hands

let view = null;
let heard = []; // every cue since the run or the last forget()
let spoken = []; // every line somebody said or thought since the run began

const check = (isTrue, what) => { if (!isTrue) throw new Error(what); };
const same = (got, wanted, what) => check(JSON.stringify(got) === JSON.stringify(wanted), `${what}: ${JSON.stringify(got)}, not ${JSON.stringify(wanted)}`);
const take = (reply) => {
  view = reply.view;
  heard.push(...reply.cues);
  spoken.push(...reply.cues.filter((cue) => cue.cue === 'Say').map((cue) => cue.line.row));
  return reply;
};
const forget = () => { heard = []; };
const cues = (name) => heard.filter((cue) => cue.cue === name);
const send = (command) => { const reply = take(core.send(command)); check(reply.ok, `"${command}" was refused: ${reply.why}`); };
const wait = (seconds) => { for (let i = 0; i < seconds; i += 1) take(core.tick(1000)); };
const hour = () => view.clock.hour + view.clock.minuteOfHour / 60;
function until(done, what, mostSeconds = 2400) {
  for (let i = 0; i < mostSeconds && !done(); i += 1) take(core.tick(1000));
  check(done(), `waited ${mostSeconds} seconds for ${what}`);
}

// The game's own pace, with enough of a purse to live on while the plant grows.
const start = (seed = 3) => { forget(); spoken = []; take(core.newGame({ seed, tester: 'P1', numbers: { Rent: 100 } })); };
const harvest = () => view.trays.find((tray) => tray.kind === 'harvest');
const lost = (story, cause) => story.price.steps.find((step) => step.cause === cause);
// What customers said at the door and texted later about the bud, such as Kai_BudLeafy.
const remarks = () => [...spoken, ...view.phone.threads.flatMap((thread) => thread.entries.map((entry) => entry.line.row))]
  .filter((row) => /_Bud(Leafy|Loose|Burnt|Good|Weak|Sleepy|Great)_/.test(row)).map((row) => row.replace(/_\d+$/, ''));

// Grows one plant and cuts it. care: how far under the lamp, how wet, when to cut, how clean.
function grow({ gap = core.rules.lamp.bestGapCm, waterBelow = 0.5, waterTo = 0.85, wet = false, cutAt = 'ready', trim = '8 8' } = {}) {
  for (const command of ['closet', 'soil', 'seed']) send(command);
  let lateDays = 0;
  const isTime = () => (cutAt === 'early' ? view.clock.day >= 3 && hour() > 14 : cutAt === 'late' ? lateDays > 1 : view.pot.harvest !== 'early');
  for (let days = 0; days < 12; days += 1) {
    while (hour() < 21) {
      send(`lamp ${(view.pot.heightCm + gap).toFixed(1)}`);
      send('lamp end');
      if (view.pot.soilWater < waterBelow) {
        for (let i = 0; i < 40 && (wet || view.pot.soilWater < waterTo); i += 1) { send('pour 250'); take(core.tick(250)); }
        send('pour end');
      }
      if (!view.can.cut && isTime()) {
        send('cut');
        wait(8);
        send(`trim ${trim}`);
        return harvest();
      }
      const before = hour();
      until(() => hour() >= before + 1 || hour() < before || view.phase !== 'awake', 'an hour');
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
const careless = () => { start(); return grow({ waterBelow: 0.1, waterTo: 0.3, cutAt: 'early', trim: '2 8' }); };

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

// Fills the pan with this many grams of the harvest, and seals the bag.
function bag(size) {
  send(`size ${size}`);
  send(`tray ${harvest().key}`);
  for (let i = 0; i < 400; i += 1) {
    const short = view.scale.targetGrams - view.scale.reading;
    if (Math.abs(short) < core.rules.scale.stepGrams / 2) break;
    const much = Math.abs(short);
    send(`${short > 0 ? 'add' : 'take'} ${much > 2 ? 'handful' : much > 0.45 ? 'pinch' : 'crumb'}`);
  }
  send('seal');
  if (view.naming.open) send('name House Blend');
  return view.bags.at(-1);
}

// Sells the harvest until it runs out, the bed takes over or enough customers came. haggle picks
// an answer to an offer. told is called on every Priced cue.
function sell({ haggle = () => 'middle', visits = 1, days = 6 } = {}) {
  const priced = [];
  for (let day = 0; day < days && priced.length < visits; day += 1) {
    while (view.phase === 'awake' && hour() < 22 && priced.length < visits) {
      for (const order of view.orders.filter((entry) => entry.status === 'Texted')) send(`accept ${order.id}`);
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
function lightBag(size) {
  send(`size ${size}`);
  send(`tray ${harvest().key}`);
  for (let i = 0; i < 400; i += 1) {
    const short = view.scale.targetGrams - view.scale.reading;
    if (Math.abs(short - 0.7) < 0.1 || !take(core.send(`${short > 0.7 ? 'add' : 'take'} ${Math.abs(short - 0.7) > 2 ? 'handful' : Math.abs(short - 0.7) > 0.45 ? 'pinch' : 'crumb'}`)).ok) break;
  }
  return take(core.send('seal')).ok;
}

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
      [{ waterBelow: 0.95, wet: true }, 'Grow', 'Soaked'],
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
    const [{ cue, caller }] = sell({ haggle: (at) => (at.final ? 'hold' : 'middle') });
    same([caller.final, caller.middleCents], [true, caller.offerCents], 'they named their price once');
    check(caller.offerCents < caller.askCents, 'below what you asked');
    same([cue.result, cue.askCents], ['WalkedAway', caller.askCents], 'holding out');
    addsUp(cue.story, 'the one that got away');
    rough();
    send(`price ${DEAR}`);
    const [sold] = sell({ haggle: () => 'middle' });
    same([sold.cue.result, sold.cue.paidCents], ['Sold', sold.caller.offerCents], 'taking the last offer');
  },

  'Customers say what is wrong with a bud, or that nothing is, each of them once a harvest'() {
    for (const [make, wanted, never, visits = 4] of [
      [rough, /_Bud(Leafy|Burnt)$/, /_Bud(Good|Great)$/],
      [careful, /_Bud(Good|Great)$/, /_Bud(Leafy|Loose|Burnt|Weak|Sleepy)$/],
      // Watered well and trimmed clean, but cut far too early: worth less than ordinary bud, and nobody says "wow" first.
      [() => { start(); const made = grow({ cutAt: 'early' }); check(made.story.price.worthCents < made.story.price.usualCents, 'worth less'); send(`price ${DEAR}`); return made; }, /_BudWeak$/, /_Bud(Good|Great)$/, 1],
      [() => { start(); return grow({ cutAt: 'late' }); }, /_BudSleepy$/, /_Bud(Great|Weak|Leafy|Loose|Burnt)$/],
    ]) {
      make();
      sell({ visits, days: 8 });
      wait(60); // what they found out comes as a text
      const rows = remarks();
      check(rows.some((row) => wanted.test(row)) && !rows.some((row) => never.test(row)), `what they said: ${rows}`);
      same(new Set(rows).size, rows.length, `nobody repeats themselves: ${rows}`);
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
    until(() => [...spoken, ...view.phone.threads.flatMap((thread) => thread.entries.map((entry) => entry.line?.row))].some((row) => /_LightBag_/.test(row)), 'the complaint', 600);
    wait(120);
    check(!remarks().some((row) => /BudGreat/.test(row)), `what they said: ${remarks()}`);
    check(view.bags.some((made) => made.number === full), 'the full bag is still there');
  },

  'Small slips that cost money are never called flawless, on time or nothing'() {
    let slips = null;
    for (const trim of ['7 8', '15 16', '14 16', '6 8']) {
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
    until(() => { for (const order of view.orders.filter((entry) => entry.status === 'Texted')) send(`accept ${order.id}`); if (hour() >= 21) { send('sleep'); send('wake'); } return view.door.knocking; }, 'a knock', 6000);
    send('door open');
    send(`offer ${bag(view.door.caller.package).number}`);
    same(view.door.caller.status, 'Haggling', 'the haggle');
    const before = JSON.stringify([view.trays, view.bags, view.door]);
    const save = core.exportSave();
    start(9);
    check(take(core.importSave(save)).ok, 'the save opens');
    same(JSON.stringify([view.trays, view.bags, view.door]) === before, true, `the same story after opening the save: ${JSON.stringify(view.door)}`);
  },

  // ---- The rules a run is played by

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
