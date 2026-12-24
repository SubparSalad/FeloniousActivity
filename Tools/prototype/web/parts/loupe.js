// The jeweler's loupe: it hangs on a nail by the closet once the plant has buds to hold it to. Picking
// it up opens the close look at the resin heads (../loupescreen.js, fetched at that first tap). It only
// reads the view: the one thing it can do to the game is "Cut now", the same cut as tapping the plant.

import { painter } from '../dom.js';
import { later } from '../later.js';

// Where it hangs: a nail on the room wall left of the closet, under the clock. The closet's own left
// wall holds the lamp timer, and a second pot stands against it.
export const AT = { x: 46, y: 250 };

const drawing = () => `<circle cx="0" cy="-30" r="2.2" fill="#8d8577"/>
  <path d="M0 -30 L0 -16" stroke="#6d5f4e" stroke-width="1.2" fill="none"/>
  <circle cx="0" cy="-4" r="12" fill="#cfe3ee" fill-opacity="0.22" stroke="#b9c3cf" stroke-width="3.5"/>
  <path d="M-6 -9 a8 8 0 0 1 6 -3" stroke="#fff" stroke-opacity="0.7" stroke-width="1.6" fill="none" stroke-linecap="round"/>
  <rect x="-3.5" y="8" width="7" height="14" rx="2.5" fill="#8b95a3"/>`;

export default function loupe(app) {
  const paint = painter();
  return {
    screens: typeof document === 'undefined' ? {} : {
      loupe: { ...later(app, () => import('../loupescreen.js')), region: 'full' },
    },
    scenes: {
      closet: (scene) => ({
        ...scene,
        build: () => `${scene.build()}<g data-part="loupe"></g>`,
        update(root, ui) {
          scene.update(root, ui);
          const { view } = ui;
          const there = view.closet.opened && view.pot.loupe;
          paint(root, 'loupe', there, () => (there ? `<g transform="translate(${AT.x} ${AT.y})">${drawing()}</g>` : ''));
          // Dimmed with the closet when the lamp is off, as the bottle is (parts/feed.js).
          const drawn = root.querySelector('[data-part="loupe"]');
          const dim = view.lamp.on === false ? 'url(#closet-unlit)' : 'none';
          if (drawn && drawn.getAttribute('filter') !== dim) drawn.setAttribute('filter', dim);
        },
        things(ui) {
          const { view, page } = ui;
          const things = scene.things(ui) || [];
          if (!view.closet.opened || !view.pot.loupe || page.pouring) return things;
          return [...things, {
            id: 'loupe', name: 'Loupe', box: [AT.x - 16, AT.y - 32, 32, 56], chipAt: [AT.x, AT.y + 38], verb: 'Loupe', mode: 'tap',
            onTap: () => { app.page.sawLoupeFor = view.pot.budSeed; app.game.open('loupe'); },
          }];
        },
      }),
    },
    runStarted() { app.page.sawLoupeFor = null; },
  };
}
