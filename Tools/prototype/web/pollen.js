// Pollen, drawn: the puff of pale dust that goes from a male to the females beside him, and the
// seeds that show in a seeded female's buds, pale while young and dark and striped once ripe.
// Fetched the first time there is something to draw (parts/closetpollen.js), with pollen.css. Where
// the seeds lie on a rendered bud is in closet.css, with the rest of the stage's looks.

import { drawnHeightPx } from './plant.js';
import { potDx, potsOf } from './pots.js';

const SOIL = { x: 190, y: 424 };   // the middle of the soil, as in closet.js
const DUST = 24;                   // specks on their way to each female

// The same scatter every time, so a puff that is drawn again doesn't jump. From -1 to 1.
const scatter = (n) => { const x = Math.sin(n * 91.7 + 47.3) * 43758.5453; return (x - Math.floor(x)) * 2 - 1; };
const f1 = (n) => (Math.round(n * 10) / 10).toString();

// The puff, in the closet's own units. `view` has the pots as they stand now; a plant that was
// cut or pulled since the pollen landed gets none.
export function puffSvg(view, { from, pots }) {
  const all = potsOf(view);
  const mothers = all.filter((one) => pots.includes(one.key) && one.pot.seeded);
  if (!mothers.length) return '';
  const spot = (one, up) => ({ x: SOIL.x + potDx(one), y: SOIL.y - Math.max(30, (one.pot.planted ? drawnHeightPx(one.pot.heightCm) : 0) * up) });
  const male = spot(all.find((one) => one.key === from) || mothers[0], 0.75);
  const cloud = ({ x, y }, r, after) => `<circle class="pollen-cloud" cx="${f1(x)}" cy="${f1(y)}" r="${r}" fill="url(#pollen-soft)" style="animation-delay:${after}s"/>`;
  let out = '<defs><radialGradient id="pollen-soft"><stop offset="0" stop-color="#f4ecac" stop-opacity="0.85"/><stop offset="0.55" stop-color="#e6dc8c" stop-opacity="0.45"/><stop offset="1" stop-color="#e6dc8c" stop-opacity="0"/></radialGradient></defs>';
  out += cloud(male, 34, 0);
  mothers.forEach((mother, m) => {
    const her = spot(mother, 0.7);
    out += cloud(her, 28, 1.3);
    for (let i = 0; i < DUST; i += 1) {
      const n = m * DUST + i;
      // Most of it lands on her. Some hangs in the air on the way, so a still picture reads too.
      const way = i % 3 === 0 ? 0.3 + 0.55 * (i / DUST) : 1;
      const x = male.x + (her.x - male.x) * way + scatter(n) * 24;
      const y = male.y + (her.y - male.y) * way + scatter(n + 100) * 26;
      const dx = male.x + scatter(n + 200) * 14 - x;
      const dy = male.y + scatter(n + 300) * 14 - y;
      out += `<circle class="pollen-speck" cx="${f1(x)}" cy="${f1(y)}" r="${f1(2.2 + scatter(n + 400) * 0.9)}" style="--dx:${f1(dx)}px;--dy:${f1(dy)}px;animation-delay:${f1((i % 6) * 0.08)}s"/>`;
    }
  });
  return out;
}

// ---- The seeds in the rendered buds

export const STRIPE = '#d0a866'; // the mottling of a ripe seed: a mark, so that it isn't told by color alone

// Where the swollen pods sit on each rendered bud, as [x, y, lean], measured from the bud's foot.
// The boxes are the bud pictures' own (pictures/plant.js).
const BUDS = {
  top: { box: [-22, -59, 44, 65], size: 1, pods: [[-6, -4, -24], [7, -10, 22], [-7, -19, -18], [6, -26, 16], [-4, -34, -12], [3, -43, 8]] },
  small: { box: [-13, -22, 26, 26], size: 0.9, pods: [[-4, -3, -30], [4, -7, 28], [-1, -13, -4]] },
};

// One bud's pods, each split to show its seed, with the hairs gone brown: an SVG of its own.
export function budSeeds(shape, ripe) {
  const { box, size, pods } = BUDS[shape];
  const dark = ripe === 'dark';
  let out = '';
  for (const [x, y, lean] of pods) {
    out += `<g transform="translate(${x} ${y}) rotate(${lean}) scale(${size})">`
      + '<path d="M1 -4q3 -4 6 -2M-1 -4q-2 -5 -6 -4" stroke="#8a5424" stroke-width="1.1" stroke-linecap="round" fill="none"/>'
      + '<path d="M0 -7C3 -4 5.5 -1 5 2C4.5 5.5 -4.5 5.5 -5 2C-5.5 -1 -3 -4 0 -7Z" fill="#8db85a" stroke="#2f5222" stroke-width="0.9"/>'
      + `<ellipse cx="0" cy="0.6" rx="2.9" ry="3.7" fill="${dark ? '#47290f' : '#ece3b4'}" stroke="${dark ? '#140a02' : '#8a8048'}" stroke-width="0.8"/>`
      + (dark ? `<path d="M-1.8 -1.4q1.6 1 1.2 2.6M0.6 -2.4q1.8 1.8 0.8 4.6" stroke="${STRIPE}" stroke-width="0.7" stroke-linecap="round" fill="none"/>` : '')
      + '</g>';
  }
  return `<svg xmlns="http://www.w3.org/2000/svg" viewBox="${box.join(' ')}" width="${box[2]}" height="${box[3]}">${out}</svg>`;
}

// Puts the looks on the page: the style sheet, and the four pictures it names.
export function dress() {
  const page = globalThis.document?.documentElement;
  if (!page) return;
  for (const shape of Object.keys(BUDS)) {
    for (const ripe of ['pale', 'dark']) page.style.setProperty(`--seeds-${shape}-${ripe}`, `url("data:image/svg+xml,${encodeURIComponent(budSeeds(shape, ripe))}")`);
  }
  const css = document.createElement('link');
  css.rel = 'stylesheet';
  css.href = new URL('./pollen.css', import.meta.url).href;
  document.head.append(css);
}
