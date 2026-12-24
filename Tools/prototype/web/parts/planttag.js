// The name stake in the pot: the strain's name, and on a tap how long this stage lasts for a real
// plant. Every number here comes from docs/research/cannabis-books.md. The game's own speed is a
// game choice, and the card says so.

import { painter, setHtml } from '../dom.js';
import { escapeHtml } from '../words.js';

// The middle of the soil, as in closet.js. Another pot would bring its own.
const SOIL = { x: 190, y: 424 };

// A real plant, stage by stage: what the stage is called, and how long it lasts.
const STAGES = {
  Seed: ['Sprouting', () => 'A real seed takes 2 to 14 days to sprout.'],
  Seedling: ['Seedling', () => 'A real plant is a seedling for 1 to 6 weeks.'],
  Vegetative: ['Leafy growth', (byAge) => (byAge
    ? 'A real autoflower can’t be held here. It starts to flower when it is old enough, whatever the light does.'
    : 'A real grower keeps it here for 1 to 5 months, as long as they choose.')],
  Flowering: ['Flowering', () => 'Real plants commonly flower for 6 to 10 weeks.'],
  Ripe: ['Ripe', () => 'The best time to cut a real one lasts perhaps 5 to 7 days.'],
  Overripe: ['Past ripe', () => 'A real one left too long loses strength.'],
  Dead: ['Dead', () => 'This one has no stages left.'],
};

// What is on record for the real strain, by its row in the game's tables.
const STRAINS = {
  ShortNotice: 'Sellers of real Northern Lights Auto say about 10 to 13 weeks from seed to ripe.',
  RentParty: 'Real Maui Wowie flowers for about 8 to 11 weeks. One seller says up to 15.',
  QuietNeighbor: 'Sellers of real Afghan Kush say about 7 to 8 weeks of flowering. One guide says as few as 5.',
  Bagseed: 'Bagseed is whatever came out of somebody\'s ounce. Nothing about it is on record.',
};

// What the card says about the plant in this pot. seeds is what each packet says (rules.seeds).
export function tagFacts(pot, seeds = []) {
  // pot.cross: a home cross, by its name or its parents. Its strain row is only the plant it came off.
  const seed = pot.cross ? undefined : seeds.find((kind) => kind.strain === pot.strain);
  const byAge = seed?.flowersBy === 'age';
  // Where ripeness is read off the resin, the stake doesn't say it for you.
  const reading = pot.loupe && (pot.stage === 'Flowering' || pot.stage === 'Ripe');
  const [stage, length] = STAGES[reading ? 'Flowering' : pot.stage] || ['', () => ''];
  return {
    name: pot.cross || seed?.displayName || 'My own cross',
    stage,
    length: length(byAge),
    strain: pot.cross ? '' : STRAINS[pot.strain] || '',
  };
}

// How high the stake's label is, one word of the name to a line.
const labelHeight = (name) => name.split(' ').length * 9.5 + 7;

// The stake itself, stuck in the soil at the pot's left side: the bottle of plant food and its
// word stand on the right.
export function stakeArt(name, soil = SOIL) {
  const tall = labelHeight(name);
  const top = -13 - tall;
  return `<g transform="translate(${soil.x - 25} ${soil.y})">
    <path d="M-2 4 L-15 -14" stroke="#b9b09d" stroke-width="3.5" stroke-linecap="round"/>
    <rect x="-49" y="${top}" width="46" height="${tall}" rx="2.5" fill="#d9d0bd" stroke="#8d8471"/>
    ${name.split(' ').map((word, i) => `<text x="-26" y="${top + 11 + i * 9.5}" text-anchor="middle" font-size="8.5" font-weight="700" fill="#2c261f">${escapeHtml(word)}</text>`).join('')}
  </g>`;
}

export default function planttag(app) {
  const paint = painter();
  const card = typeof document === 'undefined' ? null : makeCard();

  function makeCard() {
    const sheet = document.createElement('link');
    sheet.rel = 'stylesheet';
    sheet.href = new URL('./planttag.css', import.meta.url).href;
    document.head.appendChild(sheet);

    const root = document.createElement('div');
    root.className = 'screen clear planttag';
    root.innerHTML = '<div class="planttag-card"><div class="planttag-words"></div><button class="btn primary" data-act="back">Close</button></div>';
    root.addEventListener('click', (event) => { if (event.target.closest('[data-act="back"]')) app.game.close(); });

    const draw = ({ view, rules }) => {
      if (!view.pot.planted) return; // the last words stay while the card goes
      const facts = tagFacts(view.pot, rules.seeds);
      setHtml(root.querySelector('.planttag-words'), `<h2>${escapeHtml(facts.name)}</h2>
        <p><strong>${facts.stage}.</strong> ${facts.length}</p>
        ${facts.strain ? `<p>${facts.strain}</p>` : ''}
        <p class="dim">Plants in this game grow far faster than real ones.</p>`);
    };
    return { el: root, region: 'room', escapes: true, opened: draw, update: draw };
  }

  return {
    screens: card ? { planttag: card } : {},
    scenes: {
      closet: (scene) => ({
        ...scene,
        build: () => `${scene.build()}<g data-part="planttag"></g>`,
        update(root, ui) {
          scene.update(root, ui);
          const { view, rules } = ui;
          const there = view.closet.opened && view.pot.planted;
          const dx = view.potDx || 0; // it stands in the pot in hand
          paint(root, 'planttag', [there, view.pot.strain, view.pot.cross, dx], () => (there ? stakeArt(tagFacts(view.pot, rules.seeds).name, { x: SOIL.x + dx, y: SOIL.y }) : ''));
          // Dark with the lamp off, like the other flat drawings over the closet's pictures (parts/feed.js).
          const drawn = root.querySelector('[data-part="planttag"]');
          const dim = view.lamp.on === false ? 'url(#closet-unlit)' : 'none';
          if (drawn && drawn.getAttribute('filter') !== dim) drawn.setAttribute('filter', dim);
        },
        things(ui) {
          const { view, page } = ui;
          const things = scene.things(ui) || [];
          // Only empty-handed: while something is held, a tap by the pot is meant for the pot.
          if (!view.closet.opened || !view.pot.planted || page.held || page.pouring) return things;
          // Just before the lamp: later things win where two places meet, so it wins over the pot (whose
          // place reaches up the plant) and gives way to the lamp and the timer. Its word stands left of
          // the label, clear of the timer above and the can's word below.
          const middle = SOIL.y - 13 - labelHeight(tagFacts(view.pot, ui.rules.seeds).name) / 2;
          const x = SOIL.x + (view.potDx || 0);
          const stake = {
            id: 'planttag', name: 'Name stake', box: [x - 75, SOIL.y - 60, 48, 48], chipAt: [x - 106, middle + 14], dotAt: [x - 70, SOIL.y - 44],
            verb: 'Read', mode: 'tap', onTap: () => app.game.open('planttag'),
          };
          const lamp = things.findIndex((thing) => thing.id === 'lamp');
          const at = lamp < 0 ? 0 : lamp;
          return [...things.slice(0, at), stake, ...things.slice(at)];
        },
      }),
    },
  };
}
