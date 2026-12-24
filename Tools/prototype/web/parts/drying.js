// The drying line and the cure jars: what they add to the room, and what the page says about
// them. The room's side of them (drying.js) is fetched once a run has a line, and their two
// screens at the tap that opens them, so neither holds up the title screen.

export const CUT_WORDS = 'Fresh buds are wet. Hang them on the drying line by the bed. Cut in the evening and they’re dry in time to sell.';
export const BRANCH_WORDS = 'Plumber left a fresh-cut branch on your door handle. Hang it on the drying line by the bed.';

export default function dryingPart(app) {
  let drying = null;
  let coming = null;
  const fetchIt = () => {
    coming = coming || import('../drying.js').then((made) => {
      drying = made.createDrying(app.game, {
        screens: () => app.screens,
        free: () => !app.open && app.view.phase === 'awake',
        failed: () => app.toast("Couldn't load that. Try again"),
      });
    }, () => { setTimeout(() => { coming = null; }, 3000); }); // no connection for a moment
  };
  // A scene with the drying's own added, from the moment that has arrived.
  const later = (name) => (scene) => {
    let made = null;
    const now = (ui) => {
      if (ui.view.drying && !drying) fetchIt();
      made = made || (drying && drying[name](scene));
      return made || scene;
    };
    return {
      ...scene,
      build: () => `${scene.build?.() ?? ''}<g data-part="drying"></g>`,
      update: (root, ui) => now(ui).update?.(root, ui),
      things: (ui) => now(ui).things(ui),
    };
  };
  // Buds come off wet: where they go, once, after a cut, and said when the bud's card is put
  // down, so it covers none of it.
  let wetUnsaid = false;
  const sayWet = () => {
    if (wetUnsaid) app.captions.say([{ who: '', text: CUT_WORDS }]);
    wetUnsaid = false;
  };
  return {
    scenes: { table: later('table'), closet: later('closet'), bed: later('bed') },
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
      drying?.forget();
      wetUnsaid = false;
    },
  };
}
