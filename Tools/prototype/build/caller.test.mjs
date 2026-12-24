// The people at the door of the browser game: what they do and when (web/callerscript.js), and whether
// every picture that takes is on their sheets (web/pictures/). No browser and no game core needed, so
// it runs on the source folder as well as the built one.
//
// What it can't check is how they look: that takes a browser and eyes.
//
// Usage: node caller.test.mjs [web folder]

import { existsSync, readFileSync } from 'node:fs';
import { pathToFileURL } from 'node:url';
import { resolve } from 'node:path';

const folder = resolve(process.argv[2] || 'Tools/prototype/web');
const load = async (name) => (await import(pathToFileURL(`${folder}/${name}`)));
const { BLINKS, HOME, PEOPLE, TALKS, acts, goodbye, haggle, idle, mouths, turnToYou, walkOff, walkUp } = await load('callerscript.js');
const names = Object.keys(PEOPLE);
const lists = Object.fromEntries(await Promise.all(names.map(async (who) => [who, (await load(`pictures/${PEOPLE[who].file}.js`)).default])));

const check = (true_, what) => { if (!true_) throw new Error(what); };
const length = (steps) => steps.reduce((sum, { ms }) => sum + ms, 0);
const HOWS = [['Sold', ''], ['Sold', 'light'], ['WalkedAway', ''], ['GaveUp', '']];
const HALF_GAP = 53;   // the gap is 106 scene units wide, and x is counted from its middle

// Every small habit somebody has, over the whole range of the dice.
function* idles(who, home) {
  for (let a = 0; a < 1; a += 0.02) {
    for (const b of [0, 0.3, 0.49, 0.51, 0.99]) {
      const dice = [a, b];
      yield idle(who, () => dice.shift() ?? 0, home);
    }
  }
}
const everything = (who) => [turnToYou(), walkUp(), walkOff(), haggle(), ...HOWS.map(([how, bag]) => goodbye(who, how, bag)), ...HOME.flatMap((home) => [...idles(who, home)])];

// How wide and high a WebP picture is, from its first bytes. Null for one kept in Git LFS that was never fetched.
function webpSize(path) {
  const bytes = readFileSync(path);
  if (bytes.toString('latin1', 8, 16) !== 'WEBPVP8X') return null;
  return [1 + bytes.readUIntLE(24, 3), 1 + bytes.readUIntLE(27, 3)];
}

const tests = {
  'everything they do has its pictures'() {
    for (const who of names) {
      const { head, body, walk, neck } = lists[who];
      for (const picture of ['rest', 'in1', 'in2']) check(body.parts[picture], `${who} can't breathe without the body picture "${picture}"`);
      for (const step of everything(who).flat()) {
        if (step.head) check(head.parts[step.head], `${who} has no head picture "${step.head}"`);
        if (step.body) check(body.parts[step.body] && neck[step.body], `${who} has no body picture "${step.body}", or it doesn't say where the neck is`);
        if (step.walk) check(walk.parts[step.walk], `${who} has no walking picture "${step.walk}"`);
      }
      for (const face of [...Object.values(TALKS).flatMap(Object.values), ...Object.values(BLINKS).flat(), ...HOME]) check(head.parts[face], `${who} has no head picture "${face}"`);
    }
  },

  'every picture is on its sheet, and the sheet is the size its list says'() {
    for (const who of names) {
      for (const layer of ['head', 'body', 'walk']) {
        const { file, size, parts } = lists[who][layer];
        check(size[0] <= 2048 && size[1] <= 4096, `${file} is ${size.join(' by ')}: more than some phones can hold as one picture`);
        for (const [name, { at, size: [wide, high], per, stands }] of Object.entries(parts)) {
          check(at[0] >= 0 && at[1] >= 0 && at[0] + wide <= size[0] && at[1] + high <= size[1], `${file}: "${name}" runs off the sheet`);
          check(per > 0 && stands.every(Number.isFinite), `${file}: "${name}" says where it stands`);
          if (layer !== 'head') check(Math.abs(stands[1] + high / per) < 8, `${file}: the feet of "${name}" are ${(stands[1] + high / per).toFixed(1)} units off the floor`);
        }
        const path = `${folder}/pictures/${file}`;
        check(existsSync(path), `${file} isn't in pictures/`);
        const real = webpSize(path);
        if (real) check(String(real) === String(size), `${file} is ${real.join(' by ')}, and its list says ${size.join(' by ')}: pack it again`);
      }
    }
  },

  'they end up facing you, or out of sight'() {
    for (const who of names) {
      for (const steps of [turnToYou(), walkUp()]) {
        const end = steps.at(-1);
        check(end.body === 'rest' && end.head === 'rest' && end.x === 0, `${who} arrives and faces you, in the middle of the gap`);
      }
      const { walk } = lists[who];
      for (const [how, bag] of HOWS) {
        const end = goodbye(who, how, bag).at(-1);
        check(end.walk && end.x + walk.parts[end.walk].stands[0] > HALF_GAP, `${who} is still in the gap at the end of "${how}": at ${end.x}, from ${walk.parts[end.walk]?.stands[0]}`);
      }
      const from = walkUp()[0];
      check(from.x + walk.parts[from.walk].stands[0] > HALF_GAP, `${who} comes down the hallway from out of sight`);
      for (const home of HOME) for (const steps of idles(who, home)) check(steps.at(-1).head === home && (steps.findLast((s) => s.body)?.body ?? 'rest') === 'rest', `${who} goes back to waiting after every habit`);
    }
  },

  'the face says what they think of the bag'() {
    for (const who of names) {
      const faces = (how, bag) => goodbye(who, how, bag).map(({ head }) => head).filter(Boolean).join(' ');
      const bodies = (how, bag) => goodbye(who, how, bag).map(({ body }) => body).filter(Boolean).join(' ');
      check(/pleased/.test(faces('Sold', '')) && !/letdown/.test(faces('Sold', '')), `${who} is pleased with a good bag`);
      check(/letdown/.test(faces('Sold', 'light')) && !/pleased/.test(faces('Sold', 'light')), `${who} is let down by a light bag`);
      check(/reach.*have.*tuck/.test(bodies('Sold', 'light')), `${who} takes a light bag all the same`);
      check(/letdown/.test(faces('WalkedAway', '')) && !/reach|have/.test(bodies('WalkedAway', '')), `${who} leaves without a bag when there's no deal`);
    }
  },

  'with no deal they stay until they have said why'() {
    for (const who of names) {
      const steps = goodbye(who, 'WalkedAway', '');
      const why = steps.findIndex((step) => step.hear);
      check(why >= 0 && steps[why].key && steps.slice(0, why + 1).every((step) => !step.walk && !step.body), `${who} stands there, facing you, while they say it`);
      check(TALKS[steps[why].head], `${who}: the face they say it with can move its mouth`);
      check(steps.slice(why + 1).some((step) => step.walk), `${who} goes afterwards`);
      for (const [how, bag] of HOWS) if (how !== 'WalkedAway') check(!goodbye(who, how, bag).some((step) => step.hear), `${who} doesn't hang about after "${how}"`);
    }
  },

  'nobody keeps you waiting'() {
    for (const who of names) {
      const { pace, breath, blink, every } = PEOPLE[who];
      for (const [how, bag] of HOWS) check(length(goodbye(who, how, bag)) * pace < 5000, `${who} takes ${length(goodbye(who, how, bag)) * pace} ms to leave (${how})`);
      check(length(turnToYou()) * pace < 1200, `${who} faces you within about a second`);
      // docs/browser/mobile-quality.md, M2: anybody on screen breathes, blinks or shifts at least every 5 seconds.
      check(breath / 2 < 5 && blink[1] < 7 && every[1] < 7, `${who} stands still for too long`);
      check(blink[0] < blink[1] && every[0] < every[1], `${who}: the least comes before the most`);
    }
  },

  'with less movement asked for, the story is still told'() {
    for (const who of names) {
      const key = (steps) => steps.filter((step) => step.key).map(({ body, head }) => `${body ?? ''} ${head ?? ''}`).join(', ');
      check(key(turnToYou()) === 'rest rest', `${who} is simply there`);
      check(/reach3.*have3.*pleased2/.test(key(goodbye(who, 'Sold', ''))), `${who}: takes it, looks, is pleased`);
      check(/reach3.*have3.*letdown2.*slump/.test(key(goodbye(who, 'Sold', 'light'))), `${who}: takes it, looks, is let down`);
      check(/letdown2/.test(key(goodbye(who, 'WalkedAway', ''))) && /ask/.test(key(haggle())), `${who}: no deal, and a price to think about`);
    }
  },

  'a mouth follows the words'() {
    const line = "Money in an envelope. I wrote DRUGS on it. $70, in hindsight.";
    const beats = mouths(line);
    check(beats.every(([shape, ms]) => ['', 'ah', 'oh', 'ee'].includes(shape) && ms > 0), 'only shapes there are pictures of');
    check(beats.at(-1)[0] === '', 'it shuts at the end');
    const spoken = beats.reduce((sum, [, ms]) => sum + ms, 0);
    check(spoken > 2500 && spoken < 6500, `a line of ${line.length} letters is said in ${spoken} ms`);
    for (const odd of ['', '...', '£9', 'Hm.', undefined]) mouths(odd);
    check(mouths('').length === 0, 'no words, no moving mouth');
  },

  'what just happened reaches the right person'() {
    const say = (row, where = 'door') => ({ cue: 'Say', where, line: { row, speaker: row.split('_')[0] } });
    const left = (customer, how) => ({ cue: 'CallerLeft', customer, how });
    check(JSON.stringify(acts([{ cue: 'Cash', cents: 1 }, say('Lenny_Thanks_01'), say('Lenny_LightBag_02'), left('Lenny', 'Sold'), left('Kai', 'WalkedAway')]))
      === JSON.stringify([{ do: 'goodbye', who: 'Lenny', how: 'Sold', bag: 'light', lines: 2 }, { do: 'goodbye', who: 'Kai', how: 'WalkedAway', bag: '', lines: 0 }]), 'a light bag belongs to whoever left with it');
    check(acts([say('Kai_BudWeak_01'), say('Nadia_DoorHello_01'), say('Kai_TooExpensive_01'), say('Kai_Waiting_01', 'phone'), left('Kai', 'WalkedAway')])[0].lines === 2, 'they wait for their own lines at the door, not for a text or for somebody else');
    check(acts([say('Kai_LightBag_01', 'phone'), left('Kai', 'Sold')])[0].bag === '', "a text about a light bag isn't said at the door");
    check(acts([]).length === 0 && acts([{ cue: 'Say' }]).length === 0, 'nothing happened');
  },
};

let failed = 0;
for (const [name, test] of Object.entries(tests)) {
  try { test(); console.log(`  ✓ ${name}`); } catch (error) { failed += 1; console.log(`  ✗ ${name}: ${error.message}`); }
}
if (failed) { console.log(`\n${failed} of ${Object.keys(tests).length} failed.`); process.exit(1); }
console.log(`\nAll ${Object.keys(tests).length} tests of the people at the door passed.`);
