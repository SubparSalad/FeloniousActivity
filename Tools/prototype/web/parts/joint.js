// The way in for telling a male from a female: a tap on the flowering plant of a breeding run.
// The screen (../joint.js) is fetched at that tap. view.pot.joint is missing everywhere else, and
// then nothing here shows. Nothing here may read joint.male: the drawing is what tells it.
// (A male has no buds, so his pot offers no harvest: that shows on the plant too.)

import { later } from '../later.js';

export default function joint(app) {
  return {
    screens: typeof document === 'undefined' ? {} : { joint: later(app, () => import('../joint.js')) },
    scenes: {
      closet: (scene) => ({
        ...scene,
        things(ui) {
          const list = scene.things(ui);
          const { view, page } = ui;
          const found = view.pot?.joint;
          if (!found || view.pot.stage === 'Dead' || !view.closet.opened) return list;
          // With something in hand, the tap belongs to the pot.
          if (page.held || page.pouring) return list;
          // Above the pot and the pour, below the male flowers: it covers no other tap but part of the harvest's.
          return [...list, { id: 'joint', name: 'Stem joints', box: [158, 340, 64, 56], chipAt: [262, 364], dotAt: [214, 350], verb: 'Look at the joints', mode: 'tap', onTap: () => app.game.open('joint') }];
        },
      }),
    },
  };
}
