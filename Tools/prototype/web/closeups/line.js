// The drying line: branches hung upside down, from across the room and close up.
//
//   dryLine({ width, clips })     the line across the room. Stands on (0, 0).
//   closetRail({ width, clips })  the short rail in the closet. Stands on (0, 0).
//   lineLayout(kind, { width, clips })
//                                 where each clip is, for hit-testing: kind is
//                                 'line' or 'rail'. Same coordinates as above.
//     clips  a number of empty clips, or one entry per clip:
//            null (empty) or { dry, mold, tag, touch, seed }.
//            touch leans the branch against the next one
//   branchCloseUp({ dry, mold, seed, name, note })   one branch, BRANCH_VIEW
//   neighborsCloseUp({ dry, mold, touching, seed }) three side by side, BRANCH_VIEW
//   clipTag({ name, note })       the paper tag. Stands on (0, 0).
//   stemState(dry)                'bends', 'creaks' or 'snaps'
//   stemTest({ dry, push })       bending the cut stem, STEM_VIEW
//   weighBranch({ grams, dry, exact, seed })         on the scale, WEIGH_VIEW
//
// dry is 0 (just cut) to 1 (bone dry); a branch keeps about a quarter of its
// weight by then. mold is 0 to 1.

import { COLOR, along, clamp, dots, f1, lerp, mix, real, serratedLeaf, share, stream } from './kit.js';
import { scale } from '../art.js';
import { escapeHtml } from '../words.js';

export const BRANCH_VIEW = [360, 420];
export const STEM_VIEW = [360, 300];
export const WEIGH_VIEW = [360, 320];
const ROOM_HEIGHT = 108;
const LINE_Y = -100;
const BRANCH_LENGTH = 300;
const SMALL = 0.28;

const short = (text, n) => String(text ?? '').slice(0, n);
const words = (x, y, text, size = 15, fill = COLOR.text, extra = '') =>
  `<text x="${f1(x)}" y="${f1(y)}" text-anchor="middle" font-size="${size}" fill="${fill}" ${extra}>${escapeHtml(text)}</text>`;

// A teardrop from its base, pointing at `angle`.
function drop(x, y, angle, length, halfWidth) {
  const at = (t, k) => {
    const [px, py] = along(x, y, angle, length * t);
    const [qx, qy] = along(px, py, angle + 90, halfWidth * k);
    return `${f1(qx)} ${f1(qy)}`;
  };
  return `M${f1(x)} ${f1(y)}C${at(0, 1.3)} ${at(0.66, 1.05)} ${at(1, 0)}C${at(0.66, -1.05)} ${at(0, -1.3)} ${f1(x)} ${f1(y)}Z`;
}

// A bud running from (x, y) along `angle`. Wet it is fat and smooth; dry it is
// small, tight and creased.
function cluster(x, y, angle, length, dry, random, lite) {
  const thin = lerp(1, 0.6, dry);
  const len = length * lerp(1, 0.8, dry);
  const body = mix(mix(COLOR.bud, '#77823f', Math.min(1, dry * 1.3)), '#6a5628', Math.max(0, dry - 0.55) * 1.3);
  const edge = mix(COLOR.budShade, '#35301a', dry);
  const steps = lite ? 3 : 5;
  let back = '';
  let front = '';
  let shine = '';
  let creases = '';
  let hairs = '';
  const frost = [];
  for (let i = 0; i < steps; i += 1) {
    const t = i / steps;
    const [px, py] = along(x, y, angle, len * t * 0.8);
    const fat = (1 - t * 0.45) * thin;
    for (const side of [-1, 1]) {
      const a = angle + side * lerp(48, 30, dry) + (random() - 0.5) * 18;
      const l = len * (0.34 + random() * 0.08) * (1 - t * 0.25);
      back += drop(px, py, a, l, 16 * fat);
      const [sx, sy] = along(px, py, a, l * 0.35);
      const [tx, ty] = along(px, py, a, l * 0.7);
      shine += `M${f1(sx)} ${f1(sy)}L${f1(tx)} ${f1(ty)}`;
      if (!lite) {
        const [hx, hy] = along(px, py, a, l * 0.85);
        const [kx, ky] = along(hx, hy, a + side * 25, lerp(11, 6, dry));
        const [ex, ey] = along(hx, hy, a + side * lerp(70, 110, dry), lerp(13, 7, dry));
        hairs += `M${f1(hx)} ${f1(hy)}Q${f1(kx)} ${f1(ky)} ${f1(ex)} ${f1(ey)}`;
        frost.push(along(px, py, a + 12, l * 0.6));
        if (dry < 0.6) frost.push(along(px, py, a - 10, l * 0.42));
        if (dry > 0.35) {
          const [a1, b1] = along(...along(px, py, a, l * 0.25), a + 90, 6 * fat);
          const [a2, b2] = along(...along(px, py, a, l * 0.5), a - 90, 4 * fat);
          const [a3, b3] = along(...along(px, py, a, l * 0.75), a + 90, 3 * fat);
          creases += `M${f1(a1)} ${f1(b1)}L${f1(a2)} ${f1(b2)}L${f1(a3)} ${f1(b3)}`;
        }
      }
    }
    front += drop(px, py, angle + (random() - 0.5) * 24, len * 0.34, 15 * fat);
  }
  const tail = drop(...along(x, y, angle, len * 0.68), angle, len * 0.34, 13 * thin);
  let out = `<path d="${back}" fill="${mix(body, edge, 0.35)}" stroke="${edge}" stroke-width="1.3"/>`
    + `<path d="${front}${tail}" fill="${body}" stroke="${edge}" stroke-width="1.3"/>`;
  // Too small to see across the room, so the line leaves it out.
  if (!lite) out += `<path d="${shine}" stroke="${mix(COLOR.budLight, body, 0.2 + dry * 0.7)}" stroke-width="2.2" stroke-linecap="round" fill="none"/>`;
  if (creases) out += `<path d="${creases}" stroke="#2a2612" stroke-width="1.4" fill="none"/>`;
  if (!lite) {
    out += `<path d="${hairs}" stroke="${mix(COLOR.hair, COLOR.hairLate, dry)}" stroke-width="2" stroke-linecap="round" fill="none"/>`
      + `<path d="${dots(frost)}" stroke="${mix(COLOR.resin, '#d9cfa0', dry)}" stroke-width="2.4" stroke-linecap="round" fill="none"/>`;
  }
  return out;
}

// Dead brown bud with gray fuzz standing off it.
function fuzz(x, y, amount, random, size = 1) {
  const r = (12 + 22 * amount) * size;
  let out = '';
  for (const [ox, oy, k] of [[-0.4, -0.25, 0.7], [0.35, -0.1, 0.8], [-0.05, 0.45, 0.65]]) {
    out += `<circle cx="${f1(x + ox * r)}" cy="${f1(y + oy * r)}" r="${f1(k * r)}" fill="#6e5b3e" opacity="0.85"/>`;
  }
  let strands = '';
  const puffs = [];
  const n = Math.round(30 + 60 * amount);
  for (let i = 0; i < n; i += 1) {
    const a = random() * 360;
    const [px, py] = along(x, y, a, Math.sqrt(random()) * r * 1.25);
    const [qx, qy] = along(px, py, a + (random() - 0.5) * 80, (6 + random() * 9) * size);
    strands += `M${f1(px)} ${f1(py)}L${f1(qx)} ${f1(qy)}`;
    if (i % 2) puffs.push([px, py]);
  }
  return `${out}<path d="${strands}" stroke="#eef0ea" stroke-width="${f1(1.3 * Math.max(1, size))}" stroke-linecap="round" fill="none"/>`
    + `<path d="${dots(puffs)}" stroke="#c6cac3" stroke-width="${f1(4.4 * size)}" stroke-linecap="round" fill="none"/>`;
}

// A leaf: broad and held out when wet, curled into a narrow hook when dry.
function leaf(x, y, side, dry, lite) {
  const angle = -90 + side * lerp(80, 36, dry);
  const l = serratedLeaf(x, y, angle, lerp(96, 72, dry), lerp(18, 6, dry), lerp(0.3, 0.1, dry), lite ? 4 : 6);
  const fill = mix(COLOR.leaf, '#93713a', dry);
  const line = mix('#2f5a29', '#4a3616', dry);
  let out = `<path d="${l.d}" fill="${fill}" stroke="${line}" stroke-width="1.6" stroke-linejoin="round"/>`;
  if (!lite) out += `<path d="${l.vein}" stroke="${mix('#a9cc84', '#2a2010', dry)}" stroke-width="1.3" fill="none"/>`;
  if (dry > 0.45) {
    const [tx, ty] = l.tip;
    out += `<path d="M${f1(tx)} ${f1(ty)}q${f1(side * 13 * dry)} ${f1(9 * dry)} ${f1(side * 12 * dry)} ${f1(-4 * dry)}q${f1(-side * 2)} ${f1(-7 * dry)} ${f1(-side * 7 * dry)} ${f1(-2 * dry)}" stroke="${fill}" stroke-width="4" stroke-linecap="round" fill="none"/>`;
  }
  return out;
}

// One branch hanging from (0, 0), about BRANCH_LENGTH long and 170 wide wet.
function branch({ dry, mold, seed, lite }) {
  const random = stream(seed);
  const stem = mix(COLOR.stem, '#8a6f45', dry);
  const len = BRANCH_LENGTH * lerp(1, 0.96, dry);
  let out = `<path d="M0 0Q${f1(5 - dry * 2)} ${f1(len * 0.45)} 0 ${f1(len * 0.78)}" stroke="${stem}" stroke-width="${f1(lerp(11, 7, dry))}" stroke-linecap="round" fill="none"/>`
    + `<ellipse cy="1" rx="${f1(lerp(6.5, 4, dry))}" ry="3" fill="#d7dfae" stroke="${stem}"/>`;
  const sides = [[0.11, -1], [0.2, 1], [0.36, -1], [0.45, 1], [0.59, -1], [0.67, 1]];
  out += leaf(0, len * 0.14, 1, dry, lite) + leaf(0, len * 0.29, -1, dry, lite) + leaf(0, len * 0.53, 1, dry, lite);
  const buds = [];
  for (const [t, side] of sides) {
    const angle = -90 + side * lerp(56, 25, dry) + (random() - 0.5) * 10;
    const [ex, ey] = along(0, len * t, angle, lerp(30, 20, dry));
    out += `<path d="M0 ${f1(len * t - 6)}L${f1(ex)} ${f1(ey)}" stroke="${stem}" stroke-width="${f1(lerp(6, 4, dry))}" stroke-linecap="round" fill="none"/>`;
    const length = lerp(70, 54, t) + random() * 8;
    const aim = angle - side * lerp(8, 10, dry);
    out += cluster(ex, ey, aim, length, dry, random, lite);
    buds.push(along(ex, ey, aim, length * 0.5));
  }
  out += cluster(0, len * 0.66, -90, 100, dry, random, lite);
  if (mold > 0) {
    out += fuzz(buds[3][0], buds[3][1], mold, random);
    if (mold > 0.45) out += fuzz(4, len * 0.8, mold * 0.8, random);
    if (mold > 0.75) out += fuzz(buds[0][0], buds[0][1], mold * 0.7, random);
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
export function clipTag(input = {}) {
  const name = short(input.name, 9) || 'No name';
  const note = short(input.note, 9);
  const h = note ? 42 : 27;
  return `<g transform="rotate(-3)"><path d="M0 ${-h - 12}V${-h + 4}" stroke="#d8dde4" stroke-width="1.6"/>`
    + `<path d="M-38 ${-h + 7}L-30 ${-h}H30L38 ${-h + 7}V0H-38Z" fill="${COLOR.paper}" stroke="#a89c80"/>`
    + `<circle cy="${-h + 5}" r="2.4" fill="${COLOR.ink}"/>`
    + words(0, note ? -19 : -7, name, 13, COLOR.ink, 'font-weight="700" font-style="italic"')
    + (note ? words(0, -5, note, 13, COLOR.ink, 'font-style="italic"') : '')
    + '</g>';
}

function spec(kind, input = {}) {
  const rail = kind === 'rail';
  const width = clamp(input.width, 80, 800, rail ? 130 : 330);
  const list = Array.isArray(input.clips) ? input.clips.slice(0, 12) : null;
  const n = list ? list.length : Math.round(clamp(input.clips, 0, 12, rail ? 3 : 6));
  const entries = Array.from({ length: n }, (_, i) => (list && list[i] && typeof list[i] === 'object' ? list[i] : null));
  const pad = rail ? 8 : 12;
  const gap = n ? (width - pad * 2) / n : 0;
  const clips = entries.map((entry, i) => {
    const x = -width / 2 + pad + gap * (i + 0.5);
    // The room line sags in the middle; the rail is stiff.
    const u = (x * 2) / width;
    const y = LINE_Y + (rail ? 0 : 9 * (1 - u * u));
    return { x, y, entry };
  });
  return { rail, width, gap, clips };
}

export function lineLayout(kind, input = {}) {
  const { clips, gap } = spec(kind, input);
  const w = Math.min(gap, 60);
  return clips.map(({ x, y, entry }, i) => ({
    index: i, x, y, full: Boolean(entry), box: [x - w / 2, y - 8, w, -y + 8],
  }));
}

function hanging(kind, input) {
  const { rail, width, clips } = spec(kind, input);
  const half = width / 2;
  let out = rail
    ? `<path d="M${-half} ${LINE_Y - 8}V${LINE_Y + 4}M${half} ${LINE_Y - 8}V${LINE_Y + 4}" stroke="#b5bcc6" stroke-width="4" stroke-linecap="round"/>`
      + `<path d="M${-half} ${LINE_Y}H${half}" stroke="#c9ced6" stroke-width="5" stroke-linecap="round"/>`
    : `<path d="M${-half} ${LINE_Y}Q0 ${LINE_Y + 18} ${half} ${LINE_Y}" stroke="#e6dcc3" stroke-width="2.2" fill="none"/>`
      + `<circle cx="${-half}" cy="${LINE_Y}" r="3.6" fill="#c9ced6" stroke="#2b2f35"/><circle cx="${half}" cy="${LINE_Y}" r="3.6" fill="#c9ced6" stroke="#2b2f35"/>`;
  let tags = '';
  clips.forEach(({ x, y, entry }, i) => {
    if (!entry) { out += peg(x, y + 1, false); return; }
    const dry = share(entry.dry, 0);
    const size = Math.min(SMALL, (-y - 8) / (BRANCH_LENGTH + 20));
    const lean = entry.touch ? -17 : 0;
    out += `<g transform="translate(${f1(x)} ${f1(y + 7)}) rotate(${lean}) scale(${f1(size * 100) / 100})">${branch({ dry, mold: share(entry.mold, 0), seed: real(entry.seed, i + 3), lite: true })}</g>`;
    out += peg(x, y + 3, true);
    if (entry.tag) {
      const tag = short(entry.tag, 3);
      tags += `<rect x="${f1(x - 13)}" y="${f1(y - 24)}" width="26" height="17" rx="2" fill="${COLOR.paper}" stroke="#a89c80"/>`
        + words(x, y - 11, tag, 13, COLOR.ink);
    }
  });
  return out + tags;
}

export const dryLine = (input = {}) => hanging('line', input);
export const closetRail = (input = {}) => hanging('rail', input);

function dryWords(dry) {
  if (dry < 0.2) return 'Just hung: fat and soft';
  if (dry < 0.55) return 'Drying: leaves curling';
  if (dry < 0.85) return 'Nearly dry: shrunk';
  return 'Dry: small, dark and curled';
}

export function branchCloseUp(input = {}) {
  const dry = share(input.dry, 0);
  const mold = share(input.mold, 0);
  const note = input.note ?? '';
  let out = '<path d="M20 34Q180 46 340 34" stroke="#e6dcc3" stroke-width="3" fill="none"/>';
  out += `<g transform="translate(180 48)">${branch({ dry, mold, seed: real(input.seed, 5), lite: false })}</g>`;
  out += peg(180, 45, true, 1.9);
  if (input.name || note) out += `<g transform="translate(72 98)">${clipTag({ name: input.name, note })}</g>`;
  out += words(180, 408, mold > 0 ? 'Mold: gray fuzz on the bud' : dryWords(dry), 16);
  return out;
}

export function neighborsCloseUp(input = {}) {
  const dry = share(input.dry, 0.3);
  const mold = share(input.mold, 0);
  const touching = input.touching === true;
  const seed = real(input.seed, 11);
  const size = 0.68;
  const xs = touching ? [112, 180, 248] : [62, 180, 298];
  let out = '<path d="M8 48Q180 64 352 48" stroke="#e6dcc3" stroke-width="3" fill="none"/>';
  xs.forEach((x, i) => {
    const y = i === 1 ? 57 : 54;
    out += `<g transform="translate(${x} ${y + 3}) scale(${size})">${branch({ dry, mold: 0, seed: seed + i * 7, lite: false })}</g>${peg(x, y, true, 1.5)}`;
  });
  if (touching) {
    const random = stream(seed + 1);
    let marks = '';
    for (const [x, y] of [[146, 168], [214, 210]]) {
      if (mold > 0) out += fuzz(x, y, mold, random);
      marks += `<ellipse cx="${x}" cy="${y}" rx="24" ry="34" fill="none" stroke="${COLOR.focus}" stroke-width="2.5" stroke-dasharray="7 5"/>`;
    }
    out += marks;
  } else {
    if (mold > 0) out += fuzz(180, 190, mold, stream(seed + 1));
    for (const x of [121, 239]) out += `<path d="M${x} 290V352M${x - 6} 300L${x} 290L${x + 6} 300" stroke="${COLOR.good}" stroke-width="2.5" fill="none" stroke-linecap="round"/>`;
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
  return `<g transform="translate(${f1(x)} ${f1(y)}) rotate(${turn})">`
    + '<path d="M-23 74L-21 14C-20 -16 20 -16 21 14L23 74Z" fill="#b08a70" stroke="#6e503e" stroke-width="2"/>'
    + '<path d="M-11 4C-9 -8 9 -8 11 4L9 24C3 28 -3 28 -9 24Z" fill="#d6b6a4" stroke="#8a6753"/>'
    + '<path d="M-16 46q16 7 32 0" stroke="#8a6753" stroke-width="2" fill="none"/></g>';
}

export function stemTest(input = {}) {
  const dry = share(input.dry, 0);
  const push = share(input.push, 1);
  const state = stemState(dry);
  const bark = mix(COLOR.stem, '#9a7a4c', dry);
  const dark = mix('#3f5a2c', '#4a3618', dry);
  const rod = (d, w = 24) => `<path d="${d}" stroke="${dark}" stroke-width="${w + 4}" stroke-linecap="round" stroke-linejoin="round" fill="none"/>`
    + `<path d="${d}" stroke="${bark}" stroke-width="${w}" stroke-linecap="round" stroke-linejoin="round" fill="none"/>`;
  const Y = 110;
  let out = `<path d="M40 ${Y}H320" stroke="${COLOR.label}" stroke-width="1.5" stroke-dasharray="5 6" fill="none"/>`;
  if (state === 'bends') {
    const d = 86 * push;
    out += rod(`M44 ${Y}C110 ${f1(Y + d * 1.33)} 250 ${f1(Y + d * 1.33)} 316 ${Y}`);
    // Green and whole: a long unbroken shine.
    out += `<path d="M84 ${f1(Y + d * 0.55 - 6)}C132 ${f1(Y + d * 1.12 - 6)} 228 ${f1(Y + d * 1.12 - 6)} 276 ${f1(Y + d * 0.55 - 6)}" stroke="${COLOR.budLight}" stroke-width="4" stroke-linecap="round" fill="none"/>`;
    out += thumb(64, Y + 16 + d * 0.12, 22 * push) + thumb(296, Y + 16 + d * 0.12, -22 * push);
  } else if (state === 'creaks') {
    const d = 46 * push;
    const mid = Y + d;
    out += rod(`M44 ${Y}L180 ${f1(mid)}L316 ${Y}`);
    // Split part way through from underneath, fibres still holding.
    out += `<path d="M170 ${f1(mid + 14)}L175 ${f1(mid - 2)}L180 ${f1(mid + 3)}L184 ${f1(mid - 6)}L191 ${f1(mid + 14)}Z" fill="#e6d6a8" stroke="${dark}" stroke-width="2"/>`
      + `<path d="M172 ${f1(mid + 9)}L189 ${f1(mid + 11)}M174 ${f1(mid + 3)}L186 ${f1(mid + 5)}" stroke="#a88a50" stroke-width="2"/>`;
    out += `<path d="M146 ${f1(mid - 30)}l-8 -9l10 -5l-8 -10M214 ${f1(mid - 30)}l8 -9l-10 -5l8 -10" stroke="${COLOR.text}" stroke-width="3" fill="none" stroke-linejoin="round" stroke-linecap="round"/>`;
    out += words(180, mid - 38, 'crk', 17, COLOR.text, 'font-style="italic" font-weight="700"');
    out += thumb(64, Y + 22, 16) + thumb(296, Y + 22, -16);
  } else {
    const d = 66 * push;
    const open = 30 * push;
    const half = (sx, way) => {
      const ex = 180 - way * open;
      const ey = Y + d;
      const jag = `M${f1(ex - way * 2)} ${f1(ey - 13)}L${f1(ex + way * 16)} ${f1(ey - 9)}L${f1(ex + way * 2)} ${f1(ey - 2)}L${f1(ex + way * 22)} ${f1(ey + 4)}L${f1(ex - way * 2)} ${f1(ey + 13)}Z`;
      return rod(`M${sx} ${Y}L${f1(ex - way * 8)} ${f1(ey - way * 0)}`)
        + `<path d="${jag}" fill="#efe0b2" stroke="${dark}" stroke-width="2" stroke-linejoin="round"/>`;
    };
    out += half(44, 1) + half(316, -1);
    out += `<path d="M180 ${f1(Y + d - 30)}v-26M157 ${f1(Y + d - 24)}l-14 -20M203 ${f1(Y + d - 24)}l14 -20M166 ${f1(Y + d + 30)}l-7 18M196 ${f1(Y + d + 30)}l8 18" stroke="${COLOR.focus}" stroke-width="4" stroke-linecap="round" fill="none"/>`
      + `<path d="M172 ${f1(Y + d + 40)}l9 -4l-2 8ZM190 ${f1(Y + d + 58)}l10 3l-8 5ZM160 ${f1(Y + d + 64)}l7 2l-6 5Z" fill="#efe0b2"/>`;
    out += thumb(70, Y + 24, 28 * push) + thumb(290, Y + 24, -28 * push);
  }
  const title = { bends: 'Bends', creaks: 'Creaks', snaps: 'Snaps!' }[state];
  const sub = { bends: 'Still wet inside', creaks: 'Nearly there', snaps: 'Dry through' }[state];
  out += words(180, 32, title, 24, COLOR.text, 'font-weight="700"') + words(180, 54, sub, 15, COLOR.dim);
  return out;
}

export function weighBranch(input = {}) {
  const grams = clamp(input.grams, 0, 9999, 0);
  const dry = share(input.dry, 0);
  let out = `<g transform="translate(180 306) scale(3.5)">${scale(grams, input.exact === true)}</g>`;
  if (grams > 0) {
    // Lying on the pan, cut end to the left.
    out += `<g transform="translate(62 ${f1(lerp(146, 158, dry))}) rotate(-90) scale(0.78)">${branch({ dry, mold: 0, seed: real(input.seed, 5), lite: false })}</g>`;
  }
  out += words(260, 274, 'g', 18, '#1a2417', 'font-weight="700"');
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
  close('Stem test', 'Wet: bends', STEM_VIEW, () => stemTest({ dry: 0.3 })),
  close('Stem test', 'Nearly: creaks', STEM_VIEW, () => stemTest({ dry: 0.72 })),
  close('Stem test', 'Dry: snaps', STEM_VIEW, () => stemTest({ dry: 1 })),
  close('Weighing a branch', 'Empty', WEIGH_VIEW, () => weighBranch({})),
  close('Weighing a branch', 'Wet', WEIGH_VIEW, () => weighBranch({ grams: 38.4, dry: 0 })),
  close('Weighing a branch', 'Dry: about a quarter', WEIGH_VIEW, () => weighBranch({ grams: 9.6, dry: 1, exact: true })),
];
