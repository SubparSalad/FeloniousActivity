// The plant in the closet, grown from rendered leaves and buds (Tools/browser-art/leaves.py).
//
// plant.js draws the plant as one flat drawing, new every time it changes. This one is built once
// and then moved: every leaf and bud is a thing of its own that stays for as long as the plant
// has it. When the simulation says the plant is taller, thirstier or yellower, each leaf is told
// where it now belongs and glides there, and in between it sways by itself. The phone does the
// gliding and swaying without running any of this code, so a resting plant costs nothing.
//
// plantParts() is the plain arithmetic, with no page in it, so a test can check it
// (Tools/prototype/build/liveplant.test.mjs). createLivePlant() puts the parts on the stage.

import { drawnHeightPx } from './plant.js';
import { make, sprite } from './stage.js';

const real = (v) => (Number.isFinite(v) ? v : 0);
const clamp = (v, lo, hi) => Math.max(lo, Math.min(hi, real(v)));
const clamp01 = (v) => clamp(v, 0, 1);
const lerp = (a, b, t) => a + (b - a) * t;
const round = (v, to = 100) => Math.round(v * to) / to;

// A number from 0 to 1 that is always the same for the same leaf, so a plant keeps its own shape
// from hour to hour and from one visit to the next.
const own = (n) => { const x = Math.sin(n * 127.1 + 311.7) * 43758.5453; return x - Math.floor(x); };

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
const RESTS_AT = 6;         // degrees: how far a leaf picture's own stalk points up from level
// How many looks a leaf can have between healthy and all the way gone. Leaves that look the same
// share one picture, so fewer steps is fewer pictures to make; these are too fine to see a step.
const YELLOW_STEPS = 10;
const BURN_STEPS = 8;
const SHADE_STEPS = 6;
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
export function plantParts(look, detail = 'full') {
  const stage = look.stage || 'Seed';
  const none = { stage, dead: false, height: 0, topY: 0, stem: [], sprays: [], leaves: [], twigs: [], buds: [] };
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
  const done = (extra = 0) => ({ stage, dead, height: round(height), topY: round(topY - extra), stem, sprays, leaves, twigs, buds });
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
  if (flowering && !dead) {
    // The main bud at the top, the part a grower watches.
    const top = stemAt(0.97);
    const before = stemAt(0.9);
    const long = lerp(6, Math.max(18, height * 0.3), budFill);
    buds.push({ id: 'top', in: '', x: round(top.x), y: round(top.y), turn: round(deg(Math.atan2(top.x - before.x, -(top.y - before.y))), 10), scale: round(long / TOP_BUD, 1000), shape: 'top', ripeness });
    return done(long * 0.9);
  }
  return done();
}

const roundAt = (at) => ({ x: round(at.x), y: round(at.y) });

// Paints one leaf on a canvas of its own size: green as it was rendered, then as yellow, as burnt
// at the tips and as deep in the shade as the plant says. `fine` is the canvas's share of the
// picture's own size: small leaves get a small one.
export function paintLeaf(canvas, sheet, part, health, fine = 1) {
  const pen = canvas.getContext('2d');
  const wide = canvas.width;
  const high = canvas.height;
  const stamp = () => pen.drawImage(sheet.image, part.at[0], part.at[1], part.size[0], part.size[1], 0, 0, wide, high);
  pen.globalAlpha = 1;
  pen.globalCompositeOperation = 'copy';
  stamp();
  const { yellow = 0, burn = 0, shade = 0 } = health;
  if (yellow <= 0.01 && burn <= 0.01 && shade <= 0.01) return;
  if (yellow > 0.01) {
    // The color of a sick leaf over the light and dark of the healthy one, so it keeps its veins.
    // Then paler: somebody who can't tell red from green still sees a pale leaf among dark ones.
    pen.globalCompositeOperation = 'color';
    pen.globalAlpha = Math.min(1, yellow * 1.1);
    pen.fillStyle = '#c4ae3a';
    pen.fillRect(0, 0, wide, high);
    pen.globalCompositeOperation = 'soft-light';
    pen.globalAlpha = yellow * 0.7;
    pen.fillStyle = '#fff0a8';
    pen.fillRect(0, 0, wide, high);
  }
  if (burn > 0.01 && part.tips) {
    // Burn starts at the end of each finger and eats its way in.
    pen.globalCompositeOperation = 'source-over';
    pen.globalAlpha = 1;
    for (const [tipX, tipY, long] of part.tips) {
      const x = (tipX - part.stands[0]) * part.per * fine;
      const y = (tipY - part.stands[1]) * part.per * fine;
      const reach = Math.max(3 * fine, burn * 0.62 * long * part.per * fine);
      const scorch = pen.createRadialGradient(x, y, 0, x, y, reach);
      scorch.addColorStop(0, 'rgba(34,17,7,0.97)');
      scorch.addColorStop(0.55, 'rgba(92,52,16,0.92)');
      scorch.addColorStop(0.8, 'rgba(150,104,30,0.5)');
      scorch.addColorStop(1, 'rgba(150,104,30,0)');
      pen.fillStyle = scorch;
      pen.fillRect(x - reach, y - reach, reach * 2, reach * 2);
    }
  }
  if (shade > 0.01) {
    // Shade is cooler as well as darker: the lamp's warm light doesn't reach down here.
    pen.globalCompositeOperation = 'multiply';
    pen.globalAlpha = Math.min(1, shade);
    pen.fillStyle = '#39493f';
    pen.fillRect(0, 0, wide, high);
  }
  // Keep only what is leaf: the colors above were laid over the whole box.
  pen.globalCompositeOperation = 'destination-in';
  pen.globalAlpha = 1;
  stamp();
}

// A healthy leaf in full light is shown straight off the sheet. Any other (shaded, yellowing,
// burnt) is painted once, on a scrap of canvas, and kept as a still picture that every leaf with
// the same look shares. A canvas for each leaf would do the same job, and did at first: but a slow
// phone has to hand every canvas on the page to the screen again for each frame the page makes,
// and eighty of them cost it more than everything else in the closet together.
export function createLeafPictures(sheet) {
  const made = new Map();   // look -> { url, ready }
  const scrap = document.createElement('canvas');
  const lookOf = (p) => `${p.picture}/${p.fine}/${p.yellow}/${p.burn}/${p.shade}`;
  return {
    plain: (p) => !(p.yellow > 0.01 || p.burn > 0.01 || p.shade > 0.01),
    lookOf,

    // The picture for a leaf that looks like `p`: { url, ready }. `url` is empty until it is made;
    // `ready` is a promise of it.
    of(p) {
      const look = lookOf(p);
      let have = made.get(look);
      if (have) return have;
      const part = sheet.parts[p.picture];
      scrap.width = Math.max(1, Math.round(part.size[0] * p.fine));
      scrap.height = Math.max(1, Math.round(part.size[1] * p.fine));
      paintLeaf(scrap, sheet, part, p, p.fine);
      have = { url: '', ready: null };
      have.ready = new Promise((resolve) => {
        // The page is only told once the picture can be shown at once, so no leaf blinks as it changes.
        const keep = (url) => {
          const probe = new Image();
          probe.onload = probe.onerror = () => { have.url = url; resolve(url); };
          probe.src = url;
        };
        if (scrap.toBlob) scrap.toBlob((blob) => keep(blob ? URL.createObjectURL(blob) : scrap.toDataURL()), 'image/png');
        else keep(scrap.toDataURL());
      });
      made.set(look, have);
      return have;
    },

    // Resolves when every picture asked for so far can be shown.
    settled: () => Promise.all([...made.values()].map((have) => have.ready)),

    // Lets go of the pictures no leaf wears any more. `worn` is the set of looks still on the plant.
    sweep(worn) {
      for (const [look, have] of made) {
        if (worn.has(look) || !have.url) continue;
        made.delete(look);
        // A leaf that is fading out may still wear it for a moment.
        setTimeout(() => URL.revokeObjectURL(have.url), 2000);
      }
    },
  };
}

// Where each kind of part is told to be. A part that has just come out starts `tiny` and unfurls.
const place = {
  spray: (p, tiny) => `translate(${p.x}px,${p.y}px) scale(${tiny ? 0.02 : 1})`,
  stem: (p) => `translate(${p.x}px,${p.y}px) rotate(${p.turn}deg) scale(${round(p.wide / 10, 1000)},${round(p.long / 100, 1000)})`,
  twig: (p, tiny) => `translate(${p.x}px,${p.y}px) rotate(${p.turn}deg) scale(${round(p.wide / 10, 1000)},${tiny ? 0.001 : round(p.long / 100, 1000)})`,
  leaf: (p) => `translate(${p.x}px,${p.y}px) scaleX(${p.flip}) rotate(${p.turn}deg)`,
  stalk: (p, tiny) => `scaleX(${tiny ? 0.01 : Math.max(0.01, p.stalk)})`,
  blade: (p, tiny) => `translateX(${tiny ? 0 : p.stalk}px) rotate(${p.drop}deg) scale(${tiny ? 0.02 : p.scale},${tiny ? 0.02 : round(p.scale * p.squeeze, 1000)})`,
  bud: (p, tiny) => `translate(${p.x}px,${p.y}px) rotate(${p.turn}deg) scale(${tiny ? 0.02 : p.scale})`,
};

// Puts a plant on the stage. `sheet` is the plant's pictures, loaded (stage.js). Returns
// { node, show(look, how), react(kind), topY }: call show() whenever the plant's look changes.
// `detail` is 'full', or 'light' for a phone that is short of breath: the leaves along the
// branches are left out, which is two thirds of everything there is to move.
export function createLivePlant(sheet, detail = 'full') {
  const node = make('div', 'plant');
  const behind = make('div', 'plant-layer', node);
  const stalk = make('div', 'plant-layer', node);
  const front = make('div', 'plant-layer', node);
  const crown = make('div', 'plant-layer', node);
  const shown = new Map(); // id -> { kind, box, ... } for every part on the stage
  const pictures = createLeafPictures(sheet);
  let last = '';
  let parts = plantParts({ stage: 'Seed' });

  const sway = (box, every, from, far) => {
    const swing = make('div', `sway sway-${far}`, box);
    swing.style.animationDuration = `${every}s`;
    swing.style.animationDelay = `-${from}s`;
    return swing;
  };
  const inside = (p) => (p.in && shown.get(`${p.in}spray`) ? shown.get(`${p.in}spray`).swing : null);

  const add = {
    spray: (p) => {
      const box = make('div', 'spray', p.behind ? behind : front);
      return { box, swing: sway(box, p.every, p.from, p.far), behind: p.behind };
    },
    stem: () => ({ box: make('div', 'stem', stalk) }),
    twig: (p) => ({ box: make('div', 'stem twig', inside(p)) }),
    leaf: (p) => {
      const box = make('div', 'leaf', inside(p));
      const bare = make('div', 'stalk', box);
      const blade = make('div', 'blade', box);
      const face = sprite(sheet, p.picture, blade);
      return { box, bare, blade, face, offSheet: face.style.cssText, picture: p.picture, look: '' };
    },
    bud: (p) => {
      const box = make('div', 'bud', inside(p) || crown);
      const within = p.in ? box : sway(box, 7, round(own(p.x + 3) * 6, 10), 1);
      const stages = {};
      // The main bud ripens before your eyes, one look fading into the next. The small ones just change.
      for (const ripeness of p.in ? [p.ripeness] : ['young', 'ripe', 'over']) stages[ripeness] = sprite(sheet, `bud-${p.shape}-${ripeness}`, within);
      return { box, stages, picture: p.in ? p.ripeness : '' };
    },
  };

  function put(have, p, tiny) {
    have.box.style.transform = place[p.kind](p, tiny);
    if (p.kind === 'leaf') {
      have.bare.style.transform = place.stalk(p, tiny);
      have.blade.style.transform = place.blade(p, tiny);
      const look = pictures.lookOf(p);
      if (look !== have.look) {
        have.look = look;
        const wear = (url) => {
          // By the time a picture is ready the leaf may look different again: then that one is on its way.
          if (have.look !== look || !url) return;
          have.face.style.backgroundImage = `url("${url}")`;
          have.face.style.backgroundSize = '100% 100%';
          have.face.style.backgroundPosition = '0 0';
        };
        if (pictures.plain(p)) have.face.style.cssText = have.offSheet;
        else { const made = pictures.of(p); if (made.url) wear(made.url); else made.ready.then(wear); }
      }
    } else if (p.kind === 'bud') {
      for (const [ripeness, picture] of Object.entries(have.stages)) picture.style.opacity = ripeness === p.ripeness ? 1 : 0;
    }
  }

  return {
    node,
    get topY() { return parts.topY; },
    // Resolves when every leaf wears the picture it was told to: the moment to show a plant for the first time.
    settled: () => pictures.settled(),

    // how: 'now' (no gliding: a game was just loaded), 'grow' (a slow rise: a night's growth) or nothing.
    show(look, how = '') {
      const next = plantParts(look, detail);
      const key = JSON.stringify(next);
      if (key === last) return;
      last = key;
      parts = next;
      node.classList.toggle('dead', next.dead);
      node.classList.toggle('now', how === 'now');
      node.classList.toggle('slow', how === 'grow');
      // Sprays first: the leaves, twigs and buds after them are put inside.
      const wanted = new Map();
      for (const [kind, list] of [['spray', next.sprays], ['stem', next.stem], ['twig', next.twigs], ['leaf', next.leaves], ['bud', next.buds]]) {
        for (const p of list) wanted.set(p.id + kind, { ...p, kind });
      }

      // A part the plant no longer has fades and goes. One whose picture changed is made anew.
      for (const [id, have] of shown) {
        const p = wanted.get(id);
        const same = p && (p.kind !== 'leaf' || have.picture === p.picture) && (p.kind !== 'bud' || !p.in || have.picture === p.ripeness)
          && (p.kind !== 'spray' || have.behind === p.behind) && (!p.in || have.box.parentNode === inside(p));
        if (same) continue;
        shown.delete(id);
        if (how === 'now' || !p) have.box.remove();
        else { have.box.classList.add('going'); setTimeout(() => have.box.remove(), 500); }
      }

      const fresh = [];
      for (const [id, p] of wanted) {
        let have = shown.get(id);
        if (!have) {
          if (p.in && !shown.get(`${p.in}spray`)) continue;
          have = add[p.kind](p);
          have.kind = p.kind;
          shown.set(id, have);
          // A new part starts tiny where it will sit, and unfurls. (What is in a new spray comes out with it.)
          if (how !== 'now' && p.kind !== 'stem' && !(p.in && fresh.some(([, parent]) => parent.kind === 'spray' && parent.id === p.in))) {
            put(have, p, true);
            fresh.push([have, p]);
            continue;
          }
        }
        put(have, p, false);
      }
      if (fresh.length) {
        // Let the page take in the tiny start before it is told the real place, or nothing would move.
        void node.offsetWidth;
        for (const [have, p] of fresh) put(have, p, false);
      }
      if (how === 'now') { void node.offsetWidth; node.classList.remove('now'); }
      pictures.sweep(new Set(next.leaves.map(pictures.lookOf)));
    },

    // A moment of joy: the plant bobs. `kind` is 'perk' (it was watered) or 'cheer' (it reached a new stage).
    react(kind) {
      node.classList.remove('perk', 'cheer');
      void node.offsetWidth;
      node.classList.add(kind);
    },
  };
}
