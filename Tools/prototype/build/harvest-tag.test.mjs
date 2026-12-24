// The words on the pot ("Harvest") must never take a tap meant for something else: once the plant
// could be cut, a tap on the watering can started cutting it. This lays out the real closet with the
// real room.js, with what the plant food and the drying line add, on a pretend page at the sizes of
// three phones (and shorter, as with the bar for what you hold) and all three text sizes, and asks
// what a finger would get at points all over the can and the plant food.
//
// Usage: node harvest-tag.test.mjs [web folder]

import assert from 'node:assert/strict';
import { resolve } from 'node:path';
import { pathToFileURL } from 'node:url';

const folder = resolve(process.argv[2] || 'Tools/prototype/web');
const web = (name) => import(pathToFileURL(`${folder}/${name}`));

// Just enough of a page for room.js to lay a place out: a tree with attributes and classes.
class Node {
  constructor(tag) {
    Object.assign(this, { tag, children: [], attributes: {}, parent: null, dataset: {}, style: { setProperty() {} }, hidden: false });
    this.classList = { add: (c) => this.flip(c, true), remove: (c) => this.flip(c, false), toggle: (c, on) => this.flip(c, on), contains: (c) => this.classes().includes(c) };
  }
  classes() { return (this.attributes.class || '').split(' ').filter(Boolean); }
  flip(c, on) { const rest = this.classes().filter((x) => x !== c); this.attributes.class = (on ?? rest.length === this.classes().length ? [...rest, c] : rest).join(' '); }
  set className(value) { this.attributes.class = value; }
  setAttribute(key, value) { this.attributes[key] = String(value); if (key.startsWith('data-')) this.dataset[key.slice(5)] = String(value); }
  getAttribute(key) { return this.attributes[key] ?? null; }
  removeAttribute(key) { delete this.attributes[key]; }
  appendChild(node) { node.remove(); node.parent = this; this.children.push(node); return node; }
  insertBefore(node, before) { node.remove(); node.parent = this; const at = before ? this.children.indexOf(before) : -1; this.children.splice(at < 0 ? this.children.length : at, 0, node); return node; }
  remove() { if (this.parent) this.parent.children.splice(this.parent.children.indexOf(this), 1); this.parent = null; }
  cloneNode() { const copy = new Node(this.tag); Object.assign(copy.attributes, this.attributes); return copy; }
  get firstChild() { return this.children[0] ?? null; }
  set innerHTML(html) { this.children = []; }
  set textContent(text) { this.text = text; }
  querySelector(query) {
    const [, key, value] = /\[data-([a-z]+)="?([^"\]]+)"?\]/.exec(query) ?? [];
    if (!key) return null;
    const find = (node) => node.children.reduce((found, c) => found ?? (c.dataset[key] === value ? c : find(c)), null);
    // The drawing's parts are written as markup, which this page doesn't read: each is made when first asked for.
    return find(this) ?? (key === 'part' ? this.appendChild(Object.assign(new Node('g'), { dataset: { part: value } })) : null);
  }
  addEventListener() {}
}
let resize = [];
globalThis.document = { head: Object.assign(new Node('head'), { append() {} }), createElement: (tag) => new Node(tag), createElementNS: (space, tag) => new Node(tag), getElementById: () => null, documentElement: new Node('html') };
globalThis.window = { ResizeObserver: true, addEventListener() {} };
globalThis.ResizeObserver = class { constructor(run) { resize.push(run); } observe() {} };
globalThis.getComputedStyle = () => ({ getPropertyValue: () => '1' });
globalThis.CSS = { escape: (s) => s };
globalThis.addEventListener = () => {};
globalThis.removeEventListener = () => {};

const { createRoom } = await web('room.js');
const { createCloset } = await web('closet.js');
const { default: feed } = await web('parts/feed.js');
const { createDrying } = await web('drying.js');
const { default: potlift } = await web('parts/potlift.js');
const { default: planttag } = await web('parts/planttag.js');

// The room's size under the strip on a 390 by 844, a 360 by 640 and a 320 by 568 screen, then what is
// left of it with the bar for what you hold under it.
const ROOMS = [[390, 702], [360, 570], [320, 498], [360, 430], [320, 360], [320, 314]];
const TEXT = [1, 1.3, 1.6];
const pot = { planted: true, soil: true, stage: 'Flowering', harvest: 'early', size: 0.8, heightCm: 60, budFill: 0.5, soilWater: 0.5, feeding: true, capful: false };
const plants = [
  ['a plant to harvest early', {}, null],
  ['a ripe plant', { stage: 'Ripe', harvest: 'ready' }, null],
  ['a dead plant', { stage: 'Dead', harvest: 'no' }, null],
  ['soil in hand', { planted: false, soil: false, stage: 'Empty', harvest: 'no' }, 'soil'],
  ['seeds in hand', { planted: false, stage: 'Empty', harvest: 'no' }, 'seeds'],
  ['the can in hand', { harvest: 'no' }, 'can'],
  ['plant food in hand', {}, 'food'],
  ['the stash jar in hand', {}, 'stash'],
];
const num = (node, key) => Number(node.getAttribute(key));
const box = (node) => [num(node, 'x'), num(node, 'y'), num(node, 'width'), num(node, 'height')];
const inside = (x, y, [bx, by, w, h]) => x > bx && x < bx + w && y > by && y < by + h;
// What a finger gets: in a drawing, whatever was drawn last lies on top.
function touched(svg, x, y) {
  let got = null;
  for (const layer of svg.children) {
    if (layer.classes().includes('hots')) for (const hot of layer.children) { if (inside(x, y, box(hot.firstChild))) got = hot.dataset.thing; }
    if (layer.classes().includes('words')) for (const area of layer.children) { if (!area.classes().includes('off') && inside(x, y, box(area))) got = area.dataset.thing; }
  }
  return got;
}

const wrong = [];
let looked = 0;
for (const [width, height] of ROOMS) {
  for (const text of TEXT) {
    for (const [what, more, held] of plants) {
      resize = [];
      const app = { game: {}, send: () => ({ ok: true }), toast() {}, draw() {} };
      // The closet with what adds things on or near its floor, as the page puts it together.
      const closet = [planttag, potlift].reduce((scene, part) => part(app).scenes.closet(scene),
        createDrying(app.game, { screens: () => ({}), free: () => true, failed() {} })
          .closet(feed(app).scenes.closet(createCloset(app.game))));
      const host = new Node('div');
      Object.assign(host, { clientWidth: width, clientHeight: height, scrollLeft: 0, scrollTo() {}, parentElement: Object.assign(new Node('div'), { clientHeight: height }) });
      const settings = { textScale: () => text, showsHint: () => true, hintMode: () => 'All', holdMode: () => 'Hold', countUse() {} };
      const room = createRoom({ host, strip: new Node('nav'), scenes: [closet], settings });
      room.update({
        view: { closet: { opened: true }, clock: { minute: 480, hour: 8 }, drying: {}, lamp: { on: true, heightCm: 80, gapCm: 40 }, pot: { ...pot, ...more }, seeds: 1, trays: [{ where: 'closet', grams: 3 }], can: { soil: '', seed: '', pour: '', cut: '', clear: '' } },
        page: { held, canAt: 'closet' },
        rules: { lamp: { bestGapCm: 40, burnGapCm: 25 }, tuning: {} },
      });
      resize[0](); // the screen's size is known: draw again at its scale

      const svg = host.children[0].children.find((c) => c.tag === 'svg');
      const layers = (name) => svg.children.filter((c) => c.classes().includes(name)).flatMap((c) => c.children);
      assert.ok(layers('words').some((w) => w.dataset.thing === 'pot' && !w.classes().includes('off')), `the pot has words with ${what}`);
      for (const hot of layers('hots')) {
        const id = hot.dataset.thing;
        if (id !== 'can' && id !== 'food') continue;
        looked += 1;
        const [x, y, w, h] = box(hot.firstChild);
        let taken = 0;
        for (let i = 0; i < 100; i += 1) taken += touched(svg, x + ((i % 10) + 0.5) * (w / 10), y + (Math.floor(i / 10) + 0.5) * (h / 10)) === 'pot' ? 1 : 0;
        if (taken) wrong.push(`${width}x${height}, text ${text * 100}%, ${what}: a tap on ${taken}% of the ${id} goes to the pot`);
      }
    }
  }
}
assert.ok(looked >= 200, `the can and the food were looked at (${looked})`);
assert.deepEqual(wrong, [], wrong.join('\n'));
console.log(`harvest-tag: in ${ROOMS.length} sizes of room and ${TEXT.length} text sizes, a tap on the can or the plant food never goes to the pot`);
