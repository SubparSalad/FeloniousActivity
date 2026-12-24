// The mattress and the window. The window is the day's progress bar without a
// bar: daylight, orange, dark. Sleep is how you move on.

import { painter } from './dom.js';

const FLOOR = 452;
const SKY = {
  day: ['#a9c4dc', '#d5e2ea', '#8795a4', '#6d7a88'],
  orange: ['#7b6a86', '#f0a45e', '#5c5264', '#4a4352'],
  dark: ['#11161f', '#1d2532', '#161b24', '#10141b'],
};

function skyline(kind) {
  const [, , far, near] = SKY[kind];
  const lit = kind === 'day' ? '' : 'fill="#f5cf7a"';
  let windows = '';
  if (lit) {
    for (const [x, y] of [[176, 196], [186, 210], [216, 182], [226, 196], [216, 224], [262, 206], [272, 190], [300, 214], [310, 200]]) {
      windows += `<rect x="${x}" y="${y}" width="5" height="7" ${lit} fill-opacity="${kind === 'dark' ? 0.9 : 0.55}"/>`;
    }
  }
  return `<path d="M164 262 V190 h26 v-14 h22 v24 h20 v-42 h26 v30 h22 v-16 h24 v90 Z" fill="${far}"/>
    <path d="M164 262 V222 h18 v-12 h24 v18 h30 v-26 h20 v22 h28 v-10 h20 v48 Z" fill="${near}"/>${windows}`;
}

// The bed's pictures, and the code that shows them, are fetched at the first touch and not before,
// like the table's (table.js). The closet and the table go first: unless you are looking at the bed,
// this waits a moment and then for a quiet one.
const FADE_MS = 380;   // the drawing fades off the pictures over this long (bed.css has the same number)
const OTHERS_FIRST_MS = 1500;
function renderedBed(whenReady) {
  // Where there is no page (a test that only asks the bed for its words), there are no pictures.
  if (typeof document === 'undefined') return { node: null, ready: false, shown: false, fading: false, update() {}, whenReady };
  const node = document.createElement('div');
  node.className = 'stage';
  node.dataset.scene = 'bed';
  node.hidden = true;
  node.setAttribute('aria-hidden', 'true');
  // ready: the pictures show the bed as it is now. shown: the drawing over them is gone.
  const stage = { node, ready: false, shown: false, fading: false, update() {}, whenReady };
  // If they can't be had (no signal, or a phone too old for them) the drawing simply stays.
  const get = () => import('./bedstage.js').then((made) => made.createBedStage(stage)).catch(() => {});
  const facing = () => document.querySelector('#spotstrip [aria-current]')?.dataset.spot === 'bed';
  const wait = (since) => {
    if (facing()) get();
    else if (performance.now() - since < OTHERS_FIRST_MS) setTimeout(wait, 100, since);
    else if (typeof requestIdleCallback === 'function') requestIdleCallback(get, { timeout: OTHERS_FIRST_MS });
    else get();
  };
  // A click is in the list for a screen reader on a PC: it presses a button with a click alone.
  const touches = ['pointerdown', 'keydown', 'click'];
  const fetchThem = () => {
    for (const kind of touches) removeEventListener(kind, fetchThem, true);
    setTimeout(wait, 0, performance.now()); // after the touch has done its work: it may be the one that turns you to the bed
  };
  for (const kind of touches) addEventListener(kind, fetchThem, true);
  return stage;
}

export function createBed(game) {
  const paint = painter();
  // When the pictures have something new to show, the bed is drawn again as it last was.
  let last = null;
  const again = () => { if (last) scene.update(last.root, last.ui); };
  const stage = renderedBed(again);

  const scene = {
    id: 'bed',
    name: 'Bed',
    icon: '<path d="M3 22 V8 M3 18 h24 v4 M27 18 v-4 c0 -2 -2 -3 -4 -3 H12 v7" fill="none" stroke="currentColor" stroke-width="2.2" stroke-linecap="round" stroke-linejoin="round"/><circle cx="7.5" cy="13" r="2.4" fill="none" stroke="currentColor" stroke-width="1.8"/>',

    // The pictures of the bed, under this drawing (room.js puts them there).
    stage: stage.node,

    // The drawing that stands in is one group, so that it fades off the pictures as one picture. The
    // light over the mattress belongs to both.
    build: () => `
      <defs><linearGradient id="beam" x1="1" y1="0" x2="0" y2="1"><stop offset="0" stop-color="#ffd98a" stop-opacity="0.5"/><stop offset="1" stop-color="#ffd98a" stop-opacity="0.08"/></linearGradient>
        <radialGradient id="bed-pool"><stop offset="0" stop-color="#ffd98a" stop-opacity="0.34"/><stop offset="0.55" stop-color="#ffd98a" stop-opacity="0.16"/><stop offset="1" stop-color="#ffd98a" stop-opacity="0"/></radialGradient>
        <clipPath id="window-glass"><rect x="164" y="84" width="152" height="178"/></clipPath></defs>
      <g class="bd-drawn">
      <rect x="-300" y="-600" width="960" height="${FLOOR + 600}" fill="#343941"/>
      <g data-part="wall"></g>
      <rect x="-300" y="${FLOOR}" width="960" height="400" fill="#262a30"/>
      <path d="M-300 ${FLOOR} H660" stroke="#1c1f24" stroke-width="3"/>
      <g data-part="light"></g>
      <rect x="152" y="72" width="176" height="202" fill="#747d89"/>
      <g clip-path="url(#window-glass)" data-part="sky"></g>
      <path d="M240 84 V262 M164 173 H316" stroke="#747d89" stroke-width="7"/>
      <rect x="142" y="270" width="196" height="12" fill="#858f9c"/>
      <path d="M338 402 h10 v16 h-10 Z" fill="#c7cdd6"/><path d="M343 418 C343 444 420 440 660 444" fill="none" stroke="#16181b" stroke-width="3.5"/>
      <g transform="translate(40 0)">
        <path d="M-20 446 L252 446 L286 516 L-40 516 Z" fill="#8d8779"/>
        <path d="M-40 516 L286 516 L286 538 L-40 538 Z" fill="#6f6a5e"/>
        <path d="M-12 451 L64 451 L68 484 L-20 484 Z" fill="#d9d4c7" stroke="#b5af9f"/>
        <path d="M92 446 L252 446 L286 516 L104 516 C92 494 104 469 92 446 Z" fill="#5f6d80"/>
        <path d="M92 446 C104 469 92 494 104 516 L126 516 C112 494 124 469 112 446 Z" fill="#76859a"/>
      </g>
      </g>
      <g data-part="beam"></g>`,

    update(root, ui) {
      last = { root, ui };
      const { view } = ui;
      // The pictures are kept up to date from the moment they have come. When they show the bed, the
      // drawing over them fades away (bed.css), and from then on only the light is drawn.
      stage.update(ui);
      if (stage.ready && !stage.shown && !stage.fading) {
        const calm = document.documentElement.classList.contains('calm');
        stage.fading = true;
        root.querySelector('.bd-drawn').classList.add('bd-out');
        setTimeout(() => { stage.shown = true; again(); }, calm ? 0 : FADE_MS);
      }

      // The light on the mattress says the day is done. Over a picture it is a soft warm pool: a
      // hard-edged beam would lie on the rendered room like a sheet of colored glass.
      paint(root, 'beam', [view.mattress.lit, stage.shown], () => (!view.mattress.lit ? '' : stage.shown
        ? '<ellipse class="glow-pulse" cx="168" cy="486" rx="200" ry="92" fill="url(#bed-pool)"/>'
        : '<path class="glow-pulse" d="M460 300 L16 442 L-6 538 L330 538 Z" fill="url(#beam)"/>'));

      if (stage.shown) {
        for (const gone of ['sky', 'light', 'wall']) paint(root, gone, 'pictures', () => '');
        return;
      }

      // The old flat bed, for as long as there are no pictures.
      const kind = view.clock.window;
      paint(root, 'sky', kind, () => `<rect x="164" y="84" width="152" height="178" fill="${SKY[kind][0]}"/>
        <rect x="164" y="150" width="152" height="112" fill="${SKY[kind][1]}" fill-opacity="0.7"/>${skyline(kind)}`);
      paint(root, 'light', kind, () => (kind === 'dark' ? '' : `<path d="M120 ${FLOOR} L300 ${FLOOR} L380 640 L60 640 Z" fill="${kind === 'orange' ? '#f0a45e' : '#cfe0ee'}" fill-opacity="0.13"/>`));
      paint(root, 'wall', kind, () => `<rect x="-300" y="-600" width="960" height="${FLOOR + 600}" fill="#0b0d11" fill-opacity="${{ day: 0, orange: 0.12, dark: 0.34 }[kind]}"/>`);
    },

    things(ui) {
      const { view, core } = ui;
      const { coming, prompt } = view.mattress;
      const verbs = { SleepUntilMorning: 'Sleep until morning', Sleep: 'Sleep' };
      const nameOf = (row) => (ui.rules.contacts.find((c) => c.row === row) || { displayName: row }).displayName;
      const { knocking, caller } = view.door;
      const short = view.rent.cents - view.jar.cents;
      // What going to bed now would cost: the flat, then whoever is at the door, then the next one on the way.
      const warning = view.rent.daysUntil <= 0 && short > 0 ? `Rent is due. You're ${core.moneyText(short).replace(/\.00$/, '')} short`
        : caller ? `${nameOf(caller.customer)} is still at the door`
        : knocking ? 'Somebody is at the door'
        : view.val?.here ? 'Val is still at the door'
          : coming ? `${nameOf(coming.customer)} is coming at ${core.clockText(coming.visitMinute)}` : null;
      return [{
        id: 'mattress', name: 'Mattress', box: [10, 440, 312, 98], chipAt: [172, 436], mode: 'hold', holdMs: ui.rules.tuning.HoldSleepMs,
        verb: verbs[prompt] || 'Sleep', againVerb: 'Sleep: press again',
        warning,
        onDone: () => game.sleep(),
      }];
    },
  };
  return scene;
}
