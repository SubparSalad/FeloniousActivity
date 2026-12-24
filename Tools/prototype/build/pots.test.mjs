// Two and three pots, one and two lamps, as the game core plays them (docs/proposals/lamps-and-gear.md,
// step 5): the Sandbox hands out the gear, every command can name its pot or lamp, a run saved in the
// middle of a grow opens with every plant as it was, and the harvests are the design page's table.
//
// Usage: node pots.test.mjs <built web folder>

import { resolve } from 'node:path';
import { open, ordinaryHour } from './robot.mjs';
import { readFileSync, writeFileSync } from 'node:fs';
import { join } from 'node:path';
import { pathToFileURL } from 'node:url';
const load = (file) => import(pathToFileURL(join(folder, file)));
import { read, write, find } from './save-sections.mjs';

const folder = resolve(process.argv[2] || 'Saved/Prototype/web');
const check = (true_, what) => { if (!true_) throw new Error(what); };
const same = (got, want, what) => check(JSON.stringify(got) === JSON.stringify(want), `${what}: got ${JSON.stringify(got)?.slice(0, 500)}, wanted ${JSON.stringify(want)?.slice(0, 500)}`);

const PLANT = 10;
const LAMPS = 15;

// A game with rent that can be paid from the first jar, so that nothing but the grow decides how long it lasts.
async function game(changes = { Rent: 1 }) {
  // The design's weights are for an ordinary seed. null is the game's own tables, which a log's replay reads.
  const call = await open(folder, 'sim.mjs', changes, changes && ordinaryHour);
  const view = {};
  const send = (line) => {
    const reply = JSON.parse(call(line));
    if (reply.view) Object.assign(view, reply.view);
    return reply;
  };
  const must = (line) => { const reply = send(line); check(reply.ok, `'${line}' was refused with ${reply.why}`); return reply; };
  const refused = (line, why) => { const reply = send(line); check(!reply.ok && reply.why === why, `'${line}' gave ${reply.ok ? 'yes' : reply.why}, wanted ${why}`); };
  return { view, send, must, refused, save: () => send('save').save };
}

const potsOf = (g) => g.view.pots ?? [{ key: 'Pot1', pot: g.view.pot, can: g.view.can }];
const lampsOf = (g) => g.view.lamps ?? [{ key: 'Lamp1', heightCm: g.view.lamp.heightCm }];

// The robot's care, pot by pot: the lamps at their best height over the tallest plant, food once the
// lower leaves pale, water when it runs low.
function tend(g, rules) {
  const tallest = Math.max(...potsOf(g).map(({ pot }) => (pot.planted ? pot.heightCm : 0)));
  const wanted = Math.round(tallest + rules.lamp.bestGapCm);
  for (const { key } of lampsOf(g)) {
    g.must(`lamp ${wanted} ${key}`);
    g.must('lamp end');
  }
  for (const { key } of potsOf(g)) {
    const pot = () => potsOf(g).find((each) => each.key === key).pot;
    if (!pot().planted || pot().soilWater >= 0.6) continue;
    if (pot().feeding && !pot().capful && pot().yellowing > 0.05 && !['Seed', 'Seedling'].includes(pot().stage)) g.must('feed');
    for (let slices = 0; pot().soilWater < 0.75 && slices < 60; slices += 1) g.must(`pour 100 ${key}`);
    g.must('pour end');
  }
}

// Grows every pot from seed to ripe and cuts it. Returns the dry grams each gave, by pot.
function grow(g, rules) {
  const grams = {};
  for (let day = 0; day < 60 && Object.keys(grams).length < potsOf(g).length; day += 1) {
    tend(g, rules);
    for (const { key, pot } of potsOf(g)) {
      if (pot.planted && (pot.loupe ? pot.cloudyShare >= 0.99 || pot.amberShare > 0 : pot.harvest === 'ready')) { // by the loupe
        g.must(`cut ${key}`);
        for (let ms = 0; ms < 60000; ms += 250) g.must('tick 250');
        g.must('trim 8 8');
        grams[key] = g.send('truth').trays.at(-1).grams;
      }
    }
    // The day goes by, with a look at the soil every four hours: more light is a thirstier plant.
    for (let look = 0; look < 3; look += 1) {
      const until = g.view.clock.minute + 240;
      while (g.view.clock.minute < until && g.view.phase === 'awake') g.must('tick 250');
      tend(g, rules);
    }
    g.must('sleep');
    g.must('wake');
  }
  same(Object.keys(grams).sort(), potsOf(g).map(({ key }) => key), 'every pot was cut');
  return grams;
}

async function sown(pots, lamps, changes) {
  const g = await game(changes);
  g.must('new 5 P1');
  g.must('closet');
  if (pots > 1 || lamps > 1) {
    g.refused('own Pot_11L 1', 'NotSandbox');
    g.must('sandbox');
    g.must(`own Pot_11L ${pots - 1}`);
    g.must(`own Lamp_GC75 ${lamps - 1}`);
  }
  for (const { key } of potsOf(g)) {
    g.must(`soil ${key}`);
    g.must(`seed ${key}`);
  }
  return g;
}

const total = (grams) => Object.values(grams).reduce((sum, each) => sum + each, 0);

// ---- One pot is what it always was: no list, and nothing to name
const one = await sown(1, 1);
check(!one.view.pots && !one.view.lamps, 'one pot and one lamp list nothing');
one.refused('pour 100 Pot2', 'NoSuchPot');
one.refused('soil Pot2', 'NoSuchPot');
one.refused('lamp 80 Lamp2', 'NoSuchLamp');
const rules = JSON.parse((await open(folder, 'sim.mjs'))('rules'));
const single = total(grow(one, rules));

// ---- Two pots, then three, then three under two lamps
const two = await sown(2, 1);
same(two.view.pots.map((each) => [each.key, each.sideCm]), [['Pot1', 0], ['Pot2', -28]], 'the second pot stands on the left');
two.refused('seed Pot3', 'NoSuchPot');
two.refused('seed Pot2', 'AlreadyPlanted');
const twoGrams = grow(two, rules);

const three = await sown(3, 1);
same(three.view.pots.map((each) => each.sideCm), [0, -28, 28], 'the third pot stands on the right');
const threeGrams = grow(three, rules);
const pair = await sown(3, 2);
same(pair.view.lamps.map((each) => [each.key, each.sideCm]), [['Lamp1', -20], ['Lamp2', 20]], 'two lamps hang side by side');
const pairGrams = grow(pair, rules);

// The design page's table: 17 g, 27 g, 38 g and 72 g of Northern Lights Auto. Within a tenth, as ratios to one pot.
const near = (got, want, what) => check(Math.abs(got / want - 1) <= 0.1, `${what}: ${got.toFixed(2)} times one pot, the table says ${want.toFixed(2)}`);
near(total(twoGrams) / single, 27 / 17.3, 'two pots');
near(total(threeGrams) / single, 38 / 17.3, 'three pots');
near(total(pairGrams) / single, 72 / 17.3, 'three pots under two lamps');
check(Math.abs(threeGrams.Pot2 - threeGrams.Pot3) < 0.01, 'left and right get the same light and give the same');
check(threeGrams.Pot1 > threeGrams.Pot2, 'the middle gives more than the side');

// ---- Saved in the middle of a grow: every plant, the soil and the lamps come back as they were
const mid = await sown(3, 2);
for (let day = 0; day < 8; day += 1) { tend(mid, rules); mid.must('sleep'); mid.must('wake'); }
mid.must('lamp 70 Lamp1');
mid.must('lamp 90 Lamp2');
mid.must('lamp end');
const saved = mid.save();
check(read(saved).sections.some((section) => section.kind === LAMPS), 'two lamps have a section of their own');
same(read(saved).sections.filter((section) => section.kind === PLANT).map((section) => section.key).sort(), ['Pot1', 'Pot2', 'Pot3'], 'one section for each pot');
const again = await game();
again.must(`resume ${saved}`);
same([again.view.pots, again.view.lamps], [mid.view.pots, mid.view.lamps], 'the run opens as it was saved');
for (const g of [mid, again]) { tend(g, rules); g.must('sleep'); g.must('wake'); }
same(again.view.pots, mid.view.pots, 'and goes on the same');


const water = (g, index) => {
  for (let i = 0; i < 40 && potsOf(g)[index].pot.soilWater < 0.65; i += 1) g.must(`pour 2000 Pot${index + 1}`);
  g.must('pour end');
};

// ---- Nothing with something in it is taken away, and a later game's closet isn't half opened
mid.refused('own Pot_11L 0', 'PotInUse');
mid.refused('own Pot_11L 1', 'PotInUse');
const edited = (kind, key, from, to) => {
  const file = read(saved);
  const section = find(file, kind, key);
  const at = section.bytes.indexOf(from);
  check(at >= 0 && from.length === to.length, `'${from}' is in the section, to be swapped`);
  Buffer.from(to).copy(section.bytes, at);
  return write(file);
};
const older = await game();
older.refused(`resume ${edited(LAMPS, '', 'Lamp_GC75', 'Lamp_XX99')}`, 'NewerSave');
older.refused(`resume ${edited(LAMPS, '', 'ClosetHook_PairLeft', 'TentHook_OfTheFuture'.slice(0, 19))}`, 'NewerSave');
older.refused(`resume ${edited(PLANT, 'Pot2', mid.view.pots[1].pot.strain, 'x'.repeat(mid.view.pots[1].pot.strain.length))}`, 'NewerSave');

// ---- What one pot does isn't said of another
const soak = await sown(2, 1);
for (let i = 0; i < 12; i += 1) soak.must('pour 2000 Pot2');
soak.must('pour end');
soak.must('sleep'); // roots take the water in over the hours
soak.must('wake');
same(potsOf(soak).map(({ pot }) => pot.rootsSoaked), [false, true], 'only the soaked pot has soaked roots');
const nightLine = (g) => { g.must('sleep'); const line = g.view.summary.plantLine; g.must('wake'); return line; };
const half = async () => {
  const g = await game();
  for (const line of ['new 5 P1', 'closet', 'sandbox', 'own Pot_11L 1', 'soil Pot1', 'soil Pot2', 'seed Pot1', 'lamp 140', 'lamp end']) g.must(line);
  return g;
};
const alone = await half();
const joined = await half();
const nights = [];
for (let day = 0; day < 5; day += 1) {
  if (day === 3) joined.must('seed Pot2');
  water(alone, 0);
  water(joined, 0);
  if (day >= 3) water(joined, 1); // or its own thirst would be news, rightly
  nights.push([nightLine(alone), nightLine(joined)]);
}
same(nights.map((pair) => pair[1]), nights.map((pair) => pair[0]), 'a second seed, or a pot still empty, changes nothing that is said of the first');

// ---- A male in the second pot, beside a female: each is looked at, cut and pulled by itself
const crossed = await game();
for (const line of ['new 7 T1', 'sandbox', 'own Pot_11L 1', 'breeding', 'soil Pot1', 'soil Pot2']) crossed.must(line);
const aDay = () => { if (crossed.view.door?.caller) crossed.send('middle'); crossed.must('sleep'); crossed.must('wake'); };
aDay();
aDay();
while (crossed.view.clock.minute < 2 * 24 * 60 + 12 * 60) crossed.must('tick 250');
for (const line of ['packet', 'dial 6 18', 'loose female', 'seed QuietNeighborRegular Pot1', 'loose male', 'seed QuietNeighborRegular Pot2']) crossed.must(line);
const joints = () => potsOf(crossed).map(({ pot }) => pot.joint);
for (let day = 0; day < 8 && !joints().every(Boolean); day += 1) {
  for (const [index, { pot }] of potsOf(crossed).entries()) {
    if (pot.soilLook !== 'pale') continue;
    for (let i = 0; i < 40 && potsOf(crossed)[index].pot.soilWater < 0.75; i += 1) if (!crossed.send(`pour 250 Pot${index + 1}`).ok) break;
    crossed.send('pour end');
  }
  aDay();
}
same(joints(), [{ male: false, open: false, looked: false }, { male: true, open: false, looked: false }], 'each pot shows its own joint');
crossed.refused('cut Pot2', 'IsMale');
crossed.refused('pull Pot1', 'NotAMale');
crossed.refused('joint Pot3', 'NoSuchPot');
crossed.must('joint Pot2');
same(joints().map((joint) => joint.looked), [false, true], 'only the pot that was looked at');
const reopened = await game();
reopened.must(`resume ${crossed.save()}`);
same(reopened.view.pots, crossed.view.pots, 'the male, the female and the look come back');
crossed.must('pull Pot2');
same(potsOf(crossed).map(({ pot }) => pot.planted), [true, false], 'he is pulled, she stays');

// ---- A run saved with three pots and two lamps, kept from the day they were built, always opens
const KEPT = new URL('./old-saves/2026-12-24-three-pots.save', import.meta.url);
if (process.env.KEEP_SAVE) writeFileSync(KEPT, `${saved}\n`, { flag: 'wx' }); // made once, never again
const kept = await game();
kept.must(`resume ${readFileSync(KEPT, 'utf8').trim()}`);
same(kept.view.pots.map(({ key, pot }) => [key, pot.planted]), [['Pot1', true], ['Pot2', true], ['Pot3', true]], 'its three plants');
same(kept.view.lamps.map(({ heightCm }) => heightCm), [70, 90], 'its two lamps');

// ---- The session log of three pots under two lamps replays to the same harvests
const logged = await sown(3, 2, null); // the game's own tables, which the replay reads; it is cut before the rent is due
grow(logged, rules);
const lines = [];
const print = (text) => lines.push(text);
const module = await (await load('report.mjs')).default({ noInitialRun: true, print, printErr: print });
module.FS.writeFile('pots.log', logged.send('log').log);
module.callMain(['pots.log']);
check(lines.some((line) => line.includes('the same plant, bags and cash as in the game')), `the log didn't replay:\n${lines.slice(0, 20).join('\n')}`);
console.log(`  ✓ one pot ${single.toFixed(1)} g, two ${total(twoGrams).toFixed(1)} g, three ${total(threeGrams).toFixed(1)} g, three under two lamps ${total(pairGrams).toFixed(1)} g`);
