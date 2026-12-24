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
const { PICKS, GRABS, KNOCKS, PLACES, ODDS, MUSIC_LOUD, MIX } = await get('sound-picks.js');
const { TAKES } = await get('sound-takes.js');
const { MUSIC } = await get('music-takes.js');
const { loudHere, oddOne, sceneOf, soundsBetween } = await get('soundscene.js');
const { createSamples } = await get('samples.js');

let failed = 0;
async function test(what, body) {
  try { await body(); console.log(`  ok    ${what}`); } catch (error) { failed += 1; console.log(`  FAIL  ${what}\n        ${error.message}`); }
}
const check = (true_, what) => { if (!true_) throw new Error(what); };
const same = (got, want, what) => check(JSON.stringify(got) === JSON.stringify(want), `${what}: got ${JSON.stringify(got)}, wanted ${JSON.stringify(want)}`);

// The 40 things a player does or sees happen (docs/browser/mobile-quality.md, line S1), and what each plays.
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

// Where you can stand, at an hour of the day.
const standing = (spot, more = {}) => (hour) => sceneOf({ view: { phase: 'awake', trays: [], pot: { planted: true }, clock: { minute: 1440 * 3 + hour * 60 }, ...more }, spot, open: '', still: false });
const HERE = {
  closet: standing('closet'), opened: standing('closet', { closet: { opened: true } }), table: standing('table'), door: standing('door'),
  doorway: standing('door', { door: { caller: { customer: 'Lenny', status: 'Haggling', offerCents: 3000 } } }), bed: standing('bed'),
};

await test('every action has a sound, and every sound its file', () => {
  for (const [action, name] of Object.entries(ACTIONS)) check(PICKS[name], `${action} wants ${name}, which sound-picks.js doesn't have`);
  for (const name of [...Object.keys(PICKS), ...Object.keys(PLACES), ...Object.keys(ODDS), ...Object.values(GRABS)]) {
    check(TAKES[name], `${name} isn't in sound-takes.js. Run Tools/prototype/listen/make-sounds.py`);
    check(existsSync(`${folder}/sounds/${TAKES[name].file}`), `sounds/${TAKES[name].file} is missing`);
  }
  for (const name of Object.keys(TAKES)) check(PICKS[name] || PLACES[name] || ODDS[name], `${name} is downloaded and never played`);
});

await test('every sound the page asks for by name exists', () => {
  // The line and jar screens are given sounds of their own, made on the spot (dryingscreens.js, handsounds.js).
  const hands = new Set([...readFileSync(`${folder}/handsounds.js`, 'utf8').matchAll(/^\s+([A-Z][A-Za-z]+): \(\) =>/gm)].map((found) => found[1]));
  for (const file of readdirSync(folder).filter((name) => name.endsWith('.js') && !/^(sound|samples)/.test(name))) {
    const code = readFileSync(`${folder}/${file}`, 'utf8');
    const [has, where] = file === 'line.js' || file === 'jars.js' ? [(name) => hands.has(name), 'handsounds.js'] : [(name) => PICKS[name], 'sound-picks.js'];
    for (const [, name] of code.matchAll(/sound(?:\.play)?\('([A-Za-z]+)'/g)) check(has(name), `${file} plays ${name}, which ${where} doesn't have`);
  }
});

await test('the numbers are ones the mix can use', () => {
  for (const [name, pick] of Object.entries(PICKS)) {
    check(['Cues', 'Effects', 'Background'].includes(pick.group), `${name} is in the group ${pick.group}`);
    check(pick.loud > 0 && pick.loud <= 1, `${name} is ${pick.loud} loud. It goes from 0 to 1`);
    check((pick.wander || 0) <= 0.08, `${name} wanders ${pick.wander}: more than 0.08 sounds like another thing`);
  }
  for (const name of Object.keys(MUSIC)) check(MUSIC_LOUD[name] > 0 && MUSIC_LOUD[name] <= 0.25, `the piece ${name} is ${MUSIC_LOUD[name]} loud: over the room, but under 0.25`);
  check(MIX.ceiling < 0.891, 'the ceiling has to stay under -1 dB, which is 0.891');
  for (const [name, { at, hard }] of Object.entries(KNOCKS)) check(at.length === hard.length, `${name} has ${at.length} knocks and ${hard.length} strengths`);
});

await test('the room stays well under the hands', () => {
  for (const [place, now] of Object.entries(HERE)) {
    for (let hour = 0; hour < 24; hour += 0.5) {
      const all = Math.hypot(...Object.values(PLACES).map((line) => loudHere(line, now(hour))));
      check(all > 0.05, `${place} is as good as silent at ${hour}`);
      check(all <= 0.25, `${place}, at ${hour}, everything that runs on adds up to ${all.toFixed(2)}. More than 0.25 tires the ear`);
    }
  }
  for (const [name, { hours, ...loud }] of Object.entries(ODDS)) for (const [place, value] of Object.entries(loud)) check(value > 0 && value <= 0.4, `${name} is ${value} loud at the ${place}`);
});

await test('each place has a voice of its own, which follows the clock', () => {
  const loudest = (place, hour) => Object.keys(PLACES).sort((a, b) => loudHere(PLACES[b], HERE[place](hour)) - loudHere(PLACES[a], HERE[place](hour)))[0];
  for (const [place, day, night] of [['closet', 'LampHum', 'LampHum'], ['opened', 'LampHum', 'LampHum'], ['table', 'Fridge', 'Fridge'], ['door', 'Hall', 'Hall'], ['doorway', 'Hall', 'Hall'], ['bed', 'StreetDay', 'StreetNight']]) {
    same([loudest(place, 13), loudest(place, 23)], [day, night], `what leads at the ${place} by day and at night`);
  }
  const voices = [12, 17, 21.9, 22, 3].map((hour) => loudHere(PLACES.Neighbors, HERE.door(hour)) > 0);
  same(voices, [false, true, true, false, false], 'voices through the wall at 12, 17, 21:54, 22 and 3');
  const quiet = { ...HERE.bed(23), still: true };
  same(Object.values({ ...PLACES, ...ODDS }).filter((line) => loudHere(line, quiet)), [], 'what goes on under the pause card');
});

await test('something comes by itself everywhere, but only where and when it can', () => {
  const all = (now) => { const seen = new Set(); let before = ''; for (let i = 0; i < 400; i += 1) { const name = oddOne(ODDS, now, before, (i * 0.618) % 1); check(!name || name !== before, `${name} came twice running`); if (name) seen.add(before = name); } return [...seen]; };
  for (const [place, now] of Object.entries(HERE)) {
    if (place === 'doorway') { same(all(now(19)), [], 'with a customer in the door'); continue; }
    for (let hour = 0; hour < 24; hour += 1) check(all(now(hour)).length > 0, `nothing ever comes at the ${place} at ${hour}`);
  }
  check(!all(HERE.bed(13)).includes('SirenFar'), 'a siren by day');
  check(all(HERE.bed(23)).includes('SirenFar'), 'no siren at night');
  check(all(HERE.opened(13)).includes('Leaves'), 'the leaves never move');
  check(!all({ ...HERE.opened(13), plant: false }).includes('Leaves'), 'leaves without a plant');
  check(!all({ ...HERE.opened(13), open: 'trim' }).includes('Leaves'), 'leaves while you trim');
});

await test('no bare tones: nothing is made from an oscillator', () => {
  for (const file of ['sound.js', 'soundmix.js', 'samples.js', 'soundscene.js', 'soundmusic.js']) check(!/createOscillator/.test(readFileSync(`${folder}/${file}`, 'utf8')), `${file} makes a tone`);
});

await test('the title screen waits for none of it', () => {
  // A plain import is fetched before the title. The mix, its numbers and its files are asked for later.
  const door = readFileSync(`${folder}/sound.js`, 'utf8');
  check(!/^\s*import\s/m.test(door), 'sound.js brings other scripts in before the title');
  for (const file of ['main.js', ...readdirSync(`${folder}/parts`).map((name) => `parts/${name}`)]) {
    check(!/from '\.\.?\/(soundmix|samples|sound-picks|sound-takes|soundscene|soundmusic|music-takes)\.js'/.test(readFileSync(`${folder}/${file}`, 'utf8')), `${file} brings the mix in before the title`);
  }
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
  const rentDays = new Set();
  let robot = null;
  let before = null;
  const look = () => {
    if (!robot || !robot.view || !robot.view.clock) return;
    const now = sceneOf({ view: robot.view, spot: 'table', open: '', still: false });
    if (now.phase === 'awake' && now.rentDay) rentDays.add(robot.view.clock.day);
    for (const name of names(before, now)) heard.push(name === 'RentPaid' ? `RentPaid ${robot.view.summary.day}` : name);
    before = now;
  };
  robot = new Robot((line) => { look(); return raw(line); }, { style: 'Careful', seed: 3, days: 15, reopen: [] });
  robot.play();
  look();
  same(heard.filter((name) => name.startsWith('RentPaid')), ['RentPaid 7', 'RentPaid 14'], 'rent');
  same([...rentDays], [7, 14], 'the days with the music of rent day');
  same(heard.filter((name) => name === 'LightsOut').length, 15, 'nights');
  check(heard.includes('Offer'), 'nobody haggled in two weeks');
});

console.log(failed ? `${failed} of the sound tests failed.` : 'The sounds are all there.');
process.exitCode = failed ? 1 : 0;
