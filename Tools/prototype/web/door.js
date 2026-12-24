// The front door, on its chain, and the shelf with the cash jar beside it.
// Through a shut door there is only the knock. Open, there is a gap as wide as
// the chain allows, and whoever is standing in it.
//
// The people are moving pictures on the stage under this drawing (callerstage.js), seen through a
// hole in the drawn wall. Until their pictures have come, the drawing fills that hole the old way:
// a flat hallway, and a flat person in it.

import * as art from './art.js';
import { painter } from './dom.js';
import { person } from './people.js';

const TOP = 86;
const FLOOR = 500;

// Everything but the gap in the door: a wide box with the gap cut out of it.
const aroundGap = (x, y, wide, high) => `M${x} ${y} h${wide} v${high} h${-wide} Z M178 ${TOP} v${FLOOR - TOP} h106 V${TOP} Z`;

// The empty box the people will stand in. Their code and pictures are fetched at the first touch,
// never before the title (closet.js says why).
function peopleStage(whenReady) {
  const stage = { node: null, ready: false, shows: () => false, update() {}, whenReady };
  if (typeof document === 'undefined') return stage;
  stage.node = document.createElement('div');
  stage.node.className = 'stage';
  stage.node.dataset.scene = 'door';
  stage.node.hidden = true;
  stage.node.setAttribute('aria-hidden', 'true');
  const touches = ['pointerdown', 'keydown'];
  const fetchThem = () => {
    for (const kind of touches) removeEventListener(kind, fetchThem, true);
    import('./callerstage.js').then((made) => made.createCallerStage(stage)).catch(() => {});
  };
  for (const kind of touches) addEventListener(kind, fetchThem, true);
  return stage;
}

export function createDoor(game) {
  const paint = painter();
  // When the pictures have come, the door is drawn again as it last was.
  let last = null;
  const stage = peopleStage(() => { if (last) scene.update(last.root, last.ui); });

  const scene = {
    stage: stage.node,
    id: 'door',
    name: 'Door',
    icon: '<path d="M7 24 V2 h16 v22 M3 24 h24" fill="none" stroke="currentColor" stroke-width="2.2" stroke-linecap="round"/><circle cx="19" cy="14" r="1.8" fill="currentColor"/>',

    build: () => `
      <defs><clipPath id="door-gap"><rect x="178" y="${TOP}" width="106" height="${FLOOR - TOP}"/></clipPath>
        <linearGradient id="hall" x1="0" y1="0" x2="0" y2="1"><stop offset="0" stop-color="#9fb0a9"/><stop offset="0.7" stop-color="#7b8b85"/><stop offset="1" stop-color="#5e6b67"/></linearGradient></defs>
      <path d="${aroundGap(-300, -600, 960, FLOOR + 600)}" fill="#343941" fill-rule="evenodd"/>
      <rect x="-300" y="${FLOOR}" width="960" height="400" fill="#262a30"/>
      <path d="M-300 ${FLOOR} H660" stroke="#1c1f24" stroke-width="3"/>
      <path d="${aroundGap(70, TOP - 14, 228, FLOOR - TOP + 14)}" fill="#5b636e" fill-rule="evenodd"/>
      <g clip-path="url(#door-gap)"><g data-part="hall"></g><g data-part="caller"></g></g>
      <g data-part="slab"></g>
      <g data-part="cash"></g>
      <rect x="300" y="352" width="130" height="9" fill="#7a7060"/><path d="M312 361 v20 l16 -20 Z" fill="#5d5548"/>
      <g transform="translate(332 352)"><g data-part="jar" data-touch="jar"></g></g>
      <rect x="310" y="214" width="18" height="28" rx="2" fill="#c7cdd6"/><rect x="316" y="221" width="6" height="13" rx="1" fill="#8b949f"/>`,

    update(root, ui) {
      const { view, page } = ui;
      const { door } = view;
      last = { root, ui };
      stage.update(ui);
      paint(root, 'hall', stage.ready, () => (stage.ready ? '' : `<rect x="80" y="${TOP}" width="204" height="${FLOOR - TOP}" fill="url(#hall)"/>
        <path d="M80 430 H284 V${FLOOR} H80 Z" fill="#4e5955"/>
        <rect x="196" y="150" width="62" height="280" fill="#6d7b76" stroke="#56635f"/>
        <text x="227" y="186" text-anchor="middle" font-size="15" font-weight="700" fill="#e6ece9">4A</text>`));
      paint(root, 'slab', [door.open, page.knockShake], () => (door.open
        ? `<path d="M80 ${TOP} L180 ${TOP - 12} L180 ${FLOOR + 18} L80 ${FLOOR} Z" fill="#6f6353" stroke="#94866f" stroke-width="1.5"/>
           <path d="M94 118 L166 112 L166 278 L94 276 Z M94 304 L166 306 L166 484 L94 470 Z" fill="none" stroke="#857862" stroke-width="2.4"/>
           <path d="M176 246 C200 268 252 268 286 244" fill="none" stroke="#dfe4ea" stroke-width="4.5" stroke-dasharray="7 3.5" stroke-linecap="round"/>
           <circle cx="171" cy="300" r="6" fill="#d6c48c"/><rect x="282" y="234" width="12" height="20" fill="#aab3be"/>`
        : `<g class="${page.knockShake ? 'shake' : ''}"><rect x="80" y="${TOP}" width="204" height="${FLOOR - TOP}" fill="#7a6d5b" stroke="#94866f" stroke-width="1.5"/>
           <path d="M100 112 H264 V276 H100 Z M100 304 H264 V474 H100 Z" fill="none" stroke="#8d7f69" stroke-width="3"/>
           <circle cx="182" cy="192" r="6" fill="#1b1d21" stroke="#d6c48c" stroke-width="3"/>
           <circle cx="266" cy="300" r="8" fill="#d6c48c"/>
           <rect x="246" y="236" width="42" height="7" rx="3" fill="#aab3be"/><path d="M250 243 C254 262 276 262 282 243" fill="none" stroke="#dfe4ea" stroke-width="3" stroke-dasharray="4 2.5"/></g>
           <rect x="84" y="${FLOOR - 4}" width="196" height="4" fill="${door.knocking ? '#3b4642' : '#d8e6df'}" fill-opacity="0.75"/>
           ${door.knocking ? `<rect x="84" y="${FLOOR - 4}" width="60" height="4" fill="#d8e6df" fill-opacity="0.75"/><rect x="222" y="${FLOOR - 4}" width="58" height="4" fill="#d8e6df" fill-opacity="0.75"/>` : ''}`));
      const there = door.caller ? door.caller.customer : page.leaving;
      const caller = stage.shows(there) ? '' : there;
      paint(root, 'caller', [caller, Boolean(door.caller)], () => (caller
        ? `<g transform="translate(233 162)"><g class="${door.caller ? 'caller' : 'caller-off'}">${person(caller)}</g></g>` : ''));
      paint(root, 'jar', [view.jar.cents, page.cashAnim], () => `<g class="${page.cashAnim ? 'jar-bump' : ''}">${art.cashJar(view.jar.cents)}</g>`);
      paint(root, 'cash', page.cashAnim, () => (page.cashAnim
        ? [0, 1, 2].map((i) => `<g class="cash-fly" style="animation-delay:${i * 0.12}s"><rect x="236" y="300" width="30" height="15" rx="2" fill="#7cc48b" stroke="#3f7a50"/><circle cx="251" cy="307.5" r="3.5" fill="none" stroke="#3f7a50"/></g>`).join('') : ''));
    },

    things(ui) {
      const { view, page } = ui;
      const { door } = view;
      const list = [];
      if (!door.open) {
        list.push({ id: 'door', name: 'Front door', box: [80, TOP, 204, FLOOR - TOP], chipAt: [182, 292], verb: 'Open', mode: 'tap', onTap: () => game.openDoor() });
      } else {
        list.push({ id: 'door', name: 'Front door', hintKey: 'door-close', box: [80, TOP, 96, FLOOR - TOP], chipAt: [128, 300], verb: 'Close', mode: 'tap', onTap: () => game.closeDoor() });
        if (door.caller && door.caller.status !== 'Haggling') {
          // The size written on the bag, which the player can see: never its true weight.
          const held = view.bags.find((b) => b.number === page.heldBag);
          const asked = held && held.size !== door.caller.package
            ? `They want ${ui.rules.packages.find((p) => p.row === door.caller.package).displayName}` : '';
          list.push({ id: 'gap', warning: asked, name: 'The gap in the door', box: [180, 232, 104, 200], chipAt: [234, 356], verb: 'Hand over', reason: page.heldBag ? '' : 'Bring a bag', showReason: !page.heldBag, mode: 'tap', onTap: () => game.handOver() });
        }
      }
      list.push({ id: 'jar', name: 'Cash jar', box: [306, 278, 54, 78], chipAt: [330, 274], verb: 'Count', mode: 'hold', holdMs: ui.rules.tuning.HoldCountMs, againVerb: 'Count: press again', onDone: () => game.countJar() });
      return list;
    },
  };
  return scene;
}
