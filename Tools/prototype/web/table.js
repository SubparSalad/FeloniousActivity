// The table: where the work happens. The phone, the scale, the trays of buds
// and the sealed bags, with the fridge and Pruitt's note behind it.

import * as art from './art.js';
import { painter } from './dom.js';
import { reasonText } from './words.js';

const MOST_TRAYS = 3; // trays of buds that fit behind the scale
const JAR = [336, 402]; // where the stash jar stands

// The trays you can see, and where each stands. Older ones are further back, so the
// harvest you just cut is in front.
function trayPlaces(trays) {
  const cut = trays.filter((t) => t.kind !== 'stash').slice(-MOST_TRAYS);
  return cut.map((tray, i) => {
    const back = cut.length - 1 - i;
    return { tray, x: 276 - back * 46, y: 412 - back * 12 };
  });
}
const onTable = (ui) => ui.view.trays.filter((t) => t.where === 'table' && !(t.kind === 'stash' && ui.page.held === 'stash'));

// Bags that look the same share a pile. You can't tell a light one by looking. Two harvests
// under one name are two piles: they aren't the same bud.
export function bagPiles(bags) {
  const piles = [];
  for (const bag of bags) {
    const pile = piles.find((p) => p.product === bag.product && p.size === bag.size && p.from === bag.from && p.grade === bag.grade && p.moldy === Boolean(bag.moldy));
    if (pile) pile.numbers.push(bag.number);
    else piles.push({ product: bag.product, size: bag.size, from: bag.from, grade: bag.grade, moldy: Boolean(bag.moldy), numbers: [bag.number] });
  }
  return piles;
}

// Where each pile stands on the table's front edge. Up to four have room to spare; more stand
// closer together and start nearer the phone, so that every one can still be picked up.
function pileSpots(count) {
  // The last pile ends short of the edge, so that its count and its stack are on the screen.
  const [first, gap] = count > 4 ? [152, 174 / (count - 1)] : [170, 52];
  return { gap, x: (index) => first + index * gap };
}

export function createTable(game) {
  const paint = painter();

  return {
    id: 'table',
    name: 'Table',
    icon: '<path d="M3 11 h24 M6 11 v12 M24 11 v12" fill="none" stroke="currentColor" stroke-width="2.2" stroke-linecap="round"/><path d="M9 11 v-6 h6 v6 M18 11 v-4 h6 v4" fill="none" stroke="currentColor" stroke-width="1.8"/>',

    build: () => `
      <rect x="-300" y="-600" width="960" height="1000" fill="#363b43"/>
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
      <path d="M-90 432 L455 432 M-100 484 L462 484" stroke="#5f5549" stroke-width="1.6"/>
      <g transform="translate(118 400) scale(0.9)" data-part="baggies"></g>
      <g transform="translate(322 452) scale(0.95)">${art.scissors()}</g>
      <g data-part="can"></g>
      <g data-part="trays"></g>
      <g transform="translate(222 462)" data-part="scale"></g>
      <g data-part="phone"></g>
      <g data-part="bags"></g>`,

    update(root, ui) {
      const { view, page, rules } = ui;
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
      const held = page.heldBag;
      const piles = bagPiles(view.bags.filter((b) => b.number !== held));
      const spots = pileSpots(piles.length);
      paint(root, 'bags', piles, () => piles.map((pile, i) => {
        const size = rules.packages.find((p) => p.row === pile.size);
        const more = Math.min(3, pile.numbers.length) - 1;
        let out = '';
        for (let n = more; n >= 0; n -= 1) out += `<g transform="translate(${spots.x(i) + n * 4} ${528 - n * 4})">${art.bag(pile.product, size.displayName, 0.98, n ? '' : pile.grade)}</g>`;
        if (pile.numbers.length > 1) out += `<g transform="translate(${spots.x(i) + 20} ${(pile.grade ? 490 : 474) - more * 4})"><circle r="10" fill="#101215" stroke="#f3f1ec"/><text y="4" text-anchor="middle" font-size="11" font-weight="700" fill="#f3f1ec">${pile.numbers.length}</text></g>`;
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
}
