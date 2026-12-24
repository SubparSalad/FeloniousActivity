// The tag by the grow lamp: how far it hangs above the plant, the height it does best at, and the
// height at which it burns. It only says what the game already knows (web/parts/lamptag.css).

import { painter } from '../dom.js';
import { PX_PER_CM } from '../plant.js';

const SOIL = { x: 190, y: 424 };   // the middle of the soil, as in closet.js
export const TAG = { wide: 112, high: 48 };
const OVER = 76;                   // from the lamp up to the tag's top edge, when the tag hangs over it
const HIGHEST = 102;               // above this a small phone's goal strip covers it, at its tallest
const LEFT = SOIL.x - TAG.wide / 2 - 4; // a touch left of the pot's middle, clear of the soil bag's "Pick up"
const OVER_TIMER = 228;            // where a timer hangs on the wall, the tag's top stays above its "Set" (nights/dial.js)
const BESIDE = 230;                 // a lamp hung high has its tag to the right of it, above the shelf

// What the tag says and where it goes, or nothing while the closet is shut. pictured is where the
// rendered closet has its lamp, which a tall plant holds higher up than the game's height says.
export function lampTag(view, rules, pictured = Infinity) {
  if (!view.closet.opened) return null;
  const { lamp, pot } = view;
  const lampY = Math.min(SOIL.y - lamp.heightCm * PX_PER_CM, pictured);
  const over = lampY - OVER >= HIGHEST;
  const hung = view.dial ? Math.min(lampY - OVER, OVER_TIMER) : lampY - OVER;
  const burning = Boolean(pot.planted && pot.stage !== 'Dead' && lamp.on !== false && (view.lampKey ? lamp.gapCm < rules.lamp.burnGapCm : lamp.harsh));
  const burnCm = Math.round(rules.lamp.burnGapCm);
  // With a pair the tag is the dragged lamp's (pots.js): over it, or under it when it hangs high.
  const pair = view.lampDx ? Math.max(8, Math.min(352 - TAG.wide, SOIL.x + view.lampDx - TAG.wide / 2)) : 0;
  return {
    x: pair || (over ? LEFT : BESIDE),
    y: Math.round(over ? hung : pair ? lampY + 20 : Math.max(HIGHEST, lampY - TAG.high / 2)),
    // Rounded down, so it never reads as far enough while it still burns.
    gap: `${Math.floor(lamp.gapCm)} cm above ${pot.planted ? 'plant' : 'soil'}`,
    best: `best ${Math.round(rules.lamp.bestGapCm)} cm`,
    burn: burning ? `burning! under ${burnCm}` : `burns under ${burnCm} cm`,
    burning,
  };
}

const draw = (tag) => `<g class="lamptag${tag.burning ? ' lamptag-burning' : ''}" transform="translate(${tag.x} ${tag.y})">
  <rect width="${TAG.wide}" height="${TAG.high}" rx="7"/>
  <text class="lamptag-gap" x="${TAG.wide / 2}" y="16">${tag.gap}</text>
  <text x="${TAG.wide / 2}" y="30">${tag.best}</text>
  <text class="lamptag-burn" x="${TAG.wide / 2}" y="42">${tag.burn}</text>
</g>`;

export default function lamptag() {
  const paint = painter();
  const sheet = document.createElement('link');
  sheet.rel = 'stylesheet';
  sheet.href = new URL('./lamptag.css', import.meta.url).href;
  document.head.appendChild(sheet);

  return {
    scenes: {
      closet: (scene) => ({
        ...scene,
        build: () => `${scene.build()}<g data-part="lamptag"></g>`,
        update(root, ui) {
          scene.update(root, ui);
          // The picture of the lamp in hand says where it really hangs.
          const hungAt = scene.stage?.querySelector(`.lamp[data-touch="${ui.view.lampKey === 'Lamp2' ? 'lamp2' : 'lamp'}"]`)?.style.transform;
          const moved = /(-?[\d.]+)px\)$/.exec(hungAt);
          const tag = lampTag(ui.view, ui.rules, moved ? Number(moved[1]) : undefined);
          paint(root, 'lamptag', tag && Object.values(tag).join(), () => (tag ? draw(tag) : ''));
          // A flat drawing over the closet's pictures, so their dark doesn't reach it: with the lamp off
          // it is dimmed by the closet drawing's own filter, the way its timer is (closet.js).
          // Set only when it changes: this runs ten times a second.
          const hung = root.querySelector('[data-part="lamptag"]');
          const dim = ui.view.lamp.on === false ? 'url(#closet-unlit)' : 'none';
          if (hung && hung.getAttribute('filter') !== dim) hung.setAttribute('filter', dim);
        },
      }),
    },
  };
}
