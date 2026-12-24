// The drying line and the cure jars: what they add to the room, and what the page says about
// them. The screens themselves are drying.js, fetched at the tap that opens them.

import { BRANCH_WORDS, createDrying, CUT_WORDS } from '../drying.js';

export default function dryingPart(app) {
  const drying = createDrying(app.game, {
    screens: () => app.screens,
    free: () => !app.open && app.view.phase === 'awake',
    failed: () => app.toast("Couldn't load that. Try again"),
  });
  // Buds come off wet: where they go, once, after a cut, and said when the bud's card is put
  // down, so it covers none of it.
  let wetUnsaid = false;
  const sayWet = () => {
    if (wetUnsaid) app.captions.say([{ who: '', text: CUT_WORDS }]);
    wetUnsaid = false;
  };
  return {
    scenes: { table: drying.table, closet: drying.closet, bed: drying.bed },
    cues: {
      Branch() { // Plumber's, on the door handle
        app.sound.play('Paper');
        app.captions.say([{ who: '', text: BRANCH_WORDS }]);
        app.callTo('bed');
      },
    },
    cutGoes: () => (app.view.drying ? 'bed' : null),
    harvested(budOpens) {
      wetUnsaid = Boolean(app.view.drying);
      if (!budOpens) sayWet();
    },
    closed(name) { if (name === 'bud') sayWet(); },
    runStarted() {
      drying.forget();
      wetUnsaid = false;
    },
  };
}
