// The drying line: branches hung upside down, from across the room and close up.
//
//   dryLine({ width, clips })     the line across the room. Stands on (0, 0).
//   closetRail({ width, clips })  the short rail in the closet. Stands on (0, 0).
//   lineLayout(kind, { width, clips })
//                                 where each clip is, for hit-testing: kind is
//                                 'line' or 'rail'. Same coordinates as above.
//                                 A box takes in the clip, its tag and branch.
//     clips  a number of empty clips, or one entry per clip:
//            null (empty) or { dry, mold, tag, touch, seed }.
//            touch leans the branch against the next one until they meet.
//            Clips are at most 60 apart, centred on the line
//   branchCloseUp({ dry, mold, seed, name, note })   one branch, BRANCH_VIEW
//   neighborsCloseUp({ dry, mold, touching, seed }) three side by side, BRANCH_VIEW
//   clipTag({ name, note })       the paper tag. Stands on (0, 0).
//   stemState(dry)                'bends', 'creaks' or 'snaps'
//   stemTest({ dry, push, state })
//                                 bending the cut stem, STEM_VIEW. With push at
//                                 0.05 or less (the default, 0) it asks, and
//                                 gives no answer. state, one of stemState's,
//                                 overrides dry
//   weighBranch({ grams, dry, exact, seed })         on the scale, WEIGH_VIEW
//
// dry is 0 (just cut) to 1 (bone dry); a branch keeps about a quarter of its
// weight by then. mold is 0 to 1.

import { COLOR, along, clamp, dots, f1, lerp, mix, rad, real, serratedLeaf, share, stream } from './kit.js';
import { scale } from '../art.js';
import { escapeHtml } from '../words.js';

export const BRANCH_VIEW = [360, 420];
export const STEM_VIEW = [360, 300];
export const WEIGH_VIEW = [360, 320];
const ROOM_HEIGHT = 108;
const LINE_Y = -100;
const BRANCH_LENGTH = 300;
const HALF_WIDTH = 100; // a wet branch, from its stem to its widest leaf
const SMALL = 0.28;
// The side shoots: how far down the stem, and which side.
const SHOOTS = [[0.11, -1], [0.2, 1], [0.36, -1], [0.45, 1], [0.59, -1], [0.67, 1]];

const short = (text, n) => [...String(text ?? '')].slice(0, n).join('');
// Attributes that squeeze text into `room` if it looks wider than that. The
// widths are rough, in ems, and on the wide side.
const ems = (c) => (/[MWmw@%]/.test(c) ? 1 : /[ Iijl1.,:;'!|]/.test(c) ? 0.35 : /[a-z0-9]/.test(c) ? 0.65 : c < '\u2000' ? 0.8 : 1.2);
const squeeze = (text, size, room) => ([...text].reduce((sum, c) => sum + ems(c), 0) * size > room
  ? `textLength="${f1(room)}" lengthAdjust="spacingAndGlyphs"` : '');
const words = (x, y, text, size = 15, fill = COLOR.text, extra = '') =>
  `<text x="${f1(x)}" y="${f1(y)}" text-anchor="middle" font-size="${f1(size)}" fill="${fill}" ${extra}>${escapeHtml(text)}</text>`;
const path = (d, fill, stroke, width) =>
  (d ? `<path d="${d}" fill="${fill}" stroke="${stroke}" stroke-width="${f1(width)}" stroke-linecap="round" stroke-linejoin="round"/>` : '');

// A teardrop from its base, pointing at `angle`.
function drop(x, y, angle, length, halfWidth) {
  const at = (t, k) => {
    const [px, py] = along(x, y, angle, length * t);
    const [qx, qy] = along(px, py, angle + 90, halfWidth * k);
    return `${f1(qx)} ${f1(qy)}`;
  };
  return `M${f1(x)} ${f1(y)}C${at(0, 1.3)} ${at(0.66, 1.05)} ${at(1, 0)}C${at(0.66, -1.05)} ${at(0, -1.3)} ${f1(x)} ${f1(y)}Z`;
}

// A closed outline through `points`, each edge bulging away from (cx, cy), to a
// point if `sharp`.
function lumpy(points, cx, cy, lump, sharp = false) {
  let d = `M${f1(points[0][0])} ${f1(points[0][1])}`;
  points.forEach(([px, py], i) => {
    const [qx, qy] = points[(i + 1) % points.length];
    const [dx, dy] = [(px + qx) / 2 - cx, (py + qy) / 2 - cy];
    const far = 1 + lump / (Math.hypot(dx, dy) || 1);
    const peak = `${f1(cx + dx * far)} ${f1(cy + dy * far)}`;
    d += sharp ? `L${peak}L${f1(qx)} ${f1(qy)}` : `Q${peak} ${f1(qx)} ${f1(qy)}`;
  });
  return `${d}Z`;
}

// What a branch is coloured at this dryness. Its shape says it too. It ends
// near straw, light enough to show on the gray room.
function tones(dry) {
  const late = (dry - 0.55) * 2.2;
  return {
    bud: mix(mix(COLOR.bud, '#a3a24e', dry * 1.5), COLOR.straw, late),
    deep: mix(mix(COLOR.budShade, '#7c7a36', dry * 1.5), '#8a7132', late),
    edge: mix('#355226', '#4a3a16', dry),
    shine: mix(COLOR.budLight, '#e0cd8a', dry),
    leaf: mix(mix(COLOR.leaf, '#8f9444', dry * 1.5), '#ab8f4c', late),
    leafEdge: mix('#27491f', '#5c4a20', dry),
    vein: mix('#96bf74', '#d2c07c', dry),
    stem: mix(COLOR.stem, '#a68a55', dry),
    hair: mix(COLOR.hair, '#a55c24', dry),
    resin: mix(COLOR.resin, '#e6dcae', dry),
  };
}

// The layers of a bud, gathered before painting.
const layers = () => ({ sugar: '', ribs: '', body: '', pods: '', shine: '', creases: '', hairs: '', frost: [] });
const paint = (ink, tone) => path(ink.sugar, tone.leaf, tone.leafEdge, 1.2)
  + path(ink.ribs, 'none', tone.vein, 0.9)
  + path(ink.body, tone.deep, tone.edge, 1.4)
  + path(ink.pods, tone.bud, mix(tone.deep, tone.edge, 0.3), 0.8)
  + path(ink.shine, 'none', tone.shine, 1.6)
  + path(ink.creases, 'none', tone.edge, 1.1)
  + path(ink.hairs, 'none', tone.hair, 1.5)
  + path(dots(ink.frost), 'none', tone.resin, 1.8);

// One bud from (x, y) along `angle`: a knobbly mass of little pods, with curling
// hairs and small leaves poking out. Wet it is fat and round-lobed; dry it is
// thin, jagged and creased. `lite` is the room's simpler one.
function bud(ink, x, y, angle, length, width, dry, random, lite) {
  const at = (t, off) => along(...along(x, y, angle, length * t), angle + 90, off);
  const leaves = lite ? [[0.2, 1, 74]] : [[0.02, -1, 92], [0.3, 1, 70], [0.58, -1, 52]];
  for (const [t, way, turn] of leaves) {
    const [lx, ly] = at(t, way * width * 0.3);
    const long = length * lerp(0.72, 0.44, dry) * (1 - t * 0.35);
    const blade = serratedLeaf(lx, ly, angle + way * turn * lerp(1, 0.6, dry), long, lerp(6.5, 2.8, dry), 0.22, lite ? 2 : 4);
    ink.sugar += blade.d;
    if (!lite && dry < 0.6) ink.ribs += blade.vein;
  }

  const rim = [0.5, 0.92, 1, 0.86, 0.58];
  const edge = (way) => rim.map((w, i) => at(i / 5 + (way > 0 ? 0 : 0.07), way * w * width * (0.88 + random() * 0.24)));
  const outline = [[x, y], ...edge(1), at(1.02, 0), ...edge(-1).reverse()];
  ink.body += lumpy(outline, ...at(0.45, 0), width * lerp(0.34, 0.2, dry), dry > 0.6);

  // Pods from the stalk to the tip, so each one overlaps the one before.
  const pods = lite ? 4 : Math.round(clamp((length * width) / 58, 9, 44));
  for (let i = 0; i < pods; i += 1) {
    const t = ((i + random() * 0.7) / pods) * 0.82;
    const off = ((i % 3) - 1) * 0.55 + (random() - 0.5) * 0.4;
    const girth = width * (t < 0.4 ? 0.6 + t : 1.44 - t * 1.1);
    const [px, py] = at(t, off * girth * 0.8);
    const a = angle + off * 58 + (random() - 0.5) * 34;
    const pod = lite ? width : lerp(16, 11, dry);
    const long = pod * (lite ? 1.1 : 0.82) * (0.85 + random() * 0.35);
    ink.pods += drop(px, py, a, long, pod * (lite ? 0.52 : 0.42));
    if (!lite && dry < 0.7) {
      const [sx, sy] = along(...along(px, py, a, long * 0.3), a + 90, pod * 0.13);
      const [tx, ty] = along(...along(px, py, a, long * 0.62), a + 90, pod * 0.1);
      ink.shine += `M${f1(sx)} ${f1(sy)}L${f1(tx)} ${f1(ty)}`;
    }
  }
  ink.pods += drop(...at(0.8, 0), angle, length * 0.22, width * 0.34);

  if (!lite && dry > 0.45) {
    for (const [t, way] of [[0.28, 1], [0.58, -1]]) {
      const zig = [[t, way * 0.7], [t + 0.07, way * 0.35], [t + 0.02, way * 0.1], [t + 0.09, -way * 0.2]].map(([u, off]) => at(u, off * width));
      ink.creases += `M${zig.map(([a, b]) => `${f1(a)} ${f1(b)}`).join('L')}`;
    }
  }

  const hairs = lite ? 4 : 16;
  for (let i = 0; i < hairs; i += 1) {
    const way = i % 2 ? 1 : -1;
    const t = 0.04 + ((i + random()) / hairs) * 0.88;
    const [hx, hy] = at(t, way * width * (0.15 + random() * 0.75) * (1 - t * 0.4));
    const a = angle + way * (30 + random() * 75);
    const long = lerp(9, 5.5, dry) * (0.7 + random() * 0.6);
    const [kx, ky] = along(hx, hy, a, long);
    const [ex, ey] = along(kx, ky, a + way * lerp(85, 130, dry), long * 0.55);
    ink.hairs += `M${f1(hx)} ${f1(hy)}Q${f1(kx)} ${f1(ky)} ${f1(ex)} ${f1(ey)}`;
  }
  if (!lite) {
    for (let i = 0; i < 20; i += 1) ink.frost.push(at(0.04 + random() * 0.84, (random() - 0.5) * width * 1.6));
  }
}

// A shrivelled leaflet: a thin crooked strip with a torn edge, and its fold.
function crumpled(x, y, angle, length, halfWidth, random) {
  const at = (t, off) => along(...along(x, y, angle, length * t), angle + 90, off);
  const spine = [0.2, 0.4, 0.6, 0.8].map((t, i) => [t, (i % 2 ? -1 : 1) * length * 0.06 * (0.4 + random())]);
  const edge = (way) => spine.map(([t, bend], i) => at(t + (way > 0 ? 0 : 0.08), bend + way * halfWidth * (i % 2 ? 0.45 : 1.35)));
  const tip = at(1, (random() - 0.5) * length * 0.16);
  const line = (points) => `M${points.map(([a, b]) => `${f1(a)} ${f1(b)}`).join('L')}`;
  return {
    d: `${line([[x, y], ...edge(1), tip, ...edge(-1).reverse()])}Z`,
    fold: line([[x, y], ...spine.map(([t, bend]) => at(t, bend)), tip]),
    tip,
  };
}

// A fan leaf's fingers: how far each turns from the middle one, and its length.
const FINGERS = [[-64, 0.48], [-32, 0.78], [0, 1], [32, 0.78], [64, 0.48]];

// A hand-shaped fan leaf on its stalk from (x, y), leaning `out` degrees from
// straight down when wet. Wet its fingers are broad and spread; drying they
// droop; dry they are thin crumpled claws that hang close.
function fan(ink, [x, y], side, out, size, dry, random, lite) {
  const dir = -90 + side * lerp(out, 18, dry);
  const [px, py] = along(x, y, dir, lerp(34, 16, dry) * size);
  ink.stalks += `M${f1(x)} ${f1(y)}L${f1(px)} ${f1(py)}`;
  const spread = lerp(1, 0.45, dry);
  const sag = 0.12 + 0.6 * Math.sin(Math.PI * Math.min(1, dry * 1.15));
  // In the room the small front leaves make do with three fingers.
  for (const [turn, k] of lite && size < 0.7 ? FINGERS.slice(1, 4) : FINGERS) {
    const long = lerp(66, 52, dry) * k * size;
    const wide = lerp(8, 3.2, dry) * (0.45 + k * 0.55) * size;
    if (dry <= 0.6) {
      const blade = serratedLeaf(px, py, dir + turn * spread, long, wide, sag, lite ? 2 : 5);
      ink.blades += blade.d;
      if (!lite) ink.veins += blade.vein;
    } else {
      const blade = crumpled(px, py, dir + turn * spread, long, wide, random);
      ink.blades += blade.d;
      if (!lite) ink.folds += blade.fold;
      const [tx, ty] = blade.tip;
      const c = 4.5 * size * (k > 0.6 ? 1 : 0.6);
      ink.curls += `M${f1(tx)} ${f1(ty)}Q${f1(tx + side * c)} ${f1(ty + c)} ${f1(tx + side * c * 1.4)} ${f1(ty - c * 0.4)}`;
    }
  }
}

// Fan leaves: how far down the stem, which side, how far out, and how big.
const BEHIND = [[0.04, 1, 62, 1], [0.08, -1, 58, 0.88], [0.4, 1, 80, 0.95], [0.53, -1, 80, 0.92]];
const IN_FRONT = [[0.27, -1, 30, 0.66], [0.6, 1, 30, 0.6]];

function fans(list, len, dry, tone, random, lite) {
  const ink = { stalks: '', blades: '', veins: '', folds: '', curls: '' };
  for (const [t, side, out, size] of list) fan(ink, [0, len * t], side, out, size, dry, random, lite);
  return path(ink.stalks, 'none', tone.stem, lerp(4, 3, dry))
    + path(ink.blades, tone.leaf, tone.leafEdge, 1.3)
    + path(ink.veins, 'none', tone.vein, 0.9)
    + path(ink.folds, 'none', tone.leafEdge, 1.1)
    + path(ink.curls, 'none', tone.leaf, 2.6);
}

// Bud rot: a brown dead patch under a cottony gray mat ringed with fine hairs,
// and a small dead leaf beside it, which is often the first sign.
function fuzz(x, y, amount, random, size = 1, lite = false) {
  const r = (10 + 18 * amount) * size;
  const clump = (cx, cy, radius, n) => lumpy(
    Array.from({ length: n }, (_, i) => along(cx, cy, (i / n) * 360 + random() * 22, radius * (0.75 + random() * 0.4))),
    cx, cy, radius * 0.24,
  );
  const rot = clump(x, y, r * 1.2, 11);
  let mat = '';
  for (const [ox, oy, k] of [[-0.45, -0.25, 0.55], [0.4, -0.15, 0.62], [-0.05, 0.42, 0.55], [0, -0.05, 0.6]]) {
    mat += clump(x + ox * r, y + oy * r, k * r, 9);
  }
  let hairs = '';
  const puffs = [];
  const specks = [];
  const n = Math.round((28 + 34 * amount) * (lite ? 0.55 : 1));
  for (let i = 0; i < n; i += 1) {
    const a = (i / n) * 360 + random() * 14;
    const [px, py] = along(x, y, a, r * (0.8 + random() * 0.25));
    const [qx, qy] = along(px, py, a + (random() - 0.5) * 80, r * (0.24 + random() * 0.34));
    hairs += `M${f1(px)} ${f1(py)}L${f1(qx)} ${f1(qy)}`;
    (i % 3 ? puffs : specks).push(along(x, y, random() * 360, Math.sqrt(random()) * r * 0.85));
  }
  const dead = serratedLeaf(x - r * 0.6, y - r * 0.7, 124, r * 1.25, r * 0.28, 0.35, 4);
  return path(dead.d, '#a2702f', '#3f2a12', 1.3 * size)
    + path(rot, '#5d4b33', '#3a2e1e', 1.5 * size)
    // Drawn twice, so only the outer edge of the clumps keeps its rim.
    + path(mat, '#aeb2aa', '#e9ece4', 3 * size)
    + path(mat, '#aeb2aa', 'none', 0)
    + path(hairs, 'none', '#e9ece4', 1.1 * size)
    + path(dots(puffs), 'none', '#dfe3da', 3.8 * size)
    + path(dots(specks), 'none', '#55524a', 2.6 * size);
}

// One branch hanging from (0, 0), about BRANCH_LENGTH long and twice
// HALF_WIDTH across when wet.
function branch({ dry, mold, seed, lite }) {
  const random = stream(seed);
  const tone = tones(dry);
  const len = BRANCH_LENGTH * lerp(1, 0.94, dry);
  let out = path(`M0 0Q${f1(6 - dry * 3)} ${f1(len * 0.42)} 0 ${f1(len * 0.72)}`, 'none', tone.stem, lerp(11, 6.5, dry));
  if (!lite) out += path(`M-2 8Q${f1(3 - dry * 3)} ${f1(len * 0.42)} -2 ${f1(len * 0.6)}`, 'none', mix(tone.stem, '#f0f2d0', 0.35), 1.2);
  out += `<ellipse cy="1" rx="${f1(lerp(6.5, 4, dry))}" ry="3" fill="#d7dfae" stroke="${tone.stem}"/>`;
  // The big fan leaves go behind, so their fingers stick out past the buds.
  out += fans(BEHIND, len, dry, tone, random, lite);

  // Side shoots and their buds from the cut end down, then the big top bud.
  // Close up each bud overlaps the one before; in the room one layer does.
  let shoots = '';
  let buds = '';
  let ink = layers();
  const middles = [];
  for (const [t, side] of SHOOTS) {
    const angle = -90 + side * lerp(56, 20, dry) + (random() - 0.5) * 10;
    const [ex, ey] = along(0, len * t, angle, lerp(26, 15, dry));
    shoots += `M0 ${f1(len * t - 6)}L${f1(ex)} ${f1(ey)}`;
    const length = (lerp(70, 54, t) + random() * 8) * lerp(1, 0.8, dry);
    const aim = angle - side * 8;
    bud(ink, ex, ey, aim, length, lerp(17, 10, dry), dry, random, lite);
    middles.push(along(ex, ey, aim, length * 0.5));
    if (!lite) {
      buds += paint(ink, tone);
      ink = layers();
    }
  }
  bud(ink, 0, len * 0.62, -90, lerp(112, 90, dry), lerp(23, 14, dry), dry, random, lite);
  out += path(shoots, 'none', tone.stem, lerp(6, 4, dry)) + buds + paint(ink, tone);
  // A couple of smaller leaves hang down in front.
  out += fans(IN_FRONT, len, dry, tone, random, lite);

  if (mold > 0) {
    out += fuzz(middles[3][0] * 0.75, middles[3][1], mold, random, 1, lite);
    if (mold > 0.45) out += fuzz(4, len * 0.8, mold * 0.8, random, 1, lite);
    if (mold > 0.75) out += fuzz(middles[0][0] * 0.75, middles[0][1], mold * 0.7, random, 1, lite);
  }
  return out;
}

// A wooden peg gripping the line or a stem, its jaws at (x, y). Open and pale
// inside when it holds nothing.
function peg(x, y, full, size = 1) {
  return `<g transform="translate(${f1(x)} ${f1(y)}) scale(${size})">`
    + (full
      ? '<path d="M-5 -9L-1 -9L-1.5 9L-5 9ZM1 -9L5 -9L5 9L1.5 9Z" fill="#d9b77c" stroke="#6b5232" stroke-width="1"/>'
      : '<path d="M-3 -9L0 -7L-3.5 12L-8 10ZM3 -9L0 -7L3.5 12L8 10Z" fill="#d9b77c" stroke="#6b5232" stroke-width="1"/>')
    + '<circle cy="-1" r="3.2" fill="none" stroke="#e4e8ee" stroke-width="1.6"/></g>';
}

// The paper tag, on its clip. Stands on (0, 0): 76 wide, up to 56 tall.
export function clipTag(input) {
  const v = input || {};
  const name = short(v.name, 9) || 'No name';
  const note = short(v.note, 9);
  const h = note ? 42 : 27;
  return `<g transform="rotate(-3)"><path d="M0 ${-h - 12}V${-h + 4}" stroke="#d8dde4" stroke-width="1.6"/>`
    + `<path d="M-38 ${-h + 7}L-30 ${-h}H30L38 ${-h + 7}V0H-38Z" fill="${COLOR.paper}" stroke="#a89c80"/>`
    + `<circle cy="${-h + 5}" r="2.4" fill="${COLOR.ink}"/>`
    + words(0, note ? -19 : -7, name, 13, COLOR.ink, `font-weight="700" font-style="italic" ${squeeze(name, 13, 66)}`)
    + (note ? words(0, -5, note, 13, COLOR.ink, `font-style="italic" ${squeeze(note, 13, 66)}`) : '')
    + '</g>';
}

// The short tag above a clip in the room, squeezed to fit between its neighbors.
function lineTag(x, y, text, gap) {
  const w = clamp(gap - 1, 1, 26);
  const size = Math.min(13, w * 0.6);
  return `<rect x="${f1(x - w / 2)}" y="${f1(y - 24)}" width="${f1(w)}" height="17" rx="2" fill="${COLOR.paper}" stroke="#a89c80"/>`
    + words(x, y - 11, text, size, COLOR.ink, squeeze(text, size, Math.max(1, w - 3)));
}

function spec(kind, input) {
  const v = input || {};
  const rail = kind === 'rail';
  const width = clamp(v.width, 80, 800, rail ? 130 : 330);
  const list = Array.isArray(v.clips) ? v.clips.slice(0, 12) : null;
  const n = list ? list.length : Math.round(clamp(v.clips, 0, 12, rail ? 3 : 6));
  const entries = Array.from({ length: n }, (_, i) => (list && list[i] && typeof list[i] === 'object' ? list[i] : null));
  const pad = rail ? 8 : 12;
  // Never so far apart that neighbors could not meet.
  const gap = n ? Math.min(60, (width - pad * 2) / n) : 0;
  const clips = entries.map((entry, i) => {
    const x = gap * (i + 0.5 - n / 2);
    // The room line sags in the middle; the rail is stiff.
    const u = (x * 2) / width;
    const y = LINE_Y + (rail ? 0 : 9 * (1 - u * u));
    return { x, y, entry };
  });
  return { rail, width, gap, clips };
}

export function lineLayout(kind, input) {
  const { clips, gap } = spec(kind, input);
  return clips.map(({ x, y, entry }, i) => ({
    index: i, x, y, full: Boolean(entry), box: [x - gap / 2, y - 25, gap, -y + 25],
  }));
}

// Pairs of numbers in path data. The branches use only M, L, Q, C and Z (and the
// dots' h), so every pair is a point, and the points bound the drawing.
const PAIR = /(-?[\d.]+) (-?[\d.]+)/g;
const corners = (svg) => [...svg.matchAll(/ d="[^"]*"/g)].flatMap(([d]) => [...d.matchAll(PAIR)].map(([, x, y]) => [+x, +y]));
// Points along the drawn lines themselves. A curve's handles stick out past it,
// so corners() would say two branches meet when they stop short.
function drawn(svg) {
  const out = [];
  for (const [, d] of svg.matchAll(/ d="([^"]*)"/g)) {
    let pen = [0, 0];
    for (const [, command, numbers] of d.matchAll(/([MLQC])([^MLQCZh"]*)/g)) {
      const ends = [...numbers.matchAll(PAIR)].map(([, x, y]) => [+x, +y]);
      for (const t of command === 'M' ? [1] : [1 / 3, 2 / 3, 1]) {
        let curve = [pen, ...ends];
        while (curve.length > 1) curve = curve.slice(1).map(([x, y], i) => [lerp(curve[i][0], x, t), lerp(curve[i][1], y, t)]);
        out.push(curve[0]);
      }
      pen = ends.at(-1) ?? pen;
    }
  }
  return out;
}

// The same drawing with every point moved sideways to warp(x, y).
const warped = (svg, warp) => svg.replace(/ d="[^"]*"/g, (d) => d.replace(PAIR, (_, x, y) => `${f1(warp(+x, +y))} ${y}`));

// Where a touching branch reaches its neighbor, as shares of its way down, how
// far past the middle between the clips it goes, and how far it may lean.
const MEET = [0.55, 0.68];
const OVER = 3;
const MAX_LEAN = 14;

// A side shoot with a bud on it, from the stem at x = `from` out `far` to one
// side, at height y.
function sprig(way, from, far, y, dry, random) {
  const tone = tones(dry);
  const ink = layers();
  const length = lerp(64, 52, dry);
  const x = way * Math.max(way * from, far - length * 0.94);
  bud(ink, x, y - 10, way > 0 ? -20 : -160, length, lerp(17, 12, dry), dry, random, true);
  return path(`M${f1(from)} ${f1(y - 34)}L${f1(x)} ${f1(y - 10)}`, 'none', tone.stem, lerp(6, 4.5, dry)) + paint(ink, tone);
}

// One branch posed on its clip. A free side stays within `half` of the clip and
// the whole of it above `deep`. `left` and `right` say which sides have to reach
// `mid`, past the middle towards a neighbor. With one, the branch leans that
// way; in the middle of a run it can't. A side still short sends out a shoot.
function pose({ art, points }, dry, seed, { sx, sy, left, right, half, deep, mid }) {
  let [low, west, east] = [1, 1, 1];
  for (const [x, y] of points) [low, west, east] = [Math.max(low, y), Math.max(west, -x), Math.max(east, x)];
  const shrink = Math.min(1, deep / (sy * low), left ? 1 : half / (sx * west), right ? 1 : half / (sx * east));
  const [a, b] = [sx * shrink, sy * shrink];
  if (!left && !right) return { art, a, b, at: 0 };

  const meet = drawn(art).filter(([, y]) => y >= low * MEET[0] && y <= low * MEET[1]);
  let k = 0;
  if (left !== right) {
    const dir = right ? 1 : -1;
    const need = Math.min(...meet.map(([x, y]) => (mid / a - dir * x) / y));
    k = dir * clamp(need, 0, (Math.tan(rad(MAX_LEAN)) * sy) / sx);
  }
  const height = (low * (MEET[0] + MEET[1])) / 2;
  // The shoots go behind the branch they grow from.
  let shoots = '';
  for (const way of [-1, 1]) {
    if (!(way < 0 ? left : right)) continue;
    const reach = Math.max(0, ...meet.map(([x, y]) => way * (x + k * y)));
    if (a * reach < mid - 0.5) shoots += sprig(way, k * (height - 34), mid / a, height, dry, stream(seed + way));
  }
  return { art: shoots + (k ? warped(art, (x, y) => x + k * y) : art), a, b, at: b * height };
}

// The room draws the same branches again and again, so the last few are kept as
// posed, with dryness and mold in small steps.
const kept = new Map();
function roomBranch(dry, mold, seed, on) {
  const [d, m] = [Math.round(dry * 50) / 50, Math.ceil(mold * 20) / 20];
  const key = [d, m, seed, ...Object.values(on)].join(' ');
  let made = kept.get(key);
  if (!made) {
    const art = branch({ dry: d, mold: m, seed, lite: true });
    made = pose({ art, points: corners(art) }, d, seed, on);
    if (kept.size >= 64) kept.clear();
    kept.set(key, made);
  }
  return made;
}

function hanging(kind, input) {
  const { rail, width, gap, clips } = spec(kind, input);
  const end = width / 2;
  let out = rail
    ? `<path d="M${-end} ${LINE_Y - 8}V${LINE_Y + 4}M${end} ${LINE_Y - 8}V${LINE_Y + 4}" stroke="#b5bcc6" stroke-width="4" stroke-linecap="round"/>`
      + `<path d="M${-end} ${LINE_Y}H${end}" stroke="#c9ced6" stroke-width="5" stroke-linecap="round"/>`
    : `<path d="M${-end} ${LINE_Y}Q0 ${LINE_Y + 18} ${end} ${LINE_Y}" stroke="#e6dcc3" stroke-width="2.2" fill="none"/>`
      + `<circle cx="${-end}" cy="${LINE_Y}" r="3.6" fill="#c9ced6" stroke="#2b2f35"/><circle cx="${end}" cy="${LINE_Y}" r="3.6" fill="#c9ced6" stroke="#2b2f35"/>`;
  // One size for the whole line, set by the room between clips, so a wet branch
  // still looks bigger than a dry one. Crowded branches stay a bit longer.
  const half = Math.max(0.5, gap / 2 - 0.5);
  const sx = Math.min(SMALL, half / HALF_WIDTH);
  const thousandths = (n) => Math.floor(n * 1000) / 1000;
  let marks = '';
  let tags = '';
  clips.forEach(({ x, y, entry }, i) => {
    if (!entry) { out += peg(x, y + 1, false); return; }
    const right = Boolean(entry.touch && clips[i + 1]?.entry);
    const left = Boolean(clips[i - 1]?.entry?.touch);
    const { art, a, b, at } = roomBranch(share(entry.dry, 0), share(entry.mold, 0), real(entry.seed, i + 3), {
      sx,
      sy: Math.min(SMALL, (-y - 8) / (BRANCH_LENGTH + 20), sx * 1.35),
      left,
      right,
      half: half - Math.min(1.5, half / 4),
      deep: -y - 9,
      mid: gap / 2 + OVER,
    });
    out += `<g transform="translate(${f1(x)} ${f1(y + 7)}) scale(${thousandths(a)} ${thousandths(b)})">${art}</g>`;
    out += peg(x, y + 3, true);
    if (right) {
      marks += `<ellipse cx="${f1(x + gap / 2)}" cy="${f1(y + 7 + at)}" rx="5" ry="10" fill="none" stroke="${COLOR.focus}" stroke-width="1.8" stroke-dasharray="3 2"/>`;
    }
    if (entry.tag) tags += lineTag(x, y, short(entry.tag, 3), gap);
  });
  return out + marks + tags;
}

export const dryLine = (input) => hanging('line', input);
export const closetRail = (input) => hanging('rail', input);

function dryWords(dry) {
  if (dry < 0.2) return 'Just hung: fat and soft';
  if (dry < 0.55) return 'Drying: leaves curling';
  if (dry < 0.85) return 'Nearly dry: shrunk';
  return 'Dry: small, crisp and curled';
}

export function branchCloseUp(input) {
  const v = input || {};
  const dry = share(v.dry, 0);
  const mold = share(v.mold, 0);
  const note = v.note ?? '';
  let out = '<path d="M20 34Q180 46 340 34" stroke="#e6dcc3" stroke-width="3" fill="none"/>';
  out += `<g transform="translate(180 48)">${branch({ dry, mold, seed: real(v.seed, 5), lite: false })}</g>`;
  out += peg(180, 45, true, 1.9);
  if (v.name || note) out += `<g transform="translate(52 96)">${clipTag({ name: v.name, note })}</g>`;
  out += words(180, mold > 0 ? 390 : 406, dryWords(dry), 16);
  if (mold > 0) out += words(180, 412, 'Mold: gray fuzz on the bud', 15, COLOR.bad);
  return out;
}

// Where the branch on the left reaches past the one on its right: one soft
// patch over the rows they share, from their points on the screen.
function overlap(west, east, middle) {
  const ROW = 12;
  const shared = [];
  for (let top = 66; top <= 306; top += ROW) {
    const xs = (points) => points.filter(([, y]) => y >= top && y < top + ROW).map(([x]) => x);
    const lo = Math.max(middle - 30, Math.min(...xs(east)));
    const hi = Math.min(middle + 30, Math.max(...xs(west)));
    if (hi - lo > 2) shared.push([lo, hi, top]);
  }
  if (!shared.length) return '';
  const mean = (i) => shared.reduce((sum, row) => sum + row[i], 0) / shared.length;
  const wide = clamp(mean(1) - mean(0), 16, 40);
  const x = (mean(0) + mean(1)) / 2 - wide / 2;
  const top = shared[0][2];
  const tall = shared.at(-1)[2] + ROW - top;
  return `<rect x="${f1(x)}" y="${f1(top)}" width="${f1(wide)}" height="${f1(tall)}" rx="${f1(wide / 2)}" fill="${COLOR.focus}" fill-opacity="0.28" stroke="${COLOR.focus}" stroke-width="2.5" stroke-dasharray="7 5"/>`;
}

export function neighborsCloseUp(input) {
  const v = input || {};
  const dry = share(v.dry, 0.3);
  const mold = share(v.mold, 0);
  const touching = v.touching === true;
  const seed = real(v.seed, 11);
  const arts = [0, 1, 2].map((i) => branch({ dry, mold: 0, seed: seed + i * 7, lite: false }));
  // One size, so dry still looks smaller than wet, trimmed if need be so that
  // branches apart keep a gap. Touching ones close up to how wide they are.
  const points = arts.map(corners);
  const reach = Math.max(...points.flatMap((list) => list.map(([x]) => Math.abs(x))));
  const size = f1(Math.min(0.56, 53 / reach) * 100) / 100;
  const spacing = touching ? Math.min(72, reach * size * 1.35) : 118;
  const xs = [180 - spacing, 180, 180 + spacing];
  const tops = [57, 60, 57];
  let out = '<path d="M8 48Q180 64 352 48" stroke="#e6dcc3" stroke-width="3" fill="none"/>';
  xs.forEach((x, i) => {
    out += `<g transform="translate(${f1(x)} ${tops[i]}) scale(${size})">${arts[i]}</g>${peg(x, tops[i] - 3, true, 1.5)}`;
  });
  if (touching) {
    // Where two meet: the shared patch tinted, mold if there is any, and air
    // that comes up and is stopped.
    const placed = arts.map((art, i) => drawn(art).map(([x, y]) => [xs[i] + size * x, tops[i] + size * y]));
    const meets = [180 - spacing / 2, 180 + spacing / 2];
    meets.forEach((x, i) => { out += overlap(placed[i], placed[i + 1], x); });
    const random = stream(seed + 1);
    if (mold > 0) meets.forEach((x, i) => { out += fuzz(x, 138 + i * 32, mold, random); });
    const half = clamp(spacing / 2 - 4, 8, 16);
    for (const x of meets) {
      out += path(`M${f1(x)} 352V262M${f1(x - 9)} 274L${f1(x)} 262L${f1(x + 9)} 274`, 'none', COLOR.focus, 3.5);
      out += path(`M${f1(x - half)} 250H${f1(x + half)}`, 'none', COLOR.focus, 7);
    }
  } else {
    if (mold > 0) out += fuzz(180, 164, mold, stream(seed + 1));
    for (const x of [121, 239]) out += path(`M${x} 352V256M${x - 8} 268L${x} 256L${x + 8} 268`, 'none', COLOR.good, 3);
  }
  out += words(180, 388, touching ? 'Touching: no air where they meet' : 'Gaps between them: air gets round', 16);
  if (mold > 0) out += words(180, 410, 'Mold: gray fuzz on the bud', 15, COLOR.bad);
  return out;
}

export function stemState(dry) {
  const d = share(dry, 0);
  return d < 0.6 ? 'bends' : d < 0.85 ? 'creaks' : 'snaps';
}

// A thumb coming up from below to hold the stem at (x, y).
function thumb(x, y, turn) {
  return `<g transform="translate(${f1(x)} ${f1(y)}) rotate(${f1(turn)})">`
    + '<path d="M-23 74L-21 14C-20 -16 20 -16 21 14L23 74Z" fill="#b08a70" stroke="#6e503e" stroke-width="2"/>'
    + '<path d="M-11 4C-9 -8 9 -8 11 4L9 24C3 28 -3 28 -9 24Z" fill="#d6b6a4" stroke="#8a6753"/>'
    + '<path d="M-16 46q16 7 32 0" stroke="#8a6753" stroke-width="2" fill="none"/></g>';
}

// The three results in order, each a small drawing, with this one boxed.
function stemScale(state) {
  const steps = [
    ['bends', 'M-20 -6Q0 14 20 -6'],
    ['creaks', 'M-20 -6L0 4L20 -6M-4 11L0 4L4 11'],
    ['snaps', 'M-20 -7L-7 3M7 3L20 -7M-2 -8L0 -3M0 7L-2 13'],
  ];
  return steps.map(([name, icon], i) => {
    const on = name === state;
    return `<g transform="translate(${70 + i * 110} 262)">`
      + (on ? `<rect x="-44" y="-19" width="88" height="52" rx="10" fill="${COLOR.panel2}" stroke="${COLOR.text}" stroke-width="2.5"/>` : '')
      + path(icon, 'none', on ? COLOR.text : COLOR.line, on ? 5 : 3)
      + words(0, 26, name, on ? 15 : 13, on ? COLOR.text : COLOR.label, on ? 'font-weight="700"' : '')
      + '</g>';
  }).join('') + path('M121 259l8 6l-8 6M231 259l8 6l-8 6', 'none', COLOR.line, 2);
}

// How dry each answer looks, for a caller that names the answer itself.
const STEM_DRY = { bends: 0.3, creaks: 0.72, snaps: 1 };

export function stemTest(input) {
  const v = input || {};
  const dry = Object.hasOwn(STEM_DRY, v.state) ? STEM_DRY[v.state] : share(v.dry, 0);
  const push = share(v.push, 0);
  const bent = push > 0.05; // until then the stem keeps its answer to itself
  const state = bent ? stemState(dry) : 'rest';
  // Unbent, every stem is one colour; its own comes out as it gives.
  const shade = lerp(0.35, dry, share((push - 0.05) / 0.45));
  const bark = mix(COLOR.stem, '#9a7a4c', shade);
  const dark = mix('#3f5a2c', '#4a3618', shade);
  const grain = mix(bark, '#f6efd0', 0.42);
  // A ridged stem along path data d.
  const rod = (d) => `<path d="${d}" stroke="${dark}" stroke-width="28" stroke-linejoin="round" fill="none"/>`
    + `<path d="${d}" stroke="${bark}" stroke-width="24" stroke-linejoin="round" fill="none"/>`
    + `<g transform="translate(0 -5)"><path d="${d}" stroke="${grain}" stroke-width="1.6" stroke-dasharray="34 11" fill="none"/></g>`
    + `<g transform="translate(0 6)"><path d="${d}" stroke="${dark}" stroke-width="1.4" stroke-dasharray="19 15" fill="none"/></g>`;
  // The pale cut face at an end, and a node where a small leaf grew.
  const cut = (x, y, turn) => `<ellipse cx="${x}" cy="${f1(y)}" rx="6" ry="13" transform="rotate(${f1(turn)} ${x} ${f1(y)})" fill="#e3e6bd" stroke="${dark}" stroke-width="2"/>`;
  const green = mix(COLOR.leaf, '#98823e', shade);
  const node = (x, y, way) => path(`M${f1(x)} ${f1(y - 9)}L${f1(x + way * 5)} ${f1(y - 19)}`, 'none', dark, 8)
    + path([[14, 30], [44, 22], [-14, 20]].map(([turn, long]) => serratedLeaf(x + way * 5, y - 19, 90 - way * turn, long, long * 0.17, 0.3, 4).d).join(''), green, dark, 1.5);
  const Y = 110;
  let out = bent ? `<path d="M34 ${Y}H326" stroke="${COLOR.label}" stroke-width="1.5" stroke-dasharray="5 6" fill="none"/>` : '';
  if (state === 'rest' || state === 'bends') {
    const d = bent ? 86 * push : 0;
    const turn = (Math.atan2(d * 1.33, 70) * 180) / Math.PI;
    out += node(118, Y + d * 0.85, -1) + node(242, Y + d * 0.85, 1);
    out += rod(`M34 ${Y}C104 ${f1(Y + d * 1.33)} 256 ${f1(Y + d * 1.33)} 326 ${Y}`);
    out += cut(34, Y, turn) + cut(326, Y, -turn);
    // Green and whole when it bends: a long unbroken shine.
    if (bent) out += `<path d="M84 ${f1(Y + d * 0.58 - 2)}C132 ${f1(Y + d * 1.12 - 2)} 228 ${f1(Y + d * 1.12 - 2)} 276 ${f1(Y + d * 0.58 - 2)}" stroke="${COLOR.budLight}" stroke-width="4" stroke-linecap="round" fill="none"/>`;
    else out += path('M180 66V88M169 79L180 92L191 79', 'none', COLOR.focus, 5);
    out += thumb(72, Y + 17 + d * 0.22, 22 * (bent ? push : 0)) + thumb(288, Y + 17 + d * 0.22, -22 * (bent ? push : 0));
  } else if (state === 'creaks') {
    const d = 46 * push;
    const mid = Y + d;
    const turn = (Math.atan2(d, 146) * 180) / Math.PI;
    out += node(118, Y + d * 0.57, -1) + node(242, Y + d * 0.57, 1);
    out += rod(`M34 ${Y}L180 ${f1(mid)}L326 ${Y}`);
    out += cut(34, Y, turn) + cut(326, Y, -turn);
    // Split part way through from underneath, fibres still holding.
    out += `<path d="M160 ${f1(mid + 14)}L169 ${f1(mid)}L175 ${f1(mid + 6)}L181 ${f1(mid - 9)}L187 ${f1(mid + 3)}L200 ${f1(mid + 14)}Z" fill="#efe0b2" stroke="${dark}" stroke-width="2" stroke-linejoin="round"/>`
      + `<path d="M167 ${f1(mid + 6)}L193 ${f1(mid + 10)}M171 ${f1(mid + 1)}L188 ${f1(mid + 4)}M164 ${f1(mid + 11)}L197 ${f1(mid + 13)}" stroke="#a88a50" stroke-width="1.8"/>`;
    const loud = Math.max(mid - 30, 94);
    out += `<path d="M146 ${f1(loud)}l-8 -9l10 -5l-8 -10M214 ${f1(loud)}l8 -9l-10 -5l8 -10" stroke="${COLOR.text}" stroke-width="3" fill="none" stroke-linejoin="round" stroke-linecap="round"/>`;
    out += words(180, loud - 8, 'crk', 17, COLOR.text, 'font-style="italic" font-weight="700"');
    out += thumb(72, Y + 18 + d * 0.26, 16 * push) + thumb(288, Y + 18 + d * 0.26, -16 * push);
  } else {
    const d = 66 * push;
    const open = 30 * push;
    const turn = (Math.atan2(d, 138) * 180) / Math.PI;
    const piece = (sx, way) => {
      const ex = 180 - way * open;
      const ey = Y + d;
      const jag = `M${f1(ex - way * 8)} ${f1(ey - 14)}L${f1(ex + way * 16)} ${f1(ey - 10)}L${f1(ex + way * 1)} ${f1(ey - 3)}L${f1(ex + way * 22)} ${f1(ey + 4)}L${f1(ex - way * 8)} ${f1(ey + 13)}Z`;
      return rod(`M${sx} ${Y}L${f1(ex - way * 6)} ${f1(ey)}`)
        + `<path d="${jag}" fill="#efe0b2" stroke="${dark}" stroke-width="2" stroke-linejoin="round"/>`;
    };
    const down = (d * 84) / (140 - open);
    out += node(118, Y + down, -1) + node(242, Y + down, 1);
    out += piece(34, 1) + piece(326, -1) + cut(34, Y, turn) + cut(326, Y, -turn);
    out += `<path d="M180 ${f1(Y + d - 30)}v-26M157 ${f1(Y + d - 24)}l-14 -20M203 ${f1(Y + d - 24)}l14 -20M166 ${f1(Y + d + 30)}l-7 18M196 ${f1(Y + d + 30)}l8 18" stroke="${COLOR.focus}" stroke-width="4" stroke-linecap="round" fill="none"/>`
      + `<path d="M172 ${f1(Y + d + 40)}l9 -4l-2 8ZM190 ${f1(Y + d + 54)}l10 3l-8 5ZM160 ${f1(Y + d + 58)}l7 2l-6 5Z" fill="#efe0b2"/>`;
    out += thumb(74, Y + 18 + d * 0.3, 28 * push) + thumb(286, Y + 18 + d * 0.3, -28 * push);
  }
  if (bent) out += stemScale(state);
  const title = { rest: 'Bend the stem', bends: 'Bends', creaks: 'Creaks', snaps: 'Snaps!' }[state];
  const sub = { rest: 'Feel how it gives', bends: 'Still wet inside', creaks: 'Nearly there', snaps: 'Ready to jar' }[state];
  out += words(180, 32, title, 24, COLOR.text, 'font-weight="700"') + words(180, 54, sub, 15, COLOR.dim);
  return out;
}

export function weighBranch(input) {
  const v = input || {};
  const grams = clamp(v.grams, 0, 9999, 0);
  const dry = share(v.dry, 0);
  let out = `<g transform="translate(180 306) scale(3.5)">${scale(grams, v.exact === true)}</g>`;
  if (grams > 0) {
    // Lying across the pan, cut end to the left, with its shadow under it.
    out += `<ellipse cx="180" cy="194" rx="${f1(lerp(116, 104, dry))}" ry="${f1(lerp(19, 14, dry))}" fill="#000" opacity="0.22"/>`;
    out += `<g transform="translate(74 ${f1(lerp(170, 184, dry))}) rotate(-90) scale(0.72)">${branch({ dry, mold: 0, seed: real(v.seed, 5), lite: false })}</g>`;
  }
  // The unit is printed on the body, clear of the screen.
  out += words(286, 274, 'g', 18, COLOR.text, 'font-weight="700"');
  out += words(180, 24, grams <= 0 ? 'Empty pan' : dry < 0.2 ? 'Wet weight' : dry < 0.85 ? 'Still losing water' : 'Dry weight', 17, COLOR.text, 'font-weight="700"');
  return out;
}

const close = (group, title, view, svg) => ({ group, title, view, svg });
const room = (title, width, svg) => ({ group: 'Drying line in the room', title, world: true, view: [width + 20, ROOM_HEIGHT + 24], svg: () => `<g transform="translate(${(width + 20) / 2} ${ROOM_HEIGHT + 18})">${svg()}</g>` });
const mixed = [{ dry: 0, tag: 'd1' }, { dry: 0.35, tag: 'd3' }, null, { dry: 0.7, touch: true }, { dry: 1, tag: 'd8' }, { dry: 0.4, mold: 0.9 }];

export const gallery = [
  room('Line: six empty clips', 330, () => dryLine({})),
  room('Line: full, wet to dry, one touching, one moldy', 330, () => dryLine({ clips: mixed })),
  room('Closet rail: empty', 130, () => closetRail({})),
  room('Closet rail: two hung', 130, () => closetRail({ clips: [{ dry: 0 }, null, { dry: 1 }] })),
  close('Branch on the line', 'Just hung, tagged', BRANCH_VIEW, () => branchCloseUp({ dry: 0, name: 'Porch', note: 'day 1' })),
  close('Branch on the line', 'Half dry', BRANCH_VIEW, () => branchCloseUp({ dry: 0.5, name: 'Porch', note: 'day 4' })),
  close('Branch on the line', 'Dry', BRANCH_VIEW, () => branchCloseUp({ dry: 1 })),
  close('Branch on the line', 'Mold', BRANCH_VIEW, () => branchCloseUp({ dry: 0.3, mold: 0.9 })),
  close('Neighbors', 'Apart', BRANCH_VIEW, () => neighborsCloseUp({})),
  close('Neighbors', 'Touching', BRANCH_VIEW, () => neighborsCloseUp({ touching: true })),
  close('Neighbors', 'Touching and moldy', BRANCH_VIEW, () => neighborsCloseUp({ touching: true, mold: 0.8, dry: 0.4 })),
  { group: 'Paper tag', title: 'Name and day', world: true, view: [110, 74], svg: () => `<g transform="translate(55 66)">${clipTag({ name: 'Porch', note: 'day 4' })}</g>` },
  { group: 'Paper tag', title: 'Name only', world: true, view: [110, 74], svg: () => `<g transform="translate(55 66)">${clipTag({ name: 'Porch' })}</g>` },
  close('Stem test', 'Wet: bends', STEM_VIEW, () => stemTest({ dry: 0.3, push: 1 })),
  close('Stem test', 'Nearly: creaks', STEM_VIEW, () => stemTest({ dry: 0.72, push: 1 })),
  close('Stem test', 'Dry: snaps', STEM_VIEW, () => stemTest({ dry: 1, push: 1 })),
  close('Weighing a branch', 'Empty', WEIGH_VIEW, () => weighBranch({})),
  close('Weighing a branch', 'Wet', WEIGH_VIEW, () => weighBranch({ grams: 38.4, dry: 0 })),
  close('Weighing a branch', 'Dry: about a quarter', WEIGH_VIEW, () => weighBranch({ grams: 9.6, dry: 1, exact: true })),
];
