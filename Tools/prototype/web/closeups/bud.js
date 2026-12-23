// The close look at a bud: one trimmed branch end, showing why it is what it is.
//
//   budCloseUp({ trim, health, ripeness, trouble, nicks, seeds, seed })
//     trim     share of the leaves cut clean, 0 to 1. Each eighth missed leaves a
//              ragged leaf or a stub sticking out of the outline
//     health   the plant's care, 0 to 1: a looser, smaller, paler bud when low
//     ripeness how ripe it was cut: 'early', 'ready' or 'late', or a number where
//              1 is ripe. Early has long straight pale hairs, ripe has curled
//              orange ones, late has short kinked brown ones
//     trouble  the worst thing that happened: one of TROUBLES
//     nicks    cuts that went too deep, 0 to 8
//     seeds    seeds showing in the bud, 0 to 12
//     seed     which bud: the same number draws the same one
//
// Fills viewBox "0 0 360 400" (BUD_VIEW). No background: draw it on a panel.

import { COLOR, along, clamp, dots, f1, lerp, mix, real, serratedLeaf, share, stream } from './kit.js';

export const BUD_VIEW = [360, 400];
export const TROUBLES = ['none', 'dry', 'soaked', 'burn', 'weak', 'hungry', 'mold'];
export const RIPENESS = { early: 0.35, ready: 1, late: 1.7 };

export function ripeness(value) {
  if (typeof value === 'string') return RIPENESS[value] ?? 1;
  return clamp(value, 0, 2, 1);
}

const CX = 180;
const TIERS = 9;
const SLOTS = [
  // Where a missed leaf or stub sits: height up the bud (0 to 1) and direction.
  [0.20, 196], [0.34, -8], [0.55, 168], [0.66, 18], [0.08, -26], [0.80, 146], [0.44, 40], [0.12, 214],
];

// One swollen bract: a teardrop from its base, pointing at `angle`.
function calyx(x, y, angle, length, halfWidth) {
  const [tx, ty] = along(x, y, angle, length);
  const side = (k, t) => {
    const [px, py] = along(x, y, angle, length * t);
    const [qx, qy] = along(px, py, angle + 90, halfWidth * k);
    return `${f1(qx)} ${f1(qy)}`;
  };
  return `M${f1(x)} ${f1(y)}C${side(1.3, 0.02)} ${side(1.05, 0.66)} ${f1(tx)} ${f1(ty)}C${side(-1.05, 0.66)} ${side(-1.3, 0.02)} ${f1(x)} ${f1(y)}Z`;
}

// One stigma hair: straight when young, curled when ripe, kinked when past it.
function hair(x, y, angle, length, ripe, bend) {
  if (ripe > 1.3) {
    const [ax, ay] = along(x, y, angle + 50 * bend, length * 0.4);
    const [bx, by] = along(ax, ay, angle - 60 * bend, length * 0.35);
    const [cx, cy] = along(bx, by, angle + 80 * bend, length * 0.3);
    return `M${f1(x)} ${f1(y)}L${f1(ax)} ${f1(ay)}L${f1(bx)} ${f1(by)}L${f1(cx)} ${f1(cy)}`;
  }
  const curl = clamp((ripe - 0.5) * 2, 0, 1);
  const [kx, ky] = along(x, y, angle + 8 * bend, length * lerp(0.55, 1, curl));
  const [ex, ey] = along(x, y, angle + bend * lerp(12, 62, curl), length * lerp(1, 0.72, curl));
  return `M${f1(x)} ${f1(y)}Q${f1(kx)} ${f1(ky)} ${f1(ex)} ${f1(ey)}`;
}

export function hairColour(ripe) {
  if (ripe <= 1) return mix(COLOR.hairEarly, COLOR.hair, (ripe - 0.5) * 2);
  return mix(COLOR.hair, COLOR.hairLate, (ripe - 1) / 0.6);
}

export function budCloseUp(input = {}) {
  const trim = share(input.trim, 1);
  const health = share(input.health, 1);
  const ripe = ripeness(input.ripeness);
  const trouble = TROUBLES.includes(input.trouble) ? input.trouble : 'none';
  const nicks = Math.round(clamp(input.nicks, 0, 8, 0));
  const seeds = Math.round(clamp(input.seeds, 0, 12, 0));
  const random = stream(real(input.seed, 7));

  const weak = trouble === 'weak';
  const soaked = trouble === 'soaked';
  const dry = trouble === 'dry';
  const burn = trouble === 'burn';
  const hungry = trouble === 'hungry';

  // How full the bud is: care first, then the hour, then the trouble.
  const young = clamp((ripe - 0.3) / 0.7, 0, 1);
  const density = lerp(0.2, 1, health) * (weak ? 0.55 : 1) * (soaked ? 0.62 : 1);
  const size = lerp(0.72, 1.12, health) * lerp(0.78, 1, young) * (dry ? 0.84 : 1) * (weak ? 0.86 : 1);
  const narrow = lerp(0.62, 1, health) * (weak ? 0.72 : 1) * lerp(0.82, 1, young);

  let body = mix(COLOR.bud, '#c2bd6a', (1 - health) * 0.8);
  if (hungry) body = mix(body, '#d8d47a', 0.55);
  if (soaked) body = mix(body, '#3f6a3a', 0.5);
  if (dry) body = mix(body, '#96a05c', 0.6);
  if (ripe > 1) body = mix(body, '#b59443', (ripe - 1) * 0.9);
  const edge = mix(COLOR.budShade, '#6c5a2a', Math.max(0, ripe - 1));
  const hairs = hairColour(ripe);

  const bottomY = weak ? 316 : 296;
  const topY = weak ? 104 : lerp(134, 106, density * young);
  const tierAt = (i) => {
    const t = i / (TIERS - 1);
    const wide = 92 * (0.62 + 0.38 * Math.sin(Math.PI * Math.min(1, t * 0.9 + 0.08))) * (1 - 0.48 * t * t);
    return { t, y: lerp(bottomY, topY, t), half: wide * narrow };
  };

  // The cut branch behind everything.
  let out = `<path d="M${CX} 388Q${CX - 5} 260 ${CX} ${f1(topY)}" stroke="${COLOR.stem}" stroke-width="${weak ? 7 : 11}" stroke-linecap="round" fill="none"/>`
    + `<ellipse cx="${CX - 0.5}" cy="389" rx="${weak ? 4 : 6.5}" ry="3" fill="#d7dfae" stroke="${COLOR.stem}"/>`;

  const tips = [];
  for (let i = TIERS - 1; i >= 0; i -= 1) {
    const tier = tierAt(i);
    const top = i === TIERS - 1;
    // Too wet, the side clusters hang instead of reaching up.
    const lift = soaked ? -38 : 0;
    const places = top ? [[0, 0, 90, 76]] : [[-0.56, 0, 132 - lift, 82], [0.56, 0, 48 + lift, 82], [(i % 2 ? 0.1 : -0.1), 9, 90, 118]];
    if (weak && !top) out += `<path d="M${CX - 3} ${f1(tier.y + 16)}L${f1(CX - tier.half * 0.56)} ${f1(tier.y)}M${CX - 3} ${f1(tier.y + 16)}L${f1(CX + tier.half * 0.56)} ${f1(tier.y)}" stroke="${COLOR.stem}" stroke-width="3" fill="none"/>`;
    for (const [dx, dy, lean, spread] of places) {
      // A thin bud has holes in it: whole clusters are missing.
      if (!top && random() > density + 0.42) continue;
      const cx = CX + dx * tier.half + (random() - 0.5) * 6;
      const cy = tier.y + dy + (random() - 0.5) * 6;
      const count = Math.max(2, Math.round(lerp(2, 7, density) + (top ? 1 : 0)));
      const bleach = burn ? clamp((tier.t - 0.62) / 0.3, 0, 1) : 0;
      const order = [...Array(count).keys()].sort((a, b) => Math.abs(b - (count - 1) / 2) - Math.abs(a - (count - 1) / 2));
      let shapes = '';
      const shine = [];
      const creases = [];
      const frost = [];
      const points = [];
      for (const k of order) {
        const angle = lean + (k - (count - 1) / 2) * (spread / count) + (random() - 0.5) * 16;
        const length = (31 + random() * 13) * size * (1 - 0.2 * tier.t);
        const halfWidth = length * (soaked || weak ? 0.27 : 0.36);
        const [bx, by] = along(cx, cy, angle + 180, length * 0.3);
        const fill = mix(mix(body, edge, random() * 0.34), '#ece9bd', bleach);
        shapes += `<path d="${calyx(bx, by, angle, length, halfWidth)}" fill="${fill}" stroke="${edge}" stroke-width="1.2"/>`;
        const [s1x, s1y] = along(...along(bx, by, angle, length * 0.3), angle + 90, halfWidth * 0.45);
        const [s2x, s2y] = along(...along(bx, by, angle, length * 0.68), angle + 90, halfWidth * 0.3);
        shine.push(`M${f1(s1x)} ${f1(s1y)}L${f1(s2x)} ${f1(s2y)}`);
        if (dry) {
          const [a, b] = along(bx, by, angle, length * 0.25);
          const [c, d] = along(...along(bx, by, angle, length * 0.55), angle - 90, halfWidth * 0.55);
          const [e, g] = along(bx, by, angle, length * 0.8);
          creases.push(`M${f1(a)} ${f1(b)}L${f1(c)} ${f1(d)}L${f1(e)} ${f1(g)}`);
        }
        const grains = ripe < 0.6 ? 1 : ripe <= 1.3 ? Math.round(1 + 4 * density) : 2;
        for (let g = 0; g < grains; g += 1) {
          frost.push(along(...along(bx, by, angle, length * (0.35 + random() * 0.6)), angle + 90, halfWidth * (random() - 0.5) * 1.3));
        }
        points.push(along(bx, by, angle, length * (0.62 + random() * 0.3)));
        tips.push({ p: along(bx, by, angle, length), angle, t: tier.t });
      }
      out += shapes;
      out += `<path d="${shine.join('')}" stroke="${mix(COLOR.budLight, body, soaked || dry ? 0.7 : 0.15)}" stroke-width="2" stroke-linecap="round" fill="none"/>`;
      if (creases.length) out += `<path d="${creases.join('')}" stroke="#4f5a2c" stroke-width="1.3" fill="none"/>`;
      out += `<path d="${dots(frost)}" stroke="${ripe > 1.3 ? COLOR.amber : COLOR.resin}" stroke-width="2.4" stroke-linecap="round" fill="none" opacity="${ripe < 0.6 ? 0.55 : 0.95}"/>`;

      const strands = Math.min(points.length, ripe < 0.75 ? 4 : ripe > 1.3 ? 3 : 4);
      let strokes = '';
      for (let h = 0; h < strands; h += 1) {
        const [px, py] = points[h];
        const outward = (Math.atan2(cy - py, px - CX) * 180) / Math.PI;
        const angle = soaked ? -90 + (px < CX ? -40 : 40) : outward + (random() - 0.5) * 70;
        const length = (ripe < 0.75 ? 25 : ripe > 1.3 ? 14 : 20) * size;
        strokes += hair(px, py, angle, length, ripe, random() < 0.5 ? -1 : 1);
      }
      out += `<path d="${strokes}" stroke="${hairs}" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" fill="none"/>`;
    }
  }

  // Lamp burn: the highest tips go brown and hook over.
  if (burn) {
    let hooks = '';
    for (const tip of tips.filter((t) => t.t > 0.66).filter((_, i) => i % 2 === 0)) {
      const [x, y] = tip.p;
      const [mx, my] = along(x, y, tip.angle, 7);
      const [ex, ey] = along(mx, my, tip.angle + (x < CX ? 80 : -80), 8);
      hooks += `M${f1(x)} ${f1(y)}Q${f1(mx)} ${f1(my)} ${f1(ex)} ${f1(ey)}`;
    }
    out += `<path d="${hooks}" stroke="#8a4a1a" stroke-width="4" stroke-linecap="round" fill="none"/>`;
  }

  // Little leaf ends the plant itself is showing: pale when hungry, crisp when dry.
  if (hungry || dry) {
    for (const [t, angle] of [[0.02, 206], [0.1, -24], [0.3, 178]]) {
      const tier = tierAt(Math.round(t * (TIERS - 1)));
      const x = CX + (angle > 90 ? -1 : 1) * tier.half * 0.5;
      const leaf = serratedLeaf(x, tier.y + 8, angle, hungry ? 74 : 56, hungry ? 13 : 8, dry ? 0.7 : 0.25);
      out += `<path d="${leaf.d}" fill="${hungry ? '#e3da86' : '#7b5b32'}" stroke="${hungry ? '#a99c3f' : COLOR.crisp}" stroke-width="1.4" stroke-linejoin="round"/>`
        + `<path d="${leaf.vein}" stroke="${hungry ? '#8d9a45' : COLOR.crisp}" stroke-width="1.2" fill="none"/>`;
    }
  }

  // What the trim missed: whole ragged leaves and stubs sticking out.
  const missed = Math.round((1 - trim) * 8);
  for (let i = 0; i < missed; i += 1) {
    const [t, angle] = SLOTS[i];
    const tier = tierAt(Math.round(t * (TIERS - 1)));
    const way = Math.cos((angle * Math.PI) / 180) < 0 ? -1 : 1;
    if (i % 3 === 2) {
      const x = CX + way * tier.half * 0.8;
      const [ex, ey] = along(x, tier.y, angle, 34);
      out += `<path d="M${f1(x)} ${f1(tier.y)}L${f1(ex)} ${f1(ey)}" stroke="#86a864" stroke-width="7" stroke-linecap="round"/>`
        + `<circle cx="${f1(ex)}" cy="${f1(ey)}" r="3.6" fill="#e2eabf" stroke="${COLOR.leafDark}"/>`;
    } else {
      const x = CX + way * tier.half * 0.45;
      const leaf = serratedLeaf(x, tier.y, angle, 98, 17, 0.22);
      out += `<path d="${leaf.d}" fill="${hungry ? '#cfc869' : COLOR.leaf}" stroke="#2f5a29" stroke-width="1.6" stroke-linejoin="round"/>`
        + `<path d="${leaf.vein}" stroke="#a9cc84" stroke-width="1.4" fill="none"/>`;
    }
  }

  // A cut that went too deep: a flat pale face where a piece of bud is gone.
  for (let i = 0; i < nicks; i += 1) {
    const tier = tierAt([3, 5, 1, 6, 2, 4, 7, 0][i]);
    const way = i % 2 ? 1 : -1;
    const x = CX + way * tier.half * 0.86;
    out += `<g transform="translate(${f1(x)} ${f1(tier.y)}) rotate(${way * -22})">`
      + `<path d="M-12 -19L4 -23L13 -9L11 17L-3 22L-11 9Z" fill="#d3df9d" stroke="${COLOR.leafDark}" stroke-width="2" stroke-linejoin="round"/>`
      + '<path d="M-5 -11h0.01M4 -2h0.01M-3 8h0.01M5 11h0.01" stroke="#6f8f3f" stroke-width="5" stroke-linecap="round"/>'
      + `<path d="M${-way * 9} -17L${way * 2} 19" stroke="#f3f1ec" stroke-width="1.4" stroke-linecap="round" opacity="0.8"/></g>`;
  }

  for (let i = 0; i < seeds; i += 1) {
    const tier = tierAt([2, 4, 1, 5, 3, 6, 0, 4, 2, 7, 5, 1][i]);
    const x = CX + (random() - 0.5) * tier.half * 1.5;
    const y = tier.y + (random() - 0.5) * 16;
    const turn = f1((random() - 0.5) * 90);
    out += `<g transform="translate(${f1(x)} ${f1(y)}) rotate(${turn})">`
      + `<path d="M-9 2C-10 -14 10 -14 9 2C6 9 -6 9 -9 2Z" fill="#c3d98e" stroke="${edge}"/>`
      + `<ellipse cy="-4" rx="5.4" ry="6.6" fill="#8b6f47" stroke="#3b2c1a" stroke-width="1.3"/>`
      + `<path d="M-2 -8l3 3M2 -4l-3 4M1 0l1.5 1" stroke="#3b2c1a" stroke-width="1.2"/></g>`;
  }

  if (trouble === 'mold') {
    const tier = tierAt(3);
    const x = CX + tier.half * 0.34;
    const y = tier.y;
    // Dead brown bud first, then grey fuzz standing off it.
    for (const [ox, oy, r] of [[-12, -8, 19], [11, -3, 22], [-3, 14, 18], [14, 18, 12]]) {
      out += `<circle cx="${f1(x + ox)}" cy="${f1(y + oy)}" r="${r}" fill="#6e5b3e" opacity="0.8"/>`;
    }
    const fuzz = [];
    let strands = '';
    for (let i = 0; i < 90; i += 1) {
      const a = random() * 360;
      const [px, py] = along(x, y, a, Math.sqrt(random()) * 30);
      fuzz.push([px, py]);
      const [qx, qy] = along(px, py, a + (random() - 0.5) * 80, 7 + random() * 9);
      strands += `M${f1(px)} ${f1(py)}L${f1(qx)} ${f1(qy)}`;
    }
    out += `<path d="${strands}" stroke="#e4e6e1" stroke-width="1.1" stroke-linecap="round" fill="none" opacity="0.9"/>`
      + `<path d="${dots(fuzz)}" stroke="#bfc3bd" stroke-width="3.6" stroke-linecap="round" fill="none"/>`;
  }
  return `<g transform="translate(${CX} 390) scale(1.2) translate(${-CX} -390)">${out}</g>`;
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
