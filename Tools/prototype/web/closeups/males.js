// Telling male from female at a stem joint, and picking off male flowers.
//
//   jointCloseUp({ sex, open, picked, seeded, seed })      JOINT_VIEW
//     sex     'female': a small pod with two pale hairs in a V
//             'male': grape-like balls, drop-shaped, hanging on stalks
//     seeded  'pale' or 'dark', a female only: her pod swollen and split round a seed, young or ripe
//     open    how far the male cluster has opened: false, true, or 0 to 1
//     picked  indexes into MALE_FLOWERS already picked off: a cut stalk stays
//   MALE_FLOWERS  [{ x, y, r }] in JOINT_VIEW units, for tapping one by one
//   openFlowers(open)  the indexes that are open (shedding) at that amount
//   maleCluster({ open, seed })  a small cluster around (0, 0), about 30 across,
//                                to lay on a bud or a plant
//
// Closed is a plain pointed drop on a pale stalk; open is a split five-point star with hanging
// yellow sacs and dust falling. One open cluster can seed a room.

import { COLOR, along, dots, f1, real, serratedLeaf, stream } from './kit.js';

export const JOINT_VIEW = [360, 380];
export const MALE_FLOWERS = [
  { x: 150, y: 108, r: 24 }, { x: 80, y: 190, r: 24 }, { x: 228, y: 194, r: 24 }, { x: 208, y: 108, r: 24 },
  { x: 131, y: 202, r: 24 }, { x: 282, y: 188, r: 24 }, { x: 118, y: 272, r: 24 }, { x: 236, y: 268, r: 24 },
];
// The order they open in.
const ORDER = [3, 0, 5, 1, 7, 2, 4, 6];
const NODE = [180, 228];
// The cluster: a stalk from the joint to each fork (bent through `via`), and
// from each fork the flowers in `buds` (indexes into MALE_FLOWERS), hanging.
// The last two hang straight from the joint.
const FORKS = [
  { at: [180, 62], via: [182, 140], buds: [0, 3] },
  { at: [106, 146], via: [150, 144], buds: [1, 4] },
  { at: [256, 144], via: [210, 144], buds: [2, 5] },
  { at: NODE, buds: [6, 7] },
];

const amount = (v) => (v === true ? 1 : Number.isFinite(v) ? Math.max(0, Math.min(1, v)) : 0);
export const openFlowers = (open) => ORDER.slice(0, Math.ceil(amount(open) * ORDER.length - 1e-9));

// One flower: closed, a drop hanging point down and leaning `tilt` degrees, or
// split open into a star.
function flower(x, y, r, open, turn, tilt) {
  if (!open) {
    const at = (dx, dy) => `${f1(x + dx * r)} ${f1(y + dy * r)}`;
    return `<path d="M${at(0, -0.85)}C${at(0.55, -0.85)} ${at(0.82, -0.35)} ${at(0.8, 0.15)}C${at(0.77, 0.66)} ${at(0.22, 0.8)} ${at(0, 1.18)}`
      + `C${at(-0.22, 0.8)} ${at(-0.77, 0.66)} ${at(-0.8, 0.15)}C${at(-0.82, -0.35)} ${at(-0.55, -0.85)} ${at(0, -0.85)}Z"`
      + ` fill="#ccdb4e" stroke="#1c220f" stroke-width="${f1(Math.max(0.9, r * 0.1))}" stroke-linejoin="round" transform="rotate(${f1(-tilt)} ${f1(x)} ${f1(y)})"/>`;
  }
  let petals = '';
  for (let i = 0; i < 5; i += 1) {
    const a = turn + i * 72;
    const [tx, ty] = along(x, y, a, r * 1.32);
    const [lx, ly] = along(x, y, a + 34, r * 0.8);
    const [rx, ry] = along(x, y, a - 34, r * 0.8);
    petals += `M${f1(x)} ${f1(y)}Q${f1(lx)} ${f1(ly)} ${f1(tx)} ${f1(ty)}Q${f1(rx)} ${f1(ry)} ${f1(x)} ${f1(y)}Z`;
  }
  let out = `<path d="${petals}" fill="#e3ebb0" stroke="#7d9444" stroke-width="${f1(r * 0.08)}" stroke-linejoin="round"/>`;
  let threads = '';
  let sacs = '';
  for (const [dx, dy] of [[-0.42, 0.52], [0, 0.78], [0.42, 0.5], [-0.2, 0.18], [0.24, 0.2]]) {
    const px = x + dx * r;
    const py = y + dy * r;
    threads += `M${f1(x)} ${f1(y)}Q${f1(px)} ${f1(y)} ${f1(px)} ${f1(py)}`;
    sacs += `<ellipse cx="${f1(px)}" cy="${f1(py + r * 0.16)}" rx="${f1(r * 0.14)}" ry="${f1(r * 0.3)}" fill="#f4d23c" stroke="#8a6d12" stroke-width="${f1(r * 0.06)}"/>`;
  }
  out += `<path d="${threads}" stroke="#8a9a4c" stroke-width="${f1(r * 0.07)}" fill="none"/>${sacs}`;
  return out;
}

// A few leaflets from one point, cut off by the edge of the close-up's world.
const leaflets = (x, y, fingers) => fingers.map(([angle, length]) => {
  const l = serratedLeaf(x, y, angle, length, length * 0.14, 0.15, 6);
  return `<path d="${l.d}" fill="${COLOR.leaf}" stroke="#2f5a29" stroke-width="1.4" stroke-linejoin="round"/><path d="${l.vein}" stroke="#a9cc84" stroke-width="1.2" fill="none"/>`;
}).join('');

function stemAndLeaves() {
  const [x, y] = NODE;
  return `<path d="M180 376C176 320 184 270 ${x} ${y}S172 90 184 18" stroke="${COLOR.stem}" stroke-width="30" stroke-linecap="round" fill="none"/>`
    + `<path d="M171 366C169 320 175 270 171 ${y}S165 100 176 30" stroke="#93b06a" stroke-width="5" stroke-linecap="round" fill="none"/>`
    // The leaf stalk and the side branch that make the joint.
    + `<path d="M${x} ${y + 14}Q122 290 78 310" stroke="${COLOR.stem}" stroke-width="13" stroke-linecap="round" fill="none"/>`
    + `<path d="M${x} ${y + 6}Q250 220 292 170" stroke="${COLOR.stem}" stroke-width="17" stroke-linecap="round" fill="none"/>`
    + leaflets(78, 310, [[154, 52], [240, 48], [198, 68]])
    + leaflets(292, 170, [[84, 46], [-18, 44], [32, 62]])
    + `<ellipse cx="${x}" cy="${y + 4}" rx="22" ry="16" fill="#7f9c58"/>`
    // The small pointed flaps at every joint, on males and females alike.
    + `<path d="M172 ${y + 6}Q134 ${y + 14} 112 ${y + 42}Q150 ${y + 36} 174 ${y + 20}Z" fill="#86a864" stroke="#4d6b35" stroke-width="1.5"/>`;
}

function female(random) {
  let out = '';
  // Two soft hairs leave the tip of the pod and part in a V.
  const tip = [148, 180];
  for (const [bend, end] of [[[106, 164], [60, 126]], [[144, 130], [126, 70]]]) {
    const path = `M${tip[0] + 3} ${tip[1] + 6}Q${bend[0]} ${bend[1]} ${end[0]} ${end[1]}`;
    out += `<path d="${path}" stroke="#8c8a70" stroke-width="11" stroke-linecap="round" fill="none"/>`
      + `<path d="${path}" stroke="${COLOR.hairEarly}" stroke-width="8" stroke-linecap="round" fill="none"/>`;
    let fuzz = '';
    for (let i = 0; i < 12; i += 1) {
      const t = 0.3 + i / 18;
      const u = 1 - t;
      const px = u * u * (tip[0] + 3) + 2 * u * t * bend[0] + t * t * end[0];
      const py = u * u * (tip[1] + 6) + 2 * u * t * bend[1] + t * t * end[1];
      fuzz += `M${f1(px)} ${f1(py)}l${f1((random() - 0.5) * 18)} ${f1(-3 - random() * 7)}`;
    }
    out += `<path d="${fuzz}" stroke="${COLOR.hairEarly}" stroke-width="1.6" stroke-linecap="round" fill="none"/>`;
  }
  // The pod in the crook: a swollen teardrop with a point.
  out += `<path d="M180 228C142 242 126 210 ${tip[0]} ${tip[1]}C186 182 206 214 180 228Z" fill="#a9cd72" stroke="#4d6b35" stroke-width="2.5" stroke-linejoin="round"/>`
    + `<path d="M${tip[0] + 4} ${tip[1] + 8}Q172 200 176 222" stroke="#c3e094" stroke-width="2" fill="none"/>`;
  const frost = [];
  for (let i = 0; i < 18; i += 1) frost.push([148 + random() * 34, 194 + random() * 27]);
  out += `<path d="${dots(frost)}" stroke="${COLOR.resin}" stroke-width="3" stroke-linecap="round" fill="none"/>`;
  return out;
}

// A pale stalk with a darker edge.
const stalks = (d, width, cap = 'round') => (d
  ? `<path d="${d}" stroke="#56702f" stroke-width="${width}" stroke-linecap="${cap}" fill="none"/><path d="${d}" stroke="#dce8ae" stroke-width="${f1(width * 0.55)}" stroke-linecap="${cap}" fill="none"/>`
  : '');

// Pollen has reached her: the hairs brown and shrivelled, the pod swollen and split round its
// seed. A ripe seed is dark and striped, a young one plain and pale.
function seededPod(ripe) {
  const dark = ripe === 'dark';
  let out = '';
  for (const path of ['M150 176q-26 -4 -34 -22q-4 -10 -14 -8', 'M156 172q-4 -26 -18 -34q-9 -6 -6 -16']) {
    out += `<path d="${path}" stroke="#4a2c12" stroke-width="8" stroke-linecap="round" fill="none"/><path d="${path}" stroke="#9a6430" stroke-width="5" stroke-linecap="round" fill="none"/>`;
  }
  out += '<path d="M182 236C130 258 96 214 154 168C204 176 232 220 182 236Z" fill="#a9cd72" stroke="#4d6b35" stroke-width="2.5" stroke-linejoin="round"/>';
  out += `<g transform="translate(160 208) rotate(-32)"><ellipse rx="21" ry="28" fill="${dark ? '#47290f' : '#ece3b4'}" stroke="${dark ? '#140a02' : '#8a8048'}" stroke-width="3"/>`
    + (dark ? '<path d="M-11 -12q10 6 7 17M2 -21q13 12 6 34M-12 8q7 3 8 13" stroke="#d0a866" stroke-width="3.5" stroke-linecap="round" fill="none"/>' : '')
    + `<ellipse cx="-8" cy="-10" rx="4" ry="7" fill="#fffbe6" fill-opacity="${dark ? 0.35 : 0.8}"/></g>`;
  // The pod's lips, which have opened round it.
  out += '<path d="M154 168C128 190 122 216 140 232C132 208 138 188 154 168Z M154 168C186 178 200 202 186 228C204 214 196 182 154 168Z" fill="#8db85a" stroke="#4d6b35" stroke-width="2" stroke-linejoin="round"/>';
  return out;
}

export function jointCloseUp(input) {
  const v = input || {};
  const random = stream(real(v.seed, 3));
  let out = stemAndLeaves();
  if (v.sex !== 'male') return out + (v.seeded ? seededPod(v.seeded) : female(random));

  const picked = new Set(Array.isArray(v.picked) ? v.picked : []);
  const open = new Set(openFlowers(v.open));
  const lean = (i) => (((i * 29) % 40) - 20) * 0.6;
  let main = '';
  let twigs = '';
  let stubs = '';
  let slices = '';
  let forks = '';
  for (const { at: [fx, fy], via, buds } of FORKS) {
    if (via) {
      main += `M${NODE[0]} ${NODE[1]}Q${via[0]} ${via[1]} ${fx} ${fy}`;
      forks += `<circle cx="${fx}" cy="${fy}" r="5" fill="#86a864" stroke="#4d6b35" stroke-width="1.5"/>`;
    }
    for (const i of buds) {
      const f = MALE_FLOWERS[i];
      // Where the stalk goes in: the top of a drop, the middle of a star. It
      // comes down on it from above, so the flower hangs.
      const [tx, ty] = open.has(i) ? [f.x, f.y] : along(f.x, f.y, 90 + lean(i), f.r * 0.8);
      const bend = [tx, Math.min(fy, f.y - f.r) - 14];
      if (picked.has(i)) {
        // What is left: a stump, cut flat across. Longer at the joint, to clear it.
        const far = Math.hypot(bend[0] - fx, bend[1] - fy);
        const [ux, uy] = [(bend[0] - fx) / far, (bend[1] - fy) / far];
        const long = via ? 15 : 30;
        const [ex, ey] = [fx + ux * long, fy + uy * long];
        stubs += `M${fx} ${fy}L${f1(ex)} ${f1(ey)}`;
        slices += `M${f1(ex - uy * 6)} ${f1(ey + ux * 6)}L${f1(ex + uy * 6)} ${f1(ey - ux * 6)}`;
      } else {
        twigs += `M${fx} ${fy}Q${f1(bend[0])} ${f1(bend[1])} ${f1(tx)} ${f1(ty)}`;
      }
    }
  }
  out += stalks(main, 10) + stalks(twigs, 6) + stalks(stubs, 8, 'butt') + forks
    + (slices ? `<path d="${slices}" stroke="#2b2110" stroke-width="4.5" fill="none"/>` : '');
  MALE_FLOWERS.forEach((f, i) => {
    // Made for a picked flower too, so the others' dust stays where it was.
    const dust = [];
    if (open.has(i)) {
      for (let k = 0; k < 22; k += 1) dust.push([f.x + (random() - 0.5) * 70, f.y + 14 + random() * 74]);
    }
    if (picked.has(i)) return;
    out += flower(f.x, f.y, f.r, open.has(i), 90 + (i * 29) % 40, lean(i));
    if (dust.length) out += `<path d="${dots(dust)}" stroke="#f7df6a" stroke-width="3.6" stroke-linecap="round" fill="none"/>`;
  });
  return out;
}

export function maleCluster(input) {
  const v = input || {};
  const random = stream(real(v.seed, 3));
  const share = amount(v.open);
  const spots = [[-9, -5], [8, -8], [0, 3], [-11, 9], [11, 7]];
  const open = Math.ceil(share * spots.length - 1e-9);
  let out = stalks(spots.map(([x, y]) => `M0 -13Q${x} -14 ${x} ${y - 5}`).join(''), 2.6);
  spots.forEach(([x, y], i) => { out += flower(x, y, 6.2, i >= spots.length - open, 90 + i * 23, x); });
  if (open) {
    const dust = [];
    for (let k = 0; k < 6 * open; k += 1) dust.push([(random() - 0.5) * 34, 4 + random() * 22]);
    out += `<path d="${dots(dust)}" stroke="#f7df6a" stroke-width="1.8" stroke-linecap="round" fill="none"/>`;
  }
  return out;
}

const joint = (title, input) => ({ group: 'Male or female', title, view: JOINT_VIEW, svg: () => jointCloseUp(input) });
const cluster = (title, input) => ({ group: 'Male or female', title, view: [60, 56], world: true, svg: () => `<g transform="translate(30 24)">${maleCluster(input)}</g>` });

export const gallery = [
  joint('Female: two pale hairs in a V', { sex: 'female' }),
  joint('Female: a pale seed', { sex: 'female', seeded: 'pale' }),
  joint('Female: a ripe seed', { sex: 'female', seeded: 'dark' }),
  joint('Male: closed balls', { sex: 'male' }),
  joint('Male: some open, shedding', { sex: 'male', open: 0.4 }),
  joint('Male: all open', { sex: 'male', open: true }),
  joint('Male: three picked off', { sex: 'male', picked: [0, 2, 4] }),
  joint('Male: all picked', { sex: 'male', picked: [0, 1, 2, 3, 4, 5, 6, 7] }),
  cluster('Small cluster, closed', {}),
  cluster('Small cluster, open', { open: true }),
];
