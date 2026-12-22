// Checks the words and the marks of the page that walks through a sitting (walk.js), without a browser.
//
// First on short sittings written here by hand, where the right answer is known. Then on every steps
// file it is given: time only goes forward, every kind of line the game writes has words of its own, and
// each long stretch with nothing done is told and marked as Tools/playtest/marks.csv says.
//
// Tools/test-prototype.sh runs it. By hand, on a folder made by Tools/build-prototype.sh:
//   node Tools/playtest/walk/walk.test.mjs Saved/Prototype/web [steps.json ...]
// A steps file is what replay-session prints for: --steps F1.log

import { readFileSync } from 'node:fs';
import { basename, resolve } from 'node:path';
import { pathToFileURL } from 'node:url';

const { momentsOf, plantWords, stopwatch, clock, MARKS } = await import(pathToFileURL(`${resolve(process.argv[2] || 'Saved/Prototype/web')}/walk.js`));

const check = (isTrue, what) => { if (!isTrue) throw new Error(what); };
const same = (got, wanted, what) => check(JSON.stringify(got) === JSON.stringify(wanted), `${what}: ${JSON.stringify(got)}, not ${JSON.stringify(wanted)}`);

// ---- A sitting by hand

const MORNING = 420; // 7:00 AM on day 1
const POT = { key: 'Pot1', planted: true, stage: 'seedling', heightCm: 3, water: 0.5, dry: false, soaked: false, droop: 0, yellowing: 0, tipBurn: 0, legginess: 0.5 };
const step = (ms, by, what, details, now) => ({ ms, minute: MORNING + Math.floor(ms / 625), by, what, ...(details && { with: details }), ...(now && { now }) });

function sitting(steps, more = {}) {
  return {
    version: 1, played: true, tester: 'T1', build: 'test', selling: true, cutOff: false, lines: steps.length, differences: 0, differs: [], problems: [],
    names: { people: { Lenny: 'Lenny', Kai: 'Kai' }, packages: { Quarter: 'a quarter' }, strains: {}, bills: { Rent: 'Rent' } }, sizes: { 7: 'Quarter' }, firsts: [],
    marks: { Needed: { show: 20000, mark: 60000 }, Waiting: { show: 30000, mark: 120000 }, Quiet: { show: 20000, mark: 120000 } },
    stretches: [], steps: [step(0, 0, 'Session.Started', { tester: 'T1' }, { pots: [POT], orders: [], cash: 6000, price: 1000, bags: [], trays: [], scales: [] }), ...steps], ...more,
  };
}
const titles = (moments) => moments.map((moment) => moment.title);
const find = (moments, title) => {
  const found = moments.find((moment) => moment.title === title);
  check(found, `no moment says "${title}". There are: ${titles(moments).join(' / ')}`);
  return found;
};

const checks = {
  'times and clocks read as a person says them': () => {
    same([stopwatch(0), stopwatch(61499), stopwatch(3600000)], ['0:00', '1:01', '60:00'], 'real time');
    same([clock(0), clock(720), clock(1439), clock(1440 + 425)], ['12:00 AM', '12:00 PM', '11:59 PM', '7:05 AM'], 'the clock');
  },
  'a long time with a text unanswered is marked stuck, a short one is only told, and a shorter one is left out': () => {
    const texted = step(10000, 0, 'Order.Requested', { order: '1', customer: 'Lenny', package: 'Quarter', visit: '1260' });
    const gap = (to) => sitting([texted, step(to, 1, 'Order.Answered', { order: '1', accept: 'yes' })],
      { stretches: [{ what: 'Needed', from: 10000, to, needs: [{ need: 'Text', since: 10000, order: 1 }] }] });
    const long = find(momentsOf(gap(100000)), 'Nothing done for 1:30');
    same([long.marks, long.lines, long.fromMs, long.ms], [['stuck'], ['Lenny\'s text had no answer.'], 10000, 100000], 'the long gap');
    same(find(momentsOf(gap(50000)), 'Nothing done for 0:40').marks, [], 'the short gap');
    same(titles(momentsOf(gap(25000))), ['The sitting starts', 'Lenny texted', 'Said yes to Lenny'], 'the shorter gap');
  },
  'waiting for a knock and having nothing to do are marked idle, not stuck': () => {
    const order = { id: 1, customer: 'Lenny', package: 'Quarter', visit: 1260, status: 'Accepted' };
    const moments = momentsOf(sitting([step(1000, 0, 'Teach.Nudge.Played', { nudge: 'SkipQuiet' }, { orders: [order] }), step(140000, 1, 'Grow.Plant.Checked', { pot: 'Pot1' }),
      step(300000, 0, 'Visitor.Arrived', { order: '1', customer: 'Lenny', package: 'Quarter' })],
    { stretches: [{ what: 'Waiting', from: 5000, to: 135000 }, { what: 'Quiet', from: 135000, to: 300000 }] }));
    const waited = find(moments, 'Waited 2:10 for a knock');
    same([waited.marks, waited.lines], [['idle'], ['Lenny was due at 9:00 PM. Nothing else needed doing.']], 'the wait');
    same(find(moments, 'Nothing to do for 2:45').marks, ['idle'], 'the quiet');
    same(find(moments, 'Nothing to do for 2:45').lines, ['No text, no order, and nothing to do in the pot.', 'They looked at the plant meanwhile.'], 'the look during it');
  },
  'having nothing to do doesn\'t call a plant fine that isn\'t': () => {
    const quiet = (pot) => find(momentsOf(sitting([step(100, 1, 'Room.Closet.Opened', undefined, { pots: [{ ...POT, ...pot }] }), step(60000, 1, 'Grow.Pot.Cleared')],
      { stretches: [{ what: 'Quiet', from: 10000, to: 60000 }] })), 'Nothing to do for 0:50').lines.slice(1);
    same(quiet({}), [], 'a healthy plant');
    same(quiet({ soaked: true, droop: 0.4, legginess: 0.8 }), ['The plant had hanging leaves and a long, thin stem.', 'The soil was soaked.'], 'one in trouble');
  },
  'a hint for somebody stuck is marked, and a hint that only offers the bed isn\'t': () => {
    const moments = momentsOf(sitting([step(60000, 0, 'Teach.Nudge.Played', { nudge: 'FirstWatering' }), step(90000, 0, 'Teach.Nudge.Played', { nudge: 'GoToBed' })]));
    same(find(moments, 'The game hinted to water the plant').marks, ['hint'], 'the hint');
    same(find(moments, 'The game hinted that it was time for bed').marks, [], 'the bed');
  },
  'a sale tells what the player did and what came of it, and a lost one is marked': () => {
    const sale = (last) => momentsOf(sitting([step(1000, 0, 'Order.Requested', { order: '1', customer: 'Kai', package: 'Quarter', visit: '900' }),
      step(2000, 0, 'Visitor.Arrived', { order: '1', customer: 'Kai', package: 'Quarter' }), step(5000, 1, 'Visitor.Answered', { order: '1' }),
      step(9000, 1, 'Sale.Haggle.Answered', { order: '1', answer: 'hold' }), last]));
    const paid = find(sale(step(9000, 0, 'Sale.Completed', { order: '1', customer: 'Kai', package: 'Quarter', cents: '7000', grams: '7.02' })), 'Kai paid $70');
    same([paid.sort, paid.lines, paid.marks], ['did', ['Held the price.', 'For a quarter, 7.02 g.'], []], 'the sale');
    same(find(sale(step(9000, 0, 'Sale.Lost', { order: '1' })), 'Kai walked away').marks, ['lost'], 'the lost sale');
    same(find(sale(step(9000, 0, 'Visitor.Left', { order: '1' })), 'Kai left with nothing').marks, ['lost'], 'somebody who left');
  },
  'somebody whose door was already open when the sitting began didn\'t give up knocking': () => {
    const left = (opened, ...before) => {
      const open = { id: 1, customer: 'Kai', package: 'Quarter', visit: 900, status: 'AtDoor', opened };
      const data = sitting([...before, step(9000, 0, 'Visitor.Left', { order: '1' })]);
      data.steps[0].now.orders = [open];
      return momentsOf(data).at(-1).title;
    };
    same([left(true), left(false)], ['Kai left with nothing', 'Kai gave up knocking'], 'from the save');
    same(left(false, step(9000, 1, 'Visitor.SentAway', { order: '1' })), 'Kai left with nothing', 'sent away');
  },
  'the grabs and the bag they made are one moment': () => {
    const scales = (shows) => ({ scales: [{ key: 'Scale', shows, grams: shows }] });
    const bag = { number: 1, target: 7, grams: 6.81, verdict: 'light' };
    const moments = momentsOf(sitting([step(1000, 1, 'Craft.Scale.Added', { grab: 'handful' }, scales(6)), step(3000, 1, 'Craft.Scale.Added', { grab: 'pinch' }, scales(6.9)),
      step(4000, 1, 'Craft.Scale.Taken', { grab: 'crumb' }, scales(6.8)), step(9000, 1, 'Craft.Bag.Sealed', { bag: '1', target: '7', shown: '6.8', grams: '6.81' }, { ...scales(0), bags: [bag] })]));
    same(titles(moments), ['The sitting starts', 'Sealed a bag: a quarter'], 'the moments');
    same(moments[1].lines, ['3 grabs, 0:08 from the first one to the seal.', 'The scale said 6.8 g. It really holds 6.81 g, so it\'s light.'], 'the bag');
  },
  'a night is one moment, with what happened during it': () => {
    const later = { ...POT, water: 0.31, stage: 'vegetative' };
    const moments = momentsOf(sitting([step(1000, 1, 'Time.Sleep.Started'), step(1000, 0, 'Grow.Plant.StageChanged', { stage: 'vegetative' }, { pots: [later] }),
      { ...step(1000, 0, 'Time.Sleep.Ended'), minute: 1860 }]));
    const night = find(moments, 'Went to bed');
    same([night.sort, night.lines.slice(1)], ['night', ['The plant is growing leaves.', 'Overnight the pot went from 50% to 31% full.', 'Up on day 2, 7:00 AM.']], 'the night');
    same(moments.length, 2, 'moments');
  },
  'a first past its worry is late, unless the sitting goes on from a save': () => {
    const watered = step(200000, 1, 'Grow.Plant.Watered', { pot: 'Pot1' });
    const firsts = [{ step: 'FirstWater', name: 'First watering', ms: 200000, day: 1, target: 90000, worry: 120000, byDay: 0, late: true }];
    const fresh = find(momentsOf(sitting([watered], { firsts })), 'Watered the plant');
    same([fresh.marks, fresh.lines.at(-1)], [['late'], 'First watering: 3:20 in, on day 1. The target is 1:30, and past 2:00 is a worry.'], 'a new run');
    const resumed = sitting([watered], { firsts });
    for (const one of resumed.steps) one.minute += 2 * 1440;
    same(find(momentsOf(resumed), 'Watered the plant').marks, [], 'a run carried on from day 3');
  },
  'after the replay and the game part ways, every moment says so': () => {
    const moments = momentsOf(sitting([step(1000, 1, 'Grow.Plant.Watered', { pot: 'Pot1' }), { ...step(60000, 1, 'Grow.Pot.Cleared'), parted: true }, step(90000, 1, 'Room.Closet.Opened')]));
    same(moments.map((moment) => moment.unsure === true), [false, false, true, true], 'unsure');
  },
  'lines it doesn\'t know, with parts missing or in the wrong order, are told and break nothing': () => {
    const kinds = ['Grow.Plant.Watered', 'Grow.Lamp.Set', 'Craft.Bag.Sealed', 'Craft.Scale.Taken', 'Order.Requested', 'Order.Answered', 'Sale.Bag.Offered', 'Sale.Countered', 'Sale.Completed',
      'Sale.Price.Set', 'Visitor.Left', 'Rent.Paid', 'Rent.Missed', 'Teach.Nudge.Played', 'Time.Sleep.Ended', 'Grow.Plant.Harvested', 'Grow.Plant.StageChanged', 'Room.Lava.Lamp.Switched'];
    for (const by of [0, 1]) {
      for (const details of [undefined, { order: '__proto__', customer: 'constructor', nudge: 'toString', stage: 'constructor', target: '__proto__', cents: 'x', grams: '' }]) {
        const moments = momentsOf(sitting(kinds.map((what, at) => step(1000 * (kinds.length - at), by, what, details))));
        fit(moments);
        check(moments.some((moment) => /Room\.Lava\.Lamp\.Switched/.test(`${moment.title} ${moment.lines.join(' ')}`)), 'the unknown line is still told');
      }
    }
    same(momentsOf(sitting([step(1000, 3, 'Room.Closet.Opened')]))[1].who, 'Player 3', 'who did it, when there are several');
  },
  'the plant is described by what can be seen': () => {
    same(plantWords({ ...POT, stage: 'flowering', droop: 0.4, tipBurn: 0.3, dry: true }), 'The plant is flowering, with hanging leaves and burnt tips. The soil is pale and dry.', 'a plant in trouble');
    same(plantWords(POT), 'The plant is a seedling. The soil is dark and damp.', 'a healthy one');
    same(plantWords(undefined), 'An empty pot.', 'no plant');
  },
};

// What has to hold for any sitting at all.
function fit(moments) {
  let before = 0;
  for (const moment of moments) {
    check(moment.ms >= before, `"${moment.title}" at ${stopwatch(moment.ms)} comes after ${stopwatch(before)}`);
    check(moment.title && !/NaN|undefined|null|\[object|native code/.test(`${moment.title} ${moment.lines.join(' ')}`), `odd words: ${moment.title} | ${moment.lines.join(' | ')}`);
    check(moment.marks.every((kind) => MARKS[kind]), `an unknown mark: ${moment.marks}`);
    before = moment.ms;
  }
}

function whole(data) {
  check(data.played && data.steps.length > 1, 'this log can\'t be played');
  const moments = momentsOf(data);
  fit(moments);
  for (const moment of moments) check(!/^[A-Z]\w*\.[A-Z]/.test(moment.title), `"${moment.title}" has no words of its own yet`);
  const gaps = moments.filter((moment) => moment.sort === 'gap');
  const long = data.stretches.filter((one) => data.marks[one.what] && one.to - one.from >= data.marks[one.what].show);
  same(gaps.map((gap) => [gap.fromMs, gap.ms]), long.map((one) => [one.from, one.to]), 'the stretches with nothing done');
  same(gaps.filter((gap) => gap.marks.length > 0).length, long.filter((one) => one.to - one.from >= data.marks[one.what].mark).length, 'the marked ones');
  const now = Object.assign({}, ...data.steps.map((one) => one.now));
  same(moments.at(-1).now.cash, now.cash, 'the cash at the end');
  return `${data.steps.length} lines, ${moments.length} moments, ${moments.filter((moment) => moment.marks.length > 0).length} marked`;
}

// ---- All of them

let failed = 0;
function run(name, test) {
  try {
    const note = test();
    console.log(`  ✓ ${name}${note ? `: ${note}` : ''}`);
  } catch (error) {
    failed += 1;
    console.log(`  ✗ ${name}\n      ${error.message}${process.env.TRACE ? `\n${error.stack}` : ''}`);
  }
}
for (const [name, test] of Object.entries(checks)) run(name, test);
for (const file of process.argv.slice(3)) run(basename(file), () => whole(JSON.parse(readFileSync(file, 'utf8'))));
if (failed) console.log(`\n${failed} went wrong.`);
process.exit(failed ? 1 : 0);
