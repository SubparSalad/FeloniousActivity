// Everything parts/nights.js fetches, put together the way the registry puts parts together.

import dark from './dark.js';
import dial from './dial.js';
import males from './males.js';
import packets from './packets.js';

export default function nights(app) {
  const parts = [dark, dial, males, packets].map((make) => make(app));
  for (const part of parts) Object.assign(app.game, part.game);
  const all = (kind) => Object.assign({}, ...parts.map((part) => part[kind]));

  // Each place's own things go in at the bottom, and each part adds to them or changes them.
  let under = [];
  const places = Object.fromEntries(['door', 'closet', 'table', 'bed'].map((place) => [place, parts.reduce(
    (scene, part) => part.scenes?.[place]?.(scene) || scene,
    { id: place, update() {}, things: () => under },
  )]));

  return {
    update: (place, root, ui) => places[place].update(root, ui),
    things(place, list, ui) {
      under = list;
      return places[place].things(ui);
    },
    hand: () => parts.map((part) => part.hand?.()).find(Boolean) || null,
    acts: all('acts'),
    cues: all('cues'),
  };
}
