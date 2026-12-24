// The close look at one fan leaf, for reading how the plant is doing.
//
//   leafCloseUp({ hunger, burn, droop, seed })
//     hunger  0 to 1: short of nitrogen. The whole leaf pales to yellow, veins
//             too, the lowest two pairs first: they are pale and hanging by 0.2
//             while the upper fingers are still deep green
//     burn    0 to 1: too much food. A scorched edge, a ragged yellow margin,
//             then crisp brown tips that hook over
//     droop   0 to 1: the stalk arches over and the whole leaf hangs from it.
//             The soil is too dry or too wet: both do this
//     young   a seedling's leaf: only the middle three fingers
//     seed    which leaf
//
// Fills viewBox "0 0 360 360" (LEAF_VIEW). No background: draw it on a panel.

import { COLOR, along, dots, f1, lerp, mix, real, share, stream } from './kit.js';

export const LEAF_VIEW = [360, 360];
const STEPS = 22;
const VEIN = '#a9cc84';
const VEIN_PALE = '#f7f0b4'; // the veins of a hungry leaf yellow with it

// [direction, length, half width] of each finger, outermost first.
const FINGERS = [[-18, 66, 11], [198, 66, 11], [21, 122, 18], [159, 122, 18], [55, 160, 23], [125, 160, 23], [90, 186, 26]];

// One finger. Its middle line is walked step by step so it can bend: `droop`
// and `sag` pull the far end towards the floor first, a burnt tip hooks back
// on itself. `rest` is where the finger points on an upright leaf: it settles
// which side the finger falls to.
function finger({ x, y, angle, rest, length, halfWidth, droop, bend, splay, sag, burn, pale, fill, edge }) {
  const way = Math.cos((rest * Math.PI) / 180) < -0.01 ? -1 : 1;
  // The last steps are the burnt ones: two at the first hint, half of them at worst.
  const burnt = burn > 0 ? Math.round(2 + 8 * burn) : 0;
  const from = STEPS - burnt;
  const spine = [[x, y, angle]];
  let [px, py] = [x, y];
  for (let i = 1; i <= STEPS; i += 1) {
    const t = i / STEPS;
    let a = lerp(angle, way > 0 ? -90 + splay : 270 - splay, Math.min(0.95, bend * t * 1.6 + sag * t * t * 0.55));
    // Upright, a burnt tip claws upwards. Hanging, it curls in underneath.
    if (i > from) a += way * (20 + 28 * burn) * Math.min(1, burn * 8) * (1 - 1.7 * droop) * ((i - from) / burnt);
    [px, py] = along(px, py, a, length / STEPS);
    spine.push([px, py, a]);
  }
  const side = (k, i) => {
    const t = i / STEPS;
    // Teeth. Where it is burnt the edge is ragged and the leaf has shrivelled.
    const tooth = i > from ? (i % 2 ? 1.32 : 0.68) * (1 - 0.2 * burn) : (i % 2 ? 1.16 : 0.82);
    const w = i === 0 || i === STEPS ? 0 : halfWidth * Math.sin(Math.PI * Math.pow(t, 0.75)) * tooth;
    const [sx, sy, a] = spine[i];
    return along(sx, sy, a + 90 * k, w);
  };
  const line = (points) => `M${points.map(([a, b]) => `${f1(a)} ${f1(b)}`).join('L')}`;
  const steps = (a, b) => Array.from({ length: b - a + 1 }, (_, n) => a + n);
  const edgeLine = (k, a, b) => line(steps(a, b).map((i) => side(k, i)));
  const shape = (a, b) => `${line([...steps(a, b).map((i) => side(1, i)), ...steps(a, b).reverse().map((i) => side(-1, i))])}Z`;

  let out = `<path d="${shape(0, STEPS)}" fill="${fill}" stroke="${edge}" stroke-width="1.5" stroke-linejoin="round"/>`;
  const midrib = line(spine.slice(0, STEPS - 1));
  let branches = '';
  for (let i = 4; i < STEPS - 5; i += 3) {
    const [sx, sy] = spine[i];
    for (const k of [1, -1]) {
      const [ex, ey] = side(k, i + 3);
      branches += `M${f1(sx)} ${f1(sy)}L${f1(lerp(sx, ex, 0.75))} ${f1(lerp(sy, ey, 0.75))}`;
    }
  }
  const vein = (d, colour, width) => `<path d="${d}" stroke="${colour}" stroke-width="${f1(width)}" stroke-linecap="round" stroke-linejoin="round" fill="none"/>`;
  out += vein(midrib + branches, mix(VEIN, VEIN_PALE, pale), 1.5);

  if (burn > 0) {
    const band = from - 1 - Math.round(burn);
    // A torn line across the finger, from one edge to the other: scorch never
    // stops straight.
    // (The two never cross: `jags` are in steps along the finger.)
    const torn = (i, jags) => jags.map((jag, n) => {
      const [ax, ay] = side(1, i);
      const [bx, by] = side(-1, i);
      const u = (n + 1) / 6;
      return along(lerp(ax, bx, u), lerp(ay, by, u), spine[i][2], (jag * length) / STEPS);
    });
    const crisp = torn(from, [0.5, -0.7, 0.6, -0.4, 0.8]);
    const yellow = torn(band, [-1.1, 0.2, -1.3, 0.4, -0.6]);
    const edgeOf = (k, a, b) => steps(a, b).map((i) => side(k, i));
    out += `<path d="${line([...edgeOf(1, band, from), ...crisp, ...edgeOf(-1, band, from).reverse(), ...[...yellow].reverse()])}Z" fill="#e8cf5a"/>`;
    // The scorch creeping down both edges.
    out += `<path d="${edgeLine(1, band - 3, from)}${edgeLine(-1, band - 3, from)}" stroke="#c4782c" stroke-width="${f1(1.6 + 2 * burn)}" stroke-linecap="round" stroke-linejoin="round" fill="none"/>`;
    out += `<path d="${line([...edgeOf(1, from, STEPS), ...edgeOf(-1, from, STEPS).reverse(), ...[...crisp].reverse()])}Z" fill="#8a481c" stroke="#e39a48" stroke-width="2.2" stroke-linejoin="round"/>`;
    out += `<path d="${line(spine.slice(from, STEPS))}" stroke="#e3a866" stroke-width="1.2" fill="none"/>`;
    // Crumbs: dark flecks, one side and then the other.
    const flecks = steps(from + 1, STEPS - 2).map((i) => {
      const [ex, ey] = side(i % 2 ? 1 : -1, i);
      return [lerp(spine[i][0], ex, 0.55), lerp(spine[i][1], ey, 0.55)];
    });
    if (flecks.length) out += `<path d="${dots(flecks)}" stroke="${COLOR.crisp}" stroke-width="${f1(2.5 + 1.5 * burn)}" stroke-linecap="round" fill="none"/>`;
  }
  return out;
}

export function leafCloseUp(input = {}) {
  const v = input || {};
  const hunger = share(v.hunger, 0);
  const burn = share(v.burn, 0);
  const droop = share(v.droop, 0);
  const random = stream(real(v.seed, 5));

  // Where the fingers meet. Drooping, the stalk climbs, arches over and hands
  // the leaf down from its end.
  const x = lerp(180, 218, droop * droop);
  const y = lerp(246, 138, droop);
  const stalk = mix(COLOR.stem, '#c2ba5c', hunger);
  let out = `<path d="M${f1(lerp(180, 124, droop))} 352C${f1(lerp(176, 108, droop))} ${f1(lerp(318, 140, droop))} ${f1(lerp(180, 206, droop))} ${f1(lerp(282, 34, droop))} ${f1(x)} ${f1(y)}" stroke="${stalk}" stroke-width="9" stroke-linecap="round" fill="none"/>`;

  FINGERS.forEach(([rest, length, halfWidth], i) => {
    const pair = Math.floor(i / 2); // 0 is the lowest pair, 3 the middle finger
    const middle = pair === 3;
    if (v.young && pair < 2) return;
    // Hunger starts at the bottom of the leaf and works up.
    const pale = share((hunger - [0, 0.03, 0.22, 0.4][pair]) / [0.22, 0.24, 0.5, 0.6][pair]);
    const green = mix(COLOR.leaf, i % 2 ? COLOR.leafDark : '#6aa94c', 0.25);
    let fill = mix(green, '#eadf6e', pale);
    if (pair < 2) fill = mix(fill, COLOR.straw, (hunger - 0.6) * (pair ? 1.2 : 2.5));
    // The middle finger tips towards us, getting shorter until it is end on,
    // then comes out underneath, pointing down. Below 0 means it has flipped.
    const facing = droop < 0.35 ? 1 - droop / 0.35 : -Math.min(1, (droop - 0.35) / 0.3);
    let angle;
    if (middle) angle = facing < 0 ? -84 : rest;
    else {
      // Half way, the fingers hang as an open fan, 20 degrees or so apart. Fully
      // drooped they fold down under the stalk like a shut umbrella.
      const fan = rest > 90 ? [252, 228, 204][pair] : [-72, -48, -24][pair];
      const shut = (rest > 90 ? 270 : -90) + (90 - rest) * 0.72;
      angle = droop < 0.5 ? lerp(rest, fan, droop * 2) : lerp(fan, shut, (droop * 2 - 1) ** 2);
    }
    out += finger({
      x,
      y,
      rest,
      angle: angle + (random() - 0.5) * 5,
      length: length * (0.96 + random() * 0.08) * (1 - 0.05 * pale * (4 - pair))
        * (middle ? Math.abs(facing) : 1) * (1 - (middle ? 0.15 : 0.08) * Math.sin(Math.PI * droop)),
      // Thinner half way, where the fingers would otherwise merge into two wings.
      halfWidth: halfWidth * (1 - 0.32 * pale) * (1 - 0.26 * droop)
        * (middle ? Math.min(1, Math.abs(facing) * 3) : 1 - 0.34 * Math.sin(Math.PI * droop)),
      droop,
      // Pointing up, the middle finger foreshortens instead of bending over.
      bend: middle && facing > 0 ? 0 : droop ** 3,
      // Hanging tips still fan out a little, so the fingers can be counted.
      splay: droop * Math.abs(90 - rest) * 0.22,
      sag: pale * [0.9, 0.85, 0.35, 0][pair],
      burn: burn * (0.8 + random() * 0.2),
      pale,
      fill,
      edge: mix('#2f5a29', '#a8923a', pale),
    });
  });
  out += `<circle cx="${f1(x)}" cy="${f1(y)}" r="6" fill="${stalk}"/>`;
  // As big as the panel allows: half drooped, the fingers reach furthest.
  const grow = 1.12 + 0.08 * droop ** 3 - 0.06 * Math.sin(Math.PI * droop);
  return `<g transform="translate(180 352) scale(${Math.round(grow * 10000) / 10000}) translate(-180 -352)">${out}</g>`;
}

const shot = (title, input) => ({ group: 'Leaf close look', title, view: LEAF_VIEW, svg: () => leafCloseUp(input) });

export const gallery = [
  shot('Healthy', {}),
  shot('A seedling\'s first leaf', { young: true }),
  shot('A little hungry', { hunger: 0.45 }),
  shot('Very hungry: pale and thin', { hunger: 1 }),
  shot('A little overfed: brown tips', { burn: 0.4 }),
  shot('Badly overfed: curled, crisp', { burn: 1 }),
  shot('Hungry and burnt', { hunger: 0.8, burn: 0.8 }),
  shot('Drooping: too dry or too wet', { droop: 1 }),
];
