// The way in to the shelf of seed envelopes (step P4 of docs/proposals/your-own-cross.md). The shelf
// comes up by itself when a cut has filled an envelope, and while there is one too many. The screen
// (../envelopes.js) is fetched at the first seed. view.envelopes is null outside a breeding run.

import { later } from '../later.js';

export default function envelopes(app, load = () => import('../envelopes.js')) {
  let fresh = 0; // 1: a new envelope nobody has put away yet. -1: the screen's code didn't come
  const own = Object.assign(Object.create(app), { seen: () => { fresh = 0; } });
  // Then later.js takes the empty screen down, and nothing asks for it again until the next cut.
  const fetched = () => load().catch((error) => { fresh = -1; throw error; });
  return {
    // It asks a question, or shows what the cut gave: only its own buttons close it.
    screens: typeof document === 'undefined' ? {} : { envelopes: { ...later(own, fetched), region: 'full', escapes: false, putDown: false, forced: true } },
    cues: { Seeds() { fresh = 1; } },
    // The bud just cut has its look first: the shelf is under it when that is put down.
    wants: (view) => ((fresh > 0 || (!fresh && view.envelopes?.over > 0)) && view.phase === 'awake' && app.open !== 'bud' ? 'envelopes' : null),
    runStarted() { fresh = 0; },
  };
}
