// Feeding, by hand: read the leaves, measure a capful from the bottle, tip it
// into the watering can. The cap has one line. Nothing says how full it is, or
// whether the plant wants any: that's the player's call, and leaving the food
// out is just as good a choice.
//
// The page plays the hands and draws what it is given. The core only hears
// `feed <capfuls>`, where 1.00 is filled exactly to the line.
//
// Two ways of pouring (opts.variant):
//   A  hold the bottle and it pours, faster for the first second; drag the cap
//      onto the can.
//   B  drag the bottle towards the cap, and how far you tip it sets the flow;
//      swipe the cap over into the can.
// By keyboard: Tab to the bottle and hold Space (arrows tip it more or less in
// B), Tab to the cap and press Enter, Escape puts it down.
//
// The leaves are stand-in art, five or seven toothed leaflets to a leaf. Hunger
// pales the lowest ones first. Too much food browns and turns up the tips: a few
// at first, then more leaves and more of each.

// It draws its own leaves, buds and can: art.js needs words.js, which the
// try-out page doesn't carry.

const CAP_MOST = 1.5;          // the rim of the cap; anything more runs off
const EMPTY = 0.01;            // less than this in the cap is nothing
const CAP = { x: 172, floor: 182, width: 70, perCapful: 64 }; // the line is at 1.00
const MOUTH = [58, 52];        // the mouth of the bottle, standing
const HOLD_RATE = [0.2, 0.7];  // A: capfuls a second, at first and at most
const HOLD_RAMP_S = 1.2;       // A: how long until it's at its fastest
const DRIP = 0.04;             // A: what still runs out after you let go
const FLOW_FROM = 55;          // degrees of tilt where the food reaches the neck
const TILT_MOST = 112;
const TILT_PX = 150;           // B: how far the finger travels for a full tilt
const KEY_TILT = 86;           // B: how far a held key tips it
const SWIPE_PX = 80;           // B: how far the cap is swiped to go over
const CAN_AT = 232;            // A: let the cap go right of this and it tips in
const TIP_MS = 700;
const HELP = {                 // with the cap empty, and with something in it
  A: ['Hold the bottle to pour.', 'Drag the cap to the can.'],
  B: ['Drag the bottle over the cap.', 'Swipe the cap to the can.'],
};

const clamp = (v, lo, hi) => Math.max(lo, Math.min(hi, Number.isFinite(v) ? v : lo));
const clamp01 = (v) => clamp(v, 0, 1);
const f1 = (n) => n.toFixed(1);

function mix(from, to, t) {
  const rgb = (hex) => [1, 3, 5].map((i) => parseInt(hex.slice(i, i + 2), 16));
  const a = rgb(from);
  const b = rgb(to);
  return `#${a.map((v, i) => Math.round(v + (b[i] - v) * clamp01(t)).toString(16).padStart(2, '0')).join('')}`;
}

// The same small differences every time for the same plant.
function jitter(seed) {
  let s = (Math.abs(Math.trunc(seed || 0)) + 7) >>> 0;
  return () => {
    s = (Math.imul(s, 1664525) + 1013904223) >>> 0;
    return s / 4294967296;
  };
}

// ---- Leaves ----

// The leaflets of one leaf: degrees off the middle one, and length beside it.
const FANS = {
  3: [[0, 1], [44, 0.68]],
  5: [[0, 1], [36, 0.82], [80, 0.48]],
  7: [[0, 1], [30, 0.87], [61, 0.66], [101, 0.38]],
};

// The half width along a leaflet, 1 at its widest.
const swell = (t) => 3.72 * t ** 0.9 * (1 - t);

// One edge of a leaflet, base to tip, as [share of the length, share of the
// half width]: saw teeth, each reaching past the next notch, towards the tip.
function toothed(teeth) {
  const points = [[0, 0], [0.06, swell(0.06)]];
  const step = 0.76 / teeth;
  for (let i = 0; i < teeth; i += 1) {
    const at = 0.13 + i * step;
    points.push([at, swell(at) * 0.82], [at + step * 1.14, swell(at + step * 1.14) * 1.17]);
  }
  points.push([0.93, swell(0.93) * 0.8], [1, 0]);
  return points;
}

// The edge from `start` onwards, beginning exactly there.
function cut(points, start) {
  const i = points.findIndex(([t]) => t >= start);
  const [a, wa] = points[i - 1];
  const [b, wb] = points[i];
  return [[start, wa + (wb - wa) * ((start - a) / (b - a || 1))], ...points.slice(i)];
}

const stalkColour = (dead) => (dead ? '#6b5636' : '#6f8f50');

function colours({ pale, lush, dead }) {
  if (dead) return { fill: '#8d744a', edge: '#57452c', vein: '#b39b6d' };
  const green = mix('#5b9b46', '#2f6d2d', lush * 0.8);
  const fill = pale < 0.5 ? mix(green, '#a6bd55', pale * 2) : mix('#a6bd55', '#ddce5c', pale * 2 - 1);
  const edge = mix(mix('#356329', '#1f471e', lush * 0.8), '#8a8836', pale);
  return { fill, edge, vein: mix(fill, '#eaf5c8', 0.32) };
}

// One leaflet along +x from (0, 0). `burn` browns its end, with a yellow band
// before the brown, and turns it up: a shape that reads without colour.
function leaflet(length, burn, look, { teeth, veins, line }) {
  const half = length * 0.105;
  const burnt = burn > 0.015;
  const from = burnt ? 1 - (0.07 + 0.17 * burn) : 1; // where the brown starts
  const curl = burnt ? 0.06 + 0.13 * burn : 0;
  const halo = from - (0.085 - 0.03 * burn);
  const points = toothed(teeth);
  const bend = (t) => (burnt && t > halo ? ((t - halo) / (1 - halo)) ** 2 : 0);
  const at = (t, y) => `${f1(t * length - curl * length * 0.5 * bend(t))} ${f1(y - curl * length * bend(t))}`;
  // The leaflet from `start` to its tip, with a notch where a later part begins.
  const part = (start) => {
    const inside = start > 0 ? cut(points, start) : points;
    const upper = inside.map(([t, w]) => at(t, -w * half));
    const lower = inside.slice(0, -1).reverse().map(([t, w]) => at(t, w * half));
    return `M${upper.join('L')}L${lower.join('L')}${start > 0 ? `L${at(Math.min(0.99, start + 0.05), 0)}` : ''}Z`;
  };
  const { fill, edge, vein } = colours(look);
  let out = `<path d="${part(0)}" fill="${fill}" stroke="${edge}" stroke-width="${line}" stroke-linejoin="round"/>`;
  let ribs = `M0 0L${at(0.3, 0)}L${at(0.6, 0)}L${at(burnt ? halo : 0.9, 0)}`;
  if (veins) {
    for (let i = 3; i < points.length - 3; i += 2) {
      const [t, w] = points[i];
      if (t < halo) ribs += `M${at(Math.max(0.04, t - 0.14), 0)}L${at(t - 0.02, -w * half * 0.72)}M${at(Math.max(0.04, t - 0.14), 0)}L${at(t - 0.02, w * half * 0.72)}`;
    }
  }
  out += `<path d="${ribs}" fill="none" stroke="${vein}" stroke-width="${f1(line * 0.8)}" stroke-linecap="round"/>`;
  if (!burnt) return out;
  out += `<path d="${part(halo)}" fill="#e0c84a"/>`
    + `<path class="feed-burnt" d="${part(from)}" fill="#8d5524" stroke="#4a2a12" stroke-width="${line}" stroke-linejoin="round"/>`;
  return out;
}

// A whole leaf, its stalk ending at (0, 0) and the middle leaflet along +x. The
// middle tips burn first and the small outer ones last.
function fan(length, count, look, detail) {
  const rows = FANS[count];
  let out = '';
  for (let i = rows.length - 1; i >= 0; i -= 1) {
    const [angle, share] = rows[i];
    for (const side of angle ? [-1, 1] : [1]) {
      const burn = clamp01(look.burn - i * 0.07 - (side < 0 ? 0.02 : 0));
      out += `<g class="feed-leaflet" transform="rotate(${side * angle})">${leaflet(length * share, burn, look, detail)}</g>`;
    }
  }
  return out;
}

// ---- The plant ----

// Per number of leaf pairs: how high up the stem each sits, its size beside the
// biggest, and how far it's lifted from level.
const HEIGHTS = { 1: [0.64], 3: [0.2, 0.5, 0.76], 4: [0.15, 0.39, 0.62, 0.82] };
const SIZES = { 1: [1], 3: [0.9, 1, 0.76], 4: [0.9, 1, 0.86, 0.66] };
const LIFTS = { 1: [16], 3: [0, 16, 36], 4: [-4, 9, 23, 40] };
const NAMES = {
  1: ['A first leaf'],
  3: ['A bottom leaf', 'A middle leaf', 'A top leaf'],
  4: ['A bottom leaf', 'A lower leaf', 'A middle leaf', 'A top leaf'],
};
// The order tips burn in: the big leaves high up first. l and r are the sides.
const BURN_ORDER = {
  1: ['0l', '0r', 'top'],
  3: ['1l', '1r', '2r', 'top', '2l', '0l', '0r'],
  4: ['2l', '2r', '3r', '1r', '3l', 'top', '1l', '0l', '0r'],
};

// How each leaf shows what the plant was given. Old, low leaves pale first.
function leafLooks(pot) {
  const dead = pot.stage === 'Dead'; // brown all over, and hanging
  const yellow = clamp01(pot.yellowing);
  const tips = dead ? 0 : clamp01(pot.tipBurn);
  const count = pot.stage === 'Seedling' ? 1 : clamp01(pot.size) < 0.45 ? 3 : 4;
  const order = BURN_ORDER[count];
  const burnOf = (name) => {
    const rank = order.indexOf(name) / (count === 1 ? 4 : order.length - 1);
    return tips > 0.01 ? clamp01(tips * 1.3 - rank * 0.4) : 0;
  };
  const both = {
    lush: clamp01(tips * 2.5),           // a darker green comes just before trouble
    droop: dead ? 1 : clamp01((tips - 0.6) * 2.5), // and a bad case hangs
    dead,
  };
  const leaves = [];
  for (let level = 0; level < count; level += 1) {
    for (const side of [-1, 1]) {
      leaves.push({ level, side, ...both, pale: clamp01(yellow * 2.2 - level * 0.5), burn: burnOf(`${level}${side < 0 ? 'l' : 'r'}`) });
    }
  }
  // The new growth at the very top.
  const top = { level: count - 1, side: 0, ...both, pale: clamp01(yellow * 2.2 - 2), burn: burnOf('top') };
  return { count, leaves, top };
}

const leafletsOf = (count, level) => (count === 1 || level === count - 1 ? 5 : 7);

// A bud: small swollen lumps stacked narrower as they go up, with hairs.
function bud(y, height, width, rand) {
  const count = Math.round(height / 3.4) + 3;
  let lumps = '';
  let hairs = '';
  for (let i = 0; i < count; i += 1) {
    const up = i / (count - 1);
    const x = (rand() - 0.5) * width * (1 - up * 0.75);
    const at = y - up * height;
    const r = width * 0.3 * (1 - up * 0.45) + rand() * 1.2;
    lumps += `<ellipse cx="${f1(x)}" cy="${f1(at)}" rx="${f1(r)}" ry="${f1(r * 0.85)}" fill="${['#8fbd62', '#9cc96a', '#80ad57'][i % 3]}"/>`;
    if (rand() > 0.35) hairs += `M${f1(x)} ${f1(at - r * 0.4)}l${f1((rand() - 0.5) * r * 2)} ${f1(-r * (0.5 + rand() * 0.6))}`;
  }
  return `<g stroke="#557a3b" stroke-width="0.8">${lumps}</g><path d="${hairs}" stroke="#e08a2e" stroke-width="1.1" stroke-linecap="round" fill="none"/>`;
}

const POT = `<path d="M-46 0 L-36 42 Q0 49 36 42 L46 0Z" fill="#4c525c" stroke="#6f7784" stroke-width="1.5"/>
  <ellipse rx="46" ry="6" fill="#3a2d22" stroke="#6f7784" stroke-width="1.5"/>`;

// The plant and its pot, around the middle of the soil, up being negative.
// `wide` and `tall` stretch it a little towards the shape of the space it has.
function plantSvg(pot, wide, tall) {
  if (!pot.stage || pot.stage === 'Seed') return POT;
  const size = clamp01(pot.size);
  const seedling = pot.stage === 'Seedling';
  const height = (seedling ? 46 + size * 130 : 62 + size * 150) * tall;
  const biggest = seedling ? 42 + size * 75 : 46 + size * 62;
  const rand = jitter(pot.seed);
  const { count, leaves, top } = leafLooks(pot);
  const thick = 2 + size * 4;
  const extra = Math.max(0, tall - 1); // on a tall space the leaves lift and open more, too
  const squash = Math.min(0.9, 0.76 + extra * 0.55);
  let out = `${POT}<path d="M${f1(-thick)} 1 L${f1(-thick * 0.4)} ${f1(-height)} L${f1(thick * 0.4)} ${f1(-height)} L${f1(thick)} 1Z" fill="${top.dead ? '#5b4a31' : '#6a8a4b'}"/>`;
  if (seedling) { // the two round seed leaves, low down
    const { fill, edge } = colours({ pale: clamp01(top.pale + clamp01(pot.yellowing) * 3), lush: top.lush, dead: top.dead });
    out += [-1, 1].map((side) => `<ellipse cx="${side * 11}" cy="${f1(-height * 0.3)}" rx="9" ry="4.5" transform="rotate(${-side * 12} 0 ${f1(-height * 0.3)})" fill="${fill}" stroke="${edge}" stroke-width="0.8"/>`).join('');
  }
  for (const leaf of leaves) {
    const length = biggest * SIZES[count][leaf.level] * (0.94 + rand() * 0.12);
    const lift = LIFTS[count][leaf.level] + (rand() - 0.5) * 10 + extra * 36 - leaf.droop * 24;
    const stalk = length * 0.3;
    out += `<g class="feed-leaf" data-leaf="${leaf.level}" data-side="${leaf.side}" data-pale="${leaf.pale.toFixed(2)}" transform="translate(0 ${f1(-height * HEIGHTS[count][leaf.level])}) scale(${(leaf.side * wide).toFixed(2)} 1) rotate(${f1(-lift)})">`
      + `<path d="M0 0 Q${f1(stalk * 0.6)} -3 ${f1(stalk)} 0" stroke="${stalkColour(leaf.dead)}" stroke-width="${f1(1.6 + size * 1.8)}" fill="none"/>`
      + `<g transform="translate(${f1(stalk)} 0) rotate(${f1(6 + leaf.droop * 14)}) scale(1 ${squash.toFixed(2)})">`
      + `<ellipse cx="${f1(length * 0.4)}" rx="${f1(length * 0.5)}" ry="${f1(length * 0.42)}" fill="transparent"/>`
      + `${fan(length, leafletsOf(count, leaf.level), leaf, { teeth: 6, line: 0.8 })}</g></g>`;
  }
  const fill = top.dead ? 0 : clamp01(pot.budFill);
  const crown = (turn, share, leaflets) => `<g class="feed-leaf" data-leaf="${top.level}" data-side="0" transform="translate(0 ${f1(2 - height)}) rotate(${turn})">${fan(biggest * share, leaflets, top, { teeth: 4, line: 0.6 })}</g>`;
  if (fill > 0.02) {
    out += crown(-152, 0.34, 3) + crown(-28, 0.34, 3);
    if (count > 2) {
      for (const level of [count - 3, count - 2]) out += bud(-height * HEIGHTS[count][level] + 4, 8 + fill * 14, 9 + fill * 10, rand);
    }
    out += bud(3 - height, 20 + fill * 44, 12 + fill * 20, rand);
  } else if (top.dead) {
    out += crown(150, 0.34, 5) + crown(30, 0.34, 5);
  } else {
    out += crown(-132, 0.34, 5) + crown(-48, 0.34, 5) + crown(-90, 0.4, 5);
  }
  return out;
}

// One leaf up close.
function closeSvg(look, leaflets) {
  return `<path d="M-62 14 Q-28 -4 1 0" stroke="${stalkColour(look.dead)}" stroke-width="6" fill="none" stroke-linecap="round"/>`
    + `<g transform="rotate(4)">${fan(190, leaflets, look, { teeth: 11, veins: true, line: 1.2 })}</g>`;
}

// The box around what's drawn in a group. Its own getBBox is far too big once
// the leaves are turned, and the picture would be small for nothing.
function drawnBox(group) {
  const back = group.getScreenCTM()?.inverse();
  let [left, top, right, bottom] = [Infinity, Infinity, -Infinity, -Infinity];
  for (const shape of back ? group.querySelectorAll('path, ellipse') : []) {
    if (shape.getAttribute('fill') === 'transparent') continue;
    const box = shape.getBBox();
    const m = back.multiply(shape.getScreenCTM());
    for (const x of [box.x, box.x + box.width]) {
      for (const y of [box.y, box.y + box.height]) {
        const at = [m.a * x + m.c * y + m.e, m.b * x + m.d * y + m.f];
        left = Math.min(left, at[0]);
        right = Math.max(right, at[0]);
        top = Math.min(top, at[1]);
        bottom = Math.max(bottom, at[1]);
      }
    }
  }
  return right > left ? { x: left, y: top, width: right - left, height: bottom - top } : null;
}

// ---- The bench ----

const CAN = `<path d="M-15 0 L-17 -27 L15 -27 L13 0 Z" fill="#6d7f92" stroke="#98abc0"/>
  <path d="M-16 -9 L-34 -27 L-39 -24" fill="none" stroke="#98abc0" stroke-width="4.5" stroke-linecap="round"/>
  <path d="M14 -23 C30 -24 30 -5 12 -5" fill="none" stroke="#98abc0" stroke-width="3.5"/>
  <path d="M-10 -27 C-8 -40 8 -40 10 -27" fill="none" stroke="#98abc0" stroke-width="3"/>
  <ellipse class="feed-mouth" cy="-27" rx="16" ry="2.6"/>`;

const BOTTLE = `<rect x="-13" y="0" width="26" height="5" rx="2" fill="#93a386"/>
  <path d="M-10 4 H10 V26 C28 34 30 40 30 52 V122 Q30 130 22 130 H-22 Q-30 130 -30 122 V52 C-30 40 -28 34 -10 26 Z" fill="#3f4a3a" stroke="#93a386" stroke-width="2"/>
  <rect x="-25" y="62" width="50" height="44" rx="3" fill="#e6dfcd"/>
  <text x="0" y="89" text-anchor="middle" font-size="14" font-weight="700" fill="#3a332b">FOOD</text>`;

export function createFeed(game, { variant = 'B' } = {}) {
  const way = variant === 'A' ? 'A' : 'B';
  const half = CAP.width / 2;
  const rim = CAP.floor - CAP.perCapful * CAP_MOST;
  const line = CAP.floor - CAP.perCapful;

  const root = document.createElement('div');
  root.className = 'screen feed';
  root.dataset.way = way;
  root.innerHTML = `
    <div class="screen-head"><h2>Feeding</h2><button type="button" class="btn quiet small" data-act="close">Put it down</button></div>
    <div class="feed-plant">
      <svg preserveAspectRatio="xMidYMax meet" role="img" aria-label="The plant. Tap a leaf to look closer." data-at="plant"></svg>
      <span class="feed-hint" data-at="hint">Tap a leaf to look closer</span>
      <div class="feed-close" data-at="close" hidden>
        <svg preserveAspectRatio="xMidYMid meet" aria-hidden="true" data-at="leaf"></svg>
        <span data-at="where"></span><button type="button" class="btn small" data-act="back">Back</button>
      </div>
    </div>
    <div class="feed-bench">
      <div class="feed-top">
        <p class="feed-help" data-at="help"></p>
        <button type="button" class="btn small feed-back" data-act="empty" hidden>Pour it back</button>
      </div>
      <svg viewBox="0 -8 360 196" preserveAspectRatio="xMidYMax meet" data-at="bench" tabindex="-1" role="group" aria-label="Bottle, cap and watering can">
        <path d="M6 ${CAP.floor + 3} H354" stroke="#464c56" stroke-width="3"/>
        <ellipse data-at="puddle" cx="${CAP.x + half + 7}" cy="${CAP.floor + 2}" rx="17" ry="3.5" fill="#b98a3c" display="none"/>
        <g data-at="can" transform="translate(300 ${CAP.floor}) scale(2.1)">${CAN}</g>
        <g data-at="bottle">${BOTTLE}</g>
        <path data-at="stream" stroke="#c99a48" stroke-linecap="round" fill="none"/>
        <g data-at="cap">
          <rect data-at="liquid" x="${CAP.x - half + 3}" width="${CAP.width - 6}" y="${CAP.floor}" height="0" fill="#b98a3c"/>
          <path data-at="surface" stroke="#f0cf8a" stroke-width="2" fill="none"/>
          <path d="M${CAP.x - half} ${rim} V${CAP.floor - 6} q0 6 6 6 H${CAP.x + half - 6} q6 0 6 -6 V${rim}" fill="#dfe6ee" fill-opacity="0.12" stroke="#e8edf3" stroke-width="3"/>
          <path data-at="line" d="M${CAP.x - half - 8} ${line} h22 M${CAP.x + half + 8} ${line} h-22" stroke="#f3f1ec" stroke-width="3"/>
          <path d="M${CAP.x - half + 14} ${line} H${CAP.x + half - 14}" stroke="#f3f1ec" stroke-width="1.2" stroke-dasharray="3 4" opacity="0.75"/>
        </g>
        <path data-at="pour" stroke="#c99a48" stroke-width="5" stroke-linecap="round" fill="none"/>
        <rect data-grab="bottle" x="2" y="20" width="116" height="166" rx="10" fill="transparent" tabindex="0" role="button" aria-label="The bottle. Hold Space to pour."/>
        <rect data-grab="cap" x="${CAP.x - 48}" y="62" width="96" height="124" rx="10" fill="transparent" tabindex="0" role="button" aria-label="The cap. Press Enter to tip it into the can."/>
      </svg>
      <span class="feed-word" data-at="word" role="status"></span>
    </div>`;
  const at = (name) => root.querySelector(`[data-at="${name}"]`);
  const bench = at('bench');
  const plant = at('plant');
  const parts = Object.fromEntries(['bottle', 'stream', 'liquid', 'surface', 'cap', 'puddle', 'can', 'help', 'pour'].map((name) => [name, at(name)]));
  const emptyButton = root.querySelector('[data-act="empty"]');

  let amount = 0;
  let spilled = false;
  let tilt = 0;
  let pot = null;
  let potKey = '';
  let shape = '';      // the shape of the plant's space, last time it was drawn
  let looking = null;  // the level of the leaf under the eye
  let side = 0;        // and which side of the stem it's on
  let grip = null;     // { what, id, from, start, aimed }: what is in your hand
  let keyTilt = KEY_TILT;
  let held = 0;        // A: seconds the bottle has been pouring this time
  let drip = 0;        // A: what's still to run out
  let swing = 0;       // the cap's tip into the can, in degrees
  let carry = [0, 0];
  let frame = 0;
  let last = 0;
  let tipping = 0;
  let wordTimer = 0;

  // A word on what just happened, in place of the help for a moment.
  const say = (words) => {
    clearTimeout(wordTimer);
    at('word').textContent = words;
    if (words) wordTimer = setTimeout(() => { at('word').textContent = ''; draw(); }, 2000);
  };

  // B: touched and not yet moved, the bottle is still standing back up and
  // pours nothing, however far it was leaning from the last go.
  const unaimed = () => way === 'B' && Boolean(grip) && grip.id !== 'key' && !grip.aimed;

  const rate = () => {
    if (grip && grip.what === 'bottle') {
      if (tilt < FLOW_FROM || unaimed()) return 0;
      if (way === 'A') return HOLD_RATE[0] + (HOLD_RATE[1] - HOLD_RATE[0]) * clamp01(held / HOLD_RAMP_S) ** 2;
      return 0.06 + 0.84 * clamp01((tilt - FLOW_FROM) / (TILT_MOST - FLOW_FROM)) ** 2;
    }
    return drip > 0 ? 0.2 : 0;
  };

  function draw() {
    // The bottle stands on the left, and moves over the cap as it tips.
    const over = clamp01((tilt / TILT_MOST) * 1.7);
    const mouth = [MOUTH[0] + (CAP.x - 8 - MOUTH[0]) * over, MOUTH[1] - 26 * over + Math.max(0, tilt - 80) * 1.6];
    parts.bottle.setAttribute('transform', `translate(${f1(mouth[0])} ${f1(mouth[1])}) rotate(${f1(tilt)})`);
    const height = CAP.perCapful * amount;
    const top = CAP.floor - height;
    parts.liquid.setAttribute('y', f1(top));
    parts.liquid.setAttribute('height', f1(height));
    parts.surface.setAttribute('d', amount >= EMPTY ? `M${CAP.x - half + 3} ${f1(top + 1)}H${CAP.x + half - 3}` : '');
    const flow = rate();
    const turn = (tilt * Math.PI) / 180;
    const lip = [mouth[0] + 13 * Math.cos(turn) - 2 * Math.sin(turn), mouth[1] + 13 * Math.sin(turn) + 2 * Math.cos(turn)];
    const spill = amount >= CAP_MOST ? ` M${CAP.x + half} ${rim} q9 4 8 26 V${CAP.floor}` : '';
    parts.stream.setAttribute('d', flow > 0 ? `M${f1(lip[0])} ${f1(lip[1])} q6 2 6 13 V${f1(CAP.floor - Math.max(3, height))}${spill}` : '');
    parts.stream.setAttribute('stroke-width', f1(2 + flow * 7));
    parts.puddle.setAttribute('display', spilled ? 'inline' : 'none');
    const lean = swing / TILT_MOST;
    parts.cap.setAttribute('transform', `translate(${f1(carry[0] + lean * 66)} ${f1(carry[1] + lean * 8)}) rotate(${f1(swing)} ${CAP.x + half} ${rim})`);
    const overCan = way === 'A' && grip && grip.what === 'cap' && CAP.x + carry[0] >= CAN_AT;
    parts.can.classList.toggle('feed-near', Boolean(overCan));
    parts.pour.setAttribute('d', tipping ? `M${CAP.x + half + 66} ${rim + 8} q12 5 14 ${f1(CAP.floor - 57 - rim - 8)}` : '');
    const some = amount >= EMPTY;
    const words = HELP[way][some ? 1 : 0];
    if (parts.help.textContent !== words) parts.help.textContent = words;
    parts.help.classList.toggle('feed-some', some);
    parts.help.hidden = Boolean(grip) || tipping !== 0 || at('word').textContent !== '';
    emptyButton.hidden = !some || tipping !== 0 || Boolean(grip);
  }

  function step(now) {
    frame = 0;
    const dt = Math.min(0.05, Math.max(0, (now - last) / 1000));
    last = now;
    const pouring = grip && grip.what === 'bottle';
    if (pouring && way === 'A') tilt = Math.min(TILT_MOST - 8, tilt + dt * 500);
    if (pouring && way === 'B' && grip.id === 'key') tilt += clamp(keyTilt - tilt, -dt * 260, dt * 260);
    const flow = rate();
    if (pouring && flow > 0) held += dt;
    let more = flow * dt;
    if (!pouring && drip > 0) { more = Math.min(drip, more); drip -= more; if (drip < 1e-4) drip = 0; }
    amount = Math.min(CAP_MOST, amount + more);
    if (amount >= CAP_MOST && flow > 0) spilled = true;
    // Let go, and the bottle stands itself back up.
    if ((!pouring || unaimed()) && drip <= 0) tilt = Math.max(0, tilt - dt * 360);
    draw();
    if (pouring || drip > 0 || tilt > 0) frame = requestAnimationFrame(step);
  }

  function run() {
    if (frame) return;
    last = performance.now();
    frame = requestAnimationFrame(step);
  }

  function rest() { // the cap back in its place
    carry = [0, 0];
    swing = 0;
    draw();
  }

  function tip() {
    const command = `feed ${amount.toFixed(2)}`;
    grip = null;
    const reply = game.send(command);
    if (!reply.ok) { game.refuse(reply.why); rest(); return; }
    game.sound('PotDrips');
    game.buzz();
    amount = 0;
    spilled = false;
    say('Into the can.');
    carry = [0, 0];
    swing = TILT_MOST;
    tipping = setTimeout(() => { tipping = 0; rest(); }, TIP_MS);
    draw();
  }

  function point(x, y) {
    const p = new DOMPoint(x, y).matrixTransform(bench.getScreenCTM().inverse());
    return [p.x, p.y];
  }

  function take(what, id, x, y) {
    grip = { what, id, from: [x, y], start: what === 'cap' && id !== 'key' ? point(x, y) : null };
    say('');
    drip = 0;
    if (what === 'bottle') {
      held = 0;
      keyTilt = KEY_TILT;
      game.sound('PickUp');
      run();
    }
    draw();
  }

  // Whatever is in your hand goes down. A cancelled one is only put back:
  // no last drip, and nothing tips into the can.
  function release(cancelled) {
    if (!grip) return;
    const { what } = grip;
    grip = null;
    if (what === 'bottle') {
      if (way === 'A' && !cancelled && held > 0.15 && amount < CAP_MOST) drip = DRIP;
      run();
      draw();
    } else if (way === 'A' && !cancelled && CAP.x + carry[0] >= CAN_AT) tip();
    else rest();
  }

  bench.addEventListener('pointerdown', (event) => {
    const what = event.target.dataset.grab;
    if (!what || grip || tipping || !event.isPrimary || event.button > 0) return;
    event.preventDefault();
    if (what === 'cap' && amount < EMPTY) return;
    take(what, event.pointerId, event.clientX, event.clientY);
    try { bench.setPointerCapture(event.pointerId); } catch { /* a made-up pointer */ }
  });

  bench.addEventListener('pointermove', (event) => {
    if (!grip || event.pointerId !== grip.id) return;
    const dx = event.clientX - grip.from[0];
    const dy = event.clientY - grip.from[1];
    if (grip.what === 'bottle') {
      // B: towards the cap, or down, tips it; back again stands it up.
      if (way === 'B') { grip.aimed = true; tilt = clamp(((dx + Math.max(0, dy)) / TILT_PX) * TILT_MOST, 0, TILT_MOST); draw(); }
      return;
    }
    if (way === 'A') {
      const [x, y] = point(event.clientX, event.clientY);
      carry = [clamp(x - grip.start[0], -60, 150), clamp(y - grip.start[1], -90, 16)];
    } else {
      swing = clamp((dx / SWIPE_PX) * 100, 0, TILT_MOST);
      if (swing >= 100) { tip(); return; }
    }
    draw();
  });

  const mine = (event) => grip && event.pointerId === grip.id;
  bench.addEventListener('pointerup', (event) => { if (mine(event)) release(false); });
  bench.addEventListener('pointercancel', (event) => { if (mine(event)) release(true); });
  bench.addEventListener('lostpointercapture', (event) => { if (event.target === bench && mine(event)) release(true); });
  // A drag here is never a scroll or a pull to refresh.
  bench.addEventListener('touchmove', (event) => { if (event.cancelable) event.preventDefault(); }, { passive: false });
  // No long-press menu anywhere on the screen.
  root.addEventListener('contextmenu', (event) => event.preventDefault());

  bench.addEventListener('keydown', (event) => {
    const what = event.target.dataset.grab;
    if (!what) return;
    if (event.key.startsWith('Arrow') && grip && grip.id === 'key') {
      event.preventDefault();
      keyTilt = clamp(keyTilt + (event.key === 'ArrowRight' || event.key === 'ArrowDown' ? 6 : -6), FLOW_FROM + 4, TILT_MOST);
      return;
    }
    if (event.key !== ' ' && event.key !== 'Enter') return;
    event.preventDefault();
    if (event.repeat || grip || tipping) return;
    if (what === 'bottle') take('bottle', 'key');
    else if (amount >= EMPTY) tip();
  });
  bench.addEventListener('keyup', (event) => {
    if (grip && grip.id === 'key' && (event.key === ' ' || event.key === 'Enter')) release(false);
  });
  bench.addEventListener('focusout', () => { if (grip && grip.id === 'key') release(true); });

  // While the screen is up: anything else that happens puts things down.
  const away = () => { release(true); drip = 0; };
  const hidden = () => { if (document.hidden) away(); };
  const otherFinger = (event) => { if (grip && event.pointerId !== grip.id) away(); };
  const escape = (event) => {
    if (event.key !== 'Escape' || event.repeat) return;
    if (looking !== null) { looking = null; drawClose(); }
    else game.close();
  };
  function listen(on) {
    const how = on ? 'addEventListener' : 'removeEventListener';
    document[how]('visibilitychange', hidden);
    window[how]('blur', away);
    window[how]('pagehide', away);
    document[how]('pointerdown', otherFinger, true);
    document[how]('keydown', escape);
  }

  // How big the plant's space is now, and that in rough steps, to tell a change.
  const space = () => {
    const { width, height } = plant.getBoundingClientRect(); // not clientWidth: browsers differ on it for an SVG
    return { width, height, rough: `${Math.round(width / 8)}x${Math.round(height / 8)}` };
  };

  // The picture fits what's in it, so a seedling isn't lost in a big space.
  // The least it shows keeps a seedling small beside a grown plant.
  function drawPlant() {
    const now = space();
    const ratio = (now.width || 320) / (now.height || 240);
    shape = now.rough;
    const wide = ratio > 1.1 ? clamp(ratio / 1.1, 1, 1.25) : 1;
    const tall = ratio > 1.1 ? clamp(1.1 / ratio, 0.88, 1) : clamp(0.95 / ratio, 1, 1.32);
    plant.innerHTML = `<g>${plantSvg(pot, wide, tall)}</g>`;
    const box = drawnBox(plant.firstElementChild) || { x: -90, y: -100, width: 180, height: 150 };
    const reach = Math.max(-box.x, box.x + box.width, 0) + 4;
    const foot = Math.max(50, box.y + box.height + 2);
    const viewWide = Math.max(pot.stage === 'Seedling' ? 150 : 180, reach * 2);
    const viewHigh = Math.max(150, foot - box.y + 6);
    plant.setAttribute('viewBox', `${f1(-viewWide / 2)} ${f1(foot - viewHigh)} ${f1(viewWide)} ${f1(viewHigh)}`);
  }

  function drawClose() {
    const looks = pot && looking !== null ? leafLooks(pot) : null;
    const look = looks && (side === 0 && looking === looks.count - 1 ? looks.top : looks.leaves.find((l) => l.level === looking && l.side === (side || -1)));
    at('close').hidden = !look;
    if (!look) { looking = null; return; }
    at('where').textContent = NAMES[looks.count][look.level];
    const leaf = at('leaf');
    leaf.innerHTML = `<g>${closeSvg(look, leafletsOf(looks.count, look.level))}</g>`;
    const box = drawnBox(leaf.firstElementChild);
    if (box) leaf.setAttribute('viewBox', `${f1(box.x - 8)} ${f1(box.y - 12)} ${f1(box.width + 16)} ${f1(box.height + 24)}`);
  }

  // The leaf under the finger, or the nearest one: thumbs are wide.
  function leafNear(x, y) {
    const direct = document.elementFromPoint(x, y)?.closest('[data-leaf]');
    if (direct && plant.contains(direct)) return direct;
    let best = null;
    let near = 28;
    for (const leaf of plant.querySelectorAll('[data-leaf]')) {
      const box = leaf.getBoundingClientRect();
      const gap = Math.hypot(Math.max(box.left - x, 0, x - box.right), Math.max(box.top - y, 0, y - box.bottom));
      if (gap < near) { near = gap; best = leaf; }
    }
    return best;
  }

  // On the click, not the lift: otherwise the same tap goes on to click whatever
  // the close look has just put under the finger.
  plant.addEventListener('click', (event) => {
    const leaf = leafNear(event.clientX, event.clientY);
    if (!leaf) return;
    looking = Number(leaf.dataset.leaf);
    side = Number(leaf.dataset.side);
    at('hint').hidden = true;
    game.sound('Paper');
    drawClose();
  });

  root.addEventListener('click', (event) => {
    const button = event.target.closest('[data-act]');
    // A tap on the leaf up close goes back too.
    if (!button) { if (at('leaf').contains(event.target) && looking !== null) { looking = null; drawClose(); } return; }
    if (button.dataset.act === 'close') game.close();
    else if (button.dataset.act === 'back') { looking = null; drawClose(); }
    else if (button.dataset.act === 'empty') { amount = 0; drip = 0; spilled = false; say(''); draw(); }
  });

  function update(ui) {
    pot = ui.view.pot;
    const rough = (v, step) => Math.round((Number(v) || 0) / step);
    const key = [pot.stage, rough(pot.size, 0.02), rough(pot.budFill, 0.04), rough(pot.yellowing, 0.02), rough(pot.tipBurn, 0.02), pot.seed].join();
    if (key === potKey) return;
    potKey = key;
    drawPlant();
    drawClose();
  }

  // A phone's bars come and go: draw again when the space changes shape.
  const watcher = window.ResizeObserver ? new ResizeObserver(() => {
    const now = space();
    if (pot && now.height && now.rough !== shape) drawPlant();
  }) : null;

  function still() { // nothing in the hand
    grip = null;
    drip = 0;
    tilt = 0;
    cancelAnimationFrame(frame);
    frame = 0;
    clearTimeout(tipping);
    tipping = 0;
    say('');
    rest();
  }

  return {
    el: root,
    region: 'full',
    opened(ui) {
      looking = null;
      potKey = '';
      still();
      listen(true);
      if (watcher) watcher.observe(plant);
      update(ui);
    },
    update,
    // A new plant: an empty cap.
    forget() { amount = 0; spilled = false; potKey = ''; looking = null; still(); },
    closed() {
      still();
      listen(false);
      if (watcher) watcher.disconnect();
    },
    // For the test.
    get state() { return { way, amount, tilt, looking, pouring: Boolean(grip && grip.what === 'bottle') || drip > 0 }; },
  };
}
