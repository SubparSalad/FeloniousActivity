// Which pot the hands are on, where the closet has more than one.
//
// The core sends `pot` and `can` for the first pot, and every pot under `pots`. Every screen on
// this page was written for one pot, so the view they are handed keeps saying `pot` and `can`,
// about the pot last touched, and a command about a pot names that one.

const UNITS_PER_CM = 2.5; // the closet's pictures (closetstage.js)

export const potsOf = (view) => view.pots || [{ key: 'Pot1', sideCm: 0, pot: view.pot, can: view.can }];

// How far to the side of the closet's middle a pot stands, in scene units.
export const potDx = (one) => (one.sideCm || 0) * UNITS_PER_CM;

// The view the screens get. With one pot it is the core's own, untouched.
export function focused(view, key, lampKey) {
  if (!view.pots) return view;
  const on = view.pots.find((one) => one.key === key) || view.pots[0];
  const out = { ...view, pot: on.pot, can: { ...view.can, ...on.can }, potKey: on.key, potDx: potDx(on) };
  // With a pair, `lamp` is the one last dragged: its tag and the goal strip speak of it.
  const lamp = view.lamps?.length > 1 && (view.lamps.find((one) => one.key === lampKey) || view.lamps[0]);
  if (lamp) Object.assign(out, { lamp: { ...view.lamp, heightCm: lamp.heightCm, gapCm: gapOf(view, lamp) }, lampKey: lamp.key, lampDx: potDx(lamp) });
  return out;
}

export const lampsOf = (view) => (view.lamps?.length > 1 ? view.lamps : [{ key: 'Lamp1', sideCm: 0, heightCm: view.lamp.heightCm }]);
// How far a lamp hangs above the tallest plant, as the core works it out for `view.lamp` (which may be resting on it).
// Rounded to the core's one decimal, or 32.3 - 2.3 would read as under 30.
export const gapOf = (view, one) => Math.max(0, Math.round((one.heightCm - tallestCm(view)) * 10) / 10);

const ABOUT_A_POT = /^(soil|seed|sow|pour|look|pick|cut|clear|joint|pull)( |$)/;

export const namingThePot = (command, view) => (view.pots && ABOUT_A_POT.test(command) && command !== 'pour end' && !/ Pot\d$/.test(command)
  ? `${command} ${view.potKey}` : command);

// The shelf and the starter kit's box are where a third pot stands, and the pictures of a pair of lamps
// don't light them. With either, what was on them
// stands on the floor by the closet: how far each moves from where it was, in scene units.
export const crowded = (view) => potsOf(view).length > 2 || view.lamps?.length > 1;
const FLOOR_MOVES = { soil: [-236, 225], seeds: [-240, 219], stash: [16, 96], food: [52, 0] };
export const moved = (view, thing) => (crowded(view) ? FLOOR_MOVES[thing] : [0, 0]);

const sown = (view) => (view.pot ? potsOf(view).filter((one) => one.pot.planted).length : NaN);
// A second plant has just gone in: the moment to say the outer pots get less of the lamp.
export const secondPlanted = (before, after) => sown(before) === 1 && sown(after) === 2;

export const tallestCm = (view) => Math.max(0, ...potsOf(view).map((one) => (one.pot.planted ? one.pot.heightCm : 0)));
