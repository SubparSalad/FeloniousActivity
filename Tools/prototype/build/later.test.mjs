// The page's screens that no title needs (web/later.js): fetched at the first touch, and a tap
// that comes sooner, or a fetch that fails, loses nothing. No browser needed.
//
// Usage: node later.test.mjs <built web folder>

import { strictEqual as same, deepStrictEqual as alike } from 'node:assert/strict';
import { resolve } from 'node:path';
import { pathToFileURL } from 'node:url';

const folder = resolve(process.argv[2] || 'Saved/Prototype/web');

// Just enough of a page for the card that stands in until a screen arrives.
function node() {
  const parts = new Map();
  return {
    hidden: false, textContent: '', listeners: {}, replacedBy: null,
    querySelector(what) { if (!parts.has(what)) parts.set(what, node()); return parts.get(what); },
    addEventListener(type, run) { this.listeners[type] = run; },
    contains: () => false,
    replaceWith(other) { this.replacedBy = other; },
    click() { this.listeners.click(); },
  };
}
const touches = {};
globalThis.document = { createElement: node, activeElement: null };
globalThis.addEventListener = (type, run) => { touches[type] = run; };
globalThis.removeEventListener = (type) => { delete touches[type]; };

const { laterScreen } = await import(pathToFileURL(`${folder}/later.js`));
const settled = () => new Promise((done) => setTimeout(done, 0));

let back = 0;
const app = { game: { back: () => { back += 1; } }, draw() {} };
// A screen whose file arrives, or doesn't, when the test says.
function slow() {
  const made = [];
  let tries = 0;
  let answer = null;
  const screen = laterScreen(app, () => new Promise((done, fail) => { tries += 1; answer = { done, fail }; }),
    () => ({ el: node(), opened: (ui) => made.push(['opened', ui]), update: (ui) => made.push(['update', ui]), toPrice: () => made.push(['toPrice']) }),
    { region: 'room' }, ['toPrice']);
  return { screen, made, tries: () => tries, arrive: async () => { answer.done({}); await settled(); }, fail: async () => { answer.fail(new Error('no connection')); await settled(); } };
}

const tests = {
  async 'nothing is fetched until the first touch, and then everything is'() {
    const one = slow();
    const two = slow();
    same(one.tries() + two.tries(), 0, 'fetched before a touch');
    touches.pointerdown();
    same(one.tries(), 1);
    same(two.tries(), 1);
    alike(Object.keys(touches), [], 'it still listens for touches');
    await one.arrive();
    const { el } = one.screen;
    one.screen.opened('now');
    same(one.screen.el, el);
    alike(one.made, [['opened', 'now']], 'a screen that had arrived opens at once');
  },

  async 'a screen opened before it arrives fills in, with what was asked of it'() {
    const it = slow();
    it.screen.toPrice();
    const card = it.screen.el;
    it.screen.opened('first');
    it.screen.update('newest');
    alike(it.made, []);
    await it.arrive();
    same(card.replacedBy, it.screen.el, 'the card stayed up');
    alike(it.made, [['toPrice'], ['opened', 'newest']]);
  },

  async 'a fetch that fails leaves a way back and another try'() {
    const it = slow();
    const card = it.screen.el;
    it.screen.opened('first');
    await it.fail();
    same(card.querySelector('[data-again]').hidden, false, 'no way to try again');
    card.querySelector('[data-back]').click();
    same(back, 1);
    card.querySelector('[data-again]').click();
    same(it.tries(), 2);
    same(card.querySelector('[data-again]').hidden, true);
    await it.arrive();
    same(card.replacedBy, it.screen.el);
  },

  async 'the keyboard lands on the highlighted button, not on the first'() {
    let pressed = '';
    const button = (name, primary = false) => ({ classList: { contains: () => primary }, closest: () => null, focus: () => { pressed = name; } });
    const el = { ...node(), querySelectorAll: () => [button('put everything back'), button('done', true)] };
    let done = null;
    const screen = laterScreen(app, () => new Promise((resolve) => { done = resolve; }), () => ({ el, opened: () => {} }), { region: 'full' }, []);
    const card = screen.el;
    card.contains = () => true;
    screen.opened('now');
    done({});
    await settled();
    same(pressed, 'done');
  },

  async 'a screen left before it arrives is not opened behind your back'() {
    const it = slow();
    const card = it.screen.el;
    it.screen.opened('first');
    it.screen.closed();
    await it.arrive();
    same(card.replacedBy, null);
    alike(it.made, []);
  },
};

let failed = 0;
for (const [name, run] of Object.entries(tests)) {
  try {
    await run();
    console.log(`  ✓ ${name}`);
  } catch (error) {
    failed += 1;
    console.log(`  ✗ ${name}\n      ${error.message}`);
  }
}
if (failed) process.exitCode = 1;
