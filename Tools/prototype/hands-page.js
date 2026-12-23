// The try-out page for the hand games of slices 6 and 7: two seed packets, the
// timer dial, the room's switch, the dark room and picking male flowers.
//
// It stands in for the game core. Each module in web/hands/ is used the way
// main.js uses trim.js: it gets `game` to send commands and `ui` to read, and
// never changes a number itself. Nothing here is wired into the game or its save.

import { createSound, vibrate } from './web/sound.js';
import { createPackets, VARIANTS as PACKETS } from './web/hands/packets.js';
import { createDial, VARIANTS as DIAL } from './web/hands/dial.js';
import { createLightSwitch, VARIANTS as SWITCH } from './web/hands/lightswitch.js';
import { createDarkRoom, VARIANTS as DARK } from './web/hands/darkroom.js';
import { createFlowers, VARIANTS as FLOWERS } from './web/hands/flowers.js';

const STAGES = [
  { id: 'packets', name: 'Seeds', create: createPackets, variants: PACKETS },
  { id: 'dial', name: 'Timer', create: createDial, variants: DIAL },
  { id: 'switch', name: 'Switch', create: createLightSwitch, variants: SWITCH },
  { id: 'dark', name: 'Dark', create: createDarkRoom, variants: DARK },
  { id: 'flowers', name: 'Flowers', create: createFlowers, variants: FLOWERS },
];

// Stand-ins. In the game these come from the data tables through ui.rules.
const TUNING = {
  NightHoursNeeded: 12,  // unbroken dark hours a flowering plant needs
  WindowLightFrom: 6,    // the window lights the room from this hour
  WindowLightTo: 20,     // until this one
  MaleFlowers: 5,        // flowers a second broken night puts on the plant
};

// Names, prices and words copied from Data/Growing/DT_Seeds.csv. The days and the
// size word are stand-ins until the packets are settled.
const SEEDS = [
  { row: 'ShortNotice', name: 'Northern Lights Auto', price: 12, left: 3, byLight: false, days: 4, size: 'Small', female: 99, scent: 'Pine and earth', blurb: 'The old pine-scented classic, crossed so it flowers by age. Small and forgiving, no timer needed.' },
  { row: 'RentParty', name: 'Maui Wowie', price: 20, left: 3, byLight: true, days: 5, size: 'Tall', female: 99, scent: 'Pineapple', blurb: 'A tall Hawaiian from the 1970s that smells of pineapple. Pays the rent if nobody smells it first.' },
];

const fresh = () => ({
  clock: { hour: 1 },     // an hour after that lamp goes off
  room: { light: true },
  closet: { open: false },
  // A plant that flowers by light, in the dark hours of its night.
  plant: { byLight: true, dark: true, broken: false, males: TUNING.MaleFlowers, picked: 0 },
  pot: { soilWater: 0.3 },
  timer: { on: 6, off: 0 },   // 18 hours of light: too long to flower
  seeds: SEEDS,
  chosen: null,
});

const settings = { get: (key) => (key === 'Vibration' ? true : 80) };
const sound = createSound(settings);
sound.wakeOn(document);

let view = fresh();
let stage = STAGES[0];
let variant = '';
let screen = null;
const chosenWay = {};

// Shaped like the game's: your sleep hours sit in rules, as DT_GameRules has them.
const ui = () => ({ rules: { tuning: TUNING, nightStartHour: 22, wakeUpHour: 7 }, view });
const $ = (id) => document.getElementById(id);

function heard(command) {
  $('heard').textContent = command ? `Game hears: ${command}` : 'Nothing sent yet';
}

// What the core would do with a command. Enough to make the screens answer.
function apply(command) {
  const [verb, a, b] = command.split(' ');
  if (verb === 'seed') view.chosen = a;
  else if (verb === 'timer') view.timer = { on: Number(a), off: Number(b) };
  else if (verb === 'light') view.room.light = a === 'on';
  else if (verb === 'closet') view.closet.open = a === 'open';
  else if (verb === 'flower' && a === 'pick') view.plant.picked += 1;
  // The core's rule, stood in: any look into a lit room breaks the plant's night.
  const lit = view.room.light || (view.clock.hour >= TUNING.WindowLightFrom && view.clock.hour < TUNING.WindowLightTo);
  if (view.plant.byLight && view.plant.dark && view.closet.open && lit) view.plant.broken = true;
}

const game = {
  settings,
  send(command) {
    apply(command);
    heard(command);
    queueMicrotask(() => screen && screen.update(ui()));
    return { ok: true };
  },
  refuse(why) { sound.play('Refuse'); heard(`refused: ${why}`); },
  sound: (name) => sound.play(name),
  buzz: () => vibrate(settings, 'Small'),
  close: () => queueMicrotask(leave),
};

// The game would put you back in the room. Say so, and keep what you did.
function leave() {
  if (screen) screen.closed();
  screen = null;
  const card = document.createElement('div');
  card.className = 'try-left';
  card.innerHTML = '<p>You\'re back in the room.</p><button type="button" class="btn">Open it again</button>';
  card.querySelector('button').addEventListener('click', () => show(true));
  $('full').replaceChildren(card);
}

function show(keep = false) {
  if (screen) screen.closed();
  if (!keep) view = fresh();
  variant = chosenWay[stage.id] || (stage.variants.find((v) => v.pick) || stage.variants[0]).id;
  screen = stage.create(game, { variant });
  $('full').replaceChildren(screen.el);
  screen.opened(ui());
  heard('');
  for (const button of $('tabs').children) button.setAttribute('aria-pressed', String(button.dataset.id === stage.id));
  $('ways').replaceChildren(...stage.variants.map((way) => {
    const button = document.createElement('button');
    button.type = 'button';
    button.setAttribute('aria-pressed', String(way.id === variant));
    button.textContent = way.label;
    if (way.pick) button.appendChild(Object.assign(document.createElement('small'), { textContent: "Claude's pick" }));
    button.addEventListener('click', () => { chosenWay[stage.id] = way.id; show(); });
    return button;
  }));
}

$('tabs').replaceChildren(...STAGES.map((item) => {
  const button = document.createElement('button');
  button.type = 'button';
  button.dataset.id = item.id;
  button.textContent = item.name;
  button.addEventListener('click', () => { stage = item; show(); });
  return button;
}));
$('again').addEventListener('click', () => show());
show();

// For the test.
window.tryout = { get view() { return view; }, get screen() { return screen; }, get stage() { return stage.id; }, get left() { return !screen; } };
