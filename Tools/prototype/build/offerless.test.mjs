// Offering less: when you're short of what somebody texted for, the phone has a button for each
// smaller bag you could fill, and they take it or wait (web/phone.js, "less" in core/Game.cpp).
//
// Robots play weeks of every kind. At each step, which bags are offered has to agree with the
// page's own "Not enough bud" (canFill in web/goals.js). Then moments with an offer on them are
// saved, and each is played on: the text goes out, the answer comes back, and the card says so.
//
// Then two texts at once: with the bud offered to one of them, the other can't have it as well.
//
// Usage: node offerless.test.mjs [web folder]

import { strict as assert } from 'node:assert';
import { resolve } from 'node:path';
import { pathToFileURL } from 'node:url';
import { Robot, open } from './robot.mjs';

const folder = resolve(process.argv[2] || 'Tools/prototype/web');
const { canFill } = await import(pathToFileURL(`${folder}/goals.js`));
const { PLAYER_VERBS } = await import(pathToFileURL(`${folder}/friends/member.js`));
const { ORDER_STATUS } = await import(pathToFileURL(`${folder}/words.js`));

assert.ok(PLAYER_VERBS.has('less'), 'a friend can offer less too');
assert.ok(ORDER_STATUS.Offered && ORDER_STATUS.TheyWait, 'both new states have words');

// ---- Which bags are offered, checked against the page's own counting

let checked = 0;
function agrees(view, packages, where) {
  for (const order of view.orders.filter((one) => one.status === 'Texted')) {
    const asked = packages.find((size) => size.row === order.package);
    const fills = (size) => canFill(view, packages, { ...order, package: size.row });
    const want = fills(asked) ? [] : packages.filter((size) => size.grams < asked.grams && fills(size))
      .sort((a, b) => b.grams - a.grams).map((size) => size.row);
    assert.deepEqual((order.less || []).map((bag) => bag.size), want, `${where}: ${asked.row} asked, and the bags offered don't match what's in hand`);
    checked += 1;
  }
}

const moments = []; // one per order: { seed, style, id, save, order }
for (const style of ['Careful', 'Casual', 'Greedy']) {
  for (let seed = 1; seed <= 8; seed += 1) {
    const played = await open(folder, 'sim.mjs');
    const robot = new Robot(played, { style, seed, days: 12, reopen: [], less: seed % 2 === 0, pace: seed > 4 ? 'Phone' : undefined });
    const plain = robot.send.bind(robot);
    const seen = new Set();
    let packages;
    robot.send = (line) => {
      const reply = plain(line);
      packages ??= robot.rules().packages;
      agrees(robot.view, packages, `${style} seed ${seed} after "${line}"`);
      for (const order of robot.view.orders.filter((one) => one.less && !seen.has(one.id))) {
        seen.add(order.id);
        moments.push({ style, seed, id: order.id, order: structuredClone(order), packages, save: JSON.parse(played('save')).save });
      }
      return reply;
    };
    robot.play();
  }
}
assert.ok(moments.length >= 5, `only ${moments.length} moments with something to offer in 24 weeks`);

// ---- Making the offer

// Opens a saved moment. `ask` sends a line and keeps the whole view up to date.
async function opened(save) {
  const call = await open(folder, 'sim.mjs');
  const game = { view: {} };
  game.ask = (line) => {
    const reply = JSON.parse(call(line));
    if (reply.view) game.view = { ...game.view, ...reply.view };
    return reply;
  };
  game.save = () => JSON.parse(call('save')).save;
  assert.ok(game.ask(`resume ${save}`).ok, 'the saved moment opens again');
  return game;
}
const cardOf = (game, contact, id) => game.view.phone.threads.find((thread) => thread.contact === contact).entries
  .find((entry) => entry.order?.id === id).order;
const entriesOf = (game, contact) => game.view.phone.threads.find((thread) => thread.contact === contact).entries;

// Plays until they've answered: half a game hour is longer than anybody takes.
function wait(game, contact, id) {
  for (let step = 0; step < 2000 && cardOf(game, contact, id).status === 'Offered'; step += 1) game.ask('tick 1000');
  return cardOf(game, contact, id);
}

const answers = { takes: 0, waits: 0 };
for (const moment of moments) {
  const { id, order, packages } = moment;
  const where = `${moment.style} seed ${moment.seed}, order ${id}`;
  const game = await opened(moment.save);
  const contact = game.view.orders.find((one) => one.id === id).customer;
  const offer = order.less.at(-1); // the smallest bag
  const asked = packages.find((size) => size.row === order.package);
  const smaller = packages.find((size) => size.row === offer.size);
  // The same price a gram, in whole dollars.
  assert.ok(Math.abs(offer.priceCents - (order.bagPriceCents * smaller.grams) / asked.grams) <= 100, `${where}: the price of a smaller bag`);

  for (const junk of [`less ${id}`, `less ${id} ${order.package}`, `less ${id} Ton`, `less 999 ${offer.size}`]) {
    assert.equal(game.ask(junk).ok, false, `${where}: "${junk}" is refused`);
  }
  const before = entriesOf(game, contact).length;
  assert.ok(game.ask(`less ${id} ${offer.size}`).ok, `${where}: the offer goes out`);
  const mine = entriesOf(game, contact)[before];
  assert.ok(mine.mine && /^Player_OfferLess_/.test(mine.line.row), `${where}: your text is in their thread, as yours`);
  assert.equal(game.ask(`less ${id} ${offer.size}`).ok, false, `${where}: one offer an order`);
  assert.equal(game.ask(`accept ${id}`).ok, false, `${where}: no saying yes while they think`);
  // What they're thinking about is spoken for, so another text can't count on the same bud.
  const thinking = cardOf(game, contact, id);
  if (thinking.status === 'Offered') assert.equal(game.view.orders.find((one) => one.id === id).offered, offer.size, `${where}: the card says which bag`);
  agrees(game.view, packages, `${where}, while they think`);

  // Closing the game while they think doesn't change the answer.
  const reopened = cardOf(game, contact, id).status === 'Offered' ? await opened(game.save()) : null;
  const card = wait(game, contact, id);
  if (reopened) assert.equal(wait(reopened, contact, id).status, card.status, `${where}: the same answer after closing the game`);

  const reply = entriesOf(game, contact).slice(before + 1).find((entry) => /_Offer(Takes|Waits)_/.test(entry.line.row));
  assert.ok(reply && !reply.mine, `${where}: they answer`);
  if (/_OfferTakes_/.test(reply.line.row)) {
    answers.takes += 1;
    assert.ok(['Accepted', 'AtDoor'].includes(card.status), `${where}: a yes is an order, not "${card.status}"`);
    assert.equal(card.package, offer.size, `${where}: for the smaller bag`);
    assert.equal(card.bagPriceCents, offer.priceCents, `${where}: at the price on the button`);
  } else {
    answers.waits += 1;
    assert.equal(card.status, 'TheyWait', `${where}: a no ends the order`);
    assert.ok(!game.view.orders.some((one) => one.id === id), `${where}: and it is off`);
  }
}
// Two texts at once: offer one of them less, and the other's bags and "Not enough bud" count that bud.
let pairs = 0;
for (const moment of moments) {
  const game = await opened(moment.save);
  const other = game.view.orders.find((one) => one.id !== moment.id && one.status === 'Texted');
  if (!other) continue;
  const before = (other.less || []).length;
  assert.ok(game.ask(`less ${moment.id} ${moment.order.less[0].size}`).ok, 'the offer goes out');
  const after = game.view.orders.find((one) => one.id === other.id);
  if (game.view.orders.find((one) => one.id === moment.id)?.status !== 'Offered') continue;
  agrees(game.view, moment.packages, `${moment.style} seed ${moment.seed}, two texts`);
  assert.ok((after.less || []).length <= before || !canFill(game.view, moment.packages, after), 'offered bud is not counted twice');
  pairs += 1;
}
assert.ok(pairs > 0, 'no moment had two texts waiting, so nothing checked the spoken-for bud');

assert.ok(answers.takes > 0 && answers.waits > 0, `both answers come up: ${JSON.stringify(answers)}`);
console.log(`  ${checked} waiting texts agreed with "Not enough bud"; ${moments.length} offers made: ${answers.takes} taken, ${answers.waits} waited; ${pairs} with a second text open.`);
