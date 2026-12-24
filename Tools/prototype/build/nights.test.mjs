// The lamp's dial, the closet's door and the room's switch, as the game core plays them, and what they
// do to a plant that flowers by its nights: on 12 and 12 it flowers and ripens, light in its night
// shows as new leaf and then as male flowers, which can be picked or left to seed the buds. A run
// that touches none of it plays and saves as it did before there was any (the other tests' weeks).
//
// Usage: node nights.test.mjs <built web folder>

import { readFileSync } from 'node:fs';
import { resolve } from 'node:path';
import { open } from './robot.mjs';
import { find, read, write } from './save-sections.mjs';

const folder = resolve(process.argv[2] || 'Saved/Prototype/web');
const check = (true_, what) => { if (!true_) throw new Error(what); };
const same = (got, want, what) => check(JSON.stringify(got) === JSON.stringify(want), `${what}: got ${JSON.stringify(got)?.slice(0, 400)}, wanted ${JSON.stringify(want)?.slice(0, 400)}`);
const EXTRAS = 60000;

async function game(start) {
  const call = await open(folder, 'sim.mjs', null);
  const view = {};
  const cues = [];
  const send = (line) => {
    const reply = JSON.parse(call(line));
    if (reply.view) Object.assign(view, reply.view);
    cues.push(...(reply.cues ?? []).map((cue) => cue.cue));
    return reply;
  };
  const must = (line) => { const reply = send(line); check(reply.ok, `'${line}' was refused with ${reply.why} on day ${view.clock?.day}, ${view.clock?.hour} o'clock`); return reply; };
  const refused = (line, why) => { const reply = send(line); check(!reply.ok && reply.why === why, `'${line}' gave ${reply.ok ? 'yes' : reply.why}, wanted ${why}`); };
  const until = (day, hour) => { while (view.phase === 'awake' && view.clock.minute < (day - 1) * 1440 + hour * 60) must('tick 250'); };
  must(start);
  return { send, must, refused, until, view, cues, save: () => send('save').save, night: () => { must('sleep'); if (view.phase === 'summary') must('wake'); } };
}

// ---- The door, the switch and the dark
const room = await game('new 7 T1');
same([room.view.closet, room.view.light, room.view.dial, room.view.lamp.on], [{ opened: false }, { switchOn: true, lit: true }, null, true], 'a new run');
room.refused('dial 8 20', 'NoTimer');
room.refused('pick', 'NoMaleFlowers');
room.must('closet');
room.must('soil');
room.must('seed');
room.must('closet shut');
same([room.view.closet.opened, room.view.can.pour, room.view.can.stash], [false, 'ClosetShut', 'ClosetShut'], 'behind the shut door');
for (const line of ['look', 'feed', 'pour 250', 'lamp 60', 'stash']) room.refused(line, 'ClosetShut');
room.must('closet');
room.must('look');
room.must('stash');
room.must('switch');
same(room.view.light, { switchOn: false, lit: true }, 'the switch off by day');
room.until(1, 20);
same([room.view.light, room.view.can.seal, room.view.can.weigh], [{ switchOn: false, lit: false }, 'PanEmpty', 'Dark'], 'the window is dark at 8 p.m.');
for (const line of ['add crumb', 'tray Tray1', 'door open', 'seal', 'clip 1 line 100', 'lid 1 off']) room.refused(line, 'Dark');
room.must('look'); // the lamp lights the closet
room.must('pour 250');
room.must('pour end');
room.must('switch on');
room.must('switch on');
room.must('add crumb');
room.night();
same(room.view.light, { switchOn: true, lit: true }, 'the switch is where it was in the morning');
same(find(read(room.save()), EXTRAS).version, 2, 'and an older page can still open the run');

// ---- The dial
const start = await game('new 7 T1');
start.must('closet');
start.must('soil');
start.night();
start.night();
start.until(3, 12);
start.must('packet');
same(start.view.dial, { alwaysOn: true, onHour: 0, offHour: 0, can: '' }, 'the timer, as it comes');
for (const line of ['dial', 'dial 8', 'dial 8 24', 'dial -1 20', 'dial 8 x']) start.refused(line, 'BadNumber');

// Day 8, 7 a.m.: the first rent is paid, a Maui Wowie was planted the day before and the timer is always on.
const planted = readFileSync(new URL('./old-saves/2026-12-24-second-packet.save', import.meta.url), 'utf8').trim();
same(find(read((await game(`resume ${planted}`)).save()), EXTRAS).version, 3, 'a run whose lamp never goes off');

const tend = (one) => {
  if (one.view.closet.opened === false) one.must('closet');
  for (let ms = 0; ms < 3000 && one.view.pot.planted && one.view.pot.soilWater < 0.6; ms += 250) one.must('pour 250');
  one.send('pour end');
  const height = Math.round(one.view.lamp.heightCm - one.view.lamp.gapCm + 45);
  one.must(`lamp ${height}`);
  one.must('lamp end');
};
// Days on 12 and 12 with the closet shut in the plant's night, except in the nights that are named:
// there it stands open from 8 to 10 in the evening with the light on.
// Ripe is what the loupe shows: the hairs turn brown before the resin has turned cloudy.
const there = (pot, to) => (to === 'ready' && pot.loupe ? pot.cloudyShare >= 0.99 || pot.amberShare > 0 : pot.harvest === to);
const days = (one, broken, { pick = false, to = 'ready', most = 16 } = {}) => {
  const seen = { leaves: [], flowers: [], ripe: 0 };
  while (one.view.phase === 'awake' && !there(one.view.pot, to) && one.view.clock.day < most) {
    one.until(one.view.clock.day, 9);
    tend(one);
    if (one.view.pot.nightLeaves) seen.leaves.push(one.view.clock.day);
    if (one.view.pot.maleFlowers) {
      seen.flowers.push(one.view.clock.day);
      if (pick) one.must('pick');
    }
    if (there(one.view.pot, to)) break;
    one.until(one.view.clock.day, 19);
    if (there(one.view.pot, to)) break;
    tend(one);
    if (one.view.closet.opened) one.must('closet shut');
    one.until(one.view.clock.day, 21);
    if (broken.includes(one.view.clock.day)) {
      one.must('closet');
      one.until(one.view.clock.day, 22);
      one.must('closet shut');
    }
    one.night();
  }
  seen.ripe = one.view.clock.day;
  return seen;
};
const cut = (one) => {
  if (!one.view.closet.opened) { // it can turn ripe overnight, behind the shut door
    one.until(one.view.clock.day, 9);
    one.must('closet');
  }
  one.must('cut');
  for (let ms = 0; ms < 60000; ms += 250) one.must('tick 250');
  one.must('trim 8 8');
  return one.view.trays.at(-1);
};

const dark = await game(`resume ${planted}`);
dark.must('dial 8 20');
same(dark.view.dial, { alwaysOn: false, onHour: 8, offHour: 20, can: '' }, 'on from 8 to 8');
same(find(read(dark.save()), EXTRAS).version, 4, 'an older page would leave the lamp burning');
dark.until(8, 20);
same([dark.view.lamp.on, dark.view.lamp.intensity], [false, 0], 'the lamp goes off by itself');
dark.must('switch off');
for (const line of ['look', 'dial off', 'cut']) dark.refused(line, 'Dark');
dark.must('pour 250'); // by feel
dark.must('pour end');
dark.must('closet shut');
dark.night();

// ---- It flowers and ripens, and a reload in the middle changes nothing
const good = await game(`resume ${planted}`);
good.must('dial 8 20');
days(good, [], { most: 10 });
const twin = await game(`resume ${good.save()}`);
const [ripened] = [good, twin].map((one) => days(one, []));
same(good.view.pot.harvest, 'ready', 'on 12 and 12 it ripens');
same([ripened.leaves, ripened.flowers], [[], []], 'whole nights leave no sign');
same(twin.view.pot, good.view.pot, 'the same plant after a reload');
same(twin.save(), good.save(), 'and the same save');
const whole = cut(good);
same(whole.product, 'Maui Wowie', 'its buds');

// ---- With the lamp always on it never does, and shows what it is waiting for
const never = await game(`resume ${planted}`);
for (let night = 0; night < 4; night += 1) { tend(never); never.night(); }
same([never.view.pot.stage, never.view.pot.waitingForNight], ['Vegetative', true], 'two white hairs, and nothing else');

// ---- Broken nights
const flowering = await game(`resume ${planted}`);
flowering.must('dial 8 20');
days(flowering, [], { to: 'early' });
const first = flowering.view.clock.day; // it flowers since today: nights count from here on
const breaks = async (nights, pick) => {
  const one = await game(`resume ${planted}`);
  one.must('dial 8 20');
  const seen = days(one, nights, { pick });
  return { one, seen, tray: one.view.phase === 'awake' && one.view.can.cut === '' ? cut(one) : null };
};
const once = await breaks([first], false);
check(once.seen.leaves.length > 0 && once.seen.flowers.length === 0 && once.one.cues.includes('NightBroken'), `one broken night is a warning: ${JSON.stringify(once.seen)}`);
const two = [first, first + 1];
const left = await breaks(two, false);
const picked = await breaks(two, true);
check(left.seen.flowers.length > 0 && left.one.cues.includes('MaleFlowers'), `two in a row grow male flowers: ${JSON.stringify(left.seen)}`);
same(picked.seen.flowers.length, 1, 'picked, they are gone');
const grams = [whole, once.tray, picked.tray, left.tray].map((tray) => tray.story.harvestGrams);
check(grams[1] > grams[0] * 0.97 && grams[2] < grams[0] && grams[3] < grams[2], `the first is free, picking loses some and leaving them more: ${grams}`);

// ---- Pollen in the buds, her genes and the dial are all in the save
const seeded = await game(`resume ${planted}`);
seeded.must('dial 8 20');
days(seeded, two, { most: two[1] + 1 });
seeded.until(two[1] + 1, 21); // the flowers opened at 8 p.m.
same(seeded.view.pot.malesOpen, 1, 'they open the evening they are left');
seeded.must('closet');
same(seeded.view.can.pick, 'NoMaleFlowers', 'and then it is too late to pick them');
seeded.refused('pick', 'NoMaleFlowers');
seeded.must('dial off');
same(find(read(seeded.save()), EXTRAS).version, 4, 'an older page would lose the seeds in her buds');
seeded.must('dial 8 20');
seeded.must('closet shut');
const reopened = await game(`resume ${seeded.save()}`);
for (const one of [seeded, reopened]) { one.night(); tend(one); one.until(one.view.clock.day, 19); }
same([reopened.view.pot, reopened.view.dial, reopened.save()], [seeded.view.pot, seeded.view.dial, seeded.save()], 'seeding itself after a reload');

// ---- A dial with hours no clock has isn't played
const broken = read(seeded.save());
const extras = find(broken, EXTRAS);
const object = Buffer.from([4, 0]); // the lamp's hour on, inside the closet's object
const closet = extras.bytes.lastIndexOf(Buffer.from([370 & 255, 370 >> 8]));
extras.bytes = Buffer.from(extras.bytes);
extras.bytes.writeInt32LE(24, extras.bytes.indexOf(object, closet + 7) + 7);
reopened.refused(`resume ${write(broken)}`, 'BadSave');

console.log('  ✓ The dial, the door and the switch: Maui Wowie flowers on 12 and 12, and light in its nights is warned of, picked or paid for.');
