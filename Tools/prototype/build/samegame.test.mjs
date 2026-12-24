// Does every player's game match? (docs/research/same-game-audit.md)
//
// Friends share a run by all playing the same list of lines (docs/multiplayer.md). That
// only works when the same lines give the same game everywhere. A robot crew of three plays
// a few weeks here (crew-robot.mjs), and their lists are then played again under other
// conditions. Two games are "the same" when every answer matched and the save, the hidden
// numbers, the whole view, the session log and the sticker book match at the end.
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

import { crewWeek, dice, differing, fingerprint, isQuestion, play } from './crew-robot.mjs';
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

// ---- The gaps

console.log('Gaps the audit found (docs/research/same-game-audit.md):');
{
  // 1. The room's list holds only the lines the rules accepted. A refused one can still end a
  // pour, free the scale or the door, and count as "this player is not idle".
  const week = weeks[2];
  const kept = week.lines.filter((line, index) => isQuestion(line) || JSON.parse(week.answers[index]).ok !== false);
  const parts = differing(play(await fresh(), kept).print, week.print);
  gap('a refused line still changes the game', parts.length > 0, `without its ${week.lines.length - kept.length} refused lines the ${week.name} week ends with another ${parts.join(', ')}`);
}
{
  // 2. A page that loads a save in the middle is not the page that kept playing.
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

// A week alone, for what only shows without friends in the list.
const alone = { lines: [] };
{
  const call = await fresh();
  new Robot((line) => {
    alone.lines.push(line);
    return call(line);
  }, { style: 'Careful', seed: 31, days: 5, reopen: [] }).play();
  alone.print = fingerprint(call);
  alone.book = JSON.parse(call('book')).book;
}
{
  // 3. "new" keeps who was in the room, unless the run changes pace: then the room starts
  // empty. So who is in after "new" depends on what the page played before, and a list has to
  // say its joins after every "new" and "resume".
  const call = await fresh();
  call('rules');
  call('new 1 Before');
  call('join 2');
  const parts = differing(play(call, alone.lines).print, alone.print);
  gap('"new" keeps who was in the room before', parts.length > 0, `a week alone on a page that had a friend ends with another ${parts.join(', ')}`);

  const room = async (before) => {
    const page = await fresh();
    for (const line of [...before, 'join 2', 'new 5 Crew phone']) page(line);
    return JSON.parse(page('view')).room?.players.join(' and ') ?? '1 alone';
  };
  const [fromPc, fromPhone] = [await room(['rules']), await room(['rules', 'new 1 Before phone'])];
  gap('a run at another pace starts with an empty room', fromPc !== fromPhone,
    `after "join 2" and "new … phone", a page just opened has player ${fromPc}, and one that played at the phone's pace before has players ${fromPhone}`);
}
{
  // 4. core.js gives every new run this device's own sticker book, past the page's send().
  const lines = alone.lines.flatMap((line) => (line.startsWith('new ') ? [line, `book new ${alone.book}`] : [line]));
  const parts = differing(play(await fresh(), lines).print, alone.print);
  gap("each device adds its own sticker book to the run", parts.length > 0, `with a book from an earlier run the same week ends with another ${parts.join(', ')}`);
}
{
  // 5. The Sandbox's numbers are written into the core's tables, and no line says so.
  const { createNumbers } = await import(pathToFileURL(join(folder, 'numbers.js')));
  const { sliders } = createNumbers((path) => readFileSync(new URL(`../../../${path}`, import.meta.url), 'utf8'));
  const changes = Object.fromEntries(sliders.map(({ name, stops }) => [name, stops.at(-1)]));
  const parts = differing(play(await fresh('sim.mjs', changes), alone.lines).print, alone.print);
  gap("the Sandbox's numbers are in no line", parts.length > 0, `with every slider at its far end the same lines end with another ${parts.join(', ')}`);
}
{
  // 6. The list can't be made shorter by joining ticks, or re-cut: the log stamps what happened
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
