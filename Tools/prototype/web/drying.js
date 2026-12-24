// The drying line and the cure jars in the room (docs/proposals/perfect-weed-simulator.md, slices 2
// and 3): the line strung across the room by the bed, the jars on a shelf over the counter, and
// what the closet and the mattress add. Only a run that cuts its buds wet has view.drying, and
// without it none of this is drawn.
//
// Their two screens (line.js and jars.js) are fetched at the tap that opens them, so they cost the
// game's start nothing (build/budget.mjs).

import * as art from './art.js';
import { painter } from './dom.js';

export const CUT_WORDS = 'Fresh buds are wet. Hang them on the drying line by the bed. Cut in the evening and they\'re dry in time to sell.';
export const BRANCH_WORDS = 'Plumber left a fresh-cut branch on your door handle. Hang it on the drying line by the bed.';
// What the pot says before the cut. A ripe harvest's branches snap about twelve hours after they
// are hung and crumble about two hours later, so one hung before seven is over-dry by morning.
export const cutWarning = (hour) => (hour >= 19 || hour < 4 ? 'Wet when cut. Dry by morning' : 'Wet when cut. Cut in the evening');

const LINE_Y = 316;
const sag = (x) => 14 * Math.sin((Math.PI * (x + 20)) / 400);
const clamp = (x) => Math.max(0, Math.min(1, x));
// Fresh green to the brown of a dry branch.
const shade = (dry, light = 1) => `rgb(${[[124, 156], [172, 122], [86, 76]].map(([a, b]) => Math.round((a + (b - a) * clamp(dry / 0.8)) * light)).join(',')})`;

// A branch hung from (0, 0), small: drying, its leaves fold in and turn brown.
function twig(b) {
  const open = 46 - 30 * clamp(b.dryness / 0.6);
  const leaf = (y, side) => `<ellipse cx="0" cy="11" rx="4" ry="11" fill="${shade(b.dryness, 0.85)}" transform="translate(0 ${y}) rotate(${-side * open})"/>`;
  return `<path d="M0 0 V52" stroke="${shade(b.dryness, 0.7)}" stroke-width="3" stroke-linecap="round"/>${leaf(8, 1)}${leaf(18, -1)}${leaf(28, 1)}
    <g transform="translate(0 52)">${art.buds(b.moldy ? 5 : 7, 16, 18, 20 + b.id, 5)}</g>
    ${b.moldy ? '<path d="M-5 42 h1 M3 49 h1 M-1 55 h1 M5 37 h1" stroke="#d9dcd4" stroke-width="4" stroke-linecap="round"/>' : ''}`;
}

function roomLine(drying) {
  const wire = [-20, 40, 100, 160, 220, 280, 340, 380].map((x) => `${x} ${(LINE_Y + sag(x)).toFixed(1)}`).join(' L');
  const waiting = drying.line.branches.filter((b) => b.place === 'basket');
  const hung = drying.line.branches.filter((b) => b.place === 'line').map((b) => {
    const x = 30 + b.at * 0.3;
    return `<g transform="translate(${x.toFixed(1)} ${(LINE_Y + sag(x)).toFixed(1)})">${twig(b)}<rect x="-3" y="-6" width="6" height="11" rx="1.5" fill="#c7a472"/></g>`;
  }).join('');
  const basket = waiting.length ? `<g transform="translate(30 418)">${waiting.slice(0, 4).map((b, i) => `<g transform="translate(${-10 + i * 7} -22) rotate(${-24 + i * 16}) scale(0.6)">${twig(b)}</g>`).join('')}
    <path d="M-26 0 H26 L20 30 H-20 Z" fill="#6e5a41" stroke="#a48a66" stroke-width="1.5"/><path d="M-26 0 H26" stroke="#a48a66" stroke-width="5" stroke-linecap="round"/></g>` : '';
  return `<path d="M${wire}" fill="none" stroke="#a3abb7" stroke-width="2"/>${hung}${basket}`;
}

function shelfJar(j) {
  const buds = Math.ceil(clamp(j.grams / (j.holds || j.grams || 1)) * 14);
  return `<rect x="-16" y="-36" width="32" height="36" rx="5" fill="#9fb0bd" fill-opacity="0.28" stroke="#b5c4cf"/>
    <g transform="translate(0 -5)">${art.buds(buds, 24, 20, 6 + j.id, 4.4)}</g>
    ${j.fog ? `<rect x="-15" y="-35" width="30" height="34" rx="4" fill="#d6e4f0" fill-opacity="${(0.25 + 0.4 * j.fog).toFixed(2)}"/>` : ''}
    <g transform="${j.lidOff ? 'translate(11 -41) rotate(24)' : 'translate(0 -39)'}"><rect x="-17" y="-4" width="34" height="8" rx="2.5" fill="#7b828c" stroke="#a5adb8"/></g>`;
}

function roomShelf(drying) {
  return `<path d="M146 196 v12 M338 196 v12" stroke="#5a626d" stroke-width="5"/><rect x="132" y="194" width="220" height="7" rx="2" fill="#7a8390"/>
    ${drying.jars.slice(0, 5).map((j, i) => `<g transform="translate(${160 + i * 42} 194)">${shelfJar(j)}</g>`).join('')}`;
}

// screens() is the page's own list of them, and free() whether one may open now.
export function createDrying(game, { screens, free, failed }) {
  let coming = null;
  async function open(name) {
    if (!screens()[name]) {
      try {
        coming = coming || import('./dryingscreens.js').then((made) => made.createDryingScreens(game));
        Object.assign(screens(), await coming);
      } catch (error) {
        coming = null; // no connection for a moment: the next tap asks again
        failed();
        return;
      }
    }
    if (free()) game.open(name);
  }

  // A scene with something of the drying's own drawn over it, and things to touch.
  function add(scene, draw, key, things) {
    const paint = painter();
    return {
      ...scene,
      build: () => `${scene.build()}<g data-part="drying"></g>`,
      update(root, ui) {
        scene.update(root, ui);
        const { drying } = ui.view;
        paint(root, 'drying', drying ? key(drying) : null, () => (drying ? draw(drying) : ''));
      },
      things: (ui) => (ui.view.drying ? things(scene.things(ui), ui.view.drying, ui.view) : scene.things(ui)),
    };
  }

  return {
    open,
    table: (scene) => add(scene, roomShelf, (d) => d.jars.map((j) => [j.id, Math.round(j.grams), j.lidOff, j.fog]), (list, drying) => [...list, {
      id: 'jars', name: 'Curing jars', box: [136, 146, 214, 56], chipAt: [242, 146], verb: 'Open the jars', mode: 'tap', onTap: () => open('jars'),
      reason: drying.tray.grams > 0 || drying.jars.some((j) => j.grams > 0) ? '' : 'Nothing to jar yet',
    }]),
    bed: (scene) => add(scene, roomLine, (d) => d.line.branches.map((b) => [b.id, b.place, b.at, Math.round(b.dryness * 12), b.moldy]), (list, drying) => {
      const { branches } = drying.line;
      const waiting = branches.some((b) => b.place === 'basket');
      const unaired = drying.jars.some((j) => j.grams > 0 && !j.aired && !j.lidOff);
      return [...list.map((thing) => (thing.id === 'mattress' && !thing.warning && unaired ? { ...thing, warning: "A jar hasn't been aired yet" } : thing)), {
        id: 'line', name: 'Drying line', box: [0, 304, 360, 94], chipAt: [180, 306], verb: waiting ? 'Hang your branches' : 'Check the line', mode: 'tap', onTap: () => open('line'),
        reason: branches.some((b) => b.place !== 'tray') ? '' : 'Nothing to hang yet',
      }];
    }),
    // Before the cut, while it can still wait for the evening.
    closet: (scene) => ({
      ...scene,
      things: (ui) => scene.things(ui).map((thing) => (ui.view.drying && thing.hintKey === 'harvest' ? { ...thing, warning: cutWarning(ui.view.clock.hour) } : thing)),
    }),
    // A new run: nothing on the line or in the jars is what it was.
    forget() {
      screens().line?.forget();
      screens().jars?.forget();
    },
  };
}
