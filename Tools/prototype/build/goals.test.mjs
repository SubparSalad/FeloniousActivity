// The goal strip's line at every step of a first day, played on the real game core.
// The strip is the page's (web/goals.js), but what it says depends only on what the
// core reports, so it can be checked here without a browser. The two lessons with a
// bud (core/Lessons.cpp) are played here too, by script and by random players.
//
// Usage: node goals.test.mjs <built web folder>

import { pathToFileURL } from 'node:url';
import { resolve } from 'node:path';

const folder = resolve(process.argv[2] || 'Saved/Prototype/web');
const { loadCore } = await import(pathToFileURL(`${folder}/core.js`));
const { canFill, nextGoal, rentProgress, stepDone } = await import(pathToFileURL(`${folder}/goals.js`));
const { countAt } = await import(pathToFileURL(`${folder}/juice.js`));
const core = await loadCore({ engine: process.argv[3] });

let view = {};
const page = { held: '', canAt: 'table', get heldBag() { return page.held.startsWith('bag:') ? Number(page.held.slice(4)) : 0; } };
const ui = () => ({ view, page, core, rules: core.rules });
const take = (reply) => { view = reply.view; return reply; };
const check = (true_, what) => { if (!true_) throw new Error(what); };
function send(command) {
  const reply = take(core.send(command));
  check(reply.ok, `"${command}" was refused: ${reply.why}`);
}
function until(done, what) {
  for (let i = 0; i < 2400; i += 1) {
    if (done()) return;
    take(core.tick(1000));
  }
  throw new Error(`waited 40 minutes for ${what}`);
}
// The strip must say this now: its key, where it points, and words it has to contain.
function says(key, spot = '', thing = '', ...words) {
  const goal = nextGoal(ui());
  const got = `${goal.key} at "${goal.spot}" on "${goal.thing}"`;
  check(goal.key === key && goal.spot === spot && goal.thing === thing, `expected ${key} at "${spot}" on "${thing}", but the strip says ${got}: ${goal.text}`);
  for (const word of words) check(goal.text.includes(word), `"${goal.text}" should mention ${word}`);
  check(goal.text.length <= 46, `"${goal.text}" is too long for one or two lines on a small phone`);
}

// ---- Hands for the lessons' scripts

const jar = () => view.trays.find((t) => t.kind === 'stash');
const harvested = () => view.trays.findLast((t) => t.kind === 'harvest'); // your own, not the Plumber's branch
const up = (name) => view.lessons.up.find((l) => l.name === name);
const learned = (name) => view.lessons.done.includes(name);
const aboutBud = () => view.phone.threads.some((t) => t.entries.some((e) => e.about));
const readAll = () => { if (view.phone.threads.length) { send('phone'); for (const t of view.phone.threads) send(`read ${t.contact}`); } };
const ticked = (from) => stepDone(from, nextGoal(ui()).key, false, view.lessons.done, view.clock.day);

// Lets the days go by until something is so, going to bed late at night.
function pass(done, what) {
  for (let i = 0; i < 12000; i += 1) {
    if (view.phase === 'summary') send('wake');
    else if (done()) return;
    else if (view.clock.hour >= 23) send('sleep');
    else { check(view.phase === 'awake', `the run ended waiting for ${what}`); take(core.tick(1000)); }
  }
  throw new Error(`never came to ${what}`);
}

// Fills a bag of this size out of this tray.
function bagFrom(key, size) {
  send(`size ${size}`);
  send(`tray ${key}`);
  for (let i = 0; i < 200 && !view.scale.exact; i += 1) {
    const off = view.scale.reading - view.scale.targetGrams;
    send(`${off < 0 ? 'add' : 'take'} ${Math.abs(off) > 1.5 ? 'handful' : Math.abs(off) > 0.25 ? 'pinch' : 'crumb'}`);
  }
  send('seal');
  return view.bags.at(-1).number;
}

// Day 1's first chores, which go before any lesson.
function firstChores() {
  for (const command of ['closet', 'soil', 'seed', 'stash']) send(command);
  water();
}

// The seedling dries out again while day 1 goes on, and on day 1 that line goes first.
function water() {
  if (view.clock.day !== 1 || view.pot.soilLook !== 'pale') return;
  for (let i = 0; i < 40 && view.pot.soilWater < 0.85; i += 1) { send('pour 250'); take(core.tick(250)); }
  send('pour end');
}

// Seals all that is left in the stash jar into one bag.
function emptyJar() {
  send('size Quarter');
  send(`tray ${jar().key}`);
  for (let i = 0; i < 50 && take(core.send('add handful')).ok; i += 1);
  send('seal');
  check(jar().grams === 0 && view.scale.reading === 0, `the jar still has ${jar().grams} g, the pan ${view.scale.reading} g`);
}

// Sells the next customer a bag out of the tray that `from` names, filled while they stand there.
function serve(from) {
  pass(() => {
    for (const o of view.orders.filter((e) => e.status === 'Texted')) {
      send(`${view.orders.some((e) => e.status === 'Accepted') ? 'decline' : 'accept'} ${o.id}`);
    }
    return view.door.knocking;
  }, 'a knock');
  send('door open');
  const number = bagFrom(from(), view.door.caller.package);
  send(`offer ${number}`);
  if (view.door.caller?.status === 'Haggling') send('middle');
  if (view.door.open) send('door close');
  check(!view.bags.some((b) => b.number === number), 'the bag was not sold');
}

// Turns down whoever has texted and reads everything, so that nothing on the phone goes first.
function quiet() {
  readAll();
  for (const o of view.orders.filter((e) => e.status === 'Texted')) send(`decline ${o.id}`);
}

// One plant, looked after until it can be cut, then cut and trimmed.
function grow() {
  for (const command of ['closet', 'stash', 'soil', 'seed']) send(command);
  pass(() => {
    if (view.phase !== 'awake') return false;
    for (const o of view.orders.filter((e) => e.status === 'Texted')) send(`decline ${o.id}`);
    send(`lamp ${(view.pot.heightCm + core.rules.lamp.bestGapCm).toFixed(1)}`);
    send('lamp end');
    if (view.pot.soilWater < 0.5) {
      for (let i = 0; i < 40 && view.pot.soilWater < 0.85; i += 1) { send('pour 250'); take(core.tick(250)); }
      send('pour end');
    }
    return !view.can.cut && view.pot.harvest !== 'early';
  }, 'a plant to cut');
  send('cut');
  for (let i = 0; i < 8; i += 1) take(core.tick(1000));
  send('trim 8 8');
  dryAll();
}

const branches = () => view.drying?.line.branches ?? [];
// Buds come off wet: everything in the basket goes on the line, comes down once the stems snap, and is in the tray.
function dryAll() {
  const ids = branches().filter((b) => b.place === 'basket').map((b) => b.id);
  ids.forEach((id, i) => send(`clip ${id} line ${i * 220}`));
  pass(() => branches().every((b) => !ids.includes(b.id) || b.stem === 'snaps' || b.stem === 'crumbles'), 'the stems to snap');
  for (const id of ids) send(`down ${id}`);
}

const START = { seed: 3, tester: 'P1', numbers: { Rent: 100 } };

// A jar bag sold and what they thought of it read, which is when `look` comes up.
function heardAboutTheJar() {
  serve(() => jar().key);
  pass(aboutBud, 'a text about a bag');
  check(!up('Look'), 'look is up before the text is read');
  quiet();
  water();
  check(up('Look'), 'the text was read with bud in the jar, and look is not up');
}

// ---- Random players

// A small seeded generator, so that a run that fails can be played again.
function dice(seed) {
  let a = seed >>> 0;
  return () => {
    a = (a + 0x6D2B79F5) >>> 0;
    let t = Math.imul(a ^ (a >>> 15), a | 1);
    t ^= t + Math.imul(t ^ (t >>> 7), t | 61);
    return ((t ^ (t >>> 14)) >>> 0) / 4294967296;
  };
}

const tally = { Look: { shown: 0, done: 0, gone: 0 }, Price: { shown: 0, done: 0, gone: 0 } };

// Plays up to a week at random, reading the strip as createGoalStrip does, and watching the lessons after every command.
function randomRun(seed) {
  const roll = dice(seed);
  const chance = (p) => roll() < p;
  const pick = (list) => list[Math.floor(roll() * list.length)];
  // What sort of player this is: how much they garden, how often they do what a lesson says.
  const green = roll();
  const curious = chance(0.6);
  const follows = curious ? roll() * 0.3 : 0;
  const sleepy = 0.002 + roll() * 0.01;
  const reload = chance(0.5) ? Math.floor(roll() * 1500) : -1;
  take(core.newGame({ seed, tester: 'P1', phone: chance(0.5), numbers: chance(0.7) ? { Rent: 100 } : {} }));
  page.held = '';
  const done = new Set();
  const shownAt = {};
  let was = [];
  let priceBag = 0;
  let sealed = 0;
  let steps = 0;

  const fail = (what) => { throw new Error(`seed ${seed}, day ${view.clock.day} ${view.clock.hour}:${view.clock.minuteOfHour}: ${what}`); };
  function watch(reply) {
    for (const cue of reply?.cues || []) if (cue.cue === 'BagSealed') sealed = cue.number;
    const names = view.lessons.up.map((l) => l.name);
    for (const name of view.lessons.done) if (!done.has(name)) { done.add(name); tally[name].done += 1; }
    for (const name of done) if (!view.lessons.done.includes(name) || names.includes(name)) fail(`${name} came back after it was done`);
    for (const name of was.filter((n) => !names.includes(n))) {
      delete shownAt[name];
      if (!done.has(name)) tally[name].gone += 1;
    }
    const fresh = names.filter((n) => !was.includes(n));
    if (fresh.includes('Price')) priceBag = sealed;
    if (fresh.length === 1 && names[0] !== fresh[0]) fail(`${fresh[0]} is the newer lesson and ${names[0]} is in front`);
    was = names;
    if (view.phase !== 'awake') return;
    // Buds on the pan are loose still: the jar reads empty, and they are gone only once sealed.
    const loose = jar().grams + (view.scale.tray === jar().key ? view.scale.reading : 0);
    if (up('Look') && !(loose > 0)) fail('look is up with no loose bud of the jar left');
    if (up('Price') && !view.bags.some((b) => b.number === priceBag)) fail(`price is up and its bag ${priceBag} is sold`);
    const goal = nextGoal(ui());
    if (!goal.lesson) return;
    const { name } = goal.lesson;
    if ((view.door.caller || view.door.knocking)) fail(`${name} is on the strip with somebody at the door`);
    if (goal.thing !== 'phone' && !view.trays.some((t) => `look-${t.key}` === goal.thing)) fail(`${name} points at ${goal.thing}`);
    if (shownAt[name] !== undefined && view.clock.minute - shownAt[name] > 1440) fail(`${name} is still said a day after it was shown`);
    if (!goal.lesson.shown) {
      shownAt[name] = view.clock.minute;
      tally[name].shown += 1;
      act(`saw line ${name}`);
    }
  }
  function act(command) {
    const reply = take(core.send(command));
    watch(reply);
    return reply.ok;
  }
  const wait = (seconds) => { for (let i = 0; i < seconds && view.phase === 'awake'; i += 1) watch(take(core.tick(1000))); };

  function bagSome() {
    const tray = pick(view.trays.filter((t) => t.grams > 0));
    if (!tray) return;
    if (tray.where === 'closet') { act('closet'); act('stash'); }
    const wanted = view.door.caller?.package || view.orders.find((o) => o.status === 'Accepted' && !view.bags.some((b) => b.size === o.package))?.package;
    if (!wanted && chance(0.9)) return; // hardly anybody bags the jar before somebody has asked
    act(`size ${wanted && chance(0.8) ? wanted : pick(core.rules.packages).row}`);
    act(`tray ${tray.key}`);
    for (let i = 0; i < 40 && !view.scale.exact; i += 1) {
      const off = view.scale.reading - view.scale.targetGrams;
      const before = view.scale.reading;
      act(`${off < 0 ? 'add' : 'take'} ${Math.abs(off) > 1.5 ? 'handful' : Math.abs(off) > 0.25 ? 'pinch' : 'crumb'}`);
      if (view.scale.reading === before && off < -0.2) break; // the tray is empty
    }
    if (chance(0.9)) act('seal');
  }
  function door() {
    if (view.door.knocking) { act('door open'); return; }
    const { caller } = view.door;
    if (!caller) { if (view.door.open) act('door close'); return; }
    if (caller.status === 'Haggling') { act(chance(0.5) ? 'middle' : 'hold'); return; }
    const bag = view.bags.find((b) => b.size === caller.package) || (chance(0.4) ? pick(view.bags) : null);
    if (bag) act(`offer ${bag.number}`);
    else if (chance(0.9)) bagSome();
    else act('door close');
  }
  function garden() {
    const loose = branches().filter((b) => b.place === 'basket');
    const ready = branches().filter((b) => (b.place === 'line' || b.place === 'lamp') && (b.stem === 'snaps' || b.stem === 'crumbles'));
    if (loose.length) for (const b of loose) act(`clip ${b.id} line ${(b.id % 5) * 220}`);
    else if (ready.length) for (const b of ready) act(`down ${b.id}`);
    else if (!view.closet.opened) act('closet');
    else if (!view.pot.soil) act('soil');
    else if (!view.pot.planted) act('seed');
    else if (view.pot.stage === 'Dead') act('clear');
    else if (!view.can.cut && view.pot.harvest !== 'early' && chance(0.5)) { act('cut'); wait(8); act('trim 8 8'); }
    else if (view.pot.soilWater < 0.5) {
      for (let i = 0; i < 16 && view.pot.soilWater < 0.85; i += 1) { act('pour 250'); watch(take(core.tick(250))); }
      act('pour end');
    } else { act(`lamp ${(view.pot.heightCm + core.rules.lamp.bestGapCm).toFixed(1)}`); act('lamp end'); }
  }
  const followed = () => {
    const goal = nextGoal(ui());
    if (goal.key === 'look') act('saw bud stash');
    if (goal.key === 'price') act(goal.thing === 'phone' && chance(0.7) ? 'saw prices' : 'saw bud own');
  };

  watch();
  while (view.clock.day <= 7 && steps < 4000) {
    steps += 1;
    if (steps === reload) {
      const before = JSON.stringify(view.lessons);
      const text = core.exportSave();
      if (text) {
        const place = view.bags.findIndex((b) => b.number === priceBag);
        take(core.importSave(text));
        priceBag = view.bags[place]?.number; // a new sitting numbers the bags again
        if (JSON.stringify(view.lessons) !== before) fail(`the lessons were ${before} and after opening the save ${JSON.stringify(view.lessons)}`);
        watch();
      }
    }
    if (view.phase === 'summary') { act('wake'); continue; }
    if (view.phase !== 'awake') break;
    const what = roll();
    if (chance(follows)) followed();
    if (view.door.knocking || view.door.caller) { if (chance(0.8)) door(); else wait(2); }
    else if (chance(view.clock.hour >= 21 || view.clock.hour < 5 ? 0.15 : sleepy)) act('sleep');
    else if (what < 0.25 * green) garden();
    else if (what < 0.32) bagSome();
    else if (what < 0.4) {
      for (const o of view.orders.filter((e) => e.status === 'Texted')) act(`${chance(0.85) ? 'accept' : 'decline'} ${o.id}`);
      if (chance(view.phone.unread ? 0.9 : 0.5) && view.phone.threads.length) { act('phone'); for (const t of view.phone.threads) act(`read ${t.contact}`); }
    } else if (what < 0.42) { act('closet'); act('stash'); }
    else if (what < 0.44) { if (view.pot.planted) act('look'); if (curious && jar()?.grams > 0) act('saw bud stash'); }
    else if (what < 0.46) { if (curious && harvested()) act('saw bud own'); }
    else if (what < 0.48) act('saw prices');
    else wait(1 + Math.floor(roll() * 12));
  }
}

const steps = {
  'the first minute leads from the closet to the stash jar'() {
    take(core.newGame({ seed: 7, tester: 'P1', numbers: {} }));
    says('closet', 'closet', 'closet-door');
    send('closet');
    says('soil', 'closet', 'soil');
    page.held = 'soil';
    says('soil', 'closet', 'pot');
    send('soil'); page.held = '';
    says('seed', 'closet', 'seeds');
    page.held = 'seeds';
    says('seed', 'closet', 'pot');
    send('seed'); page.held = '';
    says('stash', 'closet', 'stash');
    send('stash'); page.held = 'stash';
    says('stash', 'table', '');
    page.held = '';
    says('listen');
  },
  'a text, a bag and a sale each get their line'() {
    until(() => view.orders.length > 0, 'the first text');
    const order = view.orders[0];
    const who = core.rules.contacts.find((c) => c.row === order.customer).displayName;
    says('answer', 'table', 'phone', who);
    send('phone'); send(`read ${order.customer}`); send(`accept ${order.id}`);
    says('bag', 'table', 'scale', who, core.clockText(view.orders[0].visitMinute));
    send(`size ${order.package}`);
    send('add handful');
    for (let i = 0; i < 60 && !view.scale.exact; i += 1) {
      const off = view.scale.reading - view.scale.targetGrams;
      send(`${off < 0 ? 'add' : 'take'} ${Math.abs(off) > 1.5 ? 'handful' : Math.abs(off) > 0.25 ? 'pinch' : 'crumb'}`);
    }
    send('seal');
    says('wait', '', '', who);
    until(() => view.door.knocking, 'the knock');
    says('knock', 'door', 'door');
    send('door open');
    says('fetch', 'table', 'bag-1', who);
    page.held = 'bag:1';
    says('hand', 'door', 'gap', who);
    const before = view.jar.cents;
    send('offer 1');
    if (view.door.caller && view.door.caller.status === 'Haggling') {
      says('haggle', 'door');
      send('middle');
    }
    page.held = '';
    check(view.jar.cents > before, 'the sale paid nothing');
    const rent = rentProgress(ui());
    check(rent.text.startsWith(core.moneyText(view.jar.cents).replace(/\.00$/, '')), `the bar says "${rent.text}" with ${view.jar.cents} cents in the jar`);
    check(rent.part > 0 && rent.part <= 1, `the bar is ${rent.part} full`);
  },
  'after the first day it leaves reading the plant to you, until anybody can see that it hangs'() {
    const allowed = ['wilt', 'late', 'answer', 'read', 'bag', 'wait', 'bed', 'rent', 'knock', 'fetch', 'rush', 'hand', 'haggle', 'soil', 'seed', 'clear', 'stash', 'look', 'hang'];
    const seen = new Set();
    while (view.phase === 'awake' && view.clock.day < 6) {
      send('sleep');
      if (view.phase !== 'summary') break;
      send('wake');
      for (let i = 0; i < 620 && view.phase === 'awake'; i += 1) { // until half past eleven at night
        take(core.tick(1000));
        // Nobody waters and every order is turned down, so the quiet lines get their turn too.
        if (view.phone.unread > 0) { send('phone'); for (const thread of view.phone.threads) send(`read ${thread.contact}`); }
        for (const order of view.orders.filter((o) => o.status === 'Texted')) send(`decline ${order.id}`);
        const goal = nextGoal(ui());
        seen.add(goal.key);
        // So is the Plumber's branch, which arrives wet: it goes on the line.
        if (goal.key === 'hang') for (const b of branches().filter((b) => b.place === 'basket')) send(`clip ${b.id} line 500`);
        // The rescue lines come after the harm, never before: until then the plant is yours to read.
        const { pot } = view;
        const hangs = pot.planted && pot.stage !== 'Dead' && pot.soilLook === 'pale' && pot.droop >= 0.3;
        if (goal.key === 'wilt') check(hangs, `day ${view.clock.day}: it says "${goal.text}" with the leaves at ${pot.droop} over ${pot.soilLook} soil`);
        if (goal.key === 'late') check(pot.harvest === 'late', `day ${view.clock.day}: it says "${goal.text}" of a plant that is ${pot.harvest}`);
        // A lesson is followed as a player would: the line is read, then the bud looked at.
        if (goal.lesson) { send(`saw line ${goal.lesson.name}`); send('saw bud stash'); }
        check(allowed.includes(goal.key), `day ${view.clock.day}: the strip says "${goal.text}" (${goal.key})`);
        check(goal.text.length <= 46, `"${goal.text}" is too long`);
      }
    }
    check(view.clock.day >= 5, `the week stopped on day ${view.clock.day}`);
    for (const key of ['wilt', 'clear', 'hang']) check(seen.has(key), `a week with a dying plant never showed the "${key}" line`);
  },
  'a player who does only what it says keeps the plant alive all week, cuts it and plants again'() {
    for (const [seed, phone] of [[1, true], [7, true], [42, true], [7, false]]) {
      const run = `seed ${seed}${phone ? '' : ' at the slow pace'}`;
      take(core.newGame({ seed, tester: 'P1', phone, numbers: { Rent: 20 } }));
      page.held = '';
      page.canAt = 'table';
      const said = [];
      for (let i = 0; i < 40000 && view.clock.day <= 7 && view.phase !== 'evicted'; i += 1) {
        if (view.phase === 'summary') { send('wake'); continue; }
        if (view.trim?.open) { for (let n = 0; n < 12; n += 1) take(core.tick(250)); send('trim 8 8'); continue; }
        if (view.naming?.open) { send('name Test Batch'); continue; }
        const { key, lesson } = nextGoal(ui());
        if (said.at(-1) !== key) said.push(key);
        check(view.pot.stage !== 'Dead', `${run}: the plant is dead on day ${view.clock.day}, after ${said.slice(-6).join(', ')}`);
        if (['closet', 'soil', 'seed', 'stash'].includes(key)) send(key);
        else if (['water', 'wilt'].includes(key)) {
          for (let n = 0; n < 40 && view.pot.soilLook === 'pale'; n += 1) send('pour 250');
          send('pour end');
        } else if (key === 'late') send('cut');
        else if (key === 'hang') { for (const branch of branches().filter((each) => each.place === 'basket')) send(`clip ${branch.id} line 500`); }
        else if (['answer', 'read'].includes(key)) {
          readAll();
          for (const order of view.orders.filter((o) => o.status === 'Texted')) send(`decline ${order.id}`);
          if (view.val?.asking) send('val no'); // Val's text is one to answer too
        } else if (lesson) { send(`saw line ${lesson.name}`); send(lesson.name === 'Look' ? 'saw bud stash' : 'saw prices'); take(core.tick(250)); }
        else if (key === 'bed') send('sleep');
        else take(core.tick(1000));
      }
      check(view.clock.day >= 7, `${run}: the week stopped on day ${view.clock.day}`);
      for (const key of ['wilt', 'rent', 'bed']) check(said.includes(key), `${run}: a week never showed the "${key}" line`);
      check(said.lastIndexOf('seed') > said.indexOf('late') && said.includes('late'), `${run}: it never got as far as a second seed: ${said.join(', ')}`);
    }
  },
  'an order that can\'t be filled is known before it is accepted'() {
    const { packages } = core.rules;
    const order = (id, size, status = 'Texted') => ({ id, package: size, status });
    const room = (grams, { bags = [], orders = [], pan = 0, baggies = 100 } = {}) => ({
      trays: grams.map((g, i) => ({ key: `Tray${i + 1}`, grams: g })),
      scale: { tray: 'Tray1', reading: pan, baggies }, bags: bags.map((size) => ({ size })), orders,
    });
    const fill = (view, size) => canFill(view, packages, order(99, size));
    check(fill(room([8]), 'Quarter'), 'the jar holds a quarter');
    check(!fill(room([5.8]), 'Quarter'), '5.8 g is not a quarter');
    check(fill(room([5.8]), 'Eighth'), 'it is an eighth');
    check(fill(room([5.2], { pan: 1.8 }), 'Quarter'), 'what is on the pan counts');
    check(fill(room([0], { bags: ['Quarter'] }), 'Quarter'), 'a sealed quarter counts');
    check(fill(room([0], { bags: ['Quarter'] }), 'Eighth'), 'a bigger bag can be handed over');
    check(!fill(room([0], { bags: ['Eighth', 'Eighth'] }), 'Quarter'), 'two eighths are not a quarter');
    check(!fill(room([4, 4]), 'Quarter'), 'two trays do not go on the pan together');
    check(fill(room([4, 4], { orders: [order(1, 'Eighth', 'Accepted')] }), 'Eighth'), 'one eighth from each tray');
    check(!fill(room([8], { orders: [order(1, 'Quarter', 'Accepted')] }), 'Eighth'), 'the quarter is promised already');
    check(!fill(room([13.2], { orders: [order(1, 'Quarter', 'AtDoor')] }), 'Quarter'), '13.2 g is not two quarters');
    check(fill(room([0], { bags: ['Eighth', 'Quarter'], orders: [order(1, 'Eighth', 'Haggling')] }), 'Quarter'), 'the small bag goes to the small order');
    check(fill(room([8], { orders: [order(1, 'Quarter', 'Texted')] }), 'Quarter'), 'a text not answered takes nothing');
    check(!fill(room([8], { baggies: 0 }), 'Quarter'), 'buds with no baggie can\'t be sold');
    // A promise nobody can keep doesn't stand in the way of one that can be kept.
    check(fill(room([1], { bags: ['Eighth', 'Eighth'], orders: [order(1, 'Quarter', 'Accepted')] }), 'Eighth'), 'a bag for this one is on the table, whatever else was promised');
    check(!fill(room([1], { bags: ['Eighth'], orders: [order(1, 'Quarter', 'Accepted'), order(2, 'Eighth', 'Accepted')] }), 'Eighth'), 'the only eighth is promised');
    check(!fill(room([7], { orders: [order(1, 'Eighth', 'Accepted')] }), 'Quarter'), 'a yes to this one would break a promise that can be kept');
    // A quarter on offer for an eighth is as good as gone, and so is the order it is haggled for.
    const haggle = (sizes) => ({ ...room([0], { orders: [order(1, 'Eighth', 'Haggling')] }),
      bags: sizes.map((size, i) => ({ number: i + 1, size })), door: { caller: { status: 'Haggling', order: 1, bag: 1 } } });
    check(!fill(haggle(['Quarter', 'Eighth']), 'Quarter'), 'the quarter on offer can\'t be promised again');
    check(fill(haggle(['Quarter', 'Eighth']), 'Eighth'), 'the eighth left over still can');
    // And on the real core: the jar covers the first quarter, and not an eighth on top of it.
    take(core.newGame({ seed: 7, tester: 'P1', numbers: {} }));
    send('closet');
    until(() => view.orders.length > 0, 'the first text');
    const first = view.orders[0];
    check(canFill(view, packages, first), 'the first order can be filled from the jar');
    send('phone'); send(`read ${first.customer}`); send(`accept ${first.id}`);
    check(!canFill(view, packages, order(99, 'Eighth')), 'the jar is spoken for');
  },
  'the strip never asks for a bag that can\'t be made'() {
    const names = core.rules.contacts.map((c) => c.row);
    const order = (id, size, status = 'Accepted', minute = 1440 + 1100 + id) => ({ id, package: size, status, customer: names[id % 2], visitMinute: minute });
    const day2 = (change) => ({ ...ui(), view: { ...view, clock: { ...view.clock, day: 2 }, closet: { opened: true }, orders: [], bags: [], trays: [],
      pot: { ...view.pot, soil: true, planted: true, stage: 'Vegetative' }, phone: { ...view.phone, unread: 0 }, mattress: { lit: false }, ...change } });
    const at = (caller) => ({ open: true, knocking: false, caller: { customer: names[0], order: 9, status: 'AtDoor', ...caller } });
    const tray = (grams, where = 'table') => ({ key: 'Tray1', kind: 'stash', product: 'x', grams, where });
    const bag = (number, size) => ({ number, size, product: 'x' });
    const say = (change, key, thing, ...words) => {
      const goal = nextGoal(day2(change));
      check(goal.key === key && goal.thing === thing, `"${goal.text}" (${goal.key}, ${goal.thing}), expected ${key}, ${thing || 'nothing to touch'}`);
      for (const word of words) check(goal.text.includes(word), `"${goal.text}" does not say "${word}"`);
      check(goal.text.length <= 46, `"${goal.text}" is too long`);
    };
    say({ trays: [tray(8)], orders: [order(1, 'Eighth')] }, 'bag', 'scale', 'eighth');
    say({ trays: [tray(8, 'closet')], orders: [order(1, 'Eighth')] }, 'stash', 'stash', 'Carry');
    say({ trays: [tray(1)], bags: [bag(1, 'Quarter')], orders: [order(1, 'Eighth')] }, 'wait', '', 'Hand', 'quarter');
    say({ trays: [tray(1)], orders: [order(1, 'Eighth')] }, 'wait', '', 'Not enough bud');
    say({ trays: [tray(1)], orders: [order(1, 'Eighth'), order(2, 'Gram')] }, 'bag', 'scale', 'gram');
    // The quarter is for the customer who asked for one, so there is nothing for the first.
    say({ trays: [tray(1)], bags: [bag(1, 'Quarter')], orders: [order(1, 'Eighth'), order(2, 'Quarter')] }, 'wait', '', 'comes at');
    // And at the open door.
    say({ trays: [tray(8)], door: at({ package: 'Eighth' }) }, 'rush', 'scale', 'Weigh an eighth');
    say({ trays: [tray(1)], bags: [bag(1, 'Quarter')], door: at({ package: 'Eighth' }) }, 'fetch', 'bag-1', 'Take a quarter');
    say({ trays: [tray(1)], bags: [bag(1, 'Eighth')], door: at({ package: 'Quarter' }) }, 'short', 'door', 'nothing to sell');
    page.held = 'bag:1';
    say({ trays: [tray(1)], bags: [bag(1, 'Quarter')], door: at({ package: 'Eighth' }) }, 'hand', 'gap', 'Hand');
    page.held = '';
    // Rent that is in the jar is not asked for.
    const paid = { jar: { cents: view.rent.cents } };
    say(paid, 'rent', '', 'covered');
    say({ jar: { cents: 0 } }, 'rent', '', 'rent by');
  },
  'the page is told which bag is being haggled over'() {
    for (let seed = 1; seed <= 20; seed += 1) { // not everybody haggles
      take(core.newGame({ seed, tester: 'P1', numbers: {} }));
      send('closet'); send('stash');
      until(() => view.orders.length > 0, 'the first text');
      const first = view.orders[0];
      send('phone'); send(`read ${first.customer}`); send(`accept ${first.id}`);
      send('size Quarter');
      for (let i = 0; i < 200 && view.scale.reading < view.scale.targetGrams - 0.05; i += 1) send(view.scale.targetGrams - view.scale.reading > 1 ? 'add pinch' : 'add crumb');
      send('seal');
      until(() => view.door.knocking, 'the knock');
      send('door open'); send(`offer ${view.bags[0].number}`);
      if (view.door.caller) break;
    }
    check(view.door.caller && view.door.caller.status === 'Haggling', `the caller haggles (${view.door.caller && view.door.caller.status})`);
    check(view.door.caller.bag === view.bags[0].number, `the bag on offer is named (${view.door.caller.bag})`);
  },
  'an empty seed packet is said, not left to be found'() {
    take(core.newGame({ seed: 7, tester: 'P1', numbers: {} }));
    send('closet');
    const day2 = { ...view, clock: { ...view.clock, day: 2 }, orders: [], trays: [], bags: [], mattress: { ...view.mattress, lit: false }, pot: { ...view.pot, soil: true, planted: false, seeds: 0, stage: 'Seed' }, packets: { atDoor: null, kinds: [] } };
    const said = nextGoal({ ...ui(), view: day2 });
    check(said.key === 'noseeds' && said.text === 'No seeds left to plant', `the strip says "${said.text}"`);
    check(!stepDone('noseeds', 'bed'), 'waiting is never a finished step');
    const due = { ...day2, jar: { cents: 0 }, rent: { ...day2.rent, daysUntil: 1 } };
    check(nextGoal({ ...ui(), view: due }).text === 'Rent is due tomorrow', 'a rent still to make is not hidden by the empty packet');
    check(nextGoal({ ...ui(), view: { ...due, jar: { cents: due.rent.cents } } }).key === 'noseeds', 'a covered rent leaves room for the packet');
    const more = nextGoal({ ...ui(), view: { ...day2, pot: { ...day2.pot, seeds: 1 }, packets: { atDoor: null, kinds: [{ seed: 'ShortNotice', left: 1 }] } } });
    check(more.key === 'seed', `with a seed left the strip says "${more.text}"`);
  },
  'somebody waiting with the pan short and no more on the table: the stash jar comes over first'() {
    take(core.newGame({ seed: 7, tester: 'P1', numbers: {} }));
    send('closet');
    const jar = { key: 'stash', kind: 'stash', where: 'closet', grams: 8, product: '' };
    const caller = { customer: 'Lenny', package: 'Quarter', status: 'AtDoor' };
    const tray = { key: 'Tray1', kind: 'harvest', where: 'table', grams: 0, product: '' }; // all of it is on the pan
    const waiting = { ...view, bags: [], orders: [{ id: 1, ...caller, visitMinute: 0 }], door: { ...view.door, caller }, trays: [jar, tray] };
    const said = (reading) => nextGoal({ ...ui(), view: { ...waiting, scale: { ...view.scale, tray: 'Tray1', reading } } }).key;
    check(said(0) === 'stash', `with an empty pan the strip says ${said(0)}`);
    check(said(2) === 'stash', `with 2 g of a quarter on the pan it says ${said(2)}`);
    check(said(8.9) === 'rush', `with a quarter already on the pan it says ${said(8.9)}`);
  },
  'a tick is for a step you finished, never for something that came up'() {
    for (const [from, to] of [['closet', 'soil'], ['soil', 'seed'], ['seed', 'stash'], ['stash', 'listen'], ['answer', 'bag'], ['bag', 'wait'],
      ['knock', 'fetch'], ['knock', 'rush'], ['rush', 'fetch'], ['fetch', 'hand'], ['hand', 'rent'], ['hand', 'bed'], ['water', 'listen'], ['read', 'bag'], ['wilt', 'rent'], ['late', 'soil']]) {
      check(stepDone(from, to), `${from} to ${to} should be ticked off`);
    }
    for (const [from, to] of [['bag', 'knock'], ['wait', 'knock'], ['listen', 'answer'], ['rent', 'read'], ['fetch', 'haggle'], ['rent', 'clear'],
      ['wait', 'bed'], ['rent', 'bed'], ['rent', 'wilt'], ['bed', 'wilt'], ['bed', 'late'], ['listen', 'rent'], ['bag', 'rush'], ['wait', 'fetch'], ['bag', 'bag'], ['', 'closet'], ['bed', '']]) {
      check(!stepDone(from, to), `${from || 'nothing'} to ${to || 'nothing'} is not a finished step`);
    }
    // Shutting the door on somebody, or losing them over the price, finishes nothing.
    for (const from of ['rush', 'fetch', 'hand', 'haggle', 'short']) check(!stepDone(from, 'rent', true), `a caller turned away at "${from}" is not a finished step`);
  },
  'look comes after a text about a bag is read, and is learned by looking closely'() {
    take(core.newGame(START));
    firstChores();
    heardAboutTheJar();
    says('look', 'table', `look-${jar().key}`, 'used to');
    send('saw bud stash');
    check(up('Look') && !learned('Look'), 'a look before the line was shown counted');
    send('saw line Look');
    check(up('Look').shown, 'the line is not marked as shown');
    send('saw bud stash');
    check(!up('Look') && learned('Look'), 'looking closely did not finish the lesson');
    check(ticked('look'), 'a lesson that was followed gets no tick');
    pass(() => view.clock.day >= 4, 'two more days');
    quiet();
    check(!up('Look'), 'look came back on a later day');
  },
  'an unfollowed look goes with no tick: with the night, and with the last of the jar'() {
    take(core.newGame(START));
    firstChores();
    heardAboutTheJar();
    send('saw line Look');
    send('sleep'); send('wake');
    check(!up('Look') && !learned('Look'), 'look is still up the next morning');
    check(!ticked('look'), 'a line that went with the night was ticked off');
    take(core.newGame(START));
    firstChores();
    heardAboutTheJar();
    send('saw line Look');
    emptyJar();
    check(!up('Look') && !learned('Look'), 'look is up with the jar empty');
    check(!ticked('look'), 'an emptied jar ticked the line off');
  },
  'an unfollowed look is said again when the next text about a bag is read, and a harvest\'s own card doesn\'t finish it'() {
    take(core.newGame(START));
    grow();
    quiet();
    heardAboutTheJar();
    send('saw line Look');
    send('saw bud own');
    check(up('Look') && !learned('Look'), 'the harvest was looked at, not the jar the line is about');
    send('sleep'); send('wake');
    check(!up('Look'), 'look is still up the next morning');
    const texts = () => view.phone.threads.flatMap((t) => t.entries).filter((e) => e.about).length;
    const before = texts();
    quiet();
    check(!up('Look'), 'look came back with nothing new read');
    pass(() => { if (texts() > before) return true; if (view.door.knocking) serve(() => harvested().key); else for (const o of view.orders.filter((e) => e.status === 'Texted')) send(`accept ${o.id}`); return false; }, 'another text about a bag');
    check(!up('Look'), 'look is up before the new text is read');
    quiet();
    check(up('Look') && !up('Look').shown, 'the next text about a bag was read, and look was not offered again');
    send('saw line Look');
    send('saw bud stash');
    check(learned('Look'), 'the second chance was not learned');
  },
  'a harvest that is all in bags can still be looked at, for somebody who never has'() {
    take(core.newGame(START));
    grow();
    quiet();
    send('size Quarter');
    send(`tray ${harvested().key}`);
    for (let bag = 0; bag < 20 && harvested().grams > 0; bag += 1) {
      for (let i = 0; i < 12 && view.scale.reading < 7 && take(core.send('add handful')).ok; i += 1);
      send('seal');
    }
    check(harvested().grams === 0, `${harvested().grams} g is left`);
    says('price', 'table', `look-${harvested().key}`);
    send('saw line Price');
    send('saw bud own');
    says('price', 'table', 'phone');
    send('saw prices');
    check(learned('Price'), 'the price page did not finish the lesson');
  },
  'price comes with a bag of your own, goes when it is sold, and is learned at the price page'() {
    take(core.newGame(START));
    grow();
    quiet();
    check(!up('Price'), 'price is up with nothing of our own bagged');
    serve(() => harvested().key); // sealed and sold without the line being followed
    check(!up('Price') && !learned('Price'), 'price is up after its bag was sold');
    check(!ticked('price'), 'a sold bag ticked the line off');
    quiet();
    bagFrom(harvested().key, 'Gram');
    says('price', 'table', `look-${harvested().key}`, 'name a price');
    check(!up('Price').shown, 'offered again, the line has not been shown yet');
    send('saw prices');
    check(up('Price') && !learned('Price'), 'the price page counted before the line was shown');
    send('saw line Price');
    send('saw prices');
    check(up('Price') && !learned('Price'), 'the price page counted with no close look at our own bud');
    send('saw bud own');
    says('price', 'table', 'phone');
    send('saw prices');
    check(!up('Price') && learned('Price'), 'the price page did not finish the lesson');
    check(ticked('price'), 'a lesson that was followed gets no tick');
    bagFrom(harvested().key, 'Gram');
    check(!up('Price'), 'price came back after it was done');
  },
  'with both lessons up the newer one is said'() {
    take(core.newGame(START));
    grow();
    quiet();
    heardAboutTheJar();
    says('look', 'table', `look-${jar().key}`);
    take(core.tick(2000));
    bagFrom(harvested().key, 'Gram');
    quiet();
    check(view.lessons.up.map((l) => l.name).join(' ') === 'Price Look', `up: ${JSON.stringify(view.lessons.up)}`);
    says('price', 'table', `look-${harvested().key}`);
    send('saw line Price'); send('saw bud own'); send('saw prices');
    says('look', 'table', `look-${jar().key}`);
  },
  'a lesson is ticked only when it was learned, and pushing a chore aside ticks nothing'() {
    for (const [key, name, other] of [['look', 'Look', 'Price'], ['price', 'Price', 'Look']]) {
      check(stepDone(key, 'rent', false, [name], 2), `${key} learned should be ticked off`);
      check(!stepDone(key, 'rent', false, [], 2), `${key} gone without being learned was ticked`);
      check(!stepDone(key, 'rent', false, [other], 2), `${key} was ticked for ${other}`);
      check(!stepDone(key, key, false, [name], 2), `${key} still on the strip was ticked`);
      for (const chore of ['soil', 'seed', 'clear', 'bed']) check(!stepDone(chore, key, false, [], 2), `${chore} pushed aside by ${key} was ticked`);
    }
  },
  'somebody who follows the strip is told to look closely on the first day, after the first sale'() {
    for (let seed = 1; seed <= 20; seed += 1) {
      take(core.newGame({ seed, tester: 'P1', phone: seed % 2 === 0, numbers: {} }));
      page.held = '';
      firstChores();
      serve(() => jar().key);
      pass(() => { quiet(); water(); return up('Look'); }, 'the look lesson');
      check(view.clock.day === 1 && view.phase === 'awake', `seed ${seed}: look came on day ${view.clock.day}`);
      says('look', 'table', 'look-Tray1');
      check(jar().grams > 0, `seed ${seed}: there is nothing in the jar to look at`);
    }
  },
  'random players never see a lesson where it should not be'() {
    for (let seed = 1; seed <= 100; seed += 1) randomRun(seed);
    const counts = Object.entries(tally).map(([name, t]) => `${name} shown ${t.shown}, done ${t.done}, gone ${t.gone}`).join('; ');
    console.log(`    ${counts}`);
    for (const [name, t] of Object.entries(tally)) check(t.shown >= 5 && t.done >= 3 && t.gone >= 3, `too few of ${name} to test anything: ${counts}`);
  },
  'cash counts up without going back, and ends on the exact sum'() {
    for (const [from, to] of [[0, 4000], [12550, 16550], [0, 250], [9999, 10000], [500, 500], [7000, 3000]]) {
      check(countAt(from, to, 0) === from && countAt(from, to, -1) === from, `a count from ${from} starts there`);
      check(countAt(from, to, 1) === to && countAt(from, to, 3) === to, `a count to ${to} ends there`);
      let last = from;
      for (let i = 1; i <= 60; i += 1) {
        const now = countAt(from, to, i / 60);
        check(Number.isInteger(now), `${from} to ${to}: ${now} is not whole cents`);
        check(to >= from ? now >= last && now <= to : now <= last && now >= to, `${from} to ${to} went from ${last} to ${now}`);
        last = now;
      }
    }
    // A sale's worth of cash steps in whole dollars, so the cents don't flicker.
    for (let i = 1; i < 30; i += 1) check(countAt(2000, 6000, i / 30) % 100 === 0, 'a big sum counts in whole dollars');
    // While the count runs, the words follow the sum on the strip, and the bar the jar.
    const sums = { view: { jar: { cents: 9000 }, rent: { cents: 8000 } }, core };
    check(rentProgress(sums, 7000).text.includes('of') && !rentProgress(sums, 7000).made, 'the rent is not covered until the count gets there');
    check(rentProgress(sums, 7000).part === 1, 'the bar shows the jar itself');
    check(rentProgress(sums).made && rentProgress(sums).text.includes('rent covered'), 'the rent is covered once it is');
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
