// The game's music (web/soundmusic.js), without a browser and without listening: which piece goes with
// which moment, when it starts and stops, and that nothing is fetched before it is needed. The browser's
// sound, its downloads and its clock are stand-ins, so an hour of play runs in a moment.
//
// Usage: node music.test.mjs <built web folder>

import { existsSync, readFileSync } from 'node:fs';
import { resolve } from 'node:path';
import { pathToFileURL } from 'node:url';

const folder = resolve(process.argv[2] || 'Saved/Prototype/web');
const get = (name) => import(pathToFileURL(`${folder}/${name}`));
const { pieceFor, createMusic } = await get('soundmusic.js');
const { MUSIC } = await get('music-takes.js');

let failed = 0;
async function test(what, body) {
  try { await body(); console.log(`  ok    ${what}`); } catch (error) { failed += 1; console.log(`  FAIL  ${what}\n        ${error.message}`); }
}
const check = (true_, what) => { if (!true_) throw new Error(what); };
const same = (got, want, what) => check(JSON.stringify(got) === JSON.stringify(want), `${what}: got ${JSON.stringify(got)}, wanted ${JSON.stringify(want)}`);
const near = (got, want, what, by = 0.3) => check(Math.abs(got - want) <= by, `${what}: got ${got}, wanted ${want}`);

// ---- The stand-ins

let time = 0;       // the fake clock, in seconds
let fetched = [];   // the files asked for, by name
let rates = [];     // the rates a decoder was asked for
let broken = false; // true: no connection
let decoded = [];   // every piece made ready, held only weakly by the test
const connection = { saveData: false };
Object.defineProperty(globalThis, 'navigator', { value: { connection }, configurable: true });

class Offline {
  constructor(channels, length, rate) { rates.push(rate); }
  decodeAudioData(data, done) { const buffer = { name: data.name }; decoded.push(buffer); done(buffer); }
}
globalThis.window = { OfflineAudioContext: Offline };
globalThis.fetch = async (url) => {
  const name = String(url).split('/music/')[1];
  fetched.push(name ?? String(url));
  if (broken) throw new Error('no connection');
  return { ok: true, arrayBuffer: async () => ({ name }) };
};

// A volume knob that remembers what it was told, so the test can ask how loud it is at any moment.
function param(audio) {
  let events = [];
  let base = 1;
  const at = (t) => {
    let value = base;
    let from = 0;
    for (const event of events) {
      if (event.t <= t) { value = event.v; from = event.t; continue; }
      if (event.ramp) value += (event.v - value) * ((t - from) / (event.t - from));
      break;
    }
    return value;
  };
  const add = (event) => { events.push(event); events.sort((a, b) => a.t - b.t); };
  return {
    at,
    get value() { return at(audio.currentTime); },
    set value(v) { base = v; },
    setValueAtTime(v, t) { add({ v, t }); },
    linearRampToValueAtTime(v, t) { add({ v, t, ramp: true }); },
    cancelScheduledValues(t) { events = events.filter((event) => event.t < t); },
  };
}

function makeAudio() {
  const made = [];
  const audio = {
    made,
    get currentTime() { return time; },
    createGain() { const node = { gain: null, connect: (to) => to }; node.gain = param(audio); return node; },
    createBufferSource() {
      const source = {
        startedAt: null, stopsAt: Infinity,
        connect(gain) { source.level = gain.gain; return gain; },
        start(when, offset) { source.startedAt = when; source.offset = offset; made.push(source); },
        stop(when) { source.stopsAt = when; },
      };
      return source;
    },
  };
  return audio;
}
const loud = (source, t = time) => (t >= source.stopsAt ? 0 : source.level.at(t));
const sounding = (audio) => audio.made.filter((source) => time < source.stopsAt);

const day = { phase: 'awake', hour: 10, rentDay: false, still: false };
const night = { ...day, hour: 23 };
const paused = { ...day, still: true };

// A game with fresh music. The dice always fall the same way: 0 is the shortest wait, 1 the longest.
function game(dice = 0) {
  time = 1000;
  fetched = [];
  rates = [];
  decoded = [];
  broken = false;
  connection.saveData = false;
  const music = createMusic({ takes: MUSIC, random: () => dice, clock: () => time });
  const self = {
    music,
    audio: makeAudio(),
    // The page draws four times a second for so long.
    async run(seconds, now = day) {
      for (let i = 0; i < Math.round(seconds * 4); i += 1) {
        time += 0.25;
        music.follow(now, self.audio, {});
        await new Promise(setImmediate);
      }
    },
    async until(what, now = day, most = 600) {
      const from = time;
      while (!what()) { check(time - from < most, 'it never happened'); await self.run(0.25, now); }
    },
    // To the start of the first spell.
    async started(now = day) { await self.until(() => self.audio.made.length, now); return self.audio.made[0]; },
  };
  return self;
}

// ---- Which piece

await test('each moment has its piece', () => {
  const at = (hour, more) => pieceFor({ ...day, hour, ...more });
  same([at(7), at(12), at(17.99)], ['day', 'day', 'day'], 'the day');
  same([at(18), at(21.9)], ['neighbor', 'neighbor'], 'the evening');
  same([at(22), at(24), at(0), at(6.99)], ['night', 'night', 'night', 'night'], 'the night');
  same([at(12, { rentDay: true }), at(23, { rentDay: true })], ['rent', 'rent'], 'rent day');
  same([at(12, { still: true }), at(12, { phase: 'title' }), at(12, { phase: 'summary', rentDay: true })], ['', '', ''], 'no music');
});

await test('every piece has its file, and the script uses no timers', () => {
  for (const name of ['day', 'night', 'rent', 'neighbor']) check(MUSIC[name] && existsSync(`${folder}/music/${MUSIC[name].file}`), `${name} has no file`);
  check(!/setTimeout|setInterval|requestAnimationFrame/.test(readFileSync(`${folder}/soundmusic.js`, 'utf8')), 'soundmusic.js uses a timer');
});

// ---- When it plays

for (const [dice, wait, rest] of [[0, 15, 60], [1, 30, 150]]) {
  await test(`the first spell waits ${wait} s, plays twice through, fades over 4 s, then ${rest} s of quiet`, async () => {
    const play = game(dice);
    const first = time + 0.25;
    await play.run(wait - 0.5);
    same(fetched, [], 'fetched before the first spell');
    const source = await play.started();
    near(source.startedAt - first, wait, 'the first spell', 0.6);
    same(fetched, ['day.mp3'], 'fetched');
    same([source.loop, source.loopStart, source.loopEnd, source.offset], [true, 0.1, 0.1 + MUSIC.day.loop, 0.1], 'the loop');
    const from = source.startedAt;
    const end = from + 2 * MUSIC.day.loop;
    check(loud(source, from) === 0 && loud(source, from + 1) < 1, 'it comes in all at once');
    near(loud(source, end - 0.1), 1, 'still full just before two rounds', 0.01);
    near(loud(source, end + 2), 0.5, 'half way through the fade', 0.01);
    near(loud(source, end + 4), 0, 'gone', 0.01);
    near(source.stopsAt, end + 4, 'the source ends', 0.1);
    await play.until(() => play.audio.made.length === 2);
    near(play.audio.made[1].startedAt - (end + 4), rest, 'the quiet', 0.6);
    same(fetched, ['day.mp3'], 'the piece it has is not fetched again');
  });
}

await test('another piece takes over: 4 s fade, a short gap, then a new spell', async () => {
  const play = game();
  const old = await play.started();
  await play.run(10);
  const changed = time + 0.25;
  await play.run(2.25, night);
  near(loud(old), 0.5, 'half way through the fade', 0.05);
  await play.until(() => play.audio.made.length === 2, night);
  const next = play.audio.made[1];
  check(next.startedAt - changed >= 4 && next.startedAt - changed <= 10, `the new one starts ${next.startedAt - changed} s after the change`);
  near(loud(old, next.startedAt), 0, 'the old one is gone', 0.01);
  same([next.buffer.name, next.offset], ['night.mp3', 0.1], 'the new one');
  same(fetched, ['day.mp3', 'night.mp3'], 'fetched');
});

await test('a pause card fades it in 0.6 s and holds its place, and it comes back softly', async () => {
  const play = game();
  const source = await play.started();
  await play.run(20);
  const heard = time + 0.25 - source.startedAt;
  await play.run(0.25, paused);
  const from = time;
  near(loud(source, from + 0.3), 0.5, 'half way', 0.05);
  near(loud(source, from + 0.6), 0, 'gone', 0.01);
  await play.run(500, paused);
  same(play.audio.made.length, 1, 'it played over the card');
  await play.run(0.25);
  const back = play.audio.made[1];
  check(back, 'it did not come back');
  near(back.offset - 0.1, heard, 'where it goes on', 0.01);
  check(loud(back, back.startedAt) === 0 && loud(back, back.startedAt + 1) < 1, 'it comes back all at once');
  near(back.stopsAt - back.startedAt, 2 * MUSIC.day.loop - heard + 4, 'the rest of the spell', 0.1);
});

await test('held past one round, it goes on inside the loop', async () => {
  const play = game();
  const source = await play.started();
  await play.run(MUSIC.day.loop + 5);
  const heard = time + 0.25 - source.startedAt;
  await play.run(5, paused);
  await play.run(0.25);
  near(play.audio.made[1].offset - 0.1, heard - MUSIC.day.loop, 'where it goes on', 0.01);
});

await test('a piece that changes over a card takes over after a short gap', async () => {
  const play = game();
  await play.started();
  await play.run(10);
  await play.run(30, { ...day, phase: 'summary' });
  const woke = time;
  await play.until(() => play.audio.made.length === 2, night);
  check(play.audio.made[1].startedAt - woke <= 4, 'a long wait for the new piece');
  same(play.audio.made[1].buffer.name, 'night.mp3', 'the piece');
});

await test('a card while the old piece is fading away hushes it in 0.6 s', async () => {
  const play = game();
  const old = await play.started();
  await play.run(10);
  await play.run(0.5, night);
  await play.run(0.25, paused);
  near(loud(old, time + 0.6), 0, 'gone', 0.01);
});

await test('left and come back: the nodes go, the piece and the place stay', async () => {
  const play = game();
  const source = await play.started();
  await play.run(20);
  const heard = time - source.startedAt;
  play.music.stop();
  check(source.stopsAt <= time + 0.3, 'it still plays after stop');
  time += 100;
  play.audio = makeAudio(); // the old AudioContext is closed
  await play.run(0.25);
  same(play.audio.made.length, 1, 'sources in the new AudioContext');
  near(play.audio.made[0].offset - 0.1, heard, 'where it goes on', 0.01);
  same([fetched.length, decoded.length], [1, 1], 'fetched and decoded');
});

await test('music is all that is fetched, one piece at a time, and only one is kept', async () => {
  const play = game();
  for (const now of [day, { ...day, hour: 19 }, night, { ...day, rentDay: true }, day]) await play.run(400, now);
  same(fetched, ['day.mp3', 'neighbor.mp3', 'night.mp3', 'rent.mp3', 'day.mp3'], 'fetched: a piece it let go is fetched again, so only one was kept');
  check(sounding(play.audio).length <= 1, 'two at once');
  for (const source of play.audio.made) check(source.buffer.name === decoded.find((buffer) => buffer === source.buffer)?.name, 'a buffer from nowhere');
  same(rates, [32000], 'one decoder');
});

await test('a browser that refuses 32000 gets 44100, also with the webkit prefix and only a callback', async () => {
  globalThis.window = { webkitOfflineAudioContext: class extends Offline {
    constructor(channels, length, rate) { super(channels, length, rate); if (rate < 44100) throw new Error('not supported'); }
  } };
  const play = game();
  await play.started();
  same(rates, [32000, 44100], 'rates');
  globalThis.window = { OfflineAudioContext: Offline };
});

await test('a file that does not arrive is silence, and is asked for again later', async () => {
  const play = game();
  broken = true;
  await play.run(100);
  same(play.audio.made.length, 0, 'sources');
  check(fetched.length > 1 && fetched.length <= 4, `asked ${fetched.length} times in 100 s`);
  broken = false;
  await play.started();
});

await test('a phone that saves data gets no music and downloads none', async () => {
  const play = game();
  connection.saveData = true;
  await play.run(600);
  play.music.stop();
  same([fetched, play.audio.made.length], [[], 0], 'fetched and sources');
});

console.log(failed ? `\n${failed} failed` : '\nall music checks passed');
process.exit(failed ? 1 : 0);
