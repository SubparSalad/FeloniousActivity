// The lamp stops on top of the plant (FGame::MoveLamp in core/Game.cpp), and a caller who gives up
// takes the memory of the bag you held out with them (FGame::Advance).
//
// A robot plays careful weeks until the plant is tall, and until somebody at the door haggles and
// would walk if you said nothing. Each moment is saved and opened again.
//
// Usage: node lamp-and-bag.test.mjs [web folder]

import { strict as assert } from 'node:assert';
import { resolve } from 'node:path';
import { Robot, open } from './robot.mjs';
import { find, read } from './save-sections.mjs';

const folder = resolve(process.argv[2] || 'Tools/prototype/web');
const call = await open(folder, 'sim.mjs');
let now = {}; // the whole view: a reply only brings the parts that changed
const ask = (line) => {
  const reply = JSON.parse(call(line));
  if (reply.view) now = { ...now, ...reply.view };
  return reply;
};
const { tuning } = ask('rules');
const saveText = () => ask('save').save;
const resume = (save) => assert.ok(ask(`resume ${save}`).ok, 'the save opens');

const EXTRAS = 60000; // the browser game's own section: fields of tag (2 bytes), type (1), size (4), value
const OFFERED_BAG = 12;
function remembersABag() {
  const { bytes } = find(read(saveText()), EXTRAS);
  for (let at = 0; at < bytes.length; at += 7 + bytes.readUInt32LE(at + 3)) {
    if (bytes.readUInt16LE(at) === OFFERED_BAG) return true;
  }
  return false;
}

// Plays careful weeks, and hands every accepted line to `look` until it has what it wants.
async function play(seeds, style, look) {
  for (let seed = 1; seed <= seeds; seed += 1) {
    const played = await open(folder, 'sim.mjs');
    const robot = new Robot(played, { style: 'Careful', seed, days: 12, reopen: [] });
    robot.style = { ...robot.style, ...style };
    const plain = robot.send.bind(robot);
    let found = null;
    robot.send = (line) => {
      const reply = plain(line);
      if (!found && reply.ok) found = look(line, robot.view, () => JSON.parse(played('save')).save);
      return reply;
    };
    robot.play();
    if (found) return found;
  }
  return null;
}

const tall = await play(3, {}, (line, view, save) => view.pot?.planted && view.pot.heightCm > tuning.LampMinCm + 20 && view.phase === 'awake' && save());

// Haggles of both kinds of seller, to find some that end with them walking off when nobody answers.
const haggles = [];
for (const style of [{}, { price: 1100, harvestEarly: true }]) {
  const enough = haggles.length + 12;
  await play(20, style, (line, view, save) => {
    if (line.startsWith('offer') && view.door?.caller?.status === 'Haggling') haggles.push(save());
    return haggles.length >= enough;
  });
}
function waitThemOut() {
  for (let i = 0; i < 600; i += 1) {
    const left = ask('tick 1000').cues.find((cue) => cue.cue === 'CallerLeft');
    if (left) return left.how;
  }
  return null;
}

const tests = {
  'The lamp stops on top of the plant, and still goes no higher than its chain'() {
    assert.ok(tall, 'no run grew a plant tall enough to try this on');
    resume(tall);
    const { heightCm } = now.pot;
    assert.ok(ask('lamp 1').ok);
    assert.ok(Math.abs(now.lamp.heightCm - heightCm) <= 0.1, `the lamp is at ${now.lamp.heightCm} over a plant of ${heightCm}`);
    assert.ok(now.lamp.gapCm >= 0, `gap ${now.lamp.gapCm}`);
    ask(`lamp ${heightCm + 12}`);
    assert.ok(Math.abs(now.lamp.heightCm - heightCm - 12) <= 0.1, 'above the plant it goes where you put it');
    ask('lamp 100000');
    assert.equal(now.lamp.heightCm, tuning.LampMaxCm);
  },
  'A plant that grows into the lamp touches it: the gap never reads below nothing'() {
    assert.ok(tall, 'no run grew a plant tall enough to try this on');
    resume(tall);
    ask('lamp 1');
    const at = now.lamp.heightCm;
    for (let i = 0; i < 2000 && now.pot.heightCm < at + 2 && now.phase === 'awake'; i += 1) ask('tick 1000');
    assert.ok(now.pot.heightCm > at, `the plant never grew past the lamp (${now.pot.heightCm} under ${at})`);
    assert.equal(now.lamp.heightCm, at, 'the lamp stays where you left it');
    assert.equal(now.lamp.gapCm, 0);
    assert.equal(now.lamp.harsh, true);
  },
  'With nothing in the pot the lamp goes all the way down'() {
    ask('new 7 P1');
    ask('closet');
    ask('lamp 0');
    assert.equal(now.lamp.heightCm, tuning.LampMinCm);
  },
  'A caller who gives up and walks off has their bag forgotten'() {
    let walked = 0;
    for (const save of haggles) {
      resume(save);
      assert.ok(remembersABag(), 'while they haggle the bag is remembered');
      if (waitThemOut() !== 'WalkedAway') continue;
      assert.ok(!remembersABag(), 'they have gone, and the game still holds their bag out to them');
      if ((walked += 1) === 3) break;
    }
    assert.ok(walked > 0, `nobody walked off in ${haggles.length} haggles, so this shows nothing`);
  },
  'So does one you shut the door on'() {
    resume(haggles[0]);
    assert.ok(ask('door close').ok);
    assert.ok(!remembersABag());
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
