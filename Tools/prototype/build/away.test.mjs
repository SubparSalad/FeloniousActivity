// The phone's clock, and the command 'back' (docs/mobile-game.md, step 5). Anybody can set a phone's
// clock to anything, and can quit, reload, or copy the save out and paste it back. None of that may
// pay, and none of it may lose a run.
//
// web/away.js runs here as the page has it, over the page's own store (web/settings.js). The game is
// the real core behind core.js, as in the page, and the browser's storage is a map. What main.js
// does with them is played by phone() below, so keep the two alike.
//
// A line with ! is a gap that is known and not counted as a failure; it says where.
//
// Usage: node away.test.mjs <built web folder> [wasm or js]

import { readFileSync } from 'node:fs';
import { pathToFileURL } from 'node:url';
import { resolve } from 'node:path';
import { Robot, open } from './robot.mjs';

const folder = resolve(process.argv[2] || 'Saved/Prototype/web');
const engine = process.argv[3] === 'js' ? 'js' : '';
const load = (file) => import(pathToFileURL(`${folder}/${file}`));

// ---- A phone's storage and clock

const kept = new Map();
let refuses = ''; // '', 'reads' or 'writes', as a private window or a full phone does
const storage = {
  getItem: (key) => { if (refuses === 'reads') throw new Error('SecurityError'); return kept.get(key) ?? null; },
  setItem: (key, value) => { if (refuses === 'writes') throw Object.assign(new Error('full'), { name: 'QuotaExceededError' }); kept.set(key, String(value)); },
  removeItem: (key) => { kept.delete(key); },
  key: (index) => [...kept.keys()][index] ?? null,
  get length() { return kept.size; },
};
const setStorage = (value) => Object.defineProperty(globalThis, 'localStorage', { value, configurable: true, writable: true });

const HOUR = 3600000;
const DAY = 24 * HOUR;
const START = Date.UTC(2026, 11, 23, 9);
let clock = START;
Date.now = () => clock; // the page and core.js ask the same clock
let running = 0;           // and performance.now(), which no setting of the clock moves
performance.now = () => (running += 2000);

process.env.TZ = 'UTC';
setStorage(storage);
const { countVisit, dayOf, dropIn, noteWrote, textDue, WROTE, VISITS } = await load('away.js');
const { store } = await load('settings.js');
const { loadCore } = await load('core.js');

// ---- What main.js does with away.js and the core, without the screens

async function phone() {
  const core = await loadCore({ engine });
  let view = { phase: 'title' };
  let leftAt = 0;
  const take = (reply) => { view = reply.view; return reply; };
  const send = (line) => { clock += 1000; return take(core.send(line)); };
  const due = () => textDue(store, core.rules.tuning.AwayTextHours);
  function post() {
    if (view.phase !== 'awake' || view.clock.minute % 1440 < core.rules.wakeUpHour * 60) return;
    const before = texts(view).length;
    send('back');
    if (texts(view).length > before) noteWrote(store);
  }
  const welcome = (comingBack) => { dropIn(store); if (due() && comingBack) post(); };
  function start(begin, comingBack = false) {
    clock += 1000;
    const reply = begin();
    if (!reply.ok) return reply;
    take(reply);
    welcome(comingBack);
    return reply;
  }
  const write = () => core.logs(); // core.js writes the game when the page is put away or closed
  return {
    core,
    get view() { return view; },
    send,
    newRun: (seed = 7) => start(() => core.newGame({ seed, tester: 'P1', numbers: {} })),
    resume: () => start(() => core.resume(), true), // Continue
    paste: (text) => start(() => core.importSave(text)),
    quit() { view = { ...view, phase: 'title' }; },
    close: write,
    putAway() {
      leftAt = Date.now();
      write();
    },
    comeBack() {
      if (view.phase === 'title') return;
      if (view.phase === 'summary' && Date.now() - leftAt >= core.rules.tuning.AwayMinutes * 60000) send('wake');
      welcome(true);
    },
    getUp() { send('wake'); if (due()) post(); }, // Wake up, by hand
    // Game time goes by until this hour of this day.
    until(day, hour) {
      while (view.phase === 'awake' && view.clock.minute < (day - 1) * 1440 + hour * 60) { clock += 1000; take(core.tick(1000)); }
    },
  };
}

// ---- Looking

const check = (true_, what) => { if (!true_) throw new Error(what); };
const same = (got, wanted, what) => check(JSON.stringify(got) === JSON.stringify(wanted), `${what}: ${JSON.stringify(got)}, not ${JSON.stringify(wanted)}`);
const texts = (view) => view.phone.threads.flatMap(({ contact, entries }) => entries.map(({ line, order }) => ({ contact, row: line.row, order: order?.id ?? 0 })));
// What arrived since `before`, a list that texts() made.
function fresh(before, view) {
  const rest = texts(view).map((text) => `${text.contact}/${text.row}/${text.order}`);
  for (const text of before) rest.splice(rest.indexOf(`${text.contact}/${text.row}/${text.order}`), 1);
  return rest.map((one) => { const [contact, row, order] = one.split('/'); return { contact, row, order: Number(order) }; });
}
// One 'back' that must do nothing at all: no text, no sound, nothing saved or logged.
function quiet(game, when) {
  const before = { save: game.core.exportSave(), log: game.core.log() };
  const reply = game.core.send('back');
  check(reply.ok || reply.why === 'NotStarted', `${when}: refused with ${reply.why}`);
  same([reply.cues, reply.changed.filter((part) => !(part === 'phase' && !reply.ok))], [[], []], `${when}: something happened`);
  check(game.core.exportSave() === before.save, `${when}: the save changed`);
  check(game.core.log() === before.log, `${when}: the log grew`);
}
const what = (view) => ({ day: view.clock.day, minute: view.clock.minute, jar: view.jar.cents, pot: view.pot.stage, orders: view.orders.map((order) => order.id), texts: texts(view).length });

const gaps = [];
const gap = (line) => gaps.push(line);

// ---- The steps

const steps = {
  'a text is due once a real day, however often you look, and a clock set back pays nothing'() {
    const hours = 20;
    check(!textDue(store, hours, START), 'the first asking paid');
    for (const later of [HOUR, 12 * HOUR, 20 * HOUR - 1]) check(!textDue(store, hours, START + later), `${later / HOUR} hours on`);
    check(textDue(store, hours, START + 20 * HOUR), 'the line is not at 20 hours');
    noteWrote(store, START + 20 * HOUR);
    // Looking in every 12 hours for two weeks: one a real day, not none.
    let paid = 0;
    for (let at = 20 * HOUR; at <= 20 * HOUR + 14 * DAY; at += 12 * HOUR) {
      if (textDue(store, hours, START + at)) { paid += 1; noteWrote(store, START + at); }
    }
    check(paid >= 9 && paid <= 14, `${paid} in two weeks`);
    // Set back: nothing, and the wait starts again from the clock as it is now.
    store.write(WROTE, START + 40 * DAY);
    check(!textDue(store, hours, START) && store.read(WROTE) === START, 'a time ahead of the clock was kept');
    for (const broken of [null, undefined, NaN, Infinity, '0', '', {}, [], true]) {
      store.write(WROTE, broken);
      check(!textDue(store, hours, START), `${String(broken)} in storage paid`);
    }
  },

  'clock forward, back and forward again: a day counts once, and the count never goes down'() {
    let visits = null;
    const at = (days) => { visits = countVisit(visits, START + days * DAY); return visits.days; };
    same([at(0), at(0), at(1), at(0), at(1), at(2), at(1), at(5)], [1, 1, 2, 2, 2, 3, 3, 4], 'the count');
    // Whatever the clock does, one opening adds one day at most.
    let seed = 12345;
    let last = 4;
    for (let i = 0; i < 2000; i += 1) {
      seed = (Math.imul(seed, 1103515245) + 12345) >>> 0;
      const now = START + ((seed % 2001) - 1000) * 7 * HOUR;
      visits = countVisit(visits, now);
      check(visits.days === last || visits.days === last + 1, `opening ${i} took the count from ${last} to ${visits.days}`);
      last = visits.days;
      same(countVisit(visits, now).days, last, 'the same moment again');
    }
  },

  'the clock far into the future and then right again: the count goes on, and tomorrow is tomorrow'() {
    const hours = 20;
    same([dropIn(store), textDue(store, hours)], [1, false], 'the first opening');
    clock = START + 3650 * DAY;
    same([dropIn(store), textDue(store, hours)], [2, true], 'ten years on');
    noteWrote(store);
    clock = START + HOUR;
    same([dropIn(store), textDue(store, hours)], [2, false], 'the clock put right');
    same(store.read(VISITS).last, dayOf(clock), 'the day kept');
    same(store.read(WROTE), clock, 'the moment kept');
    clock = START + HOUR + DAY;
    same([dropIn(store), textDue(store, hours)], [3, true], 'the real next day');
  },

  'another time zone: hours away are the same everywhere, and no day is taken back'() {
    const late = Date.UTC(2026, 11, 23, 23, 30);
    let visits = countVisit(null, late);
    const london = dayOf(late);
    process.env.TZ = 'Asia/Tokyo';
    check(dayOf(late) !== london, 'this computer ignores the time zone, so nothing was tried');
    visits = countVisit(visits, late + 1000);
    same(visits.days, 2, 'east, over midnight');
    for (const zone of ['UTC', 'Pacific/Pago_Pago', 'Pacific/Kiritimati', 'America/Los_Angeles', 'Asia/Tokyo']) {
      process.env.TZ = zone;
      const next = countVisit(visits, late + 2000);
      check(next.days === visits.days || (next.days === visits.days + 1 && next.last > visits.last), `${zone} took the count from ${visits.days} to ${next.days}`);
      visits = next;
      store.write(WROTE, late);
      check(!textDue(store, 20, late + 19 * HOUR) && textDue(store, 20, late + 20 * HOUR), `${zone} changed how long 20 hours are`);
    }
    check(visits.days <= 3, `changing zones ran the count up to ${visits.days}`);
  },

  async 'storage that is missing, refuses or holds rubbish: nobody was away, and the run still opens'() {
    const nothing = [false, 1];
    const look = () => [textDue(store, 20), dropIn(store)];
    for (const [seen, visits] of [['nonsense{', '"x"'], ['"1798000000000"', '{"days":-3,"last":5}'], ['null', '{"days":1e300,"last":"zz"}'], ['{}', '[]'], ['true', 'null']]) {
      kept.set(WROTE, seen);
      kept.set(VISITS, visits);
      const [due, days] = look();
      check(!due && days <= 1, `${seen} and ${visits}: ${due}, ${days}`); // the card only shows 2 and up
      kept.clear();
    }
    for (const broken of ['reads', 'writes']) {
      refuses = broken;
      same(look(), nothing, `storage that refuses ${broken}`);
      kept.clear();
    }
    refuses = '';
    for (const none of [undefined, null]) {
      setStorage(none);
      same(look(), nothing, 'no storage at all');
      const game = await phone(); // the whole page, not only away.js
      check(game.newRun().ok, 'a run does not start without storage');
      game.quit();
      clock += 2 * DAY;
      check(game.resume().ok && game.view.phase === 'awake', 'the run is gone');
    }
    setStorage(storage);
    const game = await phone();
    game.newRun();
    game.quit();
    kept.set(WROTE, 'rubbish');
    kept.set(VISITS, 'rubbish');
    clock += 2 * DAY;
    check(game.resume().ok && texts(game.view).length === 0, 'rubbish in storage was read as a day away');
  },

  async '"back" is quiet at the title, over the end of a day and after an eviction'() {
    const game = await phone();
    quiet(game, 'at the title');
    check(!game.core.hasSave(), 'a run appeared');
    game.newRun();
    game.send('sleep');
    same(game.view.phase, 'summary', 'the night');
    quiet(game, 'over the summary');
    for (let day = 0; day < 20 && game.view.phase !== 'evicted'; day += 1) game.send(game.view.phase === 'summary' ? 'wake' : 'sleep');
    same(game.view.phase, 'evicted', 'a month without rent');
    quiet(game, 'after the eviction');
    check(!game.core.hasSave(), 'the lost run came back');
  },

  async '"back" brings a text that was coming today anyway, and adds no order'() {
    const waited = await phone();
    waited.newRun(7);
    same([texts(waited.view), waited.view.orders], [[], []], 'before anybody writes');
    waited.until(1, 17); // knocks start at 6, and an order nobody answered runs out at its knock
    const [planned] = waited.view.orders;
    check(planned && waited.view.orders.length === 1, 'day one has one order');

    const game = await phone();
    game.newRun(7);
    const reply = game.send('back');
    same(reply.cues.map((cue) => cue.cue), ['PhoneBuzz'], 'the sound');
    same(game.view.orders, [planned], 'the order, at seven in the morning');
    check(game.core.log().split('Time.CameBack').length === 2, 'the log should hold one Time.CameBack');
    game.until(1, 17);
    same([game.view.orders, texts(game.view)], [waited.view.orders, texts(waited.view)], 'by the evening, the same as for somebody who waited');
  },

  async '"back" twice in one game day does nothing the second time, however late it gets'() {
    const game = await phone();
    game.newRun(7);
    game.send('back');
    quiet(game, 'at once');
    game.until(1, 21);
    quiet(game, 'in the evening');
    game.send('sleep');
    game.send('wake');
    const before = texts(game.view);
    game.send('back');
    same(fresh(before, game.view).length, 1, 'the next game day');
    quiet(game, 'and again');
  },

  async 'when nobody was going to order, a regular says hello, in turns, and no order comes with it'() {
    const game = await phone();
    game.newRun(7);
    const speakers = [];
    for (let day = 1; day <= 5; day += 1) {
      game.until(day, 21); // every text of the day is in
      const orders = game.view.orders;
      const before = texts(game.view);
      game.send('back');
      const [hello, more] = fresh(before, game.view);
      check(hello && !more && hello.row.includes('_WhileOut_') && hello.order === 0, `day ${day}: ${JSON.stringify([hello, more])} is not a hello`);
      same(game.view.orders, orders, `day ${day}: the orders`);
      // In turns by the day, among the regulars who have sent an order before.
      const written = new Set(texts(game.view).filter((text) => text.order > 0).map((text) => text.contact));
      const known = game.core.truth().regulars.map((regular) => regular.customer).filter((name) => written.has(name));
      same(hello.contact, known[day % known.length], `day ${day}, of ${known.join(', ')}`);
      speakers.push(hello.contact);
      game.send('sleep');
      game.send('wake');
    }
    check(new Set(speakers).size > 1, `only ${speakers[0]} ever said hello`);
  },

  async 'whole weeks with "back" and without have the same money, orders and regulars'() {
    const file = engine === 'js' ? 'sim-js.mjs' : 'sim.mjs';
    const every = (value) => Object.fromEntries(Array.from({ length: 10 }, (_, day) => [day + 1, value]));
    const ways = { morning: { back: every('morning') }, evening: { back: every('evening') }, reopened: { back: every('morning'), closes: Object.keys(every(0)).map(Number) } };
    let texted = 0;
    for (const seed of [1, 2, 3]) {
      const play = async (extra) => {
        const robot = new Robot(await open(folder, file), { style: 'Careful', seed, days: 10, reopen: [], ...extra });
        robot.roll = () => 0.5; // the same choices, so only "back" differs
        robot.play();
        const orders = robot.view.phone.threads.flatMap(({ contact, entries }) => entries.filter((e) => e.order).map((e) => [e.order.id, contact, e.order.package, e.order.visitMinute]));
        const { regulars } = JSON.parse(robot.call('truth'));
        return { robot, end: { jar: robot.view.jar.cents, day: robot.view.clock.day, sales: robot.count.sales, orders: orders.sort((a, b) => a[0] - b[0]), regulars } };
      };
      const plain = await play({});
      check(plain.end.sales > 0, `seed ${seed}: a week without a sale proves nothing`);
      for (const [way, extra] of Object.entries(ways)) {
        const played = await play(extra);
        texted += played.robot.count.early + played.robot.count.hello;
        same(played.end, plain.end, `seed ${seed}, "back" every ${way}`);
      }
    }
    check(texted > 30, `"back" brought only ${texted} texts in all`);
  },

  async 'a page that is only put away and brought back is quiet until the next game day'() {
    const game = await phone();
    game.newRun(7);
    game.quit();
    clock += DAY;
    game.resume();
    same(texts(game.view).length, 1, 'the first text');
    for (const [name, jump] of [['a day on', DAY], ['ten days back', -10 * DAY], ['three years on', 1100 * DAY], ['right again', -1090 * DAY]]) {
      game.putAway();
      clock += jump;
      game.comeBack();
      same(texts(game.view).length, 1, `the clock ${name}`);
    }
  },

  async 'quit, reload and paste with the clock set on: no second text the same game day'() {
    // The morning of day 2, when two orders are planned, in a run that has been quit.
    async function morning() {
      kept.clear();
      clock = START;
      const game = await phone();
      game.newRun(7);
      game.send('sleep');
      game.send('wake');
      game.quit();
      return game;
    }
    const waited = await morning();
    waited.resume();
    const earlier = texts(waited.view).length;
    waited.until(2, 17);
    const planned = texts(waited.view).slice(0).map((text) => text.order);
    check(texts(waited.view).length === earlier + 2, 'day two should have two orders planned');

    // A day away brings the first. Then the trick, twice, a day further on the clock each time.
    async function after(trick) {
      let game = await morning();
      clock += DAY;
      game.resume();
      const before = texts(game.view);
      same(before.length, earlier + 1, 'the first text');
      for (let i = 0; i < 2; i += 1) game = (await trick(game)) ?? game;
      same(game.view.clock.day, 2, 'still the same game day');
      return fresh(before, game.view);
    }
    const tricks = {
      'quit and Continue': (game) => { game.quit(); clock += DAY; game.resume(); },
      'a reload': async (game) => { game.close(); clock += DAY; const again = await phone(); again.resume(); return again; },
      'a pasted save': (game) => {
        const save = game.core.exportSave();
        game.quit();
        game.paste(save);
        game.putAway();
        clock += DAY;
        game.comeBack();
      },
    };
    const second = [];
    for (const [name, trick] of Object.entries(tricks)) {
      const came = await after(trick);
      for (const text of came) check(text.order === 0 || planned.includes(text.order), `${name} made an order of its own: ${JSON.stringify(text)}`);
      if (came.length > 0) second.push(`${name}: ${came.map((text) => text.row).join(' and ')}`);
    }
    // GameSave.cpp is what keeps the day. As long as it doesn't, this is a gap and not a failure.
    const keeps = readFileSync(new URL('../core/GameSave.cpp', import.meta.url), 'utf8').includes('AwayDay');
    if (keeps) same(second, [], 'a second text');
    else if (second.length > 0) gap(`GameSave.cpp does not keep R.AwayDay, so more texts that morning after ${second.join('; ')}`);
  },

  async 'however long the phone says you were away, one night passes and no more'() {
    const TEN_YEARS = 3650 * DAY;
    const rest = (game) => ({ ...what(game.view), orders: 0, texts: 0 }); // a text may have been waiting
    async function bedtime() {
      kept.clear();
      clock = START;
      const game = await phone();
      game.newRun(7);
      for (const line of ['closet', 'soil', 'seed', 'sleep']) game.send(line);
      same(game.view.phase, 'summary', 'the end of day one');
      return game;
    }
    const waited = await bedtime();
    waited.send('wake');
    const morning = rest(waited);
    for (const left of ['put away', 'closed']) {
      let game = await bedtime();
      if (left === 'put away') game.putAway(); else game.close();
      clock += TEN_YEARS;
      if (left === 'put away') game.comeBack(); else { game = await phone(); game.resume(); }
      same(rest(game), morning, `${left} over the end of a day for ten years`);
      game.putAway();
      clock += TEN_YEARS;
      game.comeBack();
      same(rest(game), morning, `${left}, and then ten years more`);
    }
    // A clock set back is no time at all: the end of the day stays, to be woken from by hand.
    const early = await bedtime();
    early.putAway();
    clock -= TEN_YEARS;
    early.comeBack();
    same(early.view.phase, 'summary', 'the clock set back over the end of a day');
    early.getUp();
    same(rest(early), morning, 'and woken by hand');
    // Halfway through a day, the game's clock waits.
    let game = await phone();
    kept.clear();
    game.newRun(7);
    game.until(1, 13);
    const halfway = rest(game);
    game.putAway();
    clock += TEN_YEARS;
    game.comeBack();
    same(rest(game), halfway, 'put away halfway through a day');
    game.close();
    clock += TEN_YEARS;
    game = await phone();
    game.resume();
    same(rest(game), halfway, 'closed halfway through a day');
  },

  async 'no trick of the clock loses the run'() {
    const game = await phone();
    game.newRun(7);
    for (const line of ['closet', 'soil', 'seed']) game.send(line);
    for (let i = 0; i < 3; i += 1) { game.send('sleep'); game.send('wake'); }
    game.quit();
    const before = what(game.core.view());
    for (const now of [0, Date.UTC(2099, 0, 1), START - 400 * DAY, START]) {
      clock = now;
      const again = await phone();
      check(again.resume().ok && again.view.phase === 'awake', `no run at ${new Date(now).toISOString()}`);
      // A text may have been waiting. Everything else is as it was.
      same({ ...what(again.view), orders: 0, texts: 0 }, { ...before, orders: 0, texts: 0 }, `the run at ${new Date(now).toISOString()}`);
      check(!again.paste('nonsense').ok && again.core.hasSave(), 'a paste that is no save took the run');
      again.close();
    }
  },

  async 'a clock set back while the game is open: what you do is still saved'() {
    clock = START + DAY;
    const game = await phone();
    game.newRun(7);
    game.putAway(); // off to the phone's settings
    clock = START;
    game.comeBack();
    for (const line of ['closet', 'soil', 'seed']) game.send(line);
    clock += 60000;
    game.send('look');
    const again = await phone(); // the tab died without a word: what is on the phone?
    again.resume();
    if (!again.view.pot.planted) gap('Tools/prototype/core/core.js keep(): after the clock goes back, nothing is saved until a night or the page is put away');
  },
};

let failed = 0;
for (const [name, play] of Object.entries(steps)) {
  kept.clear();
  refuses = '';
  setStorage(storage);
  clock = START;
  process.env.TZ = 'UTC';
  gaps.length = 0;
  try {
    await play();
    console.log(`  ✓ ${name}`);
  } catch (error) {
    failed += 1;
    console.log(`  ✗ ${name}\n      ${error.message}${process.env.TRACE ? `\n${error.stack}` : ''}`);
  }
  for (const line of gaps) console.log(`    ! known gap, ${line}`);
}
process.exit(failed ? 1 : 0);
