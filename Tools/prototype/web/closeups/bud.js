// The close look at a bud: one trimmed branch end, showing why it is what it is.
//
//   budCloseUp({ trim, health, ripeness, trouble, nicks, seeds, seed })
//     trim     share of the leaves cut clean, 0 to 1. Each eighth missed leaves a
//              ragged leaf or a snipped stalk sticking out of the outline
//     health   the plant's care, 0 to 1: a looser, smaller, paler bud when low
//     ripeness how ripe it was cut: 'early', 'ready' or 'late', or a number where
//              1 is ripe. Early has long straight pale hairs and little frost,
//              ripe has curled orange ones and thick frost, late has short kinked
//              brown ones, fat bracts and amber heads
//     trouble  the worst thing that happened: one of TROUBLES
//     nicks    cuts that went too deep, 0 to 8: flat slices off the side, pale
//              where the blade went through
//     seeds    seeds showing in the bud, 0 to 12
//     seed     which bud: the same number draws the same one
//
// Each trouble shows by its shape, not only its colour:
//     dry      pinched bracts, leaves curled up and crisp, crumbs falling off
//     soaked   the heavy tip flops over, leaves hang down with clawed ends
//     burn     a bleached top with thin spikes and scorched tips
//     weak     small loose buds far apart on a long bare stem
//     hungry   limp leaves yellowing from the edges, one already fallen
//     mold     a dead patch under grey fuzz, with one dry leaf beside it
//
// Fills viewBox "0 0 360 400" (BUD_VIEW). No background: draw it on a panel.

import { COLOR, along, clamp, dots, f1, lerp, mix, rad, real, share, stream } from './kit.js';

export const BUD_VIEW = [360, 400];
export const TROUBLES = ['none', 'dry', 'soaked', 'burn', 'weak', 'hungry', 'mold'];
export const RIPENESS = { early: 0.35, ready: 1, late: 1.7 };

export function ripeness(value) {
  if (typeof value === 'string') return Object.hasOwn(RIPENESS, value) ? RIPENESS[value] : 1;
  return clamp(value, 0, 2, 1);
}

export function hairColour(ripe) {
  if (ripe <= 1) return mix(COLOR.hairEarly, COLOR.hair, (ripe - 0.5) * 2);
  return mix(COLOR.hair, COLOR.hairLate, (ripe - 1) / 0.6);
}

const CX = 180;
const BASE = 304; // about where the lowest bracts sit

// The bud's half-width from its bottom (0) to its tip (1), as a share of the widest.
const PROFILE = [0.64, 0.9, 1, 0.98, 0.9, 0.77, 0.62, 0.45, 0.26];
function profile(t) {
  const p = share(t) * (PROFILE.length - 1);
  const i = Math.min(PROFILE.length - 2, Math.floor(p));
  return lerp(PROFILE[i], PROFILE[i + 1], p - i);
}

// Fixed places, so the same count always lands the same way.
// Missed leaves and stubs: height up the bud, and the way each points.
const MISSED = [[0.18, 197], [0.4, -8], [0.6, 163], [0.72, 22], [0.05, -32], [0.82, 140], [0.5, 36], [0.04, 214]];
// Deep cuts: height, side (-1 left, 1 right) and the slant of the blade.
const NICKS = [[0.27, 1, 20], [0.5, -1, 16], [0.62, 1, 10], [0.76, -1, 28], [0.13, -1, -12], [0.86, 1, 26], [0.3, -1, 6], [0.1, 1, -14]];
// Seeds: height, and place across as a share of the half-width.
const SEEDS = [[0.36, -0.3], [0.54, 0.36], [0.19, 0.22], [0.69, -0.16], [0.45, 0.06], [0.81, 0.12], [0.11, -0.45], [0.29, 0.66], [0.62, -0.62], [0.9, -0.1], [0.51, -0.5], [0.09, 0.52]];

const pt = ([x, y]) => `${f1(x)} ${f1(y)}`;

// Places on a shape that runs from (x, y) toward `angle`: u goes along it (0 to
// 1), v across it (-1 to 1).
const frame = (x, y, angle, length, halfWidth) => (u, v) => {
  const [px, py] = along(x, y, angle, length * u);
  return along(px, py, angle + 90, halfWidth * v);
};

// One swollen bract: a plump teardrop with a point.
const calyx = (at) => `M${pt(at(0, 0))}C${pt(at(-0.08, 1.06))} ${pt(at(0.46, 1.4))} ${pt(at(1, 0.1))}C${pt(at(0.52, -1.2))} ${pt(at(-0.08, -1.06))} ${pt(at(0, 0))}Z`;

// The lit side of a bract: the light comes from the upper left.
const lightSide = (angle) => (Math.cos(rad(angle - 45)) > 0 ? 1 : -1);
function gleam(at, angle) {
  const k = lightSide(angle);
  return `M${pt(at(0.24, 0.36 * k))}Q${pt(at(0.48, 0.98 * k))} ${pt(at(0.8, 0.3 * k))}Q${pt(at(0.5, 0.58 * k))} ${pt(at(0.24, 0.36 * k))}Z`;
}

// The same bract after a drought: pinched, with uneven sides.
const PINCHED = [[0, 0], [0.08, 0.74], [0.28, 0.66], [0.42, 1.04], [0.58, 0.54], [0.76, 0.6], [1, 0], [0.74, -0.6], [0.58, -0.44], [0.4, -1], [0.24, -0.56], [0.08, -0.76]];
const shrivelled = (at, random) => PINCHED.map(([u, v]) => at(u, v * (0.82 + random() * 0.36)));

// One stigma hair: straight when young, curled when ripe, shrivelled when past it.
function hair(x, y, angle, length, ripe, turn, random) {
  const points = [[x, y]];
  let [px, py] = [x, y];
  let heading = angle;
  const old = ripe > 1.3;
  const curl = clamp((ripe - 0.55) / 0.35, 0, 1);
  const coil = curl * (5 + random() * 28);
  const steps = old ? 6 : 5;
  for (let i = 0; i < steps; i += 1) {
    if (old) heading += (i % 2 ? -62 : 62) + turn * 24 + (random() - 0.5) * 30;
    else heading += turn * (7 + coil * i * 0.55) + (random() - 0.5) * curl * 22;
    [px, py] = along(px, py, heading, length / steps);
    points.push([px, py]);
  }
  let d = `M${pt(points[0])}`;
  for (let i = 1; i < points.length - 1; i += 1) {
    d += `Q${pt(points[i])} ${pt([(points[i][0] + points[i + 1][0]) / 2, (points[i][1] + points[i + 1][1]) / 2])}`;
  }
  return `${d}L${pt(points[points.length - 1])}`;
}

// Curves for a leaf's middle line, t from 0 (stalk) to 1 (tip).
const bend = (a, b, c) => (t) => [0, 1].map((i) => (1 - t) ** 2 * a[i] + 2 * (1 - t) * t * b[i] + t * t * c[i]);
const hook = (a, b, c, d) => (t) => [0, 1].map((i) => (1 - t) ** 3 * a[i] + 3 * (1 - t) ** 2 * t * b[i] + 3 * (1 - t) * t * t * c[i] + t ** 3 * d[i]);

// A serrated leaf laid along such a curve. `crumple` makes its edge uneven.
function leaf(spine, halfWidth, teeth = 6, crumple = null) {
  const across = (t) => {
    const [ax, ay] = spine(Math.max(0, t - 0.03));
    const [bx, by] = spine(Math.min(1, t + 0.03));
    const long = Math.hypot(bx - ax, by - ay) || 1;
    return [-(by - ay) / long, (bx - ax) / long];
  };
  const wide = (t) => halfWidth * Math.sin(Math.PI * t ** 0.75);
  const edge = (side) => {
    const points = [];
    for (let i = 1; i < teeth * 2; i += 1) {
      const t = i / (teeth * 2);
      const tooth = i % 2;
      const [x, y] = spine(Math.min(1, t + (tooth ? 0.05 : 0)));
      const [nx, ny] = across(t);
      const w = wide(t) * (tooth ? 1.22 : 0.7) * side * (crumple ? 0.5 + crumple() : 1);
      points.push([x + nx * w, y + ny * w]);
    }
    return points;
  };
  let veins = `M${[0, 0.2, 0.4, 0.6, 0.8, 0.94].map((t) => pt(spine(t))).join('L')}`;
  for (let i = 3; i < teeth * 2 - 2; i += 2) {
    const t = i / (teeth * 2);
    const [x, y] = spine(t - 0.09);
    const [ex, ey] = spine(t + 0.04);
    const [nx, ny] = across(t);
    const w = wide(t) * 0.72;
    veins += `M${pt([ex + nx * w, ey + ny * w])}L${pt([x, y])}L${pt([ex - nx * w, ey - ny * w])}`;
  }
  return { d: `M${[spine(0), ...edge(1), spine(1), ...edge(-1).reverse()].map(pt).join('L')}Z`, veins };
}

const drawLeaf = (shape, fill, edge, vein) => `<path d="${shape.d}" fill="${fill}" stroke="${edge}" stroke-width="1.4" stroke-linejoin="round"/>`
  + `<path d="${shape.veins}" stroke="${vein}" stroke-width="1" stroke-linecap="round" stroke-linejoin="round" fill="none"/>`;

export function budCloseUp(input = {}) {
  const trim = share(input.trim, 1);
  const health = share(input.health, 1);
  const ripe = ripeness(input.ripeness);
  const trouble = TROUBLES.includes(input.trouble) ? input.trouble : 'none';
  const nicks = Math.round(clamp(input.nicks, 0, 8, 0));
  const seeds = Math.round(clamp(input.seeds, 0, 12, 0));
  const which = Math.trunc(real(input.seed, 7));
  const random = stream(which);
  const extra = stream(which + 101); // what's added on top never reshuffles the bud

  const [weak, soaked, dry, burn, hungry, mold] = ['weak', 'soaked', 'dry', 'burn', 'hungry', 'mold'].map((name) => name === trouble);
  const young = clamp((ripe - 0.35) / 0.65, 0, 1); // 0 early, 1 ripe
  const late = clamp((ripe - 1.15) / 0.5, 0, 1);

  // How full the bud is: care first, then the hour, then the trouble.
  const density = lerp(0.2, 1, health) * (soaked ? 0.85 : 1);
  const height = weak ? 260 : lerp(150, 248, health) * lerp(0.86, 1, young) * (dry ? 0.92 : 1);
  const radius = lerp(40, 80, health) * lerp(0.82, 1, young) * (dry ? 0.86 : 1);
  const reach = lerp(22, 32, health) * lerp(0.82, 1, young) * (dry ? 0.9 : 1); // a bract's length

  let body = mix('#8abb58', '#c4c078', (1 - health) * 0.9);
  if (weak) body = mix(body, '#b4d27e', 0.45);
  if (hungry) body = mix(body, '#dad47c', 0.62);
  if (soaked) body = mix(body, '#2f6240', 0.55);
  if (dry) body = mix(body, '#9b9560', 0.7);
  if (ripe > 1) body = mix(body, '#ad893c', (ripe - 1) * 0.9);
  const deep = mix(body, '#1f3616', 0.52);
  const lit = mix(body, '#f2f8c0', 0.55);
  const hairs = dry ? mix(hairColour(ripe), '#8c5a26', 0.4) : hairColour(ripe); // dried out, they turn brittle brown
  const hairEdge = mix(hairs, '#3c2208', 0.6);
  const resin = ripe > 1.3 ? '#f2a62c' : '#f7f9f0';

  // The middle of the bud at height t. Kept too wet, the heavy tip flops over.
  const spine = (t) => {
    const flop = soaked ? Math.max(0, t - 0.4) / 0.6 : 0;
    return [CX + 64 * flop * flop, BASE - t * height + 56 * flop * flop];
  };
  const halfAt = (t) => radius * profile(t);

  // Cuts that went too deep: each shears the side flat. (nx, ny) points straight
  // out of the cut.
  const cuts = NICKS.slice(0, nicks).map(([t, side, slant]) => {
    const [x, y] = spine(t);
    const [nx, ny] = [side * Math.cos(rad(slant)), -Math.sin(rad(slant))];
    return { x: x + side * (halfAt(t) * 0.7 + 2), y, nx, ny, half: 14 + halfAt(t) * 0.22 };
  });
  const depth = (c, [x, y]) => (x - c.x) * c.nx + (y - c.y) * c.ny; // past the cut if over 0
  const beside = (c, [x, y], more = 0) => Math.abs((x - c.x) * c.ny - (y - c.y) * c.nx) <= c.half + 4 + more;
  const gone = (p) => cuts.some((c) => beside(c, p) && depth(c, p) > 0);
  // Pushes a point back inside the cuts it is beside, `margin` short of the face.
  const held = (p, margin, more) => cuts.reduce(([x, y], c) => {
    const over = beside(c, [x, y], more) ? Math.max(0, depth(c, [x, y]) + margin) : 0;
    return [x - c.nx * over, y - c.ny * over];
  }, p);

  // A bract's outline as points, so a cut can shear it flat.
  const bez = (a, b, c, d, t) => [0, 1].map((i) => (1 - t) ** 3 * a[i] + 3 * (1 - t) ** 2 * t * b[i] + 3 * (1 - t) * t * t * c[i] + t ** 3 * d[i]);
  const outline = (at) => {
    const steps = [0, 1, 2, 3, 4, 5, 6, 7];
    return [...steps.map((i) => bez(at(0, 0), at(-0.08, 1.06), at(0.46, 1.4), at(1, 0.1), i / 8)),
      ...steps.map((i) => bez(at(1, 0.1), at(0.52, -1.2), at(-0.08, -1.06), at(0, 0), i / 8))];
  };
  // What is left of an outline, which cuts hit it, and the raw end each one left.
  const lengthwise = (c, [x, y]) => (y - c.y) * c.nx - (x - c.x) * c.ny;
  const shear = (points) => {
    let shape = points;
    const hits = cuts.filter((c) => points.some((p) => beside(c, p) && depth(c, p) > 0));
    for (const c of hits) {
      const kept = [];
      shape.forEach((a, i) => {
        const b = shape[(i + 1) % shape.length];
        const [da, db] = [depth(c, a), depth(c, b)];
        if (da <= 0) kept.push(a);
        if (da <= 0 !== db <= 0) kept.push([a[0] + (b[0] - a[0]) * (da / (da - db)), a[1] + (b[1] - a[1]) * (da / (da - db))]);
      });
      shape = kept;
    }
    let ends = '';
    for (const c of hits) {
      const on = shape.filter((p) => Math.abs(depth(c, p)) < 0.1).sort((a, b) => lengthwise(c, a) - lengthwise(c, b));
      if (on.length > 1) ends += `M${pt(on[0])}L${pt(on[on.length - 1])}`;
    }
    return { shape, hits, ends };
  };
  const closed = (points) => `M${points.map(pt).join('L')}Z`;
  // The pale, fresh inside of what the blade went through.
  const raw = (ends) => (ends ? `<path d="${ends}" stroke="#46602a" stroke-width="4.8" stroke-linecap="round" fill="none"/><path d="${ends}" stroke="#eaf4bc" stroke-width="3" stroke-linecap="round" fill="none"/>` : '');

  // Mold sits in one spot.
  const rot = [spine(0.4)[0] + 24, spine(0.4)[1]];
  const rotting = ([x, y]) => mold && Math.hypot(x - rot[0], (y - rot[1]) * 1.1) < 48; // wider than the fuzz: a ring of dead brown

  // The bud is many small clumps of bracts, set round the stem in a spiral.
  const clumps = [];
  if (weak) {
    // Too little light: a few small clumps, far apart.
    [0.03, 0.2, 0.36, 0.53, 0.69, 0.84, 1].forEach((t, i) => {
      const side = i === 6 ? 0 : i % 2 ? 1 : -1;
      const [x, y] = spine(t);
      clumps.push({ t, x: x + side * (36 - 12 * t) + (random() - 0.5) * 6, y: y + (random() - 0.5) * 6, side: side * 0.75, front: 0.6, count: i === 6 ? 5 : 4 + (i % 2), size: 0.86 });
    });
  } else {
    const total = Math.round(lerp(9, 29, density));
    const phase = 200 + random() * 40;
    const loose = 1 - health;
    for (let i = 0; i < total; i += 1) {
      const t = ((i + 0.35) / total) * 0.91;
      const turn = phase + i * 137.5;
      const side = Math.sin(rad(turn));
      const front = Math.cos(rad(turn));
      const [x, y] = spine(t);
      const out = halfAt(t) * (0.8 + (random() - 0.5) * loose);
      clumps.push({ t, x: x + side * out + (random() - 0.5) * 6, y: y + (random() - 0.5) * (6 + loose * 14), side, front, count: Math.round(lerp(3.2, 5.6, density)) + (front > 0.5 ? 1 : 0), size: (1 - 0.14 * t) * (1 + (random() - 0.5) * loose * 0.8) });
    }
    const [x, y] = spine(0.95);
    clumps.push({ t: 1, x, y, side: soaked ? 0.9 : 0, front: 1, count: Math.round(lerp(3, 6, density)), size: 0.86 });
  }
  // Far ones first, and of two, the higher one first: the lower overlaps it.
  clumps.sort((a, b) => (a.front > 0) - (b.front > 0) || b.t - a.t || a.front - b.front);

  // The cut branch.
  const thick = weak ? 6 : 10;
  const stalk = `M${CX} 390Q${CX - 4} 348 ${pt(spine(0))}L${[0.15, 0.3, 0.45, 0.6, 0.72, 0.84, 0.92].map((t) => pt(spine(weak ? t * 1.08 : t))).join('L')}`;
  const stemColour = weak ? '#a3bb6c' : '#7d9a55';
  let out = `<path d="${stalk}" stroke="#47602f" stroke-width="${thick + 2}" stroke-linecap="round" stroke-linejoin="round" fill="none"/>`
    + `<path d="${stalk}" stroke="${stemColour}" stroke-width="${thick - 1}" stroke-linecap="round" stroke-linejoin="round" fill="none"/>`
    + `<path d="M${CX - 2} 384Q${CX - 5} 348 ${CX - 2} 312" stroke="${mix(stemColour, '#eef6c0', 0.45)}" stroke-width="1.6" stroke-linecap="round" fill="none"/>`
    + `<path d="M${CX - 4} 356q-7 -2 -10 -8M${CX + 3} 336q7 -3 9 -9" stroke="${stemColour}" stroke-width="3.4" stroke-linecap="round" fill="none"/>`
    + `<ellipse cx="${CX}" cy="390" rx="${thick / 2 + 1.5}" ry="3.2" fill="#dbe3b0" stroke="#47602f"/>`;

  // The packed middle behind the bracts: wide in a full bud, which shows no
  // holes; thin and ragged in a poorly grown one. Weak light leaves none at all.
  const core = lerp(0.44, 0.8, clamp((density - 0.3) / 0.6, 0, 1)); // its half-width, as a share of the bud's
  const shadow = weak ? 0 : 0.26 * clamp((core - 0.56) / 0.2, 0, 1); // only a packed bud shades itself
  if (!weak) {
    const flank = (way) => {
      return Array.from({ length: 15 }, (_, i) => {
        const t = 0.02 + (i / 14) * 0.86;
        const [x, y] = spine(t);
        const taper = [0.62, 0.88][i] ?? 1;
        return held([x + way * halfAt(t) * core * taper + (random() - 0.5) * 8, y + (random() - 0.5) * 8], 4, 9);
      });
    };
    const rim = [...flank(1), ...flank(-1).reverse()];
    out += `<path d="M${rim.map(pt).join('L')}Q${pt([CX, BASE + 8])} ${pt(rim[0])}Z" fill="${deep}" stroke="${deep}" stroke-width="7" stroke-linejoin="round"/>`;
    const scales = ['', '', '']; // lit side, middle, shaded side
    let snips = '';
    const rows = Math.round(height / 17);
    for (let r = 0; r < rows; r += 1) {
      const t = 0.03 + (r / rows) * 0.88;
      const [x, y] = spine(t);
      const wide = halfAt(t) * (core - 0.04);
      for (let dx = -wide + (r % 2) * 9; dx <= wide; dx += 18) {
        const angle = 90 - (dx / Math.max(1, wide)) * 52 + (random() - 0.5) * 30;
        const from = [x + dx + (random() - 0.5) * 5, y + 9 + (random() - 0.5) * 6];
        const length = reach * (0.66 + random() * 0.18);
        const at = frame(from[0], from[1], angle, length, length * 0.38);
        const band = dx < -wide * 0.3 ? 0 : dx > wide * 0.3 ? 2 : 1;
        if (!outline(at).some(gone)) scales[band] += calyx(at);
        else {
          const cut = shear(outline(at));
          if (cut.shape.length > 2) {
            scales[band] += closed(cut.shape);
            snips += cut.ends;
          }
        }
      }
    }
    // Faint, so the bracts in front of them stand out.
    out += [0.4, 0.56, 0.74].map((shade, i) => (scales[i] ? `<path d="${scales[i]}" fill="${mix(body, deep, shade)}" stroke="${mix(body, deep, Math.min(1, shade + 0.28))}" stroke-width="0.9"/>` : '')).join('') + raw(snips);
  }

  // Rot works from the inside, so the middle there is brown too.
  if (mold) {
    const rim = Array.from({ length: 11 }, (_, i) => along(rot[0] - 8, rot[1], (i * 360) / 11, 24 + extra() * 20));
    const mid = (i) => [0, 1].map((k) => (rim[i % 11][k] + rim[(i + 1) % 11][k]) / 2);
    out += `<path d="M${pt(mid(0))}${rim.map((_, i) => `Q${pt(rim[(i + 1) % 11])} ${pt(mid(i + 1))}`).join('')}Z" fill="#5f4426" opacity="0.82"/>`;
  }

  if (weak) {
    const arms = clumps.map((c) => `M${pt(spine(Math.max(0, c.t - 0.07)))}Q${pt([spine(c.t)[0], c.y + 8])} ${pt([c.x, c.y + 2])}`).join('');
    out += `<path d="${arms}" stroke="#47602f" stroke-width="4.4" stroke-linecap="round" fill="none"/>`
      + `<path d="${arms}" stroke="${stemColour}" stroke-width="2.6" stroke-linecap="round" fill="none"/>`;
  }

  // One bract, for the bits added later.
  const bract = (x, y, angle, length, tone) => `<path d="${calyx(frame(x, y, angle, length, length * 0.4))}" fill="${tone}" stroke="${mix(tone, '#1d3012', 0.5)}" stroke-width="1.1"/>`;

  const tips = []; // bract ends, for what happens to them later
  const hairLength = (ripe < 0.75 ? 24 : ripe > 1.3 ? 17 : 22) * lerp(0.82, 1, health);
  const specks = ripe < 0.6 || dry ? 1 : Math.round(lerp(1, 5, health) * lerp(0.6, 1, young));

  const drawClump = (clump) => {
    const flopped = soaked ? Math.max(0, clump.t - 0.4) : 0;
    const heading = (Math.atan2(0.95, clump.side * 1.1) * 180) / Math.PI - 80 * flopped;
    const spread = clump.front > 0.5 ? 140 : 112;
    const back = clump.front < 0 ? 0.4 : (1 - clump.front) * 0.14;
    const far = clump.front < 0;
    const n = clump.count;
    // Outer bracts first, the middle one last, on top.
    const order = Array.from({ length: n }, (_, k) => k).sort((a, b) => Math.abs(b - (n - 1) / 2) - Math.abs(a - (n - 1) / 2));
    // A front clump stands out from those behind it by the shade it throws.
    let shapes = '';
    // Only well inside the bud, where the shade has something to fall on.
    if (clump.front > 0 && shadow > 0.03 && clump.side > -0.85 && clump.side < 0.7 && clump.t > 0.12 && clump.t < 0.86) {
      const [sx, sy] = held([clump.x + 3, clump.y + 6], reach * 0.8, 0);
      // Two rings, so the shade has a soft edge.
      shapes = [[0.8, 0.45], [0.62, 0.6]].map(([wide, part]) => `<ellipse cx="${f1(sx)}" cy="${f1(sy)}" rx="${f1(reach * clump.size * wide)}" ry="${f1(reach * clump.size * wide * 0.88)}" fill="#122208" opacity="${(shadow * part).toFixed(2)}"/>`).join('');
    }
    let creases = '';
    let stalks = '';
    const frost = [];
    const ends = [];

    // A trimmed leaf point peeking out between the bracts.
    const peek = random();
    if (!far && peek < 0.55) {
      const angle = heading + (peek < 0.27 ? 78 : -78) + (random() - 0.5) * 20;
      const to = along(clump.x, clump.y, angle, reach * 1.12 * clump.size);
      if (!gone(to) && !rotting(to)) {
        const middle = bend([clump.x, clump.y], along(clump.x, clump.y, angle + 12, reach * 0.6), to);
        shapes += `<path d="${leaf(middle, 4.6, 3).d}" fill="${hungry ? '#cdbf5a' : dry ? '#80662f' : mix(mix('#4f8a3a', body, 0.2), '#b6a24a', late)}" stroke="${deep}" stroke-width="0.9" stroke-linejoin="round"/>`;
        // Sugar leaves are frosted too.
        if (young > 0.5 && !dry && !hungry) [0.66, 0.78, 0.9].forEach((u, i) => frost.push(along(...middle(u), angle + 90, (i - 1) * 2.4)));
      }
    }

    order.forEach((k, place) => {
      const angle = heading + (n > 1 ? (k / (n - 1) - 0.5) * spread : 0) + (random() - 0.5) * 18;
      let length = reach * clump.size * (0.86 + random() * 0.32);
      const [bx, by] = along(clump.x, clump.y, angle + 180, length * 0.36);
      const fat = (weak ? 0.36 : dry ? 0.33 : 0.37 + 0.08 * late) * (0.9 + random() * 0.2);
      const shade = random();
      const grain = Array.from({ length: 5 }, () => [random(), random()]);
      const at = frame(bx, by, angle, length, length * fat);
      const rough = dry ? shrivelled(at, random) : null;
      let shorn = null;
      if (cuts.length && (rough || outline(at)).some(gone)) {
        shorn = shear(rough || outline(at));
        if (shorn.shape.length < 3 || gone(at(0.15, 0))) return;
      }
      // Whatever grew past the cuts that sheared this bract went with them.
      const off = shorn ? (p) => shorn.hits.some((c) => depth(c, p) > 0) || gone(p) : gone;
      const dead = rotting(at(0.55, 0));
      // Lit from the upper left, so the bud turns darker round its right side.
      let tone = mix(body, deep, clamp(back + shade * 0.18 + clump.side * 0.28 + 0.05, 0, 0.75));
      if (clump.side < -0.3) tone = mix(tone, lit, (-clump.side - 0.3) * 0.3);
      if (burn) tone = mix(tone, '#f4eec4', clamp((clump.t - 0.64) / 0.2, 0, 1));
      if (dead) tone = mix('#5a4126', '#8d826a', shade);
      shapes += `<path d="${shorn ? closed(shorn.shape) : rough ? closed(rough) : calyx(at)}" fill="${tone}" stroke="${mix(tone, '#1d3012', 0.55)}" stroke-width="1.1" stroke-linejoin="round"/>`;
      if (shorn && !dead) shapes += raw(shorn.ends);
      const front = !far && place >= order.length - 3;
      if (dry) {
        if (k % 2 === 0 && !shorn) creases += `M${pt(at(0.14, 0.08))}L${pt(at(0.42, -0.2))}L${pt(at(0.66, 0.12))}`;
      } else if (front && !dead && !shorn) {
        const k2 = lightSide(angle);
        shapes += `<path d="${gleam(at, angle)}" fill="${mix(tone, lit, soaked ? 0.45 : 0.9)}"/>`
          + `<path d="M${pt(at(0.3, -0.18 * k2))}Q${pt(at(0.62, -0.26 * k2))} ${pt(at(0.93, 0.07))}" stroke="${mix(tone, '#1d3012', 0.34)}" stroke-width="1" stroke-linecap="round" fill="none"/>`;
      }
      if (dead) return;

      // Resin heads: most on tiny stalks round the lit rim, a few on the face.
      const light = lightSide(angle);
      grain.slice(0, far ? Math.min(2, specks) : specks).forEach(([a, b], i) => {
        const u = 0.24 + a * 0.68;
        const w = Math.sin(Math.PI * u ** 0.8);
        if (i % 2 === 0) {
          const side = i === 2 ? -light : light;
          const head = at(u + 0.03, w * side * 1.17);
          if (off(head)) return;
          stalks += `M${pt(at(u, w * side * 0.9))}L${pt(head)}`;
          frost.push(head);
        } else if (!off(at(u, (b - 0.5) * w * 1.3))) {
          frost.push(at(u, (b - 0.5) * w * 1.3));
        }
      });
      const end = at(1, 0);
      if (!off(end)) {
        ends.push({ p: end, angle });
        tips.push({ p: end, angle, t: clump.t, at });
      }
    });

    if (creases) shapes += `<path d="${creases}" stroke="${mix(body, '#3c3514', 0.55)}" stroke-width="0.9" stroke-linejoin="round" fill="none"/>`;
    if (stalks) shapes += `<path d="${stalks}" stroke="${resin}" stroke-width="0.6" fill="none" opacity="0.65"/>`;
    if (frost.length) shapes += `<path d="${dots(frost)}" stroke="${resin}" stroke-width="${ripe < 0.6 ? 1.4 : ripe > 1.3 ? 2 : 1.9}" stroke-linecap="round" fill="none"/>`;

    // Hairs grow in pairs from the bract ends. Past ripe they cling all over.
    let strands = '';
    const old = ripe > 1.3;
    for (let h = 0; h < (far ? 1 : old ? 3 : 2) && ends.length; h += 1) {
      const [end] = ends.splice(Math.floor(random() * ends.length), 1);
      const unripe = ripe < 0.75; // young hairs keep their tidy V
      const up = unripe ? end.angle + (90 - end.angle) * 0.55 : end.angle + (random() - 0.5) * (old ? 120 : 60);
      const open = 13 + random() * 16;
      for (const side of [-1, 1]) {
        const from = along(end.p[0], end.p[1], end.angle + 180, old ? 4 + random() * 8 : side > 0 ? 2 : 5);
        const length = hairLength * (0.75 + random() * 0.5);
        const turn = unripe || random() < 0.6 ? side : -side;
        const strand = hair(from[0], from[1], up + side * open, length, ripe, turn, random);
        if (!gone(along(from[0], from[1], up + side * open, length * 0.7))) strands += strand;
      }
    }
    if (strands) {
      const fine = ripe < 0.75;
      const scorched = burn && clump.t > 0.7;
      shapes += `<path d="${strands}" stroke="${scorched ? '#4c2306' : hairEdge}" stroke-width="${fine ? 2.5 : 2.8}" stroke-linecap="round" stroke-linejoin="round" fill="none"/>`
        + `<path d="${strands}" stroke="${scorched ? '#9c521a' : hairs}" stroke-width="${fine ? 1.4 : 1.5}" stroke-linecap="round" stroke-linejoin="round" fill="none"/>`;
    }
    return shapes;
  };
  for (const clump of clumps) out += drawClump(clump);

  // Where a leaf or stub leaves the bud, two bracts close over its stalk.
  const collarAt = ([x, y], angle) => {
    const tufts = [34, -38].map((turn, i) => {
      const at = frame(...along(x, y, angle + 180, 9 - i * 2), angle + turn, reach * 0.6, reach * 0.24);
      return [at(0.5, 0.5), at(0.72, -0.2), at(0.86, 0.3)];
    });
    return bract(...along(x, y, angle + 180, 9), angle + 34, reach * 0.6, mix(body, deep, 0.38))
      + bract(...along(x, y, angle + 180, 7), angle - 38, reach * 0.56, mix(body, deep, 0.24))
      + (ripe < 0.6 || dry ? '' : `<path d="${dots(tufts.flat())}" stroke="${resin}" stroke-width="1.7" stroke-linecap="round" fill="none"/>`);
  };
  const sprout = (t, way, inset = 0.55) => {
    const [x, y] = spine(t);
    return [x + way * halfAt(t) * inset, y];
  };

  // Lamp burn: thin spikes reach for the light, and leaf tips turn crisp.
  if (burn) {
    for (const [t, side, lean, count] of [[0.97, 0, 93, 5], [0.88, -0.5, 116, 4], [0.86, 0.55, 64, 3]]) {
      let [x, y] = sprout(t, 1, side);
      let spike = '';
      for (let i = 0; i < count; i += 1) {
        spike += bract(x, y, lean + (i % 2 ? 40 : -40), 17 - i * 1.4, mix('#e7e2a4', body, 0.2));
        [x, y] = along(x, y, lean + (extra() - 0.5) * 34, 5.6);
      }
      const wisps = hair(x, y - 6, lean + 28, 15, 1, 1, extra) + hair(x, y - 6, lean - 28, 15, 1, -1, extra);
      out += `${spike}${bract(x, y, lean, 13, '#efeabc')}<path d="${wisps}" stroke="#9c521a" stroke-width="1.7" stroke-linecap="round" fill="none"/>`;
    }
    // Crisp brown caps on the bract ends at the top.
    let scorch = '';
    tips.filter((tip) => tip.t > 0.72).forEach(({ at }, i) => {
      if (i % 3) return;
      scorch += `M${pt(at(0.6, 0.72))}Q${pt(at(0.9, 0.66))} ${pt(at(1.06, 0.1))}Q${pt(at(0.9, -0.6))} ${pt(at(0.62, -0.7))}L${pt(at(0.76, -0.24))}L${pt(at(0.66, 0.1))}L${pt(at(0.8, 0.36))}Z`;
    });
    out += `<path d="${scorch}" fill="#98541c" stroke="#4c2306" stroke-width="0.9" stroke-linejoin="round"/>`;
    // And the leaves nearest the lamp, curled up and brown at the ends.
    for (const [t, way, lift, long] of [[0.62, -1, 0, 60], [0.72, 1, 10, 58], [0.85, -1, 30, 46]]) {
      const from = sprout(t, way, 0.5);
      const angle = way > 0 ? lift : 180 - lift;
      const to = (turn, far) => along(from[0], from[1], angle + way * turn, long * far);
      const middle = hook(from, to(-10, 0.5), to(-4, 1), to(24, 0.98));
      out += drawLeaf(leaf(middle, 10), '#d9d37a', '#8f7a2c', '#8c9440')
        + `<path d="${leaf((u) => middle(0.6 + u * 0.4), 7, 4, extra).d}" fill="#8a4716" stroke="#4c2306" stroke-width="1.2" stroke-linejoin="round"/>`
        + collarAt(from, angle);
    }
  }

  if (hungry) {
    for (const [t, way, drop] of [[0.1, -1, 50], [0.17, 1, 54], [0.36, -1, 30], [0.48, 1, 34]]) {
      const [x, y] = sprout(t, way);
      const middle = bend([x, y], [x + way * 70, y - 10], [x + way * 72, y + drop]);
      out += drawLeaf(leaf(middle, 13), '#ecdc72', '#a2862c', '#7f9a3a');
      // Dead brown creeps in from the tip and edges.
      out += `<path d="${leaf((u) => middle(0.72 + u * 0.28), 5.5, 3).d}" fill="#a8702c"/>`
        + `<path d="${dots([middle(0.6), middle(0.46), middle(0.66)].map(([a, b], i) => [a + (i % 2 ? 6 : -5), b + (i - 1) * 3]))}" stroke="#a8702c" stroke-width="4" stroke-linecap="round" fill="none"/>`
        + collarAt([x, y], way > 0 ? 0 : 180);
    }
    // One has already dropped off.
    out += drawLeaf(leaf(bend([232, 384], [262, 366], [306, 381]), 11), '#d9bf58', '#8a6a22', '#8a6a22');
  }

  if (dry) {
    // Each leaf: height, side, then where its middle line bends and ends.
    const curled = [
      [0.07, -1, [30, -4], [70, 2], [60, 34], '#8a6231'],
      [0.2, 1, [34, 14], [80, 6], [58, -20], '#9a713a'],
      [0.47, -1, [24, -18], [64, -26], [54, 8], '#9a713a'],
      [0.66, 1, [30, 2], [60, 8], [50, 36], '#8a6231'],
    ];
    for (const [t, way, a, b, c, fill] of curled) {
      const [x, y] = sprout(t, way);
      const to = ([dx, dy]) => [x + way * dx, y + dy];
      out += drawLeaf(leaf(hook([x, y], to(a), to(b), to(c)), 11, 7, extra), fill, '#3d2716', '#4f3418') + collarAt([x, y], way > 0 ? 0 : 180);
    }
    let crumbs = '';
    for (let i = 0; i < 12; i += 1) {
      const x = CX + (i % 2 ? 1 : -1) * (16 + extra() * 80);
      const y = 322 + extra() * 62;
      const size = 2.4 + extra() * 2.6;
      crumbs += `M${[0, 75, 150, 225, 290].map((turn) => pt(along(x, y, turn + extra() * 40, size * (0.6 + extra() * 0.8)))).join('L')}Z`;
    }
    out += `<path d="${crumbs}" fill="#a2884a" stroke="#4a3418" stroke-width="0.9" stroke-linejoin="round"/>`;
  }

  if (soaked) {
    // Heavy leaves hang from the bud, their ends clawed under, and drip.
    let drops = '';
    for (const [t, way, wide, fall, under] of [[0.04, -1, 84, 56, 52], [0.13, 1, 70, 76, 40], [0.34, -1, 76, 44, 56], [0.5, 1, 92, 40, 66]]) {
      const [x, y] = sprout(t, way);
      const end = [x + way * under, y + fall];
      out += drawLeaf(leaf(hook([x, y], [x + way * wide * 0.6, y - 24], [x + way * wide, y + fall * 0.4], end), 13), '#3f7a39', '#1f3d1d', '#86b36a')
        + collarAt([x, y], way > 0 ? 0 : 180);
      if (t !== 0.34) drops += `M${pt([end[0] - way, end[1] + 4])}c2 5 5 7.5 5 11a5 5 0 0 1 -10 0c0 -3.500 3 -6 5 -11Z`;
    }
    out += `<path d="${drops}" fill="#8fcdf0" stroke="#e2f4ff" stroke-width="1.2" stroke-linejoin="round"/>`;
  }

  // What the trim missed: whole ragged leaves and stubs sticking out.
  const missed = Math.round((1 - trim) * 8);
  for (let i = 0; i < missed; i += 1) {
    const [t, angle] = MISSED[i];
    const way = Math.cos(rad(angle)) < 0 ? -1 : 1;
    const from = sprout(t, way);
    if (i % 3 === 2) {
      // A stub: the stalk of a leaf, snipped too far out. Thick at the root, curved.
      const long = 24 + halfAt(t) * 0.44;
      const mid = along(from[0], from[1], angle - way * 9, long * 0.6);
      const end = along(from[0], from[1], angle + way * 5, long);
      const turned = angle + way * 16;
      const [l0, r0] = [along(...from, angle + 90, 6), along(...from, angle - 90, 6)];
      const [l1, r1] = [along(...end, turned + 90, 3.2), along(...end, turned - 90, 3.2)];
      out += `<path d="M${pt(l0)}Q${pt(along(...mid, angle + 90, 4))} ${pt(l1)}L${pt(r1)}Q${pt(along(...mid, angle - 90, 4))} ${pt(r0)}Z" fill="#94b86a" stroke="#2f5a29" stroke-width="1.5" stroke-linejoin="round"/>`
        + `<path d="M${pt(from)}Q${pt(mid)} ${pt(end)}" stroke="#cfe2a2" stroke-width="1.2" fill="none"/>`
        + `<ellipse cx="${f1(end[0])}" cy="${f1(end[1])}" rx="2.4" ry="3.9" transform="rotate(${f1(-turned)} ${pt(end)})" fill="#eaf2c8" stroke="#2f5a29" stroke-width="1.3"/>`;
    } else {
      const [long, wide, droop] = [[96, 18, 16], [78, 14, -14], null, [90, 17, 12], [70, 13, -18], null, [86, 16, 20], [74, 14, -10]][i];
      const tip = along(from[0], from[1], angle, long);
      const arch = along(from[0], from[1], angle + way * droop, long * 0.56);
      const green = hungry ? '#cfc869' : i % 2 ? mix(COLOR.leaf, '#2e6a2c', 0.45) : COLOR.leaf;
      out += drawLeaf(leaf(bend(from, arch, tip), wide, long > 84 ? 6 : 5), green, '#26481f', '#bfe094');
    }
    out += collarAt(from, angle);
  }

  // Seeds, each in a bract that has split open round it.
  for (let i = 0; i < seeds; i += 1) {
    const [t, across] = SEEDS[i];
    let [x, y] = spine(t);
    x += across * halfAt(t);
    if (weak) {
      const c = clumps[i % clumps.length];
      [x, y] = [c.x + (i < clumps.length ? 0 : 9), c.y - 4];
    }
    [x, y] = held([x, y + (extra() - 0.5) * 8], 8, 0);
    out += `<g transform="translate(${pt([x, y])}) rotate(${f1((extra() - 0.5) * 80)}) scale(1.12)">`
      + `<path d="M0 11C-10 10 -14 -1 -10 -13C-7 -6 -4 -1 0 1C4 -1 7 -6 10 -13C14 -1 10 10 0 11Z" fill="${lit}" stroke="${deep}" stroke-width="1.3" stroke-linejoin="round"/>`
      + '<path d="M0 -11C4.5 -8 6.6 -3 6.2 1C5.6 6 3 8.4 0 8.4C-3 8.4 -5.6 6 -6.2 1C-6.6 -3 -4.5 -8 0 -11Z" fill="#927046" stroke="#2b1c0e" stroke-width="1.6"/>'
      + '<path d="M-3 -5q2.4 2.4 0 5.4M1.6 -7q-1 4.4 3 6.6M-1.4 3q2.4 -0.6 3 2.4M-4 3l1 2" stroke="#2b1c0e" stroke-width="1.3" stroke-linecap="round" fill="none"/>'
      + '<path d="M-4 -1.4q0 -4 3 -6.4" stroke="#f0e2c0" stroke-width="1.2" stroke-linecap="round" fill="none"/></g>';
  }

  if (mold) {
    const [mx, my] = rot;
    // One dry leaf is the first sign from outside.
    out += drawLeaf(leaf(hook([mx, my - 4], [mx + 26, my - 40], [mx + 72, my - 40], [mx + 64, my - 8]), 10, 5), '#94703c', '#3d2716', '#4f3318');
    // Then cottony grey fuzz on the rotten bracts, and a second spot starting.
    let strands = '';
    const [wool, tufts, spores] = [[], [], []];
    for (const [ox, oy, r, count] of [[mx - 2, my + 2, 23, 84], [mx - 34, my - 48, 9, 20]]) {
      for (let i = 0; i < count; i += 1) {
        const a = extra() * 360;
        const p = along(ox, oy, a, Math.sqrt(extra()) * r * (1 + 0.3 * Math.sin(rad(a * 3))));
        if (i % 4 === 0) wool.push(p);
        if (i % 3 === 0) tufts.push(along(p[0], p[1], a + 180, 3));
        if (i % 6 === 0) spores.push(along(p[0], p[1], a, 1));
        const m = along(p[0], p[1], a + (extra() - 0.5) * 120, 2 + extra() * 3);
        const q = along(p[0], p[1], a + (extra() - 0.5) * 70, 4 + extra() * 5);
        strands += `M${pt(p)}Q${pt(m)} ${pt(q)}`;
      }
    }
    const puff = (points, size, colour, opacity) => `<path d="${dots(points)}" stroke="${colour}" stroke-width="${size}" stroke-linecap="round" fill="none" opacity="${opacity}"/>`;
    out += puff(wool, 14, '#8f948c', 0.55) + puff(tufts, 8, '#c9cdc4', 0.7)
      + `<path d="${strands}" stroke="#eef0ea" stroke-width="0.8" stroke-linecap="round" fill="none" opacity="0.85"/>`
      + puff(spores, 2.4, '#474d43', 1);
  }

  // Ripe, well grown and clean: the frost catches the light.
  if (trouble === 'none' && health > 0.8 && ripe > 0.85 && ripe < 1.25) {
    let glints = '';
    for (const [t, across, r] of [[0.74, -0.42, 7], [0.5, 0.56, 5.5], [0.24, -0.68, 6], [0.9, 0.2, 4.5]]) {
      const [x, y] = spine(t);
      const [gx, gy] = [x + across * halfAt(t), y];
      if (gone([gx, gy])) continue;
      glints += `M${f1(gx)} ${f1(gy - r)}Q${f1(gx)} ${f1(gy)} ${f1(gx + r)} ${f1(gy)}Q${f1(gx)} ${f1(gy)} ${f1(gx)} ${f1(gy + r)}Q${f1(gx)} ${f1(gy)} ${f1(gx - r)} ${f1(gy)}Q${f1(gx)} ${f1(gy)} ${f1(gx)} ${f1(gy - r)}Z`;
    }
    out += `<path d="${glints}" fill="#ffffff"/>`;
  }
  return out;
}

const shot = (title, input) => ({ group: 'Bud close look', title, view: BUD_VIEW, svg: () => budCloseUp(input) });

export const gallery = [
  shot('Cut ripe, careful trim, good care', {}),
  shot('Rough trim', { trim: 0.25, nicks: 2 }),
  shot('Cut early: straight pale hairs', { ripeness: 'early' }),
  shot('Cut late: short brown hairs', { ripeness: 'late' }),
  shot('Poor care: small and loose', { health: 0.25 }),
  shot('Kept too dry', { health: 0.6, trouble: 'dry' }),
  shot('Kept too wet', { health: 0.6, trouble: 'soaked' }),
  shot('Lamp burn at the top', { health: 0.75, trouble: 'burn' }),
  shot('Weak light: gaps and bare stem', { health: 0.6, trouble: 'weak' }),
  shot('Hungry: pale leaves', { health: 0.6, trouble: 'hungry' }),
  shot('Seeds in it', { seeds: 8 }),
  shot('Mold', { health: 0.7, trouble: 'mold' }),
  shot('One leaf missed', { trim: 0.875 }),
  shot('Everything at once', { trim: 0.4, health: 0.35, ripeness: 'late', trouble: 'burn' }),
];
