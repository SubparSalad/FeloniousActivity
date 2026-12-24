// Plays the moments a normal week skips, through core.js as the page does, and checks
// what the player would see: staying up too late, losing the flat, a dead plant, a bag
// that came out light, a customer nobody answered, a save opened halfway through a sale.
//
// Tools/test-prototype.sh runs it. By hand, on a folder made by Tools/build-prototype.sh:
//   node Tools/prototype/build/scenarios.mjs Saved/Prototype/web [wasm or js] [part of a name]

import { readFileSync, readdirSync, statSync } from 'node:fs';
import { pathToFileURL } from 'node:url';
import { resolve } from 'node:path';
import { Robot, open } from './robot.mjs';
import { atFirstTouch } from './first-touch.mjs';

const folder = resolve(process.argv[2] || 'Saved/Prototype/web');
const { loadCore } = await import(pathToFileURL(`${folder}/core.js`));
const { createNumbers } = await import(pathToFileURL(`${folder}/numbers.js`));
const core = await loadCore({ engine: process.argv[3] });
const table = (path) => readFileSync(new URL(`../../../${path}`, import.meta.url), 'utf8');

// ---- A pair of hands

let view = {};
let heard = []; // every cue since the last forget()

const check = (true_, what) => { if (!true_) throw new Error(what); };
const same = (got, wanted, what) => check(JSON.stringify(got) === JSON.stringify(wanted), `${what}: ${JSON.stringify(got)}, not ${JSON.stringify(wanted)}`);
const take = (reply) => { view = reply.view; heard.push(...reply.cues); return reply; };
const forget = () => { heard = []; };
const cues = (name) => heard.filter((cue) => cue.cue === name);
const said = (situation) => cues('Say').some((cue) => cue.line.row.includes(`_${situation}_`));
const texted = (contact, situation) => view.phone.threads.some((t) => t.contact === contact && t.entries.some((e) => e.line.row.includes(`_${situation}_`)));

function start(seed = 7, numbers = {}, phone = false) {
  forget();
  take(core.newGame({ seed, tester: 'P1', numbers, phone }));
}
function send(command) {
  const reply = take(core.send(command));
  check(reply.ok, `"${command}" was refused: ${reply.why}`);
  return reply;
}
function refused(command, why) {
  const before = core.exportSave();
  const reply = take(core.send(command));
  same(reply.why, why, `"${command}" should be refused`);
  if (why !== 'BagTooLight') same(core.exportSave() === before, true, `"${command}" was refused, so nothing should have changed`);
}
const wait = (ms) => { for (let left = ms; left > 0; left -= 100) take(core.tick(Math.min(100, left))); };
function until(done, what, mostSeconds = 2400) {
  for (let i = 0; i < mostSeconds; i += 1) {
    if (done()) return;
    take(core.tick(1000));
  }
  throw new Error(`waited ${mostSeconds} seconds for ${what}`);
}
const hour = () => view.clock.hour + view.clock.minuteOfHour / 60;
const untilHour = (wanted) => until(() => hour() >= wanted, `${wanted}:00`);
function nextDay() { send('sleep'); if (view.phase === 'summary') send('wake'); }

const pour = (seconds) => { for (let i = 0; i < seconds * 4; i += 1) { send('pour 250'); take(core.tick(250)); } send('pour end'); };
// Holds the can until water runs out of the bottom.
const pourFull = () => { do { send('pour 250'); take(core.tick(250)); } while (!view.pot.dripping); send('pour end'); };
const setLamp = () => { send(`lamp ${(view.pot.heightCm + core.rules.lamp.bestGapCm).toFixed(1)}`); send('lamp end'); };
function plant(water = () => pour(1.2)) { for (const command of ['closet', 'soil', 'seed']) send(command); water(); setLamp(); }
// Moves the lamp up with the plant until this hour, so only the water can go wrong.
function tendLampUntil(wanted) { while (hour() < wanted) { setLamp(); untilHour(Math.min(wanted, hour() + 1)); } }
// Goes to bed. Gives back the row of the night's plant line, or nothing.
function plantLineTonight() { send('sleep'); return view.summary.plantLine ? view.summary.plantLine.row : ''; }
// Fills the pan until the display reads the wanted weight, as a careful player does.
function weigh(size, grams = 0) {
  send(`size ${size}`);
  const wanted = grams || view.scale.targetGrams;
  for (let i = 0; i < 400; i += 1) {
    const short = wanted - view.scale.reading;
    if (Math.abs(short) < core.rules.scale.stepGrams / 2) return;
    const grab = Math.abs(short) > 2 ? 'handful' : Math.abs(short) > 0.45 ? 'pinch' : 'crumb';
    send(`${short > 0 ? 'add' : 'take'} ${grab}`);
  }
  throw new Error(`the scale never read ${wanted} g`);
}
// Puts every last bud of the tray on the pan.
const emptyOntoPan = () => { while (take(core.send('add handful')).ok); };
const newestBag = () => view.bags[view.bags.length - 1].number;
// Buds come off wet: everything in the basket goes on the line, comes down once the stems snap, and is in the tray.
function dryHarvest() {
  const branches = () => view.drying.line.branches;
  const ids = branches().filter((branch) => branch.place === 'basket').map((branch) => branch.id);
  ids.forEach((id, i) => send(`clip ${id} line ${i * 220}`));
  for (let night = 0; night < 4 && branches().some((branch) => branch.stem === 'bends' || branch.stem === 'creaks'); night += 1) nextDay();
  for (const id of ids) send(`down ${id}`);
}
// A day-one player with a stash, a first order and whatever bag was asked for.
function firstOrder(seed = 7, numbers = {}, phone = false) {
  start(seed, numbers, phone);
  send('closet');
  send('stash');
  until(() => view.orders.length > 0, 'the first order');
  return view.orders[0];
}
function meetFirst(seed = 7, price = 0) {
  const order = firstOrder(seed);
  if (price) send(`price ${price}`);
  send(`accept ${order.id}`);
  weigh(order.package);
  send('seal');
  until(() => view.door.knocking, 'the knock');
  send('door open');
  same(view.door.caller.customer, order.customer, 'who is at the door');
  return order;
}
// Sells the first customer a bag that weighs this share of what it says, at the lowest price.
function sellOddBag(share) {
  const order = firstOrder();
  send(`price ${core.rules.price.minCents}`);
  send(`accept ${order.id}`);
  weigh(order.package, core.rules.packages.find((p) => p.row === order.package).grams * share);
  send('seal');
  until(() => view.door.knocking, 'the knock');
  send('door open');
  forget();
  send(`offer ${newestBag()}`);
  same(cues('Cash').length, 1, 'money changed hands');
  return order.customer;
}

// ---- What can happen

const scenarios = {
  'Nobody opens the closet: the door creaks, and the night says so'() {
    start();
    wait(core.rules.tuning.NudgeClosetSeconds * 1000 - 1000);
    same(cues('Nudge').length, 0, 'nudges before their time');
    wait(1500);
    same(cues('Nudge').map((cue) => cue.step), ['OpenCloset'], 'the nudge');
    send('sleep');
    same(view.summary.plantLine.row, 'Narrator_Summary_NothingPlanted_01', 'the plant line');
    same(view.summary.moneyLine, null, 'the money line');
  },

  'A tester label is letters and digits, whatever was sent'() {
    start();
    take(core.send('new 7 a=b"x\\9'));
    same(core.truth().tester, 'abx9', 'the label');
    check(!core.log().includes('a=b'), 'the session log has only the cleaned label');
  },

  'Staying up until 2 in the morning ends the day on the floor'() {
    start();
    plant();
    until(() => view.phase !== 'awake', 'the end of the night');
    same([view.phase, view.summary.passedOut, view.summary.day], ['summary', true, 1], 'the summary');
    check(view.summary.moneyLine.row.includes('Summary_PassedOut'), 'the money line is about passing out');
    send('wake');
    same([view.clock.day, view.clock.hour, view.clock.minuteOfHour], [2, core.rules.wakeUpHour, 0], 'the morning after');
  },

  'With product to sell, the yawn waits until nobody else will text today'() {
    // Three first days of turning everybody down: a text can come right up to the first knocks.
    for (let seed = 1; seed <= 3; seed += 1) {
      start(seed);
      plant();
      const yawns = () => cues('Nudge').filter((cue) => cue.step === 'SkipQuiet').length;
      let texts = 0;
      while (hour() < core.rules.visitFirstHour) {
        take(core.tick(1000));
        for (const order of view.orders.filter((o) => o.status === 'Texted')) { send(`decline ${order.id}`); texts += 1; }
        if (view.phone.unread > 0) send('phone');
        for (const thread of view.phone.threads) if (thread.unread > 0) send(`read ${thread.contact}`);
        if (hour() < core.rules.visitFirstHour) same([yawns(), view.mattress.lit], [0, false], `sent to bed at ${view.clock.hour}:00 with ${texts} texts so far`);
      }
      check(texts > 0, 'somebody texted before the evening');
      wait((core.rules.tuning.NudgeQuietSeconds + 1) * 1000);
      same([yawns(), view.mattress.lit], [1, true], 'the yawn and the light once the evening is quiet');
    }
  },

  'A quiet room gets a thought: each one once in a run, in its own part of the day, and never over what waits for you'() {
    const gap = core.rules.tuning.QuietThoughtSeconds;
    const part = () => (hour() < 12 ? 'Morning' : hour() < 17 ? 'Afternoon' : 'Evening');
    const thoughts = () => cues('Say').filter((cue) => cue.line.row.includes('_Quiet_'));
    start(7, {}, true);
    wait((gap + 5) * 1000);
    same(thoughts().length, 0, 'thoughts while the closet waits to be opened');
    // Fresh soil is moist, so somebody who doesn't water at once has nothing to do either.
    plant(() => {});
    forget();
    wait((gap + 1) * 1000);
    same(thoughts().length, 1, 'thoughts beside a seed in fresh soil');
    start(7, {}, true);
    plant();
    forget();
    // The page says every so often that somebody stands at the plant. That is still a quiet room.
    // The count began with the seed, so the watering's second or two are part of it.
    for (let second = 1; second < gap - 2; second += 1) { wait(1000); if (second % 5 === 0) send('look'); }
    same(thoughts().length, 0, 'thoughts before their time');
    wait(3500);
    same(thoughts().map((cue) => [cue.where, cue.line.speaker]), [['thought', 'Player']], 'the first thought');
    // Something you do holds the next one back a little, and doesn't start the whole wait over.
    const after = core.rules.tuning.QuietThoughtAfterTouchSeconds;
    wait((gap - 4) * 1000);
    send('phone');
    forget();
    wait((after - 1) * 1000);
    same(thoughts().length, 0, 'thoughts right after you did something');
    wait(1500);
    same(thoughts().length, 1, 'thoughts a little after you did something');

    const heardIn = {}, seen = ['Player_Quiet_Morning_01', 'Player_Quiet_Morning_02'];
    let quiet = 0, longest = 0;
    for (let day = 1; day <= 5; day += 1) {
      forget();
      while (view.phase === 'awake' && hour() < 21) {
        const before = heard.length, waits = view.phone.unread > 0 || view.door.knocking || view.door.caller || view.mattress.lit;
        take(core.tick(250));
        const fresh = heard.slice(before);
        for (const cue of fresh.filter((c) => c.cue === 'Say' && c.line.row.includes('_Quiet_'))) {
          check(!waits, `a thought at ${view.clock.hour}:00 on day ${day} while something waited for you`);
          check(!seen.includes(cue.line.row), `${cue.line.row} came twice`);
          check(cue.line.row.includes(`_Quiet_${part()}_`), `${cue.line.row} at ${view.clock.hour}:00`);
          seen.push(cue.line.row);
          heardIn[part()] = (heardIn[part()] || 0) + 1;
        }
        quiet = waits || fresh.length ? 0 : quiet + 0.25;
        if (day === 1) longest = Math.max(longest, quiet);
        if (view.phone.unread > 0) { send('phone'); for (const thread of view.phone.threads) if (thread.unread > 0) send(`read ${thread.contact}`); }
        for (const order of view.orders.filter((o) => o.status === 'Texted')) send(`decline ${order.id}`);
        if (view.pot.soilLook === 'pale') { pour(1.2); }
      }
      // A run that is closed and opened again goes on where it was: nothing is said a second time.
      take(core.importSave(core.exportSave()));
      nextDay();
    }
    check(longest < 30, `day 1 was silent for ${longest} seconds, and docs/browser/mobile-quality.md says never 30`);
    same(Object.keys(heardIn).sort(), ['Afternoon', 'Evening', 'Morning'], 'the parts of the day with thoughts');
  },

  'With nothing left to sell, the yawn comes after a quiet stretch'() {
    // The stash jar holds 8 g, so a first quarter leaves less than anybody orders.
    let seed = 1;
    while (firstOrder(seed).package !== 'Quarter') { seed += 1; check(seed < 40, 'nobody wanted a quarter'); }
    plant();
    send(`price ${core.rules.price.minCents}`);
    send(`accept ${view.orders[0].id}`);
    weigh('Quarter');
    send('seal');
    until(() => view.door.knocking, 'the knock');
    send('door open');
    send(`offer ${newestBag()}`);
    same([view.bags.length, cues('Cash').length], [0, 1], 'the quarter is sold');
    forget();
    send('sleep');
    send('wake');
    for (const thread of view.phone.threads) if (thread.unread > 0) send(`read ${thread.contact}`);
    // Standing in front of the plant, which the page reports as a look every so often, is still a quiet stretch.
    const looks = core.rules.tuning.LookAgainSeconds;
    for (let second = 1; second < core.rules.tuning.NudgeQuietSeconds; second += 1) {
      wait(1000);
      if (second % looks === 0) send('look');
      if (second === 5) for (const command of ['phone', 'count']) send(command);
    }
    same(cues('Nudge').length, 0, 'nudges before their time');
    wait(1000);
    same([cues('Nudge').map((cue) => cue.step), view.mattress.lit], [['SkipQuiet'], true], 'the yawn and the light');
    forget();
    wait(30000);
    same([cues('Nudge').length, view.mattress.lit], [0, true], 'one yawn, and the light stays');
    // The gram left in the jar sells to nobody, so a text can only be turned down.
    for (let day = 2; day < 5 && !view.orders.length; day += 1) { untilHour(core.rules.visitFirstHour); if (!view.orders.length) nextDay(); }
    until(() => view.orders.length > 0, 'the next text');
    same(view.mattress.lit, false, 'the light while a text waits for an answer');
    refused(`accept ${view.orders[0].id}`, 'NothingToSell');
    send(`decline ${view.orders[0].id}`);
  },

  'Rent day without the rent ends the run, and Continue is gone'() {
    start();
    let days = 0;
    while (view.phase !== 'evicted') { nextDay(); days += 1; check(days < 10, 'nobody was evicted in ten days'); }
    check(view.ending.line && view.summary, 'the ending says something and the last day is counted');
    same(core.hasSave(), false, 'a run that ended can be continued');
    same(core.send('door open').why, 'NotAwake', 'opening the door after the end');
    start();
    same([view.phase, view.clock.day], ['awake', 1], 'a new run after an eviction');
  },

  async 'The night before the rent, the cash jar only worries when it is short'() {
    start();
    for (send('sleep'); view.summary.daysUntilRent !== 1; send('sleep')) send('wake');
    check(view.summary.cashCents < view.summary.rentCents, 'somebody who sold nothing is short');
    same(view.summary.moneyLine.row, 'Narrator_Summary_RentTomorrow_01', 'the line with too little in the jar');
    // A careful player has earned the rent by then.
    const robot = new Robot(await open(folder, process.argv[3] === 'js' ? 'sim-js.mjs' : 'sim.mjs'), { style: 'Careful', seed: 1, days: 6, reopen: [] });
    robot.play();
    const night = robot.answers.map((answer) => JSON.parse(answer).view?.summary).find((summary) => summary?.daysUntilRent === 1);
    check(night.cashCents >= night.rentCents, `a careful player is short: ${night.cashCents} of ${night.rentCents}`);
    same(night.moneyLine.row, 'Narrator_Summary_RentTomorrowCovered_01', 'the line with the rent in the jar');
  },

  'Nobody opens the door: the customer texts, and the card says so'() {
    const order = firstOrder();
    send(`accept ${order.id}`);
    until(() => view.door.knocking, 'the knock');
    forget();
    until(() => !view.door.knocking, 'the customer to give up');
    check(texted(order.customer, 'NoAnswer'), 'a text about nobody answering');
    same(cues('CallerLeft').length, 0, 'nobody saw them leave');
    const card = view.phone.threads.find((t) => t.contact === order.customer).entries[0].order;
    same(card.status, 'GaveUp', 'the order card');
    send('sleep');
    same(view.summary.customersLost, 1, 'customers lost');
  },

  'Sleeping through a visit you said yes to loses the customer'() {
    const order = firstOrder();
    send(`accept ${order.id}`);
    same(view.mattress.coming.customer, order.customer, 'who the bed warns about');
    send('sleep');
    same(view.summary.customersLost, 1, 'customers lost');
    forget();
    send('wake');
    check(view.phone.unread > 0 && cues('PhoneBuzz').length === 1, 'the phone buzzes with their text in the morning');
  },

  'Shutting the door on a customer sends them away'() {
    const order = meetFirst();
    forget();
    send('door close');
    same(cues('CallerLeft').map((cue) => cue.how), ['SentAway'], 'how they left');
    check(!texted(order.customer, 'NoAnswer'), 'they were seen, so no text about nobody answering');
    same([view.door.caller, view.bags.length], [null, 1], 'the door and the bag');
  },

  async 'Left standing at an open door, a customer leaves, and nobody says you were out'() {
    const order = meetFirst();
    forget();
    until(() => !view.door.caller, 'the customer to give up');
    same(cues('CallerLeft').map((cue) => cue.how), ['GaveUp'], 'how they left');
    send('sleep');
    same(view.summary.customersLost, 1, 'customers lost');
    check(!texted(order.customer, 'NoAnswer'), 'they saw you, so no text about nobody answering');
    check(core.log().includes(`Visitor.Answered order=${order.id}`), 'the log says the door was opened to them');
    const text = await core.report([core.logs().at(-1).id]);
    check(text.includes('the same plant, bags and cash as in the game'), `the report says: ${text.slice(0, 700)}`);
    check(/^\s*Lost: price, no answer, sent away, too light\s+0, 0, 1, 0\b/m.test(text), `the report counts one customer sent away: ${(text.match(/^.*Lost: .*$/m) || [''])[0]}`);
  },

  'A bag that is far too small is handed back'() {
    const order = firstOrder();
    send(`accept ${order.id}`);
    weigh('Gram');
    send('seal');
    until(() => view.door.knocking, 'the knock');
    refused(`offer ${newestBag()}`, 'DoorShut');
    send('door open');
    refused('offer 99', 'NoSuchBag');
    refused(`offer ${newestBag()}`, 'BagTooLight');
    same([view.door.caller.customer, view.bags.length], [order.customer, 1], 'the customer waits and the bag is still yours');
  },

  'Lenny texts about a light bag once he has weighed it at home, and the night remembers it'() {
    const contact = sellOddBag(0.93); // too little short to see in the hand
    check(!said('LightBag') && !texted(contact, 'LightBagHome'), 'not a word yet');
    wait((core.rules.tuning.BagTextDelayGameMinutes + 1) * core.rules.msPerGameMinute);
    check(texted(contact, 'LightBagHome'), 'a text about the light bag');
    send('sleep');
    check(view.summary.moneyLine.row.includes('Shorted'), 'the money line is about shorting somebody');
  },

  'Lenny texts about a generous bag once he has weighed it at home'() {
    const contact = sellOddBag(1.12);
    check(!texted(contact, 'HeavyBag'), 'nothing yet: he is on the stairs');
    wait((core.rules.tuning.BagTextDelayGameMinutes + 1) * core.rules.msPerGameMinute);
    check(texted(contact, 'HeavyBag'), 'a text about the heavy bag');
    send('sleep');
    check(!view.summary.moneyLine.row.includes('Shorted'), 'nobody was shorted');
  },

  'The price sticks when you say yes'() {
    const order = firstOrder();
    const card = () => view.phone.threads.find((t) => t.contact === order.customer).entries[0].order;
    const start = card().bagPriceCents;
    send(`price ${core.rules.price.minCents}`); // low enough that they pay without haggling
    const told = card().bagPriceCents;
    check(told < start, 'until the yes, the order card follows the phone');
    send(`accept ${order.id}`);
    send(`price ${core.rules.price.maxCents}`);
    same(card().bagPriceCents, told, 'the order card after the yes, with a new price on the phone');
    weigh(order.package);
    send('seal');
    until(() => view.door.knocking, 'the knock');
    send(`price ${core.rules.price.maxCents}`);
    same(card().bagPriceCents, told, 'the order card, with them knocking');
    send('door open');
    same(view.door.caller.bagPriceCents, told, 'the price at the door');
    const before = view.jar.cents;
    forget();
    send(`offer ${newestBag()}`);
    same([cues('CallerLeft').map((cue) => cue.how), view.jar.cents - before], [['Sold'], told], 'they pay what you agreed');
    same(card().bagPriceCents, told, 'the order card afterwards');
  },

  'Nobody says "as always" the first time they buy'() {
    let thanked = 0;
    for (let seed = 1; seed <= 16; seed += 1) {
      const order = firstOrder(seed);
      send(`price ${core.rules.price.minCents}`); // cheap, so nobody haggles
      send(`accept ${order.id}`);
      weigh(order.package);
      send('seal');
      until(() => view.door.knocking, 'the knock');
      send('door open');
      forget();
      send(`offer ${newestBag()}`);
      const thanks = cues('Say').map((cue) => cue.line.row).find((row) => row.includes('_Thanks'));
      if (thanks) thanked += 1;
      check(thanks !== 'Lenny_Thanks_02', `seed ${seed}: ${thanks} on a first visit`);
    }
    check(thanked >= 8, `only ${thanked} first sales had a thank you`);
  },

  'Nobody asks for a loyal customer discount on their first visit'() {
    let haggled = 0;
    let joinedIn = 0; // with several haggle lines, the one that waited comes up on some second visits
    for (let seed = 1; seed <= 24; seed += 1) {
      let order = firstOrder(seed);
      const who = order.customer;
      let visits = 0;
      for (let day = 0; day < 12 && visits < 2; day += 1) {
        while (visits < 2 && hour() < 23) {
          const theirs = view.orders.find((o) => o.customer === who && o.status === 'Texted');
          if (theirs) send(`accept ${theirs.id}`);
          if (view.door.knocking) {
            send('door open');
            if (view.door.caller.customer === who) {
              if (!view.bags.length) { weigh(view.door.caller.package); send('seal'); }
              forget();
              send(`offer ${newestBag()}`);
              visits += 1;
              // Where they push for less, a price above their usual isn't argued over every time.
              const haggle = cues('Say').map((cue) => cue.line.row).find((row) => row.includes('_Haggle')) || '';
              if (haggle) haggled += 1;
              if (visits === 1) check(haggle !== 'Lenny_Haggle_02', `seed ${seed}: ${haggle} on a first visit`);
              else if (haggle === 'Lenny_Haggle_02') joinedIn += 1;
            }
            if (!view.bags.length) visits = 2; // sold without a word about the price, and the jar holds no second one
            else send('door close'); // the bag stays on the table for next time
          }
          take(core.tick(1000));
        }
        if (visits < 2) { nextDay(); check(view.phase === 'awake', 'evicted before the second visit'); }
      }
      same(visits, 2, `seed ${seed}: visits from ${who}`);
    }
    check(haggled > 10, `only ${haggled} visits haggled`);
    check(joinedIn > 0, 'the line that waits for a second visit never came');
  },

  'A day that lost a customer is never one where nothing went wrong'() {
    let seen = 0;
    for (let seed = 1; seed <= 30 && !seen; seed += 1) {
      start(seed);
      send('closet');
      send('stash');
      // The jar holds one bag, so it waits for a day with two knocks: the first is turned away.
      for (let day = 1; day <= 12 && view.phase === 'awake' && !seen; day += 1) {
        let knocks = 0;
        let sold = 0;
        while (hour() < 23) {
          for (const order of view.orders.filter((o) => o.status === 'Texted')) take(core.send(`accept ${order.id}`));
          if (view.door.knocking) {
            knocks += 1;
            send('door open');
            if (knocks === 2 && day > 1) {
              weigh(view.door.caller.package);
              send('seal');
              send(`offer ${newestBag()}`);
              if (view.door.caller) send('middle');
              sold += 1;
            } else send('door close');
          }
          take(core.tick(1000));
        }
        send('sleep');
        if (sold) {
          seen += 1;
          check(view.summary.customersLost > 0 && view.summary.bagsSold > 0, 'a sale and a lost customer on the card');
          check(view.summary.moneyLine.row.includes('_Summary_MixedDay_'), `the money line: ${view.summary.moneyLine.row}`);
        }
        if (view.phase === 'summary') send('wake');
      }
    }
    check(seen > 0, 'no day with both a sale and a lost customer');
  },

  'A plant past its best is told to be cut now'() {
    start(3);
    plant();
    send(`price ${core.rules.price.startCents}`);
    let ready = '';
    let late = '';
    for (let day = 0; day < 12 && !late; day += 1) {
      if (view.pot.soilWater < 0.5) pour(1.6);
      send(`lamp ${(view.pot.heightCm + core.rules.lamp.bestGapCm + 4).toFixed(1)}`);
      send('lamp end');
      const atBedtime = view.pot.harvest; // the night's line is written before the night passes
      const line = plantLineTonight();
      if (atBedtime === 'ready') ready = ready || line;
      if (atBedtime === 'late') late = line;
      if (view.phase === 'summary') send('wake');
    }
    // The grower's cut has a past-its-best line of its own beside version one's, and either will do.
    same([ready, late.replace(/_\d+$/, '')], ['Narrator_Summary_PlantReady_01', 'Narrator_Summary_PlantPastBest'], 'the plant lines, ripe and then past it');
  },

  'A price nobody would pay ends in a haggle or a walk away, never a sale at that price'() {
    let haggles = 0;
    let walks = 0;
    for (let seed = 1; seed <= 12; seed += 1) {
      const order = firstOrder(seed);
      send(`price ${core.rules.price.maxCents}`);
      send(`accept ${order.id}`);
      weigh(order.package);
      send('seal');
      until(() => view.door.knocking, 'the knock');
      send('door open');
      const before = view.jar.cents;
      send(`offer ${newestBag()}`);
      if (view.door.caller && view.door.caller.status === 'Haggling') {
        haggles += 1;
        refused(`offer ${newestBag()}`, 'AnswerFirst');
      } else {
        walks += 1;
        same([view.jar.cents, view.bags.length], [before, 1], 'the jar and the bag after a walk away');
      }
    }
    check(haggles + walks === 12, 'every customer minded');
  },

  'Holding your price sometimes pays and sometimes loses them, and the middle always sells'() {
    const ends = { Sold: 0, WalkedAway: 0 };
    for (let seed = 1; seed <= 60; seed += 1) {
      meetFirst(seed, core.rules.price.startCents * 1.1); // as dear as they'll go
      const number = newestBag();
      send(`offer ${number}`);
      if (!view.door.caller || view.door.caller.status !== 'Haggling') continue;
      const { askCents, middleCents } = view.door.caller;
      const before = view.jar.cents;
      forget();
      if (seed % 3 === 0) {
        send('middle');
        same([view.jar.cents - before, view.bags.length], [middleCents, 0], 'the money for meeting in the middle');
      } else {
        send('hold');
        const { how } = cues('CallerLeft')[0];
        ends[how] += 1;
        same([view.jar.cents - before, view.bags.length], how === 'Sold' ? [askCents, 0] : [0, 1], `the money after holding (${how})`);
      }
      refused('middle', 'NotHaggling');
    }
    check(ends.Sold > 0 && ends.WalkedAway > 0, `holding always went one way: ${JSON.stringify(ends)}`);
  },

  'Two customers at once: the second waits behind the first, then takes their place'() {
    // Says yes to everybody and lets them knock, until an evening when two have come.
    for (let seed = 1; seed <= 40; seed += 1) {
      start(seed);
      send('closet');
      send('stash');
      while (view.phase === 'awake' && view.clock.day < 6) {
        const open = view.orders.find((order) => order.status === 'Texted');
        if (open) send(`accept ${open.id}`);
        if (view.orders.filter((order) => order.status === 'AtDoor').length === 2) break;
        take(core.tick(1000));
        if (view.phase === 'summary') send('wake');
      }
      const waiting = view.orders.filter((order) => order.status === 'AtDoor');
      if (waiting.length < 2) continue;
      forget();
      send('door open');
      const first = view.door.caller.customer;
      same([view.door.behind, cues('Say').length > 0], [1, true], 'one in the gap, one behind');
      const size = waiting.find((order) => order.customer === first).package;
      send('door close');
      same([view.door.knocking, view.door.behind], [true, 0], 'the next one knocks, and a shut door shows nobody');
      send('door open');
      const second = view.door.caller.customer;
      check(second !== first && size, `${first} was sent away, so ${second} should be somebody else`);
      return;
    }
    throw new Error('two customers never came at once');
  },

  'Your price keeps to the rules and to whole steps'() {
    start();
    const { minCents, maxCents } = core.rules.price;
    for (const [typed, wanted] of [[0, minCents], [99999999, maxCents], [1012, 1000], [1013, 1025]]) {
      send(`price ${typed}`);
      same(view.phone.priceCents, wanted, `the price after asking for ${typed}`);
    }
    for (const junk of ['price', 'price ten', 'price -5', 'price 10.5', 'price 1e3']) refused(junk, 'BadNumber');
  },

  'Too much water runs out of the bottom, once, and soaks the roots'() {
    start();
    refused('pour 100', 'NothingPlanted');
    for (const command of ['closet', 'soil', 'seed']) send(command);
    forget();
    for (let i = 0; i < 24; i += 1) { send('pour 250'); take(core.tick(250)); }
    same([cues('PotDrips').length, view.pot.dripping, view.pot.soilWater], [1, true, 1], 'the pot while it overflows');
    send('pour end');
    same([view.pot.dripping, view.pot.soilWater, view.pot.soilLook], [false, 1, 'soaked'], 'the pot afterwards');
    for (let day = 0; day < 3; day += 1) { pour(4); nextDay(); }
    check(view.pot.rootsSoaked && view.pot.droop > 0, 'three days of drowning show on the plant');
  },

  'One full pour is no drowning, however late it is and however early the next day ends'() {
    for (const poured of [7, 17, 22]) {
      for (const bedtime of [8, 13, 22]) {
        const which = `one full pour at ${poured}:00, and to bed at ${bedtime}:00 on day two`;
        start();
        plant(poured === 7 ? pourFull : undefined); // a later one goes on top of the morning's water
        if (poured > 7) { tendLampUntil(poured); pourFull(); }
        tendLampUntil(22);
        same(plantLineTonight(), '', `the first night, ${which}`);
        send('wake');
        tendLampUntil(bedtime);
        same(plantLineTonight(), '', `the second night, ${which}`);
      }
    }
  },

  'Roots that never dry out are drowning: the plant hangs its leaves, and the night says why until the can stays down'() {
    start();
    plant(pourFull);
    const lines = [];
    for (let day = 1; day <= 3; day += 1) {
      tendLampUntil(22);
      if (day > 1) check(view.pot.rootsSoaked && view.pot.droop > 0.1, `the leaves hang on night ${day}: ${view.pot.droop}`);
      if (day === 3) pourFull(); // once more, and then never again
      lines.push(plantLineTonight());
      send('wake');
      if (day < 3) pourFull();
    }
    tendLampUntil(8);
    check(view.pot.rootsSoaked && view.pot.soilLook === 'soaked', 'the pot and the roots are still soaked early on day four');
    lines.push(plantLineTonight());
    // By the last night the hairs have turned, so the night says the plant looks finished, and nothing about water.
    same(lines, ['', 'Narrator_Summary_Soggy_01', 'Narrator_Summary_Soggy_01', 'Narrator_Summary_PlantReady_01'], 'the plant lines');
  },

  'A game saved by an earlier page goes on in this one'() {
    const folder = new URL('./old-saves/', import.meta.url); // see the README there
    const names = readdirSync(folder).filter((name) => name.endsWith('.save'));
    check(names.length > 0, 'there is an old save to open');
    for (const name of names) {
      forget();
      const reply = take(core.importSave(readFileSync(new URL(name, folder), 'utf8')));
      check(reply.ok && view.phase === 'awake', `${name} should open: ${reply.why}`);
      if (view.door.caller && view.door.caller.status === 'Haggling') {
        send('middle');
        same(cues('Cash').length, 1, `${name}: the haggle ends in a sale`);
      }
      for (let night = 0; night < 2; night += 1) nextDay();
      check(view.phase === 'awake', `${name}: two days later`);
    }
  },

  'A yes from before the yes fixed the price gets one at the knock'() {
    take(core.importSave(readFileSync(new URL('./old-saves/2026-12-23-accepted-no-price.save', import.meta.url), 'utf8')));
    const order = view.orders.find((o) => o.status === 'Accepted');
    check(order, 'somebody was said yes to in that save');
    const card = () => view.phone.threads.flatMap((t) => t.entries).map((e) => e.order).find((o) => o && o.id === order.id).bagPriceCents;
    send(`price ${core.rules.price.maxCents}`);
    const dear = card();
    send(`price ${core.rules.price.minCents}`);
    const told = card();
    check(told < dear, 'until the knock, the order card follows the phone');
    until(() => view.door.knocking, 'the knock');
    send(`price ${core.rules.price.maxCents}`);
    same(card(), told, 'the order card once they knock, with a new price on the phone');
    send('door open');
    same(view.door.caller.bagPriceCents, told, 'the price at the door');
  },

  'The night says "thirsty" about a pot that is dry at bedtime, and only then'() {
    for (const [drink, line] of [[false, 'Narrator_Summary_Thirsty_01'], [true, '']]) {
      start();
      plant();
      while (view.pot.soilWater >= core.rules.water.comfortMin) { tendLampUntil(22); same(plantLineTonight(), '', 'a pot that is still damp'); send('wake'); }
      tendLampUntil(22);
      if (drink) pour(2);
      same(plantLineTonight(), line, drink ? 'dry all day, watered before bed' : 'dry all day and still dry at bedtime');
    }
  },

  'A can nobody put down stops pouring by itself'() {
    start();
    for (const command of ['closet', 'soil', 'seed']) send(command);
    send('pour 250');
    const water = view.pot.soilWater;
    wait(3000);
    same([view.pot.dripping, view.pot.soilWater], [false, water], 'the pot a little later');
    check(/\bWater/.test(core.log()), 'the watering is in the log');
  },

  'The lamp stays on its chain and burns a plant it touches'() {
    start();
    plant();
    const { LampMinCm, LampMaxCm } = core.rules.tuning;
    send('lamp -40'); same(view.lamp.heightCm, LampMinCm, 'the lowest notch');
    send('lamp 900'); same(view.lamp.heightCm, LampMaxCm, 'the highest notch');
    refused('lamp up', 'BadNumber');
    send(`lamp ${LampMinCm}`);
    send('lamp end');
    for (let day = 0; day < 3; day += 1) { if (view.pot.soilWater < 0.5) pour(1.5); nextDay(); }
    check(view.lamp.harsh && view.pot.tipBurn > 0, 'burned tips under a lamp at its lowest');
  },

  'A plant nobody waters dies, is cleared out, and the next seed can go in'() {
    start();
    for (const command of ['closet', 'soil', 'seed']) send(command);
    const { seeds } = view.pot;
    let line = '';
    for (let day = 0; day < 6 && view.pot.stage !== 'Dead'; day += 1) {
      refused('clear', 'NotDead');
      send('sleep');
      check(view.phase === 'summary', 'evicted before the plant died');
      line = view.summary.plantLine ? view.summary.plantLine.row : '';
      send('wake');
    }
    same(view.pot.stage, 'Dead', 'the plant');
    same(line, 'Narrator_Summary_PlantDied_01', 'the summary you wake up to, whether it died by day or in the night');
    refused('cut', 'NothingToCut');
    refused('seed', 'AlreadyPlanted');
    send('clear');
    same([view.pot.planted, view.pot.stage], [false, ''], 'the pot after clearing it');
    if (seeds > 0) { send('seed'); same([view.pot.stage, view.pot.seeds], ['Seed', seeds - 1], 'the new seed'); }
  },

  'The scale: the pan has to be empty before another tray, and nothing comes from nothing'() {
    start();
    refused('add pinch', 'NothingToWeigh');
    send('closet');
    refused('tray Tray1', 'TrayInCloset');
    refused('add pinch', 'TrayInCloset');
    send('stash');
    refused('stash', 'NoStash');
    refused('tray Tray9', 'NoSuchTray');
    refused('size Truckload', 'NoSuchSize');
    refused('add shovel', 'NoSuchGrab');
    refused('take pinch', 'PanEmpty');
    refused('seal', 'PanEmpty');
    const full = view.trays[0].grams;
    weigh('Eighth');
    check(cues('ScaleBeep').length > 0, 'the scale beeps at the target');
    check(Math.abs(full - view.trays[0].grams - view.scale.reading) < 0.11, 'what left the tray is on the pan');
    for (let i = 0; i < 40 && view.scale.reading > 0; i += 1) send('take handful');
    check(Math.abs(full - view.trays[0].grams) < 0.11, 'and it all goes back');
    emptyOntoPan();
    refused('add handful', 'TrayEmpty');
  },

  'The scale opens while there are buds anywhere on the table, and only then'() {
    start(3);
    same(view.can.weigh, 'NothingToWeigh', 'before the closet is open');
    send('closet');
    same(view.can.weigh, 'TrayInCloset', 'with the stash still in the closet');
    send('stash');
    same(view.can.weigh, '', 'with the stash on the table');
    // Everything is on the pan: it has to be possible to come back for it.
    emptyOntoPan();
    same([view.trays[0].grams, view.can.weigh], [0, ''], 'with all of it on the pan');
    while (view.scale.reading > 0) send('take handful');

    // A harvest the scale isn't set to, and the stash it is set to used up.
    plant();
    for (let day = 0; day < 6 && view.pot.harvest === 'no'; day += 1) {
      if (view.pot.soilWater < 0.5) pour(1.6);
      setLamp();
      nextDay();
    }
    send('cut');
    wait(8000);
    send('trim 6 8');
    refused('tray Tray2', 'StillHanging'); // wet buds have nothing for the scale
    dryHarvest();
    send('tray Tray1');
    for (let i = 0; i < 40 && view.trays.some((t) => t.key === 'Tray1' && t.grams > 0); i += 1) {
      while (view.scale.reading < 3 && take(core.send('add handful')).ok);
      send('seal');
    }
    same(view.scale.tray, 'Tray1', 'the tray the scale takes from');
    refused('add handful', 'TrayEmpty');
    same(view.can.weigh, '', 'with the stash used up and a harvest beside it');
    send('tray Tray2');
    send('add handful');

    // And with nothing left at all, it says so.
    start(3);
    send('closet');
    send('stash');
    for (let i = 0; i < 40 && view.trays.some((t) => t.grams > 0); i += 1) {
      while (view.scale.reading < 3 && take(core.send('add handful')).ok);
      send('seal');
    }
    same(view.can.weigh, 'TrayEmpty', 'with every bud in a bag');
  },

  'The first harvest is trimmed by hand, and its strain is on the bag. A cross of your own you name yourself'() {
    start(3);
    plant();
    send(`price ${core.rules.price.startCents}`);
    // Enough money to live on while the plant grows: this one is about the harvest.
    let grown = false;
    for (let day = 0; day < 6; day += 1) {
      if (view.pot.soilWater < 0.5) pour(1.6);
      send(`lamp ${(view.pot.heightCm + core.rules.lamp.bestGapCm + 4).toFixed(1)}`);
      send('lamp end');
      if (!view.can.cut && view.pot.harvest === 'ready') { grown = true; break; }
      nextDay();
      check(view.phase === 'awake', 'evicted before the harvest');
    }
    check(grown || view.pot.harvest !== 'no', `nothing to cut on day ${view.clock.day}, stage ${view.pot.stage}`);
    send('cut');
    same(view.trim.open, true, 'the trimming');
    refused('door open', 'TrimFirst');
    refused('trim 8 8', 'TooFast');
    send('trim cancel');
    same([view.trim.open, view.pot.planted], [false, true], 'stopping before a cut');
    refused('trim 8 8', 'NotTrimming');
    send('cut');
    wait(8000);
    refused('trim 9 8', 'BadNumber');
    refused('trim 4 4', 'BadNumber');
    send('trim 6 8');
    same(view.pot.planted, false, 'the pot after the harvest');
    // The Plumber's branch came on day 2, and takes no number from your harvests.
    same(view.trays.map((t) => [t.kind, t.key]), [['stash', 'Tray1'], ['harvest', 'Branch1'], ['harvest', 'Tray2']], 'the trays');
    dryHarvest();
    same(view.scale.tray, 'Tray2', 'the tray the scale takes from');
    weigh('Gram');
    send('seal');
    same([view.naming.open, view.bags.map((bag) => bag.product)], [false, ['Northern Lights Auto']], 'a bought strain keeps its name');
    refused('name Bob', 'NotNaming');
    refused('suggest', 'NotNaming');
    send('cross');
    weigh('Gram');
    send('seal');
    same([view.naming.open, view.bags.length], [true, 1], 'the first bag of your own cross waits for a name');
    refused('door open', 'NameFirst');
    refused('name    ', 'NameEmpty');
    refused(`name ${'x'.repeat(core.rules.tuning.NameMaxLength + 1)}`, 'NameTooLong');
    same(core.send("name PLUMBER\u2019S choice").why, 'NameRefused', 'the name on the jar');
    forget();
    send('suggest');
    check(cues('NameSuggested')[0].text.length > 0, 'a suggestion');
    send('name  Señor \u0007Leaf  ');
    same(view.bags.at(-1).product, 'Señor Leaf', 'the bag');
    check(!core.log().includes('Leaf'), 'what somebody typed never goes into the log');
    weigh('Gram');
    send('seal');
    same([view.naming.open, view.bags.length], [false, 3], 'the next bag needs no name');
  },

  'Junk is refused and changes nothing'() {
    start();
    for (const junk of ['dance', 'accept 0', 'accept -1', 'accept 99999999999999999999', 'decline x', 'hold', 'middle', 'read Nobody', 'name Hello', 'suggest', 'wake']) {
      const before = core.exportSave();
      const reply = core.send(junk);
      check(!reply.ok && reply.why, `"${junk}" was accepted`);
      same(core.exportSave() === before, true, `"${junk}" changed the game`);
    }
    const kept = core.exportSave();
    for (const junk of ['', 'hello', '!!!!', kept.slice(0, 200), `${kept.slice(0, 400)}${kept[400] === 'A' ? 'B' : 'A'}${kept.slice(401)}`, `${kept}AAAA`]) {
      const reply = core.importSave(junk);
      check(!reply.ok, `a broken save was opened: ${junk.slice(0, 20)}`);
      same(core.exportSave(), kept, 'the game after a broken save');
    }
  },
};

// ---- Saving halfway: the same hands after a save have to meet the same future.

// Commands are functions, because bags are numbered from 1 again after a load.
const halfway = {
  'with buds on the pan': [() => { firstOrder(); send(`accept ${view.orders[0].id}`); send('add handful'); },
    () => { weigh(view.orders[0].package); send('seal'); until(() => view.door.knocking, 'the knock'); send('door open'); send(`offer ${newestBag()}`); }],
  'in the middle of a haggle': [() => { for (let seed = 1; seed < 40; seed += 1) { meetFirst(seed); send(`offer ${newestBag()}`); if (view.door.caller && view.door.caller.status === 'Haggling') return; } throw new Error('nobody haggled'); },
    () => { send('hold'); wait(5000); send('sleep'); send('wake'); }],
  'with somebody knocking': [() => { const order = firstOrder(); send(`accept ${order.id}`); until(() => view.door.knocking, 'the knock'); wait(3000); },
    () => { until(() => !view.door.knocking, 'them to give up'); send('sleep'); send('wake'); }],
  'with the door open and nothing offered yet': [() => { meetFirst(); wait(3000); },
    () => { until(() => !view.door.caller, 'them to give up'); send('sleep'); send('wake'); }],
  'with a text on its way': [() => { sellOddBag(1.12); wait(2000); }, () => { wait(60000); send('phone'); send('sleep'); send('wake'); wait(30000); }],
};
for (const [when, [before, after]] of Object.entries(halfway)) {
  scenarios[`A save opened ${when} leads to the same future`] = () => {
    before();
    const save = core.exportSave();
    const shown = JSON.stringify({ ...view, bags: view.bags.map((bag) => [bag.product, bag.size]) });
    after();
    const played = core.exportSave();
    const end = JSON.stringify({ ...view, bags: 0 });
    core.forget(); // as on another phone: this one's sticker book remembers what came after the save
    const reply = core.importSave(save);
    check(reply.ok, `the save was refused: ${reply.why}`);
    take(reply);
    same(JSON.stringify({ ...view, bags: view.bags.map((bag) => [bag.product, bag.size]) }), shown, 'the room after opening the save');
    after();
    same(JSON.stringify({ ...view, bags: 0 }), end, 'what the player sees at the end');
    same(core.exportSave() === played, true, 'the two saves at the end');
  };
}

scenarios['A save opened from the summary is that morning, awake'] = () => {
  firstOrder();
  plant();
  send('sleep');
  const save = core.exportSave();
  const { clock, pot, jar, phone } = view;
  send('wake');
  const awake = JSON.stringify(view);
  check(take(core.importSave(save)).ok, 'the save opens');
  same([view.phase, view.clock, view.pot, view.jar, view.phone], ['awake', clock, pot, jar, phone], 'the morning');
  same(JSON.stringify({ ...view, saves: 0 }), JSON.stringify({ ...JSON.parse(awake), saves: 0 }), 'and it is the one waking up leads to');
};

scenarios['The playtest report plays the sitting again from its log alone'] = async () => {
  sellOddBag(0.93);
  plant();
  send('sleep');
  const text = await core.report([core.logs()[0].id]);
  check(text.includes('the same plant, bags and cash as in the game'), `the report says: ${text.slice(0, 300)}`);
};

scenarios['A sitting that starts in the middle of a haggle replays too'] = async () => {
  for (const answer of ['hold', 'middle']) {
    let seed = 1;
    do { meetFirst(seed); send(`offer ${newestBag()}`); seed += 1; check(seed < 40, 'nobody haggled'); } while (!view.door.caller || view.door.caller.status !== 'Haggling');
    take(core.importSave(core.exportSave()));
    send(answer);
    send('sleep');
    const text = await core.report([core.logs().at(-1).id]);
    check(text.includes('the same plant, bags and cash as in the game'), `after "${answer}" the report says: ${text.slice(0, 700)}`);
  }
};

// A browser's storage and its goodbye, as far as core.js uses them, and what else a scenario needs
// of one. leave() closes the page.
async function inBrowser(play, more = {}) {
  const kept = new Map();
  const goodbye = [];
  const browser = {
    localStorage: {
      get length() { return kept.size; },
      key: (index) => [...kept.keys()][index] ?? null,
      getItem: (key) => kept.get(key) ?? null,
      setItem: (key, value) => kept.set(key, value),
      removeItem: (key) => kept.delete(key),
    },
    document: { hidden: false, addEventListener: () => {} },
    addEventListener: (event, listener) => { if (event === 'pagehide') goodbye.push(listener); },
    ...more,
  };
  const before = Object.fromEntries(Object.keys(browser).map((name) => [name, Object.getOwnPropertyDescriptor(globalThis, name)]));
  for (const [name, value] of Object.entries(browser)) Object.defineProperty(globalThis, name, { value, configurable: true });
  try {
    await play(() => goodbye.forEach((listener) => listener()), kept);
  } finally {
    // What Node has under the same name, such as fetch, comes back.
    for (const name of Object.keys(browser)) { if (before[name]) Object.defineProperty(globalThis, name, before[name]); else delete globalThis[name]; }
  }
}

scenarios['Closing the page loses nothing, wherever you were'] = () => inBrowser(async (leave) => {
  const page = await loadCore({ engine: process.argv[3] });
  page.newGame({ seed: 7, tester: 'P1' });
  for (const command of ['closet', 'soil', 'seed']) page.send(command);
  for (let second = 0; second < 40; second += 1) page.tick(1000);
  leave();
  for (let second = 0; second < 5; second += 1) page.tick(1000); // nothing worth a save of its own
  const clock = page.view().clock;
  leave();
  const next = await loadCore({ engine: process.argv[3] });
  check(next.hasSave(), 'there is a save to continue');
  same(next.resume().view.clock, clock, 'the clock after opening the page again');
  // And quitting to the title goes on from the same minute as well.
  for (let second = 0; second < 40; second += 1) next.tick(1000);
  const later = next.view().clock;
  same(next.resume().view.clock, later, 'the clock after quitting and continuing');
});

scenarios['A save can be copied from the title before Continue, and pasted however a message broke its lines'] = () => inBrowser(async (leave) => {
  const first = await loadCore({ engine: process.argv[3] });
  same(first.exportSave(), '', 'with nothing played yet');
  first.newGame({ seed: 7, tester: 'P1', numbers: { Rent: 200 } });
  for (const command of ['closet', 'soil', 'seed']) first.send(command);
  const save = first.exportSave();
  leave();
  const next = await loadCore({ engine: process.argv[3] });
  check(next.exportSave() === save, 'the title copies the run that Continue would open');
  for (const text of [`\n ${save}\r\n`, save.replace(/.{60}/g, '$&\r\n'), save.replace(/.{76}/g, '$& ')]) {
    const pasted = next.importSave(text);
    same([pasted.ok, pasted.view.pot && pasted.view.pot.planted, next.numbers()], [true, true, { Rent: 200 }], 'a save with breaks in it');
  }
});

scenarios['Deleting everything leaves nothing of the page on the device, even from the middle of a run'] = () => inBrowser(async (leave, kept) => {
  kept.set('another.page', 'theirs');
  kept.set('felonious-prototype.log.lost', 'a log no list names'); // from a page that closed while it was writing
  const page = await loadCore({ engine: process.argv[3] });
  page.newGame({ seed: 7, tester: 'P1', numbers: { Rent: 200 } });
  for (const command of ['closet', 'soil', 'seed', 'sleep', 'wake']) page.send(command);
  same([page.hasSave(), page.logs().length], [true, 1], 'before');
  page.forget();
  for (let second = 0; second < 5; second += 1) page.tick(1000);
  page.send('sleep');
  leave();
  same([...kept.keys()], ['another.page'], 'what is left on the device');
  same([page.hasSave(), page.logs(), page.savedNumbers()], [false, [], {}], 'what the page still knows');
  check(page.newGame({ seed: 8, tester: 'P1' }).ok && page.hasSave(), 'the next run is kept again');
});

scenarios['A browser that will forget the run says so'] = async () => {
  const kept = [];
  for (const [vendor, ...parents] of [
    ['Apple Computer, Inc.', 'https://viewer.example'], // Safari and every browser on an iPhone, with the page inside another site's
    ['Apple Computer, Inc.', 'https://game.example'],
    ['Apple Computer, Inc.'],
    ['Google Inc.', 'https://viewer.example'],
  ]) {
    const more = { navigator: { vendor }, location: { origin: 'https://game.example', ancestorOrigins: parents } };
    await inBrowser(async () => { kept.push((await loadCore({ engine: process.argv[3] })).storageLasts); }, more);
  }
  same(kept, [false, true, true, true], 'does the run outlast the browser?');
};

scenarios["A list of sittings that can't be read is an empty one, and the page still opens"] = async () => {
  const one = '{"id":"abc","tester":"P1","started":"2026-12-23T10:00:00.000Z","day":1,"realMinutes":1}';
  for (const [text, readable] of [['not a list', 0], ['{"id":"x"}', 0], ['"words"', 0], ['[null,7,{"id":7},{"tester":"P1"}]', 0], ['', 0], [`[null,${one}]`, 1]]) {
    await inBrowser(async (leave, kept) => {
      kept.set('felonious-prototype.logs', text);
      kept.set('felonious-prototype.log.abc', 'a log');
      const page = await loadCore({ engine: process.argv[3] });
      same(page.logs().map((entry) => entry.id), readable ? ['abc'] : [], `the sittings read from ${JSON.stringify(text)}`);
      check(page.newGame({ seed: 7, tester: 'P1' }).ok, 'a run starts');
      for (const command of ['closet', 'soil', 'seed', 'sleep', 'wake']) page.send(command);
      leave();
      same([page.hasSave(), page.logs().length], [true, readable + 1], 'the run and its sitting are kept');
    });
  }
};

// A device with only so much room. A browser refuses a write that doesn't fit, and so does this.
function smallDevice() {
  const kept = new Map();
  const refusal = (name, why) => Object.assign(new Error(why), { name });
  const device = {
    kept,
    room: Infinity,
    broken: false, // true: it takes nothing any more, whatever the room
    used: () => [...kept].reduce((sum, [key, value]) => sum + key.length + value.length, 0),
    localStorage: {
      get length() { return kept.size; },
      key: (index) => [...kept.keys()][index] ?? null,
      getItem: (key) => kept.get(key) ?? null,
      setItem(key, value) {
        if (device.broken) throw refusal('SecurityError', 'The operation is insecure.');
        const before = kept.get(key);
        kept.set(key, value);
        if (device.used() <= device.room) return;
        if (before === undefined) kept.delete(key);
        else kept.set(key, before);
        throw refusal('QuotaExceededError', 'The quota has been exceeded.');
      },
      removeItem: (key) => kept.delete(key),
    },
  };
  return device;
}

// Visits to the page on one device. Each opens the page, plays, closes it and leaves a sitting.
function visitsOn(device) {
  const sittings = [];
  const visit = (play) => inBrowser(async (leave) => {
    const page = await loadCore({ engine: process.argv[3] });
    await play(page);
    leave();
    sittings.push(page.logs().at(-1).id);
  }, { localStorage: device.localStorage });
  return { visit, sittings, logs: () => sittings.map((id) => device.kept.has(`felonious-prototype.log.${id}`)) };
}
const aDay = (page) => { for (const command of ['sleep', 'wake']) page.send(command); };
const firstDay = (page) => {
  page.newGame({ seed: 7, tester: 'P1' });
  for (const command of ['closet', 'soil', 'seed']) page.send(command);
  aDay(page);
};
const anotherDay = (page) => { page.resume(); aDay(page); };

scenarios['When storage fills up, the logs of older sittings make room for the run, oldest first'] = async () => {
  const device = smallDevice();
  const { visit, sittings, logs } = visitsOn(device);
  await visit(firstDay);
  await visit(anotherDay);
  same(logs(), [true, true], 'both logs, while there is room');

  // Room for less than one more log: the third sitting's only fits once the first one's is gone. A sitting's
  // log has the save it went on from, so the next one is about the size of the second, not of the first.
  device.room = device.used() + Math.floor(device.kept.get(`felonious-prototype.log.${sittings[1]}`).length * 3 / 4);
  let clock = null;
  await visit((page) => {
    anotherDay(page);
    clock = page.view().clock;
    check(page.storageLasts, 'the run is kept on the device');
  });
  same(logs(), [false, true, true], 'the oldest log went, and only that one');
  same(JSON.parse(device.kept.get('felonious-prototype.logs')).map((entry) => entry.id), sittings.slice(1), 'the sittings the device lists');

  // And where it is the run itself that no longer fits: a sitting starts with room, then the device fills up.
  device.room = Infinity;
  await visit((page) => {
    same(page.resume().view.clock, clock, 'the clock the run goes on from');
    device.room = device.used() + 200; // less than a night adds to the run
    page.send('sleep');
    check(page.storageLasts, 'the run is kept the moment it is written, ahead of an older log');
    page.send('wake');
    clock = page.view().clock;
  });
  same(logs(), [false, false, true, true], 'the next oldest log went for the run');

  device.room = Infinity;
  await visit((page) => { same(page.resume().view.clock, clock, 'the clock the run goes on from after that'); });
};

scenarios["A run the device has no room for stays in the page's memory, and the page says so"] = async () => {
  const device = smallDevice();
  let day = 0;
  await inBrowser(async (leave) => {
    const page = await loadCore({ engine: process.argv[3] });
    page.newGame({ seed: 7, tester: 'P1' });
    for (const command of ['closet', 'soil', 'seed']) page.send(command);
    leave();
    check(page.storageLasts, 'with room, the run is kept');
    const stored = device.kept.get('felonious-prototype.save');

    device.room = device.used(); // something else filled the rest, and no older log is there to give up
    aDay(page);
    leave();
    check(!page.storageLasts, 'the page knows the run is only in its memory');
    same(device.kept.get('felonious-prototype.save'), stored, 'the device still holds the run as it was');
    day = page.view().clock.day;

    device.room = Infinity;
    aDay(page);
    leave();
    check(page.storageLasts, 'with room again, the run is kept again');
    same(page.view().clock.day, day + 1, 'the day it played on to');
  }, { localStorage: device.localStorage });
  await inBrowser(async () => {
    const page = await loadCore({ engine: process.argv[3] });
    same(page.resume().view.clock.day, day + 1, 'the day the run goes on from');
  }, { localStorage: device.localStorage });
};

scenarios["A sitting whose log never reached the device isn't offered for a report"] = async () => {
  const device = smallDevice();
  device.room = 300; // enough for the list of sittings, not for a run or its log
  await inBrowser(async (leave) => {
    const page = await loadCore({ engine: process.argv[3] });
    check(page.storageLasts, 'before there is a run, nothing is missing');
    page.newGame({ seed: 7, tester: 'P1' });
    leave();
    check(!page.storageLasts, 'the page knows the run is only in its memory');
    same(page.logs().length, 1, 'the sittings to report on while the page is open');
  }, { localStorage: device.localStorage });
  check(device.kept.has('felonious-prototype.logs'), 'the list of sittings did fit');
  await inBrowser(async () => {
    const page = await loadCore({ engine: process.argv[3] });
    same([page.hasSave(), page.logs().length], [false, 0], 'a run to continue, and sittings to report on');
  }, { localStorage: device.localStorage });
};

scenarios["A log that is only in the page's memory isn't given up, because that makes no room"] = async () => {
  const device = smallDevice();
  device.room = 300; // enough for the list of sittings, not for a run or its log
  await inBrowser(async (leave) => {
    const page = await loadCore({ engine: process.argv[3] });
    page.newGame({ seed: 7, tester: 'P1' });
    page.newGame({ seed: 8, tester: 'P1' });
    leave();
    same(page.logs().length, 2, 'the sittings to report on while the page is open');
  }, { localStorage: device.localStorage });
};

scenarios['Storage that fails for another reason than room costs no older logs'] = async () => {
  const device = smallDevice();
  const { visit, logs } = visitsOn(device);
  await visit(firstDay);
  await visit(anotherDay);
  await visit((page) => {
    page.resume();
    device.broken = true; // as when the browser's settings change under the page
    aDay(page);
    check(!page.storageLasts, 'the page knows the run is only in its memory');
  });
  same(logs(), [true, true, true], 'every log is still on the device');
};

scenarios['A device that is full when the page opens still shows the run it holds'] = async () => {
  const device = smallDevice();
  const { visit, logs } = visitsOn(device);
  await visit(firstDay);
  let clock = null;
  await visit((page) => { anotherDay(page); clock = page.view().clock; });
  device.room = device.used(); // to the last character: not even the page's first small write fits
  await visit((page) => {
    check(page.hasSave(), 'the run on the device is there to continue');
    same(page.resume().view.clock, clock, 'the clock it goes on from');
    check(page.storageLasts, 'the run is kept, where older logs made room');
  });
  same(logs().at(-1), true, "the new sitting's log is on the device");
};

// ---- The page's sound

scenarios['Sound starts when a finger lifts, and again after you left the page'] = async () => {
  // Sound as an iPhone has it: silent until a finger lifts, and once you have been away the old one stays lost.
  const made = [];
  let lifted = false;
  let played = 0;
  const part = () => new Proxy(() => {}, { get: (_, name) => (name === Symbol.toPrimitive ? () => 0 : part()), apply: () => part(), set: () => true });
  // Every recording is one loud moment, ready at once.
  class OfflineAudioContext {
    decodeAudioData(data, done) { done({ sampleRate: 1000, duration: 10, getChannelData: () => new Float32Array(10000).fill(0.5) }); }
  }
  const fetch = async () => ({ ok: true, arrayBuffer: async () => new ArrayBuffer(8) });
  const pause = (ms) => new Promise((done) => setTimeout(done, ms));
  class AudioContext {
    constructor() { this.state = 'suspended'; this.currentTime = 0; made.push(this); }
    async resume() {
      if (!lifted || this.lost) throw new Error('not now');
      this.state = 'running';
    }
    async close() { this.state = 'closed'; }
    createBufferSource() { played += 1; return part(); }
    createGain() { return part(); }
    createWaveShaper() { return part(); }
    createDynamicsCompressor() { return part(); }
  }
  const { createSound } = await import(pathToFileURL(`${folder}/sound.js`));
  await inBrowser(async () => {
    const sound = createSound({ get: () => 100 });
    const page = new EventTarget();
    sound.wakeOn(page);
    const touch = () => {
      page.dispatchEvent(new Event('pointerdown'));
      lifted = true;
      page.dispatchEvent(new Event('pointerup'));
      lifted = false;
    };
    const states = () => made.map((one) => one.state);
    touch();
    same(states(), ['running'], 'the sound after a touch');
    await pause(200); // the mix arrives and takes it over
    same(states(), ['running'], 'the sound once the mix has it');
    made[0].lost = true;
    sound.stop();
    same(states(), ['running'], 'the sound while it fades out');
    touch();
    same(states(), ['running', 'running'], 'the sound after you left, came back at once and touched the page');
    await pause(400); // the fade is over, and the recordings have come
    same(states(), ['closed', 'running'], 'the two of them after the fade');
    sound.play('Tap');
    same(played, 1, 'sounds heard');
  }, { window: { AudioContext, OfflineAudioContext }, fetch });
  // A browser that can't build the mix plays on in silence: no press may break over it.
  await inBrowser(async () => {
    const sound = createSound({ get: () => 100 });
    const page = new EventTarget();
    const complaints = [];
    page.addEventListener = (type, listener) => EventTarget.prototype.addEventListener.call(page, type, (event) => { try { listener(event); } catch (error) { complaints.push(error.message); } });
    sound.wakeOn(page);
    page.dispatchEvent(new Event('pointerup'));
    await pause(200);
    page.dispatchEvent(new Event('pointerup'));
    sound.play('Tap');
    sound.volumes();
    sound.stop();
    same(complaints, [], 'what broke without a mixer');
  }, { window: { AudioContext: class { constructor() { this.state = 'suspended'; } async resume() {} async close() {} } }, fetch });
};

// ---- The Sandbox: runs by other numbers than the game's own

const sliderFor = (name) => core.sliders.find((slider) => slider.name === name);
const cellsOf = (line) => line.match(/(?:"(?:[^"]|"")*"|[^",]*)(?:,|$)/g).map((cell) => cell.replace(/,$/, ''));

scenarios['Every stop of every slider is one changed cell in each row it names'] = () => {
  const numbers = createNumbers(table);
  check(numbers.sliders.length > 0, 'there are sliders');
  const atPhonePace = new Map(numbers.slidersFor(true).map(({ name, game }) => [name, game]));
  for (const { name, table: path, rows, column, stops, game } of numbers.sliders) {
    check(stops.length > 2 && stops.includes(game), `${name} has somewhere to go from the game's own number`);
    const before = table(path).split('\n');
    const at = cellsOf(before[0]).indexOf(column);
    for (const value of stops) {
      const after = new Map(numbers.tables({ [name]: value })).get(path).split('\n');
      const changed = after.map((line, index) => index).filter((index) => after[index] !== before[index]);
      // The Phone row's own number can differ, such as its day: it changes unless it already holds the value.
      const own = (row) => (row === 'Phone' ? atPhonePace.get(name) : game);
      same(changed.map((index) => cellsOf(after[index])[0]).sort(), rows.filter((row) => own(row) !== value).sort(), `the rows of ${path} changed for ${name} at ${value}`);
      for (const index of changed) {
        const cells = cellsOf(after[index]);
        const old = cellsOf(before[index]);
        same([cells[at], Number(old[at])], [String(value), own(cells[0])], `the cell ${name} changes in ${cells[0]}`);
        check(cells.every((cell, place) => place === at || cell === old[place]) && cells.length === old.length, `${name} at ${value} changed more than its own cell in ${cells[0]}`);
      }
    }
  }
};

scenarios['A slider moves the number in every set of rules a run can play by'] = () => {
  const world = readFileSync(new URL('../core/World.h', import.meta.url), 'utf8');
  const played = world.match(/Presets\[\] = \{(.*?)\}/)[1].match(/\w+/g);
  check(played.length > 1, `the page plays by ${played.length} sets of rules`);
  for (const { name, table: path, rows } of createNumbers(table).sliders) {
    if (path === 'Data/Core/DT_GameRules.csv') same([...rows].sort(), [...played].sort(), `the rows ${name} changes`);
  }
};

scenarios['Every slider says its numbers in words'] = () => {
  const looks = { money: /^\$\d+(\.\d\d)?$/, hour: /^\d+:00 [AP]M$/, minutes: /^\d+ minutes$/, grams: /^\d+ g$/, day: /^day \d+$/, number: /^\d+$/ };
  for (const { name, format, text, title, means, stops } of core.sliders) {
    check(title && means, `${name} says what it is`);
    for (const value of stops) check(looks[format].test(text(value)), `${name} at ${value} says "${text(value)}"`);
  }
  same(sliderFor('AskingPrice').text(9.5), '$9.50', 'half a dollar');
  same(core.numbersText({ Rent: 200 }), `Weekly rent: $200 (the game: ${sliderFor('Rent').text(sliderFor('Rent').game)})`, 'one changed number');
  same(core.numbersText({}), '', 'nothing changed');
};

scenarios['A run with other numbers plays by them, and the next one by the game\'s own again'] = () => {
  start();
  const own = [JSON.stringify(core.rules), view.rent.cents, view.phone.priceCents];
  const numbers = { Rent: 200, AskingPrice: 8, DayLength: 20 };
  start(7, numbers);
  same([view.rent.cents, view.phone.priceCents, core.rules.price.startCents], [20000, 800, 800], 'the rent and the price');
  same(core.numbers(), numbers, 'what the run says it changed');
  const { minute } = view.clock;
  wait(50000);
  same(view.clock.minute - minute, 60, 'game minutes in 50 seconds, when a day takes 20 minutes');
  start();
  same([JSON.stringify(core.rules), view.rent.cents, view.phone.priceCents], own, 'the game afterwards');
  same(core.numbers(), {}, 'what the next run says it changed');
};

scenarios['Plants grow faster or slower, and the first text comes earlier or later, as far as their sliders go'] = () => {
  const size = (numbers) => { start(7, numbers); plant(); tendLampUntil(22); nextDay(); tendLampUntil(22); return core.truth().plant.frame; };
  const { stops: speeds } = sliderFor('GrowSpeed');
  const [slow, own, fast] = [size({ GrowSpeed: speeds[0] }), size(), size({ GrowSpeed: speeds.at(-1) })];
  check(slow < own * 0.9 && own < fast * 0.9, `the plant on the second evening: ${slow}, ${own} and ${fast}`);
  const latest = (numbers) => {
    let last = 0;
    for (let seed = 1; seed <= 12; seed += 1) { start(seed, numbers); until(() => view.orders.length > 0, 'the first text'); last = Math.max(last, hour()); }
    return last;
  };
  const { stops: hours, game } = sliderFor('FirstTextHour');
  const [early, usual, late] = [latest({ FirstTextHour: hours[0] }), latest(), latest({ FirstTextHour: hours.at(-1) })];
  check(early < hours[0] && usual < game && late > game && late < hours.at(-1), `the latest first text of twelve runs: ${early}, ${usual} and ${late}`);
};

scenarios['A run keeps its other numbers: on Continue, in a copied save and after the page was closed'] = () => inBrowser(async (leave) => {
  const numbers = { Rent: 200, GrowSpeed: 28 };
  const page = await loadCore({ engine: process.argv[3] });
  page.newGame({ seed: 7, tester: 'P1', numbers });
  for (const command of ['closet', 'soil', 'seed']) page.send(command);
  const copied = page.exportSave();
  leave();
  const next = await loadCore({ engine: process.argv[3] });
  same([next.numbers(), next.savedNumbers()], [{}, numbers], 'on the title screen');
  const continued = next.resume();
  same([continued.ok, continued.view.rent.cents, continued.view.pot.planted, next.numbers()], [true, 20000, true, numbers], 'after Continue');
  next.newGame({ seed: 8, tester: 'P1' });
  same([next.view().rent.cents, next.numbers(), next.savedNumbers()], [sliderFor('Rent').game * 100, {}, {}], 'a new run');
  const pasted = next.importSave(copied);
  same([pasted.ok, pasted.view.rent.cents, pasted.view.pot.planted, next.savedNumbers()], [true, 20000, true, numbers], 'after the copied save');
});

scenarios['The numbers behind a copied save stay inside their sliders, and junk there is refused'] = () => {
  start(7, { Rent: 200 });
  const kept = core.exportSave();
  const [save] = kept.split('.');
  for (const junk of [`${save}.`, `${save}.Rent`, `${save}.Rent=`, `${save}.Rent=lots`, `${save}.Rent=-5`, `${save}.Rent=1e9`, `${save}.Rent=180,`, `${save}.Rent=180 DayLength=20`, '.Rent=180', 'hello.Rent=180', `${save.slice(0, 200)}.Rent=180`]) {
    same(core.importSave(junk).why, 'BadSave', `opening a save that ends in "${junk.slice(-20)}"`);
    same([core.exportSave() === kept, core.numbers(), view.rent.cents], [true, { Rent: 200 }, 20000], `the game after "${junk.slice(-20)}"`);
  }
  const { stops, game } = sliderFor('Rent');
  for (const [behind, numbers] of [['Rent=99999', { Rent: stops.at(-1) }], ['Rent=0', { Rent: stops[0] }], [`Rent=${game}`, {}], ['Rent=137.5', { Rent: 137.5 }], ['FirstTextHour=14.6', { FirstTextHour: 15 }], ['Gravity=2', {}], ['Gravity=2,Rent=180', { Rent: 180 }]]) {
    check(core.importSave(`${save}.${behind}`).ok, `a save with ${behind} should open`);
    same(core.numbers(), numbers, `the numbers of a save with ${behind}`);
  }
};

// Four days with a sale on the first, by the game's numbers or others. Gives the sitting's id.
function playFourDays(numbers) {
  const order = firstOrder(7, numbers);
  plant();
  send(`accept ${order.id}`);
  weigh(order.package);
  send('seal');
  until(() => view.door.knocking, 'the knock');
  for (const command of ['door open', `offer ${newestBag()}`, 'sleep']) send(command);
  for (let day = 2; day <= 4; day += 1) { send('wake'); pour(1); tendLampUntil(20); send('sleep'); }
  return core.logs().at(-1).id;
}

scenarios['The report plays every run by its own numbers, and says which they were'] = async () => {
  const own = playFourDays({});
  const other = playFourDays({ Rent: 200, AskingPrice: 9, GrowSpeed: 28 });
  const agrees = (text) => (text.match(/the same plant, bags and cash as in the game/g) || []).length;
  const alone = await core.report([own]);
  same([agrees(alone), /^Played (by|in) /m.test(alone)], [1, false], 'the report on a run by the game\'s own numbers');
  const both = await core.report([own, other]);
  same(agrees(both), 2, `runs the report agrees with:\n${both.slice(0, 1500)}`);
  for (const line of ['Played by the game\'s own numbers', 'Played in the Sandbox', ...core.numbersText({ Rent: 200, AskingPrice: 9, GrowSpeed: 28 }).split('\n')]) {
    check(both.includes(`${line}\n`), `the report says "${line}"`);
  }
};

scenarios['Every run can be stepped through and copied out, with the numbers it was played by'] = async () => {
  const changes = { Rent: 200, AskingPrice: 9, GrowSpeed: 28 };
  const own = playFourDays({});
  const other = playFourDays(changes);
  const words = core.numbersText(changes).split('\n');
  for (const [id, told] of [[own, []], [other, words]]) {
    const steps = await core.steps(id);
    same([steps.played, steps.differences, steps.numbers], [true, 0, told], 'the steps of a run');
    check(steps.steps.length > 50, `the run has ${steps.steps.length} steps`);
  }
  const log = (id) => core.logs().find((entry) => entry.id === id).text;
  same(core.exportLog(own), log(own), 'the log of a run by the game\'s own numbers');
  same(core.exportLog(other), ['# numbers Rent=200 AskingPrice=9 GrowSpeed=28', ...words.map((line) => `# ${line}`), log(other)].join('\n'), 'the log of a run by other numbers');
  same([core.exportLog('none'), await core.steps('none')], ['', null], 'a run that isn\'t there');
};

// ---- Phone pace: the Phone row of the game rules (docs/browser/mobile-game.md, step 6)

// until(), half a second at a time: one game minute at most, so what happens is seen in the minute it comes.
const untilClosely = (done, what) => { for (let ticks = 0; !done(); ticks += 1) { check(ticks < 5000, `waited for ${what}`); take(core.tick(500)); } };
// A new run with the first text answered yes, up to the first knock.
function firstKnock(seed, phone) {
  const order = firstOrder(seed, {}, phone);
  const text = view.phone.threads.flatMap((thread) => thread.entries).find((entry) => entry.order?.id === order.id).minute;
  send(`accept ${order.id}`);
  untilClosely(() => view.door.knocking, 'the knock');
  return { text, knock: view.clock.minute };
}

scenarios['At phone pace the first knock comes about two hours after the first text, at the PC pace from 6 PM'] = () => {
  for (let seed = 1; seed <= 6; seed += 1) {
    const { text, knock } = firstKnock(seed, true);
    check(knock - text >= 105 && knock - text <= 120, `seed ${seed} at phone pace: the knock is ${knock - text} game minutes after the text`);
    const seconds = (knock - core.rules.wakeUpHour * 60) * core.rules.msPerGameMinute / 1000;
    check(seconds < 240, `seed ${seed} at phone pace: the knock is ${seconds} real seconds in, and the first sale should be inside four minutes`);
    same(firstKnock(seed, false).text, text, `seed ${seed}: when the first text comes, at either pace`);
    check(hour() >= 18, `seed ${seed} at the PC pace: the knock is at hour ${hour()}, before 6 PM`);
  }
};

scenarios['Only the first knock of a run is early at phone pace: the second customer knocks in the evening'] = () => {
  for (let seed = 1; seed <= 6; seed += 1) {
    firstKnock(seed, true);
    nextDay();
    // Kai's very first text, on day two, comes before noon, as Lenny's did.
    until(() => view.orders.some((order) => order.customer === 'Kai'), 'Kai to text');
    check(hour() < 12, `seed ${seed}: Kai texted at hour ${hour()}`);
    send(`accept ${view.orders.find((order) => order.customer === 'Kai').id}`);
    until(() => view.door.knocking, 'the knock');
    same([view.clock.day, hour() >= 18], [2, true], `seed ${seed}: the day of Kai's knock at hour ${hour()}, and whether that is evening`);
    check(view.orders.every((order) => order.visitMinute % 1440 >= 18 * 60), `seed ${seed}: a later visit before 6 PM: ${JSON.stringify(view.orders)}`);
    send('door open');
    same(view.door.caller.customer, 'Kai', `seed ${seed}: who knocked`);
  }
};

scenarios['At phone pace the first text waits until the evening, and a yes after the knock time brings an hour\'s notice'] = () => {
  const late = firstOrder(3, {}, true);
  const open = () => view.orders.find((order) => order.id === late.id);
  untilClosely(() => view.clock.minute >= late.visitMinute + 60, 'an hour past the knock it gave');
  check(open(), 'the first text is still on the phone, unanswered, past its knock time');
  same(view.door.knocking, false, 'nobody knocks without a yes');
  send(`accept ${late.id}`);
  const yes = view.clock.minute;
  const knock = open().visitMinute;
  check(knock % 15 === 0 && knock >= yes + 60 && knock < yes + 75, `a late yes at minute ${yes} gives a knock at ${knock}`);
  untilClosely(() => view.door.knocking, 'the knock');
  same(view.clock.minute, knock, 'when they knock');
  // Nobody ever answers: it runs out in the evening.
  firstOrder(3, {}, true);
  untilClosely(() => view.clock.minute % 1440 >= 18 * 60, 'the evening');
  same(view.orders.filter((order) => order.id === 1).length, 0, 'the first text, after the evening began');
};

scenarios['A saved run goes on at its own pace, whatever the page was playing'] = () => {
  const open = (save) => { const reply = take(core.importSave(save)); check(reply.ok, `the save was refused: ${reply.why}`); };
  const pace = () => [core.rules.gameRules, core.rules.msPerGameMinute, core.phonePace()];
  // Nobody opens the door, so the customer gives up, and the night is played out.
  const night = () => {
    untilClosely(() => view.door.knocking, 'the knock');
    const knock = view.clock.minute;
    untilClosely(() => !view.door.knocking, 'them to give up');
    const waited = view.clock.minute - knock;
    nextDay();
    return { waited, save: core.exportSave() };
  };
  send(`accept ${firstOrder(7, {}, true).id}`);
  const saved = core.exportSave();
  const played = night();
  same([played.waited, played.waited * core.rules.msPerGameMinute], [150, 75000], 'the wait at the door, in game minutes and real milliseconds');
  start();
  same(pace(), ['GrowersCut', 625, false], 'a new run at the PC pace');
  open(saved);
  same(pace(), ['Phone', 500, true], 'after opening the phone run');
  check(core.log().split('\n')[0].includes(' rules=Phone '), 'the new sitting\'s log names the row');
  same(night(), played, 'the same future after the save');
  // The other way round, and a save from before there was a phone pace.
  firstOrder();
  const own = core.exportSave();
  const old = readFileSync(new URL('./old-saves/2026-12-22-haggle.save', import.meta.url), 'utf8');
  for (const [which, save, row] of [['a run at the PC pace', own, 'GrowersCut'], ['an old save', old, 'VersionOne']]) {
    start(7, {}, true);
    open(save);
    same(pace(), [row, 625, false], `after opening ${which}`);
  }
};

scenarios['The report plays a phone run by the row its log names'] = async () => {
  const order = firstOrder(7, {}, true);
  send(`accept ${order.id}`);
  weigh(order.package);
  send('seal');
  untilClosely(() => view.door.knocking, 'the knock');
  // Opened 130 minutes after the knock: too late at the PC game's pace, still in time at a phone's.
  const knock = view.clock.minute;
  untilClosely(() => view.clock.minute >= knock + 130, 'a while at the door');
  for (const command of ['door open', `offer ${newestBag()}`]) send(command);
  const text = await core.report([core.logs().at(-1).id]);
  check(text.startsWith('Played at phone pace\n'), `the report doesn't say the pace: ${text.slice(0, 200)}`);
  check(text.includes('the same plant, bags and cash as in the game'), `the report says: ${text.slice(0, 700)}`);
};

// ---- How long a phone waits

scenarios['The page is small enough that a phone on a weak connection has the game within seconds'] = () => {
  // The report, the try-outs in hands/, the friends page, and the drying line, jar and loupe screens come
  // down when somebody opens them, the sounds and the close-up drawings after the title, a rendered place at the first touch (first-touch.mjs
  // has the list), and the -js builds only where WebAssembly is refused.
  const files = readdirSync(folder, { recursive: true }).filter((name) => /\.(m?js|css|html)$/.test(name) && !/^(report|hands\/|friends[./]|closeups\/|(line|jars|loupescreen)\.(js|css)$|handsounds\.js$)|-js\./.test(name) && !atFirstTouch(name))
    .map((name) => [name, Math.round(statSync(`${folder}/${name}`).size / 1024)]).sort((a, b) => b[1] - a[1]);
  const kilobytes = files.reduce((sum, [, size]) => sum + size, 0);
  // At 200 KB a second, which is a weak phone connection, this is six seconds.
  check(kilobytes <= 1200, `the page is ${kilobytes} KB and should stay under 1200. The biggest: ${files.slice(0, 3).map(([name, size]) => `${name} ${size} KB`).join(', ')}`);
};

// ---- Play them all

let failed = 0;
const only = process.argv[4] ?? '';
const chosen = Object.entries(scenarios).filter(([name]) => name.includes(only));
if (chosen.length === 0) {
  console.error(`No scenario has "${only}" in its name.`);
  process.exit(2);
}
for (const [name, play] of chosen) {
  try {
    await play();
    console.log(`  ✓ ${name}`);
  } catch (error) {
    failed += 1;
    console.log(`  ✗ ${name}\n      ${error.message}${process.env.TRACE ? `\n${error.stack}` : ''}`);
  }
}
console.log(failed ? `\n${failed} of ${chosen.length} scenarios went wrong.` : `\nAll ${chosen.length} scenarios went as they should.`);
process.exit(failed ? 1 : 0);
