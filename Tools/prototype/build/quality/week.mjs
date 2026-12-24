// Quality lines about sound (S1 to S7, X4), the first week (F3, F4, F6, P2), saying why (R3) and open bugs (R6).
// The sound tests' verdicts and numbers are read from what they print, so their limits are theirs, not copied here.

import { execFile } from 'node:child_process';
import { readFileSync, readdirSync } from 'node:fs';
import { join } from 'node:path';
import { goTo, newRun, playUntil } from './stages.mjs';

const SEEDS = [7, 11, 23]; // three runs, so one lucky or unlucky week doesn't decide
const FIRST_SALE_S = 240; // F3: "inside 4 minutes"
const DEAD_AIR_S = 30, OPENING_S = 600; // F4: "never 30 seconds in the first ten minutes"
const DUCK_DB = [6, 9], DUCK_DOWN_MS = 100, DUCK_BACK_MS = 500, SLACK_MS = 50; // S5, the line's numbers, and two samples of slack
const SILENT = 0.001; // a level this low can't be heard (-60 dB)
const SAME_PITCH = 1.005; // S3: takes closer than this can't be told apart by ear
const NEAR_PX = 120; // R3, "next to the thing": the page gives no number, so about three rows of text

const names = (list, most = 3) => list.slice(0, most).join(', ') + (list.length > most ? ` and ${list.length - most} more` : '');
const answer = (pass, said) => ({ pass, said: said.length > 259 ? `${said.slice(0, 256)}...` : said });
const verdict = (faults, pass, said) => (faults.length ? answer(false, `${faults.join('; ')}.`) : answer(pass, said));

// Work that several lines share is done once for each lab.
const kept = new WeakMap();
function once(lab, key, work) {
  if (!kept.has(lab)) kept.set(lab, {});
  return (kept.get(lab)[key] ??= work());
}
async function withPhone(lab, options, body) {
  const phone = await lab.phone(options);
  try { return await body(phone); } finally { await phone.close(); }
}

// ---- The two sound checks, run as the programs they are

// Left running, neither keeps the score waiting: it is stopped when the score is done.
const script = (repo, name, folder) => new Promise((done) => {
  const child = execFile(process.execPath, [join(repo, 'Tools/prototype/build', name), folder], { cwd: repo, maxBuffer: 1 << 24 }, (error, out, err) => done(`${out}\n${err}`));
  for (const part of [child, child.stdout, child.stderr]) part.unref();
  const stop = () => child.kill();
  process.once('exit', stop);
  child.once('exit', () => process.off('exit', stop));
});
const soundTest = ({ lab, folder, repo }) => once(lab, 'test', () => script(repo, 'sound.test.mjs', folder));
const soundCheck = ({ lab, folder, repo }) => once(lab, 'check', () => script(repo, 'sound-check.mjs', folder));
// A line of sound.test ("  ok    what") or of sound-check ("OK    what: said"). Null when it isn't printed.
function printed(out, what) {
  const found = out.match(new RegExp(`^\\s*(ok|OK|FAIL)\\s+([^:\\n]*${what}[^:\\n]*)(?::\\s*(.*))?$`, 'm'));
  return found && { ok: found[1] !== 'FAIL', said: found[3] ?? '' };
}
const missing = (file, what) => answer(null, `Not measured: ${file} printed no line about ${what}.`);

// ---- An ear inside the page: what is playing, from which file, and how loud it reaches the speaker

const EARS = `(() => {
  const urls = new WeakMap(), files = new WeakMap(), starts = [], media = new Set();
  const now = performance.now.bind(performance);
  let skipped = 0;
  performance.now = () => now() + skipped;
  const read = Response.prototype.arrayBuffer;
  Response.prototype.arrayBuffer = async function () { const data = await read.call(this); urls.set(data, this.url); return data; };
  const decode = BaseAudioContext.prototype.decodeAudioData;
  BaseAudioContext.prototype.decodeAudioData = function (data, done, fail) {
    const url = urls.get(data), tag = (buffer) => { files.set(buffer, url || ''); window.__ears.decoded += 1; return buffer; };
    return decode.call(this, data, (buffer) => done && done(buffer), fail).then(tag);
  };
  const connect = AudioNode.prototype.connect;
  AudioNode.prototype.connect = function (to, ...rest) { (this.__to ??= new Set()).add(to); return connect.call(this, to, ...rest); };
  const fromElement = AudioContext.prototype.createMediaElementSource;
  AudioContext.prototype.createMediaElementSource = function (element) { return (element.__node = fromElement.call(this, element)); };
  const play = HTMLMediaElement.prototype.play;
  HTMLMediaElement.prototype.play = function () { media.add(this); return play.call(this); };
  const start = AudioBufferSourceNode.prototype.start;
  AudioBufferSourceNode.prototype.start = function (when, offset, long) {
    const one = { node: this, rate: this.playbackRate.value, offset, done: false };
    starts.push(one);
    this.addEventListener('ended', () => { one.done = true; });
    return start.call(this, when, offset, long);
  };
  // Every gain on the way to the speaker, multiplied.
  const level = (node, seen = new Set()) => {
    if (node instanceof AudioDestinationNode) return 1;
    if (seen.has(node)) return 0;
    seen.add(node);
    let most = 0;
    for (const next of node.__to || []) most = Math.max(most, level(next, seen));
    seen.delete(node);
    return most * (node instanceof GainNode ? node.gain.value : 1);
  };
  window.__ears = {
    decoded: 0, starts,
    skip: (seconds) => { skipped += seconds * 1000; }, // the page's own clock runs on at once
    file: (buffer) => (files.get(buffer) || '').split('/').slice(-2).join('/'),
    playing: () => [
      ...starts.filter((s) => !s.done && s.node.context.state !== 'closed')
        .map((s) => ({ file: window.__ears.file(s.node.buffer), loop: s.node.loop, level: level(s.node) })),
      ...[...media].filter((m) => !m.paused).map((m) => ({ file: (m.currentSrc || m.src).split('/').slice(-2).join('/'), loop: m.loop,
        level: m.muted ? 0 : m.volume * (m.__node ? level(m.__node) : 1) })),
    ],
  };
})();`;

// A new run with the sound awake: a finger on a bare bit of wall, and time for the files to arrive.
async function startSound(phone, seed = SEEDS[0]) {
  await newRun(phone, { seed });
  await phone.tap({ x: 8, y: 300 });
  await phone.until(async () => window.__ears.decoded >= Object.keys((await import('./sound-takes.js')).TAKES).length, 8000).catch(() => {});
  await phone.wait(500);
}

// ---- S3: what is heard often, at which pitch

// A machine beeps the same every time, on purpose (web/sound-picks.js says so), so it may keep one pitch.
const MACHINES = ['ScaleBeep'];

async function samePitch(phone, sameRatio) {
  return phone.run(async (sameRatio, machines) => {
    const { TAKES } = await import('./sound-takes.js');
    const often = Object.keys(TAKES).filter((name) => TAKES[name].takes >= 4);
    const heard = Object.fromEntries(often.map((name) => [name, []]));
    for (let round = 0; round < 3; round += 1) {
      for (const name of often) {
        const from = __ears.starts.length;
        fa.game.sound(name);
        const one = __ears.starts.slice(from).find((s) => __ears.file(s.node.buffer).endsWith(`/${TAKES[name].file}`));
        if (one) heard[name].push(one);
      }
      await new Promise((done) => setTimeout(done, 450)); // longer than any sound's own shortest gap
    }
    // The loudest pitch of each take in the file, tried in steps of 1 in 200.
    const peak = (data, rate, from, long) => {
      let loud = from;
      for (let i = from; i < from + long; i += 1) if (Math.abs(data[i]) > Math.abs(data[loud])) loud = i;
      const cut = data.subarray(Math.max(from, loud - 512), Math.min(from + long, loud + 7680));
      let best = 0, at = 0;
      for (let hz = 150; hz < 6000; hz *= 1.005) {
        let re = 0, im = 0;
        for (let i = 0, turn = (2 * Math.PI * hz) / rate; i < cut.length; i += 1) { re += cut[i] * Math.cos(turn * i); im += cut[i] * Math.sin(turn * i); }
        if (re * re + im * im > best) { best = re * re + im * im; at = hz; }
      }
      return at;
    };
    const flat = [], unheard = [];
    for (const name of often) {
      if (!heard[name].length) { unheard.push(name); continue; }
      if (new Set(heard[name].map((s) => s.rate.toFixed(4))).size > 1) continue; // the page itself changes its pitch
      const { buffer } = heard[name][0].node, { takes, every } = TAKES[name], rate = buffer.sampleRate;
      const pitches = Array.from({ length: takes }, (_, i) => peak(buffer.getChannelData(0), rate, Math.floor(i * every * rate), Math.floor(Math.min(every, buffer.duration - i * every) * rate)));
      if (Math.max(...pitches) / Math.min(...pitches) < sameRatio && !machines.includes(name)) flat.push(name);
    }
    return { often: often.length, flat, unheard };
  }, sameRatio, MACHINES);
}

// ---- S4: the loop that is loudest in each place

const PLACES = [['table', 'table', /fridge|refrigerator/i], ['door', 'door', /hall|corridor/i], ['bed', 'window', /street|window|traffic|city|outside/i], ['closet', 'closet', /lamp|hum/i]];
const beds = ({ lab }) => withPhone(lab, { init: EARS }, async (phone) => {
  await startSound(phone);
  await phone.run(() => fa.game.openCloset());
  const found = [];
  for (const [spot, called, wanted] of PLACES) {
    await goTo(phone, spot);
    await phone.wait(1800); // the beds glide from one level to the next
    const loops = (await phone.run(() => __ears.playing())).filter((s) => s.loop && !/(^|\/)music\//.test(s.file) && s.level > SILENT).sort((a, b) => b.level - a.level);
    found.push({ called, wanted, file: loops[0]?.file.split('/').pop().replace(/\.\w+$/, '') ?? '' });
  }
  return found;
});

// ---- S5: music

const MUSIC = /(^|\/)music\//;
const LONGEST_QUIET = 160; // seconds
const music = (phone) => phone.run(() => __ears.playing()).then((all) => all.filter((s) => /(^|\/)music\//.test(s.file) && s.level > SILENT));
// Music comes in spells with quiet between them (web/soundmusic.js), so the longest quiet is skipped
// and then it gets a few seconds to load, start and fade in.
async function musicNow(phone) {
  for (let turn = 0; turn < 3; turn += 1) {
    if (!(await music(phone)).length) await phone.run((seconds) => __ears.skip(seconds), LONGEST_QUIET);
    for (const end = Date.now() + 5000; Date.now() < end; await phone.wait(200)) {
      if ((await music(phone)).length) { await phone.wait(2500); return (await music(phone)).map((s) => s.file); }
    }
  }
  return [];
}
// Plays the clock on until the page's view passes `when`.
const clockTo = (phone, when) => phone.run(async (when) => {
  const there = { night: (v) => v.clock.night, rent: (v) => v.rent.daysUntil <= 0 && !v.clock.night }[when];
  for (let i = 0; i < 20000 && !(fa.view.phase === 'awake' && there(fa.view)); i += 1) {
    if (fa.view.phase === 'summary') fa.game.send('wake'); else if (fa.view.phase === 'evicted') break; else fa.take(fa.core.tick(1000));
    if (i % 200 === 199) await new Promise((done) => setTimeout(done, 0));
  }
  return fa.view.phase === 'awake' && there(fa.view);
}, when);
// What the music does when a knock or a buzz comes: how far down, how fast, and how long to get back.
const duck = (phone, cue) => phone.run(async (cue) => {
  const now = () => Math.max(0, ...__ears.playing().filter((s) => /(^|\/)music\//.test(s.file)).map((s) => s.level));
  const before = now(), seen = [], from = performance.now();
  fa.take({ ok: true, cues: [cue], changed: [] });
  while (performance.now() - from < 3500) { seen.push([performance.now() - from, now()]); await new Promise((done) => setTimeout(done, 15)); }
  const low = Math.min(...seen.map((s) => s[1])), bottom = seen.filter((s) => s[1] <= low * 1.122); // within 1 dB of the lowest
  const last = bottom[bottom.length - 1][0], back = seen.find((s) => s[0] > last && s[1] >= before * 0.891); // within 1 dB of before
  return { db: 20 * Math.log10(before / Math.max(low, 1e-6)), down: bottom[0][0], back: back ? back[0] - last : null };
}, cue);

async function musicFaults({ lab, folder }) {
  let files = [];
  try { files = readdirSync(join(folder, 'music')).filter((name) => /\.(mp3|ogg|m4a|wav)$/i.test(name)); } catch { /* no folder */ }
  if (!files.length) return ['No music in the game: the built folder has no music/ with sound files in it'];
  const faults = [];
  await withPhone(lab, { init: EARS, open: false }, async (phone) => {
    const asked = () => phone.asked.slice(from), from = phone.asked.length;
    await phone.open();
    await phone.wait(4000);
    if (asked().some((path) => MUSIC.test(path))) faults.push('music is fetched before the title is left');
    await startSound(phone);
    const tracks = { day: await musicNow(phone) };
    const order = asked(), first = order.findIndex((path) => MUSIC.test(path));
    if (first >= 0 && order.slice(first).some((path) => /\/sounds\//.test(path))) faults.push('sounds are still loading after the music, so it does not load last');
    if (tracks.day.length) {
      for (const [what, cue] of [['a knock', { cue: 'Knock', knock: 'Knock_Lenny' }], ['a buzz', { cue: 'PhoneBuzz' }]]) {
        const got = await duck(phone, cue);
        const ok = got.db >= DUCK_DB[0] && got.db <= DUCK_DB[1] && got.down <= DUCK_DOWN_MS + SLACK_MS && got.back !== null && got.back <= DUCK_BACK_MS + SLACK_MS;
        if (!ok) faults.push(`under ${what} it drops ${got.db.toFixed(0)} dB in ${got.down.toFixed(0)} ms, back ${got.back === null ? 'never' : `in ${got.back.toFixed(0)} ms`}`);
        await phone.wait(500);
      }
    }
    for (const when of ['night', 'rent']) {
      const there = await clockTo(phone, when);
      await phone.wait(6000); // the piece before it fades out first
      tracks[when] = there ? await musicNow(phone) : [];
    }
    const none = Object.entries(tracks).filter(([, list]) => !list.length).map(([when]) => (when === 'rent' ? 'on rent day' : `by ${when}`));
    if (none.length) faults.push(`none plays ${none.join(' or ')}`);
    else if (new Set(Object.values(tracks).map(String)).size < 3) faults.push('day, night and rent day do not each have their own music');
    const off = await phone.run(async () => {
      const row = (await import('./settings.js')).ROWS.find((r) => /music/i.test(`${r.key} ${r.name}`));
      if (row) fa.game.settings.set(row.key, typeof row.fallback === 'number' ? 0 : false);
      return Boolean(row);
    });
    await phone.wait(1000);
    if (!off) faults.push('Settings has no Music switch');
    else if ((await music(phone)).length) faults.push('it still plays with the Music switch off');
  });
  const saving = `Object.defineProperty(Navigator.prototype, 'connection', { get: () => ({ saveData: true, addEventListener() {} }) });`;
  await withPhone(lab, { init: EARS + saving }, async (phone) => {
    const from = phone.asked.length;
    await startSound(phone);
    await musicNow(phone);
    if (phone.asked.slice(from).some((path) => MUSIC.test(path))) faults.push('it is fetched on a phone that is saving data');
  });
  return faults;
}

// ---- F3, F4, F6, P2: the robot's weeks

const week = (lab, only) => once(lab, `week ${only}`, () => Promise.all(SEEDS.map((seed) => withPhone(lab, {}, async (phone) => {
  await newRun(phone, { seed });
  // The strip never says when to cut, and the robot cuts all the same: a strip-only player's cut is refused.
  if (only) await phone.run(() => {
    const send = fa.game.send;
    fa.game.send = (line) => (line === 'cut' ? { ok: false } : send(line));
  });
  const told = await playUntil(phone, 'never', { days: 7, only });
  return { seed, ...told };
}))));

// F4. "Nothing to do": the strip asks for no touch (it has no place to point at). "Nothing to watch": the clock
// brings no text, knock, voice, cash or change in the plant. The longest such stretch of clock time is dead air.
const quiet = (lab, seed) => withPhone(lab, {}, async (phone) => {
  await newRun(phone, { seed });
  await phone.run(async (end) => {
    const { nextGoal } = await import('./goals.js');
    const watch = ['PhoneBuzz', 'Knock', 'Say', 'Cash', 'Sprout', 'Stage', 'PotDrips'];
    const take = fa.take;
    const seen = window.__quiet = { ms: 0, since: 0, worst: 0, during: '', day: 1, key: '' };
    fa.take = (reply) => {
      take(reply);
      if (seen.ms >= end) return;
      seen.ms += 250;
      const goal = nextGoal({ view: fa.view, rules: fa.core.rules, core: fa.core, page: fa.page });
      if (goal.spot || (reply.cues || []).some((c) => watch.includes(c.cue))) { seen.since = seen.ms; return; }
      if (seen.ms - seen.since > seen.worst) Object.assign(seen, { worst: seen.ms - seen.since, during: goal.text, day: fa.view.clock.day });
    };
  }, OPENING_S * 1000);
  await playUntil(phone, 'never', { days: 3 });
  return phone.run(() => window.__quiet);
});

const TOOLS = { soil: 'the soil', seed: 'the seeds', pour: 'the can', lamp: 'the lamp', size: 'the scale', cut: 'the scissors', trim: 'the scissors', accept: 'the phone', price: 'the price page', offer: 'the door', count: 'the jar', clear: 'clearing' };
// What is new on each of days 1 to 7: a person, a tool, a stage of the plant, a screen or a sticker.
function newThings(events) {
  const seen = new Set(), days = Array.from({ length: 7 }, () => []);
  for (const e of events) {
    let what = { person: e.what, caller: e.what, stage: e.what === 'Dead' ? null : `stage ${e.what}`, screen: e.what, sticker: `sticker ${e.what}`, did: TOOLS[e.what] }[e.kind];
    if (!what || seen.has(what)) continue;
    seen.add(what);
    if (e.day <= 7) days[e.day - 1].push(what);
  }
  return days;
}

// ---- R3: what says no, and why

// Codes no button of an unbroken page can bring on: the page only offers what exists, in its own moment.
const BROKEN_PAGE = ['BadNumber', 'BadTables', 'Unknown', 'NotForSeat', 'NotInRoom', 'NotStarted', 'NotAwake', 'NotAsleep', 'NotDead', 'NotNaming',
  'NoStash', 'NoSuchGrab', 'NoSuchSize', 'NoSuchThread', 'NoSuchTray'];
const LATE_PRESS = ['NotHaggling', 'NotTrimming']; // only a press that lands as its moment ends
const OWN_WORDS = ['NameRefused']; // the naming card says the game's own line for it

function coreCodes(repo) {
  const dir = join(repo, 'Tools/prototype/core');
  const source = readdirSync(dir).filter((name) => name.endsWith('.cpp')).map((name) => readFileSync(join(dir, name), 'utf8')).join('\n');
  const found = new Set([...source.matchAll(/Refuse\("(\w+)"\)/g)].map((m) => m[1]));
  // Also the reasons handed back instead: the WhyNot checks, the sticker book, a save, a seat.
  for (const [, body] of source.matchAll(/::(?:WhyNot\w+|KeepBook|Resume\w*)\([^)]*\)[^{;]*\{([\s\S]*?)\n\t\}/g)) for (const [, code] of body.matchAll(/(?:return|\?|:|=)\s*"([A-Z]\w+)"/g)) found.add(code);
  for (const [, code] of source.matchAll(/(?:Why|OutWhy) = [^;]*?"([A-Z]\w+)"/g)) found.add(code);
  return [...found].sort();
}

// Presses one greyed thing or button and finds the words that answer it: how far off, or null for none.
async function pressNo(phone, selector, hold = 40) {
  await phone.run(() => { document.getElementById('toast').hidden = true; });
  const at = await phone.find(selector);
  if (!at) return undefined;
  await phone.tap(selector, hold);
  await phone.wait(250);
  return phone.run((selector, box) => {
    const thing = document.querySelector(selector);
    const reason = (thing?.getAttribute('aria-label') || '').split('. ').slice(1).join('. ');
    const words = [...document.querySelectorAll('.chip.blocked, #toast, [data-at="refusal"]')]
      .filter((e) => e.textContent.trim() && !e.hidden && (!e.matches('.chip') || !reason || e.textContent === reason));
    if (thing) words.push(...thing.querySelectorAll('small'));
    const gaps = words.map((e) => e.getBoundingClientRect()).filter((r) => r.width && r.right > 0 && r.left < innerWidth && r.bottom > 0 && r.top < innerHeight)
      .map((r) => Math.hypot(Math.max(0, r.left - box.x - box.width, box.x - r.right), Math.max(0, r.top - box.y - box.height, box.y - r.bottom)));
    return gaps.length ? Math.round(Math.min(...gaps)) : null;
  }, selector, at.box);
}

async function noes(lab) {
  const got = []; // { what, gap }
  const press = async (phone, what, selector, hold) => { const gap = await pressNo(phone, selector, hold); if (gap !== undefined) got.push({ what, gap }); };
  await withPhone(lab, {}, async (phone) => {
    await newRun(phone, { seed: SEEDS[0] });
    await phone.tap('[data-thing="closet-door"]');
    await phone.wait(900);
    await press(phone, 'the empty pot', '[data-thing="pot"][aria-disabled="true"]');
    await phone.tap('[data-thing="seeds"]');
    await phone.wait(300);
    await press(phone, 'seeds into no soil', '[data-thing="pot"][aria-disabled="true"]');
    await goTo(phone, 'table');
    await press(phone, 'the scale with nothing to weigh', '[data-thing="scale"][aria-disabled="true"]');
    await playUntil(phone, 'accepted');
    await goTo(phone, 'table');
    await phone.tap('[data-thing="scale"]');
    await phone.wait(800);
    await press(phone, 'Take back from an empty pan', '[data-at="take"][aria-disabled="true"]');
    await press(phone, 'Seal on an empty pan', '[data-at="seal"][aria-disabled="true"]', 900);
    // A bag too small for the order, offered at the door.
    await phone.run(() => {
      fa.game.send('size Gram');
      for (let i = 0; i < 40 && fa.view.scale.reading < 0.95; i += 1) fa.game.send('add crumb');
      fa.game.send('seal');
    });
    await playUntil(phone, 'caller').catch(() => {});
    await goTo(phone, 'door');
    await press(phone, 'the door with empty hands', '[data-thing="gap"][aria-disabled="true"]');
    const held = await phone.run(() => { const bag = fa.view.bags.find((b) => b.size === 'Gram'); if (bag) fa.game.pickUp(`bag:${bag.number}`); return Boolean(bag); });
    await phone.wait(400);
    if (held) await press(phone, 'a bag too small', '[data-thing="gap"]');
  });
  // A price nobody pays: the caller's own words are the reason.
  await withPhone(lab, {}, async (phone) => {
    await newRun(phone, { seed: SEEDS[0] });
    await phone.run(() => fa.game.send('price 100000'));
    await playUntil(phone, 'caller');
    await goTo(phone, 'door');
    await phone.run(() => { fa.game.pickUp(`bag:${fa.view.bags[0].number}`); });
    await phone.wait(400);
    await phone.tap('[data-thing="gap"]');
    await phone.wait(600);
    const [gone, said] = await phone.run(() => [!fa.view.door.caller, Boolean(document.querySelector('.caption.speech'))]);
    if (gone) got.push({ what: 'a price refused', gap: said ? 0 : null });
  });
  return got;
}

// ---- The lines

export const measures = {
  S1: async (ctx) => {
    soundCheck(ctx); // over a minute: started now, read by S2, S6 and S7 at the end
    const out = await soundTest(ctx);
    const actions = printed(out, 'every action has a sound'), asked = printed(out, 'every sound the page asks for');
    if (!actions || !asked) return missing('sound.test.mjs', 'every action having a sound');
    const { PICKS, GRABS } = await import(join(ctx.folder, 'sound-picks.js'));
    const code = readdirSync(ctx.folder).filter((name) => name.endsWith('.js') && !/^sound-(picks|takes)/.test(name)).map((name) => readFileSync(join(ctx.folder, name), 'utf8')).join('\n');
    const never = Object.keys(PICKS).filter((name) => !Object.values(GRABS).includes(name) && !new RegExp(`['"\`]${name}['"\`]`).test(code));
    const faults = [];
    if (!actions.ok) faults.push('sound.test.mjs: an action has lost its sound or a file');
    if (!asked.ok) faults.push('sound.test.mjs: the page asks for a sound that does not exist');
    if (never.length) faults.push(`${never.length} never played by the page: ${names(never)}`);
    return verdict(faults, true, `Every action in sound.test.mjs's list has a sound and a file, and all ${Object.keys(PICKS).length} sounds are asked for by the page.`);
  },

  S3: async (ctx) => {
    const out = await soundTest(ctx);
    const four = printed(out, 'has four takes'), twice = printed(out, 'never plays twice running');
    if (!four || !twice) return missing('sound.test.mjs', 'four takes or no repeats');
    const pitch = await withPhone(ctx.lab, { init: EARS }, async (phone) => { await startSound(phone); return samePitch(phone, SAME_PITCH); });
    const faults = [];
    if (!four.ok) faults.push('a sound you hear often has fewer than 4 takes');
    if (!twice.ok) faults.push('a take plays twice running');
    if (pitch.flat.length) faults.push(`${pitch.flat.length} of ${pitch.often} often-heard sounds ${pitch.flat.length === 1 ? 'plays' : 'play'} at one pitch every time: ${names(pitch.flat)}`);
    if (!faults.length && pitch.unheard.length) return answer(null, `Takes and repeats are fine; could not hear ${names(pitch.unheard)} to check its pitch.`);
    return verdict(faults, true, `${pitch.often} often-heard sounds have 4 takes, never twice running, and each changes pitch, all but the scale's beep, which is a machine's.`);
  },

  S4: async (ctx) => {
    const found = await beds(ctx);
    const list = found.map((p) => `${p.called} ${p.file || 'nothing'}`).join(', ');
    const different = new Set(found.map((p) => p.file).filter(Boolean)).size;
    if (different < 4) return answer(false, `${different} sound bed${different === 1 ? '' : 's'} for 4 places. Loudest: ${list}.`);
    const named = found.every((p) => p.wanted.test(p.file));
    return answer(named ? true : null, named ? `Each place has its own bed: ${list}.` : `Four different beds (${list}). Whether they sound like fridge, hall, street and lamp needs ears.`);
  },

  S5: async (ctx) => verdict(await musicFaults(ctx), true, 'Music for day, night and rent day; it ducks, loads last, has a switch and is skipped when saving data.'),

  X4: async ({ lab }) => withPhone(lab, { init: 'window.__soundLog = [];' }, async (phone) => {
    await newRun(phone, { seed: SEEDS[0] });
    await phone.tap({ x: 8, y: 300 }); // the sound comes with the first touch
    await phone.wait(3000);
    await phone.run(() => {
      fa.game.settings.set('SoundCaptions', true);
      const host = document.getElementById('captions'), add = host.appendChild.bind(host);
      const log = window.__log = [];
      host.appendChild = (node) => { if (node.classList.contains('sound')) log.push({ words: node.textContent }); return add(node); };
      window.__soundLog.push = (name) => log.push({ name, shown: [...host.querySelectorAll('.sound')].map((n) => n.textContent) });
    });
    await playUntil(phone, 'never', { days: 1 });
    await phone.wait(1500);
    const log = await phone.run(() => window.__log);
    const MATTER = { PhoneBuzz: 'a text', Knock: 'a knock', Sprout: 'the seedling', Grow: 'the plant growing', PotDrips: 'the water drip', Cash: 'cash', RentPaid: 'rent paid' };
    const taken = new Set(), words = {}, heard = new Set(), silent = new Set();
    log.forEach((one, i) => {
      if (!one.name) return;
      heard.add(one.name);
      // The words come just after their sound, or just before. The same words still up count too.
      const at = [i + 1, i - 1].find((j) => log[j]?.words && !taken.has(j));
      if (at !== undefined) { taken.add(at); words[one.name] = log[at].words; return; }
      if (MATTER[one.name] && !one.shown.includes(words[one.name])) silent.add(one.name);
    });
    const got = Object.keys(MATTER).filter((name) => heard.has(name));
    if (silent.size) return answer(false, `Captions on, day 1: no words for ${[...silent].map((name) => `${MATTER[name]} (${name})`).join(', ')}.`);
    return answer(null, `Captions on, day 1: ${got.map((name) => MATTER[name]).join(', ') || 'no sounds that matter'} had words. A person has to say which other sounds matter.`);
  }),

  F3: async ({ lab }) => {
    const times = (await week(lab, false)).map((run) => run.events.find((e) => e.kind === 'money' && e.what === 'first sale'));
    if (times.some((e) => !e)) return answer(false, `The robot had no sale in a week in ${times.filter((e) => !e).length} of ${times.length} runs.`);
    const s = times.map((e) => e.seconds), mins = (n) => (n / 60).toFixed(1);
    const said = `First sale after ${mins(Math.min(...s))} to ${mins(Math.max(...s))} minutes of clock time in ${s.length} runs, against 4. The robot's taps take no time.`;
    return answer(Math.max(...s) <= FIRST_SALE_S, said);
  },

  F4: async ({ lab }) => {
    const worst = (await Promise.all(SEEDS.map((seed) => quiet(lab, seed)))).reduce((a, b) => (b.worst > a.worst ? b : a));
    const s = Math.round(worst.worst / 1000);
    const where = worst.during ? ` (day ${worst.day}, "${worst.during}")` : '';
    return answer(s < DEAD_AIR_S, `Longest stretch with no tap asked and nothing new to see: ${s} s${where}, against ${DEAD_AIR_S}.`);
  },

  F6: async ({ lab }) => {
    const runs = await week(lab, true);
    const dead = runs.filter((run) => run.dead);
    if (dead.length) return answer(false, `Doing only what the strip says, the plant dies in ${dead.length} of ${runs.length} runs, on day ${[...new Set(dead.map((run) => run.day))].join(' and ')}.`);
    const short = runs.filter((run) => run.day < 7);
    if (short.length) return answer(null, `The plant lived, but ${short.length} of ${runs.length} runs stopped before day 7.`);
    return answer(true, `Doing only what the strip says, the plant is alive after 7 days in all ${runs.length} runs.`);
  },

  P2: async ({ lab }) => {
    const runs = (await week(lab, false)).map((run) => ({ ...run, days: newThings(run.events) }));
    const empty = [1, 2, 3, 4, 5, 6, 7].filter((day) => runs.some((run) => !run.days[day - 1].length));
    const counts = runs[0].days.map((list) => list.length).join(', ');
    if (empty.length) return answer(false, `Nothing new on day ${empty.join(', ')}. New things on days 1 to 7: ${counts}.`);
    return answer(true, `Every day of week one brings something new. New things on days 1 to 7: ${counts}.`);
  },

  R3: async ({ lab, repo }) => {
    const codes = coreCodes(repo);
    if (!codes.length) return answer(null, 'Not measured: no refusal codes found in the core.');
    const worded = await withPhone(lab, {}, (phone) => phone.run(async (codes) => { const { reasonText } = await import('./words.js'); return codes.filter((code) => reasonText(code)); }, codes));
    const silent = codes.filter((code) => !worded.includes(code) && ![...BROKEN_PAGE, ...LATE_PRESS, ...OWN_WORDS].includes(code));
    const got = await noes(lab);
    const mute = got.filter((n) => n.gap === null).map((n) => n.what), far = got.filter((n) => n.gap > NEAR_PX);
    const faults = [];
    if (silent.length) faults.push(`No words for ${names(silent)}`);
    if (mute.length) faults.push(`Nothing is said for ${names(mute)}`);
    if (far.length) faults.push(`Words land far off: ${names(far.map((n) => `${n.what} (${n.gap} px)`), 2)}`);
    const late = LATE_PRESS.filter((code) => codes.includes(code) && !worded.includes(code));
    return verdict(faults, null, `${got.length} refusals tried all showed why, close by. No words, met only by a late press: ${late.join(', ') || 'none'}. A person has to try the rest.`);
  },

  R6: async ({ repo }) => {
    const dir = join(repo, 'docs/bug-hunt/bugs');
    const open = readdirSync(dir).filter((name) => name.endsWith('.md')).map((name) => [name.slice(0, -3), readFileSync(join(dir, name), 'utf8')])
      .filter(([, text]) => !/^Fixed:/m.test(text)).map(([name, text]) => ({ name, where: text.match(/^Where:\s*(.*?)\s*$/m)?.[1] ?? '' }));
    const page = open.filter((bug) => bug.where === 'browser prototype');
    const behind = open.filter((bug) => ['game rules', 'saves', 'art and sound'].includes(bug.where));
    if (page.length) return answer(false, `${page.length} open in the browser version (${names(page.map((b) => b.name), 2)}), and ${behind.length} more in rules, saves or art.`);
    if (behind.length) return answer(null, `None open in the browser version. ${behind.length} open in rules, saves or art: a person has to say whether a player sees them.`);
    return answer(true, 'No open bug in the browser version, the rules, saves, art or sound.');
  },

  // Last, so the check of a minute of play has the others' time to run in.
  S2: async (ctx) => {
    const line = printed(await soundCheck(ctx), 'Bare tones');
    // Also every script, for what the minute didn't reach. (A picture's createBuffer() takes nothing; a sound's does.)
    const tones = readdirSync(ctx.folder, { recursive: true }).filter((name) => /\.js$/.test(name))
      .filter((name) => /createOscillator|new OscillatorNode|createBuffer\([^)]/.test(readFileSync(join(ctx.folder, name), 'utf8')));
    if (line && !line.ok) return answer(false, `Bare tones: ${line.said}`);
    if (tones.length) return answer(null, `${names(tones)} can make a sound in code; none played in the minute. Somebody has to hear it.`);
    if (!line) return missing('sound-check.mjs', 'bare tones');
    return answer(true, 'No script in the game makes a tone, and a minute of play started no oscillator.');
  },

  S6: async (ctx) => {
    const out = await soundCheck(ctx);
    const loud = printed(out, 'Loudness of the minute'), peak = printed(out, 'Highest true peak'), files = printed(out, '\\b[Ff]iles?\\b');
    if (!loud || !peak) return missing('sound-check.mjs', 'loudness or peak');
    const said = `Minute: ${loud.said} Peak: ${peak.said}`;
    if (!loud.ok || !peak.ok || (files && !files.ok)) return answer(false, files && !files.ok ? `${said} Files: ${files.said}` : said);
    return answer(files ? true : null, files ? `${said} Files: ${files.said}` : `${said} Not checked: sound-check.mjs prints nothing about each file's loudness.`);
  },

  S7: async (ctx) => {
    const out = await soundCheck(ctx);
    const away = printed(out, 'Putting the phone away'), back = printed(out, 'Coming back');
    const faults = [];
    if (away && !away.ok) faults.push('leaving does not fade the sound out');
    if (back && !back.ok) faults.push('coming back does not fade it in');
    if (/before the first touch/.test(out)) faults.push('sound plays before the first touch');
    await withPhone(ctx.lab, { init: EARS }, async (phone) => {
      await phone.wait(3000);
      const early = await phone.run(() => __ears.starts.length);
      await phone.tap('[data-act="new"]');
      await phone.wait(2500);
      if (early) faults.push('sound plays before the first touch');
      else if (!(await phone.run(() => __ears.starts.length))) faults.push('the first touch brings no sound');
      const mutes = await phone.run(async () => {
        const rows = (await import('./settings.js')).ROWS.filter((r) => /mute/i.test(r.key));
        fa.game.openCloset();
        if (rows.length === 1) fa.game.settings.set(rows[0].key, true);
        return rows.length;
      });
      await phone.wait(500);
      await phone.run(() => fa.game.sound('Knock'));
      if (mutes !== 1) faults.push(`Settings has ${mutes} mute switches, not one`);
      else if ((await phone.run(() => __ears.playing())).some((s) => s.level > SILENT)) faults.push('Mute leaves something sounding');
    });
    if (!faults.length && (!away || !back)) return missing('sound-check.mjs', 'fading out or back in');
    return verdict([...new Set(faults)], null, 'Starts at the first touch, fades out and back, one Mute silences all. Needs a real phone: whether your own music carries on.');
  },
};
