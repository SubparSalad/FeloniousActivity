// The cure jars, close up and on the shelf, and the squeeze test.
//
//   jarCloseUp({ fill, lid, fog, mold, label, seed })   JAR_VIEW
//   shelfJar({ fill, lid, fog, mold, label, seed })     stands on (0, 0)
//   jarShelf({ jars, width })     a board of jars, stands on (0, 0); null or a
//                                 hole in the list is a gap. A crowded shelf
//                                 has slimmer jars, each inside its tap box
//   shelfLayout({ jars, width })  where each jar is, for hit-testing
//   squeezeCloseUp({ feel, press })                     SQUEEZE_VIEW
//
//     fill   0 to 1      lid    true is screwed on (the default), false is off
//     fog    0 to 1, water on the glass: it was jarred too wet
//     mold   0 to 1, any at all also puts a ringed "!" on the jar
//     label  the name, written by hand, cut with "…" when it is too long
//     feel   'damp' (springs back), 'crisp' (crumbles) or 'moldy'
//     press  0 is not touched (the default), 1 is squeezed. The fingers reach
//            the bud at 0.25, and only past that does it say what it feels like

import { COLOR, along, clamp, dots, f1, lerp, mix, rad, real, share, stream } from './kit.js';
import { escapeHtml } from '../words.js';

export const JAR_VIEW = [360, 440];
export const SQUEEZE_VIEW = [360, 340];
export const FEELS = ['damp', 'crisp', 'moldy'];

// Handwriting that phones already have: Bradley Hand on an iPhone, casual or
// cursive on Android, Segoe Print on Windows.
const HAND = "font-family: 'Bradley Hand', 'Noteworthy', 'Segoe Print', casual, 'Comic Sans MS', cursive";
const INK = '#1d2c55';

const words = (x, y, text, size = 15, fill = COLOR.text, extra = '') =>
  `<text x="${f1(x)}" y="${f1(y)}" text-anchor="middle" font-size="${f1(size)}" fill="${fill}" ${extra}>${escapeHtml(text)}</text>`;

// Characters as a person counts them, so a flag or a family stays whole.
const SEGMENTS = typeof Intl.Segmenter === 'function' ? new Intl.Segmenter() : null;
const chars = (text) => (SEGMENTS ? Array.from(SEGMENTS.segment(text), (part) => part.segment) : Array.from(text));

// About how wide a name is, in ems: on the generous side, for any of the fonts.
function ems(text) {
  return chars(text).reduce((total, one) => total + (/\p{Extended_Pictographic}|\p{Regional_Indicator}|\u20e3/u.test(one) ? 1.35
    : Array.from(one).reduce((sum, c) => sum + (/[\p{M}\p{Cf}]/u.test(c) ? 0 : /[\u2e3a\u2e3b\ufdfd]/.test(c) ? 9
      : /[MWÆŒ@%\u2014\u2015ЖМШЩЫЮ]/.test(c) ? 1.1 : /[mwжмшщыюф]/.test(c) ? 0.95 : /[iljfrt.,:;'’!| ]/.test(c) ? 0.4
        : /[\p{Lu}0-9&]/u.test(c) ? 0.75 : c.codePointAt(0) >= 0x2e80 ? 1.1 : /[a-z]/.test(c) ? 0.62 : /[…]/.test(c) ? 0.9 : 0.8), 0)), 0);
}

// The name as it fits `room`, and the size to write it at: smaller first, down
// to `least`, then cut with "…". Never more than `most` characters.
function fitted(name, most, room, size, least) {
  const all = chars(name);
  const cut = (n) => `${all.slice(0, n).join('').trimEnd()}…`;
  let n = Math.min(all.length, most);
  let text = all.length > most ? cut(n - 1) : name;
  while (n > 0 && ems(text) * least > room) {
    n -= 1;
    text = cut(n);
  }
  return [text, Math.min(size, room / ems(text))];
}

// Writing by hand: each letter sits and leans a little differently. Emoji and
// joined scripts are left level, or they would come apart.
function written(x, y, text, size) {
  let extra = `font-weight="700" style="${HAND}"`;
  if (/^[\x20-\u02ff\u0370-\u0482\u048a-\u04ff’…]*$/.test(text)) {
    const letters = Array.from(text);
    const lean = [-4, 2, -1, 3, -3, 1];
    const lift = [0, -0.05, 0.03, -0.02, 0.05, -0.03];
    const turns = letters.map((_, i) => lean[i % 6]).join(' ');
    const steps = letters.map((_, i) => f1((lift[i % 6] - (i ? lift[(i - 1) % 6] : 0)) * size)).join(' ');
    extra = `rotate="${turns}" dy="${steps}" ${extra}`;
  }
  return words(x, y, text, size, INK, extra);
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
// towards one end, curled hairs, frost. Gives path data, so that a row of tiny
// ones can share its elements.
function nug(x, y, r, random, lite = false, dull = 0) {
  const tone = mix(mix('#8db45c', '#a9c96f', random()), '#77683a', dull);
  const edge = mix('#3f5c2a', '#3a2c14', dull);
  const axis = 90 + (random() - 0.5) * 150;
  const outer = [];
  const inner = [];
  let hairs = '';
  const bract = (bx, by, a, length, half, lit = true) => {
    let shine = '';
    if (lit) {
      const [sx, sy] = along(...along(bx, by, a, length * 0.35), a + 90, half * 0.4);
      const [tx, ty] = along(...along(bx, by, a, length * 0.7), a + 90, half * 0.25);
      shine = `M${f1(sx)} ${f1(sy)}L${f1(tx)} ${f1(ty)}`;
    }
    return { d: drop(bx, by, a, length, half), shine, frost: [along(bx, by, a + 14, length * 0.6), along(bx, by, a - 12, length * 0.4)] };
  };
  // Pairs of bracts up a short stalk, all reaching towards the tip.
  const pairs = lite ? 2 : 4;
  for (let i = 0; i < pairs; i += 1) {
    const t = i / pairs;
    const [px, py] = along(x, y, axis, r * lerp(-0.72, 0.3, t));
    const fat = 1 - t * 0.35;
    for (const side of [-1, 1]) {
      const a = axis + side * (lite ? 50 : lerp(72, 36, t)) + (random() - 0.5) * 18;
      outer.push(bract(px, py, a, r * (0.84 + random() * 0.16) * fat, r * 0.44 * fat, !lite));
    }
    inner.push(bract(px, py, axis + (random() - 0.5) * 28, r * 0.72 * fat, r * 0.38 * fat));
  }
  inner.push(bract(...along(x, y, axis, r * 0.3), axis, r * 0.75, r * 0.3));
  for (let i = 0; i < (lite ? 2 : 6); i += 1) {
    const a = axis + i * 61 + random() * 30;
    const [px, py] = along(x, y, a, r * (0.35 + random() * 0.35));
    const [qx, qy] = along(px, py, a + 55, r * 0.3);
    const [ex, ey] = along(px, py, a - 5, r * 0.46);
    hairs += `M${f1(px)} ${f1(py)}Q${f1(qx)} ${f1(qy)} ${f1(ex)} ${f1(ey)}`;
  }
  const all = [...outer, ...inner];
  const join = (list, part) => list.map((one) => one[part]).join('');
  return {
    tone, edge, dull, hairs, bracts: [outer, inner], outer: join(outer, 'd'), inner: join(inner, 'd'),
    shine: join(all, 'shine'), frost: all.flatMap((one) => one.frost),
  };
}

// `solid` paints one bract at a time, so none shows through the one over it.
function paint({ tone, edge, dull, bracts, outer, inner, shine, hairs, frost }, lite = false, solid = false) {
  const width = lite ? 0.8 : 1.3;
  const body = (d, fill) => `<path d="${d}" fill="${fill}" stroke="${edge}" stroke-width="${width}" stroke-linejoin="round"/>`;
  const light = (d) => `<path d="${d}" stroke="${mix(COLOR.budLight, tone, dull * 0.7)}" stroke-width="${lite ? 1.1 : 2}" fill="none" stroke-linecap="round"/>`;
  const resin = (spots) => `<path d="${dots(spots)}" stroke="${COLOR.resin}" stroke-width="2.4" stroke-linecap="round" fill="none"/>`;
  const fills = [mix(tone, edge, 0.3), tone];
  let out = solid
    ? bracts.map((list, i) => list.map((one) => body(one.d, fills[i]) + light(one.shine) + resin(one.frost)).join('')).join('')
    : body(outer, fills[0]) + body(inner, fills[1]) + light(shine);
  out += `<path d="${hairs}" stroke="${mix(COLOR.hair, COLOR.hairLate, dull)}" stroke-width="${lite ? 1.1 : 2}" fill="none" stroke-linecap="round"/>`;
  if (!lite && !solid) out += resin(frost);
  return out;
}

// A round ball as path data, so that many can be one element.
const ball = (x, y, r) => `M${f1(x - r)} ${f1(y)}a${f1(r)} ${f1(r)} 0 1 0 ${f1(r * 2)} 0a${f1(r)} ${f1(r)} 0 1 0 ${f1(-r * 2)} 0Z`;

// Mold: brown rot with a lumpy, cobwebbed gray fur on it.
function fuzz(x, y, r, random, lite = false) {
  // Balls scattered from the middle out, so no two patches have the same edge.
  const blob = (count, spread, least, most) => {
    let d = '';
    for (let i = 0; i < count; i += 1) {
      const [px, py] = along(x, y, i * 137.5 + random() * 40, r * spread * Math.sqrt((i + 0.5) / count));
      d += ball(px, py, r * lerp(least, most, random()));
    }
    return d;
  };
  const rot = blob(lite ? 5 : 8, 0.95, 0.3, 0.5);
  const fur = blob(lite ? 8 : 15, 0.7, 0.2, 0.38);
  const tufts = blob(lite ? 3 : 7, 0.6, 0.1, 0.22);
  let strands = '';
  const spores = [];
  for (let i = 0; i < (lite ? 8 : 34); i += 1) {
    const a = i * 137.5 + random() * 40;
    const [px, py] = along(x, y, a, r * (0.35 + random() * 0.55));
    const turn = a + (random() - 0.5) * 190;
    const [qx, qy] = along(px, py, turn + 45, r * 0.3);
    const [ex, ey] = along(px, py, turn, r * (0.3 + random() * 0.35));
    strands += `M${f1(px)} ${f1(py)}Q${f1(qx)} ${f1(qy)} ${f1(ex)} ${f1(ey)}`;
    if (i % 2) spores.push(along(x, y, a + 50, r * random() * 0.65));
  }
  return `<path d="${rot}" fill="#4f3e29" opacity="0.9"/>`
    + `<path d="${fur}" fill="#aeb4ab"/>`
    + `<path d="${tufts}" fill="#dde0d9"/>`
    + `<path d="${strands}" stroke="#f0f2ec" stroke-width="${lite ? 0.6 : 1.3}" stroke-linecap="round" fill="none"/>`
    + `<path d="${dots(spores)}" stroke="#484c45" stroke-width="${lite ? 1.4 : 3}" stroke-linecap="round" fill="none"/>`;
}

function values(given) {
  const input = given || {};
  return {
    fill: share(input.fill, 0),
    lid: input.lid !== false,
    fog: share(input.fog, 0),
    mold: share(input.mold, 0),
    label: String(input.label ?? '').trim(),
    seed: real(input.seed, 9),
  };
}

// Water on the inside of the glass. A little: a few clear drops, the buds still
// easy to see. A lot: a white veil that hides them, with drops all over and the
// trails they ran down. `clear` is the label's box, where nothing would show.
function mist(glass, [x0, x1, y0, y1], amount, random, size, clear, shoulder) {
  if (amount <= 0.05) return '';
  // Thinner on the little jar, so that mold still shows through.
  const veil = (0.04 + 0.7 * amount ** 2.4) * (size < 0.5 ? 0.55 : 1);
  let out = `<path d="${glass}Z" fill="#e4edf2" fill-opacity="${Math.round(veil * 100) / 100}"/>`;
  const place = () => {
    let x = 0;
    let y = 0;
    for (let tries = 0; tries < 6; tries += 1) {
      x = lerp(x0 + 7 * size, x1 - 7 * size, random());
      y = lerp(y0 + 9 * size, y1 - 9 * size, random() ** 1.25);
      if (!clear || x < clear[0] || x > clear[1] || y < clear[2] || y > clear[3]) break;
    }
    return [x, y];
  };
  let drops = '';
  let glints = '';
  const bead = (x, y, r) => {
    drops += `M${f1(x)} ${f1(y - r * 1.5)}Q${f1(x + r * 1.3)} ${f1(y + r * 0.1)} ${f1(x)} ${f1(y + r)}Q${f1(x - r * 1.3)} ${f1(y + r * 0.1)} ${f1(x)} ${f1(y - r * 1.5)}Z`;
    glints += `M${f1(x - r * 0.3)} ${f1(y)}h0.01`;
  };
  const small = size < 0.5;
  const many = Math.round(small ? 3 + amount * 13 : 6 + amount * 46);
  for (let i = 0; i < many; i += 1) {
    const [x, y] = place();
    bead(x, y, Math.max(1.3, (3 + random() * 4) * size));
  }
  // More on the shoulder, where the glass is bare and they show best.
  if (shoulder) {
    const [top, bottom, inside] = shoulder;
    for (let i = 0; i < Math.round(amount * 16); i += 1) {
      const y = lerp(top, bottom, random());
      bead((x0 + x1) / 2 + (random() * 2 - 1) * (inside(y) - 9), y, 2.5 + random() * 3);
    }
  }
  // Only a really wet jar has water running down it.
  const runs = amount > 0.45 ? Math.round((amount - 0.4) * (small ? 6 : 11)) : 0;
  let wet = '';
  let heads = '';
  for (let i = 0; i < runs; i += 1) {
    const x = lerp(x0 + 9 * size, x1 - 9 * size, (i + 0.2 + random() * 0.6) / runs);
    const from = lerp(y0, y1, 0.05 + random() * 0.3);
    const long = (y1 - y0) * (0.3 + random() * 0.3);
    const course = (dx) => `M${f1(x + dx)} ${f1(from)}c${f1(-6 * size)} ${f1(long * 0.3)} ${f1(6 * size)} ${f1(long * 0.65)} 0 ${f1(long)}`;
    wet += course(0);
    const r = Math.max(2, 7.5 * size + (small ? 0 : 1));
    const y = from + long + r * 0.4;
    heads += `M${f1(x)} ${f1(y - r * 1.7)}Q${f1(x + r * 1.3)} ${f1(y)} ${f1(x + r * 0.8)} ${f1(y + r * 0.7)}Q${f1(x)} ${f1(y + r * 1.4)} ${f1(x - r * 0.8)} ${f1(y + r * 0.7)}Q${f1(x - r * 1.3)} ${f1(y)} ${f1(x)} ${f1(y - r * 1.7)}Z`;
    glints += `M${f1(x - r * 0.35)} ${f1(y + r * 0.2)}h0.01`;
  }
  if (runs) {
    out += `<path d="${wet}" stroke="#ffffff" stroke-opacity="0.75" stroke-width="${f1(Math.max(0.8, 3.5 * size))}" stroke-linecap="round" fill="none"/>`;
  }
  out += `<path d="${drops}" fill="#cfe6f4" fill-opacity="0.8" stroke="#4d6576" stroke-width="${small ? 0.7 : 1.4}"/>`;
  if (runs) out += `<path d="${heads}" fill="#e6f4fc" stroke="#4d6576" stroke-width="${small ? 0.6 : 1.4}"/>`;
  out += `<path d="${glints}" stroke="#ffffff" stroke-width="${f1(Math.max(1, 2.8 * size))}" stroke-linecap="round" fill="none"/>`;
  return out;
}

// Cured buds are duller and more olive than fresh ones, and about a tenth
// smaller.
const CURED = 0.45;

// The buds in a jar. Its floor is at `floor`, a full jar's buds reach up to
// `full`, and inside(y) is how far the glass goes each side of cx at a height.
// The heap's top stands at `fill` of the way, so two levels never look alike.
function heap(cx, floor, full, inside, v, big, lite) {
  if (v.fill <= 0) return '';
  const random = stream(v.seed);
  const height = (floor - full) * v.fill;
  // A low heap is made of small buds, so that it stays low.
  const r = clamp(height / 2, big * 0.45, big);
  const wide = inside(floor - big) * 2;
  const cols = Math.max(2, Math.round(wide / (r * 1.6)));
  const rows = height > r * 2 ? Math.max(2, Math.ceil((height - r * 2) / (r * 1.35) - 0.2) + 1) : 1;
  const step = rows > 1 ? (height - r * 2) / (rows - 1) : 0;
  const gap = (wide - r * 2) / (cols - 1);
  // Under a tenth full, the buds don't even cover the floor.
  const few = Math.max(1, Math.ceil(cols * Math.min(1, v.fill / 0.1)));
  const spots = [];
  let buds = '';
  for (let row = 0; row < rows; row += 1) {
    const n = row ? cols - (row % 2) : few;
    const shift = row ? (row % 2) / 2 : (cols - few) / 2;
    const layer = [];
    for (let c = 0; c < n; c += 1) {
      const y = floor - r * 0.95 - step * row + (random() - 0.5) * r * 0.2;
      const reach = Math.max(0, inside(y - r * 0.5) - r);
      const x = cx + clamp(r - wide / 2 + gap * (c + shift) + (random() - 0.5) * r * 0.3, -reach, reach);
      layer.push(nug(x, y, r * (0.86 + random() * 0.14), random, lite, CURED + v.mold * 0.25));
      spots.push([x, y]);
    }
    if (!lite) buds += layer.map((bud) => paint(bud)).join('');
    else {
      const joined = { ...layer[0] };
      for (const part of ['outer', 'inner', 'shine', 'hairs']) joined[part] = layer.map((bud) => bud[part]).join('');
      buds += paint(joined, true);
    }
  }
  // Shade behind the buds, so the heap reads as one mass up to its level.
  const shade = spots.map(([x, y]) => ball(x, y, r * 0.74)).join('');
  let out = `<path d="${shade}" fill="${mix('#2f4720', '#3a2c14', v.mold * 0.5)}"/>${buds}`;
  if (v.mold > 0) {
    // It starts in one place, low in the middle, and spreads from there.
    const near = spots.map(([x, y]) => ({ x, y, far: Math.hypot(x - cx, y - floor + height * 0.45) * (0.6 + random()) }))
      .sort((a, b) => a.far - b.far)
      .slice(0, Math.max(1, Math.round(v.mold * spots.length * 0.45)))
      // A shelf of eight little jars has to stay light on a phone.
      .slice(0, lite ? 6 : spots.length);
    const size = big * (lite ? lerp(0.8, 1.1, v.mold) : lerp(0.65, 0.95, v.mold));
    // It grows inside the glass, so the patches keep off the walls.
    const within = (x, y, room) => cx + clamp(x - cx, -Math.max(0, inside(y) - room), Math.max(0, inside(y) - room));
    const above = (y) => Math.min(y, floor - size * 1.05);
    for (const { x, y } of near) out += fuzz(within(x, y, size), above(y), size, random, lite);
    // The first clue is one small dried leaf, then the gray fuzz.
    const y = above(near[0].y);
    const s = size * 1.25;
    const x = within(near[0].x, y, s * 1.2);
    out += `<path d="M${f1(x)} ${f1(y - size * 0.3)}q${f1(-s * 0.2)} ${f1(-s * 0.9)} ${f1(-s * 1.1)} ${f1(-s * 0.9)}q${f1(s * 0.05)} ${f1(s * 0.4)} ${f1(s * 0.35)} ${f1(s * 0.45)}l${f1(-s * 0.15)} ${f1(s * 0.2)}q${f1(s * 0.3)} ${f1(s * 0.35)} ${f1(s * 0.9)} ${f1(s * 0.25)}Z" fill="#8a6630" stroke="${COLOR.crisp}" stroke-width="${lite ? 0.8 : 1.6}" stroke-linejoin="round"/>`;
  }
  return out;
}

// A ringed "!": even one speck of mold is worth seeing, fog or no fog.
const alarm = (x, y, r) => `<circle cx="${f1(x)}" cy="${f1(y)}" r="${f1(r)}" fill="${COLOR.panel}" stroke="${COLOR.focus}" stroke-width="${f1(r * 0.26)}"/>`
  + `<path d="M${f1(x)} ${f1(y - r * 0.5)}v${f1(r * 0.55)}M${f1(x)} ${f1(y + r * 0.48)}h0.01" stroke="${COLOR.focus}" stroke-width="${f1(r * 0.3)}" stroke-linecap="round" fill="none"/>`;

const CLOSE_GLASS = 'M112 82V100C112 116 66 120 66 152V382Q66 404 90 404H270Q294 404 294 382V152C294 120 248 116 248 100V82';
// How far the inside goes each side of the middle: less up in the shoulders.
const closeInside = (y) => 106 - 0.0163 * Math.max(0, 152 - Math.max(100, y)) ** 2;

export function jarCloseUp(input = {}) {
  const v = values(input);
  const random = stream(v.seed + 1);
  const [label, size] = v.label ? fitted(v.label, 12, 132, 31, 15) : [''];
  let out = `<path d="${CLOSE_GLASS}Z" fill="#9fb8c8" fill-opacity="0.12"/>`
    + '<ellipse cx="180" cy="406" rx="120" ry="7" fill="#000000" opacity="0.35"/>';
  out += heap(180, 398, 140, closeInside, v, 29, false);
  out += mist(CLOSE_GLASS, [72, 288, 112, 394], v.fog, random, 1, label ? [100, 260, 146, 200] : null, [114, 144, closeInside]);
  out += `<path d="${CLOSE_GLASS}" fill="none" stroke="#cfdde8" stroke-width="3" stroke-linejoin="round"/>`
    + '<path d="M82 160V370M94 140q-10 4 -12 12M90 394Q180 401 270 394" stroke="#ffffff" stroke-width="5" stroke-linecap="round" opacity="0.35" fill="none"/>'
    + '<path d="M110 90H250M110 99H250" stroke="#cfdde8" stroke-width="3" stroke-linecap="round" fill="none"/>'
    // Marks in the glass at a quarter, a half and three quarters.
    + '<path d="M278 333.5h14M270 269h22M278 204.5h14" stroke="#e8f1f6" stroke-width="3" stroke-linecap="round" opacity="0.8" fill="none"/>';
  // The label sits up on the shoulder, so it never hides a low jar's buds.
  if (label) {
    const long = clamp(ems(label) * size * 0.9, 44, 132);
    out += '<g transform="rotate(-2.5 180 173)">'
      + `<path d="M106 150q37 -3 74 0t74 -1l1 24l-2 23q-36 3 -73 0t-73 2l-2 -25Z" fill="${COLOR.paper}" stroke="#a89c80" stroke-width="1.5" stroke-linejoin="round"/>`
      + '<path d="M96 148l24 -6l4 13l-24 6ZM240 192l23 -6l5 13l-23 6Z" fill="#d9c58e" opacity="0.85"/>'
      + written(180, 182, label, size)
      + `<path d="M${f1(180 - long / 2)} 190q${f1(long * 0.3)} -4 ${f1(long * 0.56)} -1t${f1(long * 0.44)} -3" stroke="${INK}" stroke-width="1.8" stroke-linecap="round" fill="none"/>`
      + '</g>';
  }
  if (v.lid) {
    out += '<path d="M104 60V86q0 6 6 6H250q6 0 6 -6V60" fill="#b9bfc8" stroke="#6f7784" stroke-width="2"/>'
      + '<ellipse cx="180" cy="60" rx="76" ry="9" fill="#d5dae1" stroke="#6f7784" stroke-width="2"/>'
      + '<ellipse cx="180" cy="60" rx="60" ry="5.5" fill="none" stroke="#a3abb7" stroke-width="1.5"/>'
      + '<path d="M114 70V88M128 72V89M142 73V89M156 74V89M170 74V89M184 74V89M198 74V89M212 73V89M226 72V89M240 71V88" stroke="#7c8490" stroke-width="3" stroke-linecap="round"/>';
  } else {
    // An open mouth with a thick lip, and the lid held up beside it.
    out += '<ellipse cx="180" cy="82" rx="68" ry="11" fill="#07090b" stroke="#cfdde8" stroke-width="3"/>'
      + '<path d="M112 82a68 11 0 0 0 136 0" fill="none" stroke="#eef5fa" stroke-width="5" stroke-linecap="round"/>'
      + '<g transform="translate(294 38) rotate(22)"><path d="M-54 0V17a54 17 0 0 0 108 0V0" fill="#b9bfc8" stroke="#6f7784" stroke-width="2"/>'
      + '<ellipse rx="54" ry="17" fill="#d5dae1" stroke="#6f7784" stroke-width="2"/>'
      + '<ellipse rx="42" ry="12" fill="#8b929d" stroke="#6f7784" stroke-width="1.5"/>'
      + '<path d="M-44 13v11M-30 17v12M-15 19v12M0 20v12M15 19v12M30 17v12M44 13v11" stroke="#6f7784" stroke-width="3" stroke-linecap="round"/></g>'
      // Air only rises where there is something to air.
      + (v.fill > 0 ? `<path d="M150 66q-12 -12 0 -24t0 -24M180 66q-12 -12 0 -24t0 -24M210 66q-12 -12 0 -24t0 -24" stroke="${COLOR.good}" stroke-width="3.5" stroke-linecap="round" fill="none"/>` : '');
  }
  if (v.mold > 0 && v.fill > 0) out += v.lid ? alarm(180, 75, 14) : alarm(84, 82, 14);
  const state = v.fill <= 0 ? 'Empty'
    : v.mold > 0 ? 'Mold: gray fuzz on the buds'
      : v.fog >= 0.5 ? 'Fogged glass: too damp'
        : v.fog > 0.05 ? 'A few drops: still damp'
          : v.lid ? 'Lid on, glass clear' : 'Lid off, airing';
  out += words(180, 430, state, 16, v.mold > 0 && v.fill > 0 ? COLOR.bad : COLOR.text);
  return out;
}

// The jar for the room, `half` its width: 28 unless the shelf is crowded.
function smallJar(v, half) {
  const random = stream(v.seed + 1);
  const neck = (17 * half) / 28;
  const glass = `M${f1(-neck)} -70V-66C${f1(-neck)} -62 ${f1(-half)} -62 ${f1(-half)} -54V-6Q${f1(-half)} 0 ${f1(6 - half)} 0`
    + `H${f1(half - 6)}Q${f1(half)} 0 ${f1(half)} -6V-54C${f1(half)} -62 ${f1(neck)} -62 ${f1(neck)} -66V-70`;
  const wide = Math.min(44, half * 2 - 4);
  const [label, size] = v.label ? fitted(v.label, 6, wide - 3, 12, 8.5) : [''];
  let out = `<path d="${glass}Z" fill="#c3d6e4" fill-opacity="0.2"/>`;
  out += heap(0, -1.5, -58, (y) => half - (y >= -55 ? 2 : 5), v, 7.2, true);
  out += mist(glass, [3 - half, half - 3, -66, -3], v.fog, random, 0.45, label ? [-wide / 2, wide / 2, -63, -45] : null);
  out += `<path d="${glass}" fill="none" stroke="#dce8f0" stroke-width="1.6"/>`
    + `<path d="M${f1(5 - half)} -42V-8" stroke="#ffffff" stroke-opacity="0.45" stroke-width="2.4" stroke-linecap="round"/>`;
  // Up on the shoulder, clear of all but a nearly full jar's buds.
  if (label) {
    out += `<rect x="${f1(-wide / 2)}" y="-61.5" width="${f1(wide)}" height="15.5" rx="1.5" fill="${COLOR.paper}" stroke="#a89c80" stroke-width="0.8"/>`
      + written(0, -49.5, label, size);
  }
  if (v.lid) {
    const x = (20 * half) / 28;
    out += `<rect x="${f1(-x)}" y="-81" width="${f1(x * 2)}" height="12" rx="2.5" fill="#c3c9d1" stroke="#565d68"/>`
      + `<path d="M${[-0.65, -0.33, 0, 0.33, 0.65].map((t) => `${f1(x * t)} -78v7`).join('M')}" stroke="#6f7784" stroke-width="1.6"/>`;
  } else {
    // A dark open mouth, air rising from it, and the lid tipped off on the rim.
    const long = (17 * half) / 28;
    out += `<ellipse cy="-70" rx="${f1(neck)}" ry="3.6" fill="#07090b" stroke="#eef5fa" stroke-width="1.8"/>`
      + (v.fill > 0 ? `<path d="M${f1(-neck * 0.95)} -74q-4 -2.5 0 -5t0 -5M${f1(-neck * 0.5)} -74q-4 -2.5 0 -5t0 -5" stroke="${COLOR.good}" stroke-width="1.8" stroke-linecap="round" fill="none"/>` : '')
      + `<g transform="translate(${f1(half - 3 - long * 0.9)} -71.5) rotate(30)"><rect x="${f1(-long)}" y="-4.5" width="${f1(long * 2)}" height="9" rx="2.5" fill="#c3c9d1" stroke="#2f343c"/>`
      + `<path d="M${[-0.6, -0.2, 0.2, 0.6].map((t) => `${f1(long * t)} -2v5`).join('M')}" stroke="#6f7784" stroke-width="1.4"/></g>`;
  }
  if (v.mold > 0 && v.fill > 0) out += alarm(0, -76, 8);
  return out;
}

// The jar for the room: 56 wide and about 82 tall.
export function shelfJar(input = {}) {
  return smallJar(values(input), 28);
}

// Up to eight, with any hole in the list made an ordinary gap.
const listed = (input) => Array.from(Array.isArray(input?.jars) ? input.jars.slice(0, 8) : []);

export function shelfLayout(input = {}) {
  const jars = listed(input);
  const width = clamp(input?.width, 80, 800, Math.max(1, jars.length) * 70 + 12);
  const gap = (width - 12) / Math.max(1, jars.length);
  return jars.map((jar, index) => {
    const x = -width / 2 + 6 + gap * (index + 0.5);
    const w = Math.min(gap, 70);
    return { index, x, y: -10, full: Boolean(jar), box: [x - w / 2, -94, w, 94] };
  });
}

export function jarShelf(input = {}) {
  const jars = listed(input);
  const width = clamp(input?.width, 80, 800, Math.max(1, jars.length) * 70 + 12);
  const half = width / 2;
  let out = `<path d="M${-half + 18} -2v2l14 -2M${half - 18} -2v2l-14 -2" stroke="#2b2f35" stroke-width="3" fill="none"/>`
    + `<rect x="${f1(-half)}" y="-10" width="${f1(width)}" height="8" rx="2" fill="#8a6c4c" stroke="#4a3826"/>`;
  for (const spot of shelfLayout(input)) {
    const jar = jars[spot.index];
    if (!jar || typeof jar !== 'object') continue;
    // Slimmer where the shelf is crowded, and smaller if even that is too wide,
    // so a jar never reaches into the next one's tap box.
    const room = spot.box[2] / 2 - 1.4;
    const slim = clamp(room, 17, 28);
    const scale = Math.round(Math.min(1, room / slim) * 1000) / 1000;
    out += `<g transform="translate(${f1(spot.x)} -10) scale(${scale})">${smallJar(values({ seed: spot.index + 2, ...jar }), slim)}</g>`;
  }
  return out;
}

// A thumb (from the left) or a first finger with the others curled under it
// (from the right), its tip at (x, y), coming in a little from below.
function finger(x, y, thumb) {
  const way = thumb ? 1 : -1;
  const c = Math.cos(rad(14));
  const s = Math.sin(rad(14));
  // Long enough to run out of the picture.
  const reach = (thumb ? x : SQUEEZE_VIEW[0] - x) / c + 18;
  // u is back from the tip, v across the finger, below being positive.
  const draw = (steps) => steps.map(([command, ...points]) => command + points.map(([u, v]) => {
    const back = Math.min(u, reach);
    return `${f1(clamp(x + way * (v * s - back * c), 0, SQUEEZE_VIEW[0]))} ${f1(y + back * s + v * c)}`;
  }).join(' ')).join('');
  const skin = (d, fill = '#c29476') => `<path d="${d}Z" fill="${fill}" stroke="#6b4a37" stroke-width="2.5" stroke-linejoin="round"/>`;
  let out = '';
  if (!thumb) {
    for (const [u, top, bottom] of [[92, 52, 76], [68, 26, 56]]) {
      const round = u - (bottom - top) * 0.66;
      if (reach > u + 8) out += skin(draw([['M', [reach, top]], ['L', [u, top]], ['C', [round, top], [round, bottom], [u, bottom]], ['L', [reach, bottom]]]), '#ab7f63');
    }
  }
  out += skin(draw(thumb
    ? [['M', [reach, -46]], ['L', [96, -37]], ['Q', [76, -30], [63, -33]], ['Q', [48, -38], [32, -31]],
      ['C', [10, -31], [-3, -18], [-3, 0]], ['C', [-3, 18], [10, 31], [32, 31]],
      ['L', [54, 29]], ['Q', [63, 25], [73, 31]], ['Q', [(73 + reach) / 2, 35], [reach, 47]]]
    : [['M', [reach, -37]], ['L', [118, -32]], ['Q', [103, -35], [90, -26]], ['L', [62, -24]], ['Q', [51, -30], [39, -24]], ['L', [22, -23]],
      ['C', [6, -23], [-3, -12], [-3, 1]], ['C', [-3, 14], [7, 24], [22, 24]],
      ['L', [42, 24]], ['Q', [50, 20], [56, 26]], ['Q', [76, 31], [96, 27]], ['Q', [105, 23], [113, 29]], ['L', [reach, 40]]]));
  // Light along the back, the creases over the joints, and the nail.
  out += `<path d="${draw([['M', [50, thumb ? -23 : -16]], ['L', [reach, thumb ? -31 : -24]]])}" stroke="#d5ab90" stroke-width="5" stroke-linecap="round" fill="none"/>`;
  const folds = thumb ? [[58, -20, 18], [66, -13, 10]] : [[49, -17, 14], [56, -10, 8], [101, -19, 18], [108, -12, 10]];
  out += `<path d="${folds.filter(([u]) => u < reach - 8).map(([u, top, bottom]) => draw([['M', [u, top]], ['Q', [u + 7, (top + bottom) / 2], [u, bottom]]])).join('')}" stroke="#855f49" stroke-width="2" stroke-linecap="round" fill="none"/>`;
  const [u, v, long, high] = thumb ? [22, -13, 18, 12] : [17, -10, 14, 9];
  const k = 0.55;
  out += `<path d="${draw([['M', [u + long, v]], ['C', [u + long, v + high * k], [u + long * k, v + high], [u, v + high]],
    ['C', [u - long * k, v + high], [u - long, v + high * k], [u - long, v]], ['C', [u - long, v - high * k], [u - long * k, v - high], [u, v - high]],
    ['C', [u + long * k, v - high], [u + long, v - high * k], [u + long, v]]])}Z" fill="#e6c6ba" stroke="#855f49" stroke-width="1.8"/>`
    + `<path d="${draw([['M', [u - long * 0.5, v - high * 0.72]], ['Q', [u - long * 1.02, v], [u - long * 0.5, v + high * 0.72]]])}" stroke="#fbf3ee" stroke-width="2.5" stroke-linecap="round" fill="none"/>`;
  return out;
}

export function squeezeCloseUp(given = {}) {
  const input = given || {};
  const feel = FEELS.includes(input.feel) ? input.feel : 'damp';
  const press = share(input.press, 0);
  const random = stream(21);
  const CX = 180;
  const CY = 174;
  const R = 68;
  // The first quarter of a press brings the fingers to the bud, the rest squeezes.
  const arrive = Math.min(1, press / 0.25);
  const grip = Math.max(0, (press - 0.25) / 0.75);
  // How far each finger tip stands from the middle.
  const near = grip ? lerp(R, feel === 'crisp' ? 32 : feel === 'moldy' ? 40 : 44, grip) : lerp(R * 1.42, R, arrive);
  let out = '';
  const flat = grip > 0;
  const hands = finger(CX - near, CY, true) + finger(CX + near, CY, false);
  if (feel === 'crisp' && flat) {
    // Broken apart: ragged pieces, loose bits and dust.
    const gap = 40 * grip;
    const piece = (x, y, turn, r) => `<g transform="translate(${f1(x)} ${f1(y)}) rotate(${turn})">${paint(nug(0, 0, r, random, r < 20, 0.75), r < 20, r >= 20)}</g>`;
    out += piece(CX - 8, CY - gap, -24, R * 0.62) + piece(CX + 12, CY + gap, 28, R * 0.52)
      + piece(CX - 44 * grip, CY + 92 * grip, 70, R * 0.24) + piece(CX + 26 * grip, CY - 98 * grip, -50, R * 0.2)
      + `<path d="M${CX - 36} ${CY + 6}l18 -10l9 11l15 -14l13 10l19 -9" stroke="${COLOR.focus}" stroke-width="3.5" fill="none" stroke-linejoin="round" stroke-linecap="round"/>`;
    let bits = '';
    const dust = [];
    for (let i = 0; i < Math.ceil(28 * grip); i += 1) {
      const x = CX + (random() - 0.5) * 160;
      const y = CY + 46 + random() * 78 * grip;
      const s = 6 + random() * 9;
      bits += `M${f1(x)} ${f1(y)}l${f1(s)} ${f1(-s * 0.4)}l${f1(-s * 0.3)} ${f1(s)}Z`;
      dust.push([x + (random() - 0.5) * 30, y + random() * 14]);
    }
    out += `<path d="${bits}" fill="#a8934c" stroke="#4a3c1c"/>`
      + `<path d="${dots(dust)}" stroke="#d3c386" stroke-width="3" stroke-linecap="round" fill="none"/>`
      + hands
      // The snap, over the fingers.
      + `<path d="M${CX + 56} ${CY - 46}l15 -15M${CX + 66} ${CY - 36}l21 -5M${CX + 46} ${CY - 54}l3 -20M${CX - 56} ${CY - 46}l-15 -15M${CX - 66} ${CY - 36}l-21 -5M${CX - 46} ${CY - 54}l-3 -20" stroke="${COLOR.focus}" stroke-width="3.5" stroke-linecap="round" fill="none"/>`
      + words(CX + 104, CY - 66, 'crk!', 22, COLOR.focus, 'font-weight="700" font-style="italic"');
  } else {
    const sx = feel === 'moldy' ? lerp(1, 0.6, grip) : lerp(1, 0.66, grip);
    const sy = feel === 'moldy' ? lerp(1, 1.06, grip) : lerp(1, 1.18, grip);
    // Rot hides inside: untouched there is only a small patch to see.
    const rot = 0.4 + 0.6 * grip;
    // A damp bud has stayed a little fresher, a moldy one has turned brown.
    const dull = { damp: 0.15, crisp: 0.4, moldy: 0.55 }[feel];
    out += `<g transform="translate(${CX} ${CY}) scale(${f1(sx * 100) / 100} ${f1(sy * 100) / 100})">${paint(nug(0, 0, R, random, false, dull), false, true)}`
      + (feel === 'moldy' ? fuzz(-6, -18, 36 * rot, random) + fuzz(14, 32, 26 * rot, random) : '') + '</g>';
    out += hands;
    if (feel === 'damp' && flat) {
      // It pushes back against both fingertips.
      const push = `M${CX - 24} ${CY - 50}h-34m11 -11l-11 11l11 11M${CX + 24} ${CY - 50}h34m-11 -11l11 11l-11 11`;
      out += `<path d="${push}" stroke="${COLOR.panel}" stroke-width="10" stroke-linecap="round" stroke-linejoin="round" fill="none"/>`
        + `<path d="${push}" stroke="${COLOR.good}" stroke-width="5" stroke-linecap="round" stroke-linejoin="round" fill="none"/>`;
    }
    if (feel === 'moldy' && flat) {
      // Soft rotten lumps dropping out, and gray dust puffing up.
      let lumps = '';
      for (const [x, y, r] of [[-12, 92, 11], [14, 108, 8], [-2, 124, 5]]) {
        const s = r * grip;
        lumps += ball(CX + x, CY + y, s) + ball(CX + x + s * 0.8, CY + y + s * 0.3, s * 0.6) + ball(CX + x - s * 0.6, CY + y + s * 0.5, s * 0.55);
      }
      let haze = '';
      let core = '';
      const specks = [];
      for (const [x, y, r] of [[-46, -86, 26], [42, -92, 24], [-54, 92, 22], [54, 96, 26], [2, -106, 16]]) {
        const s = r * grip;
        for (let i = 0; i < 18; i += 1) {
          const [px, py] = along(CX + x, CY + y, i * 137.5 + random() * 40, s * Math.sqrt((i + 0.5) / 18));
          const dot = ball(px, py, s * (0.14 + random() * 0.24));
          if (i < 8) core += dot;
          else haze += dot;
          specks.push(along(CX + x, CY + y, random() * 360, s * (0.7 + random() * 0.9)));
        }
      }
      out += `<path d="${lumps}" fill="#6b5a33"/>`
        + `<path d="${haze}" fill="#c3c8bf" opacity="0.3"/>`
        + `<path d="${core}" fill="#c3c8bf" opacity="0.42"/>`
        + `<path d="${dots(specks)}" stroke="#d8dcd4" stroke-width="2.6" stroke-linecap="round" fill="none"/>`;
    }
  }
  const [title, sub] = !flat ? ['Squeeze a bud', 'Feel how it gives'] : {
    damp: ['Soft: springs back', 'Sticky: damp inside'],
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
  squeeze('Damp', { feel: 'damp', press: 1 }),
  squeeze('Crisp', { feel: 'crisp', press: 1 }),
  squeeze('Moldy', { feel: 'moldy', press: 1 }),
];
