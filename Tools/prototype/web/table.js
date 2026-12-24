// The table: where the work happens. The phone, the scale, the trays of buds
// and the sealed bags, with the fridge and Pruitt's note behind it.
//
// What you see is rendered pictures, shown by tablestage.js. This file says what can be tapped and
// what a tap does, and draws the little that lies over the pictures: a pile's grade and count. Until
// the pictures have come (and on a phone that can't show them) it also draws the whole table the old
// way, flat, so the game never waits for them.

import * as art from './art.js';
import { painter } from './dom.js';
import { escapeHtml, reasonText } from './words.js';

const MOST_TRAYS = 3; // trays of buds that fit behind the scale
const JAR = [336, 402]; // where the stash jar stands
// Where the newest tray stands, and the line the sealed bags stand on. The same places as SPOTS in
// Tools/browser-art/table.py, which renders the trays and the bags there.
export const TRAY_AT = [276, 412];
export const BAG_Y = 528;

// The trays you can see, and where each stands. Older ones are further back, so the
// harvest you just cut is in front.
export function trayPlaces(trays) {
  const cut = trays.filter((t) => t.kind !== 'stash').slice(-MOST_TRAYS);
  return cut.map((tray, i) => {
    const back = cut.length - 1 - i;
    return { tray, back, x: TRAY_AT[0] - back * 46, y: TRAY_AT[1] - back * 12 };
  });
}
export const onTable = (ui) => ui.view.trays.filter((t) => t.where === 'table' && !(t.kind === 'stash' && ui.page.held === 'stash'));

// Bags that look the same share a pile. You can't tell a light one by looking. Two harvests
// under one name are two piles: they aren't the same bud.
export function bagPiles(bags) {
  const piles = [];
  for (const bag of bags) {
    const pile = piles.find((p) => p.product === bag.product && p.size === bag.size && p.from === bag.from && p.grade === bag.grade && p.moldy === Boolean(bag.moldy));
    if (pile) pile.numbers.push(bag.number);
    else piles.push({ product: bag.product, size: bag.size, from: bag.from, grade: bag.grade, cutDay: bag.cutDay, moldy: Boolean(bag.moldy), numbers: [bag.number] });
  }
  return piles;
}

// Where each pile stands on the table's front edge. Up to four have room to spare; more stand
// closer together and start nearer the phone, so that every one can still be picked up.
export function pileSpots(count) {
  // The last pile ends short of the edge, so that its count and its stack are on the screen.
  const [first, gap] = count > 4 ? [152, 174 / (count - 1)] : [170, 52];
  return { gap, x: (index) => first + index * gap };
}

// The table's pictures, and the code that shows them, are fetched at the first touch and not before,
// like the closet's (closet.js says why). The closet goes first: it is the one that moves, so unless
// you are looking at the table, this waits about a second and then for a quiet moment.
const FADE_MS = 380;   // the drawing fades off the pictures over this long (table.css has the same number)
const CLOSET_FIRST_MS = 1000;
function renderedTable(whenReady) {
  // Where there is no page (a test that only asks the table for its words), there are no pictures.
  if (typeof document === 'undefined') return { node: null, ready: false, shown: false, fading: false, update() {}, whenReady };
  const node = document.createElement('div');
  node.className = 'stage';
  node.dataset.scene = 'table';
  node.hidden = true;
  node.setAttribute('aria-hidden', 'true');
  // ready: the pictures show the table as it is now. shown: the drawing over them is gone.
  const stage = { node, ready: false, shown: false, fading: false, update() {}, whenReady };
  // If they can't be had (no signal, or a phone too old for them) the drawing simply stays.
  const get = () => import('./tablestage.js').then((made) => made.createTableStage(stage)).catch(() => {});
  const facing = () => document.querySelector('#spotstrip [aria-current]')?.dataset.spot === 'table';
  const wait = (since) => {
    if (facing()) get();
    else if (performance.now() - since < CLOSET_FIRST_MS) setTimeout(wait, 100, since);
    else if (typeof requestIdleCallback === 'function') requestIdleCallback(get, { timeout: CLOSET_FIRST_MS });
    else get();
  };
  // A click is in the list for a screen reader on a PC: it presses a button with a click alone.
  const touches = ['pointerdown', 'keydown', 'click'];
  const fetchThem = () => {
    for (const kind of touches) removeEventListener(kind, fetchThem, true);
    setTimeout(wait, 0, performance.now()); // after the touch has done its work: it may be the one that turns you to the table
  };
  for (const kind of touches) addEventListener(kind, fetchThem, true);
  return stage;
}

// The grade over a pile's front bag, as art.bag() writes it over a drawn one.
const gradeTag = (grade) => `<g transform="scale(0.98)"><rect x="-21" y="-60" width="42" height="13" rx="3" fill="#101215" stroke="#f3f1ec"/><text x="0" y="-50.2" text-anchor="middle" font-size="9.5" font-weight="800" fill="#f3f1ec">${escapeHtml(grade.toUpperCase())}</text></g>`;
// How many bags there are in a pile of more than one.
const countBadge = (pile, x, more) => `<g transform="translate(${x + 20} ${(pile.grade ? 490 : 474) - more * 4})"><circle r="10" fill="#101215" stroke="#f3f1ec"/><text y="4" text-anchor="middle" font-size="11" font-weight="700" fill="#f3f1ec">${pile.numbers.length}</text></g>`;

export function createTable(game) {
  const paint = painter();
  // When the pictures have something new to show, the table is drawn again as it last was.
  let last = null;
  const again = () => { if (last) scene.update(last.root, last.ui); };
  const stage = renderedTable(again);

  const scene = {
    id: 'table',
    name: 'Table',
    icon: '<path d="M3 11 h24 M6 11 v12 M24 11 v12" fill="none" stroke="currentColor" stroke-width="2.2" stroke-linecap="round"/><path d="M9 11 v-6 h6 v6 M18 11 v-4 h6 v4" fill="none" stroke="currentColor" stroke-width="1.8"/>',

    // The pictures of the table, under this drawing (room.js puts them there).
    stage: stage.node,

    // The drawing that stands in is one group, so that it fades off the pictures as one picture. The
    // marks over it belong to both.
    build: () => `
      <g class="tb-drawn">
        <g data-part="room"></g>
        <g transform="translate(118 400) scale(0.9)" data-part="baggies"></g>
        <g transform="translate(322 452) scale(0.95)" data-part="scissors"></g>
        <g data-part="can"></g>
        <g data-part="trays"></g>
        <g transform="translate(222 462)" data-part="scale"></g>
        <g data-part="phone"></g>
        <g data-part="bags"></g>
      </g>
      <g data-part="marks"></g>`,

    update(root, ui) {
      last = { root, ui };
      const { view, page, rules } = ui;
      // The pictures are kept up to date from the moment they have come. When they show the table as
      // it is, the drawing over them fades away (table.css), and from then on only the marks are drawn.
      stage.update(ui);
      if (stage.ready && !stage.shown && !stage.fading) {
        const calm = document.documentElement.classList.contains('calm');
        stage.fading = true;
        root.classList.add('pictures-in');
        root.querySelector('.tb-drawn').classList.add('tb-out');
        setTimeout(() => { stage.shown = true; root.classList.remove('pictures-in'); again(); }, calm ? 0 : FADE_MS);
      }

      const held = page.heldBag;
      const piles = bagPiles(view.bags.filter((b) => b.number !== held));
      const spots = pileSpots(piles.length);
      const most = (pile) => Math.min(3, pile.numbers.length) - 1;

      // The pictures have no grade tags or counts. They are drawn here from the moment the drawing
      // starts to go, over its own, so that they don't blink.
      if (stage.fading) {
        paint(root, 'marks', piles, () => piles.map((pile, i) => (
          (pile.grade ? `<g transform="translate(${spots.x(i)} ${BAG_Y})">${gradeTag(pile.grade)}</g>` : '')
          + (pile.numbers.length > 1 ? countBadge(pile, spots.x(i), most(pile)) : ''))).join(''));
      }
      if (stage.shown) {
        for (const gone of ['room', 'baggies', 'scissors', 'can', 'trays', 'scale', 'phone', 'bags']) paint(root, gone, 'pictures', () => '');
        return;
      }

      // The old flat table, for as long as there are no pictures.
      paint(root, 'room', 'drawn', () => `<rect x="-300" y="-600" width="960" height="1000" fill="#363b43"/>
        <rect x="-300" y="380" width="960" height="500" fill="#262a30"/>
        <rect x="-14" y="38" width="122" height="350" rx="6" fill="#5a626d" stroke="#7d8693"/>
        <path d="M-14 142 H108" stroke="#424953" stroke-width="3"/>
        <path d="M96 96 v34 M96 156 v60" stroke="#a5aeb9" stroke-width="4" stroke-linecap="round"/>
        <g transform="translate(40 158)">
          <rect x="-26" y="0" width="56" height="70" fill="#eee7d8" stroke="#c9bfa7"/>
          <rect x="-10" y="-5" width="22" height="10" fill="#c9ccd1" fill-opacity="0.8"/>
          <path d="M-18 16 h40 M-18 25 h36 M-18 34 h40 M-18 43 h28 M-18 56 h14" stroke="#4a4237" stroke-width="2.4"/>
        </g>
        <rect x="124" y="262" width="300" height="140" fill="#4a515b" stroke="#6b7480"/>
        <rect x="118" y="252" width="320" height="12" fill="#7a8390"/>
        <path d="M150 252 h62 v-7 h-62 Z" fill="#2b2f36"/><ellipse cx="181" cy="244" rx="22" ry="4.5" fill="#15171a" stroke="#5c6470"/>
        <path d="M284 252 v-32 c0 -14 20 -14 20 -2" fill="none" stroke="#9aa4b0" stroke-width="5"/>
        <path d="M262 252 h72 l-6 9 h-60 Z" fill="#2b2f36"/>
        <path d="M-60 352 L420 352 L470 534 L-110 534 Z" fill="#6a5f52"/>
        <path d="M-60 352 L420 352 L428 380 L-68 380 Z" fill="#74695b"/>
        <path d="M-110 534 L470 534 L470 552 L-110 552 Z" fill="#4c443a"/>
        <path d="M-90 432 L455 432 M-100 484 L462 484" stroke="#5f5549" stroke-width="1.6"/>`);
      paint(root, 'scissors', 'drawn', () => art.scissors());
      paint(root, 'baggies', view.scale.baggies > 0, () => art.baggies(view.scale.baggies));
      paint(root, 'can', [page.canAt, page.held === 'can'], () => (page.canAt === 'table' && page.held !== 'can'
        ? `<g transform="translate(48 412) scale(1.15)"><g class="${page.nudge === 'FirstWatering' ? 'nudge' : ''}">${art.can()}</g></g>` : ''));
      const trays = onTable(ui);
      paint(root, 'trays', trays, () => {
        const jar = trays.find((t) => t.kind === 'stash');
        return (jar ? `<g transform="translate(${JAR.join(' ')})">${art.jar(jar.grams)}</g>` : '') + trayPlaces(trays).map(({ tray, x, y }) => (
          `<g transform="translate(${x} ${y}) scale(0.85)">${art.tray(tray.grams, trays.indexOf(tray) + 3)}</g>`)).join('');
      });
      paint(root, 'scale', [view.scale.reading, view.scale.exact], () => art.scale(view.scale.reading, view.scale.exact));
      paint(root, 'phone', [view.phone.lit, page.buzzing, ui.timeText], () => `<g transform="translate(84 492) scale(1.35)"><g class="${page.buzzing ? 'buzzing' : ''}">${art.phone(view.phone.lit, ui.timeText)}</g></g>`);
      paint(root, 'bags', piles, () => piles.map((pile, i) => {
        const size = rules.packages.find((p) => p.row === pile.size);
        let out = '';
        for (let n = most(pile); n >= 0; n -= 1) out += `<g transform="translate(${spots.x(i) + n * 4} ${BAG_Y - n * 4})">${art.bag(pile.product, size.displayName, 0.98 * art.bagScale(size.grams), n ? '' : pile.grade, pile.cutDay)}</g>`;
        if (pile.numbers.length > 1) out += countBadge(pile, spots.x(i), most(pile));
        return out;
      }).join(''));
    },

    things(ui) {
      const { view, page } = ui;
      // Buds with a story can be looked at closely. They go first, so that where one's tap
      // area meets the scale's, the scale still has it. A later one wins over an earlier one,
      // so the newest tray and the jar keep their whole fingertip.
      const trays = onTable(ui);
      const looks = trayPlaces(trays).filter(({ tray }) => tray.story)
        .map(({ tray, x, y }) => ({ tray, name: 'Tray of buds', box: [x - 23, y - 40, 46, 38] }));
      const jar = trays.find((t) => t.kind === 'stash' && t.story);
      if (jar) looks.push({ tray: jar, name: 'Stash jar', box: [JAR[0] - 19, JAR[1] - 46, 38, 46] });
      // One tag speaks for them all: for the one the goal strip means, or else the first.
      const meant = Math.max(0, looks.findIndex(({ tray }) => `look-${tray.key}` === page.wanted));
      const list = [
        ...looks.map(({ tray, name, box }, i) => ({ id: `look-${tray.key}`, name, hintKey: 'look', shared: i !== meant, box, chipAt: [292, 352], dotAt: [box[0] + box[2] / 2, box[1] + 8], verb: 'Look closely', mode: 'tap', onTap: () => game.openBud(tray.key) })),
        { id: 'note', name: "Pruitt's note", box: [10, 152, 62, 80], chipAt: [42, 150], verb: 'Read', mode: 'tap', onTap: () => game.open('note') },
        { id: 'phone', name: 'Phone', box: [40, 454, 90, 44], chipAt: [84, 450], verb: 'Pick up', mode: 'tap', onTap: () => game.open('phone') },
        { id: 'scale', name: 'Scale', box: [172, 414, 102, 52], chipAt: [188, 408], verb: 'Weigh and bag', reason: reasonText(view.can.weigh), mode: 'tap', onTap: () => game.open('station') },
      ];
      if (page.canAt === 'table' && page.held !== 'can') list.push({ id: 'can', name: 'Watering can', box: [2, 364, 84, 54], chipAt: [52, 360], verb: 'Pick up', mode: 'tap', onTap: () => game.pickUp('can') });
      const piles = bagPiles(view.bags.filter((b) => b.number !== page.heldBag));
      const spots = pileSpots(piles.length);
      piles.forEach((pile, i) => {
        const size = ui.rules.packages.find((p) => p.row === pile.size).displayName;
        list.push({ id: `bag-${pile.numbers[0]}`, name: `${pile.product}, ${size}${pile.grade ? `, ${pile.grade}` : ''}`, hintKey: 'bag', shared: i > 0, packed: piles.length > 1, box: [spots.x(i) - spots.gap / 2, 474, spots.gap, 58], chipAt: [(spots.x(0) + spots.x(piles.length - 1)) / 2, 556], dotAt: [spots.x(i), 542], verb: 'Pick up', mode: 'tap', onTap: () => game.pickUp(`bag:${pile.numbers[0]}`) });
      });
      return list;
    },
  };
  return scene;
}
