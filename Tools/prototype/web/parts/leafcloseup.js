// The close look at one fan leaf: tap the plant and see it as it is, pale, burnt at the tips or
// drooping, with a line for each sign. A plant that is waiting for its long night also shows the joint
// with its two white hairs. It only reads the view: nothing here changes the game or is saved.
// The drawings (closeups/leaves.js and males.js) are fetched at the first tap.

import { later } from '../later.js';
import { PX_PER_CM } from '../plant.js';

// How much of a sign it takes to be worth a word. The drawing shows any amount.
const SEEN = { droop: 0.1, yellowing: 0.1, tipBurn: 0.05 };

// The plant has leaves to look at: not an empty pot, a seed still in the soil or a dead plant.
export const hasLeaves = (pot) => Boolean(pot.planted) && pot.stage !== 'Seed' && pot.stage !== 'Dead';

// What the close look shows for a pot: how to draw the leaf, and the lines under it.
export function leafLook(pot) {
  const lines = [];
  if (pot.droop >= SEEN.droop) {
    const now = pot.rootsSoaked || pot.soilLook === 'soaked' ? ' The soil is soaked now.' : pot.soilLook === 'pale' ? ' The soil is dry now.' : '';
    lines.push(['Drooping', `Soil that is too dry or too wet does this.${now}`]);
  }
  if (pot.yellowing >= SEEN.yellowing) {
    lines.push(['Pale', 'Short of food, or worn down by rough days. Hunger shows in the lowest leaves first.']);
  }
  if (pot.tipBurn >= SEEN.tipBurn) {
    // Where the rules give no bottle, there is no overfeeding: only the lamp can scorch.
    lines.push(['Burnt tips', pot.feeding ? 'Too much food, or the lamp too close.' : 'The lamp has hung too close.']);
  }
  if (!lines.length) lines.push(['Healthy', 'Green all over, with clean tips and its fingers held up.']);
  if (pot.waitingForNight) {
    lines.push(['Two white hairs', 'At a joint: she is a female, ready to flower and waiting for one long, unbroken night.']);
  }
  return {
    leaf: { hunger: pot.yellowing, burn: pot.tipBurn, droop: pot.droop, young: pot.stage === 'Seedling' },
    joint: Boolean(pot.waitingForNight),
    lines,
  };
}

// Where to tap, worked out from where the closet put the pot and the lamp. The plant itself, between
// the pot's rim and the lamp, while nothing else there takes a tap. Once it can be harvested the
// whole plant is the harvest's, so then it is a spot beside it, under the soil shelf.
// The closet widens small things to a fingertip, so both are kept clear of that too.
export function leafSpot(things, pot) {
  const own = things.find((t) => (t.alias || t.id) === 'pot');
  if (!own) return null;
  const centre = own.box[0] + own.box[2] / 2;
  const rim = own.box[1];
  if (pot.harvest === 'no') {
    const lampEnd = Math.max(0, ...things.filter((t) => /^lamp2?$/.test(t.id)).map((t) => t.box[1] + t.box[3]));
    const top = Math.max(lampEnd + 5, Math.min(rim - 62, 424 - pot.heightCm * PX_PER_CM));
    if (rim - 2 - top >= 60) return { box: [centre - 24, top, 50, rim - 2 - top], chipAt: [centre + 16, rim - 12], dotAt: [centre, rim - 20] };
  }
  // Its words sit a little higher when the stash jar's own are underneath.
  const jar = things.some((t) => t.id === 'stash');
  return { box: [253, 334, 56, 58], chipAt: [290, jar ? 364 : 372], dotAt: [272, 362] };
}

function screen(app, root, leaves, males) {
  const css = document.createElement('link');
  css.rel = 'stylesheet';
  css.href = new URL('./leafcloseup.css', import.meta.url).href;
  document.head.append(css);

  root.classList.add('leaf-screen');
  root.innerHTML = `<div class="screen-head"><h2>Close look</h2></div>
    <div class="screen-body"><div class="leaf-pictures" data-pictures></div><ul class="leaf-lines" data-lines></ul></div>
    <div class="screen-foot"><button class="btn primary" data-done>Close</button></div>`;
  root.querySelector('[data-done]').addEventListener('click', () => app.game.back());

  const drawn = ([width, height], svg, label) => `<svg viewBox="0 0 ${width} ${height}" role="img" aria-label="${label}">${svg}</svg>`;
  let shown = '';
  const update = (ui) => {
    const { pot } = ui.view;
    // Cut, died or cleared while this was up (by a friend, or by time): nothing left to look at.
    if (!hasLeaves(pot)) { app.game.back(); return; }
    const look = leafLook(pot);
    const { hunger, burn, droop, young } = look.leaf;
    // Redrawn only when it would look different: this runs ten times a second.
    const step = (v) => Math.round(v * 20) / 20;
    const key = JSON.stringify([step(hunger), step(burn), step(droop), young, look.joint, look.lines]);
    if (key === shown) return;
    shown = key;
    root.querySelector('[data-pictures]').innerHTML = drawn(leaves.LEAF_VIEW, leaves.leafCloseUp(look.leaf), 'One fan leaf')
      + (look.joint ? drawn(males.JOINT_VIEW, males.jointCloseUp({ sex: 'female' }), 'A joint with two white hairs') : '');
    root.querySelector('[data-lines]').innerHTML = look.lines.map(([title, text]) => `<li><strong>${title}.</strong> ${text}</li>`).join('');
  };
  return { opened(ui) { shown = ''; update(ui); }, update };
}

export default function leafcloseup(app) {
  const load = () => Promise.all([import('../closeups/leaves.js'), import('../closeups/males.js')])
    .then(([leaves, males]) => ({ default: (given, root) => screen(given, root, leaves, males) }));
  return {
    screens: typeof document === 'undefined' ? {} : { leaf: later(app, load) },
    scenes: {
      closet: (scene) => ({
        ...scene,
        things(ui) {
          const things = scene.things(ui) || [];
          const { view, page } = ui;
          // Not with something in hand: then a tap on the plant means doing something with it.
          if (!view.closet.opened || !hasLeaves(view.pot) || page.held || page.pouring) return things;
          const spot = leafSpot(things, view.pot);
          if (!spot) return things;
          return [...things, { id: 'leaf', name: 'Leaves', verb: 'Look', mode: 'tap', ...spot, onTap: () => app.game.open('leaf') }];
        },
      }),
    },
  };
}
