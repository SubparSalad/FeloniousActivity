// Pollen in the closet, as the game core plays it (step P3 of docs/proposals/your-own-cross.md,
// rules 3 to 5): two pots share one air, a male left in seeds the female beside him once he
// opens, one pulled before that seeds nothing, the morning card says it once, and it all comes
// back after a reload. Only a run with loose seeds has any of it, which is a Sandbox run.
//
// Usage: node pollen.test.mjs <built web folder>
// KEEP_SAVE=1 keeps a seeded run as a saved game in old-saves, once.

import { readFileSync, writeFileSync } from 'node:fs';
import { resolve } from 'node:path';
import { open, ordinaryHour } from './robot.mjs';
import { find, read } from './save-sections.mjs';

const folder = resolve(process.argv[2] || 'Saved/Prototype/web');
const check = (true_, what) => { if (!true_) throw new Error(what); };
const same = (got, want, what) => check(JSON.stringify(got) === JSON.stringify(want), `${what}: got ${JSON.stringify(got)?.slice(0, 500)}, wanted ${JSON.stringify(want)?.slice(0, 500)}`);

const CROSS_BOOK = 13;
const REGULAR = 'QuietNeighborRegular';
const NOON_DAY_3 = 2 * 1440 + 12 * 60;
const rules = JSON.parse((await open(folder, 'sim.mjs'))('rules'));

// Rent that can be paid from the first jar, so that nothing but the grow decides how long it lasts.
async function game() {
  const call = await open(folder, 'sim.mjs', { Rent: 1 }, ordinaryHour); // the design's weights are for an ordinary seed
  const view = {};
  const cues = [];
  const send = (line) => {
    const reply = JSON.parse(call(line));
    if (reply.view) Object.assign(view, reply.view);
    cues.push(...(reply.cues || []));
    return reply;
  };
  const must = (line) => { const reply = send(line); check(reply.ok, `'${line}' was refused with ${reply.why}`); return reply; };
  const save = () => send('save').save;
  const truth = () => JSON.parse(call('truth'));
  const pot = (number) => (number === 1 && !view.pots ? view.pot : view.pots[number - 1].pot);
  return { send, must, view, cues, save, truth, pot };
}

async function resumed(save) {
  const g = await game();
  g.must(`resume ${save}`);
  return g;
}

// The robot's care: the lamp at its best height over the mother, food once her lower leaves pale,
// and water when a pot runs low.
function tend(g) {
  const mother = g.pot(1);
  if (mother.planted) {
    g.must(`lamp ${Math.round(mother.heightCm + rules.lamp.bestGapCm)}`);
    g.must('lamp end');
  }
  for (const number of [1, 2]) {
    const pot = () => g.pot(number);
    if (!pot().planted || pot().soilWater >= 0.6) continue;
    if (pot().feeding && !pot().capful && pot().yellowing > 0.05 && !['Seed', 'Seedling'].includes(pot().stage)) g.must('feed');
    for (let slices = 0; pot().soilWater < 0.75 && slices < 60; slices += 1) g.must(`pour 100 Pot${number}`);
    g.must('pour end');
  }
}

// Two pots sown the same morning, day 3 on 12 and 12: the mother's seed in Pot1, and in Pot2 a
// regular Afghan Kush of the sex asked for.
async function sown(beside = 'male', mother = 'RentParty', nightsFirst = 0) {
  const g = await game();
  for (const line of ['new 7 T1', 'sandbox', 'own Pot_11L 1', 'breeding', 'soil Pot1', 'soil Pot2']) g.must(line);
  for (let day = 0; day < 2; day += 1) { g.must('sleep'); g.must('wake'); }
  while (g.view.clock.minute < NOON_DAY_3) g.must('tick 1000');
  g.must('packet');
  g.must('dial 6 18');
  for (let day = 0; day < nightsFirst; day += 1) { g.must('sleep'); g.must('wake'); }
  g.must(`seed ${mother} Pot1`);
  if (beside) {
    g.must(`loose ${beside}`);
    g.must(`seed ${REGULAR} Pot2`);
  }
  return g;
}

// Plays on, four looks a day, until `done` says so. It is asked at every look and after every
// night, and the game is left awake. True: it was a night that did it.
function play(g, done, what) {
  for (let day = 0; day < 40; day += 1) {
    for (let look = 0; look < 3; look += 1) {
      tend(g);
      if (done(g)) return false;
      const until = g.view.clock.minute + 240;
      while (g.view.clock.minute < until && g.view.phase === 'awake') g.must('tick 1000');
    }
    tend(g);
    if (done(g)) return false;
    g.must('sleep');
    const found = done(g);
    g.must('wake');
    if (found) return true;
  }
  throw new Error(`never happened: ${what}`);
}

// Plays on until a morning card tells of pollen, and leaves it unread.
function toCard(g) {
  for (let day = 0; day < 40; day += 1) {
    tend(g);
    g.must('sleep');
    if (g.view.summary.pollen) return;
    g.must('wake');
  }
  throw new Error('no card ever told of pollen');
}

function cut(g) {
  g.must('cut Pot1');
  for (let ms = 0; ms < 60000; ms += 1000) g.must('tick 1000');
  g.must('trim 8 8');
  return g.truth().trays.at(-1).grams;
}

const ripe = (g) => { const pot = g.pot(1); return pot.loupe ? pot.cloudyShare >= 0.99 || pot.amberShare > 0 : pot.harvest === 'ready'; }; // by the loupe, not the hairs
const flowering = (g) => g.pot(2).joint !== undefined;
const seeded = (g) => g.pot(1).seeded !== undefined;
const lots = (g) => find(read(g.save()), CROSS_BOOK, '');

// ---- A male left in: nothing until he opens, then she is seeded and he is not
const left = await sown();
play(left, (g) => {
  if (!g.pot(2).joint?.open) check(!seeded(g) && !('pollen' in (g.view.summary || {})), 'nothing before he opens');
  return flowering(g);
}, 'he flowers');
same(left.pot(2).joint, { male: true, open: false, looked: false }, 'balls, still shut');
left.must('joint Pot2');
const shut = left.save();
left.cues.length = 0;
const atNight = play(left, (g) => g.pot(2).joint.open, 'he opens');
check(seeded(left), 'the hour he is open, she has his pollen');
same(left.pot(1).seeded, 'pale', 'and the seeds are young');
check(!('seeded' in left.pot(2)), 'a male has no seeds');
const puffs = left.cues.filter((cue) => cue.cue === 'Pollen');
same(puffs.map((puff) => [puff.from, puff.pots]), atNight ? [] : [['Pot2', ['Pot1']]], 'one puff, if anybody is up to see it');

// ---- The morning card says it once, also when the page was closed on it
const card = await resumed(shut);
toCard(card);
same(card.view.summary.pollen?.pots, ['Pot1'], 'the card says which pot');
same(card.view.summary.pollen.line.row, 'Narrator_Summary_Seeded_01', 'and its line');
const closed = await resumed(card.save());
check(seeded(closed), 'she is still seeded after a reload');
closed.must('sleep');
same(closed.view.summary.pollen?.pots, ['Pot1'], 'a card nobody left is said again');
closed.must('wake');
closed.must('sleep');
check(!('pollen' in closed.view.summary), 'and then never again');

// ---- A run saved with that card still to read, kept from the day pollen was built, always opens
const KEPT = new URL('./old-saves/2026-12-24-pollen.save', import.meta.url);
if (process.env.KEEP_SAVE) {
  // Sown after the first rent, so that a page with its own rent can still play two days of it.
  const later = await sown('male', 'RentParty', 5);
  toCard(later);
  writeFileSync(KEPT, `${later.save()}\n`, { flag: 'wx' }); // made once, never again
}
const old = await resumed(readFileSync(KEPT, 'utf8').trim());
same([old.pot(1).seeded, old.pot(2).joint.open], ['pale', true], 'its seeded mother and her male');
old.must('sleep');
same(old.view.summary.pollen?.pots, ['Pot1'], 'and its card still says so');
card.must('wake');
card.must('sleep');
check(!('pollen' in card.view.summary), 'once');

// ---- It survives a save and a reload, and the same hour is the same from a reload
const book = lots(left);
check(book, 'whose pollen it was is in the cross book');
const again = await resumed(left.save());
same([again.view.pots, again.save()], [left.view.pots, left.save()], 'the run opens as it was saved');
const early = await resumed(shut);
play(early, seeded, 'the pollen lands after a reload too');
const twin = await resumed(shut);
play(twin, seeded, 'and again');
same(early.save(), twin.save(), 'the same every time');

// ---- A male pulled after he opened has done his work
const late = await resumed(left.save());
late.must('pull Pot2');
check(seeded(late), 'pulling him now takes nothing back');

// ---- Seeds ripen, and she is lighter. One pulled before he opens seeds nothing.
play(left, ripe, 'she ripens beside him');
same(left.pot(1).seeded, 'dark', 'her seeds are ripe at her peak');
const withMale = cut(left);
check(!('seeded' in left.pot(1)), 'the pot is empty');

const pulled = await sown();
play(pulled, flowering, 'he flowers');
check(!pulled.pot(2).joint.open, 'still shut');
pulled.must('pull Pot2');
pulled.cues.length = 0;
play(pulled, (g) => { check(!seeded(g), 'pulled in time: never seeded'); return ripe(g); }, 'she ripens alone');
const inTime = cut(pulled);
check(!pulled.cues.some((cue) => cue.cue === 'Pollen'), 'no puff');
check(!lots(pulled)?.bytes.equals(book.bytes), 'and nothing of his is in the book');

const alone = await sown(null);
play(alone, ripe, 'she ripens with an empty pot beside her');
const clean = cut(alone);
same(inTime, clean, 'pulled in time she weighs what she would have alone');
const loss = 100 * (1 - withMale / clean);
console.log(`  Maui Wowie beside a male of the same morning: ${withMale.toFixed(2)} g against ${clean.toFixed(2)} g cut wet, ${loss.toFixed(1)}% lighter`);
check(loss >= 21 && loss <= 25, `the plan says 21 to 25% lighter, this is ${loss.toFixed(1)}%`);

// ---- A female beside her gives none
const sisters = await sown('female');
play(sisters, (g) => { check(!seeded(g) && g.pot(2).seeded === undefined, 'two females: no seeds'); return ripe(g); }, 'two sisters');

// ---- An autoflower is a flowering female too, and shows no joint for having been seeded
const auto = await sown('male', 'ShortNotice');
play(auto, seeded, 'the autoflower is seeded');
check(!('joint' in auto.pot(1)), 'her packet never offered a close look, and pollen does not start one');
const kept = await resumed(auto.save());
same(kept.view.pots, auto.view.pots, 'and it is saved');

// ---- A run without loose seeds is told none of this
const real = await game();
for (const line of ['new 7 T1', 'soil Pot1', 'seed', 'sleep']) real.must(line);
check(!('pollen' in real.view.summary) && !('seeded' in real.view.pot), 'a real run has no pollen');

console.log('Pollen in the closet: one air, pulled in time, the morning card and the reload: all pass');
