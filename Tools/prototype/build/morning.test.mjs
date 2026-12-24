// What the page says at bedtime and in the morning, on nights played by the real game core.
// The words and the overnight growth are the page's (web/morning.js), but they depend only on
// what the core reports, so they can be checked here without a browser.
// So can what the closet says about the pot (web/closet.js) and how much stem the
// trimming screen draws (web/trim.js).
//
// Usage: node morning.test.mjs <built web folder>

import { pathToFileURL } from 'node:url';
import { resolve } from 'node:path';

const folder = resolve(process.argv[2] || 'Saved/Prototype/web');
const { loadCore } = await import(pathToFileURL(`${folder}/core.js`));
const { eveningLine, eveningOf, isMorning, morningRows, overnight, overnightText, plantStands, tomorrowRows } = await import(pathToFileURL(`${folder}/morning.js`));
const { createCloset } = await import(pathToFileURL(`${folder}/closet.js`));
const { createBed } = await import(pathToFileURL(`${folder}/bed.js`));
const { cleanOfCuts, stemFor } = await import(pathToFileURL(`${folder}/trim.js`));
const core = await loadCore({ engine: process.argv[3] });

let view = {};
const ui = () => ({ view, core, rules: core.rules });
const check = (true_, what) => { if (!true_) throw new Error(what); };
const take = (reply) => { view = reply.view; return reply; };
function send(command) {
  const reply = take(core.send(command));
  check(reply.ok, `"${command}" was refused: ${reply.why}`);
}
function newRun(seed) { take(core.newGame({ seed, tester: 'P1', numbers: {} })); }
function plant() {
  for (const line of ['closet', 'soil', 'seed']) send(line);
  water();
}
function water() {
  for (let i = 0; i < 5; i += 1) { send('pour 250'); take(core.tick(250)); }
  send('pour end');
  send(`lamp ${(view.pot.heightCm + core.rules.lamp.bestGapCm).toFixed(1)}`);
  send('lamp end');
}
// A day of looking after the plant, reading every text and saying no to every order.
function day() {
  for (let i = 0; i < 520 && view.phase === 'awake'; i += 1) {
    take(core.tick(1000));
    if (view.phone.unread > 0) { send('phone'); for (const thread of view.phone.threads) send(`read ${thread.contact}`); }
    for (const order of view.orders.filter((o) => o.status === 'Texted')) send(`decline ${order.id}`);
    if (i % 60 === 0 && view.pot.planted && view.pot.stage !== 'Dead' && view.pot.soilWater < 0.45) water();
  }
}
// To bed, and what the page remembers of the evening.
function sleep() {
  const before = view;
  send('sleep');
  return { before, evening: eveningOf(before, view) };
}
const cell = (rows, name) => (rows.find(([label]) => label === name) || [])[1];

// The closet's prompts with something in your hands, as the page would draw them now.
function closetSays(held, toggles = false) {
  const page = { held, toggles, pouring: false, canAt: 'table' };
  return new Map(createCloset({}).things({ view, core, rules: core.rules, page }).map((thing) => [thing.id, thing]));
}
// Days with one watering each, until `done`. A lamp given a height stays there.
function growUntil(done, lampCm) {
  for (let days = 0; days < 30 && !done(); days += 1) {
    for (let i = 0; i < 40 && view.pot.soilWater < 0.6; i += 1) { send('pour 250'); take(core.tick(250)); }
    send('pour end');
    send(`lamp ${lampCm ?? (view.pot.heightCm + core.rules.lamp.bestGapCm).toFixed(1)}`);
    send('lamp end');
    send('sleep');
    if (view.phase === 'summary') send('wake');
  }
  check(done(), 'the plant never got there');
}

const steps = {
  'a night the plant grew: the numbers on the two cards add up'() {
    newRun(7);
    plant();
    day();
    const { before, evening } = sleep();
    const night = overnight(evening, view);
    check(night, 'a living plant has a night to show');
    const [from, to] = [Math.round(before.pot.heightCm), Math.round(view.pot.heightCm)];
    check(night.grewCm === to - from && night.grewCm > 0, `${from} cm to ${to} cm is not ${night.grewCm}`);
    check(night.from > 0 && night.from < 1, `the plant starts at ${night.from} of its new height`);
    check(overnightText(night, view.pot).includes(`${night.grewCm} cm`), `"${overnightText(night, view.pot)}" should say ${night.grewCm} cm`);
    check(cell(tomorrowRows(ui(), evening), 'Plant').includes(`${from} cm`), 'bedtime says how tall it is now, not how tall it will be');
    check(cell(tomorrowRows(ui(), null), 'Plant').includes(`${to} cm`), 'without a remembered evening it says what the game says');
    check(plantStands(view.pot).includes(`${to} cm`), 'the morning says the new height');
  },
  'closing the game keeps the night, and never adds another'() {
    newRun(7);
    check(!isMorning(ui()), 'nobody slept before the first morning');
    plant();
    day();
    check(!isMorning(ui()), 'the evening is not a morning');
    const { evening } = sleep();
    check(isMorning(ui()), 'after a night it is morning');
    const kept = JSON.parse(JSON.stringify(evening)); // as the browser's storage gives it back
    const [night, { minute }, { heightCm }] = [JSON.stringify(overnight(evening, view)), view.clock, view.pot];
    take(core.importSave(core.exportSave()));
    check(view.phase === 'awake' && isMorning(ui()), 'the save opens on the morning after');
    check(view.clock.minute === minute && view.pot.heightCm === heightCm, 'only that one night has passed, however long the game was closed');
    check(JSON.stringify(overnight(kept, view)) === night, 'the evening still belongs to this morning after opening the save');
    take(core.tick(1000));
    check(!isMorning(ui()) && overnight(kept, view) === null, 'once the day has started there is nothing left to welcome');
    day();
    send('sleep');
    check(overnight(kept, view) === null, "yesterday's evening is not this morning's");
    newRun(8);
    send('sleep');
    check(overnight(kept, view) === null, "one run's evening is not another's");
  },
  'the line about the plant is still there in the morning'() {
    newRun(3);
    plant();
    let said = '';
    for (let i = 0; i < 6 && !said; i += 1) { // left without water until the narrator has something to say
      const { evening } = sleep();
      if (view.summary.plantLine) {
        said = core.text(view.summary.plantLine);
        take(core.importSave(core.exportSave()));
        check(eveningLine(ui(), JSON.parse(JSON.stringify(evening))) === said, 'the morning repeats what was said at bedtime');
        check(eveningLine(ui(), { ...evening, key: 'x' }) === '', "another morning's line stays out");
        check(eveningLine(ui(), { ...evening, line: 'x' }) === '' && eveningLine(ui(), { ...evening, line: { line: 5 } }) === '', 'a broken line is no line');
      } else send('wake');
    }
    check(said, 'a week without water never got a line about the plant');
  },
  'an evening that is missing or broken only leaves the growth out'() {
    newRun(7);
    plant();
    send('sleep');
    for (const broken of [null, undefined, 0, 'x', [], {}, { key: 'x' }, { key: eveningOf(view, view).key }, { key: eveningOf(view, view).key, pot: 5 }]) {
      check(overnight(broken, view) === null, `${JSON.stringify(broken)} should show no night`);
      check(tomorrowRows(ui(), broken).length === 3, `${JSON.stringify(broken)} should still give the card its rows`);
    }
  },
  'an empty pot, a ripe plant and a dead one'() {
    newRun(8);
    send('sleep');
    check(cell(tomorrowRows(ui(), null), 'Plant') === 'Nothing planted', 'an empty pot is said to be empty');
    const empty = { ...view, pot: { ...view.pot, planted: false, seeds: 0 }, packets: { atDoor: null, kinds: [] } };
    // An evening the browser kept says nothing about seeds, so the card asks the game.
    const card = tomorrowRows({ ...ui(), view: empty }, eveningOf(empty, empty));
    check(cell(card, 'Plant') === 'No seeds left', `an empty packet is said: "${cell(card, 'Plant')}"`);
    const pot = { planted: true, heightCm: 49.4 };
    // Whether it is ready is for the grower to see, so these three read alike.
    const words = ['Flowering', 'Ripe', 'Overripe'].map((stage) => plantStands({ ...pot, stage }));
    check(new Set(words).size === 1, `the page gives ripeness away: ${words.join(' / ')}`);
    const still = { ...view, pot: { ...pot, stage: 'Ripe' } };
    const night = overnight(eveningOf(still, still), still);
    check(night.grewCm === 0 && !night.stage && overnightText(night, still.pot) === plantStands(still.pot), 'a plant that kept its height only says how it stands');
    const ripened = overnight(eveningOf({ ...still, pot: { ...pot, stage: 'Flowering' } }, still), still);
    check(ripened.stage === '', 'turning ripe is no news from the page');
    const leafy = { ...view, pot: { ...pot, stage: 'Vegetative', heightCm: 42.1 } };
    const bloom = { ...view, pot: { ...pot, stage: 'Flowering' } };
    check(overnightText(overnight(eveningOf(leafy, bloom), bloom), bloom.pot) === 'It grew 7 cm and started to flower', 'the night it starts to flower is news');
    const dead = { ...view, pot: { ...pot, stage: 'Dead' } };
    check(overnight(eveningOf(still, dead), dead) === null, 'nothing grew on a plant that died');
    check(!plantStands(dead.pot).includes('cm'), 'a dead plant has no height to be proud of');
  },
  'the rest of the week: every line is true and short'() {
    newRun(11);
    plant();
    const stages = new Set();
    const seen = { text: 0, quiet: 0, short: 0 };
    for (let i = 0; i < 9 && view.phase === 'awake'; i += 1) {
      day();
      if (view.phase !== 'awake') break;
      const { evening } = sleep();
      if (view.phase !== 'summary') break;
      const night = overnight(evening, view);
      if (night && night.stage) stages.add(night.stage);
      const rows = [...tomorrowRows(ui(), evening), ...morningRows(ui())];
      for (const [name, text] of rows) check(text && text.length <= 34, `day ${view.clock.day}: "${name}: ${text}" is empty or too long for a small phone`);
      const waiting = view.phone.unread > 0;
      seen[waiting ? 'text' : 'quiet'] += 1;
      check(/^\d+ text/.test(cell(morningRows(ui()), 'Phone')) === waiting, `the phone has ${view.phone.unread} unread, but the card says "${cell(morningRows(ui()), 'Phone')}"`);
      const left = view.rent.cents - view.jar.cents;
      if (left > 0) seen.short += 1;
      check(cell(tomorrowRows(ui(), evening), 'Rent').includes(left > 0 ? core.moneyText(left).replace(/\.00$/, '') : 'covered'), `${left} cents short, but the card says "${cell(tomorrowRows(ui(), evening), 'Rent')}"`);
      send('wake');
    }
    check(seen.text > 0 && seen.quiet > 0 && seen.short > 0, `the week had no ${Object.entries(seen).filter(([, n]) => !n).map(([k]) => k)} morning to check`);
    check(stages.size > 0, 'the plant never reached a new stage at night');
  },
  'a dead plant: the seed packet says to clear the pot out, not that something is growing'() {
    newRun(7);
    for (const line of ['closet', 'soil', 'seed']) send(line);
    check(closetSays(null).get('seeds').reason === 'Something is growing already', 'a living seed takes the pot');
    for (let days = 0; days < 30 && view.pot.stage !== 'Dead'; days += 1) { send('sleep'); if (view.phase === 'summary') send('wake'); }
    check(view.pot.stage === 'Dead', 'a plant nobody waters dies');
    const [shelf, pot] = [closetSays(null).get('seeds').reason, closetSays('seeds').get('pot').reason];
    check(shelf === 'Clear it out first' && pot === 'Clear it out first', `the packet says "${shelf}" and the pot "${pot}"`);
  },
  'press on and off: the pot says press, hold to use says hold'() {
    newRun(7);
    for (const line of ['closet', 'soil', 'seed']) send(line);
    check(closetSays('can').get('pot').verb === 'Hold to pour', 'holding');
    check(closetSays('can', true).get('pot').verb === 'Press to pour', `pressing says "${closetSays('can', true).get('pot').verb}"`);
  },
  'trimming: a plant with next to nothing on it has a short stem and fewer snips'() {
    const cuts = core.rules.tuning.TrimCuts;
    newRun(7);
    for (const line of ['closet', 'soil', 'seed']) send(line);
    growUntil(() => view.pot.harvest !== 'no', 999);
    const tiny = stemFor(view.pot.budFill, cuts);
    check(tiny.amount < 0.1 && tiny.snips < cuts, `${view.pot.heightCm} cm and ${view.pot.budFill} full: ${JSON.stringify(tiny)}`);
    send('cut');
    for (let i = 0; i < cuts * core.rules.tuning.TrimMinMsPerCut / 100 + 2; i += 1) take(core.tick(100));
    send(`trim ${cleanOfCuts(1, tiny.snips, cuts)} ${cuts}`); // the core takes the shorter trim
    check(!view.pot.planted, 'the tiny plant was cut');
  },
  'the mattress says what the rent is short of before the night that ends the run'() {
    newRun(7);
    const bed = createBed({});
    const warns = (days, cents) => bed.things({ view: { ...view, rent: { ...view.rent, daysUntil: days }, jar: { cents } }, core, rules: core.rules })[0].warning;
    const rent = view.rent.cents;
    check(warns(0, rent - 3000) === "Rent is due. You're $30 short", `$30 short on the last night: "${warns(0, rent - 3000)}"`);
    check(warns(0, rent - 550) === "Rent is due. You're $5.50 short", `$5.50 short: "${warns(0, rent - 550)}"`);
    check(warns(0, rent) === null, 'the rent is in the jar');
    check(warns(1, 0) === null, 'there is a day left');
  },
  'trimming: a plant worth cutting has a whole stem and every snip, early or ripe'() {
    const cuts = core.rules.tuning.TrimCuts;
    newRun(7);
    for (const line of ['closet', 'soil', 'seed']) send(line);
    for (const when of ['early', 'ready']) {
      growUntil(() => view.pot.harvest === when);
      const stem = stemFor(view.pot.budFill, cuts);
      check(stem.amount === 1 && stem.snips === cuts, `${when}, ${view.pot.budFill} full: ${JSON.stringify(stem)}`);
    }
    check(cleanOfCuts(5, cuts, cuts) === 5, 'a whole trim is told as it is');
  },
};

let failed = 0;
for (const [name, play] of Object.entries(steps)) {
  try {
    play();
    console.log(`  ✓ ${name}`);
  } catch (error) {
    failed += 1;
    console.log(`  ✗ ${name}\n      ${error.message}`);
  }
}
process.exit(failed ? 1 : 0);
