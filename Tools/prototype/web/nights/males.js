// Picking the male flowers. The rules are the core's (the line "pick", which takes them all, so
// the close look (malesscreen.js) sends it when the last bunch is found). view.pot.maleFlowers is
// missing in a build without them, and then nothing here shows.

import { canPick } from '../goals.js';

export default function males(app) {
  return {
    scenes: {
      closet(scene) {
        return {
          ...scene,
          things(ui) {
            const list = scene.things(ui);
            if (!canPick(ui.view.pot) || !ui.view.closet.opened) return list;
            const dx = ui.view.potDx || 0; // over the pot in hand
            return [...list, { id: 'males', name: 'Male flowers', box: [176 + dx, 272, 68, 68], chipAt: [256 + dx, 290], dotAt: [236 + dx, 284], verb: 'Pick them off', mode: 'tap', onTap: () => app.game.open('males') }];
          },
        };
      },
    },
  };
}
