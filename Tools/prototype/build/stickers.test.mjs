// The sticker book (web/book.js): the game core counts the version-one achievements and keeps them,
// played here by the real core. The robot's careful player grows, sells and pays rent; then the
// page's own side (core.js) is checked for what has to survive: the save, a new run, an eviction,
// an old save, a Sandbox run, a second tab, a full device and a book this page can't read.
//
// Usage: node stickers.test.mjs <built web folder>

import { readFileSync } from 'node:fs';
import { resolve } from 'node:path';
import { pathToFileURL } from 'node:url';
import { Robot, open } from './robot.mjs';

const folder = resolve(process.argv[2] || 'Saved/Prototype/web');
const { loadCore } = await import(pathToFileURL(`${folder}/core.js`));

const check = (true_, what) => { if (!true_) throw new Error(what); };
const same = (got, want, what) => check(JSON.stringify(got) === JSON.stringify(want), `${what}: got ${JSON.stringify(got)}, wanted ${JSON.stringify(want)}`);
const has = (list, rows, what) => check(rows.every((row) => list.includes(row)), `${what}: ${rows.filter((row) => !list.includes(row))} missing from ${list}`);
const lacks = (list, rows, what) => check(rows.every((row) => !list.includes(row)), `${what}: ${list} should not hold ${rows}`);

// ---- The robot, played straight on the module

// `style` changes how the player behaves.
async function week({ seed = 1, days = 14, reopen = [], style = {} } = {}) {
  const raw = await open(folder, 'sim.mjs', null);
  const robot = new Robot(raw, { style: 'Careful', seed, days, reopen });
  robot.style = { ...robot.style, ...style };
  robot.play();
  return { book: robot.view.book, robot, log: JSON.parse(raw('log')).log };
}

// ---- Books that this page would not write, made by changing the bytes of one that it did

// Where the book's section starts. From there its version is 4 bytes on, its size 6, and what it holds 10.
function sectionOf(bytes) {
  const at = bytes.indexOf(Buffer.from([0x61, 0xEA, 0, 0])); // section 60001, no key
  check(at > 0, 'the book has its section');
  return at;
}

// Changed bytes as text, with the checksum at the end made to agree with them.
function sealed(bytes) {
  let crc = 0xFFFFFFFF;
  for (const byte of bytes.subarray(0, -4)) {
    crc ^= byte;
    for (let bit = 0; bit < 8; bit += 1) crc = (crc >>> 1) ^ (0xEDB88320 & -(crc & 1));
  }
  bytes.writeUInt32LE((crc ^ 0xFFFFFFFF) >>> 0, bytes.length - 4);
  return bytes.toString('base64url');
}

// The same book as a newer game would have written it: its section says a later version.
// Newer than any this page reads: a book is version 1, or 2 with a bred cross in it (core/Stickers.h).
const NEWEST_BOOK = 2;
function newerBook(text) {
  const bytes = Buffer.from(text, 'base64url');
  const at = sectionOf(bytes);
  bytes.writeUInt16LE(NEWEST_BOOK + 1, at + 4);
  return sealed(bytes);
}

// The same book with one of its counts under another name, which has to be as long as the old one.
function renamedCount(text, from, to) {
  const bytes = Buffer.from(text, 'base64url');
  for (let at = bytes.indexOf(from); at >= 0; at = bytes.indexOf(from)) bytes.write(to, at);
  return sealed(bytes);
}

// The same book with this many more product names in it.
function withNames(text, many) {
  const bytes = Buffer.from(text, 'base64url');
  const at = sectionOf(bytes);
  const size = bytes.readUInt32LE(at + 6);
  const end = at + 10 + size;
  const field = (tag, type, value) => Buffer.from([tag, 0, type, value.length, 0, 0, 0, ...value]); // for less than 256 bytes
  const names = Buffer.concat(Array.from({ length: many }, (_, index) => // a product: its name, and no harvest seen
    field(5, 7, [...field(1, 6, Buffer.from(`Blend ${index + 1}`)), ...field(2, 5, Buffer.alloc(4))])));
  bytes.writeUInt32LE(size + names.length, at + 6);
  return sealed(Buffer.concat([bytes.subarray(0, end), names, bytes.subarray(end)]));
}

// Every count under one name in a save or a book, one for each run in it: the double that follows the name.
function counts(save, name) {
  const bytes = Buffer.from(save.split('.')[0], 'base64url');
  const found = [];
  for (let at = bytes.indexOf(name); at >= 0; at = bytes.indexOf(name, at + 1)) {
    found.push(bytes.readDoubleLE(at + name.length + 7)); // 7: the next field's tag, type and size
  }
  return found;
}

// The first of them. A save has its own run's before the other runs'.
const count = (save, name) => counts(save, name)[0];

// ---- A cross of your own, which is the only thing a player names

// The same save with its book counting again. Breeding is only in the Sandbox for now, where nothing
// goes in the book, so this is the only way to see what a cross's name does there.
function counting(text) {
  const bytes = Buffer.from(text, 'base64url');
  const at = sectionOf(bytes);
  for (let field = at + 10; field < at + 10 + bytes.readUInt32LE(at + 6); field += 7 + bytes.readUInt32LE(field + 3)) {
    if (bytes.readUInt16LE(field) === 6) bytes[field + 7] = 1; // Counts
  }
  return sealed(bytes);
}

// A run with two crosses dry in the trays and neither named, played on: a bag of each is sealed and
// its cross gets the next of `names`.
async function bred(names) {
  const robot = new Robot(await open(folder, 'sim.mjs', null), { style: 'Careful', seed: 1, days: 1 });
  const save = readFileSync(new URL('./old-saves/2026-12-24-crosses-unnamed.save', import.meta.url), 'utf8').trim();
  check(robot.send(`resume ${counting(save)}`).ok, 'the run opens');
  check(robot.view.book.counts, 'and counts');
  const trays = robot.view.trays.filter((tray) => tray.kind === 'harvest').slice(-2);
  for (const [index, name] of names.entries()) {
    for (const line of [`tray ${trays[index].key}`, 'size Gram', 'add pinch', 'seal', `name ${name}`]) {
      const reply = robot.send(line);
      check(reply.ok, `"${line}" was refused: ${reply.why}`);
    }
  }
  return { book: robot.view.book, robot, log: JSON.parse(robot.call('log')).log };
}

// ---- The page's side, in a browser's storage made of a Map

const SAVE = 'felonious-prototype.save';
const BOOK = 'felonious-prototype.book';

async function onDevice(play) {
  const kept = new Map();
  const storage = {
    full: false, // true: there is no room left, and it refuses to write as a browser does
    get length() { return kept.size; },
    key: (index) => [...kept.keys()][index] ?? null,
    getItem: (key) => kept.get(key) ?? null,
    setItem(key, value) {
      if (storage.full) throw Object.assign(new Error('The quota has been exceeded.'), { name: 'QuotaExceededError' });
      kept.set(key, value);
    },
    removeItem: (key) => kept.delete(key),
  };
  Object.defineProperty(globalThis, 'localStorage', { value: storage, configurable: true });
  try {
    await play(async () => loadCore({ engine: process.argv[3] }), kept, storage);
  } finally {
    delete globalThis.localStorage;
  }
}

function player(core) {
  let view = core.view();
  const game = {
    core,
    get view() { return view; },
    take(reply) { view = reply.view; return reply; },
    send(line) {
      const reply = game.take(core.send(line));
      check(reply.ok, `"${line}" was refused: ${reply.why}`);
      return reply;
    },
    start(seed = 7, numbers = {}) { game.take(core.newGame({ seed, tester: 'P1', numbers })); },
    wait(done, what) {
      for (let i = 0; i < 2400; i += 1) {
        if (done()) return;
        game.take(core.tick(1000));
      }
      throw new Error(`waited for ${what}`);
    },
    // The first regular of day one, sold an exact bag out of the stash jar.
    sellFirst() {
      game.send('closet');
      game.send('stash');
      game.wait(() => view.orders.length > 0, 'the first order');
      game.sell(view.orders[0], view.orders[0].package);
    },
    // Day two's first regular asks for an eighth and is handed a quarter, just as carefully weighed.
    sellTooMuch() {
      game.send('closet');
      game.send('stash');
      game.wait(() => view.orders.length > 0, 'the first order');
      game.send(`decline ${view.orders[0].id}`);
      game.nextDay();
      game.wait(() => view.orders.some((order) => order.status === 'Texted'), 'the next order');
      const order = view.orders.find((one) => one.status === 'Texted');
      same(order.package, 'Eighth', 'what is asked for');
      game.sell(order, 'Quarter');
    },
    // Weighs a bag of one size for an order, and hands it over at the door.
    sell(order, size) {
      game.send(`accept ${order.id}`);
      game.send(`size ${size}`);
      for (let i = 0; i < 400; i += 1) {
        const short = view.scale.targetGrams - view.scale.reading;
        if (Math.abs(short) < core.rules.scale.stepGrams / 2) break;
        game.send(`${short > 0 ? 'add' : 'take'} ${Math.abs(short) > 2 ? 'handful' : Math.abs(short) > 0.45 ? 'pinch' : 'crumb'}`);
      }
      game.send('seal');
      game.wait(() => view.door.knocking, 'the knock');
      game.send('door open');
      game.send(`offer ${view.bags.at(-1).number}`);
      if (view.door.caller?.status === 'Haggling') game.send('middle');
    },
    toBed() { game.send('sleep'); },
    nextDay() {
      game.send('sleep');
      if (view.phase === 'summary') game.send('wake');
    },
  };
  return game;
}

// The title screen's ways into a run.
const waysIn = {
  'New run': (core) => core.newGame({ seed: 8, tester: 'P1', numbers: {} }),
  Continue: (core) => core.resume(),
  'a pasted save': (core, pasted) => core.importSave(pasted),
};
const everyWay = (what) => Object.fromEntries(Object.keys(waysIn).map((way) => [way, what]));

// Goes in each way, every time on another device that `prepare` has left something on, and gives
// what `look` sees there, or the error that stopped it. The pasted save is a run that sold nothing.
async function goInEveryWay(prepare, look) {
  let pasted = '';
  await onDevice(async (load) => {
    const game = player(await load());
    game.start(21);
    pasted = game.core.exportSave();
  });
  const seen = {};
  for (const [way, goIn] of Object.entries(waysIn)) {
    await onDevice(async (load, kept) => {
      await prepare(load, kept);
      const core = await load();
      try {
        goIn(core, pasted);
        seen[way] = look(core.view(), kept);
      } catch (error) {
        seen[way] = error.message;
      }
    });
  }
  return seen;
}

const steps = {
  async 'every version-one achievement is a job'() {
    const rows = readFileSync(new URL('../../../Data/Progression/DT_Achievements.csv', import.meta.url), 'utf8').split('\n').slice(1);
    const versionOne = rows.filter((row) => row.split(',')[2] === '1').map((row) => row.split(',')[0]);
    check(versionOne.length >= 11, `only ${versionOne.length} version-one rows were read`);
    await onDevice(async (load) => {
      const core = await load();
      same(core.rules.jobs.map((job) => job.row).sort(), [...versionOne].sort(), 'the jobs the page counts');
    });
  },

  async 'a careful player earns stickers for what they did, and a saved game keeps counting'() {
    const player = { seed: 5, style: { gives: 0 } }; // somebody who meets five callers in the middle, and never just gives in
    const through = await week(player);
    has(through.book.earned, ['FromScratch', 'OpenForBusiness', 'ToTheGram', 'StillHere', 'EverybodyGotTheirs', 'FairEnough'], 'two careful weeks');
    check(through.book.have.FairEnough === 5 && through.book.have.FirstThousand > 0, `progress: ${JSON.stringify(through.book.have)}`);
    same(through.book.names, [], 'a bought strain has its own name, so there is none of yours');
    const reopened = await week({ ...player, reopen: [3, 5, 7, 9, 11] });
    same([reopened.book.earned, reopened.book.have, reopened.book.names], [through.book.earned, through.book.have, through.book.names], 'closing and opening the game changes nothing');
  },

  async 'a pot that goes thirsty earns no never-thirsty sticker'() {
    const dry = await week({ style: { waterBelow: 0.2, harvestEarly: false } });
    has(dry.book.earned, ['FromScratch'], 'a harvest all the same');
    lacks(dry.book.earned, ['NotADryDay'], 'a plant that was let go dry');
  },

  async 'a cross you bred goes in the book under the name you gave it'() {
    const names = ['Harbor Light', 'Night Bus'];
    const { book, robot, log } = await bred(names);
    same(book.names.map((product) => product.name), names, 'a name for each cross');
    check(book.names.every((product) => product.grams > 0), `and its best harvest: ${JSON.stringify(book.names)}`);
    check(names.every((name) => !log.includes(name)), 'a typed name never goes into the session log');
    check(robot.send(`resume ${robot.ask('save').save}`).ok, 'opened again');
    same(robot.view.book.names, book.names, 'closing and opening the game changes nothing');
  },

  async 'a sticker goes in at the end of the day, and stays'() {
    await onDevice(async (load) => {
      const game = player(await load());
      game.start();
      game.sellFirst();
      same([game.view.book.earned, game.view.book.new], [[], []], 'nothing sticks during the day');
      game.toBed();
      has(game.view.book.earned, ['OpenForBusiness'], 'at bedtime');
      has(game.view.book.new, ['OpenForBusiness'], 'it is new tonight');
      game.send('wake');
      game.nextDay();
      same(game.view.book.new, [], 'the next night has nothing new');
      has(game.view.book.earned, ['OpenForBusiness'], 'and it stays');
    });
  },

  async 'the book outlasts the run: a copied save, a new run and a page opened again'() {
    await onDevice(async (load) => {
      const first = player(await load());
      first.start();
      first.sellFirst();
      first.nextDay();
      const money = first.view.book.have.FirstThousand;
      check(money > 0, 'the sale counted towards the thousand');
      const copied = first.core.exportSave();

      const game = player(await load()); // the page opened again
      game.start(11);
      has(game.view.book.earned, ['OpenForBusiness'], 'a new run starts with the stickers');
      same(game.view.book.have.FirstThousand, money, 'and the money towards the thousand');
      game.take(game.core.importSave(copied));
      has(game.view.book.earned, ['OpenForBusiness'], 'the copied save brings them back');
    });
  },

  async 'opening a run\'s older save again counts nothing twice, and another run adds up'() {
    let other = '';
    let otherMoney = 0;
    await onDevice(async (load) => {
      const game = player(await load());
      game.start(21);
      game.sellFirst();
      game.nextDay();
      other = game.core.exportSave();
      otherMoney = game.view.book.have.FirstThousand;
    });
    await onDevice(async (load) => {
      const game = player(await load());
      game.start(7);
      const early = game.core.exportSave();
      game.sellFirst();
      game.nextDay();
      const money = game.view.book.have.FirstThousand;
      const met = game.view.book.have.FairEnough;
      for (let round = 0; round < 4; round += 1) {
        game.take(game.core.importSave(early));
        game.sellFirst();
        game.nextDay();
      }
      same([game.view.book.have.FirstThousand, game.view.book.have.FairEnough], [money, met], 'the same run sold again and again');
      lacks(game.view.book.earned, ['ToTheGram', 'FairEnough'], 'five goes at one sale are not five sales');
      game.take(game.core.importSave(other));
      same(game.view.book.have.FirstThousand, money + otherMoney, 'the two runs added up');
    });
  },

  async 'a bag of the wrong size is not an exact one, and a save carries its own run of them'() {
    const now = 'ExactBagsInARow.now';
    let phone = '';
    await onDevice(async (load) => {
      const game = player(await load());
      game.start();
      game.sellFirst();
      phone = game.core.exportSave();
      same(count(phone, now), 1, 'one exact bag');
    });
    await onDevice(async (load) => {
      const game = player(await load());
      game.start();
      game.sellTooMuch();
      same(count(game.core.exportSave(), now), 0, 'a carefully weighed bag of the wrong size');
      game.take(game.core.importSave(phone));
      same(count(game.core.exportSave(), now), 1, 'the run that was opened, not this device');
    });
  },

  async 'a new run carries on the run of exact bags'() {
    await onDevice(async (load) => {
      const game = player(await load());
      game.start();
      game.sellFirst();
      game.nextDay();
      game.start(8);
      same(count(game.core.exportSave(), 'ExactBagsInARow.now'), 1, 'the run of exact bags');
    });
  },

  async 'two tabs on one device do not take stickers from each other'() {
    await onDevice(async (load, kept) => {
      const one = player(await load());
      one.start(7);
      const two = player(await load()); // open before the sale
      one.sellFirst();
      one.nextDay();
      const before = kept.get('felonious-prototype.save');
      two.start(8); // the other tab takes over
      check(kept.get('felonious-prototype.save') !== before, 'the other tab wrote');
      has(two.view.book.earned, ['OpenForBusiness'], 'in the other tab\'s run');
      const three = player(await load());
      three.start(9);
      has(three.view.book.earned, ['OpenForBusiness'], 'the sticker is still on the device');
    });
  },

  async 'a tab that carries on after another took over goes by that run of exact bags'() {
    await onDevice(async (load) => {
      const one = player(await load());
      one.start(7);
      one.sellFirst();
      one.nextDay(); // one exact bag in a row
      const two = player(await load());
      two.start(8);
      two.sellTooMuch();
      two.nextDay(); // none in a row
      one.take(one.core.resume()); // the other tab's run now
      same(count(one.core.exportSave(), 'ExactBagsInARow.now'), 0, 'the run of exact bags');
    });
  },

  async 'a tab the device had no room for does not write over the other tab\'s book later'() {
    await onDevice(async (load, kept, storage) => {
      const one = player(await load());
      one.start(7);
      const before = kept.get(BOOK);
      storage.full = true;
      one.sellFirst();
      one.nextDay();
      same(kept.get(BOOK), before, 'the book on a full device');
      const madeInOne = one.view.book.have.FirstThousand;
      storage.full = false;
      const two = player(await load());
      two.start(8);
      two.sellFirst();
      two.nextDay();
      const madeInTwo = two.view.book.have.FirstThousand;
      one.take(one.core.resume()); // there is room again, and the first tab carries on
      const three = player(await load());
      three.start(9);
      same(three.view.book.have.FirstThousand, madeInOne + madeInTwo, 'the money made in both tabs');
    });
  },

  async 'a count this page has no name for is still in the book after it is written again'() {
    await onDevice(async (load, kept) => {
      for (const seed of [7, 8]) { // the run the book is written from, and one before it
        const game = player(await load());
        game.start(seed);
        game.sellFirst();
        game.nextDay();
      }
      const stored = renamedCount(kept.get(BOOK), 'MoneyEarned', 'FutureCount');
      const want = counts(stored, 'FutureCount');
      same(want.length, 2, 'the runs with that count');
      kept.set(BOOK, stored);
      const game = player(await load());
      game.start(9);
      check(kept.get(BOOK) !== stored, 'the book was not written again');
      same(counts(kept.get(BOOK), 'FutureCount'), want, 'the count of each run');
    });
  },

  async 'a book from a newer page is left as it is'() {
    await onDevice(async (load, kept) => {
      const game = player(await load());
      game.start();
      game.sellFirst();
      game.nextDay();
      const newer = newerBook(kept.get('felonious-prototype.book'));
      kept.set('felonious-prototype.book', newer);
      const after = player(await load());
      after.start(8);
      after.sellFirst();
      after.nextDay();
      same(kept.get('felonious-prototype.book'), newer, 'the newer book is not written over');
      has(after.view.book.earned, ['OpenForBusiness'], 'and this run still counts its own');
    });
  },

  async 'a damaged book is replaced by a sound one'() {
    await onDevice(async (load, kept) => {
      const game = player(await load());
      game.start();
      kept.set('felonious-prototype.book', 'AAAA');
      game.start(8);
      check(kept.get('felonious-prototype.book') !== 'AAAA', 'still damaged');
    });
  },

  async 'a damaged book is set aside as it was, and the save on the device gives its stickers back'() {
    let damaged = '';
    let money = 0;
    const seen = await goInEveryWay(async (load, kept) => {
      const game = player(await load());
      game.start();
      game.sellFirst();
      game.nextDay();
      money = game.view.book.have.FirstThousand;
      damaged = kept.get(BOOK).slice(0, -9); // its end never reached the device
      kept.set(BOOK, damaged);
    }, ({ book }, kept) => [kept.get(`${BOOK}.unread`) === damaged, book.earned, book.have.FirstThousand]);
    same(seen, everyWay([true, ['OpenForBusiness'], money]), 'whether it was set aside, the stickers and the money');
  },

  async 'a book with more than a hundred names is not a damaged one'() {
    await onDevice(async (load, kept) => {
      const first = player(await load());
      first.start();
      first.sellFirst();
      first.nextDay();
      const { earned, have } = first.view.book;
      kept.set(BOOK, withNames(kept.get(BOOK), 150));
      kept.delete(SAVE); // so only the book knows of the stickers
      const game = player(await load());
      game.start(8);
      const { book } = game.view;
      same([book.earned, book.have, book.names.length >= 100], [earned, have, true], 'the stickers, the counts, and a hundred names or more');
    });
  },

  async 'a blank book on the device stops neither a new run, nor Continue, nor a pasted save'() {
    for (const blank of ['', ' ']) {
      const seen = await goInEveryWay(async (load, kept) => {
        player(await load()).start();
        kept.set(BOOK, blank);
      }, (view, kept) => [view.phase, kept.get(BOOK).trim() !== '']);
      same(seen, everyWay(['awake', true]), `the phase, and whether the device has a book again, with ${JSON.stringify(blank)} for one`);
    }
  },

  async 'a copied save carries the book to another device'() {
    let copied = '';
    await onDevice(async (load) => {
      const game = player(await load());
      game.start();
      game.sellFirst();
      game.nextDay();
      copied = game.core.exportSave();
    });
    await onDevice(async (load) => {
      const game = player(await load());
      game.take(game.core.importSave(copied));
      has(game.view.book.earned, ['OpenForBusiness'], 'on the other phone');
    });
  },

  async 'a copied save keeps its own product name on a device that has a hundred'() {
    const own = 'Copied Blend';
    const { robot, book } = await bred([own]);
    same(book.names.map((product) => product.name), [own], 'the name in the copied save');
    await onDevice(async (load, kept) => {
      player(await load()).start();
      kept.set(BOOK, withNames(kept.get(BOOK), 100));
      const game = player(await load());
      game.take(game.core.importSave(robot.ask('save').save));
      const again = player(await load()); // and what the device keeps
      again.start(9);
      const seen = [game, again].map(({ view }) => [view.book.names.some((product) => product.name === own), view.book.names.length >= 100]);
      same(seen, [[true, true], [true, true]], 'its own name, and a hundred names or more, then and in the next run');
    });
  },

  async 'losing the flat keeps the book'() {
    await onDevice(async (load, kept) => {
      const game = player(await load());
      game.start();
      game.sellFirst();
      for (let night = 0; night < 9 && game.view.phase !== 'evicted'; night += 1) game.nextDay();
      same(game.view.phase, 'evicted', 'one sale does not pay the rent');
      check(!kept.has('felonious-prototype.save'), 'the run is gone');
      const again = player(await load());
      again.start(3);
      has(again.view.book.earned, ['OpenForBusiness'], 'the book is not');
      again.core.forget();
      check(![...kept.keys()].some((key) => key.endsWith('book')), 'Delete everything takes the book too');
    });
  },

  async 'a save from before the book opens, and gets what it proves'() {
    const save = readFileSync(new URL('./old-saves/2026-12-23-before-stickers.save', import.meta.url), 'utf8');
    await onDevice(async (load) => {
      const game = player(await load());
      const reply = game.take(game.core.importSave(save));
      check(reply.ok, `the old save should open: ${reply.why}`);
      same(game.view.book.earned, [], 'nothing sticks until the day ends');
      game.nextDay();
      has(game.view.book.earned, ['OpenForBusiness', 'FromScratch', 'StillHere'], 'its sales, harvest and rent count');
      lacks(game.view.book.earned, ['NotADryDay', 'ToTheGram', 'EverybodyGotTheirs'], 'what nobody watched does not');
      check(game.view.book.have.FirstThousand > 0 && game.view.book.names.length === 1, `money and name: ${JSON.stringify(game.view.book)}`);
    });
  },

  async 'a new run or a pasted save over a save from before the book leaves its name and money in the book'() {
    const old = readFileSync(new URL('./old-saves/2026-12-23-before-stickers.save', import.meta.url), 'utf8').trim();
    const seen = await goInEveryWay((load, kept) => { kept.set(SAVE, old); }, ({ book }) => [book.names.map((product) => product.name), book.have.FirstThousand]);
    const [names, money] = seen.Continue; // the old save's own
    check(names.length === 1 && money > 0, `the old save holds a name and money: ${JSON.stringify(seen.Continue)}`);
    same(seen, everyWay([names, money]), 'the names and the money in the book');
    // The stickers it proves: replaced, that run's day never ends, so they go in at once.
    const proven = ['FromScratch', 'OpenForBusiness', 'StillHere'];
    const stuck = await goInEveryWay((load, kept) => { kept.set(SAVE, old); }, ({ book }) => proven.filter((row) => book.earned.includes(row)));
    same([stuck['New run'], stuck['a pasted save']], [proven, proven], 'the stickers of the save it replaces');
    // Carried on with instead, it is stuck in at bedtime, with its moment on the card.
    await onDevice(async (load, kept) => {
      kept.set(SAVE, old);
      const game = player(await load());
      game.take(game.core.resume());
      same(game.view.book.earned, [], 'nothing yet on opening');
      game.toBed();
      has(game.view.book.new, proven, 'new at bedtime');
    });
  },

  async 'a Sandbox run earns nothing, and keeps the book for later'() {
    await onDevice(async (load) => {
      const game = player(await load());
      game.start();
      game.sellFirst();
      game.nextDay();
      const before = game.view.book.earned;
      game.start(5, { Rent: 0 });
      same(game.view.book.counts, false, 'the page says it does not count');
      has(game.view.book.earned, before, 'the stickers are still there');
      game.sellFirst();
      game.nextDay();
      same([game.view.book.earned, game.view.book.new], [before, []], 'nothing new went in');
      game.start(6);
      same(game.view.book.counts, true, 'a plain run counts again');
      has(game.view.book.earned, before, 'with the stickers');
    });
  },

  async 'a damaged sticker book on the device is left aside, not fatal'() {
    await onDevice(async (load, kept) => {
      kept.set('felonious-prototype.book', 'AAAA');
      const game = player(await load());
      game.start();
      check(game.view.phase === 'awake', 'the run starts');
    });
  },
};

let failed = 0;
for (const [name, step] of Object.entries(steps)) {
  try {
    await step();
    console.log(`  ✓ ${name}`);
  } catch (error) {
    failed += 1;
    console.log(`  ✗ ${name}: ${error.message}`);
  }
}
process.exit(failed ? 1 : 0);
