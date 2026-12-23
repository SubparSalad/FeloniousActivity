// Things to handle: plant food, seed packets, the outlet timer, the light switch.
//
//   foodBottle(left = 1, capOn = true)   the small bottle for the room, on (0, 0)
//   foodCloseUp({ left, cap, pour })     FOOD_VIEW
//     left  how full: 'full', 'half', 'empty' or 0 to 1
//     cap   'on' or 'off' (also true or false)
//     pour  a measured capful going into the can: 0 to 1 of it poured, or
//           left out for no pouring
//   seedPacketCloseUp({ kind, name, lines, left })   PACKET_VIEW
//     kind  'auto' (flowers by age) or 'light' (flowers by the light hours)
//     name  the strain; lines  up to 3 short lines; left  seeds, 0 to 99
//   timerDial({ onHours, start, hour, override })    TIMER_VIEW
//     onHours 0 to 24, start  the hour they begin, hour  the time now,
//     override  true: the socket stays on whatever the dial says
//   wallSwitch(on)                        the switch plate for the room, on (0, 0)

import { COLOR, along, clamp, f1, rad, real, serratedLeaf, share } from './kit.js';
import { can } from '../art.js';
import { escapeHtml } from '../words.js';

export const FOOD_VIEW = [360, 340];
export const PACKET_VIEW = [360, 430];
export const TIMER_VIEW = [360, 440];

const LEVELS = { full: 1, half: 0.5, empty: 0 };
const level = (v) => (typeof v === 'string' ? (typeof LEVELS[v] === 'number' ? LEVELS[v] : 1) : share(v, 1));
const capped = (v) => !(v === false || v === 'off');
// About how wide a text is, in font sizes.
const wide = (text) => [...String(text)].reduce((sum, c) => sum + (/[iIjlftr.,:;'!| -]/.test(c) ? 0.34 : /[mwMW]/.test(c) ? 0.9 : /[A-Z]/.test(c) ? 0.7 : 0.58), 0);
// Text centred on x. With `fit`, one too long for that width is squeezed into it.
const words = (x, y, text, size, fill, extra = '', fit = 0) => `<text x="${f1(x)}" y="${f1(y)}" text-anchor="middle" font-size="${f1(size)}" fill="${fill}" ${extra}`
  + `${fit && wide(text) * size > fit ? ` textLength="${fit}" lengthAdjust="spacingAndGlyphs"` : ''}>${escapeHtml(text)}</text>`;

const FOOD = '#a9713a';
const FOOD_TOP = '#f0c48a';

export function foodBottle(left = 1, capOn = true) {
  const amount = level(left);
  // A little in the bottle still shows.
  const h = amount > 0 ? Math.max(3, 27 * amount) : 0;
  const glass = 'M-13 0V-32Q-13 -38 -5 -40V-45H5V-40Q13 -38 13 -32V0Z';
  return `<path d="${glass}" fill="#c9d2dc" fill-opacity="0.35"/>`
    + (h ? `<rect x="-11.5" y="${f1(-1.5 - h)}" width="23" height="${f1(h)}" fill="${FOOD}"/><path d="M-11.5 ${f1(-1.5 - h)}H11.5" stroke="${FOOD_TOP}" stroke-width="1.5"/>` : '')
    + `<path d="${glass}" fill="none" stroke="#dfe6ee"/>`
    // The label sits up on the shoulder, so the body is clear to see into.
    + '<path d="M-11 -29.5V-33Q-10.5 -38 -5 -39.5H5Q10.5 -38 11 -33V-29.5Z" fill="#eee7d8"/>'
    + '<path d="M0 -38.8L1.6 -34L6 -36L3 -32.2L0 -32L-3 -32.2L-6 -36L-1.6 -34ZM-0.6 -32.5h1.2v2.3h-1.2Z" fill="#2f5a29"/>'
    + (capped(capOn)
      ? '<rect x="-7" y="-52" width="14" height="8" rx="1.5" fill="#9aa3b0" stroke="#dfe6ee"/><path d="M-3.5 -51v6M0 -51v6M3.5 -51v6" stroke="#5d6470"/>'
      // The cap set down beside it, mouth up.
      : '<ellipse cy="-45" rx="5" ry="1.8" fill="#14161a" stroke="#dfe6ee"/><rect x="16" y="-9" width="14" height="9" rx="1.5" fill="#9aa3b0" stroke="#dfe6ee"/><path d="M19.5 -7v5M23 -7v5M26.5 -7v5" stroke="#5d6470"/><ellipse cx="23" cy="-9" rx="7" ry="2" fill="#2b2f36" stroke="#dfe6ee"/>');
}

// The big bottle, its bottom middle at (0, 0): 116 wide, 232 tall with the cap.
function bigBottle(left, capOn) {
  const body = 'M-58 -8V-150C-58 -176 -24 -176 -22 -192V-206H22V-192C24 -176 58 -176 58 -150V-8Q58 0 50 0H-50Q-58 0 -58 -8Z';
  let out = `<path d="${body}" fill="#c9d2dc" fill-opacity="0.16"/>`;
  if (left > 0) {
    const top = -6 - Math.max(6, 158 * left);
    // The glass narrows at the shoulder, and so does the surface.
    const reach = 53 - Math.max(0, -150 - top) * 0.25;
    out += `<path d="M-53 ${f1(top)}H53V-9Q53 -5 48 -5H-48Q-53 -5 -53 -9Z" fill="${FOOD}"/>`
      + `<ellipse cy="${f1(top)}" rx="${f1(reach)}" ry="4.5" fill="#c58d4f" stroke="${FOOD_TOP}" stroke-width="2"/>`;
  } else {
    out += `<path d="M-40 -8H-14M8 -10H36" stroke="${FOOD}" stroke-width="3" stroke-linecap="round"/>`;
  }
  // Marks up the side: a quarter, a half (longer) and three quarters.
  out += '<path d="M45 -45.5H56M39 -85H56M45 -124.5H56" stroke="#dfe6ee" stroke-width="2" opacity="0.75"/>'
    + `<path d="${body}" fill="none" stroke="#dfe6ee" stroke-width="3"/>`
    + '<path d="M-47 -144V-116M-47 -36V-18" stroke="#fff" stroke-width="4" stroke-linecap="round" opacity="0.5"/>'
    // The label sits below the middle and leaves the sides clear to see through.
    + `<rect x="-36" y="-80" width="72" height="54" rx="3" fill="${COLOR.paper}" stroke="#c9bfa7"/>`
    + words(0, -57, 'PLANT', 18, COLOR.ink, 'font-weight="800"')
    + words(0, -35, 'FOOD', 18, COLOR.ink, 'font-weight="800"');
  if (capOn) {
    out += '<rect x="-28" y="-232" width="56" height="30" rx="5" fill="#9aa3b0" stroke="#dfe6ee" stroke-width="2"/>'
      + '<path d="M-17 -227v20M-6 -227v20M5 -227v20M16 -227v20" stroke="#5d6470" stroke-width="3"/>';
  } else {
    out += '<ellipse cy="-206" rx="22" ry="6" fill="#14161a" stroke="#dfe6ee" stroke-width="3"/>';
  }
  return out;
}

// The inside of the cap when it is turned over, and the height a capful comes to.
const CAVITY = [[-25, -18], [25, -18], [25, 17], [13, 20], [0, 21], [-13, 20], [-25, 17]];
const FILL_LINE = -10;

// The part of a shape at or under a level: `depth` says how far down a point is.
function under(shape, depth, at) {
  const out = [];
  shape.forEach((p, i) => {
    const q = shape[(i + 1) % shape.length];
    const a = depth(p) - at;
    const b = depth(q) - at;
    if (a >= 0) out.push(p);
    if ((a >= 0) !== (b >= 0)) out.push([p[0] + ((q[0] - p[0]) * a) / (a - b), p[1] + ((q[1] - p[1]) * a) / (a - b)]);
  });
  return out;
}

const area = (shape) => Math.abs(shape.reduce((sum, [x, y], i) => {
  const [nx, ny] = shape[(i + 1) % shape.length];
  return sum + x * ny - nx * y;
}, 0)) / 2;

// How far down a point of the cap is once it is tipped, and where its lower lip is.
function tipped(tilt) {
  const sin = Math.sin(rad(tilt));
  const cos = Math.cos(rad(tilt));
  const depth = ([x, y]) => x * sin + y * cos;
  return { depth, lip: Math.max(depth([-29, -18]), depth([29, -18])) };
}
const capful = () => area(under(CAVITY, ([, y]) => y, FILL_LINE));

// How far the cap has to tip to bring what is left in it to the lip.
function tiltFor(amount) {
  if (amount <= 0) return 105;
  let lo = 0;
  let hi = 95;
  for (let i = 0; i < 16; i += 1) {
    const mid = (lo + hi) / 2;
    const { depth, lip } = tipped(mid);
    if (area(under(CAVITY, depth, lip)) > amount * capful()) lo = mid;
    else hi = mid;
  }
  return lo;
}

// The cap used as a measure, centred on (0, 0), its mouth up until it is tipped
// `tilt` degrees. `amount` of a capful is in it: the liquid stays level and
// never stands above the lower lip. Clear enough to see through.
function measureCap(amount, tilt = 0) {
  const { depth, lip } = tipped(tilt);
  let liquid = '';
  if (amount > 0.005) {
    const want = amount * capful();
    let lo = -40;
    let hi = 40;
    for (let i = 0; i < 20; i += 1) {
      const mid = (lo + hi) / 2;
      if (area(under(CAVITY, depth, mid)) > want) lo = mid;
      else hi = mid;
    }
    const surface = Math.max(lo, lip);
    const shape = under(CAVITY, depth, surface);
    if (shape.length > 2) {
      const at = (p) => `${f1(p[0])} ${f1(p[1])}`;
      const top = shape.filter((p) => Math.abs(depth(p) - surface) < 0.01);
      liquid = `<path d="M${shape.map(at).join('L')}Z" fill="${FOOD}"/>`;
      if (top.length === 2) liquid += `<path d="M${at(top[0])}L${at(top[1])}" stroke="${FOOD_TOP}" stroke-width="3" stroke-linecap="round"/>`;
    }
  }
  return '<path d="M-29 -18V18Q0 25 29 18V-18Z" fill="#b9bfc8" fill-opacity="0.3"/>'
    + '<ellipse cy="-18" rx="29" ry="6" fill="#262a31"/>'
    + liquid
    // The line a capful comes up to, with a pointer beside it.
    + `<path d="M-25 ${FILL_LINE}H25" stroke="#fff" stroke-width="1.4" stroke-dasharray="4 4"/>`
    + `<path d="M-39 ${FILL_LINE - 6}L-30 ${FILL_LINE}L-39 ${FILL_LINE + 6}Z" fill="#fff"/>`
    // The same ribs as on the bottle, along the foot.
    + '<path d="M-19 9v10M-9.5 11v11M0 11v11M9.5 11v11M19 9v10" stroke="#8a929e" stroke-width="2.5"/>'
    + '<path d="M-29 -18V18Q0 25 29 18V-18" fill="none" stroke="#cfd5dd" stroke-width="2.5"/>'
    + '<ellipse cy="-18" rx="29" ry="6" fill="none" stroke="#eef1f5" stroke-width="2.5"/>';
}

export function foodCloseUp(input) {
  const v = input || {};
  const left = level(v.left);
  const pouring = Number.isFinite(v.pour);
  const open = pouring || !capped(v.cap);
  let out = '';
  if (!pouring) {
    const name = left <= 0 ? 'EMPTY' : left >= 0.85 ? 'FULL' : left >= 0.65 ? 'MOSTLY FULL' : left >= 0.35 ? 'HALF FULL' : 'LOW';
    out += `<g transform="translate(180 290)">${bigBottle(left, !open)}</g>`;
    if (open) out += '<g transform="translate(292 268)">' + measureCap(0) + '</g>' + words(292, 310, 'cap off', 14, COLOR.dim);
    out += words(180, 322, name, 17, COLOR.text, 'font-weight="700"');
    return out;
  }
  const poured = share(v.pour, 0.5);
  out += `<g transform="translate(62 290) scale(0.72)">${bigBottle(left, false)}</g>`;
  out += `<g transform="translate(254 290) scale(3.2)">${can(0)}</g>`;
  // The mouth of the can, and the food spreading in it.
  out += '<ellipse cx="251" cy="204" rx="47" ry="8" fill="#14161a" stroke="#98abc0" stroke-width="3"/>';
  if (poured > 0) {
    const spread = Math.sqrt(poured);
    out += `<ellipse cx="251" cy="205" rx="${f1(43 * spread)}" ry="${f1(5.5 * spread)}" fill="${FOOD}"/>`
      + `<ellipse cx="251" cy="205" rx="${f1(24 * spread)}" ry="${f1(3 * spread)}" fill="none" stroke="${FOOD_TOP}" stroke-width="1.5"/>`;
  }
  const tilt = poured <= 0 ? 0 : tiltFor(1 - poured);
  const cx = 214;
  const cy = 108;
  if (poured > 0 && poured < 1) {
    const [c, s] = [Math.cos(rad(tilt)), Math.sin(rad(tilt))];
    const [lx, ly] = [cx + 1.35 * (29 * c + 18 * s), cy + 1.35 * (29 * s - 18 * c)];
    out += `<path d="M${f1(lx)} ${f1(ly)}Q${f1(lx + 12)} ${f1(ly + 8)} ${f1(lx + 12)} 204" stroke="${FOOD}" stroke-width="7" stroke-linecap="round" fill="none"/>`
      + `<path d="M${f1(lx - 6)} 197l-7 -8M${f1(lx + 30)} 197l7 -8" stroke="${FOOD_TOP}" stroke-width="3" stroke-linecap="round"/>`;
  }
  out += `<g transform="translate(${cx} ${cy}) rotate(${f1(tilt)}) scale(1.35)">${measureCap(1 - poured, tilt)}</g>`;
  const note = poured <= 0 ? 'One capful, filled to the line' : poured >= 1 ? 'One capful is in the can' : 'Pouring one capful';
  out += words(180, 322, note, 17, COLOR.text, 'font-weight="700"');
  return out;
}

const KINDS = {
  auto: {
    name: 'Northern Lights Auto', band: 'AUTO', sky: '#2f4858',
    lines: ['Flowers by itself, by age', 'More light, bigger buds', 'Quick and stays small'],
  },
  light: {
    name: 'Maui Wowie', band: 'LIGHT-TIMED', sky: '#33264c',
    lines: ['Flowers when nights are long', 'Set 12 hours on to bud', 'Grows bigger, takes longer'],
  },
};

// A leaf of seven fingers, its stalk under (x, y), the middle finger `size` long.
function fanLeaf(x, y, size) {
  let blades = '';
  let veins = '';
  for (const [angle, k] of [[90, 1], [56, 0.84], [124, 0.84], [23, 0.62], [157, 0.62], [-10, 0.36], [190, 0.36]]) {
    const leaf = serratedLeaf(x, y, angle, size * k, size * k * 0.12, 0, 6);
    blades += leaf.d;
    veins += leaf.vein;
  }
  return `<path d="${blades}" fill="#6fa556" stroke="#c3e094" stroke-width="1" stroke-linejoin="round"/>`
    + `<path d="${veins}M${f1(x)} ${f1(y)}v${f1(size * 0.2)}" stroke="#c3e094" stroke-width="1.6" stroke-linecap="round" fill="none"/>`;
}

// The picture on the front, inside a 256 by 150 window centred on (180, y).
function frontArt(kind, y) {
  if (kind === 'auto') {
    // A stopwatch: it goes by its own clock.
    let ticks = '';
    for (let i = 0; i < 12; i += 1) {
      const [a, b] = along(180, y + 6, i * 30, 50);
      const [c, d] = along(180, y + 6, i * 30, 43);
      ticks += `M${f1(a)} ${f1(b)}L${f1(c)} ${f1(d)}`;
    }
    return `<rect x="170" y="${y - 62}" width="20" height="12" rx="2" fill="#eee7d8"/>`
      + `<path d="M222 ${y - 34}l9 -9" stroke="#eee7d8" stroke-width="9" stroke-linecap="round"/>`
      + `<circle cx="180" cy="${y + 6}" r="56" fill="#1c2b35" stroke="#eee7d8" stroke-width="6"/>`
      + `<path d="${ticks}" stroke="#eee7d8" stroke-width="3"/>`
      + fanLeaf(180, y + 31, 61)
      + `<path d="M84 ${y - 18}H112M76 ${y + 6}H108M84 ${y + 30}H112" stroke="#eee7d8" stroke-width="5" stroke-linecap="round"/>`;
  }
  // Day on the left, night on the right, half each: it goes by the light.
  let rays = '';
  for (let i = 0; i < 8; i += 1) {
    const [a, b] = along(104, y - 28, i * 45, 22);
    const [c, d] = along(104, y - 28, i * 45, 31);
    rays += `M${f1(a)} ${f1(b)}L${f1(c)} ${f1(d)}`;
  }
  return `<path d="M60 ${y - 75}H180V${y + 75}H60Q52 ${y + 75} 52 ${y + 67}V${y - 67}Q52 ${y - 75} 60 ${y - 75}Z" fill="#87647a"/>`
    + `<circle cx="104" cy="${y - 28}" r="17" fill="#f2c95a"/>`
    + `<path d="${rays}" stroke="#f2c95a" stroke-width="5" stroke-linecap="round"/>`
    + `<path d="M248 ${y - 56}A29 29 0 1 0 280 ${y - 14}A23 23 0 0 1 248 ${y - 56}Z" fill="#eee7d8"/>`
    + `<circle cx="282" cy="${y - 48}" r="3" fill="#eee7d8"/><circle cx="294" cy="${y - 4}" r="2.4" fill="#eee7d8"/><circle cx="222" cy="${y - 62}" r="2.4" fill="#eee7d8"/>`
    + fanLeaf(180, y + 56, 82)
    + words(92, y + 34, '12 h', 17, COLOR.paper, 'font-weight="800"')
    + words(268, y + 34, '12 h', 17, COLOR.paper, 'font-weight="800"');
}

// Beside the band: a clock for one that goes by age, half a disc for the light one.
const bandMark = (kind, x) => (kind === 'auto'
  ? `<circle cx="${x}" cy="266" r="8" fill="none" stroke="${COLOR.paper}" stroke-width="2"/><path d="M${x} 261V266H${x + 4}" stroke="${COLOR.paper}" stroke-width="2" fill="none"/>`
  : `<circle cx="${x}" cy="266" r="8" fill="none" stroke="${COLOR.paper}" stroke-width="2"/><path d="M${x} 258A8 8 0 0 0 ${x} 274Z" fill="${COLOR.paper}"/>`);

// A packet torn open along the top: what an empty one looks like.
const TORN = 'M34 36L50 18L68 30L88 12L106 32L128 20L148 34L170 14L190 30L212 10L234 32L256 18L278 30L298 12L312 30L326 20V412Q326 422 316 422H44Q34 422 34 412Z';

export function seedPacketCloseUp(input) {
  const v = input || {};
  const kind = v.kind === 'light' ? 'light' : 'auto';
  const look = KINDS[kind];
  // Only real text goes on the packet. Anything else leaves no line, and the
  // name falls back to the usual one.
  const written = (text) => (typeof text === 'string' && text.trim() !== '') || Number.isFinite(text);
  // Cut by whole characters, so an emoji is never split in two.
  const cut = (text, most) => [...String(text)].slice(0, most).join('');
  const name = cut(written(v.name) ? v.name : look.name, 44);
  const lines = (Array.isArray(v.lines) ? v.lines : look.lines)
    .filter(written)
    .slice(0, 3)
    .map((l) => cut(l, 34));
  const left = Math.round(clamp(v.left, 0, 99, 5));

  // A long name goes on two lines.
  let title = [name];
  if (name.length > 18) {
    const parts = name.split(' ');
    let first = parts.shift();
    while (parts.length && `${first} ${parts[0]}`.length <= Math.ceil(name.length / 2) + 2) first += ` ${parts.shift()}`;
    title = [first, parts.join(' ')].filter(Boolean);
  }
  let out = left
    ? '<rect x="34" y="8" width="292" height="414" rx="10" fill="#eee7d8" stroke="#b9b19c" stroke-width="2"/>'
      + '<path d="M34 34H326" stroke="#b9b19c" stroke-width="2" stroke-dasharray="7 5"/>'
      + '<path d="M46 21H314" stroke="#c9c0aa" stroke-width="8" stroke-dasharray="3 5"/>'
    : `<path d="${TORN}" fill="#eee7d8" stroke="#b9b19c" stroke-width="2" stroke-linejoin="round"/>`;
  const size = Math.max(15, Math.min(title.length > 1 ? 23 : 27, 470 / Math.max(1, ...title.map((t) => t.length))));
  title.forEach((text, i) => {
    out += words(180, (title.length > 1 ? 62 : 73) + i * 25, text, size, COLOR.ink, 'font-weight="800"', 272);
  });
  out += `<rect x="52" y="96" width="256" height="150" rx="8" fill="${look.sky}"/>`
    + frontArt(kind, 171)
    + `<rect x="52" y="252" width="256" height="28" rx="6" fill="${COLOR.ink}"/>`
    + bandMark(kind, 76)
    + bandMark(kind, 284)
    + words(180, 272, look.band, 17, COLOR.paper, 'font-weight="800" letter-spacing="3"');
  lines.forEach((line, i) => {
    out += words(180, 306 + i * 23, line, Math.max(14, Math.min(17, 500 / Math.max(1, line.length))), COLOR.ink, '', 270);
  });
  // One little seed for each, up to ten.
  const shown = Math.min(10, left);
  for (let i = 0; i < shown; i += 1) {
    const x = 180 + (i - (shown - 1) / 2) * 20;
    out += `<g transform="translate(${f1(x)} 378) rotate(20)"><ellipse rx="6.5" ry="8.5" fill="#8b6f47" stroke="#3b2c1a" stroke-width="1.4"/><path d="M-2.5 -5Q2 -1 -1.5 5.5" stroke="#3b2c1a" stroke-width="1.6" fill="none"/></g>`;
  }
  out += words(180, left ? 408 : 388, left === 0 ? 'No seeds left' : left === 1 ? '1 seed left' : `${left} seeds left`, 16, COLOR.ink, 'font-weight="700"');
  // A stamp across the picture, so an empty packet can't pass for a full one.
  if (!left) {
    out += `<g transform="rotate(-12 180 171)"><rect x="92" y="141" width="176" height="60" rx="6" fill="#eee7d8" stroke="${COLOR.ink}" stroke-width="4"/>`
      + `${words(182, 184, 'EMPTY', 36, COLOR.ink, 'font-weight="800" letter-spacing="4"')}</g>`;
  }
  return out;
}

// A slice of a ring from hour a to hour b, hour 0 at the top, going clockwise.
function slice(cx, cy, inner, outer, a, b) {
  const at = (h, r) => along(cx, cy, 90 - h * 15, r).map(f1).join(' ');
  return `M${at(a, inner)}L${at(a, outer)}A${outer} ${outer} 0 0 1 ${at(b, outer)}L${at(b, inner)}A${inner} ${inner} 0 0 0 ${at(a, inner)}Z`;
}

const SUN = '#ffd86b';
const MOON = '#a9bbe0';
// The sun marks when the socket comes on, the moon when it goes off.
function sun(x, y) {
  let rays = '';
  for (let a = 0; a < 360; a += 45) {
    const [p, q] = along(x, y, a, 5.5);
    const [r, s] = along(x, y, a, 8);
    rays += `M${f1(p)} ${f1(q)}L${f1(r)} ${f1(s)}`;
  }
  return `<circle cx="${f1(x)}" cy="${f1(y)}" r="3.8" fill="${SUN}"/><path d="${rays}" stroke="${SUN}" stroke-width="2" stroke-linecap="round"/>`;
}
const moon = (x, y) => `<path d="M${f1(x)} ${f1(y - 8)}A8 8 0 1 0 ${f1(x + 8)} ${f1(y + 1)}A6.5 6.5 0 0 1 ${f1(x)} ${f1(y - 8)}Z" fill="${MOON}"/>`;

// The lamp on the socket: full of light with rays round it, or empty.
function lamp(x, y, lit) {
  let out = `<circle cx="${x}" cy="${y - 2}" r="9" ${lit ? 'fill="#fff0b0"' : `fill="none" stroke="${COLOR.line}" stroke-width="2.5"`}/>`
    + `<rect x="${x - 4.5}" y="${y + 7}" width="9" height="7" rx="1.5" fill="${lit ? '#b9bfc8' : COLOR.line}"/>`;
  if (lit) {
    let rays = '';
    for (let a = 0; a <= 180; a += 45) {
      const [p, q] = along(x, y - 2, a, 12.5);
      const [r, s] = along(x, y - 2, a, 17.5);
      rays += `M${f1(p)} ${f1(q)}L${f1(r)} ${f1(s)}`;
    }
    out += `<path d="${rays}" stroke="#fff0b0" stroke-width="2.5" stroke-linecap="round"/>`;
  }
  return out;
}

const clockText = (minutes) => `${String(Math.floor(minutes / 60)).padStart(2, '0')}:${String(minutes % 60).padStart(2, '0')}`;

export function timerDial(input) {
  const v = input || {};
  const onHours = Math.round(clamp(v.onHours, 0, 24, 18));
  const start = ((Math.round(real(v.start, 6)) % 24) + 24) % 24;
  // Whole minutes, so the clock, the hand and the socket agree. The nudge keeps
  // 1/60 of an hour from reading as the minute before.
  const minutes = Math.floor((((real(v.hour, 12) % 24) + 24) % 24) * 60 + 0.001) % 1440;
  const hour = minutes / 60;
  const override = v.override === true;
  const isOn = (h) => ((h - start + 24) % 24) < onHours;
  const live = override || isOn(Math.floor(hour));
  const cx = 180;
  const cy = 170;
  let out = `<circle cx="${cx}" cy="${cy}" r="162" fill="${COLOR.panel2}" stroke="${COLOR.line}" stroke-width="3"/>`;
  // Pins: an on hour stands tall and solid, an off hour is low and hollow. The
  // place each of the 24 stands in is faintly drawn, so there is something to tap.
  let places = '';
  let on = '';
  let off = '';
  for (let h = 0; h < 24; h += 1) {
    places += slice(cx, cy, 104, 143, h + 0.07, h + 0.93);
    if (isOn(h)) on += slice(cx, cy, 104, 143, h + 0.07, h + 0.93);
    else off += slice(cx, cy, 105, 118, h + 0.13, h + 0.87);
  }
  let pins = `<path d="${places}" fill="none" stroke="#3b414b"/>`;
  if (off) pins += `<path d="${off}" fill="#2a2f37" stroke="#8a929e" stroke-width="1.8"/>`;
  if (on) pins += `<path d="${on}" fill="#e9e4d6" stroke="#fff"/>`;
  // With the override on, every pin stands: the socket is on round the clock.
  out += override ? `<path d="${places}" fill="#e9e4d6" stroke="#fff"/>` : pins;
  // The pin for the hour that is now, ringed.
  const now = Math.floor(hour);
  if (!override) out += `<path d="${isOn(now) ? slice(cx, cy, 104, 143, now + 0.07, now + 0.93) : slice(cx, cy, 105, 118, now + 0.13, now + 0.87)}" fill="none" stroke="${COLOR.focus}" stroke-width="3"/>`;
  // Every other hour by number, the quarters of the day larger.
  for (let h = 0; h < 24; h += 2) {
    const [x, y] = along(cx, cy, 90 - h * 15, 90);
    const main = h % 6 === 0;
    out += words(x, y + 5, String(h), main ? 16 : 13, main ? COLOR.text : COLOR.dim, `font-weight="${main ? 800 : 600}"`);
  }
  const end = (start + onHours) % 24;
  const turns = onHours > 0 && onHours < 24;
  // A line across the pins where the socket switches, and its mark at the rim.
  // With the override on, the saved hours are only a thin arc between the marks.
  let marks = '';
  if (override && onHours > 0) {
    const at = (h) => along(cx, cy, 90 - h * 15, 153).map(f1).join(' ');
    out += turns
      ? `<path d="M${at(start)}A153 153 0 ${onHours > 12 ? 1 : 0} 1 ${at(end)}" fill="none" stroke="${SUN}" stroke-width="2.5"/>`
      : `<circle cx="${cx}" cy="${cy}" r="153" fill="none" stroke="${SUN}" stroke-width="2.5"/>`;
  }
  if (turns) {
    for (const [h, colour, mark] of [[start, SUN, sun], [end, MOON, moon]]) {
      const [a, b] = along(cx, cy, 90 - h * 15, 104);
      const [c, d] = along(cx, cy, 90 - h * 15, 145);
      const [x, y] = along(cx, cy, 90 - h * 15, 153);
      if (!override) out += `<path d="M${f1(a)} ${f1(b)}L${f1(c)} ${f1(d)}" stroke="${colour}" stroke-width="3" stroke-linecap="round"/>`;
      marks += `<circle cx="${f1(x)}" cy="${f1(y)}" r="9" fill="${COLOR.panel}"/>${mark(x, y)}`;
    }
  }
  if (override) {
    out += words(cx, cy - 8, 'ALWAYS ON', 23, COLOR.text, 'font-weight="800"')
      + words(cx, cy + 17, 'dial ignored', 16, COLOR.dim)
      + words(cx, cy + 40, `(set: ${onHours} h on)`, 13, COLOR.dim);
  } else {
    out += words(cx, cy - 14, `${onHours} h on`, 27, COLOR.text, 'font-weight="800"')
      + words(cx, cy + 9, `${24 - onHours} h off`, 17, COLOR.dim);
    if (turns) {
      out += sun(123, cy + 32) + words(154, cy + 37, clockText(start * 60), 14, COLOR.text, 'font-weight="700"')
        + moon(197, cy + 32) + words(229, cy + 37, clockText(end * 60), 14, COLOR.text, 'font-weight="700"');
    } else {
      out += words(cx, cy + 37, onHours ? 'on all day' : 'off all day', 14, COLOR.dim);
    }
  }
  // The pointer: a hand over the pins, at the time now.
  const angle = 90 - hour * 15;
  const [ax, ay] = along(cx, cy, angle, 100);
  const [bx, by] = along(cx, cy, angle, 160);
  const [p, q] = along(bx, by, angle + 90, 10);
  const [r, s] = along(bx, by, angle - 90, 10);
  const [tx, ty] = along(cx, cy, angle, 136);
  out += `<path d="M${f1(ax)} ${f1(ay)}L${f1(tx)} ${f1(ty)}" stroke="#101215" stroke-width="9" stroke-linecap="round"/>`
    + `<path d="M${f1(ax)} ${f1(ay)}L${f1(tx)} ${f1(ty)}" stroke="${COLOR.focus}" stroke-width="5" stroke-linecap="round"/>`
    + `<path d="M${f1(tx)} ${f1(ty)}L${f1(p)} ${f1(q)}L${f1(r)} ${f1(s)}Z" fill="${COLOR.focus}" stroke="#101215" stroke-width="2"/>`
    + marks;

  // The socket: its lamp lit or dark, the time and a word.
  out += words(186, 360, `${clockText(minutes)} · Socket ${live ? 'ON' : 'OFF'}`, 19, COLOR.text, 'font-weight="700"')
    + lamp(68, 353, live);
  // Override: a slide switch with the knob at the side that is chosen.
  out += `<rect x="30" y="384" width="300" height="46" rx="23" fill="${COLOR.panel}" stroke="${COLOR.line}" stroke-width="2"/>`
    + `<rect x="${override ? 182 : 34}" y="388" width="144" height="38" rx="19" fill="#e9e4d6"/>`
    + words(106, 413, 'TIMER', 16, override ? COLOR.dim : COLOR.ink, 'font-weight="800"')
    + words(254, 413, 'ALWAYS ON', 16, override ? COLOR.ink : COLOR.dim, 'font-weight="800"');
  return out;
}

export function wallSwitch(on = false) {
  const up = on === true;
  return '<rect x="-24" y="-66" width="48" height="66" rx="5" fill="#d8d4c8" stroke="#8d897e" stroke-width="1.5"/>'
    + '<circle cy="-60" r="1.8" fill="#8d897e"/><circle cy="-6" r="1.8" fill="#8d897e"/>'
    + '<rect x="-15" y="-55" width="30" height="44" rx="3" fill="#77736a"/>'
    // The rocker: the half that is pressed in is shaded, the other stands out.
    + (up
      ? '<path d="M-13 -53H13L14 -33H-14Z" fill="#a9a598"/><path d="M-14 -33H14L13 -10H-13Z" fill="#f6f3ea"/><path d="M-13 -15H13" stroke="#fff" stroke-width="2"/>'
      : '<path d="M-13 -56H13L14 -33H-14Z" fill="#f6f3ea"/><path d="M-14 -33H14L13 -13H-13Z" fill="#a9a598"/><path d="M-13 -51H13" stroke="#fff" stroke-width="2"/>')
    + words(0, up ? -17 : -37, up ? 'ON' : 'OFF', 13, COLOR.ink, 'font-weight="800"');
}

const close = (group, title, view, svg) => ({ group, title, view, svg });
const small = (group, title, view, svg) => ({ group, title, view, world: true, svg: () => `<g transform="translate(${view[0] / 2} ${view[1] - 6})">${svg()}</g>` });
const food = (title, input) => close('Plant food', title, FOOD_VIEW, () => foodCloseUp(input));
const packet = (title, input) => close('Seed packets', title, PACKET_VIEW, () => seedPacketCloseUp(input));
const timer = (title, input) => close('Outlet timer', title, TIMER_VIEW, () => timerDial(input));

export const gallery = [
  food('Full, cap on', { left: 'full', cap: 'on' }),
  food('Half, cap off', { left: 'half', cap: 'off' }),
  food('Empty, cap on', { left: 'empty' }),
  food('Capful measured', { left: 0.8, pour: 0 }),
  food('Pouring it in', { left: 0.8, pour: 0.5 }),
  food('Poured', { left: 0.8, pour: 1 }),
  small('Plant food', 'In the room: full, capped', [90, 70], () => foodBottle(1, true)),
  small('Plant food', 'In the room: half, open', [90, 70], () => `<g transform="translate(-8 0)">${foodBottle(0.5, false)}</g>`),
  small('Plant food', 'In the room: empty', [90, 70], () => foodBottle(0, true)),
  packet('Auto strain', { kind: 'auto', left: 5 }),
  packet('Light-timed strain', { kind: 'light', left: 1 }),
  packet('Long name, none left', { kind: 'light', name: 'Grandmother Harbour Night Special', left: 0 }),
  timer('18 on, mid-day', { onHours: 18, start: 6, hour: 14 }),
  timer('12 on, at night', { onHours: 12, start: 6, hour: 22.5 }),
  timer('Override: always on', { onHours: 12, start: 6, hour: 2, override: true }),
  small('Light switch', 'On', [90, 80], () => wallSwitch(true)),
  small('Light switch', 'Off', [90, 80], () => wallSwitch(false)),
];
