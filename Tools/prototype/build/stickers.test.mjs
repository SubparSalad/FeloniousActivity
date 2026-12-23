// The sticker book (web/book.js): the game core counts the version-one achievements and keeps them,
// played here by the real core. The robot's careful player grows, sells and pays rent; then the
// page's own side (core.js) is checked for what has to survive: the save, a new run, an eviction,
// an old save and a Sandbox run.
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

// `rename` puts another name in the box, `style` changes how the player behaves.
async function week({ seed = 1, days = 14, reopen = [], rename = '', style = {} } = {}) {
  const raw = await open(folder, 'sim.mjs', null);
  const robot = new Robot((line) => raw(rename && line.startsWith('name ') ? `name ${rename}` : line), { style: 'Careful', seed, days, reopen });
  robot.style = { ...robot.style, ...style };
  robot.play();
  return { book: robot.view.book, robot, log: JSON.parse(raw('log')).log };
}

// The same book as a newer game would have written it: its section says a later version, and the
// checksum at the end agrees.
function newerBook(text) {
  const bytes = Buffer.from(text, 'base64url');
  const at = bytes.indexOf(Buffer.from([0x61, 0xEA, 0, 0])); // section 60001, no key
  check(at > 0, 'the book has its section');
  bytes.writeUInt16LE(bytes.readUInt16LE(at + 4) + 1, at + 4);
  let crc = 0xFFFFFFFF;
  for (const byte of bytes.subarray(0, -4)) {
    crc ^= byte;
    for (let bit = 0; bit < 8; bit += 1) crc = (crc >>> 1) ^ (0xEDB88320 & -(crc & 1));
  }
  bytes.writeUInt32LE((crc ^ 0xFFFFFFFF) >>> 0, bytes.length - 4);
  return bytes.toString('base64url');
}

// One count of a saved run: the double that follows its name.
function count(save, name) {
  const bytes = Buffer.from(save.split('.')[0], 'base64url');
  const at = bytes.indexOf(name);
  return at < 0 ? undefined : bytes.readDoubleLE(at + name.length + 7); // 7: the next field's tag, type and size
}

// ---- The page's side, in a browser's storage made of a Map

async function onDevice(play) {
  const kept = new Map();
  const storage = {
    get length() { return kept.size; },
    key: (index) => [...kept.keys()][index] ?? null,
    getItem: (key) => kept.get(key) ?? null,
    setItem: (key, value) => kept.set(key, value),
    removeItem: (key) => kept.delete(key),
  };
  Object.defineProperty(globalThis, 'localStorage', { value: storage, configurable: true });
  try {
    await play(async () => loadCore({ engine: process.argv[3] }), kept);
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

const steps = {
  async 'every version-one achievement is a job'() {
    const rows = readFileSync(new URL('../../../Data/Progression/DT_Achievements.csv', import.meta.url), 'utf8').split('\n').slice(1);
    const versionOne = rows.filter((row) => row.split(',')[2] === '1').map((row) => row.split(',')[0]);
    check(versionOne.length >= 12, `only ${versionOne.length} version-one rows were read`);
    await onDevice(async (load) => {
      const core = await load();
      same(core.rules.jobs.map((job) => job.row).sort(), [...versionOne].sort(), 'the jobs the page counts');
    });
  },

  async 'a careful player earns stickers for what they did, and a saved game keeps counting'() {
    const through = await week();
    has(through.book.earned, ['FromScratch', 'OpenForBusiness', 'ToTheGram', 'StillHere', 'EverybodyGotTheirs', 'FairEnough'], 'two careful weeks');
    check(through.book.have.FairEnough === 5 && through.book.have.FirstThousand > 0, `progress: ${JSON.stringify(through.book.have)}`);
    check(through.book.names.length === 1 && through.book.names[0].grams > 0, `the product and its best harvest: ${JSON.stringify(through.book.names)}`);
    check(!through.log.includes(through.book.names[0].name), 'a typed name never goes into the session log');
    const reopened = await week({ reopen: [3, 5, 7, 9, 11] });
    same([reopened.book.earned, reopened.book.have, reopened.book.names], [through.book.earned, through.book.have, through.book.names], 'closing and opening the game changes nothing');
  },

  async 'a pot that goes thirsty earns no never-thirsty sticker, and Kevin is found'() {
    const dry = await week({ rename: 'kevin', style: { waterBelow: 0.2, harvestEarly: false } });
    has(dry.book.earned, ['FromScratch', 'Kevin'], 'a harvest named kevin');
    lacks(dry.book.earned, ['NotADryDay'], 'a plant that was let go dry');
    same(dry.book.names.map((product) => product.name), ['kevin'], 'the name');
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

  async 'two tabs on one device do not take stickers from each other'() {
    await onDevice(async (load) => {
      const one = player(await load());
      one.start(7);
      const two = player(await load());
      two.take(two.core.resume());
      one.sellFirst();
      one.nextDay();
      two.send('closet'); // the other tab writes, knowing nothing of the sale
      const three = player(await load());
      three.start(8);
      has(three.view.book.earned, ['OpenForBusiness'], 'the sticker is still on the device');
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
