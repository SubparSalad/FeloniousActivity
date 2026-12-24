// The words on the pot ("Harvest") must never take a tap meant for something else: once the plant
// could be cut, a tap on the watering can started cutting it. This lays out the real closet with the
// real room.js, with what the plant food and the drying line add, on a pretend page at the sizes of
// three phones and all three text sizes, and looks where the words' touch area lands.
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
    const [, key, value] = /\[data-([a-z]+)="?([^"\]]+)"?\]/.exec(query);
    const find = (node) => node.children.reduce((found, c) => found ?? (c.dataset[key] === value ? c : find(c)), null);
    // The drawing's parts are written as markup, which this page doesn't read: each is made when first asked for.
    return find(this) ?? (key === 'part' ? this.appendChild(Object.assign(new Node('g'), { dataset: { part: value } })) : null);
  }
  addEventListener() {}
}
let resize = [];
globalThis.document = { head: new Node('head'), createElement: (tag) => new Node(tag), createElementNS: (space, tag) => new Node(tag), getElementById: () => null, documentElement: new Node('html') };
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

// The room's size under the strip on a 390 by 844, a 360 by 640 and a 320 by 568 screen.
const PHONES = [[390, 702], [360, 570], [320, 498]];
const TEXT = [1, 1.3, 1.6];
const pot = { planted: true, soil: true, stage: 'Flowering', harvest: 'early', size: 0.8, heightCm: 60, budFill: 0.5, soilWater: 0.5, feeding: true, capful: false };
const plants = [
  ['a plant to harvest early', {}, null],
  ['a ripe plant', { stage: 'Ripe', harvest: 'ready' }, null],
  ['a dead plant', { stage: 'Dead', harvest: 'no' }, null],
  ['soil in hand', { planted: false, soil: false, stage: 'Empty', harvest: 'no' }, 'soil'],
  ['seeds in hand', { planted: false, stage: 'Empty', harvest: 'no' }, 'seeds'],
  ['the can in hand', { harvest: 'no' }, 'can'],
];
const num = (node, key) => Number(node.getAttribute(key));
const box = (node) => [num(node, 'x'), num(node, 'y'), num(node, 'width'), num(node, 'height')];
const shared = ([x, y, w, h], [ox, oy, ow, oh]) => Math.max(0, Math.min(x + w, ox + ow) - Math.max(x, ox)) * Math.max(0, Math.min(y + h, oy + oh) - Math.max(y, oy));

const wrong = [];
let looked = 0;
for (const [width, height] of PHONES) {
  for (const text of TEXT) {
    for (const [what, more, held] of plants) {
      resize = [];
      const app = { game: {}, send: () => ({ ok: true }), toast() {}, draw() {} };
      const closet = createDrying(app.game, { screens: () => ({}), free: () => true, failed() {} })
        .closet(feed(app).scenes.closet(createCloset(app.game)));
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
      const layer = (name) => svg.children.find((c) => c.classes().includes(name)).children;
      const words = layer('words').find((w) => w.dataset.thing === 'pot' && !w.classes().includes('off'));
      assert.ok(words, `the pot has words with ${what}`);
      for (const hot of layer('hots')) {
        const id = hot.dataset.thing;
        if (id !== 'can' && id !== 'food') continue;
        looked += 1;
        const under = shared(box(words), box(hot.firstChild)) / (num(hot.firstChild, 'width') * num(hot.firstChild, 'height'));
        if (under > 0) wrong.push(`${width}x${height}, text ${text * 100}%, ${what}: the pot's words take ${Math.round(under * 100)}% of the ${id}`);
      }
    }
  }
}
assert.ok(looked >= 80, `the can and the food were looked at (${looked})`);
assert.deepEqual(wrong, [], wrong.join('\n'));
console.log(`harvest-tag: at ${PHONES.length} phone sizes and ${TEXT.length} text sizes, the pot's words stay off the can and the plant food`);
