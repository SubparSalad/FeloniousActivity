// Pollen in the closet, as the page shows it (the screen half of step P3 of
// docs/proposals/your-own-cross.md): the puff when pollen lands, a seeded female that looks
// seeded, pale and then dark, and the line on the morning card. The rules are the core's
// (pollen.test.mjs), so the views here are written by hand. How it looks takes eyes.
//
// Usage: node pollen-screen.test.mjs <built web folder>

import assert from 'node:assert/strict';
import { readFileSync } from 'node:fs';
import { mock } from 'node:test';

mock.timers.enable({ apis: ['setTimeout'] });

const { default: closetPollen, PUFF_MS } = await import('../web/parts/closetpollen.js');
const art = await import('../web/pollen.js');
const { createCloset } = await import('../web/closet.js');
const { drawPlant } = await import('../web/plant.js');
const { jointCloseUp } = await import('../web/closeups/males.js');
const { said } = await import('../web/joint.js');
const { eveningOf, pollenNews } = await import('../web/morning.js');
const { personal } = await import('../web/friends/member.js');
const { seen } = await import('../web/friends/seen.js');

const settle = () => new Promise((resolve) => { setImmediate(resolve); });

const plant = (more = {}) => ({
  planted: true, soil: true, stage: 'Flowering', size: 0.8, heightCm: 60, budFill: 0.6, droop: 0, yellowing: 0, tipBurn: 0, legginess: 0,
  soilWater: 0.5, harvest: 'no', maleFlowers: false, malesOpen: 0, waitingForNight: false, ...more,
});
const two = (mother = {}, father = {}, more = {}) => {
  const pots = [{ key: 'Pot1', sideCm: 0, pot: plant(mother), can: {} }, { key: 'Pot2', sideCm: -40, pot: plant({ budFill: 0, ...father }), can: {} }];
  return { phase: 'awake', closet: { opened: true }, lamp: { on: true, heightCm: 100, gapCm: 40 }, pots, pot: pots[0].pot, can: {}, potKey: 'Pot1', potDx: 0, clock: { day: 3, minute: 700 }, jar: { cents: 0 }, trays: [], ...more };
};

// ---- The part: the puff, and the mark on each pot

// A stand-in for the closet's drawing, and for the pictures' pot units beside it.
function stand() {
  const layer = { innerHTML: '', attributes: {}, getAttribute(name) { return this.attributes[name] ?? null; }, setAttribute(name, value) { this.attributes[name] = value; }, removeAttribute(name) { delete this.attributes[name]; } };
  const units = { Pot1: { dataset: {} }, Pot2: { dataset: {} } };
  const section = { querySelector: (name) => units[/data-pot="(Pot\d)"/.exec(name)?.[1]] || null };
  const root = { querySelector: (name) => (name === '[data-part="pollen"]' ? layer : null), closest: () => section };
  return { root, layer, units };
}

let loads = 0;
const app = { open: '', room: { spot: 'closet' }, draw: () => {} };
const part = closetPollen(app, () => { loads += 1; return Promise.resolve(art); });
const scene = part.scenes.closet({ id: 'closet', build: () => '<g data-part="door"></g>', update() {} });
const { root, layer, units } = stand();
const draw = (view) => scene.update(root, { view, page: {} });
assert.match(scene.build(), /<g data-part="door"><\/g>.*data-part="pollen"[^>]*pointer-events="none"/s, 'its layer lies over the closet and takes no taps');

// A run without pollen never fetches the drawing.
draw(two());
await settle();
assert.equal(loads, 0);
assert.equal(layer.innerHTML, '');

// Pollen lands while the player is somewhere else: the puff waits for them.
const seededView = two({ seeded: 'pale' }, { joint: { male: true, open: true } });
app.open = 'trim';
part.cues.Pollen({ cue: 'Pollen', from: 'Pot2', pots: ['Pot1'] });
draw(seededView);
await settle();
draw(seededView);
assert.equal(loads, 1);
assert.equal(layer.innerHTML, '', 'a screen is up');
app.open = '';
app.room.spot = 'table';
draw(seededView);
assert.equal(layer.innerHTML, '', 'they face the table');
app.room.spot = 'closet';
draw({ ...seededView, closet: { opened: false } });
assert.equal(layer.innerHTML, '', 'the door is shut');
mock.timers.tick(PUFF_MS * 2); // and it waits as long as it takes
draw(seededView);
const puffed = layer.innerHTML;
assert.match(puffed, /class="pollen-speck"/);
draw(seededView);
assert.equal(layer.innerHTML, puffed, 'drawn once, so it plays through');
assert.equal(layer.getAttribute('filter'), null);

// Lamp off: it goes dark with the rest of the drawing.
draw({ ...seededView, lamp: { ...seededView.lamp, on: false } });
assert.equal(layer.getAttribute('filter'), 'url(#closet-unlit)');
draw(seededView);
assert.equal(layer.getAttribute('filter'), null);

// And it is over.
mock.timers.tick(PUFF_MS);
draw(seededView);
assert.equal(layer.innerHTML, '');

// A night or a new run drops one that nobody saw: the morning card says it.
for (const drop of [() => part.view(seededView, { ...seededView, phase: 'summary' }), () => part.runStarted()]) {
  app.open = 'pause';
  part.cues.Pollen({ cue: 'Pollen', from: 'Pot2', pots: ['Pot1'] });
  drop();
  app.open = '';
  draw(seededView);
  assert.equal(layer.innerHTML, '');
}

// Each pot's pictures are told whether its plant has seeds, and which.
assert.deepEqual([units.Pot1.dataset.seeded, units.Pot2.dataset.seeded || ''], ['pale', '']);
draw(two({ seeded: 'dark' }, { seeded: 'pale' }));
assert.deepEqual([units.Pot1.dataset.seeded, units.Pot2.dataset.seeded], ['dark', 'pale']);
draw(two({ planted: false, stage: '' }));
assert.deepEqual([units.Pot1.dataset.seeded, units.Pot2.dataset.seeded], ['', '']);

// A game that was just loaded has no puff, but it has the seeds: the drawing is fetched for those too.
let fetched = 0;
const loaded = closetPollen(app, () => { fetched += 1; return Promise.resolve(art); });
loaded.scenes.closet({ build: () => '', update() {} }).update(stand().root, { view: two({ seeded: 'dark' }), page: {} });
assert.equal(fetched, 1);

// One pot alone has no `pots` in its view.
const alone = { ...seededView, pots: undefined, potKey: undefined, pot: plant({ seeded: 'pale' }) };
const single = stand();
scene.update(single.root, { view: alone, page: {} });
assert.equal(single.units.Pot1.dataset.seeded, 'pale');

// ---- The drawing of the puff

const svg = art.puffSvg(seededView, { from: 'Pot2', pots: ['Pot1'] });
const specks = [...svg.matchAll(/class="pollen-speck" cx="([-\d.]+)" cy="([-\d.]+)"[^>]*--dx:([-\d.]+)px;--dy:([-\d.]+)px/g)].map((found) => found.slice(1).map(Number));
assert.ok(specks.length >= 12, `dust enough to see (${specks.length})`);
const male = 190 - 40 * 2.5;
for (const [x, y, dx] of specks) {
  assert.ok(Math.abs(x + dx - male) < 26, `it starts at him (${x + dx})`);
  assert.ok(x > male - 40 && x < 250 && y > 60 && y < 440, `and ends between him and the top of her (${x}, ${y})`);
}
assert.ok(specks.some(([x]) => Math.abs(x - 190) < 30), 'some of it reaches her');
assert.equal(art.puffSvg({ ...seededView, pots: seededView.pots.map((one) => ({ ...one, pot: plant() })) }, { from: 'Pot2', pots: ['Pot1'] }), '', 'nothing once she is gone');
assert.equal(art.puffSvg(seededView, { from: 'Pot2', pots: ['Pot3'] }), '');

// ---- The seeds in the buds, on the pictures and on the flat drawing

for (const shape of ['top', 'small']) {
  const [pale, dark] = [art.budSeeds(shape, 'pale'), art.budSeeds(shape, 'dark')];
  assert.notEqual(pale, dark);
  assert.ok(!pale.includes(art.STRIPE) && dark.includes(art.STRIPE), 'dark seeds are striped too: more than a color tells them apart');
}

const sheet = (name) => readFileSync(new URL(`../web/${name}`, import.meta.url), 'utf8');
const [css, closetCss] = [sheet('pollen.css'), sheet('closet.css')];
for (const [shape, ripe] of [['top', 'pale'], ['top', 'dark'], ['small', 'pale'], ['small', 'dark']]) assert.ok(closetCss.includes(`var(--seeds-${shape}-${ripe})`), `${shape} ${ripe}`);
assert.match(closetCss, /\.plant\.dead[^{]*::after[^{]*\{[^}]*display: none/);
assert.match(css, /:root\.calm \.pollen-speck[^{]*\{[^}]*animation: none/);
assert.match(css, /prefers-reduced-motion: reduce\)[\s\S]*\.pollen-speck[\s\S]*animation: none/);

const flat = (seeded) => drawPlant(plant({ seeded })).svg;
assert.equal(flat(undefined), drawPlant(plant()).svg, 'a plant without seeds is drawn as it was');
assert.equal(new Set([flat(), flat('pale'), flat('dark')]).size, 3);
assert.equal(drawPlant(plant({ seeded: 'dark', stage: 'Dead' })).svg, drawPlant(plant({ stage: 'Dead' })).svg);

// The flat drawing is drawn again when the seeds come, and when they darken.
const nodes = {};
const fake = { classList: { toggle() {}, add() {}, remove() {} }, querySelector: (name) => (nodes[name] ||= { innerHTML: '', classList: { contains: () => false, toggle() {} }, getAttribute: () => null, setAttribute() {} }) };
const closet = createCloset({});
const rules = { lamp: { bestGapCm: 40, burnGapCm: 25 }, tuning: {} };
const drawn = (seeded) => {
  const pot = plant({ seeded, seeds: 1 });
  closet.update(fake, { view: { closet: { opened: true }, lamp: { on: true, heightCm: 100, gapCm: 40 }, pot, can: {}, clock: { minute: 0 }, trays: [] }, page: {}, rules });
  return nodes['[data-part="plant"]'].innerHTML;
};
assert.equal(new Set([drawn(undefined), drawn('pale'), drawn('dark')]).size, 3);

// ---- The close look at a joint: the seed in the pod

const looks = [undefined, 'pale', 'dark'].map((seeded) => jointCloseUp({ sex: 'female', seeded, seed: 3 }));
assert.equal(new Set(looks).size, 3);
assert.equal(said({ male: false }), 'Two pale hairs in a V. A female.');
assert.match(said({ male: false, seeded: 'pale' }), /pale.*wouldn't sprout/i);
assert.match(said({ male: false, seeded: 'dark' }), /dark.*ripe/i);

// ---- The morning card

const core = { text: ({ line }) => line };
const news = { pots: ['Pot1'], line: { line: 'There are seeds in the buds.', values: {} } };
const morning = two({ seeded: 'pale' }, {}, { phase: 'summary', summary: { plantLine: null, pollen: news } });
assert.deepEqual(pollenNews({ view: morning, core }), { line: 'There are seeds in the buds.', where: 'Plant 1' });
assert.equal(pollenNews({ view: { ...morning, pots: undefined }, core }).where, '', 'one pot needs no number');
assert.equal(pollenNews({ view: { ...morning, pots: [...morning.pots, {}], summary: { pollen: { ...news, pots: ['Pot1', 'Pot3'] } } }, core }).where, 'Plants 1 and 3');
assert.equal(pollenNews({ view: { ...morning, summary: { plantLine: null } }, core }), null);
assert.equal(pollenNews({ view: { ...morning, summary: { pollen: { ...news, line: null } } }, core }), null);
// Kept for the card that welcomes somebody back, after the game woke up without them.
assert.deepEqual(eveningOf(two(), morning).pollen, news);
assert.equal(eveningOf(two(), two()).pollen, null);
assert.deepEqual(pollenNews({ view: two(), core }, eveningOf(two(), morning).pollen), { line: 'There are seeds in the buds.', where: 'Plant 1' });

// The card at the end of the day says it.
const element = () => ({
  className: '', innerHTML: '', children: [], addEventListener() {}, contains: () => false,
});
globalThis.document = {
  activeElement: null,
  createElement: () => {
    const node = element();
    node.children = [element(), element()];
    return node;
  },
};
const { createSummary } = await import('../web/cards.js');
const summary = createSummary({ sound() {} });
const money = { day: 3, rentWeekday: 6, daysUntilRent: 3, rentCents: 100, moneyInCents: 0, moneyOutCents: 0, cashCents: 0, bagsSold: 0, harvests: [] };
const card = (pollen) => {
  const view = { ...morning, book: { new: [] }, rent: { daysUntil: 3, cents: 100 }, jar: { cents: 0 }, summary: { ...money, pollen }, phone: {} };
  summary.update({ view, page: {}, rules: { visitFirstHour: 17, jobs: [] }, core: { ...core, dayText: () => 'Monday 00:00', clockText: () => '', moneyText: () => '$0', storageLasts: true } });
  return summary.el.children[0].innerHTML;
};
assert.match(card(news), /pollen-line[^>]*>There are seeds in the buds\.[\s\S]*Plant 1/);
assert.doesNotMatch(card(undefined), /pollen-line/);

// ---- Friends: a friend sees it too

assert.ok(!personal({ cue: 'Pollen', from: 'Pot2', pots: ['Pot1'] }), "the puff is everybody's");
const friends = seen({ ...morning, room: { asleep: [], players: [1, 2] } }, 2);
assert.equal(friends.pots[0].pot.seeded, 'pale');
assert.deepEqual(friends.summary.pollen, news);

console.log('pollen screen: all good');
