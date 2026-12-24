// Picking the male flowers. The rules are the core's (the line "pick", which takes them all, so
// the close look (malesscreen.js) sends it when the last bunch is found). view.pot.maleFlowers is
// missing in a build without them, and then nothing here shows.

import { canPick } from '../goals.js';
import { later } from '../later.js';

export default function males(app) {
  const pinched = new Set(); // bunches already pinched off tonight

  return {
    screens: typeof document === 'undefined' ? {} : { males: later(Object.assign(Object.create(app), { pinched }), () => import('../malesscreen.js')) },
    view(before, after) {
      // Kept for one day only: another day, the bunches sit elsewhere.
      if (!after.pot?.maleFlowers || after.clock?.day !== before.clock?.day) pinched.clear();
    },
    runStarted() { pinched.clear(); },
    scenes: {
      closet(scene) {
        return {
          ...scene,
          things(ui) {
            const list = scene.things(ui);
            if (!canPick(ui.view.pot) || !ui.view.closet.opened) return list;
            return [...list, { id: 'males', name: 'Male flowers', box: [176, 272, 68, 68], chipAt: [256, 290], dotAt: [236, 284], verb: 'Pick them off', mode: 'tap', onTap: () => app.game.open('males') }];
          },
        };
      },
    },
  };
}
