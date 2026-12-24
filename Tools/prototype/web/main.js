// The page: it starts the core, ticks it, sends what the player does, and hands
// every answer to the room and to whichever screen is open.
//
// The page never works out a game number. It keeps only what a pair of hands
// would know: what you hold, where you stand, and which screen is up.

import { loadCore } from './core.js';
import { createRoom } from './room.js';
import { createCloset } from './closet.js';
import { createTable } from './table.js';
import { createDoor } from './door.js';
import { createBed } from './bed.js';
import { createBook } from './book.js';
import { createPhone } from './phone.js';
import { createStation } from './station.js';
import { createTrim } from './trim.js';
import * as cards from './cards.js';
import * as art from './art.js';
import { createBud } from './bud.js';
import { createReceipt, lastOfferButtons, loadBudPictures, priceChips } from './receipt.js';
import { createCaptions } from './captions.js';
import { createGoalStrip, nextGoal } from './goals.js';
import { createJuice, CASH, CASH_LANDS_MS } from './juice.js';
import { eveningOf, GROWN_INTO, isMorning, overnight } from './morning.js';
import { dropIn, noteWrote, textDue } from './away.js';
import { createSettings, store } from './settings.js';
import { createSliders } from './sliders.js';
import { createSound, vibrate } from './sound.js';
import { forgiveScrolls, setHtml } from './dom.js';
import { capital, escapeHtml, reasonText } from './words.js';
import { createCover } from './cover.js';
import { clearDrafts } from './drafts.js';
import { BRANCH_WORDS, createDrying, CUT_WORDS } from './drying.js';

const $ = (id) => document.getElementById(id);
const TICK_MS = 100;
const LAST_RUN = 'fa.lastRun';   // what Continue says before the save is opened
const EVENING = 'fa.evening';    // the plant at bedtime, for the morning to compare
const LAMP_SEND_MS = 40;

const settings = createSettings();
const sound = createSound(settings);
const captions = createCaptions($('captions'), settings);

let core = null;
let view = { phase: 'title' };
let rules = null;

// What the hands and eyes know. Not saved: a reload simply empties your hands.
const page = {
  held: '',            // '', soil, seeds, can, stash or bag:<number>
  canAt: 'table',      // the can stays where you put it down
  pouring: false,
  nudge: '',           // which thing is asking for attention just now
  wanted: '',          // the thing the goal strip points at, in the place you face
  buzzing: false,
  knockShake: false,
  cashAnim: 0,
  sprout: false,
  stageGlow: false,    // the plant is having its moment for a new stage
  stageNews: false,    // a new stage you haven't seen yet: its moment waits at the closet
  grew: null,          // the plant is growing from last night's height to this morning's: { from, grewCm, glints }
  grewNews: null,      // the same, until you look at the closet
  evening: store.read(EVENING), // how the plant stood at bedtime: what morning.js made of it
  leaving: '',         // who is walking away from the door
  wasAway: false,      // a text is waiting because you were away a real day
  visitDays: 0,        // the days you've dropped in
  get heldBag() { return page.held.startsWith('bag:') ? Number(page.held.slice(4)) : 0; },
  get toggles() { return settings.holdMode() === 'Toggle'; },
};

let screens = {};
let receipt = null;  // what the door says about the sale just made
let open = '';         // the screen that is up
let under = [];        // and the ones it was opened from (pause, then settings)

const ui = () => ({ view, rules, core, page, timeText: view.clock ? core.clockText(view.clock.minute) : '' });

// ---- Talking to the core ----

function send(command) {
  const reply = core.send(command);
  take(reply);
  return reply;
}

function take(reply) {
  const before = view;
  view = reply.view || view;
  const ours = !core.takenOver; // a tab the run has left keeps nothing of it
  if (before.phase === 'awake' && view.phase === 'summary') { // a night passed, in bed or on your feet
    page.evening = eveningOf(before, view);
    if (ours) store.write(EVENING, page.evening);
  }
  for (const cue of reply.cues || []) hear(cue);
  if (ours && reply.changed && reply.changed.includes('saves') && view.jar) {
    store.write(LAST_RUN, { day: view.clock.day, cents: view.jar.cents, morning: isMorning(ui()) });
  }
  if (!reply.changed || reply.changed.length || (reply.cues || []).length) draw();
}

function refuse(why) {
  sound.play('Refuse');
  const text = reasonText(why);
  if (text) toast(text);
}

let toastTimer = 0;
function toast(text) {
  $('toast').textContent = text;
  $('toast').hidden = false;
  clearTimeout(toastTimer);
  toastTimer = setTimeout(() => { $('toast').hidden = true; }, Math.max(2200, text.length * 70)); // long enough to read
}

// Sets something on the page for a moment, such as a rattle, then takes it off.
const moments = {};
function forAMoment(key, value, ms, after = '') {
  page[key] = value;
  clearTimeout(moments[key]);
  moments[key] = setTimeout(() => { page[key] = after; draw(); }, ms);
}

// ---- What just happened ----

const NUDGES = { OpenCloset: 'closet', FillPot: 'closet', PlantSeed: 'closet', FirstWatering: 'can', SkipQuiet: 'bed', GoToBed: 'bed' };
let calling = '';      // the place a nudge points at, for a little while
let speech = [];       // lines said in one reply belong to one breath

function hear(cue) {
  switch (cue.cue) {
    case 'PhoneBuzz':
      sound.play('PhoneBuzz');
      vibrate(settings, 'PhoneBuzz');
      forAMoment('buzzing', true, 900, false);
      captions.sound(rules.captions.PhoneBuzz);
      break;
    case 'Knock':
      sound.play('Knock', cue.knock);
      vibrate(settings, cue.knock);
      forAMoment('knockShake', (page.knockShake || 0) + 1, 700, 0);
      captions.sound(rules.captions[cue.knock]);
      break;
    case 'Say': {
      const contact = rules.contacts.find((c) => c.row === cue.line.speaker);
      if (!speech.length) queueMicrotask(speak);
      speech.push({ who: cue.where === 'door' && contact ? contact.displayName : '', text: core.text(cue.line) });
      break;
    }
    case 'Chain': sound.play('Chain'); break;
    case 'Priced': receipt.priced(cue, core, rules); break;
    case 'CallerLeft':
      forAMoment('leaving', cue.customer, 650);
      break;
    case 'Cash':
      sound.play('Cash');
      forAMoment('cashAnim', Date.now(), 1100, 0);
      payday();
      break;
    case 'JarCount':
      captions.say([{ who: '', text: `You count it: ${core.moneyText(cue.cents)}.` }]);
      sound.play('Cash');
      break;
    case 'Sprout':
      sound.play('Sprout');
      forAMoment('sprout', true, 900, false);
      vibrate(settings, 'Small');
      page.stageNews = false; // coming up is the seedling's moment
      captions.sound(rules.captions.Sprout);
      break;
    case 'PotDrips':
      sound.play('PotDrips');
      captions.sound(rules.captions.PotDrips);
      break;
    case 'ScaleBeep':
      sound.play('ScaleBeep');
      captions.sound(rules.captions.ScaleBeep);
      break;
    case 'BagSealed':
      sound.play('Seal');
      vibrate(settings, 'Seal');
      if (open === 'station') screens.station.bagSealed(cue.number);
      break;
    case 'NameSuggested': screens.naming.suggested(cue.text); break;
    case 'Nudge': nudge(cue.step); break;
    case 'Branch': // Plumber's, on the door handle
      sound.play('Paper');
      captions.say([{ who: '', text: BRANCH_WORDS }]);
      callTo('bed');
      break;
    case 'Stage':
      // Only growing gets a moment. Ripe, overripe and dead are the grower's to read.
      if (GROWN_INTO.includes(cue.stage) && !page.sprout) page.stageNews = true;
      break;
    default: break; // Saved: the view already shows it
  }
}

// ---- Little rewards (docs/mobile-game.md, step 2). None of them waits for a touch. ----

const GROW_MS = 1900;  // the growing and its number, as style.css plays them
const juice = createJuice();
const isCalm = () => settings.get('CameraMovement') === 'Reduced';
let paydayTimer = 0;

// Cash came through the gap: it flies on to the strip, and the sum counts up as it lands.
function payday() {
  clearTimeout(paydayTimer);
  if ($('goalstrip').hidden) return;
  const jar = room.spot === 'door' ? room.svgOf('door').querySelector('[data-part="jar"]') : null;
  const flew = !isCalm() && juice.flyCash(jar, goalStrip.moneyEl);
  goalStrip.pay(flew ? { delay: CASH_LANDS_MS, ms: CASH.countMs } : { ms: isCalm() ? 0 : CASH.countMs });
  if (flew) paydayTimer = setTimeout(() => { sound.play('Tally'); vibrate(settings, 'Payday'); }, CASH_LANDS_MS);
  else vibrate(settings, 'Payday');
}

// The plant's moment for a new stage is kept for when you are looking at it.
function stageMoment() {
  if (!page.stageNews || page.stageGlow || page.sprout || page.grew) return;
  if (open || view.phase !== 'awake' || room.spot !== 'closet' || !view.closet.opened) return;
  if (!view.pot.planted || !GROWN_INTO.includes(view.pot.stage)) { page.stageNews = false; return; }
  page.stageNews = false;
  sound.play('Grow');
  vibrate(settings, 'Small');
  forAMoment('stageGlow', true, 1500, false);
}

// So is what it grew overnight, for a player who gets straight up. Whoever comes back later
// has seen it on the morning card.
function grownMoment() {
  if (!page.grewNews || open || view.phase !== 'awake' || room.spot !== 'closet' || !view.closet.opened) return;
  const night = page.grewNews;
  page.grewNews = null;
  if (!view.pot.planted) return;
  // A new stage glints in the same moment, whether it came in the night or was still to be seen.
  const glints = Boolean(night.stage) || page.stageNews;
  page.stageNews = false;
  sound.play('Grow');
  vibrate(settings, 'Small');
  forAMoment('grew', { ...night, glints }, GROW_MS, null);
}

function speak() {
  const lines = speech;
  speech = [];
  captions.say(lines);
}

function nudge(step) {
  const place = NUDGES[step] === 'can' ? page.canAt : NUDGES[step];
  if (place === 'bed') {
    sound.play('Yawn');
    captions.sound(rules.captions.Yawn);
  } else {
    sound.play(step === 'OpenCloset' ? 'Creak' : step === 'FirstWatering' ? 'PotDrips' : 'Paper');
  }
  forAMoment('nudge', step, 2600);
  callTo(place);
}

// Buds come off wet: where they go, once, after a cut.
let wetUnsaid = false;
function sayWet() {
  if (wetUnsaid) captions.say([{ who: '', text: CUT_WORDS }]);
  wetUnsaid = false;
}

function callTo(place) {
  calling = place;
  setTimeout(() => { if (calling === place) { calling = ''; draw(); } }, 6000);
}

// ---- What the hands do ----

let lampSent = 0;
let lampWanted = null; // where the hand has the lamp, while it moves

const game = {
  settings,
  send,
  refuse,
  sound: (name) => sound.play(name),
  buzz: () => vibrate(settings, 'Small'),

  openCloset() { sound.play('Creak'); send('closet'); },

  pickUp(what) {
    // One pair of hands: whatever you held goes back where it belongs.
    if (page.held === 'can') this.putDown(true);
    page.held = what;
    sound.play('PickUp', what);
    vibrate(settings, 'Small');
    if (what === 'stash') send('stash');
    draw();
  },
  putDown(quiet = false) {
    if (page.held === 'can') page.canAt = room.spot === 'closet' ? 'closet' : 'table';
    page.held = '';
    if (!quiet) sound.play('PutDown');
    draw();
  },

  fillPot() { if (this.done(send('soil'), 'Soil')) page.held = ''; draw(); },
  plantSeed() {
    if (this.done(send('seed'), 'Pat')) {
      page.held = '';
      screens.trim.forget();
    }
    draw();
  },
  clearPot() { this.done(send('clear'), 'Soil'); },
  done(reply, noise) {
    if (reply.ok) { sound.play(noise); vibrate(settings, 'Small'); } else refuse(reply.why);
    return reply.ok;
  },

  pourStart() { page.pouring = true; sound.pouring(true); draw(); },
  pour(ms) {
    // Never claim more than the core allows, even if the page stuttered.
    const reply = send(`pour ${Math.round(Math.min(ms, rules.tuning.PourSliceMaxMs))}`);
    if (!reply.ok) refuse(reply.why);
    return reply.ok;
  },
  pourEnd() { page.pouring = false; sound.pouring(false); send('pour end'); draw(); },

  lamp(cm, now = false) {
    lampWanted = Math.max(rules.tuning.LampMinCm, Math.min(rules.tuning.LampMaxCm, cm));
    const time = performance.now();
    if (!now && time - lampSent < LAMP_SEND_MS) return;
    if (Math.round(lampWanted / rules.tuning.LampStepCm) !== Math.round(view.lamp.heightCm / rules.tuning.LampStepCm)) sound.play('ChainTick');
    lampSent = time;
    send(`lamp ${lampWanted.toFixed(1)}`);
  },
  lampEnd() {
    if (lampWanted === null) return; // only touched, not moved
    send(`lamp ${lampWanted.toFixed(1)}`);
    lampWanted = null;
    send('lamp end');
  },

  cut() { const reply = send('cut'); if (!reply.ok) refuse(reply.why); },
  harvested() {
    screens.trim.forget();
    // The name goes on every bag, so a later harvest takes it without asking: say so.
    const named = view.trays.find((t) => t.kind === 'harvest' && t.product);
    if (named) toast(`These bags get the same name: ${named.product}`);
    sound.play('Buds'); callTo(view.drying ? 'bed' : 'table'); draw();
    // The reveal: the harvest just cut, looked at closely.
    const fresh = view.trays.filter((t) => t.kind === 'harvest').pop();
    wetUnsaid = Boolean(view.drying); // said when its card is put down, so it covers none of it
    if (fresh && fresh.story) this.openBud(fresh.key);
    else sayWet();
  },
  // what is a tray's key, or the Priced cue of a sale at the door.
  openBud(what) { screens.bud.show(what); this.open('bud'); },
  // The phone, on its price page, wherever you were.
  openPrice() { this.close(); room.goTo('table', true); screens.phone.toPrice(); this.open('phone'); },

  openDoor() { sound.play('DoorOpen'); send('door open'); },
  closeDoor() { sound.play('DoorClose'); send('door close'); },
  handOver() {
    const number = page.heldBag;
    const reply = send(`offer ${number}`);
    if (!reply.ok) { refuse(reply.why); return; }
    sound.play('PickUp', 'bag');
    if (!view.bags.some((b) => b.number === number)) page.held = '';
    draw();
  },
  haggle(answer) { const reply = send(answer); if (!reply.ok) refuse(reply.why); settleHands(); draw(); },
  countJar() { send('count'); },

  sleep() { fade(() => { send('sleep'); }); },
  wake() {
    fade(() => {
      const night = overnight(page.evening, view);
      page.held = '';
      captions.clear();
      page.grewNews = night && (night.grewCm || night.stage) ? night : null;
      send('wake');
      // A text that couldn't be handed over while the day was closed comes with the morning.
      if (textDue(store, rules.tuning.AwayTextHours)) post();
      room.goTo('closet', true);
    });
  },
  // Off the morning card, into a day that is already waiting.
  getUp() { fade(() => { show(''); room.goTo('closet', true); }); },

  // Screens.
  open(name) {
    if (!open) captions.quiet();
    if (open) under.push(open);
    show(name);
  },
  back() { const last = under.pop(); show(last || ''); },
  close() { under = []; if (open === 'phone' || open === 'note') sound.play('PutDown'); show(''); },
  quit() { captions.clear(); under = []; view = { ...view, phase: 'title' }; show('title'); },

  // numbers is what the run changes, such as { Rent: 200 }. Left out, it plays by the game's own.
  // Its pace is the setting's, as it stands now, and stays the run's from then on.
  newRun(numbers) { clearDrafts(); start(() => core.newGame({ seed: (Date.now() ^ (Math.random() * 0x7fffffff)) >>> 0, tester: 'P1', numbers, phone: settings.get('PhonePace') })); },
  resume() { start(() => core.resume(), null, true); },
  paste(text) { start(() => { const reply = core.importSave(text); if (reply.ok) clearDrafts(); return reply; }); },
  lastRun: () => store.read(LAST_RUN),
  // Takes everything the page keeps off this device, and starts as on the first visit.
  forget() {
    core.forget();
    store.clear();
    page.evening = null;
    settings.forget();
    this.quit();
    toast('Everything is deleted');
  },
};

// Back to a run: counts today, and once a real day a regular's text is waiting (away.js).
function welcome(comingBack) {
  if (core.takenOver) return; // the run is in a newer tab: the waiting text is that one's
  page.visitDays = dropIn(store);
  page.wasAway = false;
  const due = textDue(store, rules.tuning.AwayTextHours); // asked every time: the first asking starts the wait
  if (due && !comingBack) noteWrote(store); // a new or pasted run was never away: no text a glance later
  if (comingBack && due) post();
  else draw();
}

// Hands the text over, once the game is running and its day has begun. Until then it waits.
function post() {
  if (core.takenOver || view.phase !== 'awake' || view.clock.minute % 1440 < rules.wakeUpHour * 60) return;
  const texts = () => view.phone.threads.reduce((sum, thread) => sum + thread.entries.length, 0);
  const before = texts();
  send('back');
  page.wasAway = texts() > before;
  if (page.wasAway) noteWrote(store);
  if (open && screens[open].pauses) captions.clear(); // the card says it: no caption over its title
  draw();
}

function start(begin, then, comingBack = false) {
  fade(() => {
    captions.clear();
    under = [];
    page.held = '';
    page.canAt = 'table';
    calling = '';
    screens.trim.letGo();
    drying.forget();
    wetUnsaid = false;
    const reply = begin();
    if (!reply.ok) {
      refuse(reply.why); // a save that can't be read: stay on the title
      return;
    }
    $('toast').hidden = true; // what the title said about a save that couldn't be read isn't about this run
    rules = core.rules; // a run can have numbers of its own
    take(reply);
    page.grewNews = null;
    welcome(comingBack);
    // A run that was left at bedtime opens on the morning after: the night passed while you were away.
    const morning = view.phase === 'awake' && isMorning(ui());
    if (morning) page.stageNews = false; // the card shows it
    show(morning ? 'morning' : '');
    // A can that has watered already lives by the pot.
    if (view.pot && view.pot.planted && view.clock.day > 1) page.canAt = 'closet';
    // Somebody at the open door, or buds on the scale, is where you were: a run opens there, not at the closet.
    const at = view.door && view.door.open && view.door.caller ? 'door' : view.scale && view.scale.reading > 0 ? 'table' : 'closet';
    room.goTo(at, true);
    draw();
    if (then) then();
  });
}

// The drying line and the cure jars: in the room, and their own two screens.
const drying = createDrying(game, {
  screens: () => screens,
  free: () => !open && view.phase === 'awake',
  failed: () => toast("Couldn't load that. Try again"),
});

// ---- Screens ----

function show(name) {
  if (open === name) return;
  room.stopRunning();
  const before = screens[open];
  if (before) {
    before.el.remove();
    if (before.closed) before.closed();
    if (before === screens.bud) sayWet();
  }
  open = name;
  const next = screens[name];
  $('overlay').hidden = !next || next.region !== 'room';
  $('full').hidden = !next || next.region !== 'full';
  $('app').classList.toggle('covered', !$('full').hidden && !next.el.classList.contains('clear'));
  $('app').dataset.screen = name;
  // What a screen covers can't be reached by a keyboard either: Tab stays on the screen.
  for (const id of ['spots', 'pause-button', 'handbar']) $(id).inert = Boolean(next);
  $('spotstrip').inert = Boolean(next) && next.region === 'full';
  if (next && next.pauses) captions.clear();
  if (next) {
    (next.region === 'room' ? $('overlay') : $('full')).appendChild(next.el);
    if (name === 'phone') { sound.play('PickUp'); send('phone'); }
    if (name === 'note') sound.play('Paper');
    next.opened(ui());
    // The highlighted button, where a card has one: Enter on the end of the day wakes up, it doesn't quit.
    const focus = next.el.querySelector('.btn.primary:not(:disabled)') || next.el.querySelector('.btn');
    if (focus && lastInput === 'keyboard') focus.focus();
  }
  draw();
}

// The screens the game opens by itself, whatever you were doing.
function follow() {
  const wanted = view.phase === 'summary' ? 'summary' : view.phase === 'evicted' ? 'eviction' : view.phase === 'title' ? 'title'
    : view.naming && view.naming.open ? 'naming' : view.trim && view.trim.open ? 'trim' : '';
  const forced = ['summary', 'eviction', 'naming', 'trim'];
  if (wanted === 'title') { if (!open) show('title'); return; }
  if (wanted && open !== wanted && !(screens[open] && screens[open].pauses && !forced.includes(open))) {
    under = open && !forced.includes(open) && wanted === 'naming' ? [open] : [];
    captions.quiet(); // nor may a thought lie over what it asks
    show(wanted);
  } else if (!wanted && forced.includes(open)) {
    game.back(); // back to the scale after naming, or to the room
  }
}

let fading = false;
function fade(middle) {
  if (fading) return;
  fading = true;
  const calm = settings.get('CameraMovement') === 'Reduced';
  const ms = calm ? 0 : 320;
  $('fade').classList.add('dark');
  setTimeout(() => {
    try {
      middle();
    } finally {
      $('fade').classList.remove('dark');
      fading = false;
    }
  }, ms);
}

// ---- Drawing ----

let room = null;
let cover = null;
let drawing = false;
const goalStrip = createGoalStrip($('goalstrip'), {
  onTap: (goal) => { sound.play('Tap'); room.goTo(goal.spot); },
  // A finished step: a tick and a buzz. The cash of a sale is its own sound.
  onStep: (done) => { if (done !== 'hand') sound.play('StepDone'); vibrate(settings, 'Small'); },
  onBook: () => { sound.play('Tap'); game.open('book'); },
});

function draw() {
  if (drawing || !room) return; // a screen that sends while drawing is drawn once, at the end
  drawing = true;
  try {
    follow();
    if (view.pot) {
      settleHands();
      const now = ui();
      // The strip is for the room itself: a screen that is up has the whole thumb.
      const strip = settings.get('GoalStrip') && view.phase === 'awake';
      const goal = strip && !open ? nextGoal(now) : null;
      if (!strip) goalStrip.forget();
      grownMoment();
      stageMoment();
      page.wanted = goal && goal.spot === room.spot ? goal.thing : '';
      goalStrip.update(now, goal, room.spot);
      $('app').classList.toggle('goals', Boolean(goal));
      room.update(now);
      drawHand(now);
      const calls = [];
      if (view.phone.lit) calls.push('table');
      if (view.door.knocking || view.door.caller) calls.push('door');
      if (calling) calls.push(calling);
      room.setCalling(calls, goal ? goal.spot : '');
      if (screens[open]) screens[open].update(now);
      receipt.update({ covered: Boolean(open), spot: room.spot, phase: view.phase, above: $('handbar') });
    } else if (screens[open]) {
      goalStrip.forget();
      goalStrip.update(ui(), null, '');
      $('app').classList.remove('goals');
      screens[open].update(ui());
    }
    sound.scene({ view, spot: room.spot, open, still: paused() });
  } finally {
    drawing = false;
  }
}

// Things leave your hands when the core says they are gone.
function settleHands() {
  if (page.heldBag && !view.bags.some((b) => b.number === page.heldBag)) page.held = '';
  if (page.held === 'stash' && room.spot === 'table') { page.held = ''; sound.play('PutDown'); }
}

const ITEMS = {
  soil: ['Soil bag', () => art.soilBag(), 0.62],
  seeds: ['Seed packet', () => art.seedPacket(1), 1],
  can: ['Watering can', () => art.can(), 0.86],
  stash: ['Stash jar', () => art.jar(8), 0.82],
};

function drawHand(now) {
  const bar = $('handbar');
  const caller = view.door.caller;
  const size = (row) => rules.packages.find((p) => p.row === row);
  let html = '';
  const haggling = room.spot === 'door' && caller?.status === 'Haggling';
  if (haggling) {
    const who = rules.contacts.find((c) => c.row === caller.customer);
    html = `<div class="haggle"><p>${escapeHtml(who.displayName)} offers <strong>${core.moneyText(caller.offerCents)}</strong> for ${escapeHtml(size(caller.package).displayName)}.</p>
      ${priceChips(caller.story, core)}<div class="pair">${caller.final ? lastOfferButtons(caller, core) : `<button class="btn" data-act="hold">Hold your price<small>${core.moneyText(caller.askCents)} · may walk away</small></button>
      <button class="btn" data-act="middle">Meet in the middle<small>${core.moneyText(caller.middleCents)} · a sure sale</small></button>`}</div></div>`;
  } else if (page.held) {
    let name = '';
    let more = '';
    let drawing_ = '';
    if (page.heldBag) {
      const bag = view.bags.find((b) => b.number === page.heldBag);
      name = bag.product;
      more = capital(size(bag.size).displayName) + (bag.grade ? ` · ${bag.grade}` : '');
      drawing_ = `<g transform="translate(0 20) scale(0.7)">${art.bag(bag.product, size(bag.size).displayName, 1, bag.grade)}</g>`;
    } else {
      const [words, picture, scale] = ITEMS[page.held];
      name = words;
      more = page.held === 'stash' ? 'Take it to the table' : page.held === 'can' && room.spot !== 'closet' ? 'For the pot in the closet' : '';
      drawing_ = `<g transform="translate(0 18) scale(${scale})">${picture()}</g>`;
    }
    html = `<div class="held"><svg viewBox="-24 -24 48 48" aria-hidden="true">${drawing_}</svg><span><strong>${escapeHtml(name)}</strong>${more ? `<em class="${page.heldBag ? '' : 'hint'}">${escapeHtml(more)}</em>` : ''}</span>
      ${page.held === 'stash' ? '<button class="btn small" data-act="table">To the table</button>' : `<button class="btn small" data-act="down"${page.pouring ? ' style="visibility:hidden" disabled' : ''}>Put down</button>`}</div>`; // hidden, not gone, while pouring: the bar keeps its height under the finger
  } else if (room.spot === 'door' && caller) {
    const who = rules.contacts.find((c) => c.row === caller.customer);
    html = `<div class="held"><span><strong>${escapeHtml(who.displayName)} wants ${escapeHtml(size(caller.package).displayName)}</strong><em class="hint">${view.bags.length ? 'Your bags are on the table' : 'Nothing is bagged yet'}</em></span><button class="btn small" data-act="table">${view.bags.length ? 'Get a bag' : 'To the table'}</button></div>`;
  }
  setHtml(bar, html);
  bar.hidden = !html;
  // A price to settle lies over the room, as a card: nothing behind it needs touching.
  bar.classList.toggle('over', haggling);
}

$('handbar').addEventListener('click', (event) => {
  const button = event.target.closest('[data-act]');
  if (!button) return;
  const { act } = button.dataset;
  if (act === 'down') game.putDown();
  if (act === 'table') room.goTo('table');
  if (act === 'hold' || act === 'middle') game.haggle(act);
});

// ---- Time ----

let lastTick = performance.now();
let lookSince = 0;
let lookSent = -1e9;

const paused = () => document.hidden || fading || Boolean(cover?.shown) || view.phase !== 'awake' || Boolean(screens[open] && screens[open].pauses);

function beat() {
  const now = performance.now();
  const ms = now - lastTick;
  lastTick = now;
  if (!core || paused()) { lookSince = 0; return; }
  take(core.tick(ms));
  // A full second with the plant in front of you counts as a look.
  const looking = room.spot === 'closet' && !open && view.closet.opened && view.pot.planted;
  if (!looking) lookSince = 0;
  else if (!lookSince) lookSince = now;
  else if (now - lookSince > 1000 && now - lookSent > rules.tuning.LookAgainSeconds * 1000) {
    lookSent = now;
    send('look');
  }
}

// Leaving the page pauses the game, and coming back lands on the pause card.
document.addEventListener('visibilitychange', () => {
  if (document.hidden) {
    if (room) room.stopRunning();
    sound.stop();
    leftAt = Date.now();
    if (view.phase === 'awake' && !(screens[open] && screens[open].pauses) && open !== 'trim' && open !== 'naming') game.open('pause');
  } else {
    lastTick = performance.now();
    comeBack();
  }
});

// A phone often keeps the page when you put it away. Coming back to the end of a day some
// time later is a new morning too, just as if the game had been closed. After a real day
// there is a text waiting, whatever time it was in the game.
let leftAt = 0;
function comeBack() {
  if (!view.phase || view.phase === 'title') return;
  const slept = open === 'summary' && view.phase === 'summary' && Date.now() - leftAt >= rules.tuning.AwayMinutes * 60000;
  if (slept) {
    page.held = '';
    page.grewNews = null;
    send('wake');
    room.goTo('closet', true);
  }
  welcome(true);
  if (slept) show('morning');
}

let lastInput = 'touch';
sound.wakeOn(document);
document.addEventListener('pointerdown', () => { lastInput = 'touch'; }, true);
document.addEventListener('keydown', (event) => {
  lastInput = 'keyboard';
  if (cover?.shown) return;
  // A key held down on a button is one press: the browser would click again for every repeat,
  // right through the card that the first press opened.
  if (event.repeat && (event.key === 'Enter' || event.key === ' ') && event.target.closest && event.target.closest('button')) event.preventDefault();
  if (event.key !== 'Escape') return;
  if (['pause', 'settings', 'playtest', 'sliders', 'book'].includes(open)) game.back();
  else if (screens[open] && screens[open].region === 'room') game.close();
  else if (screens[open] && screens[open].escapes) game.back();
  else if (!open) game.open('pause');
}, true);
document.addEventListener('contextmenu', (event) => { if (!event.target.closest('input, pre')) event.preventDefault(); });
$('pause-button').addEventListener('click', () => { if (view.phase === 'awake') { sound.play('Tap'); game.open('pause'); } });
settings.onChange(() => { sound.volumes(); draw(); });
forgiveScrolls();

// ---- Start ----

// When a new version is published, the host reloads the page for whoever has it
// open. It carries this over, so the game comes back where it was, paused.
// Everywhere else, window.claude isn't there and nothing happens.
function keepAcrossUpdates() {
  const hot = window.claude && window.claude.hot;
  if (!hot) return;
  // On the title the device has the run already. Where this browser keeps nothing, the page's copy goes along.
  const onDevice = () => view.phase === 'title' && (core.storageLasts || !core.hasSave());
  if (hot.snapshot) hot.snapshot(() => ({ save: !view.phase || core.takenOver || onDevice() ? '' : core.exportSave(), owner: core.owner }));
  const carryOn = (kept) => {
    // A tab that was opened in the meantime has the newer run: leave that one alone.
    if (kept && kept.save && (kept.owner === undefined || kept.owner === core.owner)) start(() => core.importSave(kept.save), () => { if (view.phase === 'awake' && open !== 'morning') game.open('pause'); }, true);
  };
  if (hot.ready) hot.ready(carryOn);
  else carryOn(hot.data);
}

async function boot() {
  settings.apply();
  try {
    core = await loadCore();
  } catch (error) {
    $('boot').innerHTML = '<p><strong>The game could not start.</strong></p><p class="dim">This browser may be too old for it. Try the newest Chrome, Firefox or Safari.</p>';
    throw error;
  }
  rules = core.rules;
  room = createRoom({
    host: $('spots'),
    strip: $('spotstrip'),
    scenes: [createDoor(game), drying.table(createTable(game)), drying.closet(createCloset(game)), drying.bed(createBed(game))],
    settings,
    onSpot: () => { if (open && screens[open].region === 'room') game.close(); draw(); },
    onUse: (what) => { if (what === 'refused') sound.play('Refuse'); },
  });
  screens = {
    title: cards.createTitle(game), note: cards.createNote(game), naming: cards.createNaming(game), summary: cards.createSummary(game), morning: cards.createMorning(game),
    eviction: cards.createEviction(game), pause: cards.createPause(game), settings: cards.createSettingsScreen(game), playtest: cards.createPlaytest(game), book: createBook(game),
    sliders: createSliders(game), phone: createPhone(game), station: createStation(game), trim: createTrim(game), bud: createBud(game),
  };
  receipt = createReceipt(game, $('room'));
  room.goTo('closet', true);
  $('boot').remove();
  show('title');
  // The bud's close-up drawing is fetched at the first touch and not before. Nobody sees a bud
  // before a run is under way, and everything the page asks for by itself counts toward the
  // game's start, which has to fit a slow phone (Tools/prototype/build/budget.mjs). A screen
  // reader can press a button with a click alone, so a click counts as a touch too.
  const touches = ['pointerdown', 'keydown', 'click'];
  const fetchBud = () => {
    for (const kind of touches) removeEventListener(kind, fetchBud, true);
    loadBudPictures();
  };
  for (const kind of touches) addEventListener(kind, fetchBud, true);
  cover = createCover({
    el: $('cover'),
    game: $('app'),
    takenOver: () => view.phase !== 'title' && core.takenOver,
    deleted: () => !core.hasSave(),
    // Whatever a finger was holding down is let go of.
    onCover: () => { room.stopRunning(); window.dispatchEvent(new Event('blur')); },
    onHere: () => {
      const toTitle = () => { game.quit(); cover.check(); };
      if (!core.hasSave()) { toTitle(); return; }
      // A save that can't be read leaves nothing to play here either.
      start(() => { const reply = core.resume(); if (!reply.ok) setTimeout(toTitle, 0); return reply; }, () => cover.check());
    },
  });
  setInterval(beat, TICK_MS);
  keepAcrossUpdates();
  // For tests and for looking under the hood from the browser's console.
  window.fa = { core, game, page, room, screens, get view() { return view; }, get open() { return open; }, take };
}

boot();
