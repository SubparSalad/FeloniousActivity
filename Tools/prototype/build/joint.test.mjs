// Ball or hair: the tap on a flowering plant, the close look, "Pull him" and the strip's line.
// Run: node Tools/prototype/build/joint.test.mjs

import assert from 'node:assert/strict';
import { pretendPage } from './pretend-page.mjs';

const { default: joint } = await import('../web/parts/joint.js');
const { nextGoal } = await import('../web/goals.js');
const { reasonText } = await import('../web/words.js');

const view = (found, more = {}) => ({ harvests: 0, closet: { opened: true }, pot: { planted: true, stage: 'Flowering', joint: found }, ...more });
const hidden = { male: true, open: false, looked: false };

// The tap: only with view.pot.joint, an open door and empty hands, and it opens the screen.
const opened = [];
const pot = { id: 'pot' };
const closet = joint({ game: { open: (name) => opened.push(name) } }).scenes.closet({ things: () => [pot] });
const things = (v, page = {}) => closet.things({ view: v, page });
assert.deepEqual(things(view(undefined)), [pot], 'no joint, nothing changes');
assert.deepEqual(things(view(hidden, { closet: { opened: false } })), [pot]);
assert.equal(things(view(hidden), { held: 'can' }).length, 1, 'watering comes first');
const [under, tap] = things(view(hidden));
assert.equal(tap.verb, 'Look at the joints');
tap.onTap();
assert.deepEqual(opened, ['joint']);
assert.deepEqual(under, pot, 'the pot is left as it was');
assert.ok(!/male/i.test(tap.name + tap.verb), 'nothing tells before the drawing');
assert.ok(reasonText('IsMale') && reasonText('NotAMale'));
// It stays clear of the pot's own tap and the pouring one.
assert.ok(tap.box[1] + tap.box[3] <= 396);

// The strip says to look, never which, and stops once somebody has.
const strip = (found, more = {}) => nextGoal({
  view: { clock: { day: 3, minute: 600 }, closet: { opened: true }, lamp: { on: true }, dial: null, orders: [], door: {}, phone: { unread: 0 }, lessons: { up: [] }, mattress: {}, rent: { daysUntil: 3, cents: 100, dueWeekday: 0 }, jar: { cents: 0 }, trays: [], bags: [], scale: { baggies: 10, jars: 0 }, pot: { soil: true, planted: true, stage: 'Flowering', harvest: 'no', joint: found }, ...more },
  page: {}, core: { dayText: () => 'Monday 00:00', clockText: () => '', moneyText: () => '' }, rules: { packages: [] },
});
assert.equal(strip(hidden).text, 'Flowering. Look at the joints');
assert.deepEqual(strip(hidden), strip({ ...hidden, male: false }));
assert.notEqual(strip({ ...hidden, looked: true })?.key, 'joint');
assert.notEqual(strip(hidden, { closet: { opened: false }, lamp: { on: false }, dial: { alwaysOn: false } })?.key, 'joint', 'the night is left alone');

// The screen.
pretendPage();
const { default: screen, said } = await import('../web/joint.js');
const element = () => ({ listeners: {}, addEventListener(type, run) { this.listeners[type] = run; } });
const look = (found, reply = { ok: true }) => {
  const parts = {};
  const root = { classList: { add() {} }, querySelector: (name) => (parts[name] ||= element()) };
  const log = [];
  let now = view(found);
  let made = null;
  const app = {
    send: (line) => {
      log.push(line);
      if (line === 'pull' && reply.ok) { now = view(undefined); made.update({ view: now }); } // the page draws at once
      return reply;
    },
    sound: { play: (name) => log.push(name) }, refuse: (why) => log.push(why), draw() {}, game: { back: () => log.push('back') },
  };
  made = screen(app, root);
  made.opened({ view: now });
  return { log, made, root, pull: parts['[data-pull]'], leave: parts['[data-leave]'], drawing: parts['.joint-look'], line: parts['[data-said]'] };
};

const male = look(hidden);
assert.deepEqual(male.log, ['joint']);
assert.ok(male.drawing.innerHTML.length > 0);
assert.equal(male.pull.hidden, false);
assert.equal(male.leave.textContent, 'Leave him');
male.pull.listeners.click();
assert.deepEqual(male.log, ['joint', 'pull', 'Soil', 'back'], 'back once');

const female = look({ ...hidden, male: false });
assert.equal(female.pull.hidden, true);
assert.equal(female.leave.textContent, 'Close');
assert.notEqual(female.drawing.innerHTML, male.drawing.innerHTML);
assert.equal(female.line.textContent, said({ male: false }));
female.made.update({ view: view(undefined) });
assert.equal(female.log.at(-1), 'back', 'gone while it was up');

assert.deepEqual(look(hidden, { ok: false, why: 'NothingPlanted' }).log, ['joint', 'NothingPlanted']);

// Closed before the file arrived: nobody has looked.
const early = look(hidden);
early.log.length = 0;
early.root.isConnected = false;
early.made.opened({ view: view(hidden) });
assert.deepEqual(early.log, []);
console.log('joint: all good');
