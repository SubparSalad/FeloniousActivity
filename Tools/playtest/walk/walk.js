// The page that walks through one sitting of a playtest, moment by moment.
//
// Tools/playtest/Walk.h plays the session log again and writes it as steps: one for each line of
// the log, with whatever changed in the room. This file gathers the steps into moments a person
// can read ("Made a bag", "Lenny knocked", "Nothing done for 1:32"), and draws them.
//
//   momentsOf(steps)              the moments, as plain data. Needs no page, so walk.test.mjs can check it.
//   openWalk(host, steps, close)  puts the whole thing into an element. close is optional.
//
// It works from the steps alone. It fetches nothing, keeps nothing and sends nothing.

import { drawLamp, drawLight, drawPlant, drawPot, LIGHT_DEFS, PX_PER_CM } from './plant.js';

// How the page reads a sitting. These describe the measuring, not the game. How long a stretch has
// to last before it is shown or marked is in Tools/playtest/marks.csv.
const SAME_VISIT_MS = 20000; // two looks at the plant closer together than this are one, as in the report
const SEEN_FROM = 0.15;      // a droop, a yellowing or a burn smaller than this is hard to see in the drawing
const LANKY_FROM = 0.65;     // under the demo's lamp, a plant at the best distance all its life already gets to about 0.53

const NEEDS_TOLD = 3;        // more than this many things waiting is a list nobody reads

const DAY_MINUTES = 1440;

// ---- Small words

export function stopwatch(ms) {
  const seconds = Math.max(0, Math.round(ms / 1000));
  return `${Math.floor(seconds / 60)}:${String(seconds % 60).padStart(2, '0')}`;
}

// A damaged log can leave a number out. The page then says "?" and goes on.
const known = (value) => value !== '' && Number.isFinite(Number(value));

export function clock(minute) {
  if (!known(minute)) return '?';
  const ofDay = ((minute % DAY_MINUTES) + DAY_MINUTES) % DAY_MINUTES;
  const hour = Math.floor(ofDay / 60);
  return `${hour % 12 || 12}:${String(ofDay % 60).padStart(2, '0')} ${hour < 12 ? 'AM' : 'PM'}`;
}

const dayOf = (minute) => (known(minute) ? Math.floor(minute / DAY_MINUTES) + 1 : '?');
const dollars = (cents) => (known(cents) ? `$${(cents / 100).toFixed(cents % 100 === 0 ? 0 : 2)}` : '$?');
const percent = (share) => (known(share) ? `${Math.round(share * 100)}%` : '?%');
const grams = (value, places = 1) => (known(value) ? `${Number(value).toFixed(places)} g` : '? g');
const many = (count, one, more = `${one}s`) => `${count} ${count === 1 ? one : more}`;
const times = (count) => (count < 2 ? '' : count === 2 ? ' twice' : ` ${count} times`);
const upper = (text) => text.charAt(0).toUpperCase() + text.slice(1);

// "a, b and c"
const listed = (parts) => (parts.length < 2 ? parts.join('') : `${parts.slice(0, -1).join(', ')} and ${parts.at(-1)}`);

// The words a list has for a name out of the log. A damaged log can hold any name, "constructor" too.
const wordsFor = (list, name) => (name !== undefined && Object.hasOwn(list ?? {}, name) ? list[name] : undefined);

const STAGE_WORDS = {
  seed: 'a seed under the soil', seedling: 'a seedling', vegetative: 'growing leaves', flowering: 'flowering', ripe: 'ripe', overripe: 'past ripe', dead: 'dead',
};
const STAGE_NEWS = {
  seedling: 'The seed came up', vegetative: 'The plant is growing leaves', flowering: 'The plant started to flower', ripe: 'The plant is ripe',
  overripe: 'The plant is past ripe', dead: 'The plant died',
};

// The hints the game plays for somebody who stalls, by the names in docs/demo/first-ten-minutes.md.
// The first four mean they were stuck on a step. The others only offer the bed.
const HINTS = {
  OpenCloset: ['to open the closet', true], FillPot: ['to fill the pot', true], PlantSeed: ['to plant the seed', true], FirstWatering: ['to water the plant', true],
  SkipQuiet: ['that they could sleep through the quiet', false], GoToBed: ['that it was time for bed', false],
};
// What the plant line of a day's summary came down to, by its situation in DT_Barks.
const SUMMARY_LINES = {
  NothingPlanted: 'nothing is planted', Thirsty: 'the plant is thirsty', Soggy: 'the plant is drowning', Burned: 'the lamp is too close',
  Stretching: 'the lamp is too far away', PlantReady: 'the plant is ready to cut', PlantDied: 'the plant died',
};

// Where the lamp hangs. A plant can grow up past its lamp.
function lampPlace({ heightCm, lamp }) {
  const over = heightCm > 0 ? 'the plant' : 'the soil';
  return lamp.gapCm < 0 ? `the lamp hangs ${Math.round(-lamp.gapCm)} cm below the plant's top` : `the lamp hangs ${Math.round(lamp.gapCm)} cm above ${over}`;
}

// Each kind of mark: its words, and the sign that says the same without color.
export const MARKS = {
  stuck: { words: 'Stuck', sign: '!' },
  hint: { words: 'Needed a hint', sign: '?' },
  late: { words: 'Late', sign: '»' },
  lost: { words: 'Lost', sign: '×' },
  idle: { words: 'Idle', sign: '…' },
};

// The log line behind each of the report's firsts.
const FIRST_LINES = {
  ClosetOpened: 'Room.Closet.Opened', SeedPlanted: 'Grow.Seed.Planted', FirstWater: 'Grow.Plant.Watered', SproutSeen: 'Grow.Plant.Checked', LampMoved: 'Grow.Lamp.Set',
  FirstSleep: 'Time.Sleep.Started', FirstText: 'Order.Requested', FirstBag: 'Craft.Bag.Sealed', FirstSale: 'Sale.Completed', OwnSale: 'Sale.Completed',
  SecondSeed: 'Grow.Seed.Planted',
};

// Whether a sitting goes on from a save, instead of starting a new run on day 1.
const goesOn = (data) => dayOf(data.steps[0]?.minute ?? 0) > 1;

// ---- From steps to moments

// A moment: { ms, fromMs, minute, sort, title, lines, marks, now }.
//   sort   did (the player), saw (the game), gap (nothing was done), night
//   now    how everything stood when it was over
// They are in the order they ended, so time only ever goes forward.
export function momentsOf(data) {
  const names = { people: {}, packages: {}, strains: {}, bills: {}, ...data.names };
  const nameOf = (group, row, unknown) => wordsFor(names[group], row) ?? (row || unknown);
  const person = (row) => nameOf('people', row, 'somebody');
  const size = (row) => nameOf('packages', row, 'a bag');
  const bill = (row) => nameOf('bills', row, 'a bill');

  const moments = [];
  const orders = new Map(); // by number: who, what size, and when it was texted, knocked or opened to
  const heard = (id) => orders.get(String(id)) ?? {};
  // A sitting that goes on from a save has nobody's first anything in it, and no targets to be late for.
  const firsts = goesOn(data) ? [] : data.firsts ?? [];
  const sprout = firsts.find((first) => first.step === 'SproutSeen' && first.ms >= 0);
  const gaps = (data.stretches ?? []).filter((stretch) => data.marks?.[stretch.what] && stretch.to - stretch.from >= data.marks[stretch.what].show);
  const severalPlayers = data.steps.some((step) => step.by > 1);
  // Lines pasted in the wrong order, or a clock that jumped back, must not send the page back in time.
  let latest = 0;
  const steps = data.steps.map((step) => ({ ...step, with: step.with ?? {}, ms: (latest = Math.max(latest, step.ms)), loggedMs: step.ms }));

  let now = {};
  let gapAt = 0;       // the first gap not told yet
  let last = null;     // the newest moment, for what still belongs to it
  let weighing = null; // the grabs since the last bag
  let night = null;
  let looks = [];      // looks at the plant that no moment has told yet
  let glances = [];    // looks during the gap that is still going on

  const potIn = (state, key) => (state.pots ?? []).find((pot) => pot.key === key) ?? {};
  const start = (step, sort, title, lines = []) => {
    const ms = Math.max(step.ms, moments.at(-1)?.ms ?? 0);
    last = { ms, fromMs: step.ms, minute: step.minute, sort, title, lines, marks: [], now, steps: [step], pot: step.with?.pot };
    if (severalPlayers && step.by > 0) last.who = step.by === 1 ? 'The host' : `Player ${step.by}`;
    moments.push(last);
    return last;
  };
  const add = (moment, step, ...lines) => {
    moment.steps.push(step);
    moment.lines.push(...lines);
    moment.ms = Math.max(moment.ms, step.ms);
    moment.minute = Math.max(moment.minute, step.minute);
    moment.now = now;
    return moment;
  };
  const mark = (moment, kind) => { if (!moment.marks.includes(kind)) moment.marks.push(kind); };

  function needWords(need) {
    const order = heard(need.order);
    switch (need.need) {
      case 'EmptyPot': return 'the pot was empty, with a seed left to plant';
      case 'DeadPlant': return 'a dead plant was still in the pot';
      case 'RipePlant': return 'the plant was ready to cut';
      case 'DryPot': return 'the pot was dry';
      case 'LampTooClose': return 'the lamp was too close to the plant';
      case 'Door': return `${person(order.customer)} was at the door`;
      case 'Text': return `${person(order.customer)}'s text had no answer`;
      case 'Bag': return `there was no bag yet for ${person(order.customer)}'s ${size(order.package).replace(/^an? /, '')}`;
      default: return need.need;
    }
  }

  // A stretch in which nothing was done, told once it is over.
  function tellGap(gap) {
    const length = gap.to - gap.from;
    const moment = start({ ms: gap.to, minute: gap.minute, by: 0 }, 'gap', '');
    moment.fromMs = gap.from;
    moment.steps = [];
    if (gap.what === 'Needed') {
      moment.title = `Nothing done for ${stopwatch(length)}`;
      const needs = gap.needs ?? [];
      for (const need of needs.slice(0, NEEDS_TOLD)) {
        const late = need.since - gap.from;
        moment.lines.push(`${upper(needWords(need))}${late > 0 ? `, from ${stopwatch(late)} into it` : ''}.`);
      }
      if (needs.length > NEEDS_TOLD) moment.lines.push(`And ${many(needs.length - NEEDS_TOLD, 'more thing')} waited.`);
    } else if (gap.what === 'Waiting') {
      moment.title = `Waited ${stopwatch(length)} for a knock`;
      const due = (now.orders ?? []).filter((order) => order.status === 'Accepted').sort((a, b) => a.visit - b.visit)[0];
      if (due) moment.lines.push(`${person(due.customer)} was due at ${clock(due.visit)}. Nothing else needed doing.`);
    } else {
      moment.title = `Nothing to do for ${stopwatch(length)}`;
      const pots = (now.pots ?? []).filter((pot) => pot.planted);
      moment.lines.push(`No text, no order, and ${pots.length > 0 ? 'nothing to do in the pot' : 'no plant to look after'}.`);
      for (const pot of pots) {
        const signs = signsOf(pot);
        if (signs.length > 0) moment.lines.push(`The plant had ${listed(signs)}.`);
        if (pot.soaked) moment.lines.push('The soil was soaked.');
      }
    }
    if (glances.length > 0) moment.lines.push(`They looked at the plant meanwhile${times(visits(glances))}.`);
    glances = [];
    if (length >= data.marks[gap.what].mark) mark(moment, gap.what === 'Needed' ? 'stuck' : 'idle');
    last = null;
  }

  const visits = (steps) => steps.reduce((sum, step, at) => sum + (at === 0 || step.ms - steps[at - 1].ms > SAME_VISIT_MS ? 1 : 0), 0);

  // A look at the plant right before or after doing something to it is part of that.
  const nearby = (one, other) => /^Grow\./.test(one?.what ?? '') && Math.abs(one.ms - other.ms) <= SAME_VISIT_MS;

  // Any other look that belongs to no gap is a moment of its own.
  function tellLooks(next) {
    const told = looks;
    looks = [];
    if (told.length === 0 || nearby(moments.at(-1)?.steps.at(-1), told[0]) || (next?.by > 0 && nearby(next, told.at(-1)))) return;
    const moment = start(told[0], 'did', 'Looked at the plant');
    for (const step of told.slice(1)) add(moment, step);
    moment.now = told.at(-1).now;
    last = null;
  }

  // Kept with how things stood at the time, because more can happen before it is told.
  function look(step) {
    const gap = gaps[gapAt];
    if (sprout && step.loggedMs === sprout.ms) start(step, 'did', 'Saw the sprout');
    else if (gap && step.ms >= gap.from) glances.push(step);
    else looks.push({ ...step, now });
  }

  // What the game did while something was going on: a line of the night, or a moment of its own.
  function news(step, title, lines = [], marks = []) {
    let moment;
    if (night) moment = add(night, step, [`${title}.`, ...lines].join(' '));
    else moment = start(step, 'saw', title, lines);
    for (const kind of marks) mark(moment, kind);
    return moment;
  }

  // What came of the thing the player just did takes over the title, and what they did becomes its first line.
  function outcome(step, title, lines = [], marks = []) {
    const caused = !night && last && last.sort === 'did' && last.ms === step.ms;
    if (!caused) return news(step, title, lines, marks);
    last.lines.unshift(`${last.title}.`);
    last.title = title;
    add(last, step, ...lines);
    for (const kind of marks) mark(last, kind);
    return last;
  }

  function grab(step) {
    if (!weighing || last !== weighing) {
      weighing = start(step, 'did', 'Weighed out some buds');
      weighing.grabs = [];
    }
    weighing.grabs.push(step);
    if (weighing.grabs.length > 1) add(weighing, step);
    const on = weighing.grabs.filter((one) => one.what === 'Craft.Scale.Added').length;
    const off = weighing.grabs.length - on;
    if (on === 0) weighing.title = 'Took some buds back off the scale';
    else weighing.title = 'Weighed out some buds';
    weighing.lines = [`${on === 0 ? many(off, 'grab') : `${many(on, 'grab')} on${off > 0 ? `, ${off} back off` : ''}`}. The scale says ${grams(now.scales?.[0]?.shows ?? 0)}.`];
  }

  function seal(step) {
    const { with: said } = step;
    const row = wordsFor(data.sizes, said.target);
    const bag = (now.bags ?? []).find((one) => String(one.number) === said.bag);
    const moment = weighing && last === weighing ? add(weighing, step) : start(step, 'did', '');
    moment.title = `Sealed a bag${row ? `: ${size(row)}` : ` of ${grams(said.target)}`}`;
    moment.lines = [];
    const count = moment.grabs?.length ?? 0;
    if (count > 0) moment.lines.push(`${many(count, 'grab')}, ${stopwatch(step.ms - moment.fromMs)} from the first one to the seal.`);
    moment.lines.push(`The scale said ${grams(said.shown)}. It really holds ${grams(said.grams, 2)}${bag && bag.verdict !== 'exact' ? `, so it's ${bag.verdict}` : ''}.`);
    weighing = null;
  }

  function water(step, before) {
    const was = potIn(before, step.with.pot);
    const is = potIn(now, step.with.pot);
    const lines = [];
    if (was.planted) {
      lines.push(`The pot went from ${percent(was.water)} to ${percent(is.water)} full.`);
      if (was.dry) lines.push('It had gone dry.');
    }
    const again = last && last.steps.at(-1)?.what === step.what && last.steps.at(-1).by === step.by && last.pot === step.with.pot && step.ms - last.ms <= SAME_VISIT_MS;
    if (again) {
      last.pours += 1;
      last.lines = [`The pot went from ${percent(last.waterBefore)} to ${percent(is.water)} full, in ${last.pours} pours.`, ...last.lines.slice(1)];
      add(last, step);
      return;
    }
    const moment = start(step, 'did', 'Watered the plant', lines);
    moment.waterBefore = was.water ?? 0;
    moment.pours = 1;
  }

  function lamp(step, before) {
    const was = potIn(before, step.with.pot).lamp;
    const is = potIn(now, step.with.pot).lamp;
    if (step.by === 0 || !is || (was && Math.abs(was.heightCm - is.heightCm) < 0.5 && was.on === is.on)) return; // the game sets it too, when it loads
    const moved = was && Math.abs(was.heightCm - is.heightCm) >= 0.5 ? (is.heightCm > was.heightCm ? 'Raised the lamp' : 'Lowered the lamp') : `Switched the lamp ${is.on ? 'on' : 'off'}`;
    start(step, 'did', moved, [`${upper(lampPlace(potIn(now, step.with.pot)))}. The best distance is ${Math.round(is.bestCm)} cm${is.gapCm < is.burnCm ? ', and this close it burns' : ''}.`]);
  }

  // How long somebody waited, from a time this sitting's log gave.
  const after = (since, step, what) => (since === undefined ? [] : [`${stopwatch(step.ms - since)} after ${what}.`]);

  function play(step, before) {
    const said = step.with;
    const order = heard(said.order);
    const who = person(said.customer ?? order.customer);
    switch (step.what) {
      case 'Session.Started': {
        for (const open of now.orders ?? []) orders.set(String(open.id), { customer: open.customer, package: open.package, opened: open.opened });
        start(step, 'saw', 'The sitting starts', [`Day ${dayOf(step.minute)}, ${clock(step.minute)}.`]);
        last = null;
        return;
      }
      case 'Grow.Hours.Passed':
      case 'Craft.Hours.Passed':
      case 'Time.Day.Ended':
        return;
      case 'Grow.Plant.Checked': look(step); return;
      case 'Craft.Scale.Added':
      case 'Craft.Scale.Taken': grab(step); return;
      case 'Craft.Bag.Sealed': seal(step); return;
      case 'Grow.Plant.Watered': water(step, before); return;
      case 'Craft.Tray.Hung': start(step, 'did', 'Hung buds up to dry', [said.rail === 'yes' ? 'On the rail by the lamp.' : 'On the line.', ...(Number(said.touching) > 0 ? ['Some branches touch.'] : [])]); return;
      case 'Craft.Tray.Jarred': start(step, 'did', 'Jarred the buds'); return;
      case 'Craft.Jar.Lid': start(step, 'did', said.off === 'yes' ? "Lifted a jar's lid" : "Put a jar's lid back"); return;
      case 'Craft.Branch.Given': news(step, 'Plumber left a branch to dry'); return;
      case 'Grow.Lamp.Set': lamp(step, before); return;
      case 'Room.Closet.Opened': start(step, 'did', 'Opened the closet'); return;
      case 'Grow.Seed.Planted': start(step, 'did', 'Planted a seed', [`${nameOf('strains', said.strain, 'No name')}.`]); return;
      case 'Grow.Pot.Cleared': start(step, 'did', 'Cleared the pot'); return;
      case 'Grow.MaleFlowers.Picked': start(step, 'did', 'Picked the male flowers off'); return;
      case 'Grow.Plant.Harvested':
        start(step, 'did', 'Cut the plant', [`${grams(said.grams)}. It was ${wordsFor(STAGE_WORDS, potIn(before, said.pot).stage) ?? 'in the pot'}.`, `${percent(said.clean)} of the trimming was clean.`]);
        return;
      case 'Grow.Plant.StageChanged':
        news(step, wordsFor(STAGE_NEWS, said.stage) ?? 'The plant changed', [], said.stage === 'dead' ? ['lost'] : []);
        return;
      case 'Teach.Nudge.Played': {
        const summary = /^Summary_([A-Za-z]+)/.exec(said.nudge ?? '')?.[1];
        if (summary) {
          const words = wordsFor(SUMMARY_LINES, summary) ?? summary.replace(/(?!^)([A-Z])/g, ' $1').toLowerCase();
          news(step, `The day's summary said: ${words}`);
          return;
        }
        const [words, stuck] = wordsFor(HINTS, said.nudge) ?? [`something${said.nudge ? `: ${said.nudge}` : ''}`, true];
        news(step, `The game hinted ${words}`, [], stuck ? ['hint'] : []);
        return;
      }
      case 'Order.Requested':
        orders.set(said.order, { customer: said.customer, package: said.package, textedMs: night ? undefined : step.ms });
        news(step, `${who} texted`, [`Wants ${size(said.package)}, around ${clock(said.visit)} on day ${dayOf(said.visit)}.`]);
        return;
      case 'Order.Answered':
        start(step, 'did', said.accept === 'yes' ? `Said yes to ${who}` : `Said no to ${who}`, [`${upper(size(order.package))}.`, ...after(order.textedMs, step, 'the text')]);
        return;
      case 'Order.Declined': if (last?.steps.at(-1)?.what === 'Order.Answered') add(last, step); else news(step, `${who} heard no`); return;
      case 'Order.Expired': news(step, `${who}'s text ran out`, ['Nobody had answered it.'], ['lost']); return;
      case 'Order.Answered.Less':
        start(step, 'did', `Offered ${who} less`, [`${upper(size(said.size))} instead of ${size(order.package)}.`, ...after(order.textedMs, step, 'the text')]);
        return;
      case 'Order.Offered': if (last?.steps.at(-1)?.what === 'Order.Answered.Less') add(last, step); else news(step, `${who} was offered ${size(said.package)}`); return;
      case 'Order.Offer.Answered':
        if (said.how !== 'takes') { news(step, `${who} would rather wait`, ['The order is off.'], ['lost']); return; }
        order.package = said.package;
        news(step, `${who} took ${size(said.package)}`);
        return;
      case 'Visitor.Arrived':
        order.knockedMs = night ? undefined : step.ms;
        news(step, `${who} knocked`, [`Here for ${size(said.package ?? order.package)}.`]);
        return;
      case 'Visitor.Answered':
        order.opened = true;
        start(step, 'did', `Opened the door to ${who}`, after(order.knockedMs, step, 'the first knock'));
        return;
      case 'Sale.Bag.Offered': {
        const bag = (before.bags ?? []).find((one) => String(one.number) === said.bag);
        const moment = start(step, 'did', `Showed ${who} a bag`, bag ? [`It holds ${grams(bag.grams, 2)}.`] : []);
        order.opened = true;
        const still = (now.orders ?? []).find((open) => String(open.id) === said.order);
        if (still?.status === 'AtDoor') {
          moment.title = `${who} turned a bag down`;
          moment.lines.push(`Too light for ${size(order.package)}.`);
        }
        return;
      }
      case 'Sale.Countered': {
        const open = (now.orders ?? []).find((one) => String(one.id) === said.order);
        outcome(step, `${who} offered ${dollars(said.cents)}`, open?.ask ? [`The price was ${dollars(open.ask)}. Halfway is ${dollars(open.middle)}.`] : []);
        return;
      }
      case 'Sale.Extra.Refused': outcome(step, `${who} won't pay for the extra`, [`You asked ${dollars(said.cents)}.`]); return;
      case 'Sale.Push.Settled': outcome(step, `${who} agreed by text`, [`The price is ${dollars(said.cents)}.`]); return;
      case 'Sale.Haggle.Answered':
        order.opened = true;
        start(step, 'did', said.answer === 'hold' ? 'Held the price' : said.answer === 'theirs' ? `Took ${who}'s price` : `Met ${who} halfway`);
        return;
      case 'Sale.Completed':
        outcome(step, `${who} paid ${dollars(said.cents)}${said.credit === 'yes' ? ' on credit' : ''}`,
          [`For ${size(said.package ?? order.package)}, ${grams(said.grams, 2)}.`, ...(said.remark ? [`${who} noticed it was ${said.remark}.`] : [])]);
        return;
      case 'Sale.Lost': outcome(step, `${who} walked away`, ['Over the price.'], ['lost']); return;
      case 'Visitor.SentAway':
        order.opened = true;
        start(step, 'did', `Sent ${who} away`);
        return;
      case 'Visitor.Left':
        outcome(step, order.opened ? `${who} left with nothing` : `${who} gave up knocking`, order.opened ? [] : ['Nobody opened the door.'], ['lost']);
        return;
      case 'Sale.Price.Set':
        if (before.price === now.price) return; // looked at the price and left it
        start(step, 'did', `Set the price to ${dollars(said.cents)} a gram`);
        return;
      case 'Rent.Reminder': news(step, `${upper(bill(said.bill))} is due tomorrow`, said.cents ? [`${dollars(said.cents)}.`] : []); return;
      case 'Rent.Paid': news(step, `${upper(bill(said.bill))} was paid: ${dollars(said.cents)}`); return;
      case 'Rent.Missed': news(step, `${upper(bill(said.bill))} couldn't be paid`, [`There was ${dollars(before.cash ?? 0)} in the jar.`], ['lost']); return;
      case 'Demo.Ending.Evicted': news(step, 'Evicted: the run is over', [], ['lost']); return;
      case 'Visitor.Waiting': news(step, `${who} texted from outside the door`); return;
      case 'Time.Sleep.Started':
        night = start(step, 'night', step.by > 0 ? 'Went to bed' : 'Fell asleep on the floor', [`At ${clock(step.minute)}.`]);
        night.before = now;
        return;
      case 'Time.CameBack': news(step, 'Came back after a day away'); return;
      case 'Time.Sleep.Ended': {
        if (!night) { start(step, 'saw', 'Woke up'); return; }
        const was = night.before.pots?.[0];
        const is = now.pots?.[0];
        if (was?.planted && is?.planted && was.water !== is.water) night.lines.push(`Overnight the pot went from ${percent(was.water)} to ${percent(is.water)} full.`);
        add(night, step, `Up on day ${dayOf(step.minute)}, ${clock(step.minute)}.`);
        night = null;
        last = null;
        return;
      }
      default: {
        // A kind of line this page doesn't know yet: kept, in the log's own words.
        const words = Object.entries(said).map(([key, value]) => `${key} ${value}`).join(', ');
        if (step.by > 0) start(step, 'did', step.what, words ? [words] : []);
        else news(step, step.what, words ? [words] : []);
      }
    }
  }

  for (const step of steps) {
    for (; gapAt < gaps.length && gaps[gapAt].to <= step.ms; gapAt += 1) {
      tellLooks();
      night = null; // a stretch is waking time
      tellGap({ ...gaps[gapAt], minute: step.minute });
    }
    if (step.what !== 'Grow.Plant.Checked' && !/Hours\.Passed$/.test(step.what)) tellLooks(step);
    if (night && step.by > 0 && step.what !== 'Time.Sleep.Ended') night = null; // up and about, so the line that ended the night is missing
    const before = now;
    now = { ...now, ...step.now };
    play(step, before);
  }
  tellLooks();

  for (const first of firsts) {
    if (first.ms < 0) continue;
    const moment = moments.find((one) => one.steps.some((step) => step.loggedMs === first.ms && step.what === FIRST_LINES[first.step]));
    if (!moment) continue;
    const goal = first.target >= 0 ? stopwatch(first.target) : first.byDay > 0 ? `day ${first.byDay}` : '';
    const worry = first.late && first.worry >= 0 ? `, and past ${stopwatch(first.worry)} is a worry` : '';
    moment.lines.push(`${first.name}: ${stopwatch(first.ms)} in, on day ${first.day}.${goal ? ` The target is ${goal}${worry}.` : ''}`);
    moment.first = true;
    if (first.late) mark(moment, 'late');
  }
  const parted = steps.find((step) => step.parted);
  for (const moment of moments) if (parted && moment.ms >= parted.ms) moment.unsure = true;
  return moments;
}

// ---- What the plant looked like, in words

// What somebody looking at it would see is wrong.
function signsOf(pot) {
  if (pot.stage === 'dead') return [];
  return [[pot.droop >= SEEN_FROM, 'hanging leaves'], [pot.yellowing >= SEEN_FROM, 'yellowing leaves'], [pot.tipBurn >= SEEN_FROM, 'burnt tips'],
    [pot.legginess >= LANKY_FROM, 'a long, thin stem']].filter(([is]) => is).map(([, words]) => words);
}

export function plantWords(pot) {
  if (!pot?.planted) return 'An empty pot.';
  const signs = signsOf(pot);
  const soil = pot.soaked ? 'soaked' : pot.dry ? 'pale and dry' : 'dark and damp';
  const plant = pot.stage === 'seed' ? 'Nothing to see yet but soil' : `The plant is ${wordsFor(STAGE_WORDS, pot.stage) ?? pot.stage}${signs.length ? `, with ${listed(signs)}` : ''}`;
  return `${plant}. The soil is ${soil}.`;
}

// ---- The page

// How much of the closet the pictures show, from the soil up: the highest the lamp or the plant got in this
// sitting, and a bit of chain. One height for all of them, so growing looks like growing.
function closetTop(moments) {
  let highest = 60;
  for (const { now } of moments) for (const pot of now.pots ?? []) highest = Math.max(highest, pot.heightCm ?? 0, pot.lamp?.heightCm ?? 0);
  return highest + 12;
}

function sceneOf(pot, topCm) {
  const look = { ...pot, stage: upper(pot?.stage ?? 'seed') };
  const plant = pot?.planted ? drawPlant(look) : { svg: '', topY: 0 };
  const lamp = pot?.lamp ? { on: pot.lamp.on, heightCm: pot.lamp.heightCm, distanceCm: pot.lamp.gapCm, bestCm: pot.lamp.bestCm, burnCm: pot.lamp.burnCm } : null;
  const top = -topCm * PX_PER_CM;
  const water = pot?.planted ? pot.water : 0.4;
  return `<svg viewBox="-150 ${top} 300 ${-top + 75}" role="img" aria-label="${pot?.planted ? 'The plant at this moment' : 'The empty pot'}"><defs>${LIGHT_DEFS}</defs>`
    + `<rect x="-150" y="${top}" width="300" height="${-top + 75}" fill="#262a30"/><rect x="-150" y="62" width="300" height="13" fill="#1d2025"/>`
    + `${lamp ? drawLight(lamp, plant.topY) : ''}${drawPot({ hasSoil: true, planted: pot?.planted, water, soaked: pot?.soaked })}${plant.svg}${lamp ? drawLamp(lamp, top) : ''}</svg>`;
}

// Words always go in as text, never as HTML: a log can hold anything. A child that is null or empty is left out.
const fill = (node, ...children) => node.replaceChildren(...children.filter((child) => child !== null && child !== undefined && child !== ''));

function el(tag, className, ...children) {
  const node = document.createElement(tag);
  if (className) node.className = className;
  fill(node, ...children);
  return node;
}

function button(className, words, onClick) {
  const node = el('button', `walk-btn ${className}`, words);
  node.type = 'button';
  node.addEventListener('click', onClick);
  return node;
}

const TIME_WORDS = [['HandsOn', 'Doing something'], ['Needed', 'Something waited to be done'], ['Waiting', 'Waiting for a knock'], ['Quiet', 'Nothing needed doing']];
const SORT_WORDS = { did: 'They did', saw: 'They saw', gap: 'Nothing done', night: 'Night' };
const STATUS_WORDS = { Texted: 'no answer yet', Accepted: 'said yes', AtDoor: 'at the door', Haggling: 'haggling' };

const markSign = (kind) => {
  const sign = el('span', `walk-sign ${kind}`, MARKS[kind].sign);
  sign.setAttribute('aria-hidden', 'true');
  return sign;
};
const markTag = (kind) => el('span', `walk-tag ${kind}`, markSign(kind), MARKS[kind].words);

export function openWalk(host, data, close) {
  const root = el('div', 'walk');
  host.replaceChildren(root);
  if (!data.played) {
    root.append(el('header', 'walk-head', el('h1', '', 'This log can\'t be played again'), close ? button('', 'Close', close) : null),
      el('div', 'walk-body', ...data.problems.map((problem) => el('p', '', `${upper(problem)}.`)),
        el('p', 'walk-dim', 'Copy the whole log again, from its first line to its last, and try once more.')));
    return;
  }

  const moments = momentsOf(data);
  const marked = moments.map((moment, at) => at).filter((at) => moments[at].marks.length > 0);
  const endMs = Math.max(1, data.steps.at(-1).ms, moments.at(-1)?.ms ?? 0);
  const names = data.names;
  const topCm = closetTop(moments);
  let at = 0;
  let everything = false;

  // ---- The strip of time, the same on both screens

  function strip(onPick) {
    const bars = data.stretches.map(({ what, from, to }) => {
      const tall = what === 'HandsOn' || what === 'Needed';
      return `<rect class="${what}" x="${(from / endMs) * 1000}" width="${Math.max(0.8, ((to - from) / endMs) * 1000)}" y="${tall ? 6 : 15}" height="${tall ? 18 : 9}"/>`;
    }).join('');
    const dots = marked.map((index) => `<rect class="mark" x="${(moments[index].ms / endMs) * 1000 - 1.5}" width="3" y="0" height="4"/>`).join('');
    const picture = el('div', 'walk-bars');
    picture.innerHTML = `<svg viewBox="0 0 1000 24" preserveAspectRatio="none" aria-hidden="true">${bars}${dots}</svg>`; // numbers only
    const slider = el('input', 'walk-slider');
    Object.assign(slider, { type: 'range', min: 0, max: endMs, step: 1, value: 0 });
    slider.setAttribute('aria-label', 'Go to a time in the sitting');
    slider.addEventListener('input', () => {
      const wanted = Number(slider.value);
      let found = moments.findIndex((moment) => moment.ms >= wanted);
      if (found < 0) found = moments.length - 1;
      onPick(found);
    });
    return { node: el('div', 'walk-strip', picture, slider), move: (ms) => { slider.value = ms; slider.setAttribute('aria-valuetext', `${stopwatch(ms)} in`); } };
  }

  // ---- The overview: what to look at first

  function item(index) {
    const moment = moments[index];
    const node = button('walk-item', '', () => walkTo(index));
    node.replaceChildren(el('span', 'walk-when', stopwatch(moment.ms), el('small', '', `d${dayOf(moment.minute)} ${clock(moment.minute)}`)),
      el('span', 'walk-what', el('b', '', moment.title), ...moment.lines.slice(0, moment.marks.length ? 2 : 1).map((line) => el('small', '', line))),
      el('span', 'walk-signs', ...moment.marks.map(markTag)));
    return node;
  }

  function warnings() {
    const out = [];
    if (data.numbers?.length) out.push(el('div', 'walk-warn walk-note', el('b', '', 'Played in the Sandbox. '), `${data.numbers.join('. ')}.`));
    if (data.differences > 0) {
      out.push(el('div', 'walk-warn', el('b', '', 'The replay and the game disagree from one point on.'), ` What they did, the sales and the times still hold. The plant, the cash and the orders may be off after it. The first place: ${data.differs[0]}. `
        + 'The usual reason is that a data table changed after they played.'));
    }
    if (data.cutOff) out.push(el('div', 'walk-warn', 'The log stops in the middle of a line, so the game closed suddenly or the end wasn\'t copied. Everything up to there is here.'));
    if (!data.selling) out.push(el('div', 'walk-warn', 'This build had no phone, jar or rent yet, so only the plant and the table are here.'));
    if (data.problems.length > 0) out.push(el('div', 'walk-warn', el('b', '', 'Left out: '), data.problems.slice(0, 3).join('; '), data.problems.length > 3 ? `, and ${data.problems.length - 3} more.` : '.'));
    return out;
  }

  function overview() {
    const first = data.steps[0];
    const final = data.steps.at(-1);
    const total = {};
    for (const { what, from, to } of data.stretches) total[what] = (total[what] ?? 0) + to - from;
    const awake = Math.max(1, Object.values(total).reduce((sum, ms) => sum + ms, 0));
    const bars = strip((index) => walkTo(index));
    const missed = (goesOn(data) ? [] : data.firsts).filter((one) => one.ms < 0).map((one) => one.name.toLowerCase());

    const list = el('div', 'walk-list');
    const heading = el('h2', '');
    const toggle = button('walk-quiet', '', () => { everything = !everything; relist(); });
    function relist() {
      const shown = everything ? moments.map((moment, index) => index) : marked;
      heading.textContent = everything ? `Every moment (${moments.length})` : `Stuck, idle or lost (${marked.length})`;
      toggle.textContent = everything ? 'Only the marked' : 'Show all';
      const rows = [];
      let day = 0;
      for (const index of shown) {
        const today = dayOf(moments[index].sort === 'night' ? moments[index].steps[0].minute : moments[index].minute);
        if (today !== day) rows.push(el('h3', '', `Day ${today}`));
        day = today;
        rows.push(item(index));
      }
      list.replaceChildren(...(rows.length ? rows : [el('p', 'walk-dim', 'Nothing was marked: no long waits, no lost sales, and every first on time.')]));
    }
    relist();

    fill(root,
      el('header', 'walk-head', el('h1', '', data.tester ? `${data.tester}, step by step` : 'Step by step'), close ? button('', 'Close', close) : null),
      el('div', 'walk-body',
        el('p', 'walk-dim', `Day ${dayOf(first.minute)}, ${clock(first.minute)} to day ${dayOf(final.minute)}, ${clock(final.minute)}. ${stopwatch(endMs)} of real time.`),
        ...warnings(),
        bars.node,
        el('ul', 'walk-key', ...TIME_WORDS.map(([what, words]) => el('li', '', el('i', what), `${words} `, el('b', '', `${stopwatch(total[what] ?? 0)}, ${percent((total[what] ?? 0) / awake)}`)))),
        el('div', 'walk-row', heading, toggle),
        list,
        missed.length ? el('p', 'walk-dim', `Not in this sitting: ${listed(missed)}.`) : null),
      el('footer', 'walk-foot', button('walk-main', at > 0 ? 'Go on from where you were' : 'Start at the beginning', () => walkTo(at))));
  }

  // ---- One moment

  function table(moment, before) {
    const { now } = moment;
    const pot = (now.pots ?? []).find((one) => one.key === moment.pot) ?? now.pots?.[0];
    const rows = [];
    // A row whose words differ from the moment before is marked as changed.
    const row = (name, wordsIn, extra) => {
      const words = wordsIn(now);
      if (words === null) return;
      const changed = before && wordsIn(before.now) !== words;
      rows.push(el('div', changed ? 'walk-fact changed' : 'walk-fact', el('dt', '', name), el('dd', '', words, extra ? el('small', '', extra) : null)));
    };
    const same = (state) => (state.pots ?? []).find((one) => one.key === pot?.key);
    row('Water in the pot', (state) => { const one = same(state); return one?.planted ? percent(one.water) : null; }, pot?.soaked ? 'soaked' : pot?.dry ? 'too dry' : 'fine');
    row('Plant', (state) => { const one = same(state); return one?.planted ? `${upper(one.stage)}, ${one.heightCm.toFixed(0)} cm tall` : 'None'; });
    row('Lamp', (state) => { const one = same(state); return one?.lamp ? upper(lampPlace(one).replace('the lamp hangs ', '')) : null; },
      pot?.lamp && pot.lamp.gapCm < pot.lamp.burnCm ? 'too close' : '');
    if (data.selling) {
      const change = before ? now.cash - before.now.cash : 0;
      row('Cash', (state) => dollars(state.cash ?? 0), change ? `${change > 0 ? '+' : '−'}${dollars(Math.abs(change))}` : '');
      const bill = now.bills?.[0];
      const days = bill ? bill.day - dayOf(moment.minute) : 0;
      if (bill) row(names.bills[bill.bill] ?? bill.bill, (state) => `${dollars(state.bills[0].cents)}, day ${state.bills[0].day}`, days === 0 ? 'today' : days > 0 ? `in ${many(days, 'day')}` : '');
      row('Price', (state) => `${dollars(state.price ?? 0)} a gram`);
    }
    row('Loose buds', (state) => grams((state.trays ?? []).reduce((sum, tray) => sum + tray.grams, 0)));
    row('On the scale', (state) => { const shows = state.scales?.[0]?.shows ?? 0; return shows > 0 ? grams(shows) : null; });
    row('Sealed bags', (state) => ((state.bags ?? []).length ? (state.bags ?? []).map((bag) => grams(bag.target)).join(', ') : 'None'));
    return el('dl', 'walk-facts', ...rows);
  }

  function orderList(moment) {
    const open = moment.now.orders ?? [];
    if (!data.selling) return null;
    return el('section', 'walk-orders', el('h3', '', 'Orders'), ...(open.length === 0 ? [el('p', 'walk-dim', 'None open.')] : open.map((order) => el('p', '',
      el('b', '', names.people[order.customer] ?? order.customer), `, ${names.packages[order.package] ?? order.package}, day ${dayOf(order.visit)} at ${clock(order.visit)}: ${STATUS_WORDS[order.status] ?? order.status}`))));
  }

  let bars = null;
  let parts = null;

  function walkTo(index) {
    at = Math.max(0, Math.min(moments.length - 1, index));
    if (!parts) buildWalk();
    const moment = moments[at];
    const pot = (moment.now.pots ?? []).find((one) => one.key === moment.pot) ?? moment.now.pots?.[0];
    parts.when.replaceChildren(el('b', '', `Day ${dayOf(moment.minute)}, ${clock(moment.minute)}`),
      el('span', 'walk-dim', moment.fromMs < moment.ms ? `${stopwatch(moment.fromMs)} to ${stopwatch(moment.ms)}` : `${stopwatch(moment.ms)} in`, ` · ${at + 1} of ${moments.length}`));
    bars.move(moment.ms);
    parts.card.className = `walk-card ${moment.sort}${moment.marks.length ? ` ${moment.marks[0]}` : ''}`;
    fill(parts.card,
      el('div', 'walk-row', el('span', 'walk-sort', moment.who ?? SORT_WORDS[moment.sort]), ...moment.marks.map(markTag)),
      el('h2', '', moment.title), ...moment.lines.map((line) => el('p', '', line)),
      moment.unsure ? el('p', 'walk-dim', 'After the point where the replay and the game disagree, so the numbers below may be off.') : null);
    parts.scene.innerHTML = sceneOf(pot, topCm); // numbers and this file's own words only
    parts.seen.textContent = plantWords(pot);
    fill(parts.facts, table(moment, moments[at - 1]), orderList(moment));
    parts.back.disabled = at === 0;
    parts.next.disabled = at === moments.length - 1;
    parts.jump.disabled = !marked.some((one) => one > at);
    parts.body.scrollTop = 0;
  }

  function buildWalk() {
    bars = strip((index) => walkTo(index));
    parts = {
      when: el('div', 'walk-time'), card: el('section', 'walk-card'), scene: el('div', 'walk-scene'), seen: el('p', 'walk-seen'), facts: el('div', 'walk-now'),
      back: button('', 'Back', () => walkTo(at - 1)), next: button('walk-main', 'Next', () => walkTo(at + 1)),
      jump: button('', 'Next mark', () => walkTo(marked.find((one) => one > at) ?? at)),
    };
    parts.card.setAttribute('aria-live', 'polite');
    parts.body = el('div', 'walk-body', parts.card, el('div', 'walk-both', el('figure', 'walk-look', parts.scene, parts.seen), parts.facts));
    root.replaceChildren(el('header', 'walk-head', parts.when, button('', 'Overview', () => { parts = null; overview(); })), bars.node, parts.body,
      el('footer', 'walk-foot', parts.back, parts.jump, parts.next));
    parts.next.focus({ preventScroll: true });
  }

  root.tabIndex = -1;
  root.addEventListener('keydown', (event) => {
    if (!parts || event.target.tagName === 'INPUT') return;
    if (event.key === 'ArrowRight') walkTo(at + 1);
    else if (event.key === 'ArrowLeft') walkTo(at - 1);
    else return;
    event.preventDefault();
  });
  overview();
}
