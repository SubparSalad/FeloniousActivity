// What the regulars tell about themselves (docs/story/characters.md, "How you find things out"),
// played here by the real game core and the robot: the steps come in order, one a game day, never
// with a light bag or on a first visit, never twice, also after a save and load, and a game saved
// before there was any of it opens with nothing told. It ends by printing who is on which step.
//
// Usage: node personal.test.mjs <built web folder>

import { readFileSync } from 'node:fs';
import { resolve } from 'node:path';
import { Robot, open } from './robot.mjs';

const folder = resolve(process.argv[2] || 'Saved/Prototype/web');
const check = (true_, what) => { if (!true_) throw new Error(what); };
const same = (got, want, what) => check(JSON.stringify(got) === JSON.stringify(want), `${what}: got ${JSON.stringify(got)}, wanted ${JSON.stringify(want)}`);

const table = readFileSync(new URL('../../../Data/Story/DT_Barks.csv', import.meta.url), 'utf8');
const moments = new Map([...table.matchAll(/^(\w+_PersonalRare_\d+),\w+,PersonalRare_(\w+),/gm)].map((found) => [found[1], found[2]]));
// The moments that the clock alone decides, so the test can tell when one was due.
const BY_THE_CLOCK = { RecordPlaying: (hour) => hour >= 18 && hour < 22, LateNight: (hour) => hour >= 21 || hour < 7 };
// The table's order is the order they open up in: a line that waits for its moment waits for the steps above it too.
const order = [...table.matchAll(/^(\w+)_(?:Personal|PersonalRare)_\d+(?=,)/gm)].map((found) => found[0]);
const stepsAbove = (row) => order.slice(0, order.indexOf(row)).filter((other) => other.startsWith(`${row.split('_')[0]}_Personal_`));
const PERSONAL = /^([A-Za-z]+)_(Personal|PersonalRare)_(\d+)$/;

// A game that is watched: every line about somebody is checked the moment it is said.
async function watched() {
  const raw = await open(folder, 'sim.mjs', null);
  const seen = { said: [], sales: 0 };
  const view = {};
  const told = () => Object.fromEntries(JSON.parse(raw('truth')).regulars.map((who) => [who.customer, who]));
  const call = (line) => {
    const answer = raw(line);
    const reply = JSON.parse(answer);
    Object.assign(view, reply.view);
    if (/^(new|resume) /.test(line)) return answer;
    const cues = reply.cues || [];
    const cash = cues.findIndex((cue) => cue.cue === 'Cash');
    if (cash >= 0) seen.sales += 1;
    cues.forEach((cue, at) => {
      const found = cue.cue === 'Say' && PERSONAL.exec(cue.line.row);
      if (!found) return;
      const [row, who, kind] = found;
      const { day, hour } = view.clock;
      const thanked = cues.findIndex((other) => other.cue === 'Say' && /_(Thanks|MetInMiddle|HeldPays|GotDiscount|Bud\w+)_/.test(other.line.row));
      check(cue.where === 'door', `${row}: said at the door`);
      check(cash >= 0 && thanked >= 0 && thanked < at, `${row}: after the thanks or a word about the bud`);
      check(!cues.some((other) => other.cue === 'Say' && other.line.row.includes('_LightBag_')), `${row}: after a light bag`);
      check(!seen.said.some((before) => before.row === row), `${row}: said a second time, on day ${day}`);
      check(!seen.said.some((before) => before.day === day), `${row}: the second one on day ${day}`);
      check(told()[who].visits > 1, `${row}: on a first visit`);
      if (kind === 'Personal') {
        const due = [...moments].find(([rare, when]) => rare.startsWith(`${who}_`) && BY_THE_CLOCK[when]?.(hour)
          && order.indexOf(rare) < order.indexOf(row) && !seen.said.some((before) => before.row === rare));
        check(!due, `${row} at ${hour}:00, when ${due?.[0]} was due`);
      } else {
        check(moments.has(row) && (BY_THE_CLOCK[moments.get(row)]?.(hour) ?? true), `${row}: not its moment at ${hour}:00`);
        const early = stepsAbove(row).find((step) => !seen.said.some((before) => before.row === step));
        check(!early, `${row}: said before ${early}`);
      }
      seen.said.push({ row, who, kind, day });
    });
    return answer;
  };
  return { call, seen, told, view };
}

// The steps of each person, as said, have to be 1, 2, 3 and so on.
function inOrder(said) {
  for (const who of new Set(said.map((line) => line.who))) {
    const steps = said.filter((line) => line.who === who && line.kind === 'Personal').map((line) => Number(line.row.slice(-2)));
    same(steps, steps.map((_, index) => index + 1), `${who}'s steps`);
  }
}

const everyOtherMorning = (days) => Array.from({ length: days / 2 }, (_, index) => 2 * index + 2);

async function weeks(seed, days, style = {}, reopen = []) {
  const game = await watched();
  const robot = new Robot(game.call, { style: 'Careful', seed, days, reopen });
  robot.style = { ...robot.style, ...style };
  robot.play();
  return { ...game, robot };
}

const tests = {
  async 'Steps come in order, one a day, and none is said twice through saves and loads'() {
    const moment = new Set();
    for (const seed of [1, 2, 3, 4]) {
      const { seen } = await weeks(seed, 30, {}, everyOtherMorning(30));
      inOrder(seen.said);
      check(seen.said.length >= 5, `seed ${seed}: only ${seen.said.length} lines in ${seen.sales} sales`);
      seen.said.filter((line) => line.kind === 'PersonalRare').forEach((line) => moment.add(moments.get(line.row)));
    }
    check(moment.size >= 2, `lines that wait for a moment came for ${[...moment]} only`);
  },

  async 'Loading a save brings back exactly who is on which step'() {
    const { call, seen, told } = await weeks(1, 14);
    check(seen.said.length > 0, 'something was told');
    const before = told();
    call(`resume ${JSON.parse(call('save')).save}`);
    same(told(), before, 'after loading');
  },

  async 'A light bag gets nobody to open up, and fair ones start at the first step'() {
    const light = await weeks(1, 16, { offBy: -0.6 });
    check(light.seen.sales > 4, `only ${light.seen.sales} light bags sold`);
    same(light.seen.said, [], 'lines after light bags');
    light.robot.style.offBy = 0;
    while (light.robot.view.phase !== 'evicted' && light.robot.view.clock.day <= 30) light.robot.day();
    check(light.seen.said.length > 0, 'fair bags, and still nothing');
    inOrder(light.seen.said);
  },

  async 'A game saved before anybody told anything opens with nothing told, and goes on'() {
    const game = await watched();
    const save = readFileSync(new URL('./old-saves/2026-12-23-before-personal-lines.save', import.meta.url), 'utf8').trim();
    const robot = new Robot(game.call, { style: 'Careful', seed: 7, days: 30, reopen: [] });
    robot.ask('rules');
    const reply = robot.send(`resume ${save}`);
    check(reply.ok, `the old save should open: ${reply.why}`);
    same(Object.values(game.told()).map((who) => who.told), [[], [], []], 'told so far');
    while (robot.view.phase !== 'evicted' && robot.view.clock.day <= 30) robot.day();
    check(game.seen.said.length > 0, 'somebody opens up');
    inOrder(game.seen.said);
    console.log('    who is on which step after it:');
    for (const who of Object.values(game.told())) {
      console.log(`      ${who.customer}: ${who.stepsTold} of ${who.steps} steps, next ${who.nextStep || 'nothing'}; told ${who.told.join(', ') || 'nothing'}`);
    }
  },
};

let failed = 0;
console.log('What people tell you:');
for (const [name, test] of Object.entries(tests)) {
  try {
    await test();
    console.log(`  ✓ ${name}`);
  } catch (error) {
    console.log(`  ✗ ${name}: ${error.message}`);
    failed += 1;
  }
}
process.exit(failed ? 1 : 0);
