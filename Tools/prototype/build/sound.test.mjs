// The game's sounds (web/sound*.js, web/samples.js), without a browser and without listening: every
// thing a player does has a sound, every sound has its file, what you hear often never repeats, and a
// change in the game is heard once. How loud it all is takes a browser: sound-check.mjs.
//
// Usage: node sound.test.mjs <built web folder>

import { existsSync, readFileSync, readdirSync } from 'node:fs';
import { resolve } from 'node:path';
import { pathToFileURL } from 'node:url';
import { Robot, open } from './robot.mjs';

const folder = resolve(process.argv[2] || 'Saved/Prototype/web');
const get = (name) => import(pathToFileURL(`${folder}/${name}`));
const { PICKS, GRABS, KNOCKS, PLACES, MIX } = await get('sound-picks.js');
const { TAKES } = await get('sound-takes.js');
const { sceneOf, soundsBetween } = await get('soundscene.js');
const { createSamples } = await get('samples.js');

let failed = 0;
async function test(what, body) {
  try { await body(); console.log(`  ok    ${what}`); } catch (error) { failed += 1; console.log(`  FAIL  ${what}\n        ${error.message}`); }
}
const check = (true_, what) => { if (!true_) throw new Error(what); };
const same = (got, want, what) => check(JSON.stringify(got) === JSON.stringify(want), `${what}: got ${JSON.stringify(got)}, wanted ${JSON.stringify(want)}`);

// The 40 things a player does or sees happen (docs/mobile-quality.md, line S1), and what each plays.
const ACTIONS = {
  'New run / Continue': 'Start', 'Tap a place / swipe': 'Step', 'Open the closet': 'Creak', 'Pick up the soil': 'GrabSoil',
  'Pick up the seeds': 'GrabSeeds', 'Pick up the can': 'GrabCan', 'Pick up the jar': 'GrabJar', 'Pick up a bag': 'GrabBag', 'Put it down': 'PutDown',
  'Fill the pot': 'Soil', 'Plant a seed': 'Pat', 'Pour water': 'Pouring', 'Drag the lamp': 'ChainTick', 'The seedling comes up': 'Sprout',
  'It grew, or a new stage': 'Grow', 'Tap Harvest': 'Harvest', 'Snip': 'Snip', 'Nick the bud': 'Nick', 'Trim finished': 'Buds', 'Open the scale': 'ScaleOpen',
  'Choose a size': 'Tap', 'Add a bud': 'Buds', 'The scale settles': 'ScaleBeep', 'Seal': 'Seal', 'Name the product': 'Marker', 'A text arrives': 'PhoneBuzz',
  'Open the phone': 'PickUp', 'Accept, decline, set a price': 'Tap', 'A knock': 'Knock', 'Open the front door': 'DoorOpen', 'The chain': 'Chain',
  'Close the door': 'DoorClose', 'Hand over': 'GrabBag', 'A caller haggles': 'Offer', 'A sale': 'Cash', 'The sum climbs': 'Tally', 'Count the jar': 'Cash',
  'Sleep': 'LightsOut', 'The end of the day': 'DayEnd', 'Wake up': 'Wake', 'Rent paid': 'RentPaid', 'Eviction': 'Evicted',
  'Pause, settings, book': 'Tap', 'A note': 'Paper', 'Not ready': 'Refuse', 'A step ticked off': 'StepDone', 'Time for bed': 'Yawn',
};
// What you hear many times a day.
const OFTEN = ['Tap', 'Step', 'StepDone', 'PickUp', 'PutDown', 'GrabBag', 'ChainTick', 'Refuse', 'PhoneBuzz', 'Knock', 'Paper', 'Buds', 'ScaleBeep',
  'Seal', 'Creak', 'DoorOpen', 'DoorClose', 'Cash', 'Tally', 'Snip', 'Nick'];

await test('every action has a sound, and every sound its file', () => {
  for (const [action, name] of Object.entries(ACTIONS)) check(PICKS[name], `${action} wants ${name}, which sound-picks.js doesn't have`);
  for (const name of [...Object.keys(PICKS), ...Object.keys(PLACES), ...Object.values(GRABS)]) {
    check(TAKES[name], `${name} isn't in sound-takes.js. Run Tools/prototype/listen/make-sounds.py`);
    check(existsSync(`${folder}/sounds/${TAKES[name].file}`), `sounds/${TAKES[name].file} is missing`);
  }
  for (const name of Object.keys(TAKES)) check(PICKS[name] || PLACES[name], `${name} is downloaded and never played`);
});

await test('every sound the page asks for by name exists', () => {
  // The line and jar screens bring their own sounds (handsounds.js) and aren't in the page yet.
  for (const file of readdirSync(folder).filter((name) => name.endsWith('.js') && !/^(sound|samples)/.test(name))) {
    const code = readFileSync(`${folder}/${file}`, 'utf8');
    for (const [, name] of code.matchAll(/sound(?:\.play)?\('([A-Za-z]+)'/g)) check(PICKS[name], `${file} plays ${name}, which sound-picks.js doesn't have`);
  }
});

await test('the numbers are ones the mix can use', () => {
  for (const [name, pick] of Object.entries(PICKS)) {
    check(['Cues', 'Effects', 'Background'].includes(pick.group), `${name} is in the group ${pick.group}`);
    check(pick.loud > 0 && pick.loud <= 1, `${name} is ${pick.loud} loud. It goes from 0 to 1`);
    check((pick.wander || 0) <= 0.08, `${name} wanders ${pick.wander}: more than 0.08 sounds like another thing`);
  }
  check(MIX.ceiling < 0.891, 'the ceiling has to stay under -1 dB, which is 0.891');
  for (const [name, { at, hard }] of Object.entries(KNOCKS)) check(at.length === hard.length, `${name} has ${at.length} knocks and ${hard.length} strengths`);
});

await test('the room stays well under the hands', () => {
  for (const spot of ['closet', 'opened', 'table', 'door', 'bed']) {
    const all = Math.hypot(...Object.values(PLACES).map((place) => place[spot] || 0));
    check(all > 0, `the ${spot} is silent`);
    check(all <= 0.25, `at the ${spot}, everything that runs on adds up to ${all.toFixed(2)}. More than 0.25 tires the ear`);
  }
});

await test('no bare tones: nothing is made from an oscillator', () => {
  for (const file of ['sound.js', 'soundmix.js', 'samples.js', 'soundscene.js']) check(!/createOscillator/.test(readFileSync(`${folder}/${file}`, 'utf8')), `${file} makes a tone`);
});

await test('the title screen waits for none of it', () => {
  // A plain import is fetched before the title. The mix, its numbers and its files are asked for later.
  const door = readFileSync(`${folder}/sound.js`, 'utf8');
  check(!/^\s*import\s/m.test(door), 'sound.js brings other scripts in before the title');
  check(!/from '\.\/(soundmix|samples|sound-picks|sound-takes|soundscene)\.js'/.test(readFileSync(`${folder}/main.js`, 'utf8')), 'main.js brings the mix in before the title');
});

await test('what you hear often has four takes', () => {
  for (const name of OFTEN) check(TAKES[name].takes >= 4, `${name} has ${TAKES[name].takes}`);
});

await test('the same take never plays twice running, and starts where it can be heard', async () => {
  // A stand-in for the browser: silence with one loud sample a little into each take.
  const rate = 1000;
  const lead = 0.045;
  globalThis.window = { OfflineAudioContext: class {
    decodeAudioData(data, done) {
      const { takes, every } = TAKES.Knock;
      const heard = new Float32Array(Math.ceil(takes * every * rate));
      for (let i = 0; i < takes; i += 1) heard[Math.round((i * every + lead) * rate)] = 0.5;
      done({ sampleRate: rate, duration: heard.length / rate, getChannelData: () => heard });
    }
  } };
  globalThis.fetch = async () => ({ ok: true, arrayBuffer: async () => new ArrayBuffer(8) });
  const samples = createSamples(TAKES, ['Knock']);
  check(samples.take('Knock') === null, 'it played before it had arrived');
  await samples.get('Knock');
  let before = null;
  const seen = new Set();
  for (let i = 0; i < 200; i += 1) {
    const take = samples.take('Knock');
    check(take.from !== before, `the take at ${take.from} played twice running`);
    check(Math.abs((take.from % TAKES.Knock.every) - lead) < 0.004, `a take starts at ${take.from}, before it can be heard`);
    before = take.from;
    seen.add(before);
  }
  same(seen.size, TAKES.Knock.takes, 'takes heard in 200 knocks');
});

// ---- What a change in the game sounds like

const awake = (more = {}) => sceneOf({ view: { phase: 'awake', trays: [], ...more.view }, spot: more.spot || 'closet', open: more.open || '', still: false });
const names = (a, b) => soundsBetween(a, b).map(([name]) => name);

await test('a change in the game is heard once', () => {
  const haggle = (cents) => awake({ spot: 'door', view: { door: { caller: { customer: 'Lenny', status: 'Haggling', offerCents: cents } } } });
  const night = (weekday) => sceneOf({ view: { phase: 'summary', summary: { weekday, rentWeekday: 6 } }, spot: 'bed', open: 'summary' });
  const title = sceneOf({ view: { phase: 'title' }, spot: 'closet', open: 'title' });
  const named = (open, product) => awake({ open, view: { trays: [{ kind: 'harvest', product }] } });
  same(names(null, awake()), [], 'the first moment');
  same(names(awake(), awake()), [], 'nothing changed');
  same(names(title, awake()), ['Start'], 'a run begins');
  same(names(awake(), awake({ spot: 'table' })), ['Step'], 'walking');
  same(names(awake(), awake({ open: 'trim' })), ['Harvest'], 'harvest');
  same(names(awake({ spot: 'table' }), awake({ spot: 'table', open: 'station' })), ['ScaleOpen'], 'the scale');
  same(names(named('naming', ''), named('', 'Night Bus')), ['Marker'], 'a name');
  same(names(named('naming', ''), named('', '')), [], 'no name yet');
  same(names(awake({ spot: 'door' }), haggle(3000)), ['Offer'], 'an offer');
  same(names(haggle(3000), haggle(3000)), [], 'the same offer');
  same(names(haggle(3000), haggle(3500)), ['Offer'], 'a better offer');
  same(names(awake({ spot: 'bed' }), night(3)), ['LightsOut', 'DayEnd'], 'an ordinary night');
  same(names(awake({ spot: 'bed' }), night(6)), ['LightsOut', 'RentPaid'], 'rent day');
  same(names(night(3), awake()), ['Wake'], 'the morning');
  same(names(awake({ spot: 'bed' }), sceneOf({ view: { phase: 'evicted' }, spot: 'bed', open: 'eviction' })), ['Evicted'], 'eviction');
  same(names(night(3), title), [], 'quitting');
});

// The page's own idea of these moments, against two weeks of the real game played by the robot.
await test('in two weeks of the real game, the rent is heard on both rent days and never else', async () => {
  const raw = await open(folder, 'sim.mjs', null);
  const heard = [];
  let robot = null;
  let before = null;
  const look = () => {
    if (!robot || !robot.view || !robot.view.clock) return;
    const now = sceneOf({ view: robot.view, spot: 'table', open: '', still: false });
    for (const name of names(before, now)) heard.push(name === 'RentPaid' ? `RentPaid ${robot.view.summary.day}` : name);
    before = now;
  };
  robot = new Robot((line) => { look(); return raw(line); }, { style: 'Careful', seed: 3, days: 15, reopen: [] });
  robot.play();
  look();
  same(heard.filter((name) => name.startsWith('RentPaid')), ['RentPaid 7', 'RentPaid 14'], 'rent');
  same(heard.filter((name) => name === 'LightsOut').length, 15, 'nights');
  check(heard.includes('Offer'), 'nobody haggled in two weeks');
});

console.log(failed ? `${failed} of the sound tests failed.` : 'The sounds are all there.');
process.exitCode = failed ? 1 : 0;
