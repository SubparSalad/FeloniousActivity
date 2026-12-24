// The drying line, by hand: clip branches up with room between them, bend a stem
// to find out how dry it is, weigh one against its tag, and take it down into the
// tray. Each of the four has two ways to do it, so a tester can say which feels
// best. The page plays the hands; the core only hears clip, weigh and down.
//
// How dry a branch is shows only in how it hangs, its colour, how it moves and
// what it sounds like. Never a bar or a number.

import { scale as scaleArt, tray as trayArt } from './art.js';

export const VARIANTS = {
  hang: { title: 'Hanging a branch', options: [
    { key: 'carry', name: 'Carry it to the line and let go', pick: true },
    { key: 'peg', name: 'Hold the line to squeeze a peg open' },
  ] },
  bend: { title: 'Bending a stem', options: [
    { key: 'middle', name: 'Bend it in the middle', pick: true },
    { key: 'tip', name: 'Pull the tip and let it spring' },
  ] },
  weigh: { title: 'Weighing a branch', options: [
    { key: 'pan', name: 'Set it on the scale', pick: true },
    { key: 'beam', name: 'Slide a weight till it balances' },
  ] },
  down: { title: 'Taking one down', options: [
    { key: 'tug', name: 'Tug it until the peg lets go', pick: true },
    { key: 'lift', name: 'Lift it off and lay it in the tray' },
  ] },
};

const MODES = [['hang', 'Hang'], ['bend', 'Bend'], ['weigh', 'Weigh'], ['down', 'Take down']];
const HELP = {
  'hang.carry': 'Drag a branch up. Leave gaps between.',
  'hang.peg': 'Hold the line, slide, let go to clip.',
  'bend.middle': 'Press the stem and bend it.',
  'bend.tip': 'Pull the tip, then let go.',
  'weigh.pan': 'Drag a branch onto the scale.',
  'weigh.beam': 'Hook one on, slide the weight level.',
  'down.tug': 'Pull a branch down till it comes off.',
  'down.lift': 'Lift one off, lay it in the tray.',
};
const TAKEN = {
  bends: 'In the tray. Still bendy',
  creaks: 'In the tray. A bit soft yet',
  snaps: 'In the tray, crisp',
  crumbles: 'In the tray. It shed crumbs',
};

const LIFT = 22;          // a carried branch's clip sits this far above the finger, so you can see it
const UNCLIP = 16;        // how far a peg holds on before a carried branch comes free
const TUG = 76;           // how far down a tugged branch comes before the peg lets go
const SQUEEZE_MS = 300;   // how long a peg takes to open
const MOST_GRAMS = 20;    // the end of the balance's arm

const clamp = (x, low = 0, high = 1) => Math.max(low, Math.min(high, x));
const f = (n) => n.toFixed(1);
const HUNG = (b) => b?.place === 'line' || b?.place === 'lamp';

// Fresh green, then olive, then the brown of a branch left too long.
const TONES = {
  leaf: [[0, 100, 158, 68], [0.4, 116, 142, 66], [0.6, 134, 126, 70], [1, 148, 106, 64]],
  bud: [[0, 136, 180, 94], [0.4, 130, 154, 86], [0.6, 144, 138, 86], [1, 156, 120, 74]],
  stem: [[0, 128, 162, 86], [0.4, 140, 134, 76], [0.6, 160, 134, 88], [1, 164, 122, 84]],
};

function tone(kind, dry, light = 1) {
  const stops = TONES[kind];
  let i = 1;
  while (i < stops.length - 1 && dry > stops[i][0]) i += 1;
  const [from, ...a] = stops[i - 1];
  const [to, ...b] = stops[i];
  const t = clamp((dry - from) / (to - from));
  return `rgb(${a.map((c, n) => Math.round((c + (b[n] - c) * t) * light)).join(',')})`;
}

// The same scatter every time, so buds don't jump about between two draws.
function scatter(seed) {
  let n = (Math.imul(seed, 2654435761) >>> 0) || 1;
  return () => {
    n = (Math.imul(n, 1664525) + 1013904223) >>> 0;
    return n / 4294967296;
  };
}

function cluster(random, cx, cy, rx, ry, count, r, fill, edge) {
  let out = '';
  for (let i = 0; i < count; i += 1) {
    const a = random() * Math.PI * 2;
    const d = Math.sqrt(random());
    const x = cx + Math.cos(a) * rx * d;
    const y = cy + Math.sin(a) * ry * d;
    const size = r * (0.75 + random() * 0.45);
    out += `<ellipse cx="${f(x)}" cy="${f(y)}" rx="${f(size)}" ry="${f(size * 1.12)}" fill="${fill}" stroke="${edge}" stroke-width="0.7"/>`;
    if (i % 2 === 0) out += `<path d="M${f(x - size * 0.3)} ${f(y - size * 0.3)} q${f(size * 0.6)} ${f(size * 0.2)} ${f(size * 0.4)} ${f(size)}" fill="none" stroke="#d08a4a" stroke-width="0.9"/>`;
  }
  return out;
}

// A leaf with a toothed edge, its stalk at (0, 0), pointing down.
function leafPath(length, wide) {
  const at = (x, y) => `${f(x * wide)} ${f(y * length)}`;
  return `M0 0 Q${at(1, 0.22)} ${at(0.7, 0.44)} L${at(1, 0.55)} L${at(0.45, 0.63)} L${at(0.6, 0.75)} L${at(0, 1)} L${at(-0.6, 0.75)} L${at(-0.45, 0.63)} L${at(-1, 0.55)} L${at(-0.7, 0.44)} Q${at(-1, 0.22)} 0 0 Z`;
}

// Several leaflets from one stalk, the middle one longest, pointing down.
function fan(length, spread, leaflets, fill, edge) {
  const half = (leaflets - 1) / 2;
  let out = '';
  for (let i = 0; i < leaflets; i += 1) {
    const off = i - half;
    out += `<path transform="rotate(${f(off * spread)})" d="${leafPath(length * (1 - Math.abs(off) * (leaflets > 3 ? 0.22 : 0.32)), length * 0.13)}" fill="${fill}" stroke="${edge}" stroke-width="0.8"/>`;
  }
  return out;
}

// A branch hung upside down from (0, 0). Wet, its leaves stand out; drying,
// they hang limp; past that they curl up and go brown.
function branchArt(b, long, wide, dark = false) {
  const random = scatter(b.id * 97 + 5);
  const light = dark ? 0.55 : 1;
  const limp = clamp(b.dryness / 0.6);
  const curl = clamp((b.dryness - 0.5) / 0.5);
  const leaf = tone('leaf', b.dryness, light);
  const bud = tone('bud', b.dryness, light);
  const stem = tone('stem', b.dryness, light);
  const edge = tone('leaf', b.dryness, light * 0.6);
  const thick = Math.max(2.5, wide * 0.09);
  const size = wide * 0.115 * b.fat * (1 - 0.14 * limp);
  let out = `<path d="M0 0 C${f(wide * 0.09)} ${f(long * 0.3)} ${f(-wide * 0.08)} ${f(long * 0.6)} 0 ${f(long * 0.9)}" fill="none" stroke="${stem}" stroke-width="${f(thick)}" stroke-linecap="round"/>`;
  [0.12, 0.28, 0.46, 0.62].forEach((t, i) => {
    const side = i % 2 ? 1 : -1;
    const angle = 70 - 46 * limp - 6 * curl + random() * 6;
    const length = wide * (0.54 - 0.05 * limp - 0.1 * curl);
    out += `<g transform="translate(0 ${f(long * t)}) rotate(${f(-side * angle)})">${fan(length, 34 - 20 * limp - 6 * curl, 3, leaf, edge)}</g>`;
  });
  [0.22, 0.4, 0.55].forEach((t, i) => {
    const side = i % 2 ? -1 : 1;
    const x = side * wide * (0.29 - 0.08 * limp);
    const y = long * t + wide * (0.2 + 0.18 * limp);
    out += `<path d="M0 ${f(long * t)} Q${f(x * 0.8)} ${f(long * t + 2)} ${f(x)} ${f(y)}" fill="none" stroke="${stem}" stroke-width="${f(thick * 0.55)}" stroke-linecap="round"/>`;
    out += cluster(random, x, y + size * 0.6, size * 0.6, size * 1.1, 4, size * 0.8, bud, edge);
  });
  out += cluster(random, 0, long * 0.7, wide * 0.2 * b.fat * (1 - 0.2 * limp), long * 0.09, 7, size, bud, edge);
  out += cluster(random, 0, long * 0.85, wide * 0.13 * b.fat * (1 - 0.2 * limp), long * 0.08, 6, size, bud, edge);
  out += cluster(random, 0, long * 0.95, wide * 0.05, long * 0.025, 2, size * 0.8, bud, edge);
  if (b.moldy) {
    for (let i = 0; i < 26; i += 1) {
      out += `<circle cx="${f((random() - 0.5) * wide * 0.6)}" cy="${f(long * (0.5 + random() * 0.4))}" r="${f(1 + random() * 2.4)}" fill="#c9ccc4" fill-opacity="${f(0.45 + random() * 0.45)}"/>`;
    }
  }
  return out;
}

// A clothes peg holding the line at (0, 0), with the paper tag once it has one.
function pegArt(open = 0, tagged = false) {
  const jaw = (x, turn) => `<rect x="${x}" y="-13" width="5" height="21" rx="1.8" fill="#c7a472" stroke="#7d6440" stroke-width="0.8" transform="rotate(${f(turn)} ${x + 2.5} -5)"/>`;
  const tag = tagged ? '<g transform="translate(5 1) rotate(-14)"><path d="M0 0 L3 4" stroke="#aeb8c4"/><rect x="0" y="4" width="11" height="14" rx="1.5" fill="#eee7d8" stroke="#8b8270" stroke-width="0.7"/><path d="M2.5 9 h6 M2.5 13 h6" stroke="#6b6456" stroke-width="1"/></g>' : '';
  return `${jaw(-5.5, open * 18)}${jaw(0.5, -open * 18)}<circle cy="-5" r="2.4" fill="#aeb8c4"/>${tag}`;
}

// Two branches too close: their leaves knot together and stay damp.
function tangleArt(long, wide, seed) {
  const random = scatter(seed);
  let out = `<ellipse rx="${f(wide * 0.36)}" ry="${f(long * 0.24)}" fill="#0e130b" fill-opacity="0.42"/>`;
  // Leaves and side shoots from each branch reaching right across into the other.
  for (let i = 0; i < 9; i += 1) {
    const side = i % 2 ? 1 : -1;
    const y = long * (-0.24 + i * 0.055 + random() * 0.05);
    const from = -side * wide * (0.26 + random() * 0.14);
    out += `<path d="M${f(from)} ${f(y - 4)} Q0 ${f(y - 8 + random() * 16)} ${f(-from * random())} ${f(y + 6)}" fill="none" stroke="#4a5c30" stroke-width="1.8" stroke-linecap="round"/>`;
    out += `<g transform="translate(${f(from * 0.6)} ${f(y)}) rotate(${f(-side * (45 + random() * 90))})">${fan(wide * (0.36 + random() * 0.24), 22 + random() * 22, 3, i % 3 ? '#2a3b20' : '#425a2f', '#6b7c3c')}</g>`;
  }
  return out;
}

// Most frames change nothing but where things are, so only new drawings are parsed.
function put(el, html) {
  if (el.drawn === html) return;
  el.drawn = html;
  el.innerHTML = html;
}

function spring(s, target, hz, ratio, dt) {
  const w = Math.PI * 2 * hz;
  s.v += (-w * w * (s.x - target) - 2 * ratio * w * s.v) * dt;
  s.x += s.v * dt;
}

export function createLine(game) {
  const root = document.createElement('div');
  root.className = 'screen dryline'; // not .line: style.css gives that one to speech
  root.innerHTML = `
    <div class="screen-head"><h2>Drying line</h2><button class="btn quiet" type="button" data-act="back" hidden>Back</button></div>
    <p class="line-help"></p>
    <div class="line-stage">
      <svg class="line-room" aria-hidden="true">
        <defs><radialGradient id="line-glow"><stop offset="0" stop-color="#ffd27a" stop-opacity="0.3"/><stop offset="1" stop-color="#ffd27a" stop-opacity="0"/></radialGradient></defs>
        <g data-at="back"></g>
        <path data-at="wire-line" class="line-wire"/><path data-at="wire-lamp" class="line-wire"/>
        <g data-at="hung"></g><g data-at="tangle"></g><g data-at="basket"></g><g data-at="front"></g>
        <g data-at="gear"></g><g data-at="pan"></g><g data-at="fall"></g><g data-at="held"></g><g data-at="dust"></g>
      </svg>
      <svg class="line-close" aria-hidden="true" hidden><g data-at="twig"></g><g data-at="bits"></g></svg>
      <div class="line-pick" hidden></div>
      <p class="line-word" role="status"></p>
    </div>
    <div class="line-modes">${MODES.map(([key, name]) => `<button class="btn" data-mode="${key}" aria-pressed="false">${name}</button>`).join('')}</div>`;
  const at = (name) => root.querySelector(`[data-at="${name}"]`);
  const stage = root.querySelector('.line-stage');
  const room = root.querySelector('.line-room');
  const close = root.querySelector('.line-close');
  const pick = root.querySelector('.line-pick');
  const word = root.querySelector('.line-word');
  const reduced = window.matchMedia('(prefers-reduced-motion: reduce)');
  const calm = () => reduced.matches || document.documentElement.classList.contains('calm');

  const way = Object.fromEntries(Object.entries(VARIANTS).map(([action, v]) => [action, v.options.find((o) => o.pick).key]));
  let mode = 'hang';
  let view = null;
  let geo = null;
  let open = false;
  let raf = 0;
  let last = 0;
  let time = 0;
  let pointer = null;
  let gesture = null;
  let quiet = 0;
  const recs = new Map();   // how each branch moves, and its drawing
  let held = null;          // the branch in your hand
  let pegging = null;       // a peg being squeezed open on a rail
  let next = null;          // the basket branch that peg will take
  let preview = new Set();  // branches that would touch if you let go now
  let onPan = null;         // the branch on the scale
  let onHook = null;        // the branch on the balance
  let rider = 0;            // where the balance's weight sits, in grams
  let level = false;
  let press = 0;            // your finger pushing the scale's pan
  const pan = { x: 0, v: 0 };
  const read = { x: 0, v: 0 };
  const beam = { x: 0, v: 0 };
  const trayDip = { x: 0, v: 0 };
  let falls = [];           // branches on their way into the tray
  let dust = [];            // crumbs in the room
  let bits = [];            // splinters and crumbs in the close-up
  let chosen = null;        // the branch in the close-up
  let twig = null;
  let trayKey = '';
  let pickKey = '';
  let tangleKey = '';
  const log = [];           // what was last heard and felt, for the test
  let heard = 0;            // and how much altogether
  let ticked = 0;           // when the scale last clicked over

  function fx(sound, buzz) {
    if (sound) { game.sound(sound); log.push(sound); heard += 1; }
    if (buzz) { game.buzz(buzz); log.push(`buzz:${buzz}`); heard += 1; }
    if (log.length > 60) log.splice(0, log.length - 60);
  }

  function say(text) {
    word.textContent = text;
    word.classList.add('on');
    clearTimeout(quiet);
    quiet = setTimeout(() => word.classList.remove('on'), 1900);
  }

  const branchOf = (id) => view.line.branches.find((b) => b.id === id);
  const rustle = (b) => (b.stem === 'snaps' || b.stem === 'crumbles' ? 'Crackle' : 'Rustle');

  // A quick slide from where a branch was to where it belongs now. then() runs on
  // the frame it gets there, so what you hear and feel lands with what you see.
  function glide(r, from, then) {
    if (calm()) { r.tween = null; then?.(); return; }
    r.tween = { x: from.x, y: from.y, turn: r.angle, t: 0, then };
  }

  function rec(id) {
    if (!recs.has(id)) {
      const g = document.createElementNS('http://www.w3.org/2000/svg', 'g');
      g.dataset.branchArt = id;
      recs.set(id, { g, key: '', swing: { x: 0, v: 0 }, bob: { x: 0, v: 0 }, pull: null, tween: null, x: 0, y: 0, angle: 0 });
    }
    return recs.get(id);
  }

  // ---------- Where things are ----------

  function layout() {
    const w = stage.clientWidth;
    const h = stage.clientHeight;
    if (!w || !h || !view) return;
    const x0 = 24;
    const x1 = w - 24;
    const gap = ((x1 - x0) * view.line.apart) / 1000; // closer than this and they touch
    const long = Math.min(gap * 3.1, h * 0.255);
    const between = Math.max(40, h * 0.08);
    const top = Math.max(30, h * 0.085);
    const spare = Math.max(0, h - top - long * 2 - between - 170);
    const lineY = top + spare * 0.25;
    const lampY = lineY + long + between + spare * 0.35;
    geo = { w, h, x0, x1, gap, wide: gap * 0.94, long, lineY, lampY, zone: lampY + long + 10 };
    room.setAttribute('viewBox', `0 0 ${w} ${h}`);
    close.setAttribute('viewBox', `0 0 ${w} ${h}`);
    word.style.top = mode === 'bend' ? `${h - 34}px` : `${geo.zone - 16}px`;
    trayKey = '';
    tangleKey = '';
    drawBack();
  }

  const railY = (rail) => (rail === 'lamp' ? geo.lampY : geo.lineY);
  const xOf = (spot) => geo.x0 + (spot / 1000) * (geo.x1 - geo.x0);
  const atOf = (x) => Math.round(clamp((x - geo.x0) / (geo.x1 - geo.x0)) * 1000);
  const sag = (x) => 24 * (x / geo.w) * (1 - x / geo.w);

  // The rail a clip at this height would go on, or none.
  function railFor(y) {
    if (y > geo.lampY + geo.long * 0.55) return null; // well below the lamp's rail: the bench
    return y < (geo.lineY + geo.lampY) / 2 ? 'line' : 'lamp';
  }

  function hungPoint(b) {
    const r = rec(b.id);
    const x = xOf(b.at);
    return { x: x + (r.pull?.dx || 0), y: railY(b.place) + sag(x) + b.grams * 0.4 + r.bob.x + (r.pull?.dy || 0) };
  }

  function basketSpot(index, count) {
    const slot = Math.min(Math.max(52, geo.wide * 1.2), (geo.w - 20) / Math.max(1, count)); // two harvests fit too
    const tall = Math.min(geo.long * 0.8, geo.h - geo.zone - 26);
    const top = geo.h - Math.max(36, (geo.h - geo.zone) * 0.36);
    return { x: geo.w / 2 + (index - (count - 1) / 2) * slot, y: top - tall * 0.64, tall, top, slot };
  }

  function panSpot() {
    const s = Math.min(2.2, (geo.w * 0.52) / 88, (geo.h - geo.zone - 4) / 52);
    const base = geo.h - 5;
    return { x: geo.w * 0.39, base, s, y: base - 33 * s };
  }

  function beamSpot() {
    const fx0 = geo.w * 0.3;
    const fy = geo.zone + 22;
    return { x: fx0, y: fy, hook: Math.max(geo.wide / 2 + 8, geo.w * 0.1), r0: fx0 + 26, r1: geo.w - 22, tall: Math.min(geo.long * 0.65, geo.h - fy - 32) };
  }

  const riderX = (grams) => { const s = beamSpot(); return s.r0 + (grams / MOST_GRAMS) * (s.r1 - s.r0); };

  function traySpot() {
    const s = Math.min(2.2, (geo.w * 0.74) / 128, (geo.h - geo.zone) / 44);
    const base = geo.h - 6;
    return { x: geo.w / 2, base, s, y: base - 12 * s };
  }

  // ---------- Drawing ----------

  function drawBack() {
    const { w, h, lineY, lampY, long, zone } = geo;
    const post = (y) => `<circle cx="3" cy="${f(y)}" r="4" fill="#6f7784"/><circle cx="${w - 3}" cy="${f(y)}" r="4" fill="#6f7784"/>`;
    put(at('back'), `
      <ellipse cx="${w / 2}" cy="${f(lampY + long * 0.3)}" rx="${f(w * 0.66)}" ry="${f(long * 0.9)}" fill="url(#line-glow)"/>
      <rect x="0" y="${f(zone + 2)}" width="${w}" height="${f(h - zone)}" fill="#30343b"/>
      <path d="M0 ${f(zone + 2)} H${w}" stroke="#464c56" stroke-width="3"/>
      ${post(lineY)}${post(lampY)}
      <text x="10" y="${f(lineY - 15)}" class="line-label">The line</text>
      <g transform="translate(16 ${f(lampY - 18)})"><circle r="4.5" fill="#f2b134"/><path d="M-9 0 h-3 M9 0 h3 M0 -9 v-3 M-6 -6 l-2 -2 M6 -6 l2 -2" stroke="#f2b134" stroke-width="1.6"/></g>
      <text x="32" y="${f(lampY - 14)}" class="line-label">By the lamp</text>`);
  }

  function whereIs(b) {
    if (b.place === 'tray') return 'gone';
    if (held?.id === b.id) return 'held';
    if (pegging?.id === b.id) return 'pegged';
    if (onPan?.id === b.id) return 'pan';
    if (onHook?.id === b.id) return 'hook';
    if (b.place === 'basket') return mode === 'hang' ? 'basket' : 'away';
    return 'hung';
  }

  function paint(r, b, long, dark) {
    const key = [Math.round(b.dryness * 24), b.moldy, dark, long | 0, geo.wide | 0, !!b.tag, b.place === 'basket'].join();
    if (key === r.key) return;
    r.key = key;
    // Before it goes up, a branch has only its cut end; the peg comes with hanging.
    r.g.innerHTML = branchArt(b, long, geo.wide, dark) + (b.place === 'basket' ? '' : pegArt(0, !!b.tag));
  }

  function drawBranches() {
    for (const [id, r] of recs) if (!branchOf(id)) { r.g.remove(); recs.delete(id); } // jarred, or sold
    const waiting = view.line.branches.filter((b) => b.place === 'basket');
    for (const b of view.line.branches) {
      const r = rec(b.id);
      const where = whereIs(b);
      if (where === 'gone' || where === 'away' || where === 'pegged') { r.g.remove(); continue; }
      let layer = 'hung';
      let long = geo.long;
      let x = 0;
      let y = 0;
      let angle = clamp(r.swing.x, -55, 55);
      let size = 1;
      if (where === 'hung') {
        ({ x, y } = hungPoint(b));
        if (!calm()) angle += Math.sin(time * 1.3 + b.id * 2.1) * 0.9;
      } else if (where === 'basket') {
        const spot = basketSpot(waiting.indexOf(b), waiting.length);
        layer = 'basket';
        long = spot.tall;
        ({ x, y } = spot);
        angle = angle * 0.3 + (waiting.indexOf(b) - (waiting.length - 1) / 2) * 4;
      } else if (where === 'held') {
        layer = 'held';
        ({ x, y } = held);
      } else if (where === 'pan') {
        const spot = panSpot();
        layer = 'pan';
        size = Math.min(1, (76 * spot.s) / geo.long);
        x = spot.x - (geo.long * size) / 2;
        y = spot.y + pan.x - geo.wide * size * 0.28;
        angle = -90;
      } else {
        const spot = beamSpot();
        const rad = (beam.x * Math.PI) / 180;
        layer = 'held';
        long = spot.tall;
        x = spot.x + (spot.hook - spot.x) * Math.cos(rad);
        y = spot.y + (spot.hook - spot.x) * Math.sin(rad) + 12;
      }
      paint(r, b, long, preview.has(b.id) || (where === 'hung' && b.touching.length > 0));
      if (r.tween) {
        const t = 1 - (1 - clamp(r.tween.t)) ** 3;
        x = r.tween.x + (x - r.tween.x) * t;
        y = r.tween.y + (y - r.tween.y) * t;
        angle = r.tween.turn + (angle - r.tween.turn) * t;
      }
      r.x = x;
      r.y = y;
      r.angle = angle;
      const parent = at(layer);
      if (r.g.parentNode !== parent) parent.appendChild(r.g);
      r.g.setAttribute('transform', `translate(${f(x)} ${f(y)}) rotate(${f(angle)}) scale(${size.toFixed(3)})`);
    }
  }

  function drawWires() {
    for (const rail of ['line', 'lamp']) {
      const points = view.line.branches.filter((b) => b.place === rail && whereIs(b) === 'hung').map(hungPoint);
      if (pegging?.rail === rail) points.push({ x: pegging.x, y: railY(rail) + sag(pegging.x) + 5 });
      points.sort((a, b) => a.x - b.x);
      const y = railY(rail);
      const path = at(`wire-${rail}`);
      path.setAttribute('d', `M0 ${f(y)} ${points.map((p) => `L${f(p.x)} ${f(p.y - 5)}`).join(' ')} L${geo.w} ${f(y)}`);
      const aim = held && mode === 'hang' ? railFor(held.y) : pegging?.rail;
      path.classList.toggle('aim', aim === rail);
    }
  }

  function drawTangles() {
    const hung = view.line.branches.filter((b) => HUNG(b) && whereIs(b) === 'hung').sort((a, b) => a.at - b.at);
    const pairs = [];
    hung.forEach((a, i) => hung.slice(i + 1).forEach((b) => { if (a.touching.includes(b.id)) pairs.push([a, b]); }));
    const key = pairs.map(([a, b]) => `${a.id}-${b.id}`).join() + geo.long;
    const layer = at('tangle');
    if (key !== tangleKey) {
      tangleKey = key;
      layer.innerHTML = pairs.map(([a, b]) => `<g>${tangleArt(geo.long, geo.wide, a.id * 13 + b.id)}</g>`).join('');
    }
    pairs.forEach(([a, b], i) => {
      const p = hungPoint(a);
      const q = hungPoint(b);
      const swing = (rec(a.id).swing.x + rec(b.id).swing.x) / 2;
      layer.children[i].setAttribute('transform', `translate(${f((p.x + q.x) / 2 - swing * 0.6)} ${f((p.y + q.y) / 2 + geo.long * 0.5)})`);
    });
  }

  function drawBasket() {
    const layer = at('front');
    if (mode !== 'hang') { put(layer, ''); return; }
    const waiting = view.line.branches.filter((b) => b.place === 'basket');
    const { slot, top } = basketSpot(0, 1);
    const half = (Math.max(2, waiting.length) * slot) / 2 + 8;
    const x = geo.w / 2;
    const low = geo.h - 4;
    let weave = '';
    for (let i = -half + 10; i < half - 6; i += 13) weave += `M${f(x + i)} ${f(top + 7)} L${f(x + i * 0.9)} ${f(low - 3)} `;
    let mark = '';
    if (way.hang === 'peg' && waiting.length) {
      const index = Math.max(0, waiting.findIndex((b) => b.id === next));
      mark = `<path d="M${f(basketSpot(index, waiting.length).x - 7)} ${f(top - 4)} h14 l-7 8 Z" fill="#f2b134"/>`;
    }
    put(layer, `<path d="M${f(x - half)} ${f(top)} L${f(x + half)} ${f(top)} L${f(x + half * 0.88)} ${f(low)} L${f(x - half * 0.88)} ${f(low)} Z" fill="#6e5a41" stroke="#a48a66" stroke-width="1.5"/>
      <path d="${weave}" stroke="#4f402e" stroke-width="3"/>
      <path d="M${f(x - half)} ${f(top)} H${f(x + half)}" stroke="#a48a66" stroke-width="6" stroke-linecap="round"/>
      ${waiting.length ? '' : `<text x="${x}" y="${f((top + low) / 2 + 5)}" text-anchor="middle" class="line-label strong">Basket is empty</text>`}${mark}`);
  }

  function tagCard(b, x, y) {
    const hours = view.clock.hour - (b.tag?.hour ?? view.clock.hour);
    return `<g transform="translate(${f(x)} ${f(y)}) rotate(3)">
      <path d="M0 12 L12 0 H84 V64 H12 L0 52 Z" fill="#eee7d8" stroke="#8b8270"/><circle cx="6.5" cy="32" r="3" fill="#30343b"/>
      <text x="47" y="17" text-anchor="middle" class="line-ink small">Tag says</text>
      <text x="49" y="40" text-anchor="middle" class="line-ink big">${b.tag ? `${b.tag.grams.toFixed(1)} g` : '…'}</text>
      <text x="49" y="57" text-anchor="middle" class="line-ink small">${hours ? `${hours} h ago` : 'just now'}</text></g>`;
  }

  function drawPan(layer) {
    const spot = panSpot();
    const b = onPan && branchOf(onPan.id);
    const shown = onPan?.settled ? b?.grams ?? 0 : Math.max(0, read.x);
    const art = scaleArt(shown, !!onPan?.settled);
    const plate = (art.match(/<ellipse[^>]*\/>/) || [''])[0];
    const aim = held ? '<ellipse cx="0" cy="-33" rx="42" ry="11" fill="none" stroke="#f2b134" stroke-dasharray="4 3"/>' : '';
    put(layer, `<g transform="translate(${f(spot.x)} ${f(spot.base)}) scale(${spot.s.toFixed(3)})">${art.replace(plate, '')}<g transform="translate(0 ${f(pan.x / spot.s)})">${plate}</g>${aim}</g>
      ${b ? tagCard(b, Math.min(geo.w - 90, spot.x + 42 * spot.s + 8), geo.h - 76) : ''}`);
  }

  function drawBeam(layer) {
    const s = beamSpot();
    const b = onHook && branchOf(onHook.id);
    const x = riderX(rider);
    let notches = '';
    for (let g = 0; g <= MOST_GRAMS; g += 1) notches += `M${f(riderX(g))} ${f(s.y - 5)} v${g % 5 ? 4 : 9} `;
    const flag = b?.tag ? `<g transform="translate(${f(riderX(b.tag.grams))} ${f(s.y - 6)})"><path d="M0 0 V-16 H22 L18 -11 L22 -6 H0" fill="#eee7d8" stroke="#8b8270"/><text x="10" y="-8" text-anchor="middle" class="line-ink tiny">tag</text></g>` : '';
    const aim = held ? `<circle cx="${f(s.hook)}" cy="${f(s.y + 30)}" r="24" fill="none" stroke="#f2b134" stroke-width="2" stroke-dasharray="4 4"/>` : '';
    put(layer, `${aim}
      <path d="M${f(s.x - 20)} ${geo.h - 4} L${f(s.x)} ${f(s.y + 4)} L${f(s.x + 20)} ${geo.h - 4} Z" fill="#525a65" stroke="#8a94a1"/>
      <g transform="rotate(${beam.x.toFixed(2)} ${f(s.x)} ${f(s.y)})">
        <rect x="${f(s.hook - 8)}" y="${f(s.y - 5)}" width="${f(s.r1 - s.hook + 20)}" height="10" rx="5" fill="#9aa4b0" stroke="#c5ccd6"/>
        <path d="${notches}" stroke="#2d3238" stroke-width="1.4"/>
        <path d="M${f(s.hook)} ${f(s.y + 4)} v5 a4 4 0 1 1 -6 0" fill="none" stroke="#c5ccd6" stroke-width="2.4" stroke-linecap="round"/>
        ${flag}
        <g transform="translate(${f(x)} ${f(s.y)})"><path d="M-6 -6 H6 V6 H12 L15 32 H-15 L-12 6 H-6 Z" fill="#c9a24a" stroke="#f0d68a"/><path d="M-6 14 H6 M-7 20 H7 M-8 26 H8" stroke="#7d6530" stroke-width="2"/></g>
      </g>
      <circle cx="${f(s.x)}" cy="${f(s.y)}" r="5" fill="#f3f1ec"/>
      <text x="${geo.w - 12}" y="${f(Math.min(geo.h - 26, s.y + 58))}" text-anchor="end" class="line-read${level ? ' level' : ''}">${rider.toFixed(1)} g</text>
      <text x="${geo.w - 12}" y="${f(Math.min(geo.h - 8, s.y + 78))}" text-anchor="end" class="line-label">${!b ? 'nothing on the hook' : b.tag ? `tag says ${b.tag.grams.toFixed(1)} g` : 'no tag yet'}</text>`);
  }

  function drawGear() {
    const layer = at('gear');
    if (mode === 'weigh') {
      trayKey = '';
      if (way.weigh === 'pan') drawPan(layer); else drawBeam(layer);
      return;
    }
    if (mode !== 'down' && !falls.length) { put(layer, ''); trayKey = ''; return; }
    const spot = traySpot();
    const grams = Math.max(0, view.tray.grams - falls.reduce((sum, fall) => sum + fall.grams, 0));
    const key = `${grams.toFixed(1)}:${!!held}:${spot.s}`;
    if (key !== trayKey) {
      trayKey = key;
      const aim = held ? '<rect x="-68" y="-40" width="136" height="44" rx="8" fill="none" stroke="#f2b134" stroke-dasharray="5 4"/>' : '';
      put(layer, `<g>${trayArt(grams)}${aim}</g>`);
    }
    layer.firstElementChild?.setAttribute('transform', `translate(${f(spot.x)} ${f(spot.base + trayDip.x)}) scale(${spot.s.toFixed(3)})`);
  }

  // The ghost under a peg that's being squeezed, and the peg itself, drawn big
  // enough to show round your finger.
  function drawPegging() {
    let ghost = at('held').querySelector('[data-ghost]');
    if (!pegging) { ghost?.remove(); return; }
    const open01 = clamp((performance.now() - pegging.began) / SQUEEZE_MS);
    if (!ghost) {
      ghost = document.createElementNS('http://www.w3.org/2000/svg', 'g');
      ghost.dataset.ghost = '';
      at('held').appendChild(ghost);
      ghost.innerHTML = `<g>${branchArt(branchOf(pegging.id), geo.long, geo.wide)}</g><g></g>`;
    }
    const y = pegging.rail ? railY(pegging.rail) + sag(pegging.x) : pegging.y;
    ghost.setAttribute('transform', `translate(${f(pegging.x)} ${f(y)})`);
    ghost.firstElementChild.setAttribute('opacity', !pegging.rail ? '0.25' : open01 >= 1 ? '1' : '0.45');
    // It trembles against the spring until the jaws give.
    const shake = open01 < 1 && !calm() ? Math.sin(performance.now() / 22) * 3 * open01 : 0;
    put(ghost.lastElementChild, `<g transform="translate(0 -12) rotate(${f(shake)}) scale(2)">${pegArt(open01)}</g>`);
  }

  function drawBits(layer, list) {
    put(layer, list.map((p) => `<rect x="${f(p.x - p.r)}" y="${f(p.y - p.r / 2)}" width="${f(p.r * 2)}" height="${f(p.r)}" rx="1" fill="${p.color}" transform="rotate(${f(p.turn)} ${f(p.x)} ${f(p.y)})"/>`).join(''));
  }

  function draw() {
    if (!geo || !view) return;
    if (mode === 'bend') { drawClose(); return; }
    drawBranches();
    drawWires();
    drawTangles();
    drawBasket();
    drawGear();
    drawPegging();
    drawBits(at('dust'), dust);
  }

  // ---------- The close-up of one stem ----------

  function closeSpot() {
    const top = 80;
    const k = clamp(Math.min(geo.w / 320, geo.h / 380), 1, 1.3); // a bigger phone, a bigger stem
    return { top, k, y: top + (geo.h - top) * 0.52, a: geo.w * 0.09, b: geo.w * 0.91, len: geo.w * 0.82, most: Math.min(100, (geo.h - top) * 0.3) };
  }

  function newTwig(id) {
    const b = branchOf(id);
    bits = [];
    twig = { id, stem: b.stem, d: { x: 0, v: 0 }, grabbed: false, px: geo ? geo.w / 2 : 0, broken: false, crumbled: false, snap: { x: 0, v: 0 }, fall: 0, jitter: 0, creaks: 0, slide: { x: 0, v: 0 } };
  }

  const hungOnes = () => view.line.branches.filter(HUNG).sort((a, b) => (a.place === b.place ? a.at - b.at : a.place === 'line' ? -1 : 1));

  function syncClose() {
    if (mode !== 'bend') return;
    const hung = hungOnes();
    if (!hung.some((b) => b.id === chosen)) chosen = hung[0]?.id ?? null;
    if (chosen === null) twig = null;
    else if (!twig || twig.id !== chosen || twig.stem !== branchOf(chosen).stem) newTwig(chosen);
    const key = hung.map((b) => [b.id, b.place, Math.round(b.dryness * 24), b.id === chosen].join(':')).join();
    if (key === pickKey) return;
    pickKey = key;
    pick.innerHTML = hung.map((b) => `<button class="line-chip" data-branch="${b.id}" aria-pressed="${b.id === chosen}" aria-label="Branch ${b.place === 'lamp' ? 'by the lamp' : 'on the line'}">
      <svg viewBox="-25 -4 50 56" aria-hidden="true">${branchArt(b, 50, 44)}</svg><span>${b.place === 'lamp' ? 'Lamp' : 'Line'}</span></button>`).join('');
  }

  // The stem as a row of points, bent by d.
  function stemPoints(d) {
    const c = closeSpot();
    const points = [];
    const tip = way.bend === 'tip';
    const reach = Math.sqrt(Math.max(c.len * c.len - d * d * 0.8, c.len * c.len * 0.5));
    for (let i = 0; i <= 24; i += 1) {
      const t = i / 24;
      const u = 1 - t;
      if (tip) {
        points.push({
          x: u * u * u * c.a + 3 * u * u * t * (c.a + c.len * 0.42) + 3 * u * t * t * (c.a + reach - c.len * 0.24) + t * t * t * (c.a + reach),
          y: u * u * u * c.y + 3 * u * u * t * c.y + 3 * u * t * t * (c.y + d * 0.45) + t * t * t * (c.y + d),
        });
      } else {
        points.push({ x: u * u * c.a + 2 * u * t * twig.px + t * t * c.b, y: u * u * c.y + 2 * u * t * (c.y + 2 * d) + t * t * c.y });
      }
    }
    points.forEach((p, i) => {
      const before = points[Math.max(0, i - 1)];
      const after = points[Math.min(24, i + 1)] || p;
      const run = Math.hypot(after.x - before.x, after.y - before.y) || 1;
      p.tx = (after.x - before.x) / run;
      p.ty = (after.y - before.y) / run;
      p.w = (24 - (i / 24) * 13) * c.k;
    });
    return points;
  }

  function stemShape(points, fill, edge) {
    const side = (sign) => points.map((p) => `${f(p.x - (p.ty * p.w * sign) / 2)} ${f(p.y + (p.tx * p.w * sign) / 2)}`);
    const shine = points.map((p) => `${f(p.x + p.ty * p.w * 0.2)} ${f(p.y - p.tx * p.w * 0.2)}`);
    return `<path d="M${side(1).join(' L')} L${side(-1).reverse().join(' L')} Z" fill="${fill}" stroke="${edge}" stroke-width="1.5" stroke-linejoin="round"/>
      <path d="M${shine.join(' L')}" fill="none" stroke="#fff" stroke-opacity="0.18" stroke-width="3" stroke-linecap="round"/>`;
  }

  // Pale splintered wood where it broke, pointing the way the piece ran.
  function jag(p, way01) {
    const corner = (along, across) => `${f(p.x + p.tx * along * way01 - p.ty * across * p.w)} ${f(p.y + p.ty * along * way01 + p.tx * across * p.w)}`;
    return `<path d="M${corner(-1, 0.5)} L${corner(11, 0.34)} L${corner(2, 0.12)} L${corner(14, -0.1)} L${corner(3, -0.28)} L${corner(8, -0.46)} L${corner(-1, -0.5)} Z" fill="#ead3a2" stroke="#9b7b4c" stroke-width="1"/>`;
  }

  function dressing(points, dry, from, to) {
    const random = scatter(twig.id * 31 + 3);
    const bud = tone('bud', dry);
    const edge = tone('leaf', dry, 0.6);
    const limp = clamp(dry / 0.6);
    const curl = clamp((dry - 0.5) / 0.5);
    const { k } = closeSpot();
    const size = 9 * k * (1 - 0.2 * limp);
    const leaf = (i, turn) => (i < from || i > to ? '' : `<g transform="translate(${f(points[i].x)} ${f(points[i].y)}) rotate(${f(turn * (1 - 0.6 * limp))})">${fan((66 - 12 * curl) * k, 34 - 16 * limp - 6 * curl, 5, tone('leaf', dry), edge)}</g>`);
    const clump = (i, lift, rx, ry, n) => (i < from || i > to ? '' : cluster(random, points[i].x, points[i].y + lift * k, rx * k, ry * k, n, size, bud, edge));
    if (way.bend === 'tip') return leaf(13, -34) + clump(13, 8, 9, 7, 4) + leaf(20, 40) + clump(23, -2, 24, 15, 13);
    return leaf(4, -40) + leaf(19, 40) + clump(3, -10, 20, 18, 11) + clump(21, 8, 14, 13, 8);
  }

  function drawClose() {
    const layer = at('twig');
    if (!twig) {
      put(layer, `<text x="${geo.w / 2}" y="${f(geo.h / 2)}" text-anchor="middle" class="line-label strong">Hang a branch on the line first</text>`);
      put(at('bits'), '');
      return;
    }
    const c = closeSpot();
    const b = branchOf(twig.id);
    const fill = tone('stem', b.dryness);
    const edge = tone('stem', b.dryness, 0.55);
    const shake = twig.jitter * 7 * Math.sin(performance.now() / 9);
    const tip = way.bend === 'tip';
    const d = (twig.d.x + shake) * (twig.broken ? 1 - 0.7 * clamp(twig.snap.x) : 1);
    const points = stemPoints(d);
    let body = '';
    if (twig.crumbled) {
      for (let k = 0; k < 6; k += 1) {
        const part = points.slice(k * 4, k * 4 + 4); // the gaps are what turned to dust
        const mid = part[2];
        const drop = Math.min(geo.h - 50 - mid.y - (k % 3) * 9, 700 * twig.fall * twig.fall * (1 + (k % 3) * 0.25));
        body += `<g transform="translate(${f((k - 2.5) * 16 * Math.min(1, twig.fall * 3))} ${f(drop)}) rotate(${f((k % 2 ? 1 : -1) * (20 + k * 7) * Math.min(1, twig.fall * 2))} ${f(mid.x)} ${f(mid.y)})">${stemShape(part, fill, edge)}${jag(part[0], -1)}${jag(part[3], 1)}</g>`;
      }
    } else if (twig.broken) {
      const s = twig.snap.x;
      const cut = tip ? 4 : Math.round(clamp((twig.px - c.a) / (c.b - c.a), 0.35, 0.65) * 24);
      const left = points.slice(0, cut + 1);
      const right = points.slice(cut);
      const one = stemShape(left, fill, edge) + jag(left[left.length - 1], 1) + dressing(points, b.dryness, 0, cut);
      const two = stemShape(right, fill, edge) + jag(right[0], -1) + dressing(points, b.dryness, cut + 1, 24);
      body = tip
        ? `<g>${one}</g><g transform="translate(${f(14 * s)} ${f(54 * s)}) rotate(${f(16 * s)} ${f(right[0].x)} ${f(right[0].y)})">${two}</g>`
        : `<g transform="rotate(${f(13 * s)} ${f(c.a)} ${f(c.y)})">${one}</g><g transform="rotate(${f(-19 * s)} ${f(c.b)} ${f(c.y)})">${two}</g>`;
    } else {
      const knuckles = [7, 16].map((i) => { const k = points[i]; return `<path d="M${f(k.x - (k.ty * k.w) / 1.7)} ${f(k.y + (k.tx * k.w) / 1.7)} L${f(k.x + (k.ty * k.w) / 1.7)} ${f(k.y - (k.tx * k.w) / 1.7)}" stroke="${edge}" stroke-width="4" stroke-linecap="round"/>`; }).join('');
      body = stemShape(points, fill, edge) + knuckles + dressing(points, b.dryness, 0, 24);
      // White fibres stand up where a nearly dry stem is strained.
      if (twig.stem === 'creaks' && Math.abs(twig.d.x) > 9) {
        const p = points[tip ? 6 : 12];
        const out = Math.sign(twig.d.x) * (tip ? -1 : 1);
        for (let i = -2; i <= 2; i += 1) body += `<path d="M${f(p.x + i * 6)} ${f(p.y + out * (p.w / 2 - 1))} l${f(i * 1.6)} ${f(out * (5 + (i & 1) * 3))}" stroke="#ead3a2" stroke-width="1.6" stroke-linecap="round"/>`;
      }
    }
    // What holds it: your other hand at both ends, or one tight peg at the cut end.
    const hold = (x) => `<rect x="${f(x - 17)}" y="${f(c.y - 27)}" width="34" height="54" rx="12" fill="#525a65" stroke="#8a94a1" stroke-width="1.5"/><path d="M${f(x - 9)} ${f(c.y - 8)} h18 M${f(x - 9)} ${f(c.y + 8)} h18" stroke="#8a94a1" stroke-width="2" stroke-linecap="round"/>`;
    const hint = !twig.grabbed && !twig.broken && !twig.crumbled
      ? `<circle cx="${f(tip ? points[21].x : twig.px)}" cy="${f(tip ? points[21].y : c.y + twig.d.x)}" r="24" fill="none" stroke="#f3f1ec" stroke-opacity="0.45" stroke-width="2" stroke-dasharray="4 5"/>` : '';
    put(layer, `<g transform="translate(${f(twig.slide.x)} 0)">${body}${hold(c.a)}${tip ? '' : hold(c.b)}${hint}</g>`);
    drawBits(at('bits'), bits);
  }

  function crumbs(list, x, y, count, color, power, floor) {
    if (calm()) return;
    for (let i = 0; i < count; i += 1) {
      list.push({ x: x + (Math.random() - 0.5) * 20, y: y + (Math.random() - 0.5) * 12, vx: (Math.random() - 0.5) * power, vy: -Math.random() * power * 0.7, r: 1.5 + Math.random() * 3, turn: Math.random() * 180, color, floor: floor - Math.random() * 14, life: 2.2 });
    }
  }

  // How far the stem gives to a finger that has moved this far.
  function give(stem, far, most) {
    if (stem === 'bends') return most * Math.tanh(far / most);
    if (stem === 'creaks') return most * 0.62 * Math.tanh(far / most);
    if (stem === 'snaps') return most * 0.42 * Math.tanh(far / most);
    return most * 0.25 * Math.tanh(far / most);
  }

  function bendStart(p) {
    const c = closeSpot();
    if (!twig || p.y < c.top - 6) return null;
    if (twig.broken || twig.crumbled) { // another twig off the same branch
      newTwig(twig.id);
      twig.slide.x = calm() ? 0 : geo.w * 0.6;
      fx(rustle(branchOf(twig.id)));
    }
    twig.grabbed = true;
    twig.px = clamp(p.x, c.a + c.len * 0.34, c.a + c.len * 0.66);
    twig.slide = { x: 0, v: 0 };
    const mine = twig; // a new one may slide in under this finger
    let notch = 0;
    let creaked = 0;
    let most = 0;
    return {
      move(q) {
        if (twig !== mine || twig.broken || twig.crumbled) return;
        const dy = q.y - p.y;
        const far = Math.abs(dy);
        most = Math.max(most, far);
        twig.d.x = Math.sign(dy) * give(twig.stem, far, c.most);
        twig.d.v = 0;
        if (twig.stem === 'creaks') {
          const step = far > 18 ? Math.floor((far - 18) / 17) + 1 : 0;
          if (step > notch && performance.now() - creaked > 70) {
            creaked = performance.now();
            twig.creaks += 1;
            twig.jitter = calm() ? 0 : 1;
            fx('Creak', 'Creak');
          }
          notch = step;
        } else if (twig.stem === 'snaps' && far >= c.most * 0.85) {
          twig.broken = true;
          if (calm()) twig.snap.x = 1; else twig.snap.v = 14;
          const spot = stemPoints(twig.d.x)[way.bend === 'tip' ? 4 : 12];
          crumbs(bits, spot.x, spot.y, 12, '#ead3a2', 320, geo.h - 44);
          fx('Snap', 'Snap');
          say('Snapped clean');
        } else if (twig.stem === 'crumbles' && far >= 18) {
          twig.crumbled = true;
          twig.fall = calm() ? 2 : 0;
          const points = stemPoints(twig.d.x);
          [3, 8, 12, 17, 22].forEach((i) => crumbs(bits, points[i].x, points[i].y, 10, i % 2 ? '#9c784a' : '#8a7c48', 180, geo.h - 40));
          fx('Crumble', 'Small');
          say('Crumbled to bits');
        }
      },
      up() {
        if (twig !== mine) return;
        twig.grabbed = false;
        if (twig.broken || twig.crumbled || most < 14) return;
        say(twig.stem === 'bends' ? 'Sprang back' : twig.stem === 'creaks' && twig.creaks ? 'It creaked' : 'Stiff');
      },
      cancel() { if (twig === mine) twig.grabbed = false; },
    };
  }

  // ---------- Hands on the line ----------

  // The branch under a finger, out of the ones in these places.
  function hit(p, places) {
    const waiting = view.line.branches.filter((b) => b.place === 'basket');
    let best = null;
    let nearest = Math.max(24, geo.wide / 2);
    for (const b of view.line.branches) {
      const where = whereIs(b);
      if (!places.includes(where)) continue;
      const spot = where === 'basket' ? basketSpot(waiting.indexOf(b), waiting.length) : null;
      const point = spot || hungPoint(b);
      const tall = spot ? spot.tall : geo.long;
      const dx = Math.abs(p.x - point.x);
      if (dx <= nearest && p.y >= point.y - 22 && p.y <= point.y + tall + 8) {
        nearest = dx;
        best = b;
      }
    }
    return best;
  }

  function poke(b, p) {
    const r = rec(b.id);
    r.swing.v += (p.x < r.x ? -1 : 1) * 110;
    if (b.stem === 'crumbles') crumbs(dust, r.x, r.y + geo.long * 0.6, 6, '#9c784a', 90, geo.h - 4);
    fx(rustle(b));
  }

  // Warn before letting go: the ones that would touch darken and are pushed aside.
  function lookAround(id, rail, x) {
    const spot = atOf(x);
    const near = rail ? view.line.branches.filter((o) => o.id !== id && o.place === rail && Math.abs(o.at - spot) < view.line.apart) : [];
    if (near.length && !preview.size) {
      near.forEach((o) => { rec(o.id).swing.v += xOf(o.at) < x ? 90 : -90; });
      fx(rustle(near[0]), 'Small');
    }
    preview = new Set(near.length ? [id, ...near.map((o) => o.id)] : []);
  }

  // there: the peg is already at the rail, so it snaps shut now.
  function clipAt(id, rail, x, from, there = false) {
    if (!rail) return false;
    const reply = game.send(`clip ${id} ${rail} ${atOf(x)}`);
    if (!reply.ok) { game.refuse(reply.why); return false; }
    const r = rec(id);
    const b = branchOf(id);
    const home = () => {
      if (!calm()) r.bob.v += 50 + b.grams * 9; // the line takes its weight and bounces
      fx('Clip', 'Small');
    };
    if (there) home(); else glide(r, from, home);
    queueMicrotask(() => { // by now the view has it
      say(branchOf(id)?.touching.length ? 'Touching. The leaves tangle' : rail === 'lamp' ? 'Clipped by the lamp' : 'Clipped, with room');
    });
    return true;
  }

  // Carrying a branch: it comes off its peg with a small tug, then swings from
  // your finger. drop() says whether where you let go took it.
  function carry(b, p, drop, over = () => {}, free = b.place === 'basket') {
    const r = rec(b.id);
    const fromRail = HUNG(b);
    let loose = false;
    const lift = (q) => {
      loose = true;
      r.pull = null;
      glide(r, r);
      held = { id: b.id, x: q.x, y: q.y - LIFT, vx: 0, t: performance.now() };
    };
    if (free) { lift(p); fx(rustle(b)); }
    return {
      move(q) {
        if (!loose) {
          if (Math.hypot(q.x - p.x, q.y - p.y) < UNCLIP) { r.pull = { dx: (q.x - p.x) * 0.3, dy: (q.y - p.y) * 0.3 }; return; }
          r.bob.v -= 90;
          lift(q);
          fx('Clip', 'Small');
        }
        if (!held) return;
        const now = performance.now();
        const dt = Math.max(8, now - held.t) / 1000;
        held.vx = held.vx * 0.5 + ((q.x - held.x) / dt) * 0.5;
        held.x = q.x;
        held.y = q.y - LIFT;
        held.t = now;
        over(held);
      },
      up(q) {
        if (!loose) { r.pull = null; poke(b, q); return; }
        this.move(q);
        if (!held) return;
        const from = { x: held.x, y: held.y };
        held = null;
        preview = new Set();
        if (!drop(b.id, from, q)) glide(r, from, () => fx(fromRail ? 'Clip' : 'Settle', 'Small'));
      },
      cancel() {
        r.pull = null;
        if (held) glide(r, held);
        held = null;
        preview = new Set();
      },
    };
  }

  function hangCarry(p) {
    const b = hit(p, ['hung', 'basket']);
    if (!b) return null;
    return carry(b, p, (id, from) => clipAt(id, railFor(from.y), from.x, from), (h) => lookAround(b.id, railFor(h.y), h.x));
  }

  function hangPeg(p) {
    let b = hit(p, ['hung']);
    let grip = { x: 0, y: 0 }; // where the finger is, from the peg
    if (b) {
      const point = hungPoint(b);
      grip = { x: p.x - point.x, y: p.y - railY(b.place) };
    } else {
      const picked = hit(p, ['basket']);
      if (picked) { next = picked.id; poke(picked, p); return null; }
      if (!railFor(p.y)) return null;
      const waiting = view.line.branches.filter((o) => o.place === 'basket');
      b = waiting.find((o) => o.id === next) || waiting[0];
      if (!b) { say('The basket is empty'); return null; }
    }
    const id = b.id;
    const wasHung = HUNG(b);
    const spot = (q) => {
      const x = clamp(q.x - grip.x, geo.x0, geo.x1);
      return { x, y: q.y - grip.y, rail: railFor(q.y - grip.y) };
    };
    pegging = { id, ...spot(p), began: performance.now(), given: false };
    fx('Tick');
    let moved = false;
    return {
      move(q) {
        if (!pegging) return;
        moved = moved || Math.hypot(q.x - p.x, q.y - p.y) > 8;
        Object.assign(pegging, spot(q));
        if (pegging.given) lookAround(id, pegging.rail, pegging.x);
      },
      up(q) {
        if (!pegging) return;
        this.move(q);
        const { x, rail, began } = pegging;
        pegging = null;
        preview = new Set();
        if (performance.now() - began >= SQUEEZE_MS && clipAt(id, rail, x, null, true)) return;
        if (wasHung && !moved) poke(branchOf(id), q); else fx('Tick'); // the spring wins
      },
      cancel() { pegging = null; preview = new Set(); },
    };
  }

  function weighed(id, before) {
    const grams = branchOf(id)?.grams ?? 0;
    say(!before ? 'Written on its tag' : grams < before.grams - 0.05 ? 'Lighter than its tag' : 'Same as its tag');
  }

  function toPan(id, from, q) {
    if (q.y < geo.zone - 34) return false;
    const before = branchOf(id).tag;
    const reply = game.send(`weigh ${id}`);
    if (!reply.ok) { game.refuse(reply.why); return false; }
    const load = { id, before, landed: false, settled: false };
    onPan = load;
    read.x = 0;
    read.v = 0;
    glide(rec(id), from, () => {
      load.landed = true;
      if (!calm()) pan.v += 40 + (branchOf(id)?.grams ?? 0) * 10;
      fx('Settle', 'Small');
    });
    return true;
  }

  // Off the scale or the hook and back to its peg, or into your hand.
  function offAgain(p, take, drop) {
    const id = take.id;
    let going = null;
    const lift = () => { if (onPan?.id === id) onPan = null; if (onHook?.id === id) { onHook = null; level = false; } };
    return {
      move(q) {
        if (!going) {
          if (!branchOf(id) || Math.hypot(q.x - p.x, q.y - p.y) < 14) return; // gone: a friend jarred it
          press = 0;
          lift();
          going = carry(branchOf(id), p, drop, () => {}, true);
        }
        going.move(q);
      },
      up(q) {
        press = 0;
        if (going) { going.up(q); return; }
        const r = rec(id);
        lift();
        glide(r, r, () => fx('Clip', 'Small'));
      },
      cancel() { press = 0; going?.cancel(); },
    };
  }

  function panStart(p) {
    const spot = panSpot();
    const onScale = Math.abs(p.x - spot.x) < 46 * spot.s && p.y > geo.zone - 10;
    if (onPan && onScale) return offAgain(p, onPan, toPan);
    if (onScale) { // nothing on it: push the pan and feel it push back
      press = 8;
      fx('Tick');
      return { move(q) { press = clamp(q.y - p.y + 8, 0, 36); }, up() { press = 0; fx('Tick'); }, cancel() { press = 0; } };
    }
    const b = hit(p, ['hung']);
    if (!b) return null;
    return carry(b, p, (id, from, q) => {
      const before = onPan && rec(onPan.id);
      if (!toPan(id, from, q)) return false;
      if (before) glide(before, before); // the other one swings back up
      return true;
    });
  }

  function toHook(id, from, q) {
    if (q.y < geo.zone - 34) return false;
    const load = { id, before: branchOf(id).tag, noted: false };
    onHook = load;
    level = false;
    glide(rec(id), from, () => {
      if (onHook !== load) return;
      if (!calm()) beam.v -= 30 + (branchOf(id)?.grams ?? 0) * 3;
      fx('Clink', 'Small');
      slide(rider);
    });
    return true;
  }

  // The weight clicks over each gram, and drops into place where it balances.
  function slide(grams) {
    const to = clamp(grams, 0, MOST_GRAMS);
    const b = onHook && branchOf(onHook.id);
    if (b && Math.abs(to - b.grams) <= (level ? 0.8 : 0.45)) {
      rider = b.grams;
      if (level) return;
      level = true;
      fx('Clink', 'Small');
      const reply = game.send(`weigh ${b.id}`);
      if (!reply.ok) { game.refuse(reply.why); return; }
      if (!onHook.noted) { onHook.noted = true; queueMicrotask(() => onHook && weighed(onHook.id, onHook.before)); }
      return;
    }
    if (Math.floor(to) !== Math.floor(rider)) fx('Tick');
    rider = to;
    level = false;
  }

  function beamStart(p) {
    const s = beamSpot();
    if (p.x > s.x + 6 && p.y > s.y - 30 && p.y < s.y + 48) {
      const toGrams = (x) => ((x - s.r0) / (s.r1 - s.r0)) * MOST_GRAMS;
      const offset = Math.abs(p.x - riderX(rider)) < 28 ? p.x - riderX(rider) : 0;
      slide(toGrams(p.x - offset));
      return { move(q) { slide(toGrams(q.x - offset)); }, up() {}, cancel() {} };
    }
    if (onHook && Math.abs(p.x - s.hook) < 34 && p.y > s.y - 16) return offAgain(p, onHook, toHook);
    const b = hit(p, ['hung']);
    if (!b) return null;
    return carry(b, p, toHook);
  }

  // Off the line and into the tray. hard: it drops from high enough to knock bits off.
  function takeDown(id, from, hard) {
    const b = { ...branchOf(id) };
    const reply = game.send(`down ${id}`);
    if (!reply.ok) { game.refuse(reply.why); return false; }
    const r = rec(id);
    const fall = { id, x: from.x, y: from.y + geo.long / 2, vy: 0, turn: r.swing.x, grams: b.grams, stem: b.stem, hard, g: document.createElementNS('http://www.w3.org/2000/svg', 'g') };
    fall.g.innerHTML = branchArt(b, geo.long, geo.wide);
    at('fall').appendChild(fall.g);
    falls.push(fall);
    r.g.remove();
    drawFall(fall);
    return true;
  }

  function drawFall(fall) {
    fall.g.setAttribute('transform', `translate(${f(fall.x)} ${f(fall.y)}) rotate(${f(fall.turn)}) translate(0 ${f(-geo.long / 2)})`);
  }

  function land(fall) {
    const crisp = fall.stem === 'snaps' || fall.stem === 'crumbles';
    const spot = traySpot();
    fx(crisp ? 'Crackle' : 'Settle', 'Small');
    if (crisp && (fall.hard || fall.stem === 'crumbles')) {
      crumbs(dust, spot.x, spot.y - 10, fall.stem === 'crumbles' ? 22 : 9, '#9c885a', 220, geo.h - 4);
      fx('Crumble');
    }
    if (!calm()) trayDip.v += 50 + fall.grams * 6;
    say(TAKEN[fall.stem]);
    fall.g.remove();
  }

  function tugStart(p) {
    const b = hit(p, ['hung']);
    if (!b) return null;
    const r = rec(b.id);
    let slipping = false;
    let gone = false;
    let pulled = 0;
    return {
      move(q) {
        if (gone) return;
        const pull = Math.max(0, q.y - p.y);
        pulled = Math.max(pulled, pull);
        r.pull = { dx: clamp(q.x - p.x, -40, 40) * 0.2, dy: 42 * (1 - Math.exp(-pull / 55)) }; // the line holds, and gives less and less
        r.swing.x = clamp((p.x - q.x) * 0.25, -20, 20);
        if (!slipping && pull > TUG / 2) { slipping = true; fx('Tick', 'Creak'); }
        if (pull < TUG / 4) slipping = false;
        if (pull < TUG) return;
        gone = true;
        const from = hungPoint(branchOf(b.id));
        const rail = branchOf(b.id).place;
        r.pull = null;
        fx('Clip', 'Small');
        if (!calm()) view.line.branches.filter((o) => o.place === rail && o.id !== b.id).forEach((o) => { rec(o.id).bob.v -= 120; rec(o.id).swing.v += (o.at < b.at ? -40 : 40); });
        takeDown(b.id, from, true);
      },
      up(q) {
        if (gone) return;
        this.move(q);
        if (gone) return;
        if (pulled < 8) { r.pull = null; poke(b, q); return; }
        this.cancel();
        fx('Tick');
      },
      cancel() {
        if (gone || !r.pull) return;
        if (!calm()) { r.bob.x += r.pull.dy; r.bob.v = 0; }
        r.pull = null;
      },
    };
  }

  function liftStart(p) {
    const b = hit(p, ['hung']);
    if (!b) return null;
    return carry(b, p, (id, from, q) => q.y >= geo.zone - 34 && takeDown(id, from, q.y < traySpot().y - 60));
  }

  function start(p) {
    if (mode === 'bend') return bendStart(p);
    if (mode === 'hang') return way.hang === 'carry' ? hangCarry(p) : hangPeg(p);
    if (mode === 'weigh') return way.weigh === 'pan' ? panStart(p) : beamStart(p);
    return way.down === 'tug' ? tugStart(p) : liftStart(p);
  }

  // ---------- Moving ----------

  function step(dt) {
    const still = calm();
    time += dt;
    for (const b of view.line.branches) {
      const r = rec(b.id);
      const heft = clamp(b.grams / b.wetGrams); // wet ones swing slow and heavy
      if (still) {
        r.swing.x = 0;
        r.swing.v = 0;
        r.bob.x = 0;
        r.bob.v = 0;
        r.tween = null;
        continue;
      }
      spring(r.swing, held?.id === b.id ? clamp(held.vx / 14, -38, 38) : 0, 1.55 - 0.75 * heft, 0.1, dt);
      spring(r.bob, 0, 4.4 - 1.8 * heft, 0.15, dt);
      if (r.tween) {
        r.tween.t += dt / 0.1;
        if (r.tween.t >= 1) {
          const { then } = r.tween;
          r.tween = null;
          then?.();
        }
      }
    }
    if (held) held.vx *= Math.exp(-dt * 9);
    if (pegging && !pegging.given && performance.now() - pegging.began >= SQUEEZE_MS) {
      pegging.given = true; // the jaws are open
      fx('Tick', 'Small');
      lookAround(pegging.id, pegging.rail, pegging.x);
    }

    const b = onPan?.landed ? branchOf(onPan.id) : null;
    const dipTo = (b ? b.grams * 0.55 : 0) + press * 0.3;
    const readTo = (b ? b.grams : 0) + press * 0.12;
    const was = Math.floor(read.x);
    if (still) {
      pan.x = dipTo;
      read.x = readTo;
      read.v = 0;
    } else {
      spring(pan, dipTo, 3.4, 0.22, dt);
      spring(read, readTo, 2.1, 0.55, dt);
    }
    if (mode === 'weigh' && way.weigh === 'pan' && Math.floor(read.x) !== was && Math.abs(read.v) > 3 && performance.now() - ticked > 55) {
      ticked = performance.now();
      fx('Tick');
    }
    if (onPan?.landed && !onPan.settled && Math.abs(read.x - readTo) < 0.06 && Math.abs(read.v) < 0.4) {
      onPan.settled = true;
      weighed(onPan.id, onPan.before);
    }

    const h = onHook && branchOf(onHook.id);
    const tilt = h ? (level ? 0 : clamp((rider - h.grams) * 3, -11, 11)) : clamp(rider * 1.5, 0, 11);
    if (still) beam.x = tilt; else spring(beam, tilt, 1.7, 0.2, dt);

    if (still) trayDip.x = 0; else spring(trayDip, 0, 5, 0.2, dt);
    for (const fall of falls) {
      const spot = traySpot();
      fall.vy += 1500 * dt;
      fall.y = still ? spot.y : Math.min(spot.y, fall.y + fall.vy * dt);
      fall.x += (spot.x - fall.x) * Math.min(1, dt * 7);
      fall.turn += (-90 - fall.turn) * Math.min(1, dt * 9);
      if (fall.y >= spot.y) {
        fall.done = true;
        land(fall);
      } else drawFall(fall);
    }
    falls = falls.filter((fall) => !fall.done);

    for (const list of [dust, bits]) {
      for (const p of list) {
        p.life -= dt;
        if (p.y < p.floor) {
          p.vy += 900 * dt;
          p.x += p.vx * dt;
          p.y = Math.min(p.floor, p.y + p.vy * dt);
          p.turn += p.vx * dt * 2;
        }
      }
    }
    dust = dust.filter((p) => p.life > 0);

    if (twig) {
      if (!twig.grabbed && !twig.broken && !twig.crumbled) {
        // Wet is heavy and lazy; nearly dry buzzes back and forth.
        const [hz, ratio] = still ? [3, 1] : { bends: [1.9, 0.2], creaks: [5, 0.09], snaps: [6.5, 0.16], crumbles: [3, 0.6] }[twig.stem];
        spring(twig.d, 0, hz, ratio, dt);
      }
      twig.jitter = Math.max(0, twig.jitter - dt / 0.16);
      if (twig.broken && !still) spring(twig.snap, 1, 4.5, 0.32, dt);
      if (twig.crumbled) twig.fall += dt;
      if (still) twig.slide.x = 0; else spring(twig.slide, 0, 3.2, 0.7, dt);
    }
  }

  function loop(now) {
    raf = 0;
    if (!open) return;
    if (!geo) layout();
    if (geo && view) {
      step(clamp((now - last) / 1000, 0, 1 / 30));
      draw();
    }
    last = now;
    raf = requestAnimationFrame(loop);
  }

  // ---------- Which job your hands are on ----------

  function letGo() {
    const g = gesture;
    pointer = null;
    gesture = null;
    g?.cancel();
  }

  // Put everything back where the core has it.
  function tidy() {
    letGo();
    held = null;
    pegging = null;
    preview = new Set();
    onPan = null;
    onHook = null;
    level = false;
    rider = 0;
    press = 0;
    pan.x = 0; pan.v = 0; read.x = 0; read.v = 0; beam.x = 0; beam.v = 0; trayDip.x = 0; trayDip.v = 0;
    for (const fall of falls) fall.g.remove();
    falls = [];
    dust = [];
    bits = [];
    for (const r of recs.values()) { r.pull = null; r.tween = null; r.swing.x = 0; r.swing.v = 0; r.bob.x = 0; r.bob.v = 0; }
    twig = null;
    pickKey = '';
    trayKey = '';
    clearTimeout(quiet);
    word.classList.remove('on');
  }

  function setMode(to) {
    tidy();
    mode = to;
    for (const button of root.querySelectorAll('[data-mode]')) button.setAttribute('aria-pressed', String(button.dataset.mode === mode));
    root.querySelector('.line-help').textContent = HELP[`${mode}.${way[mode]}`];
    close.toggleAttribute('hidden', mode !== 'bend');
    room.toggleAttribute('hidden', mode === 'bend');
    pick.hidden = mode !== 'bend';
    if (!view) return;
    layout();
    syncClose();
    draw();
  }

  const local = (event) => {
    const box = stage.getBoundingClientRect();
    return { x: event.clientX - box.left, y: event.clientY - box.top };
  };

  stage.addEventListener('pointerdown', (event) => {
    if (pointer !== null || !geo || event.button > 0 || event.target.closest('button')) return;
    event.preventDefault();
    gesture = start(local(event));
    if (!gesture) return;
    pointer = event.pointerId;
    try { stage.setPointerCapture(event.pointerId); } catch (error) { /* already gone */ }
    draw();
  });
  stage.addEventListener('pointermove', (event) => {
    if (event.pointerId !== pointer) return;
    gesture.move(local(event));
    draw(); // now, so what you hear and feel is what you see
  });
  stage.addEventListener('pointerup', (event) => {
    if (event.pointerId !== pointer) return;
    const g = gesture;
    pointer = null;
    gesture = null;
    g.up(local(event));
    draw();
  });
  stage.addEventListener('pointercancel', (event) => { if (event.pointerId === pointer) { letGo(); draw(); } });
  stage.addEventListener('lostpointercapture', (event) => { if (event.target === stage && event.pointerId === pointer) { letGo(); draw(); } });
  stage.addEventListener('contextmenu', (event) => event.preventDefault());

  root.addEventListener('click', (event) => {
    const job = event.target.closest('[data-mode]');
    if (job) { setMode(job.dataset.mode); return; }
    const chip = event.target.closest('[data-branch]');
    if (!chip) return;
    letGo();
    chosen = Number(chip.dataset.branch);
    newTwig(chosen);
    twig.slide.x = calm() ? 0 : geo.w * 0.6;
    fx(rustle(branchOf(chosen)));
    syncClose();
    draw();
  });

  const watch = new ResizeObserver(() => { if (open) { layout(); draw(); } });

  setMode('hang');

  // The page says where Back goes. A page that doesn't, like the try-out, gets no button.
  const backButton = root.querySelector('[data-act="back"]');
  backButton.addEventListener('click', () => game.back());
  const showBack = () => { backButton.hidden = !game.back; };

  return {
    el: root,
    region: 'full',
    opened(ui) {
      view = ui.view;
      open = true;
      showBack();
      // It opens on the job last done here, except that only hanging shows the basket: whatever
      // waits in it comes first.
      setMode(view.line.branches.some((b) => b.place === 'basket') ? 'hang' : mode);
      watch.observe(stage);
      last = performance.now();
      if (!raf) raf = requestAnimationFrame(loop);
    },
    update(ui) {
      view = ui.view;
      if (onPan && !HUNG(branchOf(onPan.id))) onPan = null;
      if (onHook && !HUNG(branchOf(onHook.id))) { onHook = null; level = false; }
      if (onHook && level && Math.abs(rider - branchOf(onHook.id).grams) > 0.04) { // it dried: the beam tips
        level = false;
        onHook.noted = false;
        onHook.before = branchOf(onHook.id).tag;
      }
      syncClose();
      draw();
    },
    // A new run: nothing on the line is what it was.
    forget() {
      tidy();
      for (const r of recs.values()) r.g.remove();
      recs.clear();
      chosen = null;
      next = null;
      tangleKey = '';
      log.length = 0;
    },
    closed() {
      open = false;
      tidy();
      watch.disconnect();
      cancelAnimationFrame(raf);
      raf = 0;
    },
    use(action, key) {
      if (!VARIANTS[action]?.options.some((o) => o.key === key)) return;
      way[action] = key;
      setMode(action);
    },
    // For the test: where everything is, in the page's own pixels.
    get state() {
      const box = stage.getBoundingClientRect();
      const page = (x, y) => ({ x: box.left + x, y: box.top + y });
      const base = { mode, ways: { ...way }, events: log.slice(), heard, held: held?.id ?? null, lift: LIFT };
      if (!geo || !view) return base;
      const waiting = view.line.branches.filter((b) => b.place === 'basket');
      const s = beamSpot();
      const c = closeSpot();
      const points = twig ? stemPoints(0) : null;
      return {
        ...base,
        rails: { left: box.left + geo.x0, right: box.left + geo.x1, line: box.top + geo.lineY, lamp: box.top + geo.lampY },
        bench: box.top + geo.zone,
        hung: view.line.branches.filter((b) => whereIs(b) === 'hung').map((b) => { const q = hungPoint(b); return { id: b.id, ...page(q.x, q.y + geo.long * 0.45) }; }),
        basket: mode === 'hang' ? waiting.map((b, i) => { const q = basketSpot(i, waiting.length); return { id: b.id, ...page(q.x, q.y + q.tall * 0.3) }; }) : [],
        preview: [...preview],
        pan: { ...page(panSpot().x, panSpot().y), on: onPan?.id ?? null, settled: !!onPan?.settled, reading: onPan?.settled ? branchOf(onPan.id)?.grams ?? 0 : Math.round(read.x * 10) / 10 },
        beam: { r0: box.left + s.r0, r1: box.left + s.r1, y: box.top + s.y + 16, hook: page(s.hook, s.y + 30), most: MOST_GRAMS, value: rider, level, on: onHook?.id ?? null },
        tray: page(traySpot().x, traySpot().y),
        falling: falls.length,
        bend: twig && { id: twig.id, stem: twig.stem, bent: twig.d.x, broken: twig.broken, crumbled: twig.crumbled, creaks: twig.creaks, grab: way.bend === 'tip' ? page(points[21].x, points[21].y) : page(geo.w / 2, c.y) },
      };
    },
  };
}
