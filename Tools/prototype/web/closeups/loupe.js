// The hand lens: the resin heads on a ripening bud, seen big.
//
//   loupeView({ clear, cloudy, amber, hairs, seed })
//     clear, cloudy, amber  shares of the heads in each state. Any scale: they
//                           are divided by their sum. None given: mostly cloudy
//     hairs                 share of the long pistil hairs that have turned,
//                           0 to 1: pale and straight, then orange and curled
//     seed                  which patch of bud
//
// Clear (early) is a see-through ring, cloudy (peak) a solid milky ball, amber
// (fading) a smaller solid ball with a dark dot, so it reads without colour.
// Fills viewBox "0 0 360 360" (LOUPE_VIEW). Everything stays inside the lens.

import { COLOR, clamp, f1, mix, real, share, stream } from './kit.js';

export const LOUPE_VIEW = [360, 360];
const C = 180;
const R = 168;

export function headCounts(input, total) {
  let w = [input.clear, input.cloudy, input.amber].map((v) => Math.max(0, real(v, 0)));
  if (!(w[0] + w[1] + w[2] > 0)) w = [0.15, 0.7, 0.15];
  const sum = w[0] + w[1] + w[2];
  const exact = w.map((v) => (v / sum) * total);
  const counts = exact.map(Math.floor);
  const order = [0, 1, 2].sort((a, b) => (exact[b] - counts[b]) - (exact[a] - counts[a]));
  for (let i = 0; counts[0] + counts[1] + counts[2] < total; i += 1) counts[order[i % 3]] += 1;
  return counts;
}

// The part of the lens below a bumpy ridge running at height y.
function ridge(y, bumps, lift, random) {
  const half = Math.sqrt(R * R - (y - C) * (y - C));
  const from = C - half;
  const step = (2 * half) / bumps;
  let d = `M${f1(from)} ${f1(y)}`;
  for (let i = 0; i < bumps; i += 1) {
    // Kept under the rim where the lens is narrow at the top.
    d += `Q${f1(from + step * (i + 0.5))} ${f1(y - lift * (0.6 + random() * 0.8))} ${f1(from + step * (i + 1))} ${f1(y)}`;
  }
  return `${d}A${R} ${R} 0 ${y < C ? 1 : 0} 1 ${f1(from)} ${f1(y)}Z`;
}

function head(kind, x, y, r) {
  if (kind === 0) {
    return `<circle cx="${f1(x)}" cy="${f1(y)}" r="${f1(r)}" fill="#dcecff" fill-opacity="0.1" stroke="#e6f1ff" stroke-width="2.4"/>`
      + `<path d="M${f1(x - r * 0.55)} ${f1(y - r * 0.1)}A${f1(r * 0.6)} ${f1(r * 0.6)} 0 0 1 ${f1(x - r * 0.1)} ${f1(y - r * 0.55)}" stroke="#fff" stroke-width="2.2" stroke-linecap="round" fill="none"/>`;
  }
  if (kind === 1) {
    return `<circle cx="${f1(x)}" cy="${f1(y)}" r="${f1(r)}" fill="#e4e6da" stroke="#fbfcf5" stroke-width="1.6"/>`
      + `<circle cx="${f1(x - r * 0.2)}" cy="${f1(y - r * 0.2)}" r="${f1(r * 0.55)}" fill="#fbfcf6"/>`;
  }
  const s = r * 0.82;
  return `<circle cx="${f1(x)}" cy="${f1(y)}" r="${f1(s)}" fill="${COLOR.amber}" stroke="#f0bd5e" stroke-width="1.6"/>`
    + `<circle cx="${f1(x)}" cy="${f1(y)}" r="${f1(s * 0.34)}" fill="${COLOR.crisp}"/>`;
}

function pistil(x, y, way, length, turned) {
  if (!turned) {
    return `M${f1(x)} ${f1(y)}q${f1(way * length * 0.1)} ${f1(-length * 0.6)} ${f1(way * length * 0.42)} ${f1(-length)}`;
  }
  // Turned: a wavy hair that hooks over at the end.
  const u = length * 0.2;
  return `M${f1(x)} ${f1(y)}q${f1(-way * u)} ${f1(-u * 1.6)} ${f1(way * u * 0.4)} ${f1(-u * 2.8)}`
    + `t${f1(way * u * 1.2)} ${f1(-u * 1.8)}q${f1(way * u * 1.3)} ${f1(-u * 0.4)} ${f1(way * u)} ${f1(u * 0.9)}`;
}

export function loupeView(input = {}) {
  const random = stream(real(input.seed, 11));
  const turnedShare = share(input.hairs, 0.6);

  // Three rows of heads, far to near.
  const rows = [
    { ground: 128, lift: 26, xs: [88, 122, 157, 193, 229, 266], top: 66, r: 12.5, fill: '#35522c', edge: '#4d7040' },
    { ground: 214, lift: 30, xs: [51, 92, 134, 178, 222, 266, 308], top: 142, r: 15.5, fill: '#4c7338', edge: '#74a052' },
    { ground: 286, lift: 34, xs: [65, 110, 158, 204, 250, 296], top: 226, r: 19, fill: '#6a9a48', edge: '#9cc96a' },
  ];
  const total = rows.reduce((n, row) => n + row.xs.length, 0);
  const counts = headCounts(input, total);
  const kinds = counts.flatMap((n, kind) => Array(n).fill(kind));
  for (let i = kinds.length - 1; i > 0; i -= 1) {
    const j = Math.floor(random() * (i + 1));
    [kinds[i], kinds[j]] = [kinds[j], kinds[i]];
  }

  const hairCount = 14;
  const turned = [...Array(hairCount).keys()].map((i) => ((i * 9) % hairCount) < Math.round(turnedShare * hairCount));

  let out = `<circle cx="${C}" cy="${C}" r="${R}" fill="#121b14"/>`;
  let next = 0;
  let h = 0;
  rows.forEach((row, level) => {
    out += `<path d="${ridge(row.ground, 6 - level, row.lift, random)}" fill="${row.fill}" stroke="${row.edge}" stroke-width="2"/>`;
    let speck = '';
    for (let i = 0; i < 16; i += 1) {
      const x = 62 + random() * 236;
      const y = row.ground + 4 + random() * 36;
      // Only inside the lens: the bottom ridge is narrow.
      if (Math.hypot(x + 6 - C, y - C) < R - 14) speck += `M${f1(x)} ${f1(y)}q5 -6 11 -2`;
    }
    out += `<path d="${speck}" stroke="${row.edge}" stroke-width="2" stroke-linecap="round" fill="none" opacity="0.7"/>`;

    // Pistil hairs rise from this ridge, between the heads.
    const spots = [[[104, 1], [246, -1], [176, 1], [216, -1]], [[72, -1], [156, 1], [200, -1], [286, 1], [112, 1]], [[88, -1], [180, 1], [272, 1], [134, -1], [228, -1]]][level];
    const strands = ['', ''];
    for (const [x, way] of spots) {
      const t = turned[h] ? 1 : 0;
      strands[t] += pistil(x + (random() - 0.5) * 8, row.ground + 8, way, 46 + level * 10 + random() * 12, t);
      h += 1;
    }
    strands.forEach((d, t) => {
      if (d) out += `<path d="${d}" stroke="${t ? COLOR.hair : COLOR.hairEarly}" stroke-width="${f1(2.4 + level * 0.6)}" stroke-linecap="round" fill="none"/>`;
    });

    row.xs.forEach((baseX, i) => {
      const x = baseX + (random() - 0.5) * 7;
      const y = row.top + (i % 2) * 14 + (random() - 0.5) * 10 + (level === 0 && (i === 0 || i === 5) ? 10 : 0);
      const kind = kinds[next];
      next += 1;
      const footX = x + (random() - 0.5) * 16;
      const footY = row.ground + 6;
      const midX = (x + footX) / 2 + (random() - 0.5) * 12;
      const stalk = `M${f1(footX)} ${f1(footY)}Q${f1(midX)} ${f1((y + footY) / 2)} ${f1(x)} ${f1(y + row.r * 0.8)}`;
      out += `<path d="${stalk}" stroke="${mix('#c9d6b4', row.fill, (2 - level) * 0.2)}" stroke-width="${f1(row.r * 0.34)}" stroke-linecap="round" fill="none"/>`;
      out += head(kind, x, y, row.r);
    });
  });

  // The lens rim sits on top of everything.
  out += `<circle cx="${C}" cy="${C}" r="${R + 3}" fill="none" stroke="${COLOR.object}" stroke-width="12"/>`
    + `<circle cx="${C}" cy="${C}" r="${R - 3}" fill="none" stroke="${COLOR.line}" stroke-width="2"/>`
    + `<path d="M46 122A146 146 0 0 1 122 46" stroke="#fff" stroke-width="5" stroke-linecap="round" fill="none" opacity="0.35"/>`;
  return out;
}

const shot = (title, input) => ({ group: 'Hand lens', title, view: LOUPE_VIEW, svg: () => loupeView(input) });

export const gallery = [
  shot('Early: nearly all clear, pale hairs', { clear: 0.9, cloudy: 0.1, amber: 0, hairs: 0.1 }),
  shot('Getting there: clear and cloudy', { clear: 0.5, cloudy: 0.5, amber: 0, hairs: 0.4 }),
  shot('Peak: mostly cloudy', { clear: 0.05, cloudy: 0.85, amber: 0.1, hairs: 0.7 }),
  shot('Fading: much amber', { clear: 0, cloudy: 0.35, amber: 0.65, hairs: 1 }),
];
