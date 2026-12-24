// Val, who buys the extra (core/Val.cpp, web/parts/tin.js): her Saturday text, her knock, the tin
// and the sale, by the game's commands, with what the page would say about them.
//
// Usage: node val.test.mjs <built web folder> [engine]

import { readFileSync } from 'node:fs';
import { resolve } from 'node:path';
import { pathToFileURL } from 'node:url';

const folder = resolve(process.argv[2] || 'Saved/Prototype/web');
const load = (name) => import(pathToFileURL(`${folder}/${name}`));
const { loadCore } = await load('core.js');
const { nextGoal } = await load('goals.js');
const { reasonText } = await load('words.js');
const { jarName, leftLine, tinCard, valReply } = await load('parts/tin.js');
const core = await loadCore({ engine: process.argv[3] });

const check = (true_, what) => { if (!true_) throw new Error(what); };

let view = {};
let cues = [];
const take = (reply) => { view = reply.view || view; cues.push(...(reply.cues || [])); return reply; };
function send(command) {
  const reply = take(core.send(command));
  check(reply.ok, `"${command}" was refused: ${reply.why}`);
}
function refused(command, why) {
  const reply = take(core.send(command));
  check(!reply.ok && reply.why === why, `"${command}" should be refused ${why}, not ${reply.ok ? 'done' : reply.why}`);
  check(reasonText(why), `the page has no words for ${why}`);
}
function newRun(seed) { cues = []; take(core.newGame({ seed, tester: 'P1', numbers: {}, phone: true })); }
function sleepTo(day) {
  while (view.clock.day < day) {
    send('sleep');
    if (view.phase === 'summary') send('wake');
  }
}
const until = (done, what) => {
  for (let i = 0; i < 20000 && !done(); i += 1) take(core.tick(1000));
  check(done(), `waited and never saw ${what}`);
};
const hour = () => Math.floor((view.clock.minute % 1440) / 60);
const thread = () => view.phone.threads.find((t) => t.contact === 'Val');
const stash = () => view.trays.find((t) => t.kind === 'stash');
const ui = () => ({ view, rules: core.rules, core, page: { held: '', heldBag: 0, canAt: 'closet' } });
let failed = 0;
function test(name, run) {
  try {
    run();
    console.log(`  ok    ${name}`);
  } catch (problem) {
    failed += 1;
    console.log(`  FAIL  ${name}: ${problem.message}`);
  }
}

// To the Saturday, to her text.
function textFrom(seed) {
  newRun(seed);
  sleepTo(6);
  check(!view.val.asking && !thread(), 'she texted before her day');
  until(() => view.val.asking, 'her text');
}
function atTheDoor(seed) {
  textFrom(seed);
  send('val yes');
  until(() => view.val.here, 'her on the stairs');
  send('door open');
}

test('she texts on the first Saturday, between ten and noon, with the two answers under it', () => {
  textFrom(11);
  check(view.clock.day === 6 && hour() >= 10 && hour() <= 12, `her text came on day ${view.clock.day} at ${hour()}`);
  const said = core.text(thread().entries.at(-1).line);
  check(said.includes(core.moneyText(400)), `her text doesn't name the price: ${said}`);
  check(valReply(view, core).includes('data-answer="yes"'), 'no button to say yes');
  check(nextGoal(ui()).text.length > 0, 'no goal');
  refused('val put Tray1 1', 'DoorShut');
});

test('not this week: no knock, and she asks again a week on', () => {
  textFrom(12);
  send('val no');
  check(!view.val.asking && !view.val.coming && valReply(view, core) === '', 'still asking');
  refused('val yes', 'ValNotAsking');
});

test('yes: she knocks that evening, the pour can be tipped back, and closing the tin pays', () => {
  textFrom(13);
  send('val yes');
  check(view.val.coming && valReply(view, core).includes('knocks around'), 'no time for the knock');
  cues = [];
  until(() => view.val.here, 'her on the stairs');
  check(hour() >= 19 && hour() <= 21, `she knocked at ${hour()}`);
  check(cues.some((c) => c.cue === 'Knock' && c.knock === 'Knock_Val'), 'no knock of her own');
  check(view.door.knocking && view.door.knock === 'Knock_Val', 'the door does not show a knock');
  check(nextGoal(ui()).key === 'knock', `the goal is ${nextGoal(ui()).key}`);
  cues = [];
  send('door open');
  check(cues.some((c) => c.cue === 'Say' && c.line.speaker === 'Val'), 'no hello through the gap');
  check(nextGoal(ui()).key === 'val', 'the goal does not point at the tin');

  const jar = view.val.jars.find((j) => j.kind === 'stash');
  check(jar && jar.has === stash().grams && jar.put === 0, `the stash jar isn't offered as it is: ${JSON.stringify(view.val.jars)}`);
  check(tinCard(view.val.jars).includes(`data-jar="${jar.key}"`) && jarName(jar) === 'Stash jar', 'the card has no slider for it');
  const cash = view.jar.cents;
  send(`val put ${jar.key} 6`);
  check(view.val.grams === 6 && view.val.cents > 0 && view.val.cents <= 2400, `6 g in the tin reads ${view.val.grams} g, ${view.val.cents}`);
  check(leftLine(view.val, (row) => row).startsWith("You'd have"), 'no line about what is left');
  check(view.jar.cents === cash && stash().grams === jar.has, 'something was sold before the tin closed');
  send('val tip');
  check(view.val.grams === 0 && view.val.cents === 0, 'tipping back left something in');

  send(`val put ${jar.key} 6`);
  const worth = view.val.cents;
  cues = [];
  send('val close');
  check(view.jar.cents === cash + worth, `cash went from ${cash} to ${view.jar.cents}, not by ${worth}`);
  check(Math.abs(stash().grams - (jar.has - 6)) < 0.051, `the jar has ${stash().grams} g, not ${jar.has - 6}`);
  check(cues.some((c) => c.cue === 'ValPaid' && c.cents === worth), 'the page is not told she paid');
  check(!view.val.here && !view.val.asking, 'she is still there');
  refused('val close', 'NobodyThere');
});

test('more than the jar holds is all of the jar, and an empty tin sends her off for nothing', () => {
  atTheDoor(14);
  const jar = view.val.jars.find((j) => j.kind === 'stash');
  send(`val put ${jar.key} 999`);
  check(view.val.grams === jar.has, `999 g put ${view.val.grams} of ${jar.has}`);
  send(`val put ${jar.key} 0`);
  const cash = view.jar.cents;
  send('val close');
  check(view.jar.cents === cash && !view.val.here, 'an empty tin paid, or she stayed');
  refused('val put nothing 1', 'NobodyThere');
});

test('a run saved while she is coming opens with her still coming, at the same minute', () => {
  textFrom(15);
  send('val yes');
  const at = view.val.visitMinute;
  take(core.resume()); // which writes the run first
  check(view.val.coming && view.val.visitMinute === at, `after loading she is ${JSON.stringify(view.val)}`);
});

test('while she is on her way or at the door, nobody is sent to bed', () => {
  for (let seed = 20; seed < 26; seed += 1) {
    textFrom(seed);
    send('val yes');
    check(view.mattress.coming?.customer === 'Val' || view.orders.some((o) => o.status === 'Accepted'), 'the bed does not know she is coming');
    until(() => { check(view.val.here || !view.mattress.lit, `the bed lit at ${hour()} with her on the way (seed ${seed})`); return view.val.here; }, 'her on the stairs');
  }
});

test('closing the door leaves the bud in the jar', () => {
  atTheDoor(16);
  const jar = view.val.jars.find((j) => j.kind === 'stash');
  send(`val put ${jar.key} 5`);
  send('door close');
  check(stash().grams === jar.has, 'grams left the jar without the tin closing');
});

test('the frozen save with her on the way opens, and she still comes and buys', () => {
  const save = readFileSync(new URL('./old-saves/2026-12-24-val-coming.save', import.meta.url), 'utf8').trim();
  cues = [];
  const reply = take(core.importSave(save));
  check(reply.ok && view.val.coming && view.val.visitMinute === 18420, `after loading she is ${JSON.stringify(view.val)}`);
  until(() => view.val.here, 'her on the stairs');
  send('door open');
  const jar = view.val.jars.find((j) => j.kind === 'stash');
  const cash = view.jar.cents;
  send(`val put ${jar.key} 3`);
  send('val close');
  check(view.jar.cents > cash, 'she did not pay');
});

process.exit(failed ? 1 : 0);
