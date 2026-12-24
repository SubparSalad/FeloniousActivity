// A caller who offers less than you asked: every answer the card gives you, what it costs, and
// what happens when you give none (web/parts/haggle.js, Answer and Advance in core/Game.cpp).
//
// A robot plays careful weeks until somebody at the door haggles in each of the ways there are.
// That moment is saved, and opened again for each answer.
//
// Usage: node haggle.test.mjs [web folder]

import { strict as assert } from 'node:assert';
import { resolve } from 'node:path';
import { pathToFileURL } from 'node:url';
import { Robot, open } from './robot.mjs';

const folder = resolve(process.argv[2] || 'Tools/prototype/web');
const { default: haggle, haggleCard, weighedCard } = await import(pathToFileURL(`${folder}/parts/haggle.js`));
const { PLAYER_VERBS } = await import(pathToFileURL(`${folder}/friends/member.js`));
const call = await open(folder, 'sim.mjs');
let now = {}; // the whole view: a reply only brings the parts that changed
const ask = (line) => {
  const reply = JSON.parse(call(line));
  if (reply.view) now = { ...now, ...reply.view };
  return reply;
};
const rules = ask('rules');

const rowsOf = (reply) => reply.cues.filter((cue) => cue.cue === 'Say').map((cue) => cue.line.row);
const hasOwnLine = (rows) => rows.some((row) => /_Push_[A-Z]/.test(row));

// The first of each kind of haggle: the save as the offer was made, what the page was shown, and
// what they said. "asks" is a push with no reason of its own, "reason" one with, "thin" about the bag.
const found = {};
function kindOf(caller, rows) {
  if (caller.final) return 'final';
  if (caller.push !== 'push') return caller.push;
  return hasOwnLine(rows) ? 'reason' : 'asks';
}
async function lookFor(kinds, seeds, style) {
  for (let seed = 1; seed <= seeds && kinds.some((kind) => !found[kind]); seed += 1) {
    const played = await open(folder, 'sim.mjs');
    const robot = new Robot(played, { style: 'Careful', seed, days: 12, reopen: [] });
    robot.style = { ...robot.style, ...style };
    const plain = robot.send.bind(robot);
    robot.send = (line) => {
      const reply = plain(line);
      const caller = robot.view.door?.caller;
      if (line.startsWith('offer') && reply.ok && caller?.status === 'Haggling') {
        const kind = kindOf(caller, rowsOf(reply));
        found[kind] ||= { save: JSON.parse(played('save')).save, view: structuredClone(robot.view), rows: rowsOf(reply), seed };
      }
      return reply;
    };
    robot.play();
  }
  for (const kind of kinds) assert.ok(found[kind], `nobody haggled like this in ${seeds} runs: ${kind}`);
}
await lookFor(['asks', 'reason'], 30, {});
await lookFor(['thin'], 30, { offBy: -1 });
await lookFor(['final'], 30, { harvestEarly: true, price: 1100 });

// The two the price at the door adds: a bag the scale calls off, held out to somebody at the door,
// and a push that comes by text right after a yes. Each is saved just before the answer.
const textPush = (view) => view.phone.threads.flatMap((thread) => thread.entries.map((entry) => entry.order)).find((order) => order?.push);
async function lookForMore(kind, seeds, style) {
  for (let seed = 1; seed <= seeds && !found[kind]; seed += 1) {
    const played = await open(folder, 'sim.mjs');
    const robot = new Robot(played, { style: 'Careful', seed, days: 12, reopen: [] });
    robot.style = { ...robot.style, ...style };
    const plain = robot.send.bind(robot);
    const keep = (extra) => { found[kind] ||= { save: JSON.parse(played('save')).save, view: structuredClone(robot.view), rows: [], seed, ...extra }; };
    robot.send = (line) => {
      const [verb, number] = line.split(' ');
      const held = verb === 'offer' && robot.view.door?.caller?.weighed?.find((entry) => entry.bag === Number(number));
      if (held && (kind === 'thinBag' ? held.thin : kind === 'fatBag' && !held.thin)) keep({ held });
      const reply = plain(line);
      if (verb === 'accept' && reply.ok && kind === 'byText' && textPush(robot.view)) keep({ order: textPush(robot.view) });
      return reply;
    };
    robot.play();
  }
  assert.ok(found[kind], `never came to this in ${seeds} runs: ${kind}`);
}
await lookForMore('thinBag', 30, { offBy: -0.3 });
await lookForMore('fatBag', 30, { offBy: 0.5 });
await lookForMore('byText', 40, {});
const haggles = ['asks', 'reason', 'thin', 'final']; // the ones at the door with an offer on the table

// Opens a saved haggle, and answers it.
function answer(kind, line) {
  const opened = ask(`resume ${found[kind].save}`);
  assert.ok(opened.ok, `the saved haggle opens (${opened.why})`);
  const before = structuredClone(now);
  const reply = ask(line);
  return { reply, view: structuredClone(now), before };
}
const card = (kind, changed = {}) => {
  const { view } = found[kind];
  const caller = { ...view.door.caller, ...changed };
  const words = {
    who: 'Somebody',
    size: rules.packages.find((size) => size.row === caller.package),
    bag: view.bags.find((bag) => bag.number === caller.bag),
    fair: rules.fairBagGrams,
  };
  const html = haggleCard(caller, words, { moneyText: (cents) => `$${(cents / 100).toFixed(2)}`, text: (line) => line.row });
  return { html, acts: [...html.matchAll(/data-act="(\w+)"/g)].map((match) => match[1]) };
};

const tests = {
  'A saved haggle opens as the same haggle'() {
    for (const kind of haggles) {
      ask(`resume ${found[kind].save}`);
      const what = ({ door, bags }) => ({ ...door.caller, bag: bags.find((bag) => bag.number === door.caller.bag).grams }); // bags are counted afresh
      assert.deepEqual(what(now), what(found[kind].view), kind);
    }
  },
  'Three buttons for a push, two for a thin bag, and two for a last offer'() {
    assert.deepEqual(card('asks').acts, ['hold', 'middle', 'theirs']);
    assert.deepEqual(card('reason').acts, ['hold', 'middle', 'theirs']);
    assert.deepEqual(card('thin').acts, ['hold', 'theirs']);
    assert.equal(card('final').acts.length, 2);
    assert.match(card('thin').html, /for what's in the bag: [\d.]+ g, [\d.]+ under/);
  },
  'A dollar apart there is no middle to meet in'() {
    const { askCents } = found.asks.view.door.caller;
    assert.deepEqual(card('asks', { offerCents: askCents - 100, middleCents: askCents }).acts, ['hold', 'theirs']);
  },
  'A friend in the room can press every button too'() {
    for (const verb of ['offer', 'reply']) assert.ok(PLAYER_VERBS.has(verb), verb);
    for (const kind of haggles) for (const act of card(kind).acts) assert.ok(PLAYER_VERBS.has(act), `${kind}: ${act}`);
  },
  'Every button takes the money it says, and the bag'() {
    for (const [kind, line, price] of [['asks', 'middle', 'middleCents'], ['asks', 'theirs', 'offerCents'],
      ['reason', 'middle', 'middleCents'], ['reason', 'theirs', 'offerCents'], ['thin', 'theirs', 'offerCents']]) {
      const { reply, view, before } = answer(kind, line);
      const { caller } = before.door;
      assert.ok(reply.ok, `${kind}, ${line}: ${reply.why}`);
      assert.equal(view.jar.cents - before.jar.cents, caller[price], `${kind}, ${line}: the money`);
      assert.ok(!view.bags.some((bag) => bag.number === caller.bag), `${kind}, ${line}: the bag is gone`);
      assert.ok(caller.offerCents < caller.askCents && caller.offerCents <= caller.middleCents && caller.middleCents <= caller.askCents, `${kind}: the prices in order`);
    }
  },
  'Holding your price is the full price and no bag, or a bag and no money'() {
    for (const kind of ['asks', 'reason', 'thin']) {
      const { reply, view, before } = answer(kind, 'hold');
      const { caller } = before.door;
      const how = reply.cues.find((cue) => cue.cue === 'CallerLeft').how;
      const kept = view.bags.some((bag) => bag.number === caller.bag);
      assert.deepEqual([view.jar.cents - before.jar.cents, kept], how === 'Sold' ? [caller.askCents, false] : [0, true], `${kind}: ${how}`);
    }
  },
  'An offer nobody answers ends as if you held, and never leaves a sold bag on the table'() {
    const ends = new Set();
    for (const kind of ['asks', 'reason', 'thin']) {
      const held = answer(kind, 'hold').reply.cues.find((cue) => cue.cue === 'CallerLeft').how;
      ask(`resume ${found[kind].save}`);
      const { caller } = now.door;
      const { cents } = now.jar;
      let left = null;
      for (let i = 0; i < 600 && !left; i += 1) {
        left = ask('tick 1000').cues.find((cue) => cue.cue === 'CallerLeft');
      }
      assert.equal(left?.how, held, `${kind}: how it ended`);
      ends.add(held);
      const kept = now.bags.some((bag) => bag.number === caller.bag);
      assert.deepEqual([now.jar.cents - cents, kept], held === 'Sold' ? [caller.askCents, false] : [0, true], `${kind}: the money and the bag`);
    }
    assert.ok(ends.has('Sold'), 'one of them ends in a sale, or this shows nothing');
  },
  'They give their own reason, and thank you when you let them have it'() {
    assert.ok(hasOwnLine(found.reason.rows), `what they said: ${found.reason.rows}`);
    assert.ok(found.thin.rows.some((row) => /_ThinBag_/.test(row)), `about a thin bag: ${found.thin.rows}`);
    assert.ok(rowsOf(answer('reason', 'theirs').reply).some((row) => /_GotDiscount_/.test(row)), 'a thank you');
  },
  'Paying for what a thin bag weighs is the last word about it. Paying in full for one is not'() {
    const complains = (kind, line) => {
      let rows = rowsOf(answer(kind, line).reply);
      for (let i = 0; i < 40; i += 1) rows = rows.concat(rowsOf(ask('tick 1000')));
      const texts = now.phone.threads.flatMap((thread) => thread.entries.map((entry) => entry.line?.row || ''));
      const had = found[kind].view.phone.threads.flatMap((thread) => thread.entries.map((entry) => entry.line?.row || ''));
      return rows.some((row) => /_LightBag_/.test(row)) || texts.filter((row) => /_LightBag_/.test(row)).length > had.filter((row) => /_LightBag_/.test(row)).length;
    };
    assert.ok(!complains('thin', 'theirs'), 'a second complaint after paying by weight');
    if (answer('thin', 'hold').reply.cues.find((cue) => cue.cue === 'CallerLeft').how === 'Sold') assert.ok(complains('thin', 'hold'), 'no complaint after paying in full');
  },
  'A second tap right after a card comes up answers nothing'() {
    const sent = [];
    const { view } = found.asks;
    const app = { view, rules, core: { moneyText: String, text: (line) => line.row }, room: { spot: 'door' }, page: { heldBag: 0 }, game: {} };
    const part = haggle(app);
    app.game = { haggle: (choice) => sent.push(choice) };
    assert.ok(part.hand(), 'the card is up');
    part.acts.theirs();
    assert.deepEqual(sent, [], 'the same tap, again');
    Atomics.wait(new Int32Array(new SharedArrayBuffer(4)), 0, 0, 450);
    part.hand(); // drawn again, the same card
    part.acts.theirs();
    assert.deepEqual(sent, ['theirs'], 'a tap meant for it');
  },
  'A bag the scale calls off has two prices on it, and each takes what it says'() {
    for (const kind of ['thinBag', 'fatBag']) {
      const { view, held } = found[kind];
      const { caller } = view.door;
      const words = { size: rules.packages.find((size) => size.row === caller.package), bag: view.bags.find((bag) => bag.number === held.bag), fair: rules.fairBagGrams };
      const html = weighedCard(caller, held, words, { moneyText: (cents) => `$${cents / 100}` });
      assert.deepEqual([...html.matchAll(/data-act="(\w+)"/g)].map((match) => match[1]), ['agreed', 'weighed'], kind);
      assert.match(html, kind === 'thinBag' ? /[\d.]+ under/ : /[\d.]+ over/, kind);
      assert.ok(held.thin ? held.cents < caller.bagPriceCents : held.cents > caller.bagPriceCents, `${kind}: ${held.cents} against ${caller.bagPriceCents}`);
      for (const [line, price] of [[`offer ${held.bag} weighed`, held.cents], [`offer ${held.bag}`, caller.bagPriceCents]]) {
        const { reply, view: after, before } = answer(kind, line);
        const paid = after.jar.cents - before.jar.cents;
        assert.ok(reply.ok, `${kind}, ${line}: ${reply.why}`);
        if (paid) assert.equal(paid, price, `${kind}, ${line}: the money`);
        else assert.ok(after.door.caller && after.bags.some((bag) => bag.number === held.bag), `${kind}, ${line}: no money, so they're still there and so is the bag`);
        // Turned down, the extra can't be asked for again.
        if (!paid && kind === 'fatBag' && line.endsWith('weighed') && after.door.caller.status === 'AtDoor') {
          assert.ok(!after.door.caller.weighed.some((entry) => !entry.thin), 'asked twice');
          assert.ok(rowsOf(reply).some((row) => /_NoExtra_/.test(row)), `they say no: ${rowsOf(reply)}`);
        }
      }
    }
  },
  'A push by text waits on the thread, and each answer sets the price'() {
    const { order } = found.byText;
    const { askCents, offerCents, middleCents } = order.push;
    assert.ok(offerCents < askCents && offerCents <= middleCents && middleCents <= askCents, 'the prices in order');
    const card = (view) => view.phone.threads.flatMap((thread) => thread.entries.map((entry) => entry.order)).find((other) => other?.id === order.id);
    for (const [how, price] of [['theirs', offerCents], ['middle', middleCents], ['hold', askCents]]) {
      const { reply, view } = answer('byText', `reply ${order.id} ${how}`);
      assert.ok(reply.ok, `${how}: ${reply.why}`);
      const after = card(view);
      assert.ok(!after.push, `${how}: still waiting`);
      if (after.status === 'WalkedAway') assert.equal(how, 'hold', 'only holding can lose the order');
      else assert.deepEqual([after.status, after.bagPriceCents], ['Accepted', price], how);
    }
    const again = ask(`reply ${order.id} theirs`);
    assert.deepEqual([again.ok, again.why], [false, 'NoSuchOrder'], 'one answer for a push');
  },
  'Letting them have it is no answer when nobody haggles'() {
    ask('new 7 P1');
    const reply = ask('theirs');
    assert.deepEqual([reply.ok, reply.why], [false, 'NotHaggling']);
  },
};

let failed = 0;
for (const [name, test] of Object.entries(tests)) {
  try {
    test();
    console.log(`  ✓ ${name}`);
  } catch (error) {
    failed += 1;
    console.log(`  ✗ ${name}\n      ${String(error.message).slice(0, 600)}`);
  }
}
process.exit(failed ? 1 : 0);
