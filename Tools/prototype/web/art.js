// Drawings of the things in the room, as SVG text. Gray boxes with just enough
// shape to tell them apart: the only strong colour belongs to living things,
// light and money.
//
// Each one stands on the point (0, 0): the middle of its bottom edge. Up is
// negative. The same drawing is used in the room and in your hand.

import { capital, escapeHtml } from './words.js';

// The same scatter every time, so buds don't jump about between two draws.
function scatter(seed) {
  let n = (Math.imul(seed, 2654435761) >>> 0) || 1;
  return () => {
    n = (Math.imul(n, 1664525) + 1013904223) >>> 0;
    return n / 4294967296;
  };
}

export function shortName(name, most = 12) {
  const text = String(name || '');
  return text.length > most ? `${text.slice(0, most - 1).trim()}…` : text;
}

export function can(tilt = 0) {
  return `<g transform="rotate(${tilt} 0 -16)">
    <path d="M-15 0 L-17 -27 L15 -27 L13 0 Z" fill="#6d7f92" stroke="#98abc0"/>
    <path d="M-16 -9 L-34 -27 L-39 -24" fill="none" stroke="#98abc0" stroke-width="4.5" stroke-linecap="round"/>
    <path d="M14 -23 C30 -24 30 -5 12 -5" fill="none" stroke="#98abc0" stroke-width="3.5"/>
    <path d="M-10 -27 C-8 -40 8 -40 10 -27" fill="none" stroke="#98abc0" stroke-width="3"/>
  </g>`;
}

export function soilBag(empty = false) {
  if (empty) return '<path d="M-20 0 L-17 -12 L-6 -16 L9 -11 L20 -14 L22 0 Z" fill="#57504a" stroke="#857a6f"/>';
  return `<path d="M-22 0 C-26 -20 -22 -42 -19 -52 L-14 -57 L15 -56 L19 -51 C24 -34 24 -14 21 0 Z" fill="#6a5f55" stroke="#93877a"/>
    <path d="M-14 -57 L15 -56 L13 -50 L-12 -51 Z" fill="#4b433c"/>
    <rect x="-13" y="-36" width="27" height="17" rx="2" fill="#d9d0bd"/>
    <text x="0.5" y="-24" text-anchor="middle" font-size="9.5" font-weight="700" fill="#3a332b">SOIL</text>`;
}

export function seedPacket(left = 1) {
  return `<g transform="rotate(5)"><rect x="-13" y="-34" width="26" height="34" rx="2" fill="#e6dfcd" stroke="#b9b19c"/>
    <path d="M-13 -34 h26 v7 h-26 Z" fill="#c9c0aa"/>
    <path d="M0 -8 C-9 -13 -7 -20 0 -24 C7 -20 9 -13 0 -8 Z" fill="${left ? '#6c9a58' : '#a9a493'}"/>
    <path d="M0 -4 V-21" stroke="#44683a" stroke-width="1.2"/></g>`;
}

// Loose buds in a heap: how many you see follows how much is there.
export function buds(count, width, height, seed, size = 6) {
  const random = scatter(seed);
  let out = '';
  for (let i = 0; i < count; i += 1) {
    const layer = Math.sqrt(random());
    const x = (random() - 0.5) * width * (0.35 + 0.65 * layer);
    const y = -height * (1 - layer) * 0.9;
    const r = size * (0.75 + random() * 0.5);
    const tone = ['#6f9355', '#7da262', '#628549'][Math.floor(random() * 3)];
    out += `<ellipse cx="${x.toFixed(1)}" cy="${y.toFixed(1)}" rx="${r.toFixed(1)}" ry="${(r * 0.82).toFixed(1)}" fill="${tone}" stroke="#46613a" stroke-width="0.7"/>`
      + `<path d="M${(x - r * 0.4).toFixed(1)} ${(y - r * 0.2).toFixed(1)} l${(r * 0.5).toFixed(1)} ${(-r * 0.4).toFixed(1)}" stroke="#d08a4a" stroke-width="0.9"/>`;
  }
  return out;
}

export function jar(grams, full = 8) {
  const n = Math.min(14, Math.ceil((grams / full) * 14));
  return `<rect x="-17" y="-36" width="34" height="36" rx="5" fill="#9fb0bd" fill-opacity="0.28" stroke="#b5c4cf"/>
    <g transform="translate(0 -5)">${buds(n, 26, 20, 7, 4.6)}</g>
    <rect x="-18" y="-43" width="36" height="9" rx="2.5" fill="#7b828c" stroke="#a5adb8"/>
    <rect x="-14" y="-42" width="28" height="7" rx="1" fill="#e7dfc9"/>
    <path d="M-11 -38.5 h22" stroke="#6b6456" stroke-width="1.4" stroke-dasharray="4 1.6"/>`;
}

export function tray(grams, seed = 3) {
  const n = Math.min(34, Math.ceil(grams * 2.1));
  return `<path d="M-56 -12 L56 -12 L64 0 L-64 0 Z" fill="#59616c" stroke="#8a94a1"/>
    <path d="M-52 -10 L52 -10 L57 -3 L-57 -3 Z" fill="#3b4149"/>
    <g transform="translate(0 -7)">${buds(n, 84, 17, seed, 6.4)}</g>`;
}

export function scissors() {
  return `<g fill="none" stroke="#aeb8c4" stroke-width="2.6" stroke-linecap="round">
    <path d="M-20 -14 L8 -4 M-20 -2 L8 -12"/><circle cx="13" cy="-3" r="5"/><circle cx="13" cy="-13" r="5"/></g>`;
}

export function baggies(left) {
  return `<path d="M-20 0 V-20 L20 -20 V0 Z" fill="#6c7480" stroke="#959eab"/>
    <path d="M-14 -20 C-8 -30 8 -28 13 -20 Z" fill="#cfd8e2" fill-opacity="${left ? 0.75 : 0.12}"/>
    <text x="0" y="-7" text-anchor="middle" font-size="7.5" font-weight="700" fill="#dfe5ec">BAGGIES</text>`;
}

// A sealed bag. The label has the product and the size, never the weight:
// whether it came out light is for the customer to find out.
export function bag(product, sizeName, scale = 1, grade = '') {
  // Its grade, when the harvest has one, as a tag over the seal.
  const tag = grade ? `<rect x="-21" y="-60" width="42" height="13" rx="3" fill="#101215" stroke="#f3f1ec"/><text x="0" y="-50.2" text-anchor="middle" font-size="9.5" font-weight="800" fill="#f3f1ec">${escapeHtml(grade.toUpperCase())}</text>` : '';
  return `<g transform="scale(${scale})">
    <path d="M-23 0 C-25 -18 -24 -38 -22 -48 L22 -48 C24 -38 25 -18 23 0 Z" fill="#dfe6ee" fill-opacity="0.82" stroke="#ffffff"/>
    <rect x="-22" y="-54" width="44" height="7" rx="1.5" fill="#c4ced9"/>
    <g transform="translate(0 -29)">${buds(7, 32, 11, 11, 5)}</g>
    <rect x="-19" y="-24" width="38" height="20" rx="1.5" fill="#eee7d8" stroke="#c9bfa7" stroke-width="0.8"/>
    <text x="0" y="-15.5" text-anchor="middle" font-size="${Math.min(7.2, 64 / Math.max(1, shortName(product, 14).length)).toFixed(1)}" font-weight="700" fill="#26221c">${escapeHtml(shortName(product, 14))}</text>
    <text x="0" y="-7.5" text-anchor="middle" font-size="6.6" fill="#5b5245">${escapeHtml(capital(sizeName))}</text>${tag}</g>`;
}

export function phone(lit, time = '') {
  return `<path d="M-30 0 L-22 -25 L24 -25 L32 0 Z" fill="#17191d" stroke="${lit ? '#9fd0ff' : '#5c6470'}" stroke-width="1.6"/>
    <path d="M-25 -3 L-19 -22 L21 -22 L27 -3 Z" fill="${lit ? '#8fc6f7' : '#23282f'}"/>
    ${lit ? '<path d="M-15 -17 h30 M-17 -11 h22" stroke="#1d4668" stroke-width="2.4" stroke-linecap="round"/>'
    : `<text x="1" y="-9" text-anchor="middle" font-size="9" font-weight="600" fill="#97a0ac">${escapeHtml(time)}</text>`}`;
}

export function scale(reading, exact) {
  return `<ellipse cx="0" cy="-33" rx="38" ry="8" fill="#9aa4b0" stroke="#c5ccd6"/>
    <path d="M-44 0 L-37 -27 L37 -27 L44 0 Z" fill="#525a65" stroke="#8a94a1"/>
    <rect x="-24" y="-20" width="48" height="15" rx="2" fill="${exact ? '#cdf3b4' : '#a9c7a0'}"/>
    <text x="21" y="-8.6" text-anchor="end" font-size="12" font-weight="700" fill="#1a2417" style="font-family: var(--mono)">${reading.toFixed(1)}</text>`;
}

// The cash jar by the door. Its level is the only money display in the game.
export function cashJar(cents) {
  // Rent (160 dollars) sits about half way up, so the climb towards it shows.
  const share = 1 - Math.exp(-cents / 24000);
  const top = -6 - share * 52;
  const bills = [];
  const n = Math.max(0, Math.round(share * 9));
  const random = scatter(5);
  for (let i = 0; i < n; i += 1) {
    const y = -7 - (i / 9) * 52;
    bills.push(`<rect x="${(-17 + random() * 4).toFixed(1)}" y="${(y - 6).toFixed(1)}" width="30" height="7" rx="1.2" transform="rotate(${((random() - 0.5) * 13).toFixed(1)} 0 ${y.toFixed(1)})" fill="${i % 2 ? '#7cc48b' : '#68ad79'}" stroke="#3f7a50" stroke-width="0.8"/>`);
  }
  return `<rect x="-22" y="-66" width="44" height="66" rx="7" fill="#9fb0bd" fill-opacity="0.16"/>
    ${cents > 0 && !n ? `<rect x="-15" y="-8" width="30" height="5" fill="#68ad79"/>` : ''}
    ${bills.join('')}
    <rect x="-22" y="-66" width="44" height="66" rx="7" fill="none" stroke="#b5c4cf" stroke-width="1.6"/>
    <path d="M-15 -58 V-14" stroke="#ffffff" stroke-opacity="0.35" stroke-width="2.4" stroke-linecap="round"/>
    <rect x="-24" y="-72" width="48" height="7" rx="3" fill="none" stroke="#b5c4cf" stroke-width="1.6"/>
    <g data-level="${top.toFixed(0)}"></g>`;
}

export function clock(minute) {
  const m = ((minute % 720) + 720) % 720;
  const hourAngle = (m / 720) * 360;
  const minuteAngle = ((m % 60) / 60) * 360;
  let marks = '';
  for (let i = 0; i < 12; i += 1) marks += `<path d="M0 -27 V${i % 3 ? -24.5 : -22}" stroke="#d5dae1" stroke-width="${i % 3 ? 1 : 2}" transform="rotate(${i * 30})"/>`;
  return `<circle r="32" fill="#20242a" stroke="#8a94a1" stroke-width="3"/>${marks}
    <path d="M0 3 V-15" stroke="#f3f1ec" stroke-width="3.6" stroke-linecap="round" transform="rotate(${hourAngle.toFixed(1)})"/>
    <path d="M0 4 V-23" stroke="#f3f1ec" stroke-width="2" stroke-linecap="round" transform="rotate(${minuteAngle.toFixed(1)})"/>
    <circle r="2.4" fill="#f2b134"/>`;
}

// The three regulars, as gray boxes with one thing each that is theirs: a
// windbreaker and a grocery bag, a hoodie, a long coat and a watch. All adults.
const PEOPLE = {
  Lenny: () => `<path d="M-46 320 C-50 170 -44 92 -28 78 L28 78 C44 92 50 170 46 320 Z" fill="#5d6d63" stroke="#8ba091"/>
    <path d="M0 78 V320" stroke="#8ba091" stroke-width="2" stroke-dasharray="6 3"/>
    <path d="M-28 78 C-14 90 14 90 28 78 L20 70 L-20 70 Z" fill="#6f8176"/>
    <ellipse cx="0" cy="38" rx="25" ry="31" fill="#b59a84"/>
    <path d="M-25 32 C-27 22 -24 14 -18 12 M25 32 C27 22 24 14 18 12" stroke="#d4d4d0" stroke-width="7" fill="none" stroke-linecap="round"/>
    <path d="M-13 54 C-6 47 6 47 13 54" stroke="#d4d4d0" stroke-width="5" fill="none" stroke-linecap="round"/>
    <path d="M-11 36 h5 M6 36 h5" stroke="#3b2f27" stroke-width="3" stroke-linecap="round"/>
    <path d="M-9 60 C-3 63 3 63 9 60" stroke="#7a5e4d" stroke-width="2" fill="none"/>
    <path d="M-40 168 L-8 168 L-10 232 L-42 232 Z" fill="#c9bba0" stroke="#a39475"/><path d="M-33 168 C-32 154 -16 154 -15 168" fill="none" stroke="#a39475" stroke-width="3"/>`,
  Kai: () => `<path d="M-44 320 C-48 180 -42 104 -26 88 L26 88 C42 104 48 180 44 320 Z" fill="#54607a" stroke="#8291b3"/>
    <path d="M-31 88 C-38 44 -28 6 0 4 C28 6 38 44 31 88 C16 100 -16 100 -31 88 Z" fill="#48536b" stroke="#8291b3"/>
    <ellipse cx="0" cy="46" rx="21" ry="29" fill="#9c7a61"/>
    <path d="M-20 34 C-12 22 12 20 20 34 C14 14 -14 14 -20 34 Z" fill="#2e2620"/>
    <path d="M-10 44 h5 M5 44 h5" stroke="#241b16" stroke-width="3" stroke-linecap="round"/>
    <path d="M-8 60 C-3 66 4 66 9 59" stroke="#5e4334" stroke-width="2.2" fill="none"/>
    <path d="M-9 98 V136 M9 98 V130" stroke="#c4cde0" stroke-width="2.4" stroke-linecap="round"/>
    <rect x="-20" y="150" width="22" height="15" fill="none" stroke="#6d7b9c" stroke-dasharray="3 3"/>`,
  Nadia: () => `<path d="M-42 320 C-44 190 -38 104 -24 88 L24 88 C38 104 44 190 42 320 Z" fill="#4c454f" stroke="#83788a"/>
    <path d="M-16 88 L0 150 L16 88 Z" fill="#d8d3da"/><path d="M-24 88 L-6 158 M24 88 L6 158" stroke="#83788a" stroke-width="3"/>
    <path d="M-26 52 C-32 4 32 4 26 52 L27 74 C20 84 16 60 16 44 L-16 44 C-16 60 -20 84 -27 74 Z" fill="#2b2426"/>
    <ellipse cx="0" cy="46" rx="20" ry="28" fill="#a7836b"/>
    <path d="M-20 38 C-14 18 14 18 20 38 C10 28 -10 28 -20 38 Z" fill="#2b2426"/>
    <path d="M-11 44 h6 M5 44 h6" stroke="#241b16" stroke-width="2.6" stroke-linecap="round"/>
    <path d="M-7 62 h14" stroke="#6b4a3b" stroke-width="2.2" stroke-linecap="round"/>
    <path d="M-36 176 C-22 168 -8 170 4 178" stroke="#a7836b" stroke-width="10" fill="none" stroke-linecap="round"/>
    <rect x="-16" y="165" width="12" height="12" rx="3" fill="#cfd6df" stroke="#7c8794"/>`,
};

export function person(name) {
  return (PEOPLE[name] || PEOPLE.Lenny)();
}
