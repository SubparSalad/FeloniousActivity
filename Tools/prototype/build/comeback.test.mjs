// The welcome back (web/parts/comeback.js): back in the same run after a while away, a card says the
// clock stopped and where things are.
//
// The real game core is played through a harvest and the card's lines are read at each step. Then
// the part itself is given a pretend page and clock, to see when the card comes up.
//
// Usage: node comeback.test.mjs <built web folder> [engine]

import { readFileSync } from 'node:fs';
import { resolve } from 'node:path';
import { pathToFileURL } from 'node:url';

const folder = resolve(process.argv[2] || 'Saved/Prototype/web');
const load = (name) => import(pathToFileURL(`${folder}/${name}`));
const { loadCore } = await load('core.js');
const { default: comeback, whereThings, WORDS } = await load('parts/comeback.js');
const core = await loadCore({ engine: process.argv[3] });

const check = (true_, what) => { if (!true_) throw new Error(what); };

// ---- The words are the written ones, less "since day N"

const written = new Map(readFileSync(new URL('../../../Data/Story/DT_Barks.csv', import.meta.url), 'utf8')
  .split('\n').filter((row) => row.startsWith('Narrator_Back_'))
  .map((row) => [row.slice('Narrator_'.length, row.indexOf('_01,')), row.match(/,Prompt,(?:"([^"]*)"|([^,]*)),/)]));

// ---- The game, by its commands

let view = {};
const take = (reply) => { view = reply.view || view; return reply; };
function send(command) {
  const reply = take(core.send(command));
  check(reply.ok, `"${command}" was refused: ${reply.why}`);
}
function night() {
  send('sleep');
  if (view.phase === 'summary') send('wake');
}
function grow() {
  for (const line of ['closet', 'soil', 'seed']) send(line);
  for (let days = 0; days < 30 && view.can.cut !== ''; days += 1) {
    for (let i = 0; i < 40 && view.pot.soilWater < 0.6; i += 1) { send('pour 250'); take(core.tick(250)); }
    send('pour end');
    send(`lamp ${(view.pot.heightCm + core.rules.lamp.bestGapCm).toFixed(1)}`);
    send('lamp end');
    night();
  }
  check(view.can.cut === '', 'the plant never got ripe');
}
function cut() {
  const cuts = core.rules.tuning.TrimCuts;
  send('cut');
  for (let ms = 0; ms <= cuts * core.rules.tuning.TrimMinMsPerCut; ms += 100) take(core.tick(100));
  send(`trim ${cuts} ${cuts}`);
}
const said = () => whereThings(view, core.rules).map((line) => line.text);
const expect = (lines, when) => check(JSON.stringify(said()) === JSON.stringify(lines), `${when}: ${JSON.stringify(said())}, not ${JSON.stringify(lines)}`);
const branches = () => view.drying.line.branches;

// ---- A pretend page and clock for the part

function page({ lastVisit = '', start = Date.UTC(2026, 11, 24, 12) } = {}) {
  let time = start;
  const listeners = {};
  const element = () => ({ firstChild: {}, addEventListener() {} });
  const doc = { hidden: false, head: { appendChild() {} }, createElement: element, addEventListener: (name, run) => { listeners[name] = run; } };
  const app = {
    core: { takenOver: false }, rules: core.rules, open: '', view,
    store: { read: () => (lastVisit ? { days: 2, last: lastVisit } : null) },
    opens: [],
    game: {
      open(name) { app.open = name; app.opens.push(name); },
      close() { app.open = ''; },
    },
  };
  const part = comeback(app, { doc, now: () => time });
  return {
    app,
    part,
    wait(ms) { time += ms; },
    // What main.js does: the run starts (or comes back), and then whatever it opens on is shown.
    async continue() { part.runStarted(); part.welcomed(); await null; },
    async away(ms) {
      doc.hidden = true; listeners.visibilitychange(); app.open = 'pause';
      time += ms;
      doc.hidden = false; part.welcomed(); await null;
    },
  };
}
const MINUTE = 60000;
const DAY = 86400000;

const steps = {
  'each line is its DT_Barks row without "since day N"'() {
    for (const [key, words] of Object.entries(WORDS)) {
      const row = written.get(key);
      check(row, `no row for ${key}`);
      const line = (row[1] ?? row[2]).replace(/ since day \{OnDay\}, \{Time\}/, '');
      check(line === words, `${key} says "${words}", the table "${line}"`);
    }
  },
  'a new run holds nothing'() {
    take(core.newGame({ seed: 7, tester: 'P1', numbers: {}, phone: true }));
    expect([], 'on day one');
  },
  'the pot, by the strain in it'() {
    grow();
    check(said()[0] === 'In the pot: Northern Lights Auto.', `the pot: ${said()[0]}`);
  },
  'hung, the line says whose buds, with the sign to carry'() {
    cut();
    send(`clip 1 line 80`);
    expect(["On the line: Plumber's branch."], "with only Plumber's branch up");
    branches().filter((b) => b.place === 'basket').forEach((b, i) => send(`clip ${b.id} line ${280 + i * 200}`));
    expect(["On the line: Plumber's branch and your first harvest."], 'with both up');
    check(whereThings(view, core.rules)[0].sign === 'Dry stems snap.', 'the line has its sign');
  },
  'by the lamp, on the tray and in a jar'() {
    send(`down ${branches()[1].id}`);
    send(`clip ${branches()[1].id} lamp 100`);
    check(said().includes('On the rail by the lamp: your first harvest.'), `by the lamp: ${said()}`);
    night();
    branches().filter((b) => b.place !== 'tray').forEach((b) => send(`down ${b.id}`));
    // By now the slow packet is on the door handle too.
    expect(["On the tray: Plumber's branch and your first harvest.", 'On your door handle: something from Plumber.'], 'all taken down');
    const empty = view.drying.jars.find((v) => !v.grams);
    send(`fill ${empty.id} ${empty.holds}`);
    check(said().some((line) => /^In a jar: (Plumber's branch|your first harvest), lid (on|off)\.$/.test(line)), `jarred: ${said()}`);
    check(whereThings(view, core.rules).find((line) => line.text.startsWith('In a jar')).sign === 'Soft buds want air.', 'the jar has its sign');
  },
  'a bag is named for the buds in it'() {
    const bagged = { bags: [{ from: 'Tray2' }, { from: 'Branch1' }, { from: 'Tray2' }, { from: 'Tray1' }] };
    check(whereThings(bagged, core.rules)[0].text === "Bagged: your first harvest, Plumber's branch and Plumber's jar.", whereThings(bagged, core.rules)[0].text);
    check(whereThings({ bags: [{ from: '', product: 'Closet Green' }] }, core.rules)[0].text === 'Bagged: Closet Green.', 'old rules name the product');
    check(whereThings({ bags: [{ from: 'Tray12' }] }, core.rules)[0].text === 'Bagged: your 11th harvest.', 'past tenth');
  },
  'the door handle, and the lamp only beside something else'() {
    const dark = { dial: { alwaysOn: false }, lamp: { on: false } };
    check(whereThings(dark, core.rules).length === 0, 'a dark lamp over an empty room is nothing to say');
    const lines = whereThings({ ...dark, packets: { atDoor: { seed: 'RentParty' } } }, core.rules).map((line) => line.text);
    check(lines.join('|') === 'On your door handle: something from Plumber.|The lamp is off on its timer.', lines.join('|'));
  },
  async 'a page opened afresh gets the card, and a glance away does not'() {
    const seen = page();
    await seen.continue();
    check(seen.app.open === 'comeback', 'Continue on a fresh page');
    seen.app.game.close();
    await seen.away(MINUTE);
    check(seen.app.open === 'pause', 'a minute away leaves the pause card');
    seen.app.game.close();
    await seen.away(core.rules.tuning.AwayMinutes * MINUTE);
    check(seen.app.open === 'comeback', 'long enough away takes the pause card down');
  },
  async 'out to the title and straight back shows nothing'() {
    const seen = page();
    await seen.continue();
    seen.app.game.close();
    seen.part.opened('title');
    seen.wait(MINUTE);
    await seen.continue();
    check(seen.app.open === '', 'a minute on the title');
    seen.part.opened('title');
    seen.wait(10 * MINUTE);
    await seen.continue();
    check(seen.app.open === 'comeback', 'ten minutes on the title');
  },
  async 'no card over the morning, at night or over an empty room'() {
    const morning = page();
    morning.app.open = 'morning';
    await morning.continue();
    check(morning.app.open === 'morning', 'the morning card is the welcome');
    const summary = page();
    summary.app.view = { ...view, phase: 'summary' };
    await summary.continue();
    check(!summary.app.opens.length, 'the end of the day waits for its own button');
    const empty = page();
    empty.app.view = { phase: 'awake' };
    await empty.continue();
    check(!empty.app.opens.length, 'nothing to say');
  },
  async 'the signs come after a real day'() {
    const drawn = async (seen, run) => {
      await run();
      const body = seen.app.screens.comeback.el.firstChild;
      seen.app.screens.comeback.opened({ view, rules: core.rules, core });
      return body.innerHTML;
    };
    const made = async (options, ms) => {
      const seen = page(options);
      const part = seen.part;
      seen.app.screens = part.screens;
      return drawn(seen, async () => { await seen.continue(); if (ms) { seen.app.game.close(); await seen.away(ms); } });
    };
    const sign = 'Soft buds want air.';
    check(!(await made({ lastVisit: '2026-12-23' })).includes(sign), 'yesterday may be an hour ago');
    check((await made({ lastVisit: '2026-12-22' })).includes(sign), 'not here since the day before');
    check(!(await made({}, 60 * MINUTE)).includes(sign), 'an hour away');
    check((await made({}, DAY)).includes(sign), 'a day away');
  },
};

process.env.TZ = 'UTC';
globalThis.document = { activeElement: null }; // all that dom.js setHtml asks of a page here
let failed = 0;
for (const [name, step] of Object.entries(steps)) {
  try {
    await step();
    console.log(`  ok  ${name}`);
  } catch (error) {
    failed += 1;
    console.log(`  FAILED  ${name}: ${error.message}`);
  }
}
process.exit(failed ? 1 : 0);
