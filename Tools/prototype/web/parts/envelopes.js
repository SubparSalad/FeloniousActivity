// The way in to the shelf of seed envelopes (step P4 of docs/proposals/your-own-cross.md). The shelf
// comes up by itself when a cut has filled an envelope, and while there is one too many. The screen
// (../envelopes.js) is fetched at the first seed. view.envelopes is missing outside a breeding run.

import { later } from '../later.js';

export default function envelopes(app, load = () => import('../envelopes.js')) {
  let fresh = false; // a new envelope nobody has put away yet
  const own = Object.assign(Object.create(app), { seen: () => { fresh = false; } });
  return {
    // It asks a question, or shows what the cut gave: only its own buttons close it.
    screens: typeof document === 'undefined' ? {} : { envelopes: { ...later(own, load), region: 'full', escapes: false, putDown: false, forced: true } },
    cues: { Seeds() { fresh = true; } },
    // The bud just cut has its look first: the shelf is under it when that is put down.
    wants: (view) => ((fresh || view.envelopes?.over > 0) && view.phase === 'awake' && app.open !== 'bud' ? 'envelopes' : null),
    runStarted() { fresh = false; },
  };
}
