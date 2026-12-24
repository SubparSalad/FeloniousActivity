// The loupe at harvest: what the page is told while a plant flowers, that the plant looks ready before
// its resin is, what the glass draws for those numbers, and the card in the loupe's case.
//
// Tools/test-prototype.sh runs it. By hand, on a folder made by Tools/build-prototype.sh:
//   node Tools/prototype/build/loupe.test.mjs Saved/Prototype/web

import { readFileSync } from 'node:fs';
import { pathToFileURL } from 'node:url';
import { resolve } from 'node:path';

const folder = resolve(process.argv[2] || 'Saved/Prototype/web');
const page = (file) => import(pathToFileURL(`${folder}/${file}`));
const { loadCore } = await page('core.js');
const { budShape, headsIn, CARD } = await page('loupescreen.js');
const { tagFacts } = await page('parts/planttag.js');
const core = await loadCore();

const check = (isTrue, what) => { if (!isTrue) throw new Error(what); };
let view = null;
const take = (reply) => { view = reply.view; return reply; };
const send = (command) => { const reply = take(core.send(command)); check(reply.ok, `"${command}" was refused: ${reply.why}`); };

// Grows one plant, kept watered and lit, and notes what the page is told each game hour until `until`.
function grow(seed, until) {
  take(core.newGame({ seed, tester: 'P1', numbers: { Rent: 100 } }));
  for (const command of ['closet', 'soil', 'seed']) send(command);
  const hours = [];
  let last = '';
  for (let i = 0; i < 40000; i += 1) {
    if (view.phase === 'summary') send('wake');
    if (view.clock.hour >= 22) { send('sleep'); continue; }
    send(`lamp ${(view.pot.heightCm + core.rules.lamp.bestGapCm).toFixed(1)}`);
    send('lamp end');
    if (view.pot.soilWater < 0.5) {
      for (let pour = 0; pour < 40 && view.pot.soilWater < 0.85; pour += 1) { send('pour 250'); take(core.tick(250)); }
      send('pour end');
    }
    const at = `${view.clock.day} ${view.clock.hour}`;
    if (at !== last) { hours.push({ ...view.pot, day: view.clock.day }); last = at; }
    if (until(view.pot)) return hours;
    take(core.tick(1000));
  }
  throw new Error(`run ${seed} never got there: ${view.pot.stage}`);
}

const ripe = (pot) => pot.loupe && (pot.cloudyShare >= 0.99 || pot.amberShare > 0); // at its peak, or just past
const runs = [1, 2, 3, 4].map((seed) => grow(seed, ripe));

for (const hours of runs) {
  const before = hours.filter((pot) => ['Seed', 'Seedling', 'Vegetative'].includes(pot.stage));
  check(before.length && before.every((pot) => !pot.loupe && pot.clearShare === undefined), 'no loupe before there are buds');
  const seen = hours.filter((pot) => pot.loupe);
  check(seen.length > 0, 'the loupe comes with the buds');
  for (const pot of seen) {
    check(Math.abs(pot.clearShare + pot.cloudyShare + pot.amberShare - 1) < 0.005, `the three shares add up: ${JSON.stringify(pot)}`);
    check(pot.budSeed === seen[0].budSeed, 'one plant keeps one bud');
    // It looks ready once most hairs have turned, and Harvest loses its "(early)" with it.
    const looks = pot.hairShare >= core.rules.tuning.LooksReadyHairShare;
    check((pot.stage === 'Ripe') === looks && (pot.harvest === 'ready') === looks, `looks ready by the hairs: ${pot.stage} ${pot.harvest} ${pot.hairShare}`);
  }
  // The stake in the pot says flowering until the plant is past its best.
  check(seen.every((pot) => pot.stage === 'Overripe' || tagFacts(pot).stage === 'Flowering'), 'the stake never says it is ripe');
  const looked = seen.find((pot) => pot.harvest === 'ready');
  check(looked && looked.clearShare > 0.1, `it looks ready while heads are still clear: ${looked?.clearShare}`);
}
check(new Set(runs.map((hours) => hours.at(-1).budSeed)).size > 1, 'two runs, two buds');
const peaks = runs.map((hours) => hours.length); // hours from the seed to all cloudy
check(Math.max(...peaks) - Math.min(...peaks) >= 4, `no two seeds ripen on the same hour: ${peaks}`);

// The glass draws the shares it is given.
const shape = budShape(7, 1);
const count = (look) => {
  const all = { clear: 0, cloudy: 0, amber: 0 };
  for (const head of headsIn(shape, 7, look, 150, 190, 60)) all[head.kind] += 1;
  return all;
};
const young = count({ clearShare: 1, amberShare: 0 });
const peak = count({ clearShare: 0, amberShare: 0 });
const late = count({ clearShare: 0, amberShare: 0.8 });
check(young.clear > 50 && !young.cloudy && !young.amber, `all clear: ${JSON.stringify(young)}`);
check(peak.cloudy === young.clear && !peak.clear && !peak.amber, `all cloudy, the same heads: ${JSON.stringify(peak)}`);
check(late.amber > late.cloudy, `mostly amber: ${JSON.stringify(late)}`);

// The card in the loupe's case is the story table's line, word for word.
const barks = readFileSync(new URL('../../../Data/Story/DT_Barks.csv', import.meta.url), 'utf8');
check(barks.includes(`"${CARD}"`), 'the card matches DT_Barks, Card_Loupe_60x');

// A plant sown before the loupe came: it has no hour of its own, and it goes on with a loupe over it.
const old = readFileSync(new URL('./old-saves/2026-12-24-before-loupe.save', import.meta.url), 'utf8').trim();
check(take(core.importSave(old)).ok, 'the save from before the loupe opens');
check(view.pot.loupe && view.pot.stage === 'Flowering' && view.pot.hairShare >= 0, `it goes on with a loupe: ${JSON.stringify(view.pot)}`);
const again = core.exportSave();
check(take(core.importSave(again)).ok && view.pot.loupe, 'and saves as it goes');

console.log('ok: the loupe');
