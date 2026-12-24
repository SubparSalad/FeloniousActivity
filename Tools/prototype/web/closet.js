// The closet: the pot under the lamp, the starter kit on its shelf and box, and
// the wall clock beside it. The plant and the soil are the only health display
// the game has, so they get the middle of the screen.
//
// What you see is rendered pictures, lit and moved by closetstage.js. This file says what can be
// tapped and what a tap does, and draws the few things that are still lines: the clock's hands
// and the sparkles. Until the pictures have come (and on a phone that can't show them) it also
// draws the whole closet the old way, flat, so the game never waits for them.

import { LIGHT_DEFS, PX_PER_CM, drawLamp, drawLight, drawPlant, drawPot, lampY } from './plant.js';
import * as art from './art.js';
import { painter } from './dom.js';
import { reasonText, seedsLeft } from './words.js';
import { potDx, potsOf, tallestCm, moved, lampsOf, gapOf } from './pots.js';

const SOIL = { x: 190, y: 424 };   // the middle of the soil: the plant grows from here
const LIGHT_HANDLE_Y = 190;        // a lamp hung high can be grabbed by its light, down to here

// A few glints around the top of the plant, for the moment it reaches a new stage.
// Drawn where the plant is: from the middle of the soil, with up as minus.
const GLINT = 'M0 -6 L1.6 -1.6 L6 0 L1.6 1.6 L0 6 L-1.6 1.6 L-6 0 L-1.6 -1.6 Z';
export function sparkles(topY) {
  return [[-30, 2, 1], [26, -6, 0.8], [-6, -22, 1.2], [38, 12, 0.7], [-40, 14, 0.75]].map(([dx, dy, size], i) => (
    `<g transform="translate(${dx} ${topY + dy}) scale(${size})"><path class="glint" style="animation-delay:${i * 0.11}s" d="${GLINT}" fill="#f6e9a8"/></g>`)).join('');
}
const CEILING = 34;
const FLOOR = 484;
const SHELF_Y = 322;
const BOX_Y = 446;
// The pot's words hang under this line, clear of the can and the plant food on the floor: over them,
// a tap meant for the can started cutting the plant. A second line or bigger text grows downward.
const CHIP_UNDER = 504;
// Where the can stands once there is a second pot: on the floor outside, left of the door frame.
export const CAN_OUT = 58;

// The core calls a pot with any plant in it taken. A dead one isn't growing: it has to come out.
const takenText = (pot) => reasonText(pot.stage === 'Dead' ? 'DeadPlant' : 'AlreadyPlanted');

// Where the wall clock hangs, in scene units, and its size beside the drawing's own. The same three
// numbers as CLOCK in Tools/browser-art/closet.py, which renders the clock there: pictures.test.mjs
// holds the two together. It hangs clear of the door's casing, which a full-size clock touched.
const CLOCK = [40, 96, 0.72];

// The hands of the rendered wall clock, which has none of its own. Drawn where that clock hangs.
function clockHands(minute) {
  const m = ((minute % 720) + 720) % 720;
  const hand = (angle, long, wide) => `<path d="M0 3 V${-long}" stroke="#191a1d" stroke-width="${wide}" stroke-linecap="round" transform="rotate(${angle.toFixed(1)})"/>`;
  return `<g transform="translate(-1.5 -1.5)">${hand((m / 720) * 360, 15, 3.4)}${hand(((m % 60) / 60) * 360, 23, 2)}<circle r="2.2" fill="#191a1d"/></g>`;
}

// The closet's pictures, and the code that shows them, are fetched at the first touch and not
// before. Everything the page asks for by itself counts toward the game's start, which has to fit
// a slow phone (Tools/prototype/build/budget.mjs), and the title screen needs none of it. This
// makes the empty box the pictures will stand in, and says what to do once they are there.
const FADE_MS = 380;   // the drawing fades off the pictures over this long (closet.css has the same number)
function renderedCloset(whenReady) {
  // Where there is no page (a test that only asks the closet for its words), there are no pictures.
  if (typeof document === 'undefined') return { node: null, ready: false, shown: false, fading: false, update() {}, topY: () => 0, whenReady };
  const node = document.createElement('div');
  node.className = 'stage';
  node.dataset.scene = 'closet';
  node.hidden = true;
  node.setAttribute('aria-hidden', 'true');
  // ready: the pictures show the closet as it is now. shown: the drawing over them is gone.
  const stage = { node, ready: false, shown: false, fading: false, update() {}, topY: () => 0, whenReady };
  // A click is in the list for a screen reader on a PC: it presses a button with a click alone.
  const touches = ['pointerdown', 'keydown', 'click'];
  const fetchThem = () => {
    for (const kind of touches) removeEventListener(kind, fetchThem, true);
    // If they can't be had (no signal, or a phone too old for them) the drawing simply stays.
    import('./closetstage.js').then((made) => made.createClosetStage(stage)).catch(() => {});
  };
  for (const kind of touches) addEventListener(kind, fetchThem, true);
  return stage;
}

export function createCloset(game) {
  const paint = painter();
  // When the pictures have something new to show, the closet is drawn again as it last was.
  let last = null;
  const again = () => { if (last) scene.update(last.root, last.ui); };
  const stage = renderedCloset(again);
  const tops = {};   // each pot's plant's top, as it was last drawn
  let grab = null;   // the lamp's height when the drag began

  const things = {
    // One of these for each pot. Its id never changes with what is in hand, so a pour or a held key stays on
    // it. The one in hand also answers to 'pot' (alias), which is what the goal strip and parts/ look for.
    pot: (ui, one, several) => {
      const { view, page } = ui;
      const { pot, can } = one;
      const x = SOIL.x + potDx(one);
      const topY = tops[one.key] || 0;
      // The plant's top in the closet's own units. The pictures say it that way already; the drawing says
      // how far above the soil.
      const top = Math.min(SOIL.y - 8, stage.shown ? topY || SOIL.y : SOIL.y + topY);
      // Side by side, each pot keeps to its own strip of floor.
      const half = several ? 35 : 44;
      const tap = () => game.focusPot(one.key);
      const base = {
        id: 'pot', ...(several ? { id: `pot-${one.key}`, alias: view.potKey === one.key ? 'pot' : undefined } : {}), potKey: one.key, name: `${pot.planted ? 'Plant' : 'Pot'}${several ? ` ${one.key.slice(3)}` : ''}`,
        box: [x - half, 416, half * 2, 70], chipAt: [x, 512], chipUnder: CHIP_UNDER, mode: 'tap',
      };
      const tall = [x - (several ? half : 62), top, (several ? half : 62) * 2, 486 - top];
      const on = (verb) => () => { tap(); verb(); };
      if (page.held === 'soil') return { ...base, verb: 'Fill the pot', reason: reasonText(can.soil), hintKey: 'fill', onTap: on(() => game.fillPot()) };
      if (page.held === 'seeds') return { ...base, verb: 'Plant a seed', reason: can.seed === 'AlreadyPlanted' ? takenText(pot) : reasonText(can.seed), hintKey: 'seed', onTap: on(() => game.plantSeed()) };
      if (page.held === 'can') {
        return {
          ...base, box: several ? [x - half, 396, half * 2, 92] : [128, 396, 124, 92], mode: 'pour', verb: page.toggles ? 'Press to pour' : 'Hold to pour', stopVerb: page.toggles ? 'Press to stop' : 'Pouring', hintKey: 'pour',
          reason: reasonText(can.pour), onStart: on(() => game.pourStart()), onTick: (ms) => game.pour(ms), onEnd: () => game.pourEnd(),
        };
      }
      if (pot.stage === 'Dead') return { ...base, box: tall, verb: 'Clear it out', reason: reasonText(can.clear), hintKey: 'clear', onTap: on(() => game.clearPot()) };
      if (pot.harvest !== 'no') {
        const words = { early: 'Harvest (early)', ready: 'Harvest', late: 'Harvest (late)' };
        return { ...base, box: tall, verb: words[pot.harvest], reason: reasonText(can.cut), hintKey: 'harvest', onTap: on(() => game.cut()) };
      }
      // Nothing to do to it: a tap still makes it the pot in hand, for the screens that look at one.
      const idle = several ? { ...base, onRefused: tap } : base; // room.js: a tap on it only says why
      if (!pot.soil) return { ...idle, verb: '', reason: 'Needs soil first' };
      if (!pot.planted) return { ...idle, verb: '', reason: 'Needs a seed' };
      return { ...idle, verb: '', reason: 'Bring the watering can' };
    },

    // One of these for each lamp. A pair share one chip, or the two would lie across each other.
    lamp: (ui, one, i, pair) => {
      const x = SOIL.x + potDx(one);
      const y = SOIL.y + lampY(one.heightCm);
      return {
        // Hung high, the lamp itself can be under the goal strip on a small phone. The second's dot stays on itself.
        id: 'lamp', ...(i ? { id: 'lamp2', dotAt: [x + 38, y + 6] } : {}), name: pair ? ['Left lamp', 'Right lamp'][i] : 'Lamp', box: [x - 46, y - 30, 92, Math.max(46, LIGHT_HANDLE_Y - (y - 30))], chipAt: [x - 84, y + 6], shared: i > 0, mode: 'drag', hintKey: 'lamp',
        verb: 'Drag up or down',
        onDragStart: () => { grab = one.heightCm; },
        onDrag: (dx, dy) => game.lamp(grab - dy / PX_PER_CM, false, one.key),
        onDragEnd: () => game.lampEnd(),
        onNudge: (step) => { game.lamp(one.heightCm - step * ui.rules.tuning.LampStepCm, true, one.key); game.lampEnd(); },
      };
    },
  };

  const scene = {
    id: 'closet',
    name: 'Closet',
    icon: '<path d="M5 2 h20 v22 h-20 Z" fill="none" stroke="currentColor" stroke-width="2"/><path d="M15 22 V14 M15 17 C10 17 9 13 9 11 C13 11 15 13 15 17 M15 15 C20 15 21 11 21 9 C17 9 15 11 15 15" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linecap="round"/>',

    // The pictures of the closet, under this drawing (room.js puts them there).
    stage: stage.node,

    build: () => `
      <defs>${LIGHT_DEFS}
        <filter id="closet-unlit" color-interpolation-filters="sRGB"><feColorMatrix type="matrix" values="0.22 0 0 0 0.067 0 0.22 0 0 0.067 0 0 0.22 0 0.067 0 0 0 1 0"/></filter>
        <linearGradient id="closet-back" x1="0" y1="0" x2="0" y2="1"><stop offset="0" stop-color="#4a4232"/><stop offset="0.65" stop-color="#3a352c"/><stop offset="1" stop-color="#2b2925"/></linearGradient>
        <clipPath id="closet-inside"><rect x="96" y="${CEILING}" width="246" height="${FLOOR - CEILING}"/></clipPath>
      </defs>
      <g data-part="wall"></g>
      <g data-part="spill"></g>
      <g data-part="frame"></g>
      <g transform="translate(${CLOCK[0]} ${CLOCK[1]}) scale(${CLOCK[2]})" data-part="clock"></g>
      <g clip-path="url(#closet-inside)"><g transform="translate(${SOIL.x} ${SOIL.y})" data-part="light"></g></g>
      <g data-part="fittings"></g>
      <g data-part="shelf"></g>
      <g transform="translate(${SOIL.x} ${SOIL.y})">
        <g data-part="pot"></g>
        <g class="plant-sway" data-part="plant"></g>
        <g data-part="lamp"></g>
      </g>
      <g data-part="can"></g>
      <g data-part="hand"></g>
      <g data-part="door"></g>`,

    update(root, ui) {
      last = { root, ui };
      const { view, page } = ui;
      const pot = view.pot;
      const lamp = { on: view.lamp.on !== false, heightCm: view.lamp.heightCm, distanceCm: view.lamp.gapCm, bestCm: ui.rules.lamp.bestGapCm, burnCm: ui.rules.lamp.burnGapCm };

      // The pictures are kept up to date from the moment they have come. When they show the closet
      // as it is, the drawing over them fades away, and from then on only the little that lies over
      // the pictures is drawn here.
      stage.update(ui);
      // While the drawn door is shut, closet.css takes what is behind it away at once in that fade.
      root.classList.toggle('door-shut', !view.closet.opened);
      // The lamp's timer is a flat drawing over the pictures (nights/dial.js), so their dark doesn't
      // reach it: with the lamp off it is dimmed here, or it glows in an unlit closet. A filter in
      // the drawing itself, because not every phone browser dims a drawn group from a style sheet.
      // Set only when it changes: this runs ten times a second.
      const timer = root.querySelector('[data-part="timer"]');
      const dim = lamp.on ? 'none' : 'url(#closet-unlit)';
      if (timer && timer.getAttribute('filter') !== dim) timer.setAttribute('filter', dim);
      if (stage.ready && !stage.shown && !stage.fading) {
        const calm = document.documentElement.classList.contains('calm');
        stage.fading = true;
        root.classList.add('pictures-in');
        setTimeout(() => { stage.shown = true; root.classList.remove('pictures-in'); again(); }, calm ? 0 : FADE_MS);
      }

      // The drawn plant sways by an animation on its group. Groups in a drawing can't be moved by the
      // phone's picture chip alone: the page has to redo its sums 60 times a second for as long as
      // one sways, even an empty one. With the pictures there, nothing in the drawing sways.
      const drawnPlant = root.querySelector('[data-part="plant"]');
      if (drawnPlant && drawnPlant.classList.contains('plant-sway') === stage.shown) drawnPlant.classList.toggle('plant-sway', !stage.shown);

      const pots = potsOf(view);
      const dx = view.potDx || 0;
      if (stage.shown) {
        for (const one of pots) tops[one.key] = one.pot.planted ? stage.topY(one.key) : 0;
        const topY = (pot.planted && tops[view.potKey || 'Pot1']) || 0;
        for (const gone of ['wall', 'spill', 'frame', 'light', 'fittings', 'shelf', 'lamp', 'can', 'door', 'pot', 'hand']) paint(root, gone, 'pictures', () => '');
        paint(root, 'clock', ['pictures', view.clock.minute], () => clockHands(view.clock.minute));
        paint(root, 'plant', ['pictures', topY, dx, page.stageGlow, page.grew], () => {
          if (!pot.planted) return '';
          // Over the plant in hand. Both count up from the soil, and the pictures give its top from the closet's.
          const up = topY - SOIL.y;
          const over = page.grew ? `${page.grew.glints ? sparkles(up) : ''}${page.grew.grewCm ? `<text class="grew-tag" x="46" y="${(up - 2).toFixed(1)}">+${page.grew.grewCm} cm</text>` : ''}`
            : page.stageGlow ? sparkles(up) : '';
          return dx ? `<g transform="translate(${dx} 0)">${over}</g>` : over;
        });
        return;
      }

      // The old flat closet, for as long as there are no pictures.
      paint(root, 'wall', 'drawn', () => `<rect x="-300" y="-600" width="960" height="${FLOOR + 600}" fill="#343941"/>
        <rect x="-300" y="${FLOOR}" width="960" height="400" fill="#262a30"/>
        <path d="M-300 ${FLOOR} H660" stroke="#1c1f24" stroke-width="3"/>`);
      paint(root, 'frame', 'drawn', () => `<rect x="88" y="${CEILING - 8}" width="262" height="${FLOOR - CEILING + 8}" fill="#565d68"/>
        <g data-inside><rect x="96" y="${CEILING}" width="246" height="${FLOOR - CEILING}" fill="url(#closet-back)"/>
        <path d="M96 ${FLOOR} L120 462 H320 L342 ${FLOOR} Z" fill="#23211d"/>
        <path d="M96 480.52 C98.72 480.36 101.39 480.19 104 480" fill="none" stroke="#16181b" stroke-width="3"/></g>
        <path d="M-300 474 C-125.6 477.88 11.25 485.51 96 480.52" fill="none" stroke="#16181b" stroke-width="3"/>`);
      paint(root, 'fittings', 'drawn', () => `<rect x="262" y="${SHELF_Y}" width="80" height="7" fill="#6b6455"/>
        <path d="M270 ${SHELF_Y + 7} l0 14 l10 -14 Z" fill="#544e42"/>
        <rect x="266" y="${BOX_Y}" width="72" height="${FLOOR - BOX_Y}" fill="#8a7455" stroke="#a88f6b"/>
        <path d="M302 ${BOX_Y} V${FLOOR}" stroke="#a88f6b" stroke-width="5" stroke-opacity="0.5"/>`);
      paint(root, 'clock', view.clock.minute, () => art.clock(view.clock.minute));
      const beside = (one, svg) => (potDx(one) && svg ? `<g transform="translate(${potDx(one)} 0)">${svg}</g>` : svg);
      const looks = pots.map(({ key, pot: each }) => [key, each.stage, each.size, each.heightCm, each.budFill, each.droop, each.yellowing, each.tipBurn, each.legginess, each.maleFlowers, each.malesOpen, each.waitingForNight, each.seeded]);
      paint(root, 'plant', [looks, page.pot, page.sprout, page.stageGlow, page.grew], () => pots.map((one) => {
        tops[one.key] = 0;
        if (!one.pot.planted) return '';
        const drawn = drawPlant(one.pot);
        tops[one.key] = drawn.topY;
        const mine = !view.potKey || view.potKey === one.key;
        if (page.sprout && mine) return beside(one, `<g class="sprout-pop">${drawn.svg}</g>`);
        if (page.grew && mine) { // overnight, from last night's height to this one, with the difference beside it
          const { from, grewCm, glints } = page.grew;
          return beside(one, `<g class="grow-up" style="--from:${from.toFixed(3)}">${drawn.svg}</g>${glints ? sparkles(drawn.topY) : ''}${grewCm ? `<text class="grew-tag" x="46" y="${(drawn.topY - 2).toFixed(1)}">+${grewCm} cm</text>` : ''}`);
        }
        return beside(one, page.stageGlow && mine ? `<g class="stage-pop">${drawn.svg}</g>${sparkles(drawn.topY)}` : drawn.svg);
      }).join(''));
      const tallest = Math.min(0, ...Object.values(tops));
      const hung = lampsOf(view).map((one) => ({ dx: potDx(one), lamp: { ...lamp, heightCm: one.heightCm, distanceCm: gapOf(view, one) } }));
      const each = (draw) => hung.map((one) => (one.dx ? `<g transform="translate(${one.dx} 0)">${draw(one.lamp)}</g>` : draw(one.lamp))).join('');
      paint(root, 'light', [hung, tallest], () => each((one) => drawLight(one, tallest)));
      paint(root, 'lamp', [hung.map((one) => [one.dx, one.lamp.heightCm]), lamp.on], () => each((one) => drawLamp(one, CEILING - SOIL.y)));
      paint(root, 'pot', pots.map(({ key, pot: each }) => [key, each.soil, each.planted, Math.round(each.soilWater * 50), each.rootsSoaked, each.dripping, each.stage === 'Seed']), () => pots.map((one) => beside(one, drawPot({
        hasSoil: one.pot.soil, planted: one.pot.stage === 'Seed', water: one.pot.soilWater, soaked: one.pot.rootsSoaked, dripping: one.pot.dripping, puddle: one.pot.dripping ? 0.7 : one.pot.rootsSoaked ? 0.4 : 0,
      }))).join(''));
      paint(root, 'spill', view.closet.opened, () => (view.closet.opened
        ? `<path d="M96 ${FLOOR} L342 ${FLOOR} L400 720 L20 720 Z" fill="#ffd98a" fill-opacity="0.1"/>`
        : `<path d="M100 ${FLOOR} L338 ${FLOOR} L356 540 L82 540 Z" fill="#ffd98a" fill-opacity="0.07"/>`));

      const jar = view.trays.find((t) => t.where === 'closet');
      const spot = (thing, x, y) => `${x + moved(view, thing)[0]} ${y + moved(view, thing)[1]}`;
      const wiggle = (id) => (page.nudge === id ? ' class="nudge"' : '');
      paint(root, 'shelf', [page.held === 'soil', page.held === 'seeds', seedsLeft(view), jar && jar.grams, page.nudge, moved(view, 'soil')[0]], () => `
        ${page.held === 'soil' ? '' : `<g transform="translate(${spot('soil', 286, SHELF_Y)})"><g${wiggle('FillPot')}>${art.soilBag()}</g></g>`}
        ${page.held === 'seeds' ? '' : `<g transform="translate(${spot('seeds', 325, SHELF_Y)})"><g${wiggle('PlantSeed')}>${art.seedPacket(seedsLeft(view))}</g></g>`}
        ${jar ? `<g transform="translate(${spot('stash', 302, BOX_Y)})">${art.jar(jar.grams)}</g>` : ''}`);
      const canX = pots.length > 1 ? CAN_OUT : 116; // a second pot stands where the can did
      paint(root, 'can', [page.held === 'can', page.canAt, page.nudge, canX], () => (page.canAt === 'closet' && page.held !== 'can'
        ? `<g transform="translate(${canX} ${FLOOR + 4}) scale(-1 1)"><g${wiggle('FirstWatering')}>${art.can()}</g></g>` : ''));
      paint(root, 'hand', [page.pouring, page.held === 'can', dx], () => {
        if (page.held !== 'can' || !page.pouring) return '';
        const x = SOIL.x + dx;
        return `<g transform="translate(${x + 62} ${SOIL.y - 54})">${art.can(-38)}</g>
          <path class="pour-stream" d="M${x + 25} ${SOIL.y - 52} C${x + 14} ${SOIL.y - 52} ${x + 7} ${SOIL.y - 30} ${x + 6} ${SOIL.y + 2}" fill="none" stroke="#9ccdf0" stroke-width="4" stroke-linecap="round"/>`;
      });
      paint(root, 'door', [view.closet.opened, page.nudge === 'OpenCloset'], () => (view.closet.opened
        ? '<path d="M342 26 L372 6 L372 530 L342 492 Z" fill="#4b525d" stroke="#6f7784"/><circle cx="364" cy="272" r="4" fill="#c3cad4"/>'
        // Shut, it covers the whole doorway, with the lamp showing under it.
        : `<g class="${page.nudge === 'OpenCloset' ? 'nudge' : ''}"><rect x="96" y="${CEILING}" width="246" height="${FLOOR - CEILING}" fill="#4b525d" stroke="#7d8693" stroke-width="1.5"/>
           <path d="M122 ${CEILING + 30} H316 V240 H122 Z M122 272 H316 V${FLOOR - 34} H122 Z" fill="none" stroke="#6a7380" stroke-width="2"/>
           <circle cx="110" cy="256" r="5.5" fill="#d2d8e0"/>
           <rect x="100" y="${FLOOR - 4}" width="238" height="4" fill="#ffd98a" fill-opacity="0.6"/></g>`));
    },

    things(ui) {
      const { view, page } = ui;
      if (!view.closet.opened) {
        return [{ id: 'closet-door', name: 'Closet door', box: [96, CEILING, 246, FLOOR - CEILING], chipAt: [140, 250], verb: 'Open', mode: 'tap', onTap: () => game.openCloset() }];
      }
      // The lamp hangs in front: a plant that has grown past it can't be in the way of moving it.
      const pots = potsOf(view);
      const several = pots.length > 1;
      const lamps = lampsOf(view);
      const list = [...pots.map((one) => things.pot(ui, one, several)), ...lamps.map((one, i) => things.lamp(ui, one, i, lamps.length > 1))];
      const free = !page.pouring;
      // The bag and the packet are worth picking up while any pot can take them.
      const full = pots.every((one) => one.pot.soil);
      const planted = pots.every((one) => one.pot.planted);
      // With three pots these stand on the floor (pots.js).
      const to = (thing, [x, y, ...rest]) => [x + moved(view, thing)[0], y + moved(view, thing)[1], ...rest];
      if (free && page.held !== 'soil') list.push({ id: 'soil', name: 'Soil bag', box: to('soil', [250, SHELF_Y - 58, 50, 58]), chipAt: to('soil', [284, SHELF_Y - 62]), verb: 'Pick up', reason: full ? reasonText('HasSoil') : '', mode: 'tap', onTap: () => game.pickUp('soil') });
      if (free && page.held !== 'seeds') list.push({ id: 'seeds', name: 'Seed packet', box: to('seeds', [310, SHELF_Y - 36, 32, 40]), chipAt: to('seeds', [322, SHELF_Y + 34]), dotAt: to('seeds', [326, SHELF_Y - 44]), verb: 'Pick up', reason: planted ? takenText(view.pot) : view.pot.seeds < 1 ? reasonText('NoSeeds') : '', showReason: !planted && view.pot.seeds < 1, mode: 'tap', onTap: () => game.pickUp('seeds') });
      if (free && view.trays.some((t) => t.where === 'closet')) list.push({ id: 'stash', name: 'Stash jar', box: to('stash', [282, BOX_Y - 44, 40, 48]), chipAt: to('stash', [302, BOX_Y - 46]), verb: 'Pick up', mode: 'tap', onTap: () => game.pickUp('stash') });
      const canBox = several ? CAN_OUT - 26 : 94;
      if (free && page.canAt === 'closet' && page.held !== 'can') list.push({ id: 'can', name: 'Watering can', box: [canBox, FLOOR - 38, 52, 44], chipAt: [canBox + 10, FLOOR - 40], verb: 'Pick up', mode: 'tap', onTap: () => game.pickUp('can') });
      return list;
    },
  };
  return scene;
}
