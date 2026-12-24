// The closet's living things, drawn from the simulation's look values: the pot
// and its soil, the plant, and the lamp with its pool of light.
//
// Numbers in, SVG text out. Nothing in this file knows the game's rules or
// changes anything: the simulation decides how the plant is doing, and this
// only shows it.
//
// The design rule (docs/ui/README.md) is "no meters". So the plant has to show
// its own health in ways that still read without colour:
//   - thirsty or drowning: the leaves hang (the soil tells the two apart:
//     pale and cracked when dry, dark and shiny with a puddle when soaked)
//   - poor health: leaves turn yellow from the bottom up, with spots
//   - lamp too close: the top leaves' tips curl up and go dark and crispy
//   - lamp too far: long thin stems with the leaves far apart
//   - flowering and ripe: buds that fatten, then grow orange hairs
//   - waiting for long nights: two white hairs where a leaf meets the stem
//   - broken nights: male flowers, small bunches of balls that swell and open pale
//   - pollen: fatter buds with brown hairs and seeds in them, pale and then dark
//
// Everything is drawn around one origin: the middle of the soil's surface.
// Up is negative y, as in every SVG.

export const PX_PER_CM = 2.5;

// A value that isn't a real number counts as 0, so one bad number can't break the picture.
const real = (v) => (Number.isFinite(v) ? v : 0);
const clamp = (v, lo, hi) => Math.max(lo, Math.min(hi, real(v)));
const clamp01 = (v) => clamp(v, 0, 1);
const lerp = (a, b, t) => a + (b - a) * t;
const rad = (deg) => (deg * Math.PI) / 180;
const f1 = (n) => (Math.round(n * 10) / 10).toString();

function hexToRgb(hex) {
  const n = parseInt(hex.slice(1), 16);
  return [(n >> 16) & 255, (n >> 8) & 255, n & 255];
}

// A colour part of the way from one hex colour to another.
export function mix(from, to, t) {
  const a = hexToRgb(from);
  const b = hexToRgb(to);
  const k = clamp01(t);
  return '#' + a.map((v, i) => Math.round(v + (b[i] - v) * k).toString(16).padStart(2, '0')).join('');
}

// A small repeatable random stream, so the same plant always looks the same
// and never jitters from one drawing to the next.
function stream(seed) {
  let s = seed >>> 0;
  return () => {
    s = (Math.imul(s, 1664525) + 1013904223) >>> 0;
    return s / 4294967296;
  };
}

// The stages, in the simulation's order (PlantSim::EStage).
export const STAGES = ['Seed', 'Seedling', 'Vegetative', 'Flowering', 'Ripe', 'Overripe', 'Dead'];

const GREEN = '#5d9c47';
const GREEN_DARK = '#3f7436';
const YELLOW = '#cfc352';
const STRAW = '#b79a4a';
const CRISP = '#3d2716';
const DEAD = '#6f5a3c';
const BUD = '#9cc96a';
const BUD_SHADE = '#6f9b47';
const HAIR = '#e08a2e';
const WHITE_HAIR = '#f7f5e8';
const MALE_BUNCHES = 6;     // how many bunches of male flowers show at once, as on the live plant

// How tall the plant is drawn. True to scale from 15 cm up; below that a
// sprout is drawn a little bigger than life, or a 2 cm seedling would be five
// pixels on a phone and nobody would see the first payoff of the game.
export function drawnHeightPx(heightCm) {
  const cm = Math.max(0, real(heightCm));
  const shown = cm >= 15 ? cm : 6 + cm * 0.6;
  return shown * PX_PER_CM;
}

// One leaflet: a lens shape from its base along a direction, with gravity
// pulling the tip down when the plant droops.
function leaflet(bx, by, angle, length, halfWidth, sag) {
  const dx = Math.cos(angle);
  const dy = -Math.sin(angle);
  const nx = -dy;
  const ny = dx;
  const drop = sag * length;
  const tipX = bx + dx * length;
  const tipY = by + dy * length + drop * 0.45;
  const c1x = bx + dx * length * 0.35 + nx * halfWidth;
  const c1y = by + dy * length * 0.35 + ny * halfWidth + drop * 0.05;
  const c2x = bx + dx * length * 0.75 + nx * halfWidth * 0.8;
  const c2y = by + dy * length * 0.75 + ny * halfWidth * 0.8 + drop * 0.25;
  const c3x = bx + dx * length * 0.75 - nx * halfWidth * 0.8;
  const c3y = by + dy * length * 0.75 - ny * halfWidth * 0.8 + drop * 0.25;
  const c4x = bx + dx * length * 0.35 - nx * halfWidth;
  const c4y = by + dy * length * 0.35 - ny * halfWidth + drop * 0.05;
  return {
    d: `M${f1(bx)} ${f1(by)}C${f1(c1x)} ${f1(c1y)} ${f1(c2x)} ${f1(c2y)} ${f1(tipX)} ${f1(tipY)}`
      + `C${f1(c3x)} ${f1(c3y)} ${f1(c4x)} ${f1(c4y)} ${f1(bx)} ${f1(by)}Z`,
    tipX,
    tipY,
  };
}

// A burnt tip: a short, dark hook that curls up and away from the leaflet's
// end. The curl is the cue that works without colour.
function crispTip(x, y, angle, length, burn) {
  const curl = angle + (Math.cos(angle) >= 0 ? 1 : -1) * rad(35 + 55 * burn);
  const size = Math.max(2.2, length);
  const ex = x + Math.cos(curl) * size;
  const ey = y - Math.sin(curl) * size;
  const mx = x + Math.cos(angle) * size * 0.6;
  const my = y - Math.sin(angle) * size * 0.6;
  return `M${f1(x)} ${f1(y)}Q${f1(mx)} ${f1(my)} ${f1(ex)} ${f1(ey)}`;
}

// A whole fan leaf on its stalk. Returns the SVG for it.
function fanLeaf(o) {
  const { x, y, side, length, lift, droop, yellow, burn, dead, random } = o;
  const elevation = dead ? -78 : lerp(lift, -74, droop);
  const stalkAngle = side > 0 ? rad(elevation) : rad(180 - elevation);
  const stalk = length * (dead ? 0.2 : (o.stalkShare || 0.34));
  const sag = dead ? 0.9 : droop;
  const ex = x + Math.cos(stalkAngle) * stalk;
  const ey = y - Math.sin(stalkAngle) * stalk + sag * stalk * 0.3;

  // The blade tilts a little lower than its stalk, and closes up as it wilts.
  const bladeElevation = elevation - 14 - 8 * sag;
  const bladeAngle = side > 0 ? rad(bladeElevation) : rad(180 - bladeElevation);
  const fingers = length < 12 ? 1 : length < 24 ? 3 : length < 46 ? 5 : 7;
  const spread = rad(lerp(fingers > 5 ? 19 : 23, 9, sag)) * (dead ? 0.5 : 1);
  const middle = (fingers - 1) / 2;
  const shrink = dead ? 0.62 : 1 - 0.3 * burn;

  let fill = mix(GREEN, YELLOW, yellow * 1.15);
  if (yellow > 0.75) fill = mix(fill, STRAW, (yellow - 0.75) * 4);
  if (dead) fill = DEAD;
  const edge = dead ? '#4f3f29' : mix(GREEN_DARK, '#8f8a3c', yellow);

  let blades = '';
  let veins = '';
  let tips = '';
  let spots = '';
  for (let j = 0; j < fingers; j += 1) {
    const off = j - middle;
    const reach = length * (1 - 0.24 * Math.pow(Math.abs(off), 1.1)) * shrink * (0.94 + random() * 0.12);
    const angle = bladeAngle + off * spread * (side > 0 ? 1 : -1);
    const width = reach * (dead ? 0.09 : lerp(0.17, 0.11, sag));
    const part = leaflet(ex, ey, angle, reach, width, sag * 0.55);
    blades += part.d;
    if (reach > 14 && !dead) veins += `M${f1(ex)} ${f1(ey)}L${f1(lerp(ex, part.tipX, 0.8))} ${f1(lerp(ey, part.tipY, 0.8))}`;
    if (burn > 0.04 && !dead) {
      tips += crispTip(part.tipX, part.tipY, angle, reach * 0.34 * burn + 1.5, burn);
    }
    if (yellow > 0.35 && !dead && reach > 9 && random() < 0.75) {
      const along = 0.35 + random() * 0.35;
      const sx = ex + (part.tipX - ex) * along;
      const sy = ey + (part.tipY - ey) * along;
      spots += `<circle cx="${f1(sx)}" cy="${f1(sy)}" r="${f1(0.7 + yellow * 0.9)}"/>`;
    }
  }

  const stalkWidth = clamp(length * 0.045, 0.9, 2.2);
  let out = `<path d="M${f1(x)} ${f1(y)}L${f1(ex)} ${f1(ey)}" stroke="${edge}" stroke-width="${f1(stalkWidth)}" stroke-linecap="round" fill="none"/>`;
  out += `<path d="${blades}" fill="${fill}" stroke="${edge}" stroke-width="0.7" stroke-linejoin="round"/>`;
  if (veins) out += `<path d="${veins}" stroke="${edge}" stroke-width="0.5" fill="none" opacity="0.7"/>`;
  if (spots) out += `<g fill="#7a5a26" opacity="0.85">${spots}</g>`;
  if (tips) {
    out += `<path d="${tips}" fill="none" stroke="${CRISP}" stroke-width="${f1(1.6 + burn * 1.6)}" stroke-linecap="round"/>`;
  }
  return out;
}

// A bud: a stack of small swollen shapes along a direction. Ripe buds grow
// orange hairs and a frost of pale dots; overripe ones go amber.
function bud(x, y, angle, length, width, ripeness, random, seeded) {
  const dx = Math.cos(angle);
  const dy = -Math.sin(angle);
  const count = Math.max(2, Math.round(length / Math.max(3, width * 0.55)));
  const base = ripeness > 1 ? mix(BUD, '#a8924a', ripeness - 1) : BUD;
  const shade = ripeness > 1 ? mix(BUD_SHADE, '#7a6a32', ripeness - 1) : BUD_SHADE;
  let shapes = '';
  let creases = '';
  let hairs = '';
  let frost = '';
  let seeds = '';
  for (let i = 0; i < count; i += 1) {
    const t = count === 1 ? 0 : i / (count - 1);
    const cx = x + dx * length * t + (random() - 0.5) * width * 0.25;
    const cy = y + dy * length * t + (random() - 0.5) * width * 0.15;
    const r = (width / 2) * lerp(1, 0.5, t) * (0.9 + random() * 0.2);
    shapes += `<ellipse cx="${f1(cx)}" cy="${f1(cy)}" rx="${f1(r)}" ry="${f1(r * 0.82)}"/>`;
    // The underside of each calyx, so a solid bud still looks bumpy.
    if (r > 2.4) creases += `M${f1(cx - r * 0.7)} ${f1(cy + r * 0.3)}q${f1(r * 0.7)} ${f1(r * 0.55)} ${f1(r * 1.4)} 0`;
    if (seeded && i % 2 === 0) seeds += `<ellipse cx="${f1(cx)}" cy="${f1(cy)}" rx="${f1(Math.max(1, r * 0.4))}" ry="${f1(Math.max(1.3, r * 0.54))}"/>`;
    if (ripeness > 0.55) {
      const strands = r > 3 ? 2 : 1;
      for (let h = 0; h < strands; h += 1) {
        const a = angle + (random() - 0.5) * 2.4;
        const hl = r * (0.9 + random() * 0.7) * clamp01((ripeness - 0.4) * 1.8);
        hairs += `M${f1(cx)} ${f1(cy)}l${f1(Math.cos(a) * hl)} ${f1(-Math.sin(a) * hl)}`;
      }
      if (r > 2.4) frost += `<circle cx="${f1(cx - r * 0.3)}" cy="${f1(cy - r * 0.3)}" r="0.7"/>`;
    }
  }
  // A tapered core under the calyxes fills the space between them, up to a rounded tip. All the
  // shapes are drawn with an outline and then again without one, so only the outside edge shows.
  const point = (along, side) => `${f1(x + dx * along - dy * side)} ${f1(y + dy * along + dx * side)}`;
  const low = width * 0.36;
  const high = width * 0.18;
  const core = `<path class="bud-core" d="M${point(0, low)}Q${point(length / 2, width * 0.34)} ${point(length, high)}Q${point(length + high * 2, 0)} ${point(length, -high)}Q${point(length / 2, -width * 0.34)} ${point(0, -low)}Z"/>`;
  let out = `<g fill="${base}" stroke="${shade}" stroke-width="1.4">${core}${shapes}</g><g fill="${base}">${core}${shapes}</g>`;
  if (creases) out += `<path d="${creases}" stroke="${shade}" stroke-width="0.7" stroke-linecap="round" fill="none"/>`;
  if (hairs) {
    const hairColour = seeded ? '#8a5424' : ripeness > 1 ? mix(HAIR, '#7d4a1c', ripeness - 1) : HAIR;
    out += `<path d="${hairs}" stroke="${hairColour}" stroke-width="0.9" stroke-linecap="round" fill="none"/>`;
  }
  if (frost) out += `<g fill="#f6f8ee" opacity="0.9">${frost}</g>`;
  if (seeds) out += `<g class="seeds" fill="${seeded === 'dark' ? '#47290f' : '#ece3b4'}" stroke="${seeded === 'dark' ? '#140a02' : '#8a8048'}" stroke-width="0.7">${seeds}</g>`;
  return `<g class="bud">${out}</g>`;
}

// A bunch of male flowers: three little balls on short stalks, green while shut,
// bigger and pale once open. The same shape and colours as the live plant's
// (nights/dark.css).
function maleBunch(x, y, open) {
  const r = open ? 2.7 : 2.1;
  const balls = [[0, 0], [4, 2], [1, 5]].map(([dx, dy]) => [x + dx, y + dy]);
  let out = `<path d="${balls.map(([bx, by]) => `M${f1(x + 1)} ${f1(y - 3)}L${f1(bx)} ${f1(by)}`).join('')}" stroke="#6f9a43" stroke-width="0.8" fill="none"/>`;
  out += `<g fill="${open ? '#c9bf6a' : '#7d9a3e'}" stroke="${open ? '#8a8a3a' : '#55702a'}" stroke-width="0.6">`;
  out += balls.map(([bx, by]) => `<circle cx="${f1(bx)}" cy="${f1(by)}" r="${r}"/>`).join('') + '</g>';
  out += `<g fill="${open ? '#f3e9a8' : '#c6d68a'}">`;
  out += balls.map(([bx, by]) => `<circle cx="${f1(bx - 0.6)}" cy="${f1(by - 0.6)}" r="${f1(r * 0.4)}"/>`).join('') + '</g>';
  return `<g class="male-flowers">${out}</g>`;
}

// The plant. look holds the simulation's look values:
//   stage (a name from STAGES), size 0 to 1, heightCm, budFill, droop,
//   yellowing, tipBurn, legginess (each 0 to 1), waitingForNight, maleFlowers
//   (true or false) and malesOpen (0 to 1).
// Returns { svg, topY }: topY is where the top of the plant is, for the light.
export function drawPlant(look) {
  const stage = look.stage || 'Seed';
  if (stage === 'Seed') return { svg: '', topY: 0 };

  const dead = stage === 'Dead';
  const size = clamp01(look.size);
  const droop = clamp01(look.droop);
  const yellowing = clamp01(look.yellowing);
  const tipBurn = clamp01(look.tipBurn);
  const leggy = clamp01(look.legginess);
  const height = drawnHeightPx(look.heightCm);
  const random = stream(7919);

  // The stem: a gentle curve that leans and nods as the plant wilts.
  const lean = dead ? height * 0.38 : droop * height * 0.1;
  const nod = dead ? height * 0.3 : droop * height * 0.05;
  const topX = lean + (random() - 0.5) * 2;
  const topY = -height + nod;
  const bendX = (random() - 0.5) * height * 0.06 - lean * 0.2;
  const stemAt = (t) => {
    const u = 1 - t;
    return {
      x: 2 * u * t * bendX + t * t * topX,
      y: 2 * u * t * (-height * 0.55) + t * t * topY,
    };
  };
  const stemWidth = clamp(1.3 + size * 4.6, 1.3, 6) * (1 - 0.4 * leggy);
  const stemColour = dead ? '#5b4a31' : mix(GREEN_DARK, '#8a8a3e', yellowing * 0.8);
  let out = `<path d="M0 0Q${f1(bendX)} ${f1(-height * 0.55)} ${f1(topX)} ${f1(topY)}" stroke="${stemColour}" stroke-width="${f1(stemWidth)}" stroke-linecap="round" fill="none"/>`;

  if (stage === 'Seedling') {
    // Two round seed leaves, and the first pair of real ones once it has grown a little.
    const top = stemAt(1);
    const span = clamp(5 + size * 60, 5, 11);
    const tilt = lerp(8, -50, droop);
    const seedLeaf = mix('#79b85a', YELLOW, yellowing);
    for (const side of [1, -1]) {
      const a = side > 0 ? rad(tilt) : rad(180 - tilt);
      const part = leaflet(top.x, top.y, a, span, span * 0.42, droop * 0.5);
      out += `<path d="${part.d}" fill="${dead ? DEAD : seedLeaf}" stroke="${dead ? '#4f3f29' : GREEN_DARK}" stroke-width="0.6"/>`;
    }
    if (size > 0.05 && !dead) {
      const mid = stemAt(0.62);
      for (const side of [1, -1]) {
        out += fanLeaf({ x: mid.x, y: mid.y, side, length: 6 + size * 50, lift: 30, droop, yellow: yellowing, burn: tipBurn, dead, random });
      }
    }
    return { svg: out, topY };
  }

  // Pairs of leaves up the stem. A leggy plant has fewer of them, farther apart.
  const pairs = Math.max(2, Math.round(lerp(2.4, 6.4, size) * (1 - 0.38 * leggy)));
  const biggest = lerp(16, 62, Math.sqrt(size)) * (1 - 0.3 * leggy);
  const flowering = stage === 'Flowering' || stage === 'Ripe' || stage === 'Overripe';
  const budFill = clamp(look.budFill || 0, 0, 1.2);
  const ripeness = stage === 'Ripe' ? 1 : stage === 'Overripe' ? 1.7 : 0.25 + budFill * 0.3;
  const swell = look.seeded ? 1.15 : 1; // a bud with seeds in it is rounder
  let leaves = '';
  let buds = '';
  const sites = []; // where a side bud sits, which is where male flowers grow
  for (let i = 0; i < pairs; i += 1) {
    const t = pairs === 1 ? 0.6 : lerp(0.2, 0.93, i / (pairs - 1));
    const at = stemAt(t);
    const profile = (0.55 + 0.45 * Math.sin(Math.PI * clamp01((t - 0.02) / 0.92))) * (1 - 0.3 * t * t);
    const length = Math.max(7, biggest * profile * (flowering ? 1 - 0.18 * t : 1));
    // Yellow climbs from the bottom; burn comes down from the top, nearest the lamp.
    const yellow = clamp01(yellowing * 1.7 - t * 0.7);
    const burn = clamp01(tipBurn * 1.9 - (1 - t) * 0.9);
    const lift = lerp(4, 42, t);
    const droopHere = clamp01(droop * (1.15 - 0.3 * t));
    for (const side of i % 2 === 0 ? [1, -1] : [-1, 1]) {
      leaves += fanLeaf({
        x: at.x, y: at.y, side, length: length * (0.92 + random() * 0.16), lift: lift + (random() - 0.5) * 10,
        stalkShare: lerp(0.5, 0.26, t), droop: droopHere, yellow, burn, dead, random,
      });
    }
    if (flowering && !dead && t > 0.42) {
      for (const side of [1, -1]) {
        sites.push({ x: at.x + side * (stemWidth * 0.5 + 4), y: at.y + 5 });
        if (budFill <= 0.03) continue;
        const a = side > 0 ? rad(50) : rad(130);
        buds += bud(at.x + side * stemWidth * 0.5, at.y, a, lerp(3, 17, budFill) * t, lerp(3, 12, budFill) * t * swell, ripeness, random, look.seeded);
      }
    }
  }
  out += leaves;
  if (flowering && !dead) {
    // The main bud at the top, the part a grower watches.
    const top = stemAt(0.97);
    const before = stemAt(0.9);
    const angle = Math.atan2(-(top.y - before.y), top.x - before.x);
    const length = lerp(6, Math.max(18, height * 0.3), budFill);
    out += buds + bud(top.x, top.y, angle, length, lerp(4.5, 23, budFill) * swell, ripeness, random, look.seeded);
    // Male flowers go on last, in front of the buds, from the top of the plant down.
    if (look.maleFlowers) {
      const open = clamp01(look.malesOpen) >= 1;
      for (const site of sites.slice(-MALE_BUNCHES)) out += maleBunch(site.x, site.y, open);
    }
    return { svg: out, topY: topY - length * 0.9 };
  }
  // Waiting for long nights: two white hairs where a leaf meets the stem.
  if (look.waitingForNight && !dead) {
    const node = stemAt(0.84);
    const x = node.x + 3;
    out += `<path class="white-hairs" d="M${f1(x)} ${f1(node.y)}l-3 -6.4M${f1(x + 1)} ${f1(node.y)}l3.3 -6.2" stroke="${WHITE_HAIR}" stroke-width="1.4" stroke-linecap="round" fill="none"/>`;
  }
  return { svg: out, topY };
}

// The pot and its soil. pot holds:
//   hasSoil, planted (a seed is in), water 0 to 1, soaked (the roots have been
//   kept too wet), dripping (water is running out of the bottom right now),
//   puddle 0 to 1 (how much water has collected under it).
const POT_TOP = 34;
const POT_BOTTOM = 28;
const POT_HEIGHT = 58;

export function soilColour(water) {
  const w = clamp01(water);
  if (w < 0.3) return mix('#b9a78c', '#8d7354', w / 0.3);
  if (w < 0.6) return mix('#8d7354', '#553f2c', (w - 0.3) / 0.3);
  return mix('#553f2c', '#2e2119', (w - 0.6) / 0.4);
}

export function drawPot(pot) {
  const water = clamp01(pot.water);
  let out = '';
  // The puddle under the pot, drawn first so the pot stands in it.
  const puddle = clamp01(pot.puddle || (pot.dripping ? 0.5 : 0));
  if (puddle > 0.02) {
    const r = 26 + puddle * 34;
    out += `<ellipse cx="6" cy="${POT_HEIGHT + 4}" rx="${f1(r)}" ry="${f1(4 + puddle * 5)}" fill="#1f2a36" opacity="0.9"/>`;
    out += `<ellipse cx="${f1(r * 0.3)}" cy="${POT_HEIGHT + 3}" rx="${f1(r * 0.35)}" ry="1.4" fill="#9fc4e6" opacity="0.55"/>`;
  }
  // The pot: a gray fabric tub. A damp ring climbs its side when it is soaked.
  out += `<path d="M${-POT_TOP} 0L${-POT_BOTTOM} ${POT_HEIGHT}Q0 ${POT_HEIGHT + 7} ${POT_BOTTOM} ${POT_HEIGHT}L${POT_TOP} 0Z" fill="#4c525c" stroke="#6f7784" stroke-width="1.5"/>`;
  if (pot.hasSoil && (pot.soaked || water > 0.85)) {
    const up = pot.soaked ? 20 : 10;
    out += `<path d="M${-POT_BOTTOM - 1} ${POT_HEIGHT - up}Q0 ${POT_HEIGHT - up + 6} ${POT_BOTTOM + 1} ${POT_HEIGHT - up}L${POT_BOTTOM} ${POT_HEIGHT}Q0 ${POT_HEIGHT + 7} ${-POT_BOTTOM} ${POT_HEIGHT}Z" fill="#2c3138" opacity="0.75"/>`;
  }
  out += `<path d="M${-POT_TOP + 9} 14v8M${POT_TOP - 9} 14v8" stroke="#6f7784" stroke-width="3" stroke-linecap="round"/>`;

  // The top: empty and dark, or soil whose colour is the water meter the game doesn't have.
  if (!pot.hasSoil) {
    out += `<ellipse cx="0" cy="0" rx="${POT_TOP}" ry="8" fill="#22252a" stroke="#6f7784" stroke-width="1.5"/>`;
    return out;
  }
  const colour = soilColour(water);
  out += `<ellipse cx="0" cy="0" rx="${POT_TOP}" ry="8" fill="${colour}" stroke="#6f7784" stroke-width="1.5"/>`;
  if (water < 0.3) {
    // Dry soil cracks.
    const fade = f1(1 - water / 0.3);
    out += `<path d="M-22 -1l7 3 5-3 6 4M4 -4l5 3 8-1 6 3M-9 4l6 1 7-2" stroke="#6f5b42" stroke-width="0.9" fill="none" opacity="${fade}"/>`;
  }
  if (water > 0.72) {
    // Wet soil shines.
    const shine = f1(clamp01((water - 0.72) / 0.2) * (pot.soaked ? 0.75 : 0.5));
    out += `<ellipse cx="-11" cy="-2" rx="12" ry="2.2" fill="#dfeaf2" opacity="${shine}"/>`;
    out += `<ellipse cx="14" cy="3" rx="6" ry="1.3" fill="#dfeaf2" opacity="${shine}"/>`;
  }
  if (pot.planted) {
    // The dimple where the seed went in.
    out += `<ellipse cx="0" cy="0.5" rx="5" ry="1.8" fill="${mix(colour, '#000000', 0.35)}"/>`;
  }
  if (pot.dripping) {
    out += '<g class="drips" fill="#9fc4e6">'
      + `<circle class="drip d1" cx="-12" cy="${POT_HEIGHT + 2}" r="1.6"/>`
      + `<circle class="drip d2" cx="9" cy="${POT_HEIGHT + 3}" r="1.4"/>`
      + `<circle class="drip d3" cx="20" cy="${POT_HEIGHT + 1}" r="1.3"/></g>`;
  }
  return out;
}

// The lamp and its light. lamp holds:
//   on, heightCm (above the soil), distanceCm (to the top of the plant),
//   bestCm and burnCm (the lamp's best and burn distances).
// topY is where the light lands: the top of the plant, or the soil.
export const LAMP_WIDTH = 78;

export function lampY(heightCm) {
  return -real(heightCm) * PX_PER_CM;
}

// The gradients the light is drawn with. Put this once inside the scene's <defs>.
export const LIGHT_DEFS = ''
  + '<linearGradient id="fa-cone-warm" x1="0" y1="0" x2="0" y2="1"><stop offset="0" stop-color="#ffdca6" stop-opacity="0.55"/><stop offset="1" stop-color="#ffdca6" stop-opacity="0.07"/></linearGradient>'
  + '<linearGradient id="fa-cone-harsh" x1="0" y1="0" x2="0" y2="1"><stop offset="0" stop-color="#ffffff" stop-opacity="0.8"/><stop offset="1" stop-color="#ffffff" stop-opacity="0.35"/></linearGradient>'
  + '<radialGradient id="fa-pool-warm"><stop offset="0" stop-color="#ffe6bd" stop-opacity="0.85"/><stop offset="0.6" stop-color="#ffdca6" stop-opacity="0.4"/><stop offset="1" stop-color="#ffdca6" stop-opacity="0"/></radialGradient>'
  + '<radialGradient id="fa-pool-harsh"><stop offset="0" stop-color="#ffffff" stop-opacity="1"/><stop offset="0.82" stop-color="#ffffff" stop-opacity="0.9"/><stop offset="1" stop-color="#ffffff" stop-opacity="0"/></radialGradient>';

export function drawLight(lamp, topY) {
  if (!lamp.on) return '';
  const y = lampY(lamp.heightCm);
  const landing = Math.min(real(topY), 0);
  const distance = Math.max(4, real(lamp.distanceCm));
  const best = lamp.bestCm || 40;
  const burn = lamp.burnCm || 25;
  // Farther away: a wide, soft pool. Closer: tight and bright. Too close: harsh white.
  const radius = clamp(18 + distance * 0.95, 22, 125);
  const strength = clamp((best / distance) ** 1.2, 0.3, 1.5);
  const harsh = distance < burn ? clamp01(0.55 + (burn - distance) / burn) : 0;
  const half = LAMP_WIDTH / 2 - 6;
  const cone = `M${-half} ${f1(y)}L${f1(-radius)} ${f1(landing)}L${f1(radius)} ${f1(landing)}L${half} ${f1(y)}Z`;
  const poolRy = Math.max(6, radius * 0.22);
  let out = `<path d="${cone}" fill="url(#fa-cone-warm)" opacity="${f1(clamp(0.45 + 0.4 * strength, 0.4, 1) * (1 - harsh * 0.6))}"/>`;
  out += `<ellipse cx="0" cy="${f1(landing)}" rx="${f1(radius)}" ry="${f1(poolRy)}" fill="url(#fa-pool-warm)" opacity="${f1(clamp(0.35 + 0.5 * strength, 0.3, 1))}"/>`;
  if (harsh > 0) {
    out += `<path d="${cone}" fill="url(#fa-cone-harsh)" opacity="${f1(harsh * 0.55)}"/>`;
    out += `<ellipse cx="0" cy="${f1(landing)}" rx="${f1(radius * 0.92)}" ry="${f1(poolRy * 0.9)}" fill="url(#fa-pool-harsh)" opacity="${f1(0.5 + harsh * 0.5)}"/>`;
  }
  // The rest of the soil gets what spills past the plant.
  if (landing < -6) {
    out += `<ellipse cx="0" cy="0" rx="${f1(clamp(radius * 1.1, 34, 110))}" ry="9" fill="url(#fa-pool-warm)" opacity="${f1(clamp(0.3 * strength, 0.15, 0.45))}"/>`;
  }
  return out;
}

export function drawLamp(lamp, ceilingY) {
  const y = lampY(lamp.heightCm);
  const half = LAMP_WIDTH / 2;
  const glow = lamp.on ? '#ffe2b0' : '#5a606b';
  let out = '';
  // The chain it hangs from, with links so it reads as something to pull.
  out += `<path d="M0 ${f1(ceilingY)}V${f1(y - 16)}" stroke="#8a93a1" stroke-width="2" stroke-dasharray="5 3"/>`;
  out += `<path d="M-14 ${f1(y - 12)}L0 ${f1(y - 22)}L14 ${f1(y - 12)}" stroke="#8a93a1" stroke-width="1.6" fill="none"/>`;
  out += `<rect x="${-half}" y="${f1(y - 13)}" width="${LAMP_WIDTH}" height="11" rx="3" fill="#59606b" stroke="#8a93a1" stroke-width="1.5"/>`;
  out += `<rect x="${-half + 5}" y="${f1(y - 3)}" width="${LAMP_WIDTH - 10}" height="4" rx="2" fill="${glow}"/>`;
  return out;
}
