// The close look at a bud: one trimmed branch end, showing why it is what it is.
//
//   budCloseUp({ trim, health, ripeness, trouble, nicks, budSeeds, seed })
//     trim     share of the leaves not left behind, 0 to 1. Each eighth missed
//              leaves a ragged leaf or a snipped stalk sticking out of the
//              outline. Cuts that went too deep are `nicks`, counted apart
//     health   the plant's care, 0 to 1: a looser, smaller, paler bud when low.
//              Under 0.5 the stem shows through and a few small limp leaves hang
//     ripeness how ripe it was cut: 'early' (or 'no', not yet ready), 'ready' or
//              'late', or a number where 1 is ripe. Early has long straight pale
//              hairs and little frost, ripe has curled orange ones and thick
//              frost, late has dark kinked stubs, round fat bracts and a few big
//              amber heads
//     trouble  the worst thing that happened: one of TROUBLES
//     nicks    cuts that went too deep, 0 to 8: small bites scooped out of the
//              side, each showing the pale inside
//     budSeeds seeds showing in the bud, 0 to 12. A seeded bud has less frost,
//              brown hairs and no glints
//     seed     which bud: the same number draws the same one
//
// Each trouble shows by its shape, not only its colour. With a clean trim only
// small leaf tips show it; leaves the trim missed take the same shape.
//     dry      pinched bracts, leaf tips curled up and crisp
//     soaked   the heavy tip flops over, leaf tips claw down
//     burn     a bleached top with thin spikes and scorched tips
//     weak     small uneven buds far apart on a long bare crooked stem
//     hungry   plain pale leaves hanging down
//     mold     a dead patch under grey fuzz, with one dry leaf beside it
//
// Fills viewBox "0 0 360 400" (BUD_VIEW). No background: draw it on a panel.

import { COLOR, along, clamp, dots, f1, lerp, mix, rad, real, share, stream } from './kit.js';

export const BUD_VIEW = [360, 400];
export const TROUBLES = ['none', 'dry', 'soaked', 'burn', 'weak', 'hungry', 'mold'];
export const RIPENESS = { early: 0.35, ready: 1, late: 1.7 };

export function ripeness(value) {
  if (value === 'no') return RIPENESS.early; // the game's word for not yet ready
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
const NICKS = [[0.27, 1, 20], [0.5, -1, 16], [0.64, 1, 10], [0.78, -1, 28], [0.13, -1, -12], [0.86, 1, 26], [0.34, -1, 6], [0.1, 1, -14]];
// In a gappy bud the blade can only hit a clump: which one each cut lands on.
const HIT = [1, 4, 2, 5, 3, 0, 6, 5];
// Seeds: height, and place across as a share of the half-width.
const SEEDS = [[0.36, -0.3], [0.54, 0.36], [0.19, 0.22], [0.69, -0.16], [0.45, 0.06], [0.81, 0.12], [0.11, -0.45], [0.29, 0.66], [0.62, -0.62], [0.9, -0.1], [0.51, -0.5], [0.09, 0.52]];

const pt = ([x, y]) => `${f1(x)} ${f1(y)}`;

// Places on a shape that runs from (x, y) toward `angle`: u goes along it (0 to
// 1), v across it (-1 to 1).
const frame = (x, y, angle, length, halfWidth) => (u, v) => {
  const [px, py] = along(x, y, angle, length * u);
  return along(px, py, angle + 90, halfWidth * v);
};

// One swollen bract: a plump teardrop with a point. Past ripe it swells round.
// The five points are its two curves, after the stalk end at (0, 0).
const POINTED = [[-0.08, 1.06], [0.46, 1.4], [1, 0.1], [0.52, -1.2], [-0.08, -1.06]];
const SWOLLEN = [[-0.16, 1.2], [0.98, 1.34], [0.98, 0], [0.98, -1.34], [-0.16, -1.2]];
const shapeFor = (swell) => POINTED.map((p, i) => [0, 1].map((k) => lerp(p[k], SWOLLEN[i][k], swell)));
const calyx = (at, shape = POINTED) => {
  const [a, b, c, d, e] = shape.map(([u, v]) => pt(at(u, v)));
  const stalk = pt(at(0, 0));
  return `M${stalk}C${a} ${b} ${c}C${d} ${e} ${stalk}Z`;
};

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

export function budCloseUp(given) {
  const input = given || {};
  const trim = share(input.trim, 1);
  const health = share(input.health, 1);
  const ripe = ripeness(input.ripeness);
  const trouble = TROUBLES.includes(input.trouble) ? input.trouble : 'none';
  const nicks = Math.round(clamp(input.nicks, 0, 8, 0));
  const budSeeds = Math.round(clamp(input.budSeeds, 0, 12, 0));
  const which = Math.trunc(real(input.seed, 7));
  const random = stream(which);
  const extra = stream(which + 101); // what's added on top never reshuffles the bud

  const [weak, soaked, dry, burn, hungry, mold] = ['weak', 'soaked', 'dry', 'burn', 'hungry', 'mold'].map((name) => name === trouble);
  const young = clamp((ripe - 0.35) / 0.65, 0, 1); // 0 early, 1 ripe
  const late = clamp((ripe - 1.15) / 0.5, 0, 1);
  const old = ripe > 1.3;
  const loose = !weak && health < 0.5; // too poorly grown to close up
  const gappy = weak || loose;
  const round = shapeFor(late);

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
  if (ripe > 1) body = mix(body, '#cdae58', (ripe - 1) * 0.9);
  const deep = mix(body, '#1f3616', 0.52);
  const lit = mix(body, '#f2f8c0', 0.55);
  let hairs = dry ? mix(hairColour(ripe), '#8c5a26', 0.4) : hairColour(ripe); // dried out, they turn brittle brown
  if (old) hairs = mix(hairs, '#3a1c08', 0.55);
  if (budSeeds) hairs = mix(hairs, '#74401a', 0.85); // pollinated, they brown off
  const hairEdge = mix(hairs, '#2a1604', 0.6);
  const resin = old ? '#f7ae2e' : '#f7f9f0';

  // The middle of the bud at height t. Kept too wet, the heavy tip flops over.
  const spine = (t) => {
    const flop = soaked ? Math.max(0, t - 0.4) / 0.6 : 0;
    const crook = weak ? 8 * Math.sin(t * 13) : 0;
    return [CX + 64 * flop * flop + crook, BASE - t * height + 56 * flop * flop];
  };
  const halfAt = (t) => radius * profile(t);

  // Mold sits in one spot.
  const rot = [spine(0.4)[0] + 24, spine(0.4)[1]];
  const rotting = ([x, y]) => mold && Math.hypot(x - rot[0], (y - rot[1]) * 1.1) < 48; // wider than the fuzz: a ring of dead brown

  // The bud is many small clumps of bracts, set round the stem in a spiral.
  const clumps = [];
  if (weak) {
    // Too little light: small uneven clumps far apart, the top one fattest.
    [[0.03, 0.68], [0.19, 1.02], [0.36, 0.64], [0.52, 0.94], [0.67, 0.7], [0.82, 0.96], [1, 1.34]].forEach(([t, size], i) => {
      const side = i === 6 ? 0 : i % 2 ? 1 : -1;
      const [x, y] = spine(t);
      const grown = size * (0.9 + random() * 0.2);
      clumps.push({ t, x: x + side * (38 - 14 * t) + (random() - 0.5) * 10, y: y + (random() - 0.5) * 10, side: side * 0.75, front: 0.6, count: i === 6 ? 7 : Math.round(2 + grown * 2.4), size: grown });
    });
  } else if (loose) {
    // Poor care: fewer clumps, loosely set, so the stem shows in the gaps.
    const places = [[0.05, -0.62], [0.13, 0.66], [0.3, -0.7], [0.4, 0.62], [0.57, -0.6], [0.68, 0.64], [0.82, -0.45], [0.95, 0]];
    if (health >= 0.3) places.push([0.22, 0.1], [0.5, -0.12], [0.76, 0.3]);
    places.forEach(([t, across]) => {
      const [x, y] = spine(t);
      clumps.push({ t, x: x + across * halfAt(t) * (0.9 + random() * 0.25), y: y + (random() - 0.5) * 8, side: across, front: Math.abs(across) < 0.35 ? 0.8 : 0.45, count: health < 0.3 ? 4 : 5, size: 0.96 * (0.85 + random() * 0.3) * (1 - 0.14 * t) });
    });
  } else {
    const total = Math.round(lerp(9, 29, density));
    const phase = 200 + random() * 40;
    const uneven = 1 - health;
    for (let i = 0; i < total; i += 1) {
      const t = ((i + 0.35) / total) * 0.91;
      const turn = phase + i * 137.5;
      const side = Math.sin(rad(turn));
      const front = Math.cos(rad(turn));
      const [x, y] = spine(t);
      const out = halfAt(t) * (0.8 + (random() - 0.5) * uneven);
      clumps.push({ t, x: x + side * out + (random() - 0.5) * 6, y: y + (random() - 0.5) * (6 + uneven * 14), side, front, count: Math.round(lerp(3.2, 5.6, density)) + (front > 0.5 ? 1 : 0), size: (1 - 0.14 * t) * (1 + (random() - 0.5) * uneven * 0.8) });
    }
    const [x, y] = spine(0.95);
    clumps.push({ t: 1, x, y, side: soaked ? 0.9 : 0, front: 1, count: Math.round(lerp(3, 6, density)), size: 0.86 });
  }
  const knots = [...clumps]; // bottom to top
  // Far ones first, and of two, the higher one first: the lower overlaps it.
  clumps.sort((a, b) => (a.front > 0) - (b.front > 0) || b.t - a.t || a.front - b.front);

  // Cuts that went too deep: each scoops a small bite out of the side. (x, y)
  // is the middle of its mouth and (nx, ny) points straight out of it.
  const cuts = NICKS.slice(0, nicks).map(([t, side, slant], i) => {
    const [ux, uy] = [side * Math.cos(rad(slant)), -Math.sin(rad(slant))];
    if (gappy) {
      const knot = knots[HIT[i]];
      const way = (Math.sign(knot.side) || 1) * (i === 7 ? -1 : 1);
      const [nx, ny] = [way * Math.abs(ux), uy];
      const off = reach * knot.size * 0.56;
      return { x: knot.x + nx * off, y: knot.y + ny * off, nx, ny, half: 10, scoop: 8, face: 6, far: 30 };
    }
    const [x, y] = spine(t);
    const [ax, ay] = spine(t + 0.02);
    const lean = Math.atan2(ax - x, y - ay); // the blade follows a flopped stem
    const [nx, ny] = [ux * Math.cos(lean) - uy * Math.sin(lean), ux * Math.sin(lean) + uy * Math.cos(lean)];
    const off = side * Math.max(27, halfAt(t) * 0.92); // never as deep as the stalk
    return { x: x + off * Math.cos(lean), y: y + off * Math.sin(lean), nx, ny, half: 14 + halfAt(t) * 0.08, scoop: 14, face: 8, far: 48 };
  });
  // Over 0 where the blade took it: past the curve of a bite.
  const past = (c, [x, y]) => {
    const out = (x - c.x) * c.nx + (y - c.y) * c.ny;
    const u = Math.abs((y - c.y) * c.nx - (x - c.x) * c.ny) / c.half;
    if (out > c.far) return -1000;
    return out + (u < 1 ? c.scoop * (1 - u * u) : -(u - 1) * c.half * 3);
  };
  const gone = (p) => cuts.some((c) => past(c, p) > 0);
  // A place in a bite's own terms: `side` along its mouth, `out` out of it.
  const inBite = (c, side, out) => [c.x + c.nx * out - c.ny * side, c.y + c.ny * out + c.nx * side];
  // Pushes a point back inside the bites, `margin` short of the wound.
  const held = (p, margin) => cuts.reduce(([x, y], c) => {
    const over = Math.max(0, past(c, [x, y]) + margin);
    return [x - c.nx * over, y - c.ny * over];
  }, p);

  // A bract's outline as points, so a bite can be taken out of it.
  const bez = (a, b, c, d, t) => [0, 1].map((i) => (1 - t) ** 3 * a[i] + 3 * (1 - t) ** 2 * t * b[i] + 3 * (1 - t) * t * t * c[i] + t ** 3 * d[i]);
  const outline = (at) => {
    const steps = [0, 1, 2, 3, 4, 5, 6, 7];
    const [a, b, c, d, e] = round.map(([u, v]) => at(u, v));
    return [...steps.map((i) => bez(at(0, 0), a, b, c, i / 8)), ...steps.map((i) => bez(c, d, e, at(0, 0), i / 8))];
  };
  // A point on the curve of a bite, `side` from -1 to 1 along its mouth and
  // `under` deeper than the curve.
  const onBite = (c, side, under = 0) => inBite(c, side * c.half, -c.scoop * (1 - side * side) - under);
  const sideOf = (c, [x, y]) => ((y - c.y) * c.nx - (x - c.x) * c.ny) / c.half;
  // What is left of an outline: where a bite took some, it follows the curve.
  const shear = (points) => cuts.reduce((shape, c) => {
    if (!shape.some((p) => past(c, p) > 0)) return shape;
    const kept = [];
    shape.forEach((a, i) => {
      const b = shape[(i + 1) % shape.length];
      const [da, db] = [past(c, a), past(c, b)];
      if (da <= 0) kept.push(a);
      if (da <= 0 !== db <= 0) kept.push([a[0] + (b[0] - a[0]) * (da / (da - db)), a[1] + (b[1] - a[1]) * (da / (da - db))]);
    });
    return kept.flatMap((a, i) => {
      const b = kept[(i + 1) % kept.length];
      if (Math.abs(past(c, a)) > 1 || Math.abs(past(c, b)) > 1) return [a];
      const [ua, ub] = [clamp(sideOf(c, a), -1, 1), clamp(sideOf(c, b), -1, 1)];
      if (Math.abs(ub - ua) < 0.4) return [a];
      return [a, onBite(c, lerp(ua, ub, 0.33)), onBite(c, lerp(ua, ub, 0.67))];
    });
  }, points);
  const closed = (points) => `M${points.map(pt).join('L')}Z`;

  // The cut branch.
  const thick = weak ? 6 : loose ? 8 : 10;
  const stations = weak ? [0.08, 0.16, 0.24, 0.32, 0.4, 0.48, 0.56, 0.64, 0.72, 0.8, 0.88, 0.96, 1] : [0.15, 0.3, 0.45, 0.6, 0.72, 0.84, 0.92];
  const stalk = `M${CX} 390Q${CX - 4} 348 ${pt(spine(0))}L${stations.map((t) => pt(spine(t))).join('L')}`;
  const stemColour = weak ? '#a3bb6c' : '#7d9a55';
  let out = `<path d="${stalk}" stroke="#47602f" stroke-width="${thick + 2}" stroke-linecap="round" stroke-linejoin="round" fill="none"/>`
    + `<path d="${stalk}" stroke="${stemColour}" stroke-width="${thick - 1}" stroke-linecap="round" stroke-linejoin="round" fill="none"/>`
    + `<path d="M${CX - 2} 384Q${CX - 5} 348 ${CX - 2} 312" stroke="${mix(stemColour, '#eef6c0', 0.45)}" stroke-width="1.6" stroke-linecap="round" fill="none"/>`
    + `<path d="M${CX - 4} 356q-7 -2 -10 -8M${CX + 3} 336q7 -3 9 -9" stroke="${stemColour}" stroke-width="3.4" stroke-linecap="round" fill="none"/>`
    + `<ellipse cx="${CX}" cy="390" rx="${thick / 2 + 1.5}" ry="3.2" fill="#dbe3b0" stroke="#47602f"/>`;

  // The packed middle behind the bracts: wide in a full bud, which shows no
  // holes; thinner and ragged in a middling one. A gappy bud has none at all.
  const core = lerp(0.44, 0.8, clamp((density - 0.3) / 0.6, 0, 1)); // its half-width, as a share of the bud's
  const shadow = gappy ? 0 : 0.26 * clamp((core - 0.56) / 0.2, 0, 1); // only a packed bud shades itself
  if (!gappy) {
    const flank = (way) => {
      return Array.from({ length: 15 }, (_, i) => {
        const t = 0.02 + (i / 14) * 0.86;
        const [x, y] = spine(t);
        const taper = [0.62, 0.88][i] ?? 1;
        return held([x + way * halfAt(t) * core * taper + (random() - 0.5) * 8, y + (random() - 0.5) * 8], 4);
      });
    };
    const rim = [...flank(1), ...flank(-1).reverse()];
    out += `<path d="M${rim.map(pt).join('L')}Q${pt([CX, BASE + 8])} ${pt(rim[0])}Z" fill="${deep}" stroke="${deep}" stroke-width="7" stroke-linejoin="round"/>`;
    const scales = ['', '', '']; // lit side, middle, shaded side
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
        if (!cuts.length || !outline(at).some(gone)) scales[band] += calyx(at, round);
        else {
          const left = shear(outline(at));
          if (left.length > 2) scales[band] += closed(left);
        }
      }
    }
    // Faint, so the bracts in front of them stand out.
    out += [0.4, 0.56, 0.74].map((shade, i) => (scales[i] ? `<path d="${scales[i]}" fill="${mix(body, deep, shade)}" stroke="${mix(body, deep, Math.min(1, shade + 0.28))}" stroke-width="0.9"/>` : '')).join('');
  }

  // Rot works from the inside, so the middle there is brown too.
  if (mold) {
    const rim = Array.from({ length: 11 }, (_, i) => along(rot[0] - 8, rot[1], (i * 360) / 11, 24 + extra() * 20));
    const mid = (i) => [0, 1].map((k) => (rim[i % 11][k] + rim[(i + 1) % 11][k]) / 2);
    out += `<path d="M${pt(mid(0))}${rim.map((_, i) => `Q${pt(rim[(i + 1) % 11])} ${pt(mid(i + 1))}`).join('')}Z" fill="#5f4426" opacity="0.82"/>`;
  }

  if (gappy) {
    // Short side stalks out to each clump: crooked ones in weak light.
    const arms = knots.map((c, i) => {
      const from = spine(Math.max(0, c.t - 0.07));
      const knee = weak ? `L${pt([lerp(from[0], c.x, i % 2 ? 0.35 : 0.65), c.y + (i % 2 ? -3 : 15)])}L` : `Q${pt([from[0], c.y + 8])} `;
      return `M${pt(from)}${knee}${pt([c.x, c.y + 2])}`;
    }).join('');
    out += `<path d="${arms}" stroke="#47602f" stroke-width="4.4" stroke-linecap="round" fill="none"/>`
      + `<path d="${arms}" stroke="${stemColour}" stroke-width="2.6" stroke-linecap="round" stroke-linejoin="round" fill="none"/>`;
  }

  // One bract, for the bits added later.
  const bract = (x, y, angle, length, tone) => `<path d="${calyx(frame(x, y, angle, length, length * 0.4), round)}" fill="${tone}" stroke="${mix(tone, '#1d3012', 0.5)}" stroke-width="1.1"/>`;

  const tips = []; // bract ends, for what happens to them later
  const hairLength = (ripe < 0.75 ? 24 : ripe > 1.3 ? 17 : 22) * lerp(0.82, 1, health);
  // Resin heads a bract: past ripe fewer but bigger, and few on a seeded bud.
  const specks = ripe < 0.6 || dry || budSeeds || old ? 1 : Math.round(lerp(1, 5, health) * lerp(0.6, 1, young));

  const drawClump = (clump, index) => {
    const random = stream(which * 131 + index); // so a cut can't reshuffle the rest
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
      const [sx, sy] = held([clump.x + 3, clump.y + 6], reach * 0.8);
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
        if (young > 0.5 && !dry && !hungry && !budSeeds && !old) [0.66, 0.78, 0.9].forEach((u, i) => frost.push(along(...middle(u), angle + 90, (i - 1) * 2.4)));
      }
    }

    order.forEach((k, place) => {
      const angle = heading + (n > 1 ? (k / (n - 1) - 0.5) * spread : 0) + (random() - 0.5) * 18;
      let length = reach * clump.size * (0.86 + random() * 0.32);
      const [bx, by] = along(clump.x, clump.y, angle + 180, length * 0.36);
      const fat = (weak ? 0.36 : dry ? 0.33 : 0.37 + 0.14 * late) * (0.9 + random() * 0.2);
      const shade = random();
      const grain = Array.from({ length: 5 }, () => [random(), random()]);
      const at = frame(bx, by, angle, length, length * fat);
      const rough = dry ? shrivelled(at, random) : null;
      let shorn = null;
      if (cuts.length && (rough || outline(at)).some(gone)) {
        shorn = shear(rough || outline(at));
        if (shorn.length < 3 || gone(at(0.15, 0))) return;
      }
      const dead = rotting(at(0.55, 0));
      // Lit from the upper left, so the bud turns darker round its right side.
      let tone = mix(body, deep, clamp(back + shade * 0.18 + clump.side * 0.28 + 0.05, 0, 0.75));
      if (clump.side < -0.3) tone = mix(tone, lit, (-clump.side - 0.3) * 0.3);
      if (burn) tone = mix(tone, '#f4eec4', clamp((clump.t - 0.64) / 0.2, 0, 1));
      if (dead) tone = mix('#5a4126', '#8d826a', shade);
      shapes += `<path d="${shorn ? closed(shorn) : rough ? closed(rough) : calyx(at, round)}" fill="${tone}" stroke="${mix(tone, '#1d3012', 0.55)}" stroke-width="${f1(1.1 + 0.5 * late)}" stroke-linejoin="round"/>`;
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
          if (gone(head)) return;
          stalks += `M${pt(at(u, w * side * 0.9))}L${pt(head)}`;
          frost.push(head);
        } else if (!gone(at(u, (b - 0.5) * w * 1.3))) {
          frost.push(at(u, (b - 0.5) * w * 1.3));
        }
      });
      const end = at(1, 0);
      if (!gone(end)) {
        ends.push({ p: end, angle });
        tips.push({ p: end, angle, t: clump.t, at });
      }
    });

    if (creases) shapes += `<path d="${creases}" stroke="${mix(body, '#3c3514', 0.55)}" stroke-width="0.9" stroke-linejoin="round" fill="none"/>`;
    if (stalks) shapes += `<path d="${stalks}" stroke="${resin}" stroke-width="0.6" fill="none" opacity="0.65"/>`;
    // Amber heads get a dark rim, so they read as beads without their colour.
    if (frost.length && old) shapes += `<path d="${dots(frost)}" stroke="#6a3c0a" stroke-width="5.2" stroke-linecap="round" fill="none"/>`;
    if (frost.length) shapes += `<path d="${dots(frost)}" stroke="${resin}" stroke-width="${ripe < 0.6 ? 1.4 : old ? 3.6 : 1.9}" stroke-linecap="round" fill="none"/>`;

    // Hairs grow in pairs from the bract ends. Past ripe they cling all over.
    let strands = '';
    for (let h = 0; h < (far || old ? 1 : 2) && ends.length; h += 1) {
      const [end] = ends.splice(Math.floor(random() * ends.length), 1);
      const unripe = ripe < 0.75; // young hairs keep their tidy V
      const up = unripe ? end.angle + (90 - end.angle) * 0.55 : end.angle + (random() - 0.5) * (old ? 120 : 60);
      const open = 13 + random() * 16;
      for (const side of [-1, 1]) {
        const from = along(end.p[0], end.p[1], end.angle + 180, old ? 4 + random() * 8 : side > 0 ? 2 : 5);
        const length = hairLength * (0.75 + random() * 0.5);
        const turn = unripe || random() < 0.6 ? side : -side;
        const strand = hair(from[0], from[1], up + side * open, length, ripe, turn, random);
        if (![0.5, 1].some((far2) => gone(along(from[0], from[1], up + side * open, length * far2)))) strands += strand;
      }
    }
    if (strands) {
      const fine = ripe < 0.75;
      const scorched = burn && clump.t > 0.7;
      shapes += `<path d="${strands}" stroke="${scorched ? '#4c2306' : hairEdge}" stroke-width="${fine ? 2.5 : 2.8}" stroke-linecap="round" stroke-linejoin="round" fill="none"/>`
        + `<path d="${strands}" stroke="${scorched ? '#9c521a' : hairs}" stroke-width="${fine ? 1.4 : 1.5}" stroke-linecap="round" stroke-linejoin="round" fill="none"/>`;
    }
    // Past ripe, the clumps at the rim bristle with dead kinked stubs.
    if (old && Math.abs(clump.side) > 0.5) {
      let stubs = '';
      for (const lift of [28, -22]) {
        const angle = (clump.side > 0 ? 0 : 180) + lift + (random() - 0.5) * 30;
        const size = reach * clump.size;
        const a = along(clump.x, clump.y, angle, size * 0.55);
        const b = along(a[0], a[1], angle + 34, size * 0.38);
        const c = along(b[0], b[1], angle - 44, size * 0.34);
        const d = along(c[0], c[1], angle + 48, size * 0.26);
        if (![b, c, d].some(gone)) stubs += `M${pt(a)}L${pt(b)}L${pt(c)}L${pt(d)}`;
      }
      // Dark against the bracts, still light enough to show on a dark panel.
      if (stubs) shapes += `<path d="${stubs}" stroke="${budSeeds ? hairs : '#8a5226'}" stroke-width="3.8" stroke-linecap="round" stroke-linejoin="round" fill="none"/>`;
    }
    return shapes;
  };
  clumps.forEach((clump, index) => { out += drawClump(clump, index); });

  // The wound of each bite: one solid face of pale inside, darker at its core.
  for (const c of cuts) {
    // Short of the mouth's corners, or its tips read as a pale horn.
    const sides = [-1, -0.75, -0.5, -0.25, 0, 0.25, 0.5, 0.75, 1];
    const face = [...sides.map((u) => onBite(c, u * 0.72)), ...sides.slice(1, -1).reverse().map((u) => onBite(c, u * 0.72, c.face * (1 - u * u)))];
    const core = [...[-0.4, -0.2, 0, 0.2, 0.4].map((u) => onBite(c, u, c.face * 0.25)), ...[0.2, 0, -0.2].map((u) => onBite(c, u, c.face * 0.65))];
    out += `<path d="${closed(face)}" fill="${dry ? '#b59d62' : '#aec473'}" stroke="#263814" stroke-width="1.4" stroke-linejoin="round"/>`
      + `<path d="${closed(core)}" fill="${dry ? '#7c5e2c' : '#5f7630'}"/>`;
  }

  // Where a leaf or stub leaves the bud, two bracts close over its stalk.
  const collarAt = ([x, y], angle) => {
    const tufts = [34, -38].map((turn, i) => {
      const at = frame(...along(x, y, angle + 180, 9 - i * 2), angle + turn, reach * 0.6, reach * 0.24);
      return [at(0.5, 0.5), at(0.72, -0.2), at(0.86, 0.3)];
    });
    return bract(...along(x, y, angle + 180, 9), angle + 34, reach * 0.6, mix(body, deep, 0.38))
      + bract(...along(x, y, angle + 180, 7), angle - 38, reach * 0.56, mix(body, deep, 0.24))
      + (ripe < 0.6 || dry || budSeeds || old ? '' : `<path d="${dots(tufts.flat())}" stroke="${resin}" stroke-width="1.7" stroke-linecap="round" fill="none"/>`);
  };
  const sprout = (t, way, inset = 0.55) => {
    const [x, y] = spine(t);
    return [x + (weak ? 0 : way * halfAt(t) * inset), y];
  };

  // How a troubled leaf hangs, from (x, y) out to one side, `long` its size.
  const wilt = (x, y, way, long) => {
    const to = (dx, dy) => [x + way * dx * long, y + dy * long];
    if (soaked) return hook([x, y], to(0.6, -0.34), to(1.08, 0.02), to(0.68, 0.62)); // clawed under
    if (dry) return hook([x, y], to(0.5, -0.36), to(1.06, -0.2), to(0.74, 0.2)); // curled up
    if (hungry) return bend([x, y], to(0.74, -0.14), to(0.72, 0.76)); // hanging
    if (burn) return hook([x, y], to(0.5, 0.06), to(0.98, -0.02), to(0.92, -0.48)); // cupped up
    return null;
  };
  const WILTED = {
    soaked: ['#3f7a39', '#16300f', '#9cc87c'], dry: ['#96703a', '#3d2716', '#4f3418'],
    hungry: ['#e8e290', '#8c7d2c', '#a9a848'], burn: ['#d9d37a', '#8f7a2c', '#8c9440'],
  };
  const wilted = (middle, wide, teeth) => drawLeaf(leaf(middle, wide, teeth, dry ? extra : null), ...WILTED[trouble])
    // Only the lamp leaves a brown end: hunger is plain and pale all over.
    + (burn ? `<path d="${leaf((u) => middle(0.6 + u * 0.4), wide * 0.7, 3, extra).d}" fill="#8a4716" stroke="#4c2306" stroke-width="1.1" stroke-linejoin="round"/>` : '');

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
  }

  // The trouble in the small leaf tips that poke out of even a clean trim.
  if (dry || soaked || burn || hungry) {
    const places = burn ? [[0.62, -1], [0.72, 1], [0.84, -1]]
      : soaked ? [[0.05, -1], [0.13, 1], [0.3, -1], [0.44, 1], [0.6, -1], [0.72, 1]]
        : [[0.07, -1], [0.18, 1], [0.34, -1], [0.47, 1], [0.62, -1], [0.73, 1]];
    for (const [t, way] of places) {
      const [x, y] = sprout(t, way, 0.84);
      if (gone([x + way * 16, y])) continue;
      out += wilted(wilt(x, y, way, 40), soaked || hungry ? 8 : 7.5, 4) + collarAt([x, y], way > 0 ? 0 : 180);
    }
  }

  // Poor care: a few small pale leaves hang limp where the stem shows.
  if (loose && !dry && !soaked) {
    for (const [t, way] of [[0.11, 1], [0.38, -1], [0.55, 1]].slice(0, health < 0.35 ? 3 : 2)) {
      const [x, y] = spine(t);
      const middle = bend([x, y], [x + way * 46, y - 14], [x + way * 44, y + 32]);
      out += drawLeaf(leaf(middle, 6, 4), '#cbd690', '#66753a', '#8c9a52');
    }
  }

  // Weak light: a few tiny leaves along the bare stem.
  if (weak) {
    for (const [t, way] of [[0.11, 1], [0.28, -1], [0.45, 1], [0.6, -1], [0.75, 1]]) {
      const [x, y] = spine(t);
      out += drawLeaf(leaf(bend([x, y], [x + way * 11, y - 9], [x + way * 21, y - 5]), 4.6, 3), '#b4d27e', '#47602f', '#7d9a55');
    }
  }

  // What the trim missed: whole ragged leaves and stubs sticking out.
  const missed = Math.round((1 - trim) * 8);
  for (let i = 0; i < missed; i += 1) {
    const [t, angle] = MISSED[i];
    const way = Math.cos(rad(angle)) < 0 ? -1 : 1;
    const from = sprout(t, way);
    if (i % 3 === 2) {
      // A stub: the stalk of a leaf, snipped too far out. Short, thick, and
      // cut flat on the slant.
      const root = sprout(t, way, 0.92);
      const end = along(...root, angle, 19 + halfAt(t) * 0.08);
      const [l0, r0] = [along(...root, angle + 90, 7.5), along(...root, angle - 90, 7.5)];
      const l1 = along(...along(...end, angle + 90, 6), angle, 5);
      const r1 = along(...along(...end, angle - 90, 6), angle, -5);
      const [l2, r2] = [along(...l1, angle + 180, 4.5), along(...r1, angle + 180, 4.5)];
      out += `<path d="${closed([l0, l1, r1, r0])}" fill="#94b86a" stroke="#2f5a29" stroke-width="1.6" stroke-linejoin="round"/>`
        + `<path d="${closed([l2, l1, r1, r2])}" fill="#eaf2c8" stroke="#2f5a29" stroke-width="1.3" stroke-linejoin="round"/>`;
      out += collarAt(root, angle);
      continue;
    }
    const [long, wide, droop] = [[96, 18, 16], [78, 14, -14], null, [90, 17, 12], [70, 13, -18], null, [86, 16, 20], [74, 14, -10]][i];
    if (wilt(0, 0, 1, 1)) {
      out += wilted(wilt(from[0], from[1], way, long * 0.76), wide * 0.66, long > 84 ? 6 : 5);
    } else {
      const tip = along(from[0], from[1], angle, long);
      const arch = along(from[0], from[1], angle + way * droop, long * 0.56);
      const green = i % 2 ? mix(COLOR.leaf, '#2e6a2c', 0.45) : COLOR.leaf;
      out += drawLeaf(leaf(bend(from, arch, tip), wide, long > 84 ? 6 : 5), green, '#26481f', '#bfe094');
    }
    out += collarAt(from, angle);
  }

  // Seeds, each in a bract that has split open round it.
  const sown = stream(which + 202); // their own, so nothing else moves
  for (let i = 0; i < budSeeds; i += 1) {
    const [t, across] = SEEDS[i];
    let [x, y] = spine(t);
    x += across * halfAt(t);
    let paired = false;
    if (gappy) {
      const c = knots[i % knots.length];
      paired = i >= knots.length || i + knots.length < budSeeds;
      const way = paired ? (i < knots.length ? -1 : 1) : 0;
      [x, y] = [c.x + way * 10, c.y - 4 + way * 10];
    }
    [x, y] = held([x, y + (sown() - 0.5) * (gappy ? 3 : 8)], 8);
    out += `<g transform="translate(${pt([x, y])}) rotate(${f1((sown() - 0.5) * 120)}) scale(${(0.82 + sown() * (paired ? 0.24 : 0.56)).toFixed(2)})">`
      + `<path d="M0 11C-10 10 -14 -1 -10 -13C-7 -6 -4 -1 0 1C4 -1 7 -6 10 -13C14 -1 10 10 0 11Z" fill="${lit}" stroke="${deep}" stroke-width="1.3" stroke-linejoin="round"/>`
      + '<path d="M0 -11C4.5 -8 6.6 -3 6.2 1C5.6 6 3 8.4 0 8.4C-3 8.4 -5.6 6 -6.2 1C-6.6 -3 -4.5 -8 0 -11Z" fill="#927046" stroke="#2b1c0e" stroke-width="1.6"/>'
      + '<path d="M-3 -5q2.4 2.4 0 5.4M1.6 -7q-1 4.4 3 6.6M-1.4 3q2.4 -0.6 3 2.4M-4 3l1 2" stroke="#2b1c0e" stroke-width="1.3" stroke-linecap="round" fill="none"/>'
      + '<path d="M-4 -1.4q0 -4 3 -6.4" stroke="#f0e2c0" stroke-width="1.2" stroke-linecap="round" fill="none"/></g>';
  }

  if (mold) {
    const [mx, my] = rot;
    // One dry leaf is the first sign from outside.
    const edge = spine(0.4)[0] + halfAt(0.4) * (loose ? 0.6 : 0.82);
    out += drawLeaf(leaf(hook([edge, my - 6], [edge + 10, my - 30], [edge + 36, my - 28], [edge + 32, my - 6]), 8, 4), '#94703c', '#3d2716', '#4f3318');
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

  // Ripe, well grown, cleanly cut and unseeded: the frost catches the light.
  if (trouble === 'none' && trim === 1 && !nicks && !budSeeds && health > 0.8 && ripe > 0.85 && ripe < 1.25) {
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
  shot('Seeds in it', { budSeeds: 8 }),
  shot('Mold', { health: 0.7, trouble: 'mold' }),
  shot('One leaf missed', { trim: 0.875 }),
  shot('Everything at once', { trim: 0.4, health: 0.35, ripeness: 'late', trouble: 'burn' }),
];
