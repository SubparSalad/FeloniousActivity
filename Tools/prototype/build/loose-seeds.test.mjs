// Seeds that take their chances, as the game core plays them (steps P1 and P2 of
// docs/proposals/your-own-cross.md): the Sandbox's 'breeding' gives bag seed and a regular
// Afghan Kush, half of them are male, a plant shows which when it starts to flower and never
// before, and a male can be pulled. The same run number plants the same seeds, also after a reload.
//
// Usage: node loose-seeds.test.mjs <built web folder>

import { resolve } from 'node:path';
import { open } from './robot.mjs';
import { find, read } from './save-sections.mjs';

const folder = resolve(process.argv[2] || 'Saved/Prototype/web');
const check = (true_, what) => { if (!true_) throw new Error(what); };
const same = (got, want, what) => check(JSON.stringify(got) === JSON.stringify(want), `${what}: got ${JSON.stringify(got)?.slice(0, 400)}, wanted ${JSON.stringify(want)?.slice(0, 400)}`);

const CROSS_BOOK = 13;
const REGULAR = 'QuietNeighborRegular';
const NOON_DAY_3 = 2 * 1440 + 12 * 60;

async function game() {
  const call = await open(folder, 'sim.mjs', null);
  const view = {};
  const send = (line) => {
    const reply = JSON.parse(call(line));
    if (reply.view) Object.assign(view, reply.view);
    return reply;
  };
  const must = (line) => { const reply = send(line); check(reply.ok, `'${line}' was refused with ${reply.why}`); return reply; };
  const refused = (line, why) => { const reply = send(line); check(!reply.ok && reply.why === why, `'${line}' gave ${reply.ok ? 'yes' : reply.why}, wanted ${why}`); };
  const save = () => send('save').save;
  const truth = () => JSON.parse(call('truth')).plant;
  const texts = () => view.phone.threads.find((t) => t.contact === 'Plumber')?.entries.map((t) => t.line.row) || [];
  const water = () => {
    if (view.pot.soilLook !== 'pale') return;
    for (let i = 0; i < 40 && view.pot.soilWater < 0.75; i += 1) if (!send('pour 250').ok) break;
    send('pour end');
  };
  // A game day: water in the morning, then to bed.
  const day = () => {
    if (view.door.caller) send('middle');
    water();
    must('sleep');
    must('wake');
  };
  return { send, must, refused, view, save, truth, texts, water, day, rules: JSON.parse(call('rules')) };
}

// A Sandbox run on day 3 with the packet taken in, the timer on 12 and 12 and soil in the pot.
async function sandbox(seed = 7) {
  const one = await game();
  one.must(`new ${seed} T1`);
  one.must('sandbox');
  one.must('breeding');
  one.must('soil');
  one.day();
  one.day();
  while (one.view.clock.minute < NOON_DAY_3) one.must('tick 250');
  one.must('packet');
  one.must('dial 6 18');
  return one;
}

// Nothing the page is sent may say the sex until the plant has started to flower.
function quiet(one) {
  check(!('joint' in one.view.pot), 'no joint before flowering');
  const { maleFlowers, malesOpen, ...rest } = one.view.pot; // a female's broken nights have their own
  same([maleFlowers, malesOpen], [false, 0], 'nothing of males yet');
  check(!/male/i.test(JSON.stringify(rest)), 'the pot says nothing of males');
}

async function toFlower(one) {
  for (let i = 0; i < 6 && one.truth().stage !== 'Flowering'; i += 1) { quiet(one); one.day(); }
  same(one.truth().stage, 'Flowering', 'it flowers on 12 and 12');
  check(one.view.pot.joint, 'and now there is a joint to look at');
}

// ---- Only the Sandbox gives them out
const real = await game();
real.must('new 7 T1');
real.refused('breeding', 'NotSandbox');
real.refused('loose male', 'NotSandbox');
same(real.view.packets.kinds.map((k) => k.seed), ['ShortNotice'], 'a real run has none');
real.refused('joint', 'NothingPlanted');
real.refused('pull', 'NothingPlanted');

const given = await game();
same(given.rules.seeds.filter((k) => k.seed === REGULAR || k.seed === 'Bagseed').map((k) => [k.seed, k.displayName, k.flowersBy]),
  [[REGULAR, 'Afghan Kush Regular', 'light'], ['Bagseed', 'Bagseed', 'light']], 'what the loose packets say');
given.must('new 7 T1');
given.must('sandbox');
given.must('breeding');
same(given.view.packets.kinds.map((k) => [k.seed, k.left]), [['ShortNotice', 3], [REGULAR, 2], ['Bagseed', 3]], 'the gift');
given.refused('breeding', 'NoBreeding');
check(given.texts().includes('Plumber_JarSeeds_01') && given.texts().includes('Plumber_JarSeeds_02'), 'he says where they came from');

// ---- The same run number plants the same seed, also after a reload
const sexes = [];
const first = await sandbox();
const twin = await sandbox();
for (const one of [first, twin]) one.must(`seed ${REGULAR}`);
same(first.save(), twin.save(), 'two games of one run number agree');
check(find(read(first.save()), CROSS_BOOK, ''), 'the count of loose seeds is saved');
quiet(first);
await toFlower(first);
await toFlower(twin);
same(first.truth().sex, twin.truth().sex, 'the same plant');
const reloaded = await game();
reloaded.must(`resume ${first.save()}`);
same(reloaded.view.pot.joint, first.view.pot.joint, 'a reload keeps the joint');
same(reloaded.truth().sex, first.truth().sex, 'and the sex');
same(reloaded.save(), first.save(), 'and saves the same');
for (let seed = 1; seed <= 8; seed += 1) {
  const run = await sandbox(seed);
  run.must(`seed ${REGULAR}`);
  sexes.push(run.truth().sex);
}
check(sexes.includes('male') && sexes.includes('female'), `both sexes turn up: ${sexes.join(' ')}`);

// ---- A male: look, then pull him
const male = await sandbox();
male.must('loose male');
male.must(`seed ${REGULAR}`);
same(male.truth().sex, 'male', 'the Sandbox asked for one');
await toFlower(male);
same(male.view.pot.joint, { male: true, open: false, looked: false }, 'balls, still shut');
check(!male.texts().includes('Plumber_Male_02'), 'he says nothing before the look');
male.must('joint');
same(male.view.pot.joint.looked, true, 'looked');
check(male.texts().includes('Plumber_Male_02') && male.texts().includes('Plumber_Male_03'), 'now he does');
const looked = await game();
looked.must(`resume ${male.save()}`);
same(looked.view.pot.joint.looked, true, 'the look is saved');
male.must('pull');
same([male.view.pot.planted, male.view.pot.joint], [false, undefined], 'the pot is empty');
check(male.texts().includes('Plumber_Male_04') && !male.texts().includes('Plumber_Male_05'), 'he approves');

// ---- A male left in opens a day or more later, and cannot be cut
const left = await sandbox();
left.must('loose male');
left.must(`seed ${REGULAR}`);
await toFlower(left);
left.must('joint');
check(!left.view.pot.joint.open, 'a look in the morning finds him shut');
for (let i = 0; i < 6 && !left.view.pot.joint.open; i += 1) left.day();
check(left.view.pot.joint.open, 'he opens');
same([left.view.pot.budFill, left.view.pot.harvest], [0, 'no'], 'a male makes no buds');
check(left.texts().includes('Plumber_Male_05') && !left.texts().includes('Plumber_Male_04'), 'his other line');
left.refused('cut', 'IsMale');
same(left.view.pot.harvest, 'no', 'nothing to harvest');

// ---- A female is a plant like any other
const female = await sandbox();
female.must('loose female');
female.must(`seed ${REGULAR}`);
await toFlower(female);
same(female.view.pot.joint, { male: false, open: false, looked: false }, 'white hairs');
female.must('joint');
female.refused('pull', 'NotAMale');
check(!female.texts().includes('Plumber_Male_02'), 'nothing to warn about');
for (let i = 0; i < 8 && female.view.pot.harvest === 'no'; i += 1) female.day();
check(female.view.pot.harvest !== 'no', 'she ripens');

// ---- Bag seed: he says so the first time
const bag = await sandbox();
bag.must('seed Bagseed');
check(bag.texts().includes('Plumber_Seeds_01'), 'those are rumors');

console.log('Loose seeds: the gift, the same seeds on every run, ball or hair, and pulling him: all pass');
