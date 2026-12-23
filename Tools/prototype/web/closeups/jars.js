// The cure jars, close up and on the shelf, and the squeeze test.
//
//   jarCloseUp({ fill, lid, fog, mold, label, seed })   JAR_VIEW
//   shelfJar({ fill, lid, fog, mold, label, seed })     stands on (0, 0)
//   jarShelf({ jars, width })     a board of jars, stands on (0, 0); null in the
//                                 list is a gap
//   shelfLayout({ jars, width })  where each jar is, for hit-testing
//   squeezeCloseUp({ feel, press })                     SQUEEZE_VIEW
//
//     fill   0 to 1      lid    true is screwed on (the default), false is off
//     fog    0 to 1, water on the glass: it was jarred too wet
//     mold   0 to 1      label  the name, written by hand
//     feel   'damp' (springs back), 'crisp' (crumbles) or 'moldy'
//     press  0 is not touched, 1 is squeezed (the default)

import { COLOR, along, clamp, dots, f1, lerp, mix, real, share, stream } from './kit.js';
import { escapeHtml } from '../words.js';

export const JAR_VIEW = [360, 440];
export const SQUEEZE_VIEW = [360, 340];
export const FEELS = ['damp', 'crisp', 'moldy'];

const HAND = "font-family: 'Caveat', 'Segoe Print', 'Bradley Hand', 'Comic Sans MS', cursive";
const words = (x, y, text, size = 15, fill = COLOR.text, extra = '') =>
  `<text x="${f1(x)}" y="${f1(y)}" text-anchor="middle" font-size="${size}" fill="${fill}" ${extra}>${escapeHtml(text)}</text>`;

// Writing that wobbles a little, letter by letter.
function written(x, y, text, size) {
  const turns = [...text].map((_, i) => [-4, 3, -1, 4, -3, 1][i % 6]).join(' ');
  return words(x, y, text, size, '#1d2c55', `rotate="${turns}" font-weight="700" font-style="italic" style="${HAND}"`);
}

// A teardrop from its base, pointing at `angle`.
function drop(x, y, angle, length, halfWidth) {
  const at = (t, k) => {
    const [px, py] = along(x, y, angle, length * t);
    return along(px, py, angle + 90, halfWidth * k).map(f1).join(' ');
  };
  return `M${f1(x)} ${f1(y)}C${at(0, 1.3)} ${at(0.66, 1.05)} ${at(1, 0)}C${at(0.66, -1.05)} ${at(0, -1.3)} ${f1(x)} ${f1(y)}Z`;
}

// A small bud about r from its middle to its edge: swollen bracts crowding
// towards one end, curled hairs, frost.
function nug(x, y, r, random, { lite = false, dull = 0 } = {}) {
  const tone = mix(mix('#8db45c', '#a9c96f', random()), '#77683a', dull);
  const edge = mix('#3f5c2a', '#3a2c14', dull);
  const axis = 90 + (random() - 0.5) * 150;
  let outer = '';
  let inner = '';
  let shine = '';
  let hairs = '';
  const frost = [];
  const bract = (bx, by, a, length, half) => {
    const [sx, sy] = along(...along(bx, by, a, length * 0.35), a + 90, half * 0.4);
    const [tx, ty] = along(...along(bx, by, a, length * 0.7), a + 90, half * 0.25);
    shine += `M${f1(sx)} ${f1(sy)}L${f1(tx)} ${f1(ty)}`;
    frost.push(along(bx, by, a + 14, length * 0.6), along(bx, by, a - 12, length * 0.4));
    return drop(bx, by, a, length, half);
  };
  // Pairs of bracts up a short stalk, all reaching towards the tip.
  const pairs = lite ? 2 : 4;
  for (let i = 0; i < pairs; i += 1) {
    const t = i / pairs;
    const [px, py] = along(x, y, axis, r * lerp(-0.72, 0.3, t));
    const fat = 1 - t * 0.35;
    for (const side of [-1, 1]) {
      const a = axis + side * (lite ? 50 : lerp(72, 36, t)) + (random() - 0.5) * 18;
      outer += bract(px, py, a, r * (0.84 + random() * 0.16) * fat, r * 0.44 * fat);
    }
    inner += bract(px, py, axis + (random() - 0.5) * 28, r * 0.72 * fat, r * 0.38 * fat);
  }
  inner += bract(...along(x, y, axis, r * 0.3), axis, r * 0.75, r * 0.3);
  for (let i = 0; i < (lite ? 2 : 6); i += 1) {
    const a = axis + i * 61 + random() * 30;
    const [px, py] = along(x, y, a, r * (0.35 + random() * 0.35));
    const [qx, qy] = along(px, py, a + 55, r * 0.3);
    const [ex, ey] = along(px, py, a - 5, r * 0.46);
    hairs += `M${f1(px)} ${f1(py)}Q${f1(qx)} ${f1(qy)} ${f1(ex)} ${f1(ey)}`;
  }
  const width = lite ? 0.8 : 1.3;
  let out = `<path d="${outer}" fill="${mix(tone, edge, 0.3)}" stroke="${edge}" stroke-width="${width}" stroke-linejoin="round"/>`
    + `<path d="${inner}" fill="${tone}" stroke="${edge}" stroke-width="${width}" stroke-linejoin="round"/>`
    + `<path d="${shine}" stroke="${mix(COLOR.budLight, tone, dull * 0.7)}" stroke-width="${lite ? 1.1 : 2}" fill="none" stroke-linecap="round"/>`
    + `<path d="${hairs}" stroke="${mix(COLOR.hair, COLOR.hairLate, dull)}" stroke-width="${lite ? 1.2 : 2}" fill="none" stroke-linecap="round"/>`;
  if (!lite) out += `<path d="${dots(frost)}" stroke="${COLOR.resin}" stroke-width="2.4" stroke-linecap="round" fill="none"/>`;
  return out;
}

// Gray fuzz over a brown patch.
function fuzz(x, y, r, random, lite = false) {
  let out = `<circle cx="${f1(x)}" cy="${f1(y)}" r="${f1(r * 0.85)}" fill="#6e5b3e" opacity="0.85"/>`;
  let strands = '';
  const puffs = [];
  for (let i = 0; i < (lite ? 12 : 48); i += 1) {
    const a = random() * 360;
    const [px, py] = along(x, y, a, Math.sqrt(random()) * r);
    const [qx, qy] = along(px, py, a + (random() - 0.5) * 80, r * (0.25 + random() * 0.35));
    strands += `M${f1(px)} ${f1(py)}L${f1(qx)} ${f1(qy)}`;
    if (i % 2) puffs.push([px, py]);
  }
  out += `<path d="${strands}" stroke="#f0f2ec" stroke-width="${lite ? 0.9 : 1.4}" stroke-linecap="round" fill="none"/>`
    + `<path d="${dots(puffs)}" stroke="#c9cdc6" stroke-width="${f1(Math.max(1.6, r * 0.18))}" stroke-linecap="round" fill="none"/>`;
  return out;
}

function values(input) {
  return {
    fill: share(input.fill, 0),
    lid: input.lid !== false,
    fog: share(input.fog, 0),
    mold: share(input.mold, 0),
    label: String(input.label ?? '').trim(),
    seed: real(input.seed, 9),
  };
}

// Water on the inside of the glass: a haze, then drops with a glint and runs.
function mist(x0, x1, y0, y1, amount, random, size) {
  if (amount <= 0) return '';
  let out = `<rect x="${f1(x0)}" y="${f1(y0)}" width="${f1(x1 - x0)}" height="${f1(y1 - y0)}" rx="${f1(14 * size)}" fill="#e8f1f6" opacity="${f1(amount * 0.42)}"/>`;
  let drops = '';
  let glints = '';
  let runs = '';
  const n = Math.round(amount * (size < 0.5 ? 16 : 70));
  for (let i = 0; i < n; i += 1) {
    const x = lerp(x0 + 6 * size, x1 - 6 * size, random());
    // More of it high up, away from the buds.
    const y = lerp(y0 + 6 * size, y1 - 14 * size, random() ** 1.6);
    const r = Math.max(1.1, (2 + random() * 4.5) * size);
    drops += `M${f1(x)} ${f1(y - r * 1.5)}Q${f1(x + r * 1.3)} ${f1(y + r * 0.1)} ${f1(x)} ${f1(y + r)}Q${f1(x - r * 1.3)} ${f1(y + r * 0.1)} ${f1(x)} ${f1(y - r * 1.5)}Z`;
    glints += `M${f1(x - r * 0.3)} ${f1(y)}h0.01`;
    if (i % 9 === 0) runs += `M${f1(x)} ${f1(y - r)}v${f1(-(14 + random() * 26) * size)}`;
  }
  out += `<path d="${runs}" stroke="#eef7fc" stroke-width="${f1(2.4 * size)}" stroke-linecap="round" opacity="0.6" fill="none"/>`
    + `<path d="${drops}" fill="#d5eaf6" fill-opacity="0.75" stroke="#ffffff" stroke-width="${size < 0.5 ? 0.5 : 1}"/>`
    + `<path d="${glints}" stroke="#ffffff" stroke-width="${f1(Math.max(1, 2.6 * size))}" stroke-linecap="round" fill="none"/>`;
  return out;
}

// The buds in a jar whose inside runs from x0 to x1, with its floor at y1.
function heap(x0, x1, y0, y1, v, r, lite) {
  const random = stream(v.seed);
  if (v.fill <= 0) return { svg: '', top: y1 };
  const cols = Math.max(2, Math.round((x1 - x0) / (r * 1.55)));
  const height = (y1 - y0) * v.fill;
  const rows = Math.max(1, Math.round((height - r * 0.4) / (r * 1.35)));
  const step = rows > 1 ? (height - r * 1.9) / (rows - 1) : 0;
  let out = '';
  const spots = [];
  for (let row = 0; row < rows; row += 1) {
    const odd = row % 2;
    const n = cols - odd;
    const w = (x1 - x0 - r * 2) / (cols - 1);
    for (let c = 0; c < n; c += 1) {
      const x = x0 + r + w * (c + odd / 2) + (random() - 0.5) * r * 0.3;
      const y = y1 - r * 0.95 - step * row + (random() - 0.5) * r * 0.25;
      out += nug(x, y, r * (0.86 + random() * 0.14), random, { lite, dull: v.mold * 0.25 });
      spots.push([x, y]);
    }
  }
  if (v.mold > 0) {
    const n = Math.max(1, Math.round(v.mold * spots.length * 0.4));
    for (let i = 0; i < n; i += 1) {
      // Starting near the front and middle, where it is seen.
      const [x, y] = spots[(Math.floor(spots.length / 2) + i * 5) % spots.length];
      out += fuzz(x, y, r * lerp(0.55, 0.95, v.mold), random, lite);
    }
  }
  return { svg: out, top: y1 - height };
}

export function jarCloseUp(input = {}) {
  const v = values(input);
  const random = stream(v.seed + 1);
  const glass = 'M112 82V100C112 116 66 120 66 152V382Q66 404 90 404H270Q294 404 294 382V152C294 120 248 116 248 100V82';
  let out = `<path d="${glass}Z" fill="#9fb8c8" fill-opacity="0.12"/>`
    + '<ellipse cx="180" cy="406" rx="120" ry="7" fill="#000000" opacity="0.35"/>';
  out += heap(74, 286, 122, 396, v, 33, false).svg;
  out += mist(72, 288, 122, 396, v.fog, random, 1);
  out += `<path d="${glass}" fill="none" stroke="#cfdde8" stroke-width="3" stroke-linejoin="round"/>`
    + '<path d="M82 160V370M94 140q-10 4 -12 12M278 320V376" stroke="#ffffff" stroke-width="5" stroke-linecap="round" opacity="0.4" fill="none"/>'
    + '<path d="M110 90H250M110 99H250" stroke="#cfdde8" stroke-width="3" stroke-linecap="round" fill="none"/>';
  if (v.label) {
    out += `<g transform="rotate(-2.5 180 316)"><rect x="104" y="291" width="152" height="50" rx="3" fill="${COLOR.paper}" stroke="#a89c80" stroke-width="1.5"/>`
      + '<path d="M96 288l24 -5l4 13l-24 5ZM240 334l23 -6l5 13l-23 6Z" fill="#d9c58e" opacity="0.85"/>'
      + written(180, 325, v.label.slice(0, 12), v.label.length > 9 ? 22 : 27) + '</g>';
  }
  if (v.lid) {
    out += '<rect x="102" y="56" width="156" height="36" rx="6" fill="#b9bfc8" stroke="#6f7784" stroke-width="2"/>'
      + '<path d="M114 64V86M128 64V86M142 64V86M156 64V86M170 64V86M184 64V86M198 64V86M212 64V86M226 64V86M240 64V86" stroke="#7c8490" stroke-width="3"/>'
      + '<path d="M108 61H252" stroke="#eef1f5" stroke-width="3" stroke-linecap="round"/>';
  } else {
    out += '<ellipse cx="180" cy="82" rx="68" ry="9" fill="#101215" fill-opacity="0.6" stroke="#cfdde8" stroke-width="3"/>'
      + '<g transform="translate(294 46) rotate(24)"><rect x="-52" y="-15" width="104" height="30" rx="6" fill="#b9bfc8" stroke="#6f7784" stroke-width="2"/>'
      + '<path d="M-40 -8V9M-26 -8V9M-12 -8V9M2 -8V9M16 -8V9M30 -8V9M42 -8V9" stroke="#7c8490" stroke-width="3"/></g>'
      // Air only rises where there is something to air.
      + (v.fill > 0 ? `<path d="M150 66q-12 -12 0 -24t0 -24M180 66q-12 -12 0 -24t0 -24M210 66q-12 -12 0 -24t0 -24" stroke="${COLOR.good}" stroke-width="3" stroke-linecap="round" fill="none"/>` : '');
  }
  const state = v.mold > 0 ? 'Mold: gray fuzz on the buds'
    : v.fog >= 0.5 ? 'Fogged glass: too damp'
    : v.fog > 0.05 ? 'A few drops: still damp'
      : v.fill <= 0 ? 'Empty' : v.lid ? 'Lid on, glass clear' : 'Lid off, airing';
  out += words(180, 430, state, 16, v.mold > 0 ? COLOR.bad : COLOR.text);
  return out;
}

// The jar for the room: 56 wide and about 82 tall.
export function shelfJar(input = {}) {
  const v = values(input);
  const random = stream(v.seed + 1);
  const glass = 'M-17 -70V-66C-17 -62 -28 -62 -28 -54V-6Q-28 0 -22 0H22Q28 0 28 -6V-54C28 -62 17 -62 17 -66V-70';
  let out = `<path d="${glass}Z" fill="#c3d6e4" fill-opacity="0.2"/>`;
  out += heap(-26, 26, -60, -2, v, 10, true).svg;
  out += mist(-26, 26, -60, -2, v.fog, random, 0.45);
  out += `<path d="${glass}" fill="none" stroke="#dce8f0" stroke-width="1.6"/>`
    + '<path d="M-23 -52V-8" stroke="#ffffff" stroke-opacity="0.45" stroke-width="2.4" stroke-linecap="round"/>';
  if (v.label) {
    out += `<rect x="-26" y="-26" width="52" height="19" rx="2" fill="${COLOR.paper}" stroke="#a89c80" stroke-width="0.8"/>`
      + written(0, -12, v.label.slice(0, 6), 13);
  }
  if (v.lid) {
    out += '<rect x="-20" y="-81" width="40" height="12" rx="2.5" fill="#c3c9d1" stroke="#565d68"/>'
      + '<path d="M-13 -78v7M-6 -78v7M1 -78v7M8 -78v7M15 -78v7" stroke="#6f7784" stroke-width="1.6"/>';
  } else {
    out += '<ellipse cy="-70" rx="17" ry="3" fill="#20242a" stroke="#dce8f0" stroke-width="1.6"/>'
      // The lid stands against the foot of the jar.
      + '<g transform="translate(30 -17) rotate(80)"><rect x="-17" y="-4" width="34" height="9" rx="2.5" fill="#c3c9d1" stroke="#565d68"/><path d="M-10 -2v5M-3 -2v5M4 -2v5M11 -2v5" stroke="#6f7784" stroke-width="1.4"/></g>';
  }
  return out;
}

export function shelfLayout(input = {}) {
  const jars = Array.isArray(input.jars) ? input.jars.slice(0, 8) : [];
  const width = clamp(input.width, 80, 800, Math.max(1, jars.length) * 70 + 12);
  const gap = (width - 12) / Math.max(1, jars.length);
  return jars.map((jar, index) => {
    const x = -width / 2 + 6 + gap * (index + 0.5);
    const w = Math.min(gap, 70);
    return { index, x, y: -10, full: Boolean(jar), box: [x - w / 2, -94, w, 94] };
  });
}

export function jarShelf(input = {}) {
  const jars = Array.isArray(input.jars) ? input.jars.slice(0, 8) : [];
  const width = clamp(input.width, 80, 800, Math.max(1, jars.length) * 70 + 12);
  const half = width / 2;
  let out = `<path d="M${-half + 18} -2v2l14 -2M${half - 18} -2v2l-14 -2" stroke="#2b2f35" stroke-width="3" fill="none"/>`
    + `<rect x="${f1(-half)}" y="-10" width="${f1(width)}" height="8" rx="2" fill="#8a6c4c" stroke="#4a3826"/>`;
  for (const spot of shelfLayout(input)) {
    const jar = jars[spot.index];
    if (jar && typeof jar === 'object') out += `<g transform="translate(${f1(spot.x)} -10)">${shelfJar({ seed: spot.index + 2, ...jar })}</g>`;
  }
  return out;
}

// A finger reaching in from the side of the picture, its tip at (x, y), `long`
// back to the edge. way is 1 from the left, -1 from the right.
function finger(x, y, way, long) {
  return `<g transform="translate(${f1(x)} ${f1(y)}) scale(${way} 1)">`
    + `<path d="M${f1(-long)} -34L-30 -28C10 -28 10 29 -30 29L${f1(-long)} 38Z" fill="#b08a70" stroke="#6e503e" stroke-width="2.5" stroke-linejoin="round"/>`
    + '<path d="M-34 -22C-16 -24 -6 -16 -5 -4C-14 -7 -26 -9 -40 -10Q-46 -18 -34 -22Z" fill="#d6b6a4" stroke="#8a6753" stroke-width="1.5"/>'
    + '<path d="M-56 -26q-7 26 0 52M-64 -24q-5 20 0 42" stroke="#8a6753" stroke-width="1.6" fill="none"/></g>';
}

export function squeezeCloseUp(input = {}) {
  const feel = FEELS.includes(input.feel) ? input.feel : 'damp';
  const press = share(input.press, 1);
  const random = stream(21);
  const CX = 180;
  const CY = 174;
  const R = 68;
  // How far each finger tip stands from the middle.
  const near = lerp(R * 1.42, feel === 'crisp' ? 30 : feel === 'moldy' ? 40 : 44, press);
  let out = '';
  const flat = press > 0.05;
  if (feel === 'crisp' && flat) {
    // Broken apart: two halves, loose bits and dust.
    const gap = 36 * press;
    out += `<g transform="translate(${CX - 6} ${f1(CY - gap)}) rotate(-18)">${nug(0, 0, R * 0.62, random, { dull: 0.75 })}</g>`
      + `<g transform="translate(${CX + 10} ${f1(CY + gap)}) rotate(24)">${nug(0, 0, R * 0.54, random, { dull: 0.75 })}</g>`
      + `<path d="M${CX - 34} ${CY + 4}l18 -8l10 10l16 -12l12 9l18 -7" stroke="${COLOR.focus}" stroke-width="3" fill="none" stroke-linejoin="round" stroke-linecap="round"/>`;
    let bits = '';
    const dust = [];
    for (let i = 0; i < Math.round(26 * press); i += 1) {
      const x = CX + (random() - 0.5) * 150;
      const y = CY + 34 + random() * 90 * press;
      const s = 5 + random() * 9;
      bits += `M${f1(x)} ${f1(y)}l${f1(s)} ${f1(-s * 0.4)}l${f1(-s * 0.3)} ${f1(s)}Z`;
      dust.push([x + (random() - 0.5) * 30, y + random() * 14]);
    }
    out += `<path d="${bits}" fill="#9a8a48" stroke="#4a3c1c"/>`
      + `<path d="${dots(dust)}" stroke="#c9ba7a" stroke-width="3" stroke-linecap="round" fill="none"/>`;
  } else {
    const sx = feel === 'moldy' ? lerp(1, 0.6, press) : lerp(1, 0.66, press);
    const sy = feel === 'moldy' ? lerp(1, 1.06, press) : lerp(1, 1.18, press);
    out += `<g transform="translate(${CX} ${CY}) scale(${f1(sx * 100) / 100} ${f1(sy * 100) / 100})">${nug(0, 0, R, random, { dull: feel === 'moldy' ? 0.55 : 0 })}`
      + (feel === 'moldy' ? fuzz(-8, -14, 40, random) + fuzz(22, 32, 24, random) : '') + '</g>';
    if (feel === 'damp' && flat) {
      // The shape it goes back to, and arrows pushing out to it.
      out += `<circle cx="${CX}" cy="${CY}" r="${R + 14}" fill="none" stroke="${COLOR.good}" stroke-width="2.5" stroke-dasharray="7 7"/>`
        + `<path d="M${CX - 24} ${CY - 92}l-22 -22m0 13v-13h13M${CX + 24} ${CY - 92}l22 -22m0 13v-13h-13M${CX - 24} ${CY + 92}l-22 22m0 -13v13h13M${CX + 24} ${CY + 92}l22 22m0 -13v13h-13" stroke="${COLOR.good}" stroke-width="3.5" stroke-linecap="round" stroke-linejoin="round" fill="none"/>`;
    }
    if (feel === 'moldy' && flat) {
      const puffs = [];
      for (let i = 0; i < Math.round(70 * press); i += 1) {
        const up = random() < 0.65 ? 90 : 270;
        puffs.push(along(CX, CY, up + (random() - 0.5) * 70, 80 + random() * 40));
      }
      out += `<path d="${dots(puffs)}" stroke="#c9cdc6" stroke-width="5" stroke-linecap="round" fill="none" opacity="0.8"/>`;
    }
  }
  out += finger(CX - near, CY, 1, CX - near) + finger(CX + near, CY, -1, CX - near);
  const [title, sub] = !flat ? ['Squeeze a bud', 'Feel how it gives'] : {
    damp: ['Soft: springs back', 'Damp inside'],
    crisp: ['Crisp: crumbles', 'Too dry'],
    moldy: ['Mushy, gray dust', 'Moldy'],
  }[feel];
  out += words(CX, 30, title, 22, feel === 'moldy' && flat ? COLOR.bad : COLOR.text, 'font-weight="700"')
    + words(CX, 326, sub, 16, COLOR.dim);
  return out;
}

const jar = (title, input) => ({ group: 'Cure jar close look', title, view: JAR_VIEW, svg: () => jarCloseUp({ label: 'Porch', ...input }) });
const small = (title, input) => ({ group: 'Jar on the shelf', title, world: true, view: [90, 100], svg: () => `<g transform="translate(40 92)">${shelfJar({ label: 'Porch', ...input })}</g>` });
const shelf = (title, jars) => ({ group: 'Shelf of jars', title, world: true, view: [380, 110], svg: () => `<g transform="translate(190 104)">${jarShelf({ jars })}</g>` });
const squeeze = (title, input) => ({ group: 'Squeeze test', title, view: SQUEEZE_VIEW, svg: () => squeezeCloseUp(input) });

export const gallery = [
  jar('Empty, lid off', { fill: 0, lid: false, label: '' }),
  jar('Full, lid on', { fill: 0.92 }),
  jar('Half full, lid off', { fill: 0.5, lid: false }),
  jar('A little fog', { fill: 0.75, fog: 0.35 }),
  jar('Heavy fog', { fill: 0.75, fog: 1 }),
  jar('Mold', { fill: 0.8, mold: 0.8, fog: 0.3 }),
  small('Empty', { fill: 0, lid: false, label: '' }),
  small('Full', { fill: 0.9 }),
  small('Lid off', { fill: 0.6, lid: false }),
  small('Fogged', { fill: 0.75, fog: 1 }),
  small('Moldy', { fill: 0.75, mold: 0.9 }),
  shelf('Five jars', [{ fill: 1, label: 'Porch' }, { fill: 0.6, label: 'Attic', lid: false }, { fill: 0.8, fog: 0.9, label: 'Rain' }, { fill: 0.7, mold: 0.9, label: 'Sump' }, { fill: 0.25, label: 'Ash' }]),
  shelf('Gaps', [{ fill: 0.5, label: 'Porch' }, null, null, { fill: 0, lid: false }, null]),
  squeeze('Not touched yet', { press: 0 }),
  squeeze('Damp', { feel: 'damp' }),
  squeeze('Crisp', { feel: 'crisp' }),
  squeeze('Moldy', { feel: 'moldy' }),
];
