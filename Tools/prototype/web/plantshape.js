// The shape of the plant in the closet, as plain arithmetic: which leaves, branches and buds a
// plant of this height and health has, and where each one sits. There is no page in it, so a test
// can check it (Tools/prototype/build/pictures.test.mjs). liveplant.js puts the parts on the stage.

import { drawnHeightPx } from './plant.js';

const real = (v) => (Number.isFinite(v) ? v : 0);
const clamp = (v, lo, hi) => Math.max(lo, Math.min(hi, real(v)));
const clamp01 = (v) => clamp(v, 0, 1);
const lerp = (a, b, t) => a + (b - a) * t;
export const round = (v, to = 100) => Math.round(v * to) / to;

// A number from 0 to 1 that is always the same for the same leaf, so a plant keeps its own shape
// from hour to hour and from one visit to the next.
export const own = (n) => { const x = Math.sin(n * 127.1 + 311.7) * 43758.5453; return x - Math.floor(x); };

// How a cannabis plant is put together, which is what makes it look like one and not like a fern:
//
//   - Leaves come in pairs, each pair crosswise to the pair below it. Seen from one side that is
//     two leaves out to the sides, then one toward you and one away, and so on up the stem.
//   - The first pair has one finger, the next three, then five, then seven. Near the buds they
//     go back to five and three.
//   - Every leaf sits on a stalk of its own. A young one points up; an old one lies level and hangs.
//   - Where a leaf meets the stem, a side branch grows. The low ones are the oldest and the
//     longest, so a healthy plant is shaped like a fir tree. In flower every branch ends in a bud.
//   - A plant short of light stretches: the pairs sit farther apart, the stem is thin and the
//     branches stay short. That is the "leggy" look, and it should read at a glance.
const FINGERS_AT = [1, 3, 5, 7, 7, 7, 7, 7, 7, 5, 5, 3];
const GROWN = [13, 22, 31, 37, 42, 45, 46, 45, 42, 36, 30, 22]; // a grown leaf's middle finger at each pair, in scene units
const LONGEST = { 1: 14, 3: 26, 5: 44, 7: 60 }; // the middle finger of each leaf picture at full size
const NODE_GAP = [13, 21];  // scene units between pairs: well lit, and starved of light
const MOST_PAIRS = 12;
const SEED_LEAF = 11;
const TOP_BUD = 54;
const MALE_BUNCHES = 6;     // how many bunches of male flowers show at once
const RESTS_AT = 6;         // degrees: how far a leaf picture's own stalk points up from level
// How many looks a leaf can have between healthy and all the way gone. Leaves that look the same
// share one picture, so fewer steps is fewer pictures to make; these are too fine to see a step.
export const YELLOW_STEPS = 10;
export const BURN_STEPS = 8;
export const SHADE_STEPS = 6;
const rad = (degrees) => (degrees * Math.PI) / 180;
const deg = (radians) => (radians * 180) / Math.PI;

// The plant as a list of parts. `look` holds the simulation's look values, as plant.js's
// drawPlant() takes them: stage, size, heightCm, budFill, droop, yellowing, tipBurn, legginess.
// Lengths are scene units from the middle of the soil, with up as minus; angles are degrees.
//
//   stem    the main stem, in short straight pieces
//   sprays  one side of one pair: its leaf and its branch. What is in a spray sways together.
//   leaves, twigs, buds   each names the spray it is `in` and sits measured from where that spray
//           meets the stem. The top bud is in no spray.
//   males   the little balls of male flowers, when broken nights brought them (look.maleFlowers,
//           and look.malesOpen from 0 to 1 as they swell). look.nightLeaves puts new leaf among
//           the buds, which a first broken night does.
export function plantParts(look, detail = 'full') {
  const stage = look.stage || 'Seed';
  const none = { stage, dead: false, height: 0, topY: 0, stem: [], sprays: [], leaves: [], twigs: [], buds: [], males: [] };
  if (stage === 'Seed') return none;

  const dead = stage === 'Dead';
  const size = clamp01(look.size);
  const droop = clamp01(look.droop);
  const yellowing = clamp01(look.yellowing);
  const tipBurn = clamp01(look.tipBurn);
  const leggy = clamp01(look.legginess);
  // The plant is told its height in steps of half a centimeter: it then moves once in a while,
  // all at once, like something growing, and not by a hair on every tick of the clock.
  const height = drawnHeightPx(Math.round(real(look.heightCm) * 2) / 2);

  // The stem: a gentle curve that leans and nods as the plant wilts (the same one plant.js draws).
  const lean = dead ? height * 0.38 : droop * height * 0.1;
  const nod = dead ? height * 0.3 : droop * height * 0.05;
  const topX = lean + (own(1) - 0.5) * 2;
  const topY = -height + nod;
  const bendX = (own(2) - 0.5) * height * 0.06 - lean * 0.2;
  const stemAt = (t) => ({ x: 2 * (1 - t) * t * bendX + t * t * topX, y: 2 * (1 - t) * t * (-height * 0.55) + t * t * topY });
  const thick = clamp(1 + height * 0.014, 1.2, 4.4) * (1 - 0.3 * leggy);
  const thickAt = (t) => thick * (1 - 0.62 * t);
  const pieces = stage === 'Seedling' ? 2 : 7;
  const stem = [];
  for (let i = 0; i < pieces; i += 1) {
    const from = stemAt(i / pieces);
    const to = stemAt((i + 1) / pieces);
    stem.push({
      id: `stem${i}`, x: round(from.x), y: round(from.y),
      turn: round(deg(Math.atan2(to.x - from.x, -(to.y - from.y))), 10),
      long: round(Math.hypot(to.x - from.x, to.y - from.y) + 0.6), wide: round(thickAt((i + 0.5) / pieces)),
    });
  }

  const sprays = [];
  const leaves = [];
  const twigs = [];
  const buds = [];
  const males = [];
  const done = (extra = 0) => ({ stage, dead, height: round(height), topY: round(topY - extra), stem, sprays, leaves, twigs, buds, males });
  const spray = (id, at, behind, reach) => {
    sprays.push({
      id, x: round(at.x), y: round(at.y), behind,
      // Each sways in its own time, the long ones slower and farther.
      every: round(4.6 + own(id.length * 3 + at.y * 0.37) * 3.8, 10), from: round(own(at.y * 0.11 + reach) * 8, 10), far: reach > 34 ? 3 : reach > 16 ? 2 : 1,
    });
  };
  // One leaf. `rise` is how far its stalk points up from level, `drop` how far the blade hangs below
  // the stalk, `stalk` the bare length before the blade begins.
  const leaf = (id, into, at, flip, picture, length, full, rise, drop, stalk, health, fine = 1) => {
    leaves.push({
      id, in: into, x: round(at.x), y: round(at.y), flip, picture,
      turn: round(-rise, 10), stalk: round(stalk, 10), drop: round(drop + RESTS_AT, 10), scale: round(length / full, 1000),
      // A wilting leaf closes up as well as hanging.
      squeeze: round(dead ? 1 : 1 - 0.38 * health.droop), yellow: round(health.yellow, YELLOW_STEPS), burn: round(health.burn, BURN_STEPS), shade: round(health.shade, SHADE_STEPS), fine,
    });
  };
  const here = { x: 0, y: 0 };

  if (stage === 'Seedling') {
    // Two round seed leaves, and the first pair of real ones once it has grown a little.
    const top = stemAt(1);
    const span = clamp(5 + size * 60, 5, 11);
    const tilt = lerp(8, -50, droop);
    const health = { droop, yellow: yellowing, burn: 0, shade: 0 };
    for (const side of [1, -1]) {
      spray(`seed${side}`, top, false, span);
      leaf(`seed${side}`, `seed${side}`, here, side, 'seedleaf', span, SEED_LEAF, tilt, 0, 0, health);
    }
    if (size > 0.05) {
      const mid = stemAt(0.62);
      const length = Math.min(6 + size * 50, LONGEST[1] * 1.15);
      for (const side of [1, -1]) {
        spray(`first${side}`, mid, false, length);
        leaf(`first${side}`, `first${side}`, here, side, 'leaf1-side', length, LONGEST[1], lerp(30, -74, droop), 0, 0, { ...health, burn: tipBurn });
      }
    }
    return done();
  }

  const gap = lerp(NODE_GAP[0], NODE_GAP[1], leggy);
  const grown = Math.max(0, (height - 8) / gap);            // how many pairs it has had room for, fraction and all
  const pairs = clamp(Math.round(grown), 2, MOST_PAIRS);
  const flowering = stage === 'Flowering' || stage === 'Ripe' || stage === 'Overripe';
  const budFill = clamp(look.budFill || 0, 0, 1.2);
  const ripeness = stage === 'Ripe' ? 'ripe' : stage === 'Overripe' ? 'over' : 'young';
  const budding = flowering && !dead && budFill > 0.03;
  for (let i = 0; i < pairs; i += 1) {
    const share = pairs === 1 ? 1 : i / (pairs - 1);
    const t = lerp(0.12, 0.93, Math.pow(share, 0.92));
    const at = stemAt(t);
    const above = pairs - 1 - i;
    const mature = dead ? 1 : clamp01((grown - i) / 2.4);    // 0 just out, 1 full grown
    const old = clamp01((above - 3) / 6);                     // the lowest leaves lie lowest
    const fingers = dead ? 7 : FINGERS_AT[i];
    // Yellow climbs from the bottom; burn comes down from the top, nearest the lamp.
    const droopHere = clamp01(droop * (1.15 - 0.3 * t));
    const health = { droop: droopHere, yellow: clamp01(yellowing * 1.7 - t * 0.7), burn: clamp01(tipBurn * 1.9 - (1 - t) * 0.9) };
    for (const side of [1, -1]) {
      // Which way this side of the pair points, seen from above: 0 is to the right, 90 is toward you.
      const pointing = i % 2 === 0 ? (side > 0 ? 0 : 180) : i % 4 === 1 ? (side > 0 ? 62 : 242) : (side > 0 ? 298 : 118);
      const around = rad(pointing + (own(i * 5 + side) - 0.5) * 26);
      const across = Math.cos(around);
      const toward = Math.sin(around);
      const flip = across >= 0 ? 1 : -1;
      const face = toward > 0.55 ? 'near' : toward < -0.55 ? 'far' : 'side';
      const name = `${i}${side > 0 ? 'r' : 'l'}`;
      // Under a lamp the top is bright and what is below and behind sits in its shade.
      const shade = clamp01((1 - t) * 0.6 + old * 0.1 + (face === 'far' ? 0.34 : face === 'near' ? -0.1 : 0));
      const full = Math.min(GROWN[i] * (1 - 0.25 * leggy) * (0.93 + own(i * 2 + side) * 0.14), LONGEST[fingers] * 1.15);
      const length = Math.max(5, full * (0.2 + 0.8 * Math.pow(mature, 0.75)));
      spray(`s${name}`, { x: at.x + flip * thickAt(t) * 0.3 * Math.abs(across), y: at.y }, toward < -0.3, length);

      const lift = lerp(64, 24, Math.pow(mature, 0.7)) - old * 16 + (own(i * 3 + side) - 0.5) * 10;
      const rise = dead ? -72 : lerp(lift, -18, droopHere);
      const drop = dead ? 14 : lerp(lerp(2, 20, mature) + old * 10, 62, droopHere);
      const stalk = fingers >= 5 ? length * lerp(0.1, 0.3, mature) * Math.max(0.4, Math.abs(across)) : 0;
      const picture = dead ? `dead-${face === 'near' ? 'near' : 'side'}` : `leaf${fingers}-${fingers < 7 && face === 'far' ? 'side' : face}`;
      leaf(`f${name}`, `s${name}`, here, flip, picture, length, LONGEST[fingers], rise, drop, stalk, { ...health, shade });

      // The branch from this leaf's armpit: none on the two lowest pairs, and the newest has none yet.
      const branch = i >= 2 && above >= 1 ? clamp01((grown - i - 1.4) / 4.5) : 0;
      if (branch > 0.04) {
        const reach = branch * Math.min(64, height * lerp(0.36, 0.2, share)) * (1 - 0.45 * leggy) * lerp(0.7, 1, size);
        // How far it leans from straight up, and how that looks from the room: a branch that
        // comes toward you is seen nearly end on, so it shows short and steep.
        const leans = rad(lerp(56, 36, share) + droop * 20 + (dead ? 50 : 0) + (own(i * 11 + side) - 0.5) * 8);
        const out = Math.sin(leans) * (0.12 + 0.88 * Math.abs(across));
        const up = Math.cos(leans);
        const turn = deg(Math.atan2(out, up));
        const long = reach * Math.hypot(out, up);
        const along = (far) => ({ x: flip * Math.sin(rad(turn)) * long * far, y: -Math.cos(rad(turn)) * long * far });
        twigs.push({ id: `t${name}`, in: `s${name}`, x: 0, y: 0, turn: round(flip * turn, 10), long: round(long + 0.4), wide: round(Math.max(0.7, thickAt(t) * 0.5)) });
        if (detail === 'full') {
          const small = lerp(9, 24, branch) * (1 - 0.2 * leggy);
          const kind = dead ? 'dead-side' : branch > 0.5 ? 'leaf5-side' : 'leaf3-side';
          const whole = dead ? LONGEST[7] : branch > 0.5 ? LONGEST[5] : LONGEST[3];
          const little = { ...health, shade: clamp01(shade + 0.08) };
          // One leaf under the branch halfway along, one over it farther out, and two at its tip.
          leaf(`m${name}`, `s${name}`, along(0.5), flip, kind, small, whole, dead ? -70 : lerp(8, -40, droopHere), 8, 0, little, 0.5);
          leaf(`i${name}`, `s${name}`, along(0.74), -flip, dead ? 'dead-side' : 'leaf3-side', small * 0.62, dead ? LONGEST[7] : LONGEST[3], dead ? -70 : lerp(52, -30, droopHere), 4, 0, little, 0.5);
          if (!dead) {
            const tip = lerp(5, 13, branch);
            leaf(`a${name}`, `s${name}`, along(1), flip, 'leaf3-side', tip, LONGEST[3], lerp(38, -50, droopHere), 4, 0, { ...health, shade }, 0.5);
            leaf(`b${name}`, `s${name}`, along(1), -flip, 'leaf3-side', tip * 0.85, LONGEST[3], lerp(58, -40, droopHere), 4, 0, { ...health, shade }, 0.5);
          }
        }
        if (budding) {
          const fat = lerp(0.28, 1.2, Math.min(1, budFill)) * lerp(0.55, 1, branch);
          buds.push({ id: `u${name}`, in: `s${name}`, ...roundAt(along(0.97)), turn: round(flip * turn, 10), scale: round(fat, 1000), shape: 'small', ripeness });
          if (budFill > 0.35 && branch > 0.5) buds.push({ id: `v${name}`, in: `s${name}`, ...roundAt(along(0.6)), turn: round(flip * (turn + 16), 10), scale: round(fat * 0.62, 1000), shape: 'small', ripeness });
        }
      } else if (budding && above < 3) {
        // Near the top the buds sit against the stem itself, and stack up into the main one.
        buds.push({ id: `u${name}`, in: `s${name}`, x: 0, y: 0, turn: flip * 30, scale: round(lerp(0.2, 0.8, Math.min(1, budFill)) * lerp(0.6, 1, mature), 1000), shape: 'small', ripeness });
      }
    }
  }
  // Waiting for long nights: two white hairs where a leaf meets the stem, among the small extras
  // that males.push holds.
  if (look.waitingForNight && !flowering && !dead) {
    const node = stemAt(0.84);
    males.push({ id: 'w-hairs', in: '', x: round(node.x + 3), y: round(node.y), hairs: true });
  }
  if (flowering && !dead) {
    // The main bud at the top, the part a grower watches.
    const top = stemAt(0.97);
    const before = stemAt(0.9);
    const long = lerp(6, Math.max(18, height * 0.3), budFill);
    buds.push({ id: 'top', in: '', x: round(top.x), y: round(top.y), turn: round(deg(Math.atan2(top.x - before.x, -(top.y - before.y))), 10), scale: round(long / TOP_BUD, 1000), shape: 'top', ripeness });
    // The signs of broken nights sit where the side buds are, which are in a spray that sways.
    const sites = buds.filter((b) => b.id[0] === 'u');
    if (look.nightLeaves) {
      const green = { droop: 0, yellow: 0, burn: 0, shade: 0 };
      for (const b of sites) leaf(`n${b.id}`, b.in, b, b.turn < 0 ? 1 : -1, 'leaf3-side', 9, LONGEST[3], 34, 12, 0, green, 0.5);
    }
    if (look.maleFlowers) {
      // The same few places every time, so a bunch that was there a moment ago is still there.
      const chosen = [...sites].sort((a, b) => own(a.y + a.id.length) - own(b.y + b.id.length)).slice(0, MALE_BUNCHES);
      const open = clamp01(look.malesOpen) >= 1;
      for (const b of chosen) males.push({ id: `m-${b.id}`, in: b.in, x: round(b.x + (b.turn < 0 ? -4 : 4)), y: round(b.y + 5), open });
    }
    return done(long * 0.9);
  }
  return done();
}

const roundAt = (at) => ({ x: round(at.x), y: round(at.y) });
