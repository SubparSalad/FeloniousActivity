// Does every player's game match? (docs/research/same-game-audit.md)
//
// Friends share a run by all playing the same list of lines (docs/multiplayer.md). That
// only works when the same lines give the same game everywhere. A robot crew of three plays
// a few weeks here (crew-robot.mjs), and their lists are then played again under other
// conditions. Two games are "the same" when every answer matched and the save, the hidden
// numbers, the whole view, the session log and the sticker book match at the end.
//
// The last checks go through the friends page's own code (web/friends/member.js and room.js),
// wired together with no browser in between.
//
// There are two kinds of check:
//   - What must hold. One that doesn't fails this test.
//   - The gaps the audit found: ways two games drift apart today. Each is shown as "open"
//     and fails nothing, so the test stays green until somebody closes it. One that has
//     closed says so, and then belongs with the checks that must hold.
//
// Usage: node samegame.test.mjs <built web folder>

import { readFileSync } from 'node:fs';
import { join, resolve } from 'node:path';
import { pathToFileURL } from 'node:url';

import { counted, crewWeek, dice, differing, fingerprint, isQuestion, play, stepped } from './crew-robot.mjs';
import { open, Robot } from './robot.mjs';

const folder = resolve(process.argv[2] || 'Saved/Prototype/web');
const fresh = (build = 'sim.mjs', changes = null) => open(folder, build, changes); // as a page just opened

const WEEKS = [
  { style: 'Careful', seed: 21, days: 9, reopen: [] }, // a calm crew that sells
  { style: 'Clumsy', seed: 22, days: 7, reopen: [], cross: true, rough: true }, // everything pressed, by everybody
  // At the phone's pace, with somebody coming back after a real day away.
  { style: 'Greedy', seed: 24, days: 8, reopen: [], rough: true, pace: 'Phone', back: { 3: 'morning', 5: 'evening' } },
];

let failed = 0;
const must = (what, fine, detail = '') => {
  console.log(`  ${fine ? 'ok    ' : 'FAILED'}  ${what}${fine ? '' : `: ${detail}`}`);
  if (!fine) failed += 1;
};
const gap = (what, stillOpen, detail) => {
  console.log(`  ${stillOpen ? 'open  ' : 'closed'}  ${what}: ${stillOpen ? detail : 'no difference any more. Move this to the checks that must hold.'}`);
};
// Where two lists of answers first part, in words, or '' when they don't.
const parting = (answers, others, lines, from = 0) => {
  for (let index = from; index < lines.length; index += 1) {
    if (answers[index] !== others[index]) return `answer ${index + 1} of ${lines.length}, to "${lines[index].slice(0, 40)}"`;
  }
  return '';
};
// The same, with what differs at the end when no answer did.
const apart = (one, other, lines, from = 0) => {
  const parts = differing(one.print, other.print);
  return parting(one.answers, other.answers, lines, from) || (parts.length ? `the same answers, but another ${parts.join(', ')} at the end` : '');
};

// ---- The weeks, as the crew played them

const weeks = [];
for (const week of WEEKS) {
  const call = await fresh();
  const answers = [];
  const made = crewWeek((line) => {
    const answer = call(line);
    answers.push(answer);
    return answer;
  }, week);
  weeks.push({ name: `${week.style} ${week.seed}`, lines: made.lines, answers, print: fingerprint(call), day: made.day });
}
const count = weeks.reduce((sum, week) => sum + week.lines.length, 0);
console.log(`A crew of three played ${weeks.length} weeks (${weeks.map((week) => `${week.name}: ${week.lines.length} lines to day ${week.day}`).join(', ')}).`);

// ---- What must hold

console.log('The same list gives the same game:');
{
  let problem = '';
  for (const week of weeks) problem ||= apart(play(await fresh(), week.lines), week, week.lines);
  must(`played twice (${count} lines)`, !problem, problem);
}
{
  let problem = '';
  for (const week of weeks) problem ||= apart(play(await fresh('sim-js.mjs'), week.lines), week, week.lines);
  must('in WebAssembly and in the plain JavaScript build', !problem, problem);
}
{
  // A page that has had other runs before, alone and with friends. Its first answers hold
  // other parts of the view, because the page had drawn another game, so the answers count
  // from the moment the crew is in.
  let problem = '';
  for (const [index, week] of weeks.entries()) {
    const call = await fresh();
    call('rules');
    call('new 77 Before phone');
    for (const line of weeks[(index + 1) % weeks.length].lines) call(line);
    problem ||= apart(play(call, week.lines), week, week.lines, week.lines.indexOf('join 3') + 1);
  }
  must('on a page that played other runs before', !problem, problem);
}
{
  // view, save, book, log, state, truth and rules only ask: any device may send them at any time.
  const asks = ['view', 'save', 'book', 'log', 'state', 'truth', 'rules'];
  let problem = '';
  for (const week of weeks) {
    const call = await fresh();
    const roll = dice(week.lines.length);
    const answers = week.lines.map((line) => {
      if (roll() < 0.2) call(asks[Math.floor(roll() * asks.length)]);
      if (roll() < 0.02) {
        const { save } = JSON.parse(call('save'));
        if (save) call(`book of ${save}`);
      }
      return call(line);
    });
    problem ||= apart({ answers, print: fingerprint(call) }, week, week.lines);
  }
  must('with questions asked in between (view, save, book, log, state, truth, rules)', !problem, problem);
}
{
  // A device with another clock, other dice and another language. The rules may not look at any of them.
  const week = weeks[0];
  const kept = { now: Date.now, random: Math.random, timer: performance.now, bytes: crypto.getRandomValues, navigator: Object.getOwnPropertyDescriptor(globalThis, 'navigator') };
  let problem = '';
  for (const build of ['sim.mjs', 'sim-js.mjs']) {
    let asked = 0;
    try {
      Object.defineProperty(globalThis, 'navigator', { value: { language: 'de-DE', languages: ['de-DE', 'ar-EG'], userAgent: 'test' }, configurable: true });
      const call = await fresh(build);
      call('rules'); // the tables are read here, with this device's language
      Date.now = () => { asked += 1; return Date.UTC(2100, 0, 1); };
      Math.random = () => { asked += 1; return 0.999; };
      performance.now = () => { asked += 1; return 1e12; };
      crypto.getRandomValues = (array) => { asked += 1; return array.fill(7); };
      const there = play(call, week.lines);
      problem ||= apart(there, week, week.lines);
      if (asked > 0) problem ||= `${build} asked the device for the time or a random number ${asked} times`;
    } finally {
      Date.now = kept.now;
      Math.random = kept.random;
      performance.now = kept.timer;
      crypto.getRandomValues = kept.bytes;
      if (kept.navigator) Object.defineProperty(globalThis, 'navigator', kept.navigator);
      else delete globalThis.navigator;
    }
  }
  must('on a device with another clock, other dice and another language, which the rules never ask for', !problem, problem);
}
{
  // How a late joiner or a reloaded page can catch up without the list from the start: everybody,
  // the host too, plays the same "resume <save>" line and then the joins. A page that has only
  // just opened then matches a page that has been playing all along. The joins come after the
  // line, not before: a save at another pace starts with an empty room (see the gaps).
  let problem = '';
  for (const week of weeks) {
    for (const share of [0.3, 0.6]) {
      const at = Math.floor(week.lines.length * share);
      const playing = await fresh();
      for (const line of week.lines.slice(0, at)) playing(line);
      const here = JSON.parse(playing('view')).room.players;
      const { save } = JSON.parse(playing('save'));
      const joins = here.filter((seat) => seat !== 1).map((seat) => `join ${seat}`);
      const rest = [`resume ${save}`, ...joins, ...week.lines.slice(at)];
      problem ||= apart(play(await fresh(), rest), play(playing, rest), rest, joins.length + 1);
    }
  }
  must('after everybody plays the same "resume" line and the joins, for a page that joins late', !problem, problem);
}

// ---- What must hold: the list the friends page really makes

{
  // The room keeps clock steps counted together ("ticks 100 37"). That has to be the same game
  // as the steps one by one, at every point where the two can be compared.
  let problem = '';
  let most = 0;
  for (const week of weeks) {
    const [single, joined] = [await fresh(), await fresh()];
    const views = [{}, {}];
    const tell = (call, at, line) => Object.assign(views[at], JSON.parse(call(line)).view);
    const lines = stepped(week.lines);
    let done = 0;
    for (const [line, size] of counted(lines)) {
      for (const one of lines.slice(done, done + size)) tell(single, 0, one);
      tell(joined, 1, line);
      done += size;
      most = Math.max(most, size);
      if (size > 1 && !problem) {
        const [a, b] = [JSON.stringify(views[0], Object.keys(views[0]).sort()), JSON.stringify(views[1], Object.keys(views[0]).sort())];
        if (a !== b) problem = `another view after line ${done} of the ${week.name} week ("${line}")`;
        else if (single('view') !== joined('view')) problem = `another whole view after line ${done} of the ${week.name} week ("${line}")`;
        else if (single('save') !== joined('save')) problem = `another save after line ${done} of the ${week.name} week ("${line}")`;
      }
    }
    const parts = differing(fingerprint(single), fingerprint(joined));
    if (parts.length) problem ||= `another ${parts.join(', ')} at the end of the ${week.name} week`;
  }
  if (most < 2) problem ||= 'no two steps followed each other, so nothing was compared';
  must('with clock steps counted together ("ticks"), the views and saves match tick by tick', !problem, problem);
}

// A week alone, for a sticker book from an earlier run.
const alone = {};
{
  const call = await fresh();
  new Robot(call, { style: 'Careful', seed: 31, days: 5, reopen: [] }).play();
  alone.book = JSON.parse(call('book')).book;
}

const web = (name) => import(pathToFileURL(join(folder, name)));
const { loadCore } = await web('core.js');
const { createRoom } = await web('friends/room.js');
const { createMember } = await web('friends/member.js');

// A core as a page just opened has it, on a device whose storage holds this sticker book.
async function device(book = '') {
  if (!book) return loadCore();
  const kept = new Map([['felonious-prototype.book', book]]);
  const before = Object.getOwnPropertyDescriptor(globalThis, 'localStorage');
  Object.defineProperty(globalThis, 'localStorage', { configurable: true, value: {
    getItem: (key) => kept.get(key) ?? null,
    setItem: (key, value) => kept.set(key, String(value)),
    removeItem: (key) => kept.delete(key),
  } });
  try {
    return await loadCore();
  } finally {
    if (before) Object.defineProperty(globalThis, 'localStorage', before);
    else delete globalThis.localStorage;
  }
}

// A room with its host, and friends who come and go. Messages arrive at once.
async function friendsRoom(book = '') {
  let time = 0;
  const clock = { now: () => time, every: () => {} };
  const room = createRoom({ anyone: true, now: () => time });
  const players = new Map(); // seat → player
  const troubles = [];       // a game that differed and was played again, which would hide a drift
  const open = async (hosting, seat) => {
    const real = await device(hosting ? book : '');
    const page = { view: { phase: 'title' }, take(reply) { this.view = reply.view; }, game: { refuse() {}, close() {}, resume() { const reply = member.core.resume(); if (reply.ok) page.take(reply); } } };
    const member = createMember(real, () => page, { hosting, clock });
    const id = `id${seat}`;
    const player = { id, seat, real, member, core: member.core, page, held: null };
    member.connect({ send: (msg) => {
      if (msg.t === 'resync') troubles.push(`player ${seat} asked for the list again`);
      if (player.held) player.held.push(msg);
      else room.receive(id, msg);
    } });
    players.set(seat, player);
    room.join(id, { name: id, key: `key${seat}` }, member.onMessage);
    return player;
  };
  const host = await open(true, 1);
  return {
    host,
    players,
    troubles,
    join: (seat) => open(false, seat),
    leave(seat) {
      room.leave(players.get(seat).id);
      players.delete(seat);
    },
    // The host's clock. Every beat stays under the most a window catches up at once.
    tick(ms) {
      for (let left = ms; left > 0; left -= 50000) {
        time += Math.min(left, 50000);
        host.member.beat();
      }
    },
    // Everything a game can say of itself, friend against host. Asked right after a line of the
    // host's, when the room has been told of every step.
    differ(what) {
      const of = ({ real }) => ({ view: JSON.stringify(real.view(), Object.keys(real.view()).sort()), save: real.exportSave(), truth: JSON.stringify(real.truth()), log: real.log() });
      host.core.send('pour end'); // always listed, so steps held back go out with it
      const mine = of(host);
      for (const player of players.values()) {
        if (player === host) continue;
        const theirs = of(player);
        const parts = Object.keys(mine).filter((part) => mine[part] !== theirs[part]);
        if (parts.length) return `${what}: player ${player.seat} has another ${parts.join(', ')}`;
      }
      return '';
    },
  };
}

{
  // A refused line can still change a game (it ends a pour, say), so the room lists it too.
  // The crew's own lines, sent by the players they belong to.
  let problem = '';
  for (const week of weeks.slice(1)) {
    const room = await friendsRoom();
    let refused = 0;
    for (const [index, line] of week.lines.entries()) {
      const [verb, first, second] = line.split(' ');
      if (isQuestion(line)) continue;
      if (verb === 'new') room.host.core.newGame({ seed: Number(first), tester: second, phone: line.endsWith(' phone') });
      // A clumsy crew also sends nonsense steps: those go to the rules as they are.
      else if (verb === 'tick' && Number(first) > 0 && Number(first) <= 86400000) room.tick(Number(first));
      else if (verb === 'join') { if (!room.players.has(Number(first))) await room.join(Number(first)); }
      else if (verb === 'leave') room.leave(Number(first));
      else if (verb === 'as') {
        const player = room.players.get(Number(first));
        const reply = player?.core.send(line.split(' ').slice(2).join(' '));
        if (player === room.host && reply.ok === false) refused += 1;
        if (player && player !== room.host && JSON.parse(week.answers[index]).ok === false) refused += 1;
      } else room.host.core.send(line);
      if (index % 250 === 249) problem ||= room.differ(`${week.name} week, line ${index + 1}`);
      if (problem) break;
    }
    problem ||= room.differ(`${week.name} week, at the end`);
    if (!problem) {
      await room.join(room.players.has(3) ? 4 : 3);
      problem ||= room.differ(`${week.name} week, a page that joins at the end`);
    }
    problem ||= room.troubles[0] ?? '';
    if (!refused) problem ||= 'no line was refused, so nothing was shown';
  }
  must('in a friends room, with refused lines, players coming and going and a late joiner', !problem, problem);
}
{
  // What only one page knows has to be in the list: who is in the room after another "new",
  // also at another pace; the host's sticker book; and the Sandbox's numbers.
  const room = await friendsRoom(alone.book);
  const { host } = room;
  await room.join(2);
  const changes = Object.fromEntries(host.core.sliders.map(({ name, stops }) => [name, stops.at(-1)]));
  const runs = [['a first run', {}], ["another run at a phone's pace", { phone: true }], ['back at the PC pace', {}], ['a Sandbox run', { numbers: changes }]];
  let problem = '';
  for (const [what, options] of runs) {
    host.core.newGame({ seed: 5, tester: 'Crew', ...options });
    for (const line of ['closet', 'soil', 'seed']) host.core.send(line);
    room.players.get(2).core.send('pour 250');
    room.tick(20000);
    room.players.get(2).core.send('pour end');
    problem ||= room.differ(what);
    const seats = host.core.view().room?.players.join(' and ');
    if (seats !== '1 and 2') problem ||= `${what}: the room's players are ${seats}`;
    await room.join(3);
    problem ||= room.differ(`${what}, a page that joins late`);
    room.leave(3);
  }
  const list = host.member.log().entries.flatMap((entry) => entry.lines);
  if (!list.some((line) => line.restart && Object.keys(line.restart).length)) problem ||= "the Sandbox's numbers are not in the list";
  if (!list.includes('sandbox')) problem ||= '"sandbox" is not in the list';
  if (!list.some((line) => typeof line === 'string' && line.startsWith('book new '))) problem ||= "the host's sticker book is not in the list";
  problem ||= room.troubles[0] ?? '';
  must("in a friends room, over new runs at both paces, with the host's sticker book and the Sandbox's numbers", !problem, problem);
}
{
  // What a friend's page sends by itself (a tick, a look) is not played there until the host has.
  const room = await friendsRoom();
  room.host.core.newGame({ seed: 5, tester: 'Crew' });
  const two = await room.join(2);
  const before = JSON.stringify([two.real.truth(), two.real.view()]);
  two.held = [];
  two.core.tick(5000);
  for (const line of ['look', 'closet', 'back', 'wake']) two.core.send(line);
  const problem = JSON.stringify([two.real.truth(), two.real.view()]) === before ? '' : "the friend's own game changed before the host played the line";
  must("a friend's page plays nothing of its own", !problem, problem);
}
{
  // Another build of the game has other rules or tables: the room keeps it out.
  const room = createRoom({ anyone: true, now: () => 0 });
  const heard = [];
  room.join('a', { key: 'a', build: 'one' }, () => {});
  const same = room.join('b', { key: 'b', build: 'one' }, () => {});
  const other = room.join('c', { key: 'c', build: 'two' }, (msg) => heard.push(msg.t));
  must('a player with another build of the game is turned away', same === 2 && other === 0 && heard.includes('oldbuild'), `seats ${same} and ${other}, told "${heard}"`);
}

// ---- The gaps

console.log('Gaps the audit found (docs/research/same-game-audit.md):');
{
  // 4. A page that loads a save in the middle is not the page that kept playing.
  const week = weeks[0];
  const at = Math.floor(week.lines.length * 0.25);
  const playing = await fresh();
  for (const line of week.lines.slice(0, at)) playing(line);
  const here = JSON.parse(playing('view')).room.players;
  const loaded = await fresh();
  loaded('rules');
  for (const seat of here) if (seat !== 1) loaded(`join ${seat}`);
  loaded(`resume ${JSON.parse(playing('save')).save}`);
  const rest = week.lines.slice(at);
  const parts = differing(play(loaded, rest).print, play(playing, rest).print);
  gap('a page that starts from a save is not the page that kept playing', parts.length > 0, `loaded at line ${at} of the ${week.name} week, it ends with another ${parts.join(', ')}`);
}

{
  // 7. The list can't be made shorter by joining ticks, or re-cut: the log stamps what happened
  // with the real time of the tick it happened in.
  const week = weeks[0];
  const cut = week.lines.flatMap((line) => {
    const ms = /^tick (\d+)$/.exec(line)?.[1];
    return ms > 1 ? [`tick ${Math.floor(ms / 2)}`, `tick ${ms - Math.floor(ms / 2)}`] : [line];
  });
  const parts = differing(play(await fresh(), cut).print, week.print);
  gap('ticks cut differently are another game', parts.length > 0, `with every tick of the ${week.name} week cut in two it ends with another ${parts.join(', ')}`);
}

if (failed) {
  console.log(`${failed} of the same-game checks failed.`);
  process.exit(1);
}
console.log('The same list, the same game: all good.');
