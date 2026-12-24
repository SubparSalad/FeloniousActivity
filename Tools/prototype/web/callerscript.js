// What somebody at the door does, moment by moment: which picture of their head and body is up, for
// how long, and where they stand. No page and no pictures in here, only lists of steps, so a test can
// read them (Tools/prototype/build/caller.test.mjs). callerstage.js plays them.
//
// A step is { ms, body, head, walk, x, key, hear }. Left out means "as it was". `walk` shows the whole person
// turned, and a `body` or `head` after it brings them back to face you. `x` is how far they stand from
// the middle of the gap, in scene units. `key` marks the steps that tell the story: with Camera
// movement on Reduced only those are shown, one after the other, with nothing in between. A step marked
// `hear` lasts as long as they are still saying something, and never less than its `ms`.

// Everybody moves at their own pace. `every` is the wait between two small habits and `blink` between
// two blinks, both in seconds, from the least to the most. `idle` says what they do while they wait and
// how often. `breath` is one breath, in seconds. `reach` is how far they step over to take the bag.
// `back` shrinks somebody a little toward their feet, as if they stood a step further back: Winslow is
// taller than the gap.
export const PEOPLE = {
  Lenny: { file: 'lenny', pace: 1.15, every: [2.4, 4.6], blink: [2.2, 4.6], breath: 4.8, reach: 0,
    idle: [['hitch', 3], ['left', 2], ['right', 2], ['eyes', 2]] },
  Kai: { file: 'kai', pace: 0.85, every: [0.9, 2.4], blink: [1.6, 3.6], breath: 3.4, reach: 7,
    idle: [['phone', 5], ['left', 2], ['right', 3], ['eyes', 2]] },
  Nadia: { file: 'nadia', pace: 1, every: [3.2, 6], blink: [3.2, 6.4], breath: 5.4, reach: 7,
    idle: [['watch', 3], ['eyes', 4], ['right', 1]] },
  // The four who come after the first fortnight. Nothing sends them to the door yet (they are asleep in the
  // tables), so their pictures are never asked for.
  Opal: { file: 'opal', pace: 1, every: [2.2, 4.4], blink: [2.6, 5], breath: 4.4, reach: 7,
    idle: [['weigh', 3], ['left', 2], ['right', 2], ['eyes', 2]] },
  Winslow: { file: 'winslow', back: 0.97, pace: 1.1, every: [3.6, 6.4], blink: [3.6, 6.4], breath: 5.8, reach: 7,
    idle: [['gloves', 2], ['eyes', 3], ['left', 1]] },
  Midge: { file: 'midge', pace: 0.9, every: [1.6, 3.6], blink: [2, 4], breath: 3.8, reach: 7,
    idle: [['count', 3], ['left', 3], ['right', 3], ['eyes', 2]] },
  Dusty: { file: 'dusty', pace: 1.2, every: [2.6, 5.2], blink: [3, 6], breath: 5.2, reach: 7,
    idle: [['ceiling', 4], ['rub', 3], ['eyes', 2], ['left', 1], ['right', 1]] },
};

// ---- While they wait

const look = (side, hold) => [
  { head: `${side}1`, ms: 110 }, { head: `${side}2`, ms: 80 }, { head: `${side}3`, ms: 90 },
  { head: `${side}4`, ms: hold },
  { head: `${side}3`, ms: 100 }, { head: `${side}2`, ms: 80 }, { head: `${side}1`, ms: 100 }, { head: 'rest', ms: 80 },
];

// Their own habit goes up in steps, holds, and comes back the same way, eyes and all. `gaze` is which
// way their eyes go with it: `down` at what they hold, or `up` for Midge, at the door's top hinge, and for
// Dusty, at the ceiling.
const habit = (steps, hold, gaze = 'down') => {
  const up = Array.from({ length: steps }, (_, i) => ({ body: `habit${i + 1}`, head: `${gaze}${i + 1}`, ms: 130 }));
  const back = up.slice(0, -1).reverse();
  return [...up.slice(0, -1), { ...up[steps - 1], ms: hold }, ...back, { body: 'rest', head: 'rest', ms: 120 }];
};

const IDLE = {
  left: (more) => look('left', 700 + 1100 * more),
  right: (more) => look('right', 700 + 1100 * more),
  eyes: (more) => (more < 0.5 ? [{ head: 'eyes-left', ms: 500 + 1200 * more }] : [{ head: 'eyes-right', ms: 1200 * more }]).concat({ head: 'rest', ms: 80 }),
  hitch: (more) => habit(2, 380 + 300 * more),
  phone: (more) => habit(3, 700 + 1300 * more),
  watch: (more) => habit(3, 1100 + 700 * more),
  weigh: (more) => habit(3, 320 + 300 * more),
  gloves: (more) => habit(3, 900 + 900 * more),
  count: (more) => habit(3, 600 + 800 * more, 'up'),
  ceiling: (more) => habit(3, 1200 + 900 * more, 'up'),
  // Dusty takes hold of his other elbow and rubs it, looking down at it: up, down, up, and let go.
  rub: (more) => [
    { body: 'rub1', head: 'down1', ms: 150 }, { body: 'rub2', ms: 240 },
    { body: 'rub3', ms: 230 }, { body: 'rub2', ms: 220 }, { body: 'rub3', ms: 230 }, { body: 'rub2', ms: 250 + 450 * more },
    { body: 'rub1', head: 'rest', ms: 150 }, { body: 'rest', ms: 120 }, { head: 'rest', ms: 80 },
  ],
};

// The faces they wait with: the everyday one, and the one that wants an answer about the price.
export const HOME = ['rest', 'ask'];

// One small thing to do while waiting, and back to the face they had. `roll` gives numbers from 0 to 1.
export function idle(who, roll, home = 'rest') {
  const { idle: kinds } = PEOPLE[who];
  let left = roll() * kinds.reduce((sum, [, share]) => sum + share, 0);
  const [kind] = kinds.find(([, share]) => { left -= share; return left < 0; }) ?? kinds[0];
  return IDLE[kind](roll()).map((step) => (step.head === 'rest' ? { ...step, head: home } : step));
}

// ---- Coming and going

// They knocked, so they are there when the door opens: looking down the hallway, then at you.
export const turnToYou = () => [
  { walk: 'in5', x: 14, ms: 100 }, { walk: 'in6', x: 9, ms: 90 }, { walk: 'in7', x: 5, ms: 90 },
  { walk: 'in8', x: 3, ms: 90 }, { walk: 'in9', x: 1, ms: 90 }, { walk: 'in10', x: 0, ms: 90 },
  { body: 'rest', head: 'rest', x: 0, ms: 200, key: true },
];

// The door already stood open: they come down the hallway.
export const walkUp = () => [
  { walk: 'in1', x: 152, ms: 10 }, { walk: 'in2', x: 108, ms: 200 }, { walk: 'in3', x: 66, ms: 190 }, { walk: 'in4', x: 30, ms: 160 },
  ...turnToYou(),
];

export const walkOff = () => [
  { walk: 'out1', x: 0, ms: 80 }, { walk: 'out2', x: 2, ms: 80 }, { walk: 'out3', x: 6, ms: 85 }, { walk: 'out4', x: 13, ms: 90 },
  { walk: 'out5', x: 24, ms: 95 }, { walk: 'out6', x: 36, ms: 95 }, { walk: 'out7', x: 50, ms: 100 },
  { walk: 'out8', x: 74, ms: 160 }, { walk: 'out9', x: 100, ms: 160 }, { walk: 'out10', x: 126, ms: 160 },
];

// ---- Business

// They take the bag through the gap and look at it before they say what they think.
const take = (reach) => [
  { body: 'reach1', head: 'rest', x: reach * 0.4, ms: 130 }, { body: 'reach2', x: reach, ms: 120 }, { body: 'reach3', ms: 220, key: true },
  { body: 'have1', ms: 170 }, { body: 'have2', head: 'down1', x: reach * 0.6, ms: 140 },
  { body: 'have3', head: 'down2', x: 0, ms: 520, key: true },
];

const pleased = () => [
  { head: 'pleased1', ms: 130 }, { head: 'pleased2', ms: 480, key: true },
  { body: 'tuck', ms: 300 }, { body: 'rest', ms: 260 },
];
const letDown = () => [
  { head: 'letdown1', ms: 170 }, { head: 'letdown2', ms: 640, key: true },
  { body: 'tuck', ms: 300 }, { body: 'slump', ms: 460, key: true },
];

// The price they named isn't yours: they have looked the bag over and wait for your answer.
export const haggle = () => [
  { head: 'down1', ms: 130 }, { head: 'down2', ms: 560 }, { head: 'down1', ms: 110 }, { head: 'ask', ms: 200, key: true },
];

// How it ended (the core's words), and how they took the bag: 'light', or anything else for well.
export function goodbye(who, how, bag) {
  const { reach } = PEOPLE[who];
  if (how === 'Sold') return [...take(reach), ...(bag === 'light' ? letDown() : pleased()), ...walkOff()];
  // No deal, whoever said no: they stay where they are and say why, and only then slump and go.
  if (how === 'WalkedAway') return [{ head: 'letdown1', ms: 170 }, { head: 'letdown2', ms: 900, key: true, hear: true }, { body: 'slump', ms: 460, key: true }, ...walkOff()];
  return [{ head: 'letdown1', ms: 170 }, { head: 'letdown2', body: 'slump', ms: 900, key: true }, ...walkOff()];
}

// ---- Talking

// The faces a mouth can move in, and the pictures it moves through. With any other face up (looking
// down at the bag, say) the mouth waits.
export const TALKS = { rest: { ah: 'talk-ah', oh: 'talk-oh', ee: 'talk-ee' }, ask: { ah: 'ask-talk', oh: 'ask-talk' }, pleased2: { ah: 'pleased-talk', oh: 'pleased-talk' }, letdown2: { ah: 'letdown-talk', oh: 'letdown-talk' } };
// The faces that have a picture with the eyes shut.
export const BLINKS = { rest: ['blinkhalf', 'blink', 'blinkhalf'], ask: ['blink'], left4: ['left4-blink'], right4: ['right4-blink'] };

const SHAPES = { a: 'ah', o: 'oh', u: 'oh', e: 'ee', i: 'ee', y: 'ee' };

// A line as a mouth says it: [shape, ms] for each beat, '' for shut. One beat to a syllable, shut on
// the lips' own letters and between words, and a breath at each comma and stop.
export function mouths(text) {
  const beats = [];
  for (const piece of String(text).toLowerCase().match(/[a-z']+|\d+|[.,;:!?…]+/g) ?? []) {
    if (/^\d/.test(piece)) for (const digit of piece) beats.push([digit % 2 ? 'ah' : 'ee', 130], ['', 50]);
    else if (!/[a-z]/.test(piece)) beats.push(['', /^[,;:]/.test(piece) ? 170 : 320]);
    else {
      for (const part of piece.match(/[^aeiouy]*[aeiouy]+|[^aeiouy]+$/g) ?? []) {
        const vowel = part.match(/[aeiouy]/);
        if (/^[mbp]/.test(part)) beats.push(['', 50]);
        if (vowel) beats.push([SHAPES[vowel[0]], 120]);
      }
      beats.push(['', 55]);
    }
  }
  return beats;
}

// ---- What just happened, out of the core's cues

// The newest cues, oldest first, as things for the person at the door to do.
export function acts(cues) {
  const list = [];
  let bag = '';
  let lines = [];   // who said each thing at the door since the last one left
  for (const cue of cues) {
    if (cue.cue === 'Say' && cue.where === 'door') {
      if (/_LightBag/.test(cue.line?.row ?? '')) bag = 'light';
      lines.push(cue.line?.speaker);
    }
    if (cue.cue === 'CallerLeft') {
      list.push({ do: 'goodbye', who: cue.customer, how: cue.how, bag, lines: lines.filter((who) => who === cue.customer).length });
      bag = '';
      lines = [];
    }
  }
  return list;
}
