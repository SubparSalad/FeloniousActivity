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
export function focused(view, key) {
  if (!view.pots) return view;
  const on = view.pots.find((one) => one.key === key) || view.pots[0];
  return { ...view, pot: on.pot, can: { ...view.can, ...on.can }, potKey: on.key, potDx: potDx(on) };
}

const ABOUT_A_POT = /^(soil|seed|pour|look|pick|cut|clear|joint|pull)( |$)/;

export const namingThePot = (command, view) => (view.pots && ABOUT_A_POT.test(command) && command !== 'pour end' && !/ Pot\d$/.test(command)
  ? `${command} ${view.potKey}` : command);

export const tallestCm = (view) => Math.max(0, ...potsOf(view).map((one) => (one.pot.planted ? one.pot.heightCm : 0)));
