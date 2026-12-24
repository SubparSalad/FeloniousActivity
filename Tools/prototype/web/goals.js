// The goal strip: one line at the top that says what to do next, and the jar
// against the rent. Phone games keep the goal and the money in sight all the time
// (docs/browser/mobile-game.md); the PC game keeps its room quiet, and Settings can switch
// this off to get that room back.
//
// The strip only reads what the game already reports. It keeps nothing of its own,
// so a saved run, an old save and a run that started without it all get the right
// line. It never reads the plant for you: after the first watering it has nothing
// to say about water, light or when to cut until the harm is done and anybody can
// see it. Then it says how to save what is left (the rescue lines, below).
import { bookCount, bookOpen } from './book.js';
import { capital, envelopeSeeds, seedsLeft } from './words.js';
import { countAt } from './juice.js';

const nameOf = (ui, row) => (ui.rules.contacts.find((c) => c.row === row) || { displayName: row }).displayName;
const sizeOf = (ui, row) => (ui.rules.packages.find((p) => p.row === row) || { displayName: row }).displayName;

// A size reads with its article, such as "a quarter".
// The bag on the table that would do for this size, as the table names its piles:
// by the lowest number among bags of the same product and size.
function pileFor(view, size, held) {
  const bag = view.bags.find((b) => b.size === size && b.number !== held && !b.moldy);
  if (!bag) return '';
  const pile = view.bags.filter((b) => b.product === bag.product && b.size === bag.size && b.number !== held && !b.moldy);
  return `bag-${Math.min(...pile.map((b) => b.number))}`;
}

const SLACK = 0.05; // the weights arrive rounded to a tenth
const gramsOf = (packages, row) => packages.find((p) => p.row === row)?.grams || 0;

// The sizes the scale and the price page offer. One that goes cheaper a gram, a half or an ounce,
// shows once somebody has asked for it, or while there is a bag of it: until then nobody buys it.
export function sizesShown(view, packages) {
  const wanted = new Set([view.scale.size, ...view.bags.map((b) => b.size), ...view.orders.map((o) => o.package)]);
  for (const thread of view.phone.threads) for (const entry of thread.entries) if (entry.order) wanted.add(entry.order.package);
  return packages.filter((p) => !(p.share < 1) || wanted.has(p.row));
}
// What is loose in each tray and can be bagged: nothing yet from buds that are still on the line or
// damp. A moldy bag is refused at the door, so it counts for nothing. Two trays don't go on the pan together, so each bag still to be made has to come out of one tray.
const looseIn = (view) => view.trays.map((t) => (t.damp ? 0 : t.grams + (t.key === view.scale.tray ? view.scale.reading : 0)));
const good = (bags) => bags.filter((b) => !b.moldy);
// The smallest that's big enough, so a bigger one is left for a bigger order.
const fits = (list, want) => list.reduce((best, g, i) => (g >= want - SLACK && (best < 0 || g < list[best]) ? i : best), -1);
// The same among sealed bags, where a customer takes a bigger one for the price of what they asked
// for. Nothing past twice that is put forward: an ounce for an eighth would give the ounce away.
const fitsBag = (list, want) => fits(list.map((g) => (g <= 2 * want + SLACK ? g : 0)), want);

// The goal while somebody waits for your answer on the price.
const HAGGLES = {
  final: 'Take their offer, or no deal',
  thin: 'Charge its weight, or hold your price',
  push: 'Hold, meet halfway or give in',
  old: 'Hold your price, or meet in the middle',
};

// Whether what's in hand covers this order on top of the ones already said yes to. A sealed bag
// counts as the size written on it, which is all the player knows. A promise that can't be kept
// either way takes nothing, so it doesn't stand in the way of this one. The bag being haggled
// over is already the haggler's: neither it nor their order is counted.
export function canFill(view, packages, order) {
  const { bags, scale, orders, door } = view;
  const offered = door?.caller?.status === 'Haggling' ? door.caller : null;
  // The smaller bag somebody is still thinking about is spoken for too.
  const promised = orders.filter((o) => ['Accepted', 'AtDoor', 'Haggling', 'Offered'].includes(o.status) && o.id !== offered?.order)
    .map((o) => (o.status === 'Offered' ? { ...o, package: o.offered } : o));
  // Which of these can be filled together, the biggest first.
  const filled = (list) => {
    const sealed = good(bags).filter((b) => !offered || b.number !== offered.bag).map((b) => gramsOf(packages, b.size));
    const loose = looseIn(view);
    let baggies = scale.baggies;
    return [...list].sort((a, b) => gramsOf(packages, b.package) - gramsOf(packages, a.package)).filter((one) => {
      const want = gramsOf(packages, one.package);
      const bag = fitsBag(sealed, want);
      if (bag >= 0) { sealed.splice(bag, 1); return true; }
      const tray = fits(loose, want);
      if (tray < 0 || baggies < 1) return false;
      loose[tray] -= want;
      baggies -= 1;
      return true;
    });
  };
  const kept = filled(promised);
  const both = filled([...promised, order]);
  return both.includes(order) && kept.every((one) => both.includes(one));
}

// How each of these orders can be filled, the first in the list first: { bag } is a sealed one of
// the right size, { tray } the tray to weigh it out of, { bigger } a sealed one with more in it
// than was asked for, which a customer takes too. An order that isn't in the answer can't be
// filled at all. Bags of the right size are given out before anything else, so nobody is sent off
// with a bigger one that somebody else is coming for.
export function waysToFill(view, packages, orders) {
  const bags = good(view.bags);
  const loose = looseIn(view);
  let { baggies } = view.scale;
  const ways = new Map();
  for (const order of orders) {
    const at = bags.findIndex((b) => b.size === order.package);
    if (at >= 0) ways.set(order.id, { bag: bags.splice(at, 1)[0] });
  }
  for (const order of orders.filter((o) => !ways.has(o.id))) {
    const want = gramsOf(packages, order.package);
    // What is on the table already comes before a jar that has to be carried there.
    const near = fits(loose.map((g, i) => (view.trays[i].where === 'closet' ? 0 : g)), want);
    const tray = near >= 0 ? near : fits(loose, want);
    if (tray >= 0 && baggies > 0) {
      loose[tray] -= want;
      baggies -= 1;
      ways.set(order.id, { tray: view.trays[tray] });
      continue;
    }
    const bigger = fitsBag(bags.map((b) => gramsOf(packages, b.size)), want);
    if (bigger >= 0) ways.set(order.id, { bigger: bags.splice(bigger, 1)[0] });
  }
  return ways;
}

// The lessons a run gives once each. The core says which are up, the newest first, and with which
// tray to look at (core/Lessons.cpp). The light is on the tool, never on the answer.
const LESSONS = {
  Look: { key: 'look', text: "It's what they're used to. Look closely" },
  Price: { key: 'price', text: 'Look at your bud, then name a price' },
};
const LESSON_KEYS = Object.values(LESSONS).map((lesson) => lesson.key);

function lessonGoal(view) {
  const [up] = view.lessons.up;
  if (!up) return null;
  return { ...LESSONS[up.name], spot: 'table', thing: up.tray ? `look-${up.tray}` : 'phone', lesson: up };
}

// The plant's two rescue lines, for a player who only follows the strip. They come late on purpose:
// leaves only hang once the plant has suffered, and buds past their best are worth less already, so
// somebody who reads the plant is always ahead of the strip.
const HANGS = 0.3; // of the leaves' whole way down: from here on anybody can see it
// Once the male flowers have opened it is too late, and a dead plant has nothing to save.
export const canPick = (pot) => Boolean(pot.maleFlowers) && !(pot.malesOpen >= 1) && pot.stage !== 'Dead';

// The timer and the dark hours, each named once, the first time it matters, and never when.
// view.dial is null until the timer is in.
function nightGoal(view, page, goal) {
  const { pot, dial, lamp, closet } = view;
  if (canPick(pot)) return goal('males', 'Male flowers. Pick them off', 'closet', 'males');
  // Never says which. A shut closet in its dark hours stays shut: the look can wait for morning.
  if (pot.joint && !pot.joint.looked && pot.stage !== 'Dead' && (closet.opened || lamp.on !== false)) return goal('joint', 'Flowering. Look at the joints', 'closet', 'joint');
  if (!dial || !pot.planted) return null;
  const young = ['Seed', 'Seedling'].includes(pot.stage);
  const unseen = young && page.sawTimerFor !== pot.strain;
  // A home cross's strain row is only the plant it came off: no line may call it by that.
  if (pot.cross && unseen && dial.alwaysOn) return goal('dial', 'A cross may want long nights. There is the timer', 'closet', 'timer');
  if (pot.cross) return lamp.on === false && closet.opened && !page.shutOnce ? goal('shut', 'The lamp is off. Shut the closet to keep the dark', 'closet', 'closet-shut') : null;
  if (pot.strain === 'RentParty' && unseen && dial.alwaysOn) return goal('dial', 'Maui Wowie flowers on long nights. There is the timer', 'closet', 'timer');
  if (pot.strain === 'ShortNotice' && unseen && !dial.alwaysOn) return goal('dial', 'Northern Lights Auto flowers by age. The lamp can stay on', 'closet', 'timer');
  if (pot.strain === 'RentParty' && lamp.on === false && closet.opened && !page.shutOnce) return goal('shut', 'The lamp is off. Shut the closet to keep the dark', 'closet', 'closet-shut');
  return null;
}

// The loupe, named once for each plant: when its hairs start to turn, which is before its resin is
// ready. It says to look, never that it is time.
const TURNING = 0.15;
// Not while the lamp is off: the plant is in its night, and going to look would break it.
function loupeGoal({ pot, lamp }, page, goal) {
  if (!pot.loupe || lamp?.on === false || !(pot.hairShare >= TURNING) || page.sawLoupeFor === pot.budSeed) return null;
  return goal('loupe', 'The hairs are turning. Look with the loupe', 'closet', 'loupe');
}

function rescueGoal({ pot }, page, goal) {
  if (!pot.planted || pot.stage === 'Dead') return null;
  // Only over pale soil. Leaves hang from too much water as well, and then there is only waiting.
  if (pot.soilLook === 'pale' && pot.droop >= HANGS) {
    if (page.held === 'can') return goal('wilt', 'Pour until the soil turns dark', 'closet', 'pot');
    return goal('wilt', 'The leaves hang. Fetch the watering can', page.canAt, 'can');
  }
  return pot.harvest === 'late' ? goal('late', 'The buds are past their best. Harvest', 'closet', 'pot') : null;
}

// What to do next: { key, text, spot, thing }. `spot` is where it happens and
// `thing` the id of what to touch there, both empty when there is only waiting.
export function nextGoal(ui) {
  const { view, page, core } = ui;
  const { pot, door, orders } = view;
  const goal = (key, text, spot = '', thing = '') => ({ key, text, spot, thing });
  const day1 = view.clock.day === 1;
  const accepted = orders.filter((o) => o.status === 'Accepted').sort((a, b) => a.visitMinute - b.visitMinute);

  // The stash jar starts out in the closet, and the scale is on the table.
  const carry = () => (view.closet.opened ? goal('stash', 'Carry the stash jar to the table', 'closet', 'stash') : goal('closet', 'Open the closet', 'closet', 'closet-door'));

  // Somebody at the door comes before everything.
  const caller = door.caller;
  if (caller && caller.status === 'Haggling') return goal('haggle', HAGGLES[caller.final ? 'final' : caller.push] || HAGGLES.old, 'door');
  if (caller) {
    const who = nameOf(ui, caller.customer);
    const size = sizeOf(ui, caller.package);
    const heldBag = view.bags.find((b) => b.number === page.heldBag);
    const asked = { id: caller.order, package: caller.package };
    const way = waysToFill(view, ui.rules.packages, [asked, ...accepted]).get(asked.id);
    if (heldBag && !heldBag.moldy && (heldBag.size === caller.package || heldBag.size === way?.bigger?.size)) return goal('hand', `Hand ${who} the bag`, 'door', 'gap');
    if (!way) return goal('short', `You have nothing to sell ${who}`, 'door', 'door');
    if (way.tray?.where === 'closet') return carry();
    if (way.tray) return goal('rush', `${who} is waiting. Weigh ${size}`, 'table', 'scale');
    const bag = way.bag || way.bigger;
    return goal('fetch', `${who} is waiting. Take ${sizeOf(ui, bag.size)} to the door`, 'table', pileFor(view, bag.size, 0));
  }
  if (view.val?.here && door.open) return goal('val', 'Val is waiting. Pour what you can spare', 'door');
  if (door.knocking) return goal('knock', "Somebody's at the door", 'door', 'door');

  // A closet that was never opened holds the stash. Once the timer is in, shut is a choice.
  const shut = !view.closet.opened;
  if (shut && (day1 || !view.dial)) return carry();

  // The first minute, in the order that gets a seed in the ground.
  const soil = () => (!pot.soil ? goal('soil', 'Fill the pot with soil', 'closet', page.held === 'soil' ? 'pot' : 'soil') : null);
  const seed = () => {
    if (!pot.soil || pot.planted) return null;
    if (seedsLeft(view) > 0) return goal('seed', 'Plant a seed in the pot', 'closet', page.held === 'seeds' ? 'pot' : 'seeds');
    return envelopeSeeds(view) > 0 ? goal('seed', 'Plant a seed from an envelope', 'closet', 'envelopes') : null;
  };
  const clear = () => (pot.stage === 'Dead' ? goal('clear', 'Clear out the dead plant', 'closet', 'pot') : null);
  const water = () => {
    if (!day1 || !pot.planted || pot.soilLook !== 'pale' || !['Seed', 'Seedling'].includes(pot.stage)) return null;
    if (page.held === 'can') return goal('water', 'Pour until the soil turns dark', 'closet', 'pot');
    return goal('water', 'Fetch the watering can for the seed', page.canAt, 'can');
  };
  const stash = () => {
    if (page.held === 'stash') return goal('stash', 'Take the jar to the table', 'table');
    return view.trays.some((t) => t.kind === 'stash' && t.where === 'closet' && t.grams > 0)
      ? carry() : null;
  };
  const chores = () => {
    // Opening the closet for the stash in the dark hours would break the night.
    const chore = soil() || seed() || clear() || water() || (shut && view.lamp.on === false && page.held !== 'stash' ? null : stash());
    return chore && shut && chore.spot === 'closet' ? carry() : chore;
  };
  const texted = orders.find((o) => o.status === 'Texted');
  const answer = () => (texted ? goal('answer', `Answer ${nameOf(ui, texted.customer)}'s text`, 'table', 'phone') : null);
  // At a phone's pace the first customer comes soon after their text, so saying yes doesn't wait for chores.
  if (day1) {
    const first = (ui.rules.gameRules === 'Phone' ? answer() : null) || chores();
    if (first) return first;
  }

  // The phone, then the scale: an order has a time on it.
  if (texted) return answer();
  if (view.val?.asking) return goal('answer', "Answer Val's text", 'table', 'phone');
  if (view.phone.unread > 0) return goal('read', 'Read your texts', 'table', 'phone');
  // Wet branches don't dry in the basket.
  if (view.drying?.line.branches.some((b) => b.place === 'basket')) return goal('hang', 'Hang your branches on the drying line', 'bed', 'line');
  const ways = waysToFill(view, ui.rules.packages, accepted);
  const toBag = accepted.find((o) => ways.get(o.id)?.tray);
  if (toBag && ways.get(toBag.id).tray.where === 'closet') return carry();
  if (toBag) return goal('bag', `Bag ${sizeOf(ui, toBag.package)} for ${nameOf(ui, toBag.customer)} by ${core.clockText(toBag.visitMinute)}`, 'table', 'scale');

  // A plant that hangs lives for hours yet, so it comes after whatever has a time on it.
  const rescue = rescueGoal(view, page, goal) || nightGoal(view, page, goal) || loupeGoal(view, page, goal);
  if (rescue) return rescue.spot === 'closet' && shut ? carry() : rescue;

  // The bud after the phone and the scale, which have a time on them.
  const lesson = lessonGoal(view);
  if (lesson) return lesson;

  if (!day1) {
    const later = chores();
    if (later) return later;
  }
  // Everything that can be bagged is. Whoever comes first is said, and what there is for them.
  const next = accepted.find((o) => ways.has(o.id)) || accepted[0];
  if (next) {
    const who = nameOf(ui, next.customer);
    const when = core.clockText(next.visitMinute);
    const way = ways.get(next.id);
    return goal('wait', !way ? `Not enough bud for ${who} at ${when}`
      : way.bigger ? `Hand ${who} ${sizeOf(ui, way.bigger.size)} at ${when}` : `${who} comes at ${when}`);
  }
  // Bud on the line or in a jar is something to look in on.
  const waiting = view.drying && (view.drying.line.branches.some((b) => b.place !== 'tray') || view.drying.jars.some((j) => j.grams > 0));
  if (view.mattress.lit) return goal('bed', waiting ? "Nobody's due. Look around, or go to bed" : 'Nothing left today. Go to bed', 'bed', 'mattress');
  // Before the very first text, say where the money will come from.
  const forSale = view.bags.length > 0 || view.trays.some((t) => t.grams > 0);
  if (forSale && !view.phone.threads.length && !view.clock.night) return goal('listen', 'Customers text. Listen for the phone');
  // Said instead of the rent line, except when the rent is close and the jar is short of it.
  const rentPressing = view.rent.daysUntil <= 1 && view.jar.cents < view.rent.cents;
  if (view.packets?.atDoor && view.dial !== undefined && !door.open) return goal('packet', "Something's on your door handle", 'door', 'packet');
  if (!pot.planted && seedsLeft(view) === 0 && envelopeSeeds(view) === 0 && !rentPressing) return goal('noseeds', 'No seeds left to plant');

  const weekday = core.dayText(view.rent.dueWeekday * 1440).split(' ')[0];
  const days = view.rent.daysUntil;
  if (rentProgress(ui).made) return goal('rent', 'Rent is covered. The rest is yours');
  return goal('rent', days <= 0 ? 'Rent is due today' : days === 1 ? 'Rent is due tomorrow' : `Make rent by ${weekday}`);
}

// Whether the line going from one step to another means the player finished the
// first. A knock, a text or a hanging plant is something that came up, not something
// done, and a line that only waits (the rent, a caller's time) is never "done".
// `turnedAway` says that the caller at the door went without buying anything.
const CAME_UP = ['val', 'knock', 'haggle', 'answer', 'read', 'wilt', 'late', 'clear', 'short', 'males', 'shut', 'packet', 'loupe'];
const ONLY_WAITS = ['wait', 'listen', 'noseeds', 'rent'];
// What a lesson can push aside. The first day's chores go before lessons, so then they are done.
const LATER = ['soil', 'seed', 'clear', 'stash', 'closet', 'bed'];
// `learned` holds the names of the lessons that are done. A lesson's line that goes any other way
// (sold out, or the morning) was not followed, so it gets no tick.
export function stepDone(from, to, turnedAway = false, learned = [], day = 1) {
  if (LESSON_KEYS.includes(from)) return from !== to && learned.some((name) => LESSONS[name].key === from);
  if (!from || !to || from === to || turnedAway) return false;
  if (CAME_UP.includes(to) || ONLY_WAITS.includes(from)) return false;
  if (LESSON_KEYS.includes(to) && (from === 'bed' || (day > 1 && LATER.includes(from)))) return false;
  // A caller at the open door without a knock on the strip turned up on their own.
  if ((to === 'rush' || to === 'fetch') && !['knock', 'rush', 'fetch', 'stash'].includes(from)) return false;
  return true;
}

// The jar against the rent, for the bar: { text, part } with part from 0 to 1.
// `cents` is the sum to write, which runs behind the jar while cash is counted in.
export function rentProgress(ui, cents = ui.view.jar.cents) {
  const { view, core } = ui;
  const short = (sum) => core.moneyText(sum).replace(/\.00$/, '');
  const part = view.rent.cents > 0 ? Math.min(1, view.jar.cents / view.rent.cents) : 1;
  const made = view.rent.cents <= 0 || cents >= view.rent.cents;
  return { text: made ? `${short(cents)} · rent covered` : `${short(cents)} of ${short(view.rent.cents)} rent`, part, made };
}

export function createGoalStrip(el, { onTap, onStep = () => {}, onBook = () => {} }) {
  el.innerHTML = `<button type="button" class="goal-line"><svg class="goal-tick" viewBox="0 0 12 12" aria-hidden="true"><path d="M2 6.5 l3 3 l5 -6" fill="none" stroke="currentColor" stroke-width="2.2" stroke-linecap="round" stroke-linejoin="round"/></svg><span class="goal-text"></span><svg class="goal-go" viewBox="0 0 10 10" aria-hidden="true"><path d="M3 1 l4 4 l-4 4" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linecap="round" stroke-linejoin="round"/></svg></button>
    <div class="goal-rent"><div class="goal-bar"><i></i></div><span class="goal-sum"><span class="goal-plus" aria-hidden="true"></span><span class="goal-money"></span></span><button type="button" class="goal-book" hidden></button></div>`;
  const line = el.querySelector('.goal-line');
  const text = el.querySelector('.goal-text');
  const fill = el.querySelector('.goal-bar i');
  const money = el.querySelector('.goal-money');
  const plus = el.querySelector('.goal-plus');
  const book = el.querySelector('.goal-book');
  book.addEventListener('click', () => onBook());
  let lastKey = '';      // the step the strip last showed, kept while a screen covers it
  let lastDay = 0;
  let lastCaller = 0;    // the order of whoever stood at the open door, 0 for nobody
  let lastCents = 0;     // and what was in the jar then
  let current = null;
  let latest = null;     // the last ui, for the frames of a count
  let shown = null;      // the sum written on the strip, in cents
  let count = null;      // cash being counted in: { from, to, startAt, ms, frame }
  line.addEventListener('click', () => { if (current && current.spot) onTap(current); });
  // Captions sit just under the strip, however many lines it takes and whatever the text size.
  const measure = () => { if (!el.hidden) document.documentElement.style.setProperty('--goal-h', `${el.offsetHeight}px`); };
  if (window.ResizeObserver) new ResizeObserver(measure).observe(el);

  // Plays a one-shot style on the strip again from its start. A strip that hides drops them all:
  // a browser plays the animation of a class once more whenever its element comes back into view.
  const ONE_SHOTS = ['next', 'ticked', 'gain', 'paid'];
  const again = (name) => {
    el.classList.remove(name);
    void el.offsetWidth;
    el.classList.add(name);
  };
  const write = (cents) => {
    shown = cents;
    const rent = rentProgress(latest, cents);
    el.classList.toggle('made', rent.made);
    if (money.textContent !== rent.text) money.textContent = rent.text;
  };
  const settle = () => {
    if (!count) return;
    cancelAnimationFrame(count.frame);
    const to = count.to;
    count = null;
    if (to !== null && latest) write(to);
  };
  const frame = (now) => {
    if (!count) return;
    const part = (now - count.startAt) / count.ms;
    write(countAt(count.from, count.to, part));
    if (part >= 1) { count = null; again('paid'); return; }
    count.frame = requestAnimationFrame(frame);
  };

  return {
    // `goal` is null when there is nothing to show: no run, or a screen is up.
    update(ui, goal, here) {
      current = goal;
      latest = ui;
      el.hidden = !goal;
      if (!goal) { settle(); el.classList.remove(...ONE_SHOTS); return; }
      if (text.textContent !== goal.text) text.textContent = goal.text;
      // A lesson counts from when its line could be read. The answer isn't needed: the next one has it.
      if (goal.lesson && !goal.lesson.shown) ui.core.send(`saw line ${goal.lesson.name}`);
      // The arrow means "tap to turn there"; it goes once you are facing the place.
      line.classList.toggle('elsewhere', Boolean(goal.spot) && goal.spot !== here);
      line.disabled = !goal.spot || goal.spot === here;
      const day = ui.view.clock.day;
      const caller = ui.view.door.caller?.order || 0;
      const turnedAway = lastCaller !== 0 && caller !== lastCaller && ui.view.jar.cents <= lastCents;
      lastCaller = caller;
      lastCents = ui.view.jar.cents;
      if (lastKey && lastKey !== goal.key && lastDay === day) {
        again('next'); // the little pop
        if (stepDone(lastKey, goal.key, turnedAway, ui.view.lessons.done, day)) {
          again('ticked');
          onStep(lastKey, goal.key);
        }
      }
      lastKey = goal.key;
      lastDay = day;
      const cents = ui.view.jar.cents;
      const rent = rentProgress(ui);
      // The bar waits for cash that is still in the air.
      const inAir = count && count.to === null && cents > count.from ? count.startAt - performance.now() : 0;
      fill.style.transitionDelay = inAir > 0 ? `${Math.round(inAir)}ms` : '';
      fill.style.width = `${Math.round(rent.part * 100)}%`;
      if (count && count.to === null && cents > count.from) {
        // The cash that was announced is in the jar now: count up to it.
        count.to = cents;
        plus.textContent = `+${ui.core.moneyText(cents - count.from).replace(/\.00$/, '')}`;
        again('gain');
        if (count.ms > 0) count.frame = requestAnimationFrame(frame);
        else settle();
      } else if (count && count.to !== null && count.to !== cents) {
        settle(); // the jar moved again: say the truth at once
        write(cents);
      } else if (!count) {
        write(cents);
      } else if (count.to === null) {
        count = null;
        write(cents);
      }
      // The sticker book, once there is something in it or the first day is over.
      book.hidden = !bookOpen(ui.view);
      if (!book.hidden) {
        const count = bookCount(ui);
        const label = `★ ${count.have}/${count.of}`;
        if (book.textContent !== label) book.textContent = label;
        book.setAttribute('aria-label', `Sticker book, ${count.have} of ${count.of}`);
      }
      // A screen reader hears the real sum, never a number on its way up.
      line.setAttribute('aria-label', `Next: ${goal.text}. ${capital(rent.text)}.`);
    },
    // Cash is about to land in the jar: the next update counts the sum up from what
    // is written now. `ms` of 0 writes it at once and only shows what came in.
    pay({ delay = 0, ms = 0 } = {}) {
      settle();
      if (el.hidden || shown === null) return;
      count = { from: shown, to: null, startAt: performance.now() + delay, ms, frame: 0 };
    },
    // Where the cash lands, for whatever flies there.
    get moneyEl() { return money; },
    // Between runs and overnight nothing carries over: the next line is a first line.
    forget() {
      lastKey = '';
      lastCaller = 0;
      if (count) cancelAnimationFrame(count.frame);
      count = null;
      shown = null;
    },
  };
}
