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

import { COLOR, along, clamp, f1, lerp, real, share } from './kit.js';
import { can } from '../art.js';
import { escapeHtml } from '../words.js';

export const FOOD_VIEW = [360, 340];
export const PACKET_VIEW = [360, 430];
export const TIMER_VIEW = [360, 440];

const LEVELS = { full: 1, half: 0.5, empty: 0 };
const level = (v) => (typeof v === 'string' ? LEVELS[v] ?? 1 : share(v, 1));
const capped = (v) => !(v === false || v === 'off');
const words = (x, y, text, size, fill, extra = '') => `<text x="${f1(x)}" y="${f1(y)}" text-anchor="middle" font-size="${f1(size)}" fill="${fill}" ${extra}>${escapeHtml(text)}</text>`;

const FOOD = '#a9713a';

export function foodBottle(left = 1, capOn = true) {
  const h = 30 * level(left);
  return `<path d="M-13 0V-32Q-13 -38 -5 -40V-45H5V-40Q13 -38 13 -32V0Z" fill="#c9d2dc" fill-opacity="0.35" stroke="#dfe6ee"/>`
    + (h > 0 ? `<rect x="-11.5" y="${f1(-1.5 - h)}" width="23" height="${f1(h)}" fill="${FOOD}"/>` : '')
    + '<rect x="-13" y="-25" width="26" height="15" fill="#eee7d8"/>'
    + '<path d="M0 -12C-6 -14 -5 -20 0 -23C5 -20 6 -14 0 -12Z" fill="#26221c"/>'
    + (capOn ? '<rect x="-7" y="-52" width="14" height="8" rx="1.5" fill="#2b2f36" stroke="#8a929e"/>'
      : '<ellipse cy="-45" rx="5" ry="1.8" fill="#14161a" stroke="#dfe6ee"/><rect x="16" y="-8" width="14" height="8" rx="1.5" fill="#2b2f36" stroke="#8a929e"/>');
}

// The big bottle, its bottom middle at (0, 0): 116 wide, 232 tall with the cap.
function bigBottle(left, capOn) {
  const body = 'M-58 -8V-150C-58 -176 -24 -176 -22 -192V-206H22V-192C24 -176 58 -176 58 -150V-8Q58 0 50 0H-50Q-58 0 -58 -8Z';
  const top = -6 - 158 * left;
  let out = `<path d="${body}" fill="#c9d2dc" fill-opacity="0.16"/>`;
  if (left > 0) {
    out += `<path d="M-53 ${f1(top)}H53V-9Q53 -5 48 -5H-48Q-53 -5 -53 -9Z" fill="${FOOD}"/>`
      + `<path d="M-53 ${f1(top)}H53" stroke="#f0c48a" stroke-width="3"/>`;
  } else {
    out += '<path d="M-40 -8H-14M8 -10H36" stroke="#a9713a" stroke-width="3" stroke-linecap="round"/>';
  }
  out += `<path d="${body}" fill="none" stroke="#dfe6ee" stroke-width="3"/>`
    + '<path d="M-47 -144V-116M-47 -36V-18" stroke="#fff" stroke-width="4" stroke-linecap="round" opacity="0.5"/>'
    + `<rect x="-58" y="-108" width="116" height="64" fill="${COLOR.paper}" stroke="#c9bfa7"/>`
    + words(0, -83, 'PLANT', 19, COLOR.ink, 'font-weight="800"')
    + words(0, -60, 'FOOD', 19, COLOR.ink, 'font-weight="800"');
  if (capOn) {
    out += '<rect x="-28" y="-232" width="56" height="30" rx="5" fill="#2b2f36" stroke="#9aa2ae" stroke-width="2"/>'
      + '<path d="M-17 -227v20M-6 -227v20M5 -227v20M16 -227v20" stroke="#6f7784" stroke-width="2"/>';
  } else {
    out += '<ellipse cy="-206" rx="22" ry="6" fill="#14161a" stroke="#dfe6ee" stroke-width="3"/>';
  }
  return out;
}

// The cap used as a measure, its open mouth up, centred on (0, 0).
function measureCap(amount) {
  return '<path d="M-29 -18V18Q0 25 29 18V-18Z" fill="#b9bfc8" stroke="#6f7784" stroke-width="2"/>'
    + '<path d="M-21 -8V18M-10.5 -8V20M0 -8V21M10.5 -8V20M21 -8V18" stroke="#7c8490" stroke-width="3"/>'
    + `<ellipse cy="-18" rx="29" ry="${f1(6 + 2 * amount)}" fill="${amount > 0.02 ? FOOD : '#2b2f36'}" stroke="#eef1f5" stroke-width="2.5"/>`;
}

export function foodCloseUp(input = {}) {
  const left = level(input.left);
  const pouring = Number.isFinite(input.pour);
  const open = pouring || !capped(input.cap);
  const name = left <= 0 ? 'EMPTY' : left >= 0.85 ? 'FULL' : left >= 0.35 ? 'HALF FULL' : 'LOW';
  let out = '';
  if (!pouring) {
    out += `<g transform="translate(180 290)">${bigBottle(left, !open)}</g>`;
    if (open) out += '<g transform="translate(292 268)">' + measureCap(0) + '</g>' + words(292, 310, 'cap off', 14, COLOR.dim);
    out += words(180, 322, name, 17, COLOR.text, 'font-weight="700"');
    return out;
  }
  const poured = share(input.pour, 0.5);
  out += `<g transform="translate(62 290) scale(0.72)">${bigBottle(left, false)}</g>`;
  out += `<g transform="translate(254 290) scale(3.2)">${can(0)}</g>`;
  // The mouth of the can.
  out += '<ellipse cx="251" cy="204" rx="47" ry="8" fill="#14161a" stroke="#98abc0" stroke-width="3"/>';
  const tilt = poured <= 0 ? 0 : lerp(62, 112, poured);
  const cx = 214;
  const cy = 108;
  if (poured > 0 && poured < 1) {
    const [c, s] = [Math.cos((tilt * Math.PI) / 180), Math.sin((tilt * Math.PI) / 180)];
    const [lx, ly] = [cx + 1.35 * (30 * c + 22 * s), cy + 1.35 * (30 * s - 22 * c)];
    out += `<path d="M${f1(lx)} ${f1(ly)}Q${f1(lx + 12)} ${f1(ly + 8)} ${f1(lx + 12)} 204" stroke="${FOOD}" stroke-width="7" stroke-linecap="round" fill="none"/>`
      + `<path d="M${f1(lx - 6)} 199l-7 -8M${f1(lx + 30)} 199l7 -8" stroke="#f0c48a" stroke-width="3" stroke-linecap="round"/>`;
  }
  out += `<g transform="translate(${cx} ${cy}) rotate(${f1(tilt)}) scale(1.35)">${measureCap(1 - poured)}</g>`;
  const note = poured <= 0 ? 'One capful, filled to the line' : poured >= 1 ? 'One capful is in the can' : 'Pouring one capful';
  out += words(180, 322, note, 17, COLOR.text, 'font-weight="700"');
  return out;
}

const KINDS = {
  auto: {
    name: 'Short Notice Auto', band: 'AUTO', sky: '#2f4858',
    lines: ['Flowers by itself, by age', 'Any light hours will do', 'Quick and stays small'],
  },
  light: {
    name: 'No name yet', band: 'LIGHT-TIMED', sky: '#54405c',
    lines: ['Flowers when nights are long', 'Set 12 hours on to bud', 'Grows bigger, takes longer'],
  },
};

const fan = (x, y, s) => `<g transform="translate(${x} ${y}) scale(${s})"><path d="M0 0C-7 -14 -5 -32 0 -46C5 -32 7 -14 0 0ZM0 0C-14 -6 -28 -18 -32 -32C-18 -28 -6 -16 0 0ZM0 0C14 -6 28 -18 32 -32C18 -28 6 -16 0 0ZM0 0C-12 3 -24 0 -32 -8C-20 -12 -8 -8 0 0ZM0 0C12 3 24 0 32 -8C20 -12 8 -8 0 0Z" fill="#6fa556" stroke="#c3e094" stroke-width="1.2"/><path d="M0 0V12" stroke="#c3e094" stroke-width="3"/></g>`;

// The picture on the front, inside a 220 by 130 window centred on (180, y).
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
      + `<circle cx="180" cy="${y + 6}" r="56" fill="#1c2b35" stroke="#eee7d8" stroke-width="6"/>`
      + `<path d="${ticks}" stroke="#eee7d8" stroke-width="3"/>`
      + fan(180, y + 26, 1)
      + `<path d="M84 ${y - 18}H112M76 ${y + 6}H108M84 ${y + 30}H112" stroke="#eee7d8" stroke-width="5" stroke-linecap="round"/>`;
  }
  // Sun and moon, half and half: it goes by the light.
  let rays = '';
  for (let i = 0; i < 7; i += 1) {
    const [a, b] = along(180, y, 90 + i * 30, 46);
    const [c, d] = along(180, y, 90 + i * 30, 60);
    rays += `M${f1(a)} ${f1(b)}L${f1(c)} ${f1(d)}`;
  }
  return `<path d="M180 ${y - 40}A40 40 0 0 0 180 ${y + 40}Z" fill="#f2c95a"/>`
    + `<path d="${rays}" stroke="#f2c95a" stroke-width="5" stroke-linecap="round"/>`
    + `<path d="M180 ${y - 52}A52 52 0 0 1 180 ${y + 52}A62 62 0 0 0 180 ${y - 52}Z" fill="#eee7d8"/>`
    + `<circle cx="256" cy="${y - 34}" r="3" fill="#eee7d8"/><circle cx="268" cy="${y + 8}" r="2.4" fill="#eee7d8"/><circle cx="248" cy="${y + 40}" r="3" fill="#eee7d8"/>`
    + fan(180, y + 22, 0.9);
}

export function seedPacketCloseUp(input = {}) {
  const kind = input.kind === 'light' ? 'light' : 'auto';
  const look = KINDS[kind];
  const name = String(input.name || look.name).slice(0, 44);
  const lines = (Array.isArray(input.lines) ? input.lines : look.lines).slice(0, 3).map((l) => String(l).slice(0, 34));
  const left = Math.round(clamp(input.left, 0, 99, 5));

  // A long name goes on two lines.
  let title = [name];
  if (name.length > 18) {
    const parts = name.split(' ');
    let first = parts.shift();
    while (parts.length && `${first} ${parts[0]}`.length <= Math.ceil(name.length / 2) + 2) first += ` ${parts.shift()}`;
    title = [first, parts.join(' ')].filter(Boolean);
  }
  let out = '<rect x="34" y="8" width="292" height="414" rx="10" fill="#eee7d8" stroke="#b9b19c" stroke-width="2"/>'
    + '<path d="M34 34H326" stroke="#b9b19c" stroke-width="2" stroke-dasharray="7 5"/>'
    + '<path d="M46 21H314" stroke="#c9c0aa" stroke-width="8" stroke-dasharray="3 5"/>';
  title.forEach((text, i) => {
    const size = Math.min(title.length > 1 ? 23 : 27, 470 / Math.max(1, text.length));
    out += words(180, (title.length > 1 ? 62 : 73) + i * 25, text, Math.max(14, size), COLOR.ink, 'font-weight="800"');
  });
  out += `<rect x="52" y="96" width="256" height="150" rx="8" fill="${look.sky}"/>`
    + frontArt(kind, 171)
    + `<rect x="52" y="252" width="256" height="28" rx="6" fill="${COLOR.ink}"/>`
    + words(180, 272, look.band, 17, COLOR.paper, 'font-weight="800" letter-spacing="3"');
  lines.forEach((line, i) => {
    out += words(180, 306 + i * 23, line, Math.max(13, Math.min(17, 500 / Math.max(1, line.length))), COLOR.ink);
  });
  // One little seed for each, up to ten.
  const shown = Math.min(10, left);
  for (let i = 0; i < shown; i += 1) {
    const x = 180 + (i - (shown - 1) / 2) * 20;
    out += `<ellipse cx="${f1(x)}" cy="378" rx="6" ry="8" fill="#8b6f47" stroke="#3b2c1a" stroke-width="1.4" transform="rotate(20 ${f1(x)} 378)"/>`;
  }
  out += words(180, left ? 408 : 388, left === 0 ? 'No seeds left' : left === 1 ? '1 seed left' : `${left} seeds left`, 16, COLOR.ink, 'font-weight="700"');
  return out;
}

// A slice of a ring from hour a to hour b, hour 0 at the top, going clockwise.
function slice(cx, cy, inner, outer, a, b) {
  const at = (h, r) => along(cx, cy, 90 - h * 15, r).map(f1).join(' ');
  return `M${at(a, inner)}L${at(a, outer)}A${outer} ${outer} 0 0 1 ${at(b, outer)}L${at(b, inner)}A${inner} ${inner} 0 0 0 ${at(a, inner)}Z`;
}

export function timerDial(input = {}) {
  const onHours = Math.round(clamp(input.onHours, 0, 24, 18));
  const start = ((Math.round(real(input.start, 6)) % 24) + 24) % 24;
  const hour = ((real(input.hour, 12) % 24) + 24) % 24;
  const override = input.override === true;
  const isOn = (h) => ((h - start + 24) % 24) < onHours;
  const live = override || isOn(Math.floor(hour));
  const cx = 180;
  const cy = 170;
  let out = `<circle cx="${cx}" cy="${cy}" r="162" fill="${COLOR.panel2}" stroke="${COLOR.line}" stroke-width="3"/>`;
  // Pins: an on hour stands tall and solid, an off hour is low and hollow.
  let on = '';
  let off = '';
  for (let h = 0; h < 24; h += 1) {
    if (isOn(h)) on += slice(cx, cy, 104, 148, h + 0.08, h + 0.92);
    else off += slice(cx, cy, 105, 118, h + 0.12, h + 0.88);
  }
  if (off) out += `<path d="${off}" fill="none" stroke="${COLOR.line}" stroke-width="1.5"/>`;
  if (on) out += `<path d="${on}" fill="#e9e4d6" stroke="#fff" stroke-width="1"/>`;
  for (let h = 0; h < 24; h += 3) {
    const [x, y] = along(cx, cy, 90 - h * 15, 87);
    out += words(x, y + 5, String(h), 15, COLOR.text, 'font-weight="700"');
  }
  out += words(cx, cy - 8, `${onHours} h on`, 24, COLOR.text, 'font-weight="800"')
    + words(cx, cy + 20, `${24 - onHours} h off`, 18, COLOR.dim);
  // The pointer: a hand over the pins, at the time now.
  const angle = 90 - hour * 15;
  const [ax, ay] = along(cx, cy, angle, 100);
  const [bx, by] = along(cx, cy, angle, 160);
  const [p, q] = along(bx, by, angle + 90, 11);
  const [r, s] = along(bx, by, angle - 90, 11);
  const [tx, ty] = along(cx, cy, angle, 136);
  out += `<path d="M${f1(ax)} ${f1(ay)}L${f1(tx)} ${f1(ty)}" stroke="#101215" stroke-width="9" stroke-linecap="round"/>`
    + `<path d="M${f1(ax)} ${f1(ay)}L${f1(tx)} ${f1(ty)}" stroke="${COLOR.focus}" stroke-width="5" stroke-linecap="round"/>`
    + `<path d="M${f1(tx)} ${f1(ty)}L${f1(p)} ${f1(q)}L${f1(r)} ${f1(s)}Z" fill="${COLOR.focus}" stroke="#101215" stroke-width="2"/>`;

  // The socket: a face with its lamp lit or dark, and a word.
  const clock = `${String(Math.floor(hour)).padStart(2, '0')}:${String(Math.floor((hour % 1) * 60)).padStart(2, '0')}`;
  out += words(180, 358, `${clock} · Socket ${live ? 'ON' : 'OFF'}`, 18, COLOR.text, 'font-weight="700"');
  if (live) out += `<circle cx="72" cy="352" r="9" fill="#fff3c4"/><path d="M72 335v5M72 364v5M55 352h5M84 352h5M60 340l4 4M80 360l4 4M84 340l-4 4M60 364l4 -4" stroke="#fff3c4" stroke-width="2.5" stroke-linecap="round"/>`;
  else out += `<circle cx="72" cy="352" r="9" fill="none" stroke="${COLOR.line}" stroke-width="2.5"/>`;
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
