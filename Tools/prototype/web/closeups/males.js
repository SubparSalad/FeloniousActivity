// Telling male from female at a stem joint, and picking off male flowers.
//
//   jointCloseUp({ sex, open, picked, seed })      JOINT_VIEW
//     sex     'female': a small pod with two pale hairs in a V
//             'male': balls on short stalks
//     open    how far the male cluster has opened: false, true, or 0 to 1
//     picked  indexes into MALE_FLOWERS already picked off: a cut stalk stays
//   MALE_FLOWERS  [{ x, y, r }] in JOINT_VIEW units, for tapping one by one
//   openFlowers(open)  the indexes that are open (shedding) at that amount
//   maleCluster({ open, seed })  a small cluster around (0, 0), about 30 across,
//                                to lay on a bud or a plant
//
// Closed is a smooth round ball; open is a split five-point star with hanging
// yellow sacs and dust falling. One open cluster can seed a room.

import { COLOR, along, dots, f1, real, serratedLeaf, stream } from './kit.js';

export const JOINT_VIEW = [360, 380];
export const MALE_FLOWERS = [
  { x: 176, y: 92, r: 24 }, { x: 110, y: 128, r: 24 }, { x: 250, y: 124, r: 24 }, { x: 166, y: 166, r: 24 },
  { x: 86, y: 200, r: 24 }, { x: 250, y: 200, r: 24 }, { x: 126, y: 256, r: 24 }, { x: 222, y: 270, r: 24 },
];
// The order they open in.
const ORDER = [3, 0, 5, 1, 7, 2, 4, 6];
const NODE = [180, 228];

const amount = (v) => (v === true ? 1 : Number.isFinite(v) ? Math.max(0, Math.min(1, v)) : 0);
export const openFlowers = (open) => ORDER.slice(0, Math.ceil(amount(open) * ORDER.length - 1e-9));

// One closed bud: a ball with seams, or one split open into a star.
function flower(x, y, r, open, turn) {
  if (!open) {
    return `<circle cx="${f1(x)}" cy="${f1(y)}" r="${f1(r)}" fill="#b4cf72" stroke="#5f7f35" stroke-width="${f1(r * 0.09)}"/>`
      + `<path d="M${f1(x - r * 0.1)} ${f1(y - r)}Q${f1(x - r * 0.75)} ${f1(y)} ${f1(x - r * 0.05)} ${f1(y + r)}M${f1(x + r * 0.15)} ${f1(y - r * 0.98)}Q${f1(x + r * 0.7)} ${f1(y)} ${f1(x + r * 0.1)} ${f1(y + r * 0.98)}" stroke="#6f913d" stroke-width="${f1(r * 0.08)}" fill="none"/>`
      + `<circle cx="${f1(x - r * 0.42)}" cy="${f1(y - r * 0.45)}" r="${f1(r * 0.18)}" fill="#e6f2bd"/>`;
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

const stalkPath = (x, y, fx, fy) => `M${f1(x)} ${f1(y)}Q${f1((x + fx) / 2)} ${f1(Math.min(y, fy) - 18)} ${f1(fx)} ${f1(fy)}`;

function stemAndLeaves() {
  const [x, y] = NODE;
  const leaf = serratedLeaf(62, 318, 196, 56, 16, 0.3);
  const leaf2 = serratedLeaf(300, 164, 30, 54, 15, 0.3);
  return `<path d="M180 376C176 320 184 270 ${x} ${y}S172 90 184 18" stroke="${COLOR.stem}" stroke-width="30" stroke-linecap="round" fill="none"/>`
    + `<path d="M171 366C169 320 175 270 171 ${y}S165 100 176 30" stroke="#93b06a" stroke-width="5" stroke-linecap="round" fill="none"/>`
    // The leaf stalk and the side branch that make the joint.
    + `<path d="M${x} ${y + 14}Q116 292 62 318" stroke="${COLOR.stem}" stroke-width="13" stroke-linecap="round" fill="none"/>`
    + `<path d="M${x} ${y + 6}Q252 220 300 164" stroke="${COLOR.stem}" stroke-width="17" stroke-linecap="round" fill="none"/>`
    + [leaf, leaf2].map((l) => `<path d="${l.d}" fill="${COLOR.leaf}" stroke="#2f5a29" stroke-width="1.6" stroke-linejoin="round"/><path d="${l.vein}" stroke="#a9cc84" stroke-width="1.4" fill="none"/>`).join('')
    + `<ellipse cx="${x}" cy="${y + 4}" rx="22" ry="16" fill="#7f9c58"/>`
    // The small pointed flaps at every joint, on males and females alike.
    + `<path d="M172 ${y + 6}Q134 ${y + 14} 112 ${y + 42}Q150 ${y + 36} 174 ${y + 20}Z" fill="#86a864" stroke="#4d6b35" stroke-width="1.5"/>`;
}

function female(random) {
  let out = '';
  // Two soft hairs leave the tip of the pod and part in a V.
  const tip = [148, 176];
  for (const [bend, end] of [[[96, 168], [68, 104]], [[160, 128], [142, 68]]]) {
    const path = `M${tip[0] + 4} ${tip[1] + 8}Q${bend[0]} ${bend[1]} ${end[0]} ${end[1]}`;
    out += `<path d="${path}" stroke="#8c8a70" stroke-width="10" stroke-linecap="round" fill="none"/>`
      + `<path d="${path}" stroke="${COLOR.hairEarly}" stroke-width="7" stroke-linecap="round" fill="none"/>`;
    let fuzz = '';
    for (let i = 0; i < 12; i += 1) {
      const t = 0.3 + i / 18;
      const u = 1 - t;
      const px = u * u * (tip[0] + 4) + 2 * u * t * bend[0] + t * t * end[0];
      const py = u * u * (tip[1] + 8) + 2 * u * t * bend[1] + t * t * end[1];
      fuzz += `M${f1(px)} ${f1(py)}l${f1((random() - 0.5) * 16)} ${f1(-3 - random() * 7)}`;
    }
    out += `<path d="${fuzz}" stroke="${COLOR.hairEarly}" stroke-width="1.5" stroke-linecap="round" fill="none"/>`;
  }
  // The pod in the crook: a swollen teardrop with a point.
  out += `<path d="M180 228C142 242 126 208 ${tip[0]} ${tip[1]}C186 180 206 214 180 228Z" fill="#a9cd72" stroke="#4d6b35" stroke-width="2.5" stroke-linejoin="round"/>`
    + `<path d="M${tip[0] + 4} ${tip[1] + 8}Q172 198 176 222" stroke="#c3e094" stroke-width="2" fill="none"/>`;
  const frost = [];
  for (let i = 0; i < 18; i += 1) frost.push([148 + random() * 34, 192 + random() * 28]);
  out += `<path d="${dots(frost)}" stroke="${COLOR.resin}" stroke-width="3" stroke-linecap="round" fill="none"/>`;
  return out;
}

export function jointCloseUp(input = {}) {
  const random = stream(real(input.seed, 3));
  let out = stemAndLeaves();
  if (input.sex !== 'male') return out + female(random);

  const picked = new Set(Array.isArray(input.picked) ? input.picked : []);
  const open = new Set(openFlowers(input.open));
  const [x, y] = NODE;
  let stalks = '';
  MALE_FLOWERS.forEach((f, i) => {
    if (!picked.has(i)) stalks += stalkPath(x, y, f.x, f.y);
  });
  if (stalks) out += `<path d="${stalks}" stroke="#4d6b35" stroke-width="7" stroke-linecap="round" fill="none"/><path d="${stalks}" stroke="#a3c272" stroke-width="3.5" stroke-linecap="round" fill="none"/>`;
  MALE_FLOWERS.forEach((f, i) => {
    if (picked.has(i)) {
      // What is left: a short stalk with a pale cut end.
      const ex = x + (f.x - x) * 0.38;
      const ey = y + (f.y - y) * 0.38 - 8;
      out += `<path d="M${x} ${y}L${f1(ex)} ${f1(ey)}" stroke="#86a864" stroke-width="7" stroke-linecap="round"/><circle cx="${f1(ex)}" cy="${f1(ey)}" r="4.5" fill="#e9efc9" stroke="#4d6b35" stroke-width="1.5"/>`;
      return;
    }
    out += flower(f.x, f.y, f.r, open.has(i), 90 + (i * 29) % 40);
    if (open.has(i)) {
      const dust = [];
      for (let k = 0; k < 22; k += 1) dust.push([f.x + (random() - 0.5) * 70, f.y + 14 + random() * 74]);
      out += `<path d="${dots(dust)}" stroke="#f7df6a" stroke-width="3.6" stroke-linecap="round" fill="none"/>`;
    }
  });
  return out;
}

export function maleCluster(input = {}) {
  const random = stream(real(input.seed, 3));
  const share = amount(input.open);
  const spots = [[-9, -5], [8, -8], [0, 3], [-11, 9], [11, 7]];
  const open = Math.ceil(share * spots.length - 1e-9);
  let out = `<path d="${spots.map(([x, y]) => `M0 -12Q${x} -10 ${x} ${y}`).join('')}" stroke="#4d6b35" stroke-width="1.6" fill="none"/>`;
  spots.forEach(([x, y], i) => { out += flower(x, y, 6.2, i >= spots.length - open, 90 + i * 23); });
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
  joint('Male: closed balls', { sex: 'male' }),
  joint('Male: some open, shedding', { sex: 'male', open: 0.4 }),
  joint('Male: all open', { sex: 'male', open: true }),
  joint('Male: three picked off', { sex: 'male', picked: [0, 2, 4] }),
  joint('Male: all picked', { sex: 'male', picked: [0, 1, 2, 3, 4, 5, 6, 7] }),
  cluster('Small cluster, closed', {}),
  cluster('Small cluster, open', { open: true }),
];
