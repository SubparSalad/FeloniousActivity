// The way in for the second seed packet and the nights: the packet on the door, the lamp's
// timer, the shut closet, the light switch and the male flowers. The screens are in nights/,
// fetched once the rules have the timer (view.dial), so none of them adds to what a phone
// waits for before the title.

import { potsOf } from '../pots.js';
import { later } from '../later.js';

// Where nights/ draws in each place, under the dark that lies over all of it.
const LAYERS = { door: ['packet', 'switch'], closet: ['timer'], table: [], bed: [] };

export default function nights(app, load = () => import('../nights/all.js')) {
  const pinched = new Set(); // male flower bunches already pinched off tonight
  let made = null;
  let asked = false;
  const want = (view) => {
    if (asked || view.dial === undefined) return;
    asked = true;
    load().then((module) => {
      made = module.default(app);
      app.draw();
    }).catch(() => { asked = false; });
  };

  const wrap = (place) => (scene) => ({
    ...scene,
    build: () => `${scene.build()}${LAYERS[place].map((layer) => `<g data-part="${layer}"></g>`).join('')}<rect data-part="veil-${place}" x="-300" y="-600" width="960" height="1400" fill="#04060a" fill-opacity="0" pointer-events="none"/>`,
    update(root, ui) {
      scene.update(root, ui);
      want(ui.view);
      made?.update(place, root, ui);
    },
    things: (ui) => (made ? made.things(place, scene.things(ui), ui) : scene.things(ui)),
  });

  return {
    screens: typeof document === 'undefined' ? {} : {
      dial: later(app, () => import('../dialscreen.js')),
      males: later(Object.assign(Object.create(app), { pinched }), () => import('../malesscreen.js')),
    },
    scenes: Object.fromEntries(Object.keys(LAYERS).map((place) => [place, wrap(place)])),
    hand: () => made?.hand() || null,
    acts: { kind: (button) => made?.acts.kind(button) },
    cues: { Packet: (cue) => made?.cues.Packet(cue) },
    view(before, after) {
      // Bunches are kept for one day only: another day, they sit elsewhere.
      if ((after.pot && !potsOf(after).some((one) => one.pot.maleFlowers)) || after.clock?.day !== before.clock?.day) pinched.clear();
    },
    runStarted() {
      pinched.clear();
      Object.assign(app.page, { shutOnce: false, sawTimerFor: '' });
    },
  };
}
