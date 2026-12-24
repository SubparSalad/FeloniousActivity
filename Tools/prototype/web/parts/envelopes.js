// The way in to the shelf of seed envelopes (steps P4 and P5 of docs/proposals/your-own-cross.md). The
// shelf comes up by itself when a cut has filled an envelope, and while there is one too many. While it
// holds any, they also stand on a ledge in the closet, to be looked at and planted from. The screen
// (../envelopes.js) is fetched at the first seed. view.envelopes is null outside a breeding run.

import { painter } from '../dom.js';
import { later } from '../later.js';

// Where they stand, in the closet's own units: the middle of the ledge.
const AT = { x: 272, y: 232 };

const holds = (view) => view.envelopes?.list.length > 0;

// Up to three envelopes leaning on a ledge, the newest in front.
function drawing(count) {
  const one = (i) => `<g transform="translate(${AT.x - 15 + i * 7} ${AT.y - 25 - i * 2}) rotate(${i * 5 - 5} 9 24)">
    <rect width="18" height="24" rx="1.5" fill="#c9ab7c" stroke="#6d5a3c"/><path d="M0 1 L9 9 L18 1" fill="none" stroke="#8d7450"/></g>`;
  return `${Array.from({ length: Math.min(3, count) }, (_, i) => one(i)).join('')}<rect x="${AT.x - 20}" y="${AT.y - 1}" width="40" height="4" fill="#6b6455"/>`;
}

export default function envelopes(app, load = () => import('../envelopes.js')) {
  let fresh = 0; // 1: a new envelope nobody has put away yet. -1: the screen's code didn't come
  let asked = false; // the player opened the shelf from the closet
  const paint = painter();
  const own = Object.assign(Object.create(app), { seen: () => { fresh = 0; asked = false; } });
  // Then later.js takes the empty screen down, and nothing asks for it again until the next cut or tap.
  const fetched = () => load().catch((error) => { fresh = -1; asked = false; throw error; });
  return {
    // It asks a question, or shows what the cut gave: only its own buttons close it.
    screens: typeof document === 'undefined' ? {} : { envelopes: { ...later(own, fetched), region: 'full', escapes: false, putDown: false, forced: true } },
    game: { openEnvelopes() { fresh = 0; asked = true; app.game.open('envelopes'); } },
    cues: { Seeds() { fresh = 1; } },
    // The bud just cut has its look first: the shelf is under it when that is put down.
    wants: (view) => ((asked || fresh > 0 || (!fresh && view.envelopes?.over > 0)) && view.phase === 'awake' && app.open !== 'bud' ? 'envelopes' : null),
    runStarted() { fresh = 0; asked = false; },
    scenes: {
      closet: (scene) => ({
        ...scene,
        build: () => `${scene.build()}<g data-part="envelopes"></g>`,
        update(root, ui) {
          scene.update(root, ui);
          const { view } = ui;
          const count = view.closet.opened && holds(view) ? view.envelopes.list.length : 0;
          paint(root, 'envelopes', [count], () => (count ? drawing(count) : ''));
          // Dark with the lamp off, like the other flat drawings over the closet's pictures (planttag.js).
          const drawn = root.querySelector('[data-part="envelopes"]');
          const dim = view.lamp.on === false ? 'url(#closet-unlit)' : 'none';
          if (drawn && drawn.getAttribute('filter') !== dim) drawn.setAttribute('filter', dim);
        },
        things(ui) {
          const { view, page } = ui;
          const list = scene.things(ui) || [];
          if (!view.closet.opened || !holds(view) || page.held || page.pouring) return list;
          const look = { id: 'envelopes', name: 'Seed envelopes', box: [AT.x - 24, AT.y - 40, 48, 48], chipAt: [AT.x, AT.y - 40], dotAt: [AT.x + 16, AT.y - 30], verb: 'Look', mode: 'tap', onTap: () => app.game.openEnvelopes() };
          return [...list, look];
        },
      }),
    },
  };
}
