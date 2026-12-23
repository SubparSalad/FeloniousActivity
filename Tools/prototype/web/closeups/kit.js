// What the close-up drawings share: colours, a repeatable random stream and a
// few shapes. Every file in this folder follows the same rules:
//
//   - A function takes plain values and returns SVG markup as text, like art.js
//     and plant.js. It reads nothing from the game and changes nothing.
//   - A close view fills viewBox "0 0 360 H" (its *_VIEW says H), so it is
//     about one unit to a pixel on a phone. A small thing for the room stands
//     on (0, 0), the middle of its bottom edge, like art.js.
//   - The same values always give the same picture, and a value that isn't a
//     real number counts as its default.
//   - No ids, gradients or filters, so two pictures on one page can't clash.
//   - Nothing says something by colour alone: a shape, a size or a word does too.
//   - Each file ends with `gallery`, the states preview.html shows and the test
//     draws.

import { mix } from '../plant.js';

export { mix };

export const COLOR = {
  bud: '#9cc96a',
  budShade: '#5f8a3e',
  budLight: '#c3e094',
  stem: '#6f8a4c',
  leaf: '#5d9c47',
  leafDark: '#3f7436',
  yellow: '#cfc352',
  straw: '#b79a4a',
  crisp: '#3d2716',
  dead: '#6f5a3c',
  hairEarly: '#f4efdc',
  hair: '#e08a2e',
  hairLate: '#8a4b1e',
  resin: '#f6f8ee',
  amber: '#d0902c',
  panel: '#101215',
  panel2: '#1a1d22',
  line: '#6f7784',
  object: '#464c56',
  label: '#a3abb7',
  text: '#f3f1ec',
  dim: '#a7adb6',
  paper: '#eee7d8',
  ink: '#26221c',
  focus: '#f2b134',
  good: '#6fb7e9',
  bad: '#e8836b',
};

export const real = (v, fallback = 0) => (Number.isFinite(v) ? v : fallback);
export const clamp = (v, lo, hi, fallback = lo) => Math.max(lo, Math.min(hi, real(v, fallback)));
export const share = (v, fallback = 0) => clamp(v, 0, 1, fallback);
export const lerp = (a, b, t) => a + (b - a) * t;
export const rad = (deg) => (deg * Math.PI) / 180;
export const f1 = (n) => (Math.round(n * 10) / 10).toString();

// The same scatter for the same seed, so nothing jumps between two draws.
export function stream(seed) {
  let s = (Math.imul(Math.trunc(real(seed, 1)), 2654435761) >>> 0) || 1;
  return () => {
    s = (Math.imul(s, 1664525) + 1013904223) >>> 0;
    return s / 4294967296;
  };
}

// The point `length` away from (x, y) at `angle` degrees: 0 is right, 90 is up.
export const along = (x, y, angle, length) => [x + Math.cos(rad(angle)) * length, y - Math.sin(rad(angle)) * length];

// Many round dots as one path element, which is far lighter than many circles.
// Give the path a stroke, stroke-linecap="round" and the dot's width.
export const dots = (points) => points.map(([x, y]) => `M${f1(x)} ${f1(y)}h0.01`).join('');

// A serrated leaf from its base at (x, y), pointing at `angle` degrees. `sag`
// (0 to 1) pulls the tip down.
export function serratedLeaf(x, y, angle, length, halfWidth, sag = 0, teeth = 6) {
  const dx = Math.cos(rad(angle));
  const dy = -Math.sin(rad(angle));
  const nx = -dy;
  const ny = dx;
  const spine = (t) => [x + dx * length * t, y + dy * length * t + sag * length * 0.5 * t * t];
  const edge = (side) => {
    const points = [];
    for (let i = 1; i < teeth * 2; i += 1) {
      const t = i / (teeth * 2);
      const tooth = i % 2 ? 1.14 : 0.8;
      const w = halfWidth * Math.sin(Math.PI * Math.pow(t, 0.78)) * tooth * side;
      const [sx, sy] = spine(Math.min(1, t + (i % 2 ? 0.03 : 0)));
      points.push(`${f1(sx + nx * w)} ${f1(sy + ny * w)}`);
    }
    return points;
  };
  const [tx, ty] = spine(1);
  const d = `M${f1(x)} ${f1(y)}L${edge(1).join('L')}L${f1(tx)} ${f1(ty)}L${edge(-1).reverse().join('L')}Z`;
  const [mx, my] = spine(0.5);
  const [ex, ey] = spine(0.9);
  const vein = `M${f1(x)} ${f1(y)}Q${f1(mx)} ${f1(my)} ${f1(ex)} ${f1(ey)}`;
  return { d, vein, tip: [tx, ty] };
}
