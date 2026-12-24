// What the page needs on a website of its own: the age question, the visitor counter and the
// one ad spot (docs/research/ads-and-visitor-counts.md). Each does nothing until its switch
// in online.js is on, and here every switch is off.

import { createAdSpot } from '../adspot.js';
import { createAge } from '../age.js';
import { countVisit, VISITS } from '../away.js';
import { createCounter } from '../count.js';
import { ONLINE } from '../online.js';

export default function website(app, { switches = ONLINE, send } = {}) {
  const { game, settings, store } = app;
  const age = createAge(game, { switches, store });
  const adspot = createAdSpot(game, { switches });
  // Nothing is counted before a player says they're an adult, nor after the Off switch.
  const counter = createCounter({ switches, send, allowed: () => settings.mayCount() && !age.due() });
  // The ad comes down once the morning has, and counts like the end of the day if you were away.
  Object.assign(adspot, { passing: true, endsDay: true });

  return {
    screens: { age, adspot },
    // The question comes before the title, and the title before anything is counted.
    front: () => (age.due() ? 'age' : null),
    beforeWake: (view) => (adspot.due(view) ? 'adspot' : null), // its Close button wakes again

    opened(name) {
      if (name === 'title') counter.opened(countVisit(store.read(VISITS), Date.now()).days);
    },
    welcomed(days) {
      counter.opened(days);
      counter.note('played', app.view.book); // the run is in view, so a Sandbox run says so
    },
    forgotten() { age.forget(); counter.forget(); },
    harvested() { counter.note('first-harvest', app.view.book); },
    cues: { Cash() { counter.note('first-sale', app.view.book); } },
    view(before, after) {
      if (before.phase === 'awake' && ['summary', 'evicted'].includes(after.phase)) counter.note('day-ended', after.book);
    },
  };
}
