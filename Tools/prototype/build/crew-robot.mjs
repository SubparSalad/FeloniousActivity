// A robot's week played as a crew of three, written down line by line, for tests that ask
// whether two games given the same lines stay the same (samegame.test.mjs).
//
// The robot of robot.mjs plays as it does alone. Here its lines go out under changing seats
// ("as 2 pour 250"), the other two get in its way with lines of their own, many of them
// refused, and now and then the third player leaves and comes back. What comes out is the
// list a room would keep: every line that went to the rules, in order, refused or not.
//
// Nothing here is random by the clock: the same week and seed give the same list.

import { createHash } from 'node:crypto';

import { Robot } from './robot.mjs';

// What a player does in the run. The rest (new, tick, rules, view…) is the host's own.
const PLAYER = new Set(['closet', 'look', 'soil', 'seed', 'feed', 'pour', 'lamp', 'cut', 'trim', 'clear', 'stash', 'phone', 'read', 'accept',
  'decline', 'price', 'tray', 'size', 'add', 'take', 'seal', 'name', 'suggest', 'door', 'offer', 'hold', 'middle', 'theirs', 'count', 'sleep',
  'wake', 'letgo', 'getup']);
// What the others do meanwhile. A calm crew mostly looks; a rough one grabs everything.
const CALM = ['look', 'phone', 'getup', 'count', 'lamp 30.5', 'lamp end', 'pour 120', 'pour end', 'letgo scale', 'closet', 'soil', 'seed', 'bogus'];
const ROUGH = [...CALM, 'pour 250', 'lamp 55', 'tray Stash', 'add pinch', 'take pinch', 'door open', 'door close', 'letgo door', 'cut',
  'stash', 'seal', 'size 0', 'hold', 'middle', 'theirs', 'trim 3 5'];

// Lines that only ask. They may be sent at any time, by anybody, and are in no room's list.
const QUESTIONS = new Set(['rules', 'view', 'save', 'log', 'state', 'truth']);
export const isQuestion = (line) => {
  const words = line.split(' ');
  return QUESTIONS.has(words[0]) || (words[0] === 'book' && (words.length < 2 || words[1] === 'of'));
};

export function dice(seed) {
  let state = seed >>> 0;
  return () => {
    state = (state + 0x6d2b79f5) >>> 0;
    let t = Math.imul(state ^ (state >>> 15), state | 1);
    t ^= t + Math.imul(t ^ (t >>> 7), t | 61);
    return ((t ^ (t >>> 14)) >>> 0) / 4294967296;
  };
}

// Plays the week on the given core and returns every line it was sent.
// week: a week of robot.mjs ({ style, seed, days, reopen: [] … }), with rough: true for a crew that fights over everything.
export function crewWeek(call, week) {
  const roll = dice(week.seed * 101);
  const lines = [];
  let unseen = []; // every answer since the robot last got one: it has to see what the others changed too
  const send = (line) => {
    lines.push(line);
    const answer = call(line);
    unseen.push(answer);
    return answer;
  };
  // One answer for the robot, holding everything that changed since its last line.
  const forRobot = (own) => {
    const replies = unseen.map((text) => JSON.parse(text)).filter((reply) => 'ok' in reply);
    unseen = [];
    const mine = JSON.parse(own);
    if (!('ok' in mine) || replies.length < 2) return own;
    const all = { ...mine, view: {}, cues: [] };
    for (const reply of replies) {
      Object.assign(all.view, reply.view);
      all.cues.push(...reply.cues);
    }
    return JSON.stringify(all);
  };
  let here = [1];
  const words = week.rough ? ROUGH : CALM;
  const often = week.rough ? 1 : 0.3;
  const another = () => here[1 + Math.floor(roll() * (here.length - 1))] ?? 1;
  const meddle = () => send(`as ${another()} ${words[Math.floor(roll() * words.length)]}`);

  const asCrew = (line) => {
    const verb = line.split(' ')[0];
    if (!PLAYER.has(verb)) {
      const answer = send(line);
      if (verb === 'new' && JSON.parse(answer).ok) {
        send('join 2');
        send('join 3');
        here = [1, 2, 3];
      }
      if (verb === 'tick' && here.length > 1 && roll() < 0.03 * often) meddle();
      if (verb === 'tick' && here.length > 1 && roll() < 0.002) {
        const gone = !here.includes(3);
        send(gone ? 'join 3' : 'leave 3');
        here = gone ? [1, 2, 3] : [1, 2];
      }
      return forRobot(answer);
    }
    if (here.length === 1) return forRobot(send(line));
    if (roll() < 0.12 * often) meddle();
    const who = roll() < (week.rough ? 0.25 : 0.1) ? another() : 1;
    const answer = send(`as ${who} ${line}`);
    // The night only comes when everybody lies down.
    if (verb === 'sleep') for (const seat of here) if (seat !== who) send(`as ${seat} sleep`);
    return forRobot(answer);
  };

  const robot = new Robot(asCrew, week);
  robot.play();
  return { lines, day: robot.view.clock?.day ?? 0, sales: robot.count.sales };
}

const mark = (text) => createHash('sha256').update(text).digest('hex').slice(0, 16);

// Everything the core can say about the game it holds, each as a short mark: the save, the
// sections a session log starts from, the hidden numbers, the whole view, the log and the book.
export const PARTS = ['save', 'state', 'truth', 'view', 'log', 'book'];
export const fingerprint = (call) => PARTS.map((part) => mark(call(part)));

// A list's clock steps cut into steps of 100 ms, as the friends page's host runs them. A jump of
// more than a minute, or one that doesn't divide, stays as it is.
export const stepped = (lines) => lines.flatMap((line) => {
  const ms = Number(/^tick (\d+)$/.exec(line)?.[1] ?? 0);
  return ms >= 100 && ms <= 60000 && ms % 100 === 0 ? Array(ms / 100).fill('tick 100') : [line];
});

// Steps that follow each other counted into one line, "ticks 100 37", as the room keeps them.
export function counted(lines) {
  const out = []; // [line, how many of the given lines it stands for]
  for (const line of lines) {
    const last = out.at(-1);
    if (line === 'tick 100' && last?.[0].startsWith('ticks 100 ')) {
      last[1] += 1;
      last[0] = `ticks 100 ${last[1]}`;
    } else out.push([line === 'tick 100' ? 'ticks 100 1' : line, 1]);
  }
  return out;
}

// Sends the lines and returns every answer, and the game's fingerprint at the end.
export function play(call, lines) {
  const answers = lines.map((line) => call(line));
  return { answers, print: fingerprint(call) };
}

// Which parts of two fingerprints differ: [] when the games are the same.
export const differing = (one, other) => PARTS.filter((part, index) => one[index] !== other[index]);
