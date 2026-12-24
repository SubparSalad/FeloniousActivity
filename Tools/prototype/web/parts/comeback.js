// The welcome back: back in the same run after a while away, a card says the clock stopped and
// where things are (docs/demo/first-ten-minutes.md, "A player who comes back"). The words are
// DT_Barks' Back_ rows without "since day N", which the game doesn't tell the page.
//
// Nothing new is kept on the device. How long you were gone is held only while the page is open,
// and a page opened afresh counts as away.

import { dayOf, VISITS } from '../away.js';
import { setHtml } from '../dom.js';
import { escapeHtml } from '../words.js';

const DAY_MS = 86400000;

export const WORDS = {
  Back_Clock: 'The clock stopped when you left.',
  Back_Pot: 'In the pot: {StrainName}.',
  Back_Line: 'On the line: {WhichBud}.',
  Back_Rail: 'On the rail by the lamp: {WhichBud}.',
  Back_Tray: 'On the tray: {WhichBud}.',
  Back_JarShut: 'In a jar: {WhichBud}, lid on.',
  Back_JarOpen: 'In a jar: {WhichBud}, lid off.',
  Back_Bagged: 'Bagged: {WhichBud}.',
  Back_Handle: 'On your door handle: something from Plumber.',
  Back_LampOff: 'The lamp is off on its timer.',
  Back_SignLine: 'Dry stems snap.',
  Back_SignJar: 'Soft buds want air.',
};

const ORDINALS = ['first', 'second', 'third', 'fourth', 'fifth', 'sixth', 'seventh', 'eighth', 'ninth', 'tenth'];
const ending = (n) => (n % 100 >= 11 && n % 100 <= 13 ? 'th' : ['th', 'st', 'nd', 'rd'][n % 10] || 'th');
const ordinal = (n) => ORDINALS[n - 1] || `${n}${ending(n)}`;

// Whose bud a tray holds, by the game's own tray names: Tray1 is Plumber's jar, Branch… is the
// branch Plumber left, and Tray2 on is your first harvest and the ones after it.
function budOf(key) {
  if (key.startsWith('Branch')) return "Plumber's branch";
  const harvest = Number(key.slice(4)) - 1;
  return harvest > 0 ? `your ${ordinal(harvest)} harvest` : "Plumber's jar";
}

const listed = (names) => {
  const all = [...new Set(names)];
  return all.length > 1 ? `${all.slice(0, -1).join(', ')} and ${all.at(-1)}` : all[0];
};

// One line for each place that holds something: what a look from the door would show, never what
// a hand would find. `sign` is what's said under it after a real day away.
export function whereThings(view, rules) {
  const lines = [];
  const say = (key, values = {}, sign = '') => lines.push({
    text: WORDS[key].replace(/\{(\w+)\}/g, (whole, name) => values[name]),
    sign: WORDS[sign] || '',
  });
  const { pot } = view;
  if (pot?.planted) {
    const kind = rules.seeds.find((seed) => seed.seed === pot.strain) || rules.seeds[0];
    say('Back_Pot', { StrainName: pot.cross || kind.displayName });
  }
  // A harvest's number, on the drying screen and on its jar, is its place among the trays that aren't Plumber's jar.
  const harvests = (view.trays || []).filter((tray) => tray.kind !== 'stash');
  const per = Math.max(1, rules.tuning.BranchesPerHarvest || 1);
  const branches = view.drying?.line.branches || [];
  const numberOf = (branch) => Math.ceil(branch.id / per);
  const jars = (view.drying?.jars || []).filter((jar) => jar.grams > 0 && harvests[jar.id - 1]);
  // On the tray: branches taken down, and buds that are neither hanging nor in a jar.
  const busy = new Set([...branches.map(numberOf), ...jars.map((jar) => jar.id)]);
  const onTray = harvests.filter((tray, at) => tray.where !== 'drying' && tray.grams > 0 && !busy.has(at + 1));
  const hanging = (place) => branches.filter((branch) => branch.place === place).map((branch) => harvests[numberOf(branch) - 1]).filter(Boolean);
  for (const [key, trays] of [['Back_Line', hanging('line')], ['Back_Rail', hanging('lamp')], ['Back_Tray', [...hanging('tray'), ...onTray]]]) {
    const sign = key === 'Back_Tray' ? '' : 'Back_SignLine';
    if (trays.length) say(key, { WhichBud: listed(trays.map((tray) => budOf(tray.key))) }, sign);
  }
  for (const jar of jars) say(jar.lidOff ? 'Back_JarOpen' : 'Back_JarShut', { WhichBud: budOf(harvests[jar.id - 1].key) }, 'Back_SignJar');
  if (view.bags?.length) say('Back_Bagged', { WhichBud: listed(view.bags.map((bag) => (bag.from ? budOf(bag.from) : bag.product))) });
  if (view.packets?.atDoor) say('Back_Handle');
  // Only under a line about the room's own things: an empty room has nothing to go back to.
  if (lines.length && view.dial && !view.dial.alwaysOn && view.lamp?.on === false) say('Back_LampOff');
  return lines;
}

export default function comeback(app, { doc = globalThis.document, now = () => Date.now() } = {}) {
  if (!doc) return {};
  const sheet = doc.createElement('link');
  sheet.rel = 'stylesheet';
  sheet.href = new URL('./comeback.css', import.meta.url).href;
  doc.head.appendChild(sheet);

  let ran = false;  // a run has been on since the page was opened
  let leftAt = 0;   // when you last left it: the page put away, or out to the title
  let lastDay = ''; // the last day you dropped in, read before this visit is counted
  let signs = false;

  const leave = () => { if (ran && !leftAt) leftAt = now(); };
  doc.addEventListener('visibilitychange', () => { if (doc.hidden) leave(); });

  function offer() {
    const { view, open } = app;
    // The morning's card, or a card that wants an answer, is welcome enough.
    if (app.core.takenOver || view.phase !== 'awake' || (open && open !== 'pause') || !whereThings(view, app.rules).length) return;
    if (open) app.game.close();
    app.game.open('comeback');
  }

  const root = doc.createElement('div');
  root.className = 'screen comeback';
  root.innerHTML = '<div class="screen-body"></div><div class="screen-foot"><button class="btn primary" data-act="back">Back to the room</button></div>';
  root.addEventListener('click', (event) => { if (event.target.closest?.('[data-act="back"]')) app.game.close(); });

  function draw({ view, core, rules }) {
    const things = whereThings(view, rules).map(({ text, sign }) => `<li>${escapeHtml(text)}${signs && sign ? `<span class="dim">${sign}</span>` : ''}</li>`);
    setHtml(root.firstChild, `<h1>${core.dayText(view.clock.minute)}<small>${core.clockText(view.clock.minute)}</small></h1>
      <p class="lead">${WORDS.Back_Clock}</p>${things.length ? `<ul class="card">${things.join('')}</ul>` : ''}`);
  }

  return {
    screens: { comeback: { el: root, region: 'full', pauses: true, escapes: true, putDown: true, opened: draw, update: draw } },
    runStarted() {
      lastDay = app.store.read(VISITS)?.last || '';
    },
    opened(name) {
      if (name === 'title') leave();
    },
    welcomed() {
      const gone = leftAt ? now() - leftAt : 0;
      const away = !ran || gone >= app.rules.tuning.AwayMinutes * 60000;
      // A real day: timed, or for a page opened afresh, last here before yesterday.
      signs = ran ? gone >= DAY_MS : Boolean(lastDay) && lastDay < dayOf(now() - DAY_MS);
      ran = true;
      leftAt = 0;
      // Once the page has put up whatever the run opens on: this is heard in the middle of that.
      if (away) queueMicrotask(offer);
    },
  };
}
