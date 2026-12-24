// Pollen in the closet, in the room: the puff when it lands, and the mark on each pot that says
// its plant has seeds. The drawing (../pollen.js) is fetched the first time there is either, so
// a run without pollen never loads it. The line on the morning card is morning.js's.
//
// The rules are the core's: the cue "Pollen" and `pot.seeded` (Tools/prototype/interface.md).
// The file's name puts it before nights.js, whose dark has to lie over the puff.

import { painter } from '../dom.js';
import { potsOf } from '../pots.js';

export const PUFF_MS = 2800;

export default function closetPollen(app, load = () => import('../pollen.js')) {
  const paint = painter();
  let art = null;
  let asked = false;
  let puff = null; // { from, pots, on }: pollen that has landed, and whether it is being shown
  let count = 0;

  const want = () => {
    if (asked) return;
    asked = true;
    load().then((module) => {
      art = module;
      art.dress();
      app.draw();
    }).catch(() => { asked = false; });
  };

  return {
    cues: {
      Pollen: ({ from, pots }) => {
        count += 1;
        puff = { from, pots, on: false, count };
        want();
      },
    },
    // One nobody saw before the night is the morning card's to tell.
    view(before, after) { if (after.phase !== 'awake') puff = null; },
    runStarted() { puff = null; },
    scenes: {
      closet: (scene) => ({
        ...scene,
        build: () => `${scene.build()}<g data-part="pollen" pointer-events="none" aria-hidden="true"></g>`,
        update(root, ui) {
          scene.update(root, ui);
          const { view } = ui;
          const pots = potsOf(view);
          if (pots.some((one) => one.pot.seeded)) want();
          // The rendered pots stand beside this drawing: each is told, and pollen.css does the rest.
          const section = root.closest?.('section');
          for (const { key, pot } of pots) {
            const unit = section?.querySelector(`.pot-unit[data-pot="${key}"]`);
            if (unit && (unit.dataset.seeded || '') !== (pot.seeded || '')) unit.dataset.seeded = pot.seeded || '';
          }
          if (!art) return;
          // It waits until the player is looking: the closet in front of them, open, with nothing over it.
          if (puff && !puff.on && view.closet.opened && !app.open && app.room.spot === 'closet') {
            puff.on = true;
            const mine = puff;
            setTimeout(() => { if (puff === mine) { puff = null; app.draw(); } }, PUFF_MS);
          }
          paint(root, 'pollen', puff?.on ? puff.count : 0, () => (puff?.on ? art.puffSvg(view, puff) : ''));
          // Lamp off: dimmed as the lamp's timer is (closet.js), for the pictures' dark doesn't reach a drawing.
          const layer = root.querySelector('[data-part="pollen"]');
          const dim = view.lamp.on === false ? 'url(#closet-unlit)' : null;
          if (layer && layer.getAttribute('filter') !== dim) {
            if (dim) layer.setAttribute('filter', dim); else layer.removeAttribute('filter');
          }
        },
      }),
    },
  };
}
