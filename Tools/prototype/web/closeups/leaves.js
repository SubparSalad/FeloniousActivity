// The close look at one fan leaf, for reading how the plant is doing.
//
//   leafCloseUp({ hunger, burn, droop, seed })
//     hunger  0 to 1: paler and narrower, the lowest fingers first, with green
//             veins left behind. They hang a little too
//     burn    0 to 1: too much food. Crisp dark tips that hook over, clawed
//             ends and a scorched edge
//     droop   0 to 1: the whole leaf hangs from a bent stalk (thirst)
//     seed    which leaf
//
// Fills viewBox "0 0 360 360" (LEAF_VIEW). No background: draw it on a panel.

import { COLOR, along, f1, lerp, mix, real, share, stream } from './kit.js';

export const LEAF_VIEW = [360, 360];
const STEPS = 22;

// [direction, length, half width] of each finger, outermost first.
const FINGERS = [[-18, 66, 11], [198, 66, 11], [21, 122, 18], [159, 122, 18], [55, 160, 23], [125, 160, 23], [90, 186, 26]];

// One finger. Its middle line is walked step by step so it can bend: `droop`
// pulls it towards the floor, a burnt tip hooks back on itself.
function finger(x, y, angle, length, halfWidth, droop, sag, burn, fill, edge, vein) {
  const way = Math.cos((angle * Math.PI) / 180) < -0.01 ? -1 : 1;
  const hookFrom = 1 - 0.28 * burn;
  const spine = [[x, y, angle]];
  let [px, py] = [x, y];
  for (let i = 1; i <= STEPS; i += 1) {
    const t = i / STEPS;
    let a = lerp(angle, way > 0 ? -90 : 270, Math.min(0.92, droop * t * 0.3 + sag * t * t * 0.55));
    if (burn > 0 && t > hookFrom) a += way * 180 * burn * ((t - hookFrom) / (1 - hookFrom));
    [px, py] = along(px, py, a, length / STEPS);
    spine.push([px, py, a]);
  }
  const side = (k, i) => {
    const t = i / STEPS;
    const tooth = i % 2 ? 1.16 : 0.82;
    const w = i === 0 || i === STEPS ? 0 : halfWidth * Math.sin(Math.PI * Math.pow(t, 0.75)) * tooth;
    const [sx, sy, a] = spine[i];
    return along(sx, sy, a + 90 * k, w);
  };
  const shape = (from) => {
    const left = [];
    const right = [];
    for (let i = from; i <= STEPS; i += 1) {
      left.push(side(1, i));
      right.unshift(side(-1, i));
    }
    return `M${[...left, ...right].map(([a, b]) => `${f1(a)} ${f1(b)}`).join('L')}Z`;
  };
  let out = `<path d="${shape(0)}" fill="${fill}" stroke="${edge}" stroke-width="1.5" stroke-linejoin="round"/>`;
  let veins = `M${spine.slice(0, STEPS - 1).map(([a, b]) => `${f1(a)} ${f1(b)}`).join('L')}`;
  for (let i = 4; i < STEPS - 5; i += 3) {
    const [sx, sy] = spine[i];
    for (const k of [1, -1]) {
      const [ex, ey] = side(k, i + 3);
      veins += `M${f1(sx)} ${f1(sy)}L${f1(lerp(sx, ex, 0.75))} ${f1(lerp(sy, ey, 0.75))}`;
    }
  }
  out += `<path d="${veins}" stroke="${vein}" stroke-width="1.5" stroke-linecap="round" stroke-linejoin="round" fill="none"/>`;

  if (burn > 0) {
    // The scorched part: from a point that moves down the finger as it worsens.
    const from = Math.max(8, Math.round(STEPS * (0.95 - 0.43 * burn)));
    out += `<path d="${shape(from)}" fill="${COLOR.crisp}" stroke="#a8652c" stroke-width="2.2" stroke-linejoin="round"/>`;
    const [hx, hy] = spine[from];
    let crack = `M${f1(hx)} ${f1(hy)}`;
    for (let i = from + 2; i < STEPS; i += 2) crack += `L${f1(spine[i][0])} ${f1(spine[i][1])}`;
    out += `<path d="${crack}" stroke="#c08a4c" stroke-width="1.2" fill="none"/>`;
    // The pale folded-up edge of a clawed end.
    const fold = [];
    for (let i = from - 5; i <= from + 2; i += 1) fold.push(side(way, i));
    out += `<path d="M${fold.map(([a, b]) => `${f1(a)} ${f1(b)}`).join('L')}" stroke="#d9c27a" stroke-width="${f1(1 + 3 * burn)}" stroke-linecap="round" stroke-linejoin="round" fill="none"/>`;
  }
  return out;
}

export function leafCloseUp(input = {}) {
  const hunger = share(input.hunger, 0);
  const burn = share(input.burn, 0);
  const droop = share(input.droop, 0);
  const random = stream(real(input.seed, 5));

  const x = 180;
  const y = lerp(246, 122, droop);
  let out = `<path d="M180 352C${f1(180 - 4)} 310 ${f1(180 - 40 * droop)} ${f1(y - 70 * droop + 40 * (1 - droop))} ${x} ${f1(y)}" stroke="${mix(COLOR.stem, '#b9b45e', hunger)}" stroke-width="9" stroke-linecap="round" fill="none"/>`;

  FINGERS.forEach(([angle, length, halfWidth], i) => {
    const outer = 1 - Math.floor(i / 2) / 3; // 1 for the lowest pair, 0 for the middle
    const pale = share(hunger * (0.75 + 0.6 * outer));
    const green = mix(COLOR.leaf, i % 2 ? COLOR.leafDark : '#6aa94c', 0.25);
    const fill = mix(mix(green, '#e6df8e', pale * 1.1), COLOR.straw, Math.max(0, hunger - 0.7) * outer * 2.4);
    const edge = mix('#2f5a29', '#9c8c38', pale);
    const vein = mix('#a9cc84', '#6f9140', pale);
    // Hanging, the fingers gather under the end of the stalk.
    const hang = -90 + (90 - angle) * 0.82 + (i === 6 ? 6 : 0);
    const base = lerp(angle, angle > 90 ? 360 + hang : hang, droop * droop) + (random() - 0.5) * 5;
    const long = length * (0.96 + random() * 0.08) * (1 - 0.14 * hunger * outer);
    const wide = halfWidth * (1 - 0.3 * pale) * (1 - 0.34 * droop);
    const inward = angle > 90 ? 360 + hang : hang;
    const dir = droop > 0.5 ? (Math.abs(base - inward) < 1 ? inward : base) : base;
    out += finger(x, y, dir, long, wide, droop, pale * 0.6, burn * (0.8 + random() * 0.2), fill, edge, vein);
  });
  out += `<circle cx="${x}" cy="${f1(y)}" r="6" fill="${mix(COLOR.stem, '#b9b45e', hunger)}"/>`;
  // As big as the panel allows.
  const grow = lerp(1.12, 1.2, droop);
  return `<g transform="translate(180 352) scale(${f1(grow)}) translate(-180 -352)">${out}</g>`;
}

const shot = (title, input) => ({ group: 'Leaf close look', title, view: LEAF_VIEW, svg: () => leafCloseUp(input) });

export const gallery = [
  shot('Healthy', {}),
  shot('A little hungry', { hunger: 0.45 }),
  shot('Very hungry: pale and thin', { hunger: 1 }),
  shot('A little overfed: brown tips', { burn: 0.4 }),
  shot('Badly overfed: curled, crisp', { burn: 1 }),
  shot('Hungry and burnt', { hunger: 0.8, burn: 0.8 }),
  shot('Drooping: thirsty', { droop: 1 }),
];
