// The bottle of plant food: it stands in the closet, and a capful from it goes into the can before a
// pour. The rules decide what that does to the plant (FeedCapfuls); the leaves are how you hear of it.

import { moved } from '../pots.js';
import { painter } from '../dom.js';

// Where it stands: on the closet floor, right of the pot.
const AT = { x: 266, y: 484 };

const bottle = () => `<path d="M-11 0 L-11 -30 C-11 -36 -5 -37 -5 -41 L-5 -46 L5 -46 L5 -41 C5 -37 11 -36 11 -30 L11 0 Z" fill="#3f6b45" stroke="#7fae86" stroke-width="1.2"/>
  <rect x="-6" y="-53" width="12" height="7" rx="1.5" fill="#d9d0bd"/>
  <rect x="-10" y="-27" width="20" height="18" rx="1.5" fill="#d9d0bd"/>
  <text x="0" y="-15" text-anchor="middle" font-size="7.5" font-weight="700" fill="#3a332b">FOOD</text>`;

const young = (pot) => pot.stage === 'Seed' || pot.stage === 'Seedling';

export default function feed(app) {
  const paint = painter();
  const sheet = document.createElement('link');
  sheet.rel = 'stylesheet';
  sheet.href = new URL('./feed.css', import.meta.url).href;
  document.head.appendChild(sheet);

  // What the label says, by what is in the pot right now.
  const label = (pot) => {
    if (pot.capful) return 'A capful is in the can. Water the plant.';
    if (young(pot)) return '<strong>Never feed a seedling.</strong> Its soil feeds it already.';
    return 'One capful a can, when the lower leaves pale. Never feed a seedling.';
  };

  return {
    game: {
      feed() {
        const reply = app.send('feed');
        if (reply.ok) {
          app.toast('A capful is in the can. Now water the plant.');
          app.game.putDown();
        } else {
          app.refuse(reply.why);
          app.draw();
        }
      },
    },
    acts: { tip: () => app.game.feed() },
    held: { food: ['Plant food', bottle, 0.8, () => 'For the pot in the closet'] },
    // In the closet the bar carries the bottle's label and the capful; anywhere else it is the plain bar.
    hand() {
      const { view, page, room } = app;
      if (page.held !== 'food' || room.spot !== 'closet') return null;
      const can = view.pot.planted && !view.pot.capful;
      return {
        html: `<div class="held food"><svg viewBox="-24 -24 48 48" aria-hidden="true"><g transform="translate(0 22) scale(0.8)">${bottle()}</g></svg><span><strong>Plant food</strong><em class="hint">${label(view.pot)}</em></span>
      <button class="btn small" data-act="tip"${can ? '' : ' disabled'}>Add a capful</button><button class="btn small" data-act="foodlabel">Read label</button><button class="btn small" data-act="down">Put down</button></div>`,
      };
    },
    scenes: {
      closet: (scene) => ({
        ...scene,
        build: () => `${scene.build()}<g data-part="food"></g>`,
        update(root, ui) {
          scene.update(root, ui);
          const { view, page } = ui;
          const there = view.closet.opened && view.pot.feeding && page.held !== 'food';
          const x = AT.x + moved(view, 'food')[0]; // out of a third pot's way
          paint(root, 'food', [there, x], () => (there ? `<g transform="translate(${x} ${AT.y})">${bottle()}</g>` : ''));
          // A flat drawing over the closet's pictures, so their dark doesn't reach it: with the lamp off
          // it is dimmed by the closet drawing's own filter, the way its timer is (closet.js).
          // Set only when it changes: this runs ten times a second.
          const shelved = root.querySelector('[data-part="food"]');
          const dim = view.lamp.on === false ? 'url(#closet-unlit)' : 'none';
          if (shelved && shelved.getAttribute('filter') !== dim) shelved.setAttribute('filter', dim);
        },
        things(ui) {
          const { view, page } = ui;
          const things = scene.things(ui) || [];
          if (!view.closet.opened || !view.pot.feeding) return things;
          // The can says what is in it wherever it can be picked up.
          const named = things.map((t) => (t.id === 'can' && view.pot.capful ? { ...t, name: 'Can with food' } : t));
          if (!page.pouring && page.held !== 'food') {
            const x = AT.x + moved(view, 'food')[0];
            named.push({ id: 'food', name: 'Plant food', box: [x - 14, AT.y - 54, 28, 58], chipAt: [x + 4, AT.y - 58], verb: 'Pick up', mode: 'tap', onTap: () => app.game.pickUp('food') });
          }
          return named;
        },
      }),
    },
  };
}
