// Brings a pretend phone's game to the moment a line of the quality page is about: a text just in,
// somebody at the door, a ripe plant, the rent day. It's the game's own page all the way. The days
// between are played by a robot that does what the goal strip asks, as fast as the page can.

import { readFileSync } from 'node:fs';

// Starts a run whose dice always fall the same way, so two scores of the same game agree.
// `numbers` is what the run changes, such as { Rent: 200 }.
export async function newRun(phone, { seed = 7, numbers, touch = true } = {}) {
  await phone.run((seed, numbers) => {
    const core = fa.core, begin = core.newGame;
    core.newGame = (choices) => { core.newGame = begin; return begin.call(core, { ...choices, seed }); };
    fa.game.newRun(numbers ?? undefined);
  }, seed, numbers ?? null);
  await phone.until(() => fa.view.phase === 'awake');
  // The game fetches its rendered pictures and its movements at the first touch, which a player has given
  // by now: without one, the game being measured is a plainer one than anybody plays.
  if (touch) await phone.run(() => document.getElementById('app').dispatchEvent(new PointerEvent('pointerdown', { bubbles: true })));
  await phone.wait(touch ? 1800 : 900);
}

// Only a cross you bred yourself asks for a name, so this opens a saved run with two of them drying and
// neither named, and weighs some of one onto the pan: the next seal opens the naming box.
export async function crossOnThePan(phone) {
  const save = readFileSync(new URL('../old-saves/2026-12-24-crosses-unnamed.save', import.meta.url), 'utf8').trim();
  await newRun(phone);
  await phone.run((save) => fa.game.paste(save), save);
  await phone.until(() => fa.view.phase === 'awake' && fa.view.trays.length > 1);
  await phone.wait(900);
  await phone.run(() => {
    fa.game.close();
    fa.room.goTo('table', true);
    fa.game.open('station');
    fa.game.send(`tray ${fa.view.trays.filter((t) => t.kind === 'harvest').pop().key}`);
    fa.game.send('size Eighth');
    for (let n = 0; n < 4; n += 1) fa.game.send('add handful');
  });
}

// The robot, which runs in the page. It plays until `stop` comes true or `days` are over, and tells
// what it did: { stopped, seconds (real time the clock ran), events: [{ day, minute, seconds, kind, what }] }.
// `stop` is one of STOPS. `only` true: it does nothing the strip doesn't ask for.
const ROBOT = async ({ stop, days, only }) => {
  const { nextGoal } = await import('./goals.js');
  const view = () => fa.view;
  const events = [], seen = new Set();
  let ms = 0, wantedLamp = null;
  const note = (kind, what, again = false) => {
    if (!again && seen.has(`${kind}:${what}`)) return;
    seen.add(`${kind}:${what}`);
    events.push({ day: view().clock.day, minute: view().clock.minute, seconds: Math.round(ms / 1000), kind, what });
  };
  const send = (line) => { const reply = fa.game.send(line); if (reply.ok) note('did', line.split(' ')[0], true); return reply; };
  const tick = () => { ms += 250; fa.take(fa.core.tick(250)); };
  const grams = (row) => fa.core.rules.packages.find((p) => p.row === row).grams;
  const STOPS = {
    text: (v) => v.orders.some((o) => o.status === 'Texted'),
    accepted: (v) => v.orders.some((o) => o.status === 'Accepted'),
    bag: (v) => v.bags.length > 0,
    knock: (v) => v.door.knocking,
    caller: (v) => Boolean(v.door.caller),
    haggle: (v) => v.door.caller?.status === 'Haggling',
    sale: (v) => v.jar.cents > startCents,
    seedling: (v) => v.pot.planted && v.pot.stage !== 'Seed',
    ready: (v) => ['ready', 'late'].includes(v.pot.harvest),
    trim: (v) => v.trim?.open,
    naming: (v) => v.naming?.open,
    bed: (v) => v.mattress.lit,
    summary: (v) => v.phase === 'summary',
    rent: (v) => v.phase === 'summary' && v.rent.daysUntil <= 0,
    evicted: (v) => v.phase === 'evicted',
    never: () => false,
  };
  const startCents = view().jar.cents;
  for (let turns = 0; turns < 400000; turns += 1) {
    const v = view();
    if (STOPS[stop](v)) return { stopped: true, seconds: Math.round(ms / 1000), events, day: v.clock.day, phase: v.phase };
    if (v.phase === 'evicted' || v.clock.day > days) break;
    if (turns % 4000 === 3999) await new Promise((r) => setTimeout(r, 0));
    if (v.phase === 'summary') {
      note('screen', 'the day\'s end');
      for (const got of v.book?.new ?? []) note('sticker', got);
      if (v.rent.daysUntil <= 0) note('screen', 'rent day');
      note('slept', `day ${v.clock.day}`);
      send('wake'); continue;
    }
    // Wet buds go on the line, come down when the stem snaps, and are then dry weed on the table.
    if (v.drying && !only) {
      for (const { id, stem, place } of v.drying.line.branches) if ((place === 'line' || place === 'lamp') && ['snaps', 'crumbles'].includes(stem)) send(`down ${id}`);
      const branches = view().drying.line.branches;
      let hung = branches.filter((b) => b.place === 'line' || b.place === 'lamp').length;
      for (const { id, place, tag } of branches) {
        if (place !== 'basket') continue;
        if (!tag) send(`weigh ${id}`);
        if (send(`clip ${id} line ${hung * 200}`).ok) hung += 1;
      }
    }
    if (v.naming?.open) { note('screen', 'naming'); send('name Test Batch'); continue; }
    if (v.trim?.open) { note('screen', 'trimming'); for (let i = 0; i < 12; i += 1) tick(); send('trim 8 8'); continue; }
    for (const t of v.phone.threads) note('person', t.contact);
    for (const o of v.orders) note('size', o.package);
    if (v.pot.planted) note('stage', v.pot.stage);
    if (v.door.caller) note('caller', v.door.caller.customer);
    if (v.door.caller?.status === 'Haggling') note('screen', 'haggling');
    for (const got of v.book?.new ?? []) note('sticker', got);
    if (v.jar.cents > startCents) note('money', 'first sale');
    const goal = nextGoal({ view: v, rules: fa.core.rules, core: fa.core, page: fa.page });
    note('goal', goal.key);
    const asked = (...keys) => !only || keys.includes(goal.key);
    const pot = v.pot;
    if (!v.closet.opened) { if (send('closet').ok) continue; }
    if (pot.stage === 'Dead') { note('screen', 'dead plant'); if (only) return { stopped: false, dead: true, seconds: Math.round(ms / 1000), events, day: v.clock.day, phase: v.phase }; send('clear'); continue; }
    if (!pot.soil && pot.seeds > 0 && send('soil').ok) continue;
    if (pot.soil && !pot.planted && pot.seeds > 0 && send('seed').ok) continue;
    if (v.trays.some((t) => t.where === 'closet') && send('stash').ok) continue;
    if (['ready', 'late'].includes(pot.harvest) && asked('late') && send('cut').ok) continue;
    if (pot.planted && pot.soilLook === 'pale' && asked('water', 'wilt')) {
      for (let n = 0; view().pot.soilLook !== 'dark' && n < 40; n += 1) if (!send('pour 250').ok) break;
      send('pour end');
    }
    if (pot.planted && !only) {
      const want = Math.round(v.lamp.heightCm - v.lamp.gapCm + fa.core.rules.lamp.bestGapCm);
      if (Math.abs(v.lamp.gapCm - fa.core.rules.lamp.bestGapCm) > 5 && want !== wantedLamp) { wantedLamp = want; send(`lamp ${want}`); send('lamp end'); }
    }
    // What the strip asks for with a text or a bud, done the way a player's look at it is told.
    if (goal.key === 'read') { send('phone'); for (const t of v.phone.threads) send(`read ${t.contact}`); continue; }
    if (goal.lesson) { send(`saw line ${goal.lesson.name}`); send(goal.lesson.name === 'Look' ? 'saw bud stash' : 'saw prices'); tick(); continue; }
    const texted = v.orders.find((o) => o.status === 'Texted');
    if (texted) { if (v.phone.unread) send(`read ${texted.customer}`); if (send(`accept ${texted.id}`).ok) continue; send(`decline ${texted.id}`); }
    const unbagged = v.orders.filter((o) => o.status !== 'Texted').find((o) => !v.bags.some((b) => b.size === o.package));
    if (unbagged) {
      const need = grams(unbagged.package);
      const tray = v.trays.find((t) => t.where === 'table' && t.grams + (t.key === v.scale.tray ? v.scale.reading : 0) >= need - 0.05);
      if (tray) {
        if (v.scale.tray !== tray.key) send(`tray ${tray.key}`);
        send(`size ${unbagged.package}`);
        for (let n = 0; view().scale.reading < need - 0.05 && n < 60; n += 1) { const left = need - view().scale.reading; if (!send(`add ${left > 1.6 ? 'handful' : left > 0.3 ? 'pinch' : 'crumb'}`).ok) break; }
        if (send('seal').ok) continue;
      }
    }
    if (v.door.knocking) { send('door open'); continue; }
    const caller = v.door.caller;
    if (caller) {
      if (caller.status === 'Haggling') { send('middle'); continue; }
      const bag = v.bags.find((b) => b.size === caller.package);
      if (bag) { if (send(`offer ${bag.number}`).ok) continue; } else if (!v.trays.some((t) => t.grams >= grams(caller.package))) { send('door close'); continue; }
    } else if (v.door.open) { send('door close'); continue; }
    if (v.mattress.lit) { send('sleep'); continue; }
    tick();
  }
  const v = view();
  return { stopped: false, seconds: Math.round(ms / 1000), events, day: v.clock.day, phase: v.phase };
};

// Plays on until `stop` (a name in STOPS above), at most `days` days into the run.
export async function playUntil(phone, stop, { days = 12, only = false } = {}) {
  const told = await phone.run(`(${ROBOT})(${JSON.stringify({ stop, days, only })})`);
  if (!told.stopped && stop !== 'never') throw new Error(`The robot never got to "${stop}" (day ${told.day}, ${told.phase}).`);
  await phone.wait(700);
  return told;
}

// Starts a run in which nothing is sold and the rent is as high as the game lets it be, and sleeps
// through it: to the card of the unpaid rent day ('rent'), or to the end a night later ('evicted').
export async function neverPay(phone, stop) {
  await newRun(phone, { numbers: { Rent: 100000, StartingCash: 0 } }); // the game holds both to its own limits
  const there = await phone.run((stop) => {
    for (let night = 0; night < 30; night += 1) {
      const v = fa.view;
      if (stop === 'evicted' ? v.phase === 'evicted' : v.phase === 'summary' && v.rent.daysUntil <= 0) return true;
      fa.game.send(v.phase === 'summary' ? 'wake' : 'sleep');
    }
    return false;
  }, stop);
  if (!there) throw new Error(`Thirty nights without paying never came to "${stop}".`);
  await phone.wait(700);
}

// Turns to a place of the room at once: 'door', 'table', 'closet' or 'bed'.
export async function goTo(phone, place) {
  await phone.run((place) => { fa.game.close(); fa.room.goTo(place, true); }, place);
  await phone.wait(500);
}

// With somebody at the open door: { names, stand, leave }. `stand(name)` shows that customer in the doorway
// instead, with their own pictures, and `stand('')` nobody. Only the page is told: the game's rules still
// have the one who knocked, and `leave()` shows them again.
export async function atTheDoor(phone) {
  const names = await phone.run(() => {
    const tick = fa.core.tick, kept = fa.view.door.caller;
    let name = kept.customer;
    const put = (view) => ({ ...view, door: { ...view.door, caller: name ? { ...kept, customer: name } : null } });
    fa.core.tick = (...given) => { const reply = tick.apply(fa.core, given); return reply.view ? { ...reply, view: put(reply.view) } : reply; };
    window.__stand = (who) => { name = who; fa.take({ view: put(fa.view) }); };
    window.__leave = () => { __stand(kept.customer); fa.core.tick = tick; };
    return fa.core.rules.contacts.filter((c) => c.knock).map((c) => c.row); // the landlord never knocks
  });
  return { names, stand: (name) => phone.run((name) => __stand(name), name), leave: () => phone.run(() => __leave()) };
}
