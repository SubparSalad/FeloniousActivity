// What answers a touch (web/motion.js and motion.css): how far a press gives way, what counts as
// news on the phone, whether the names motion.js looks for are still on the page, and how a press
// comes and goes. The last is played on a small stand-in page, with a clock that this test turns
// by hand. How it all looks takes a phone and eyes.
//
// Usage: node motion.test.mjs <built web folder>

import { deepStrictEqual } from 'node:assert';
import { readdirSync, readFileSync } from 'node:fs';
import { pathToFileURL } from 'node:url';
import { resolve } from 'node:path';
import { mock } from 'node:test';

const folder = resolve(process.argv[2] || 'Saved/Prototype/web');

// ---- The stand-in page: only what a press asks of a page

mock.timers.enable({ apis: ['setTimeout'] });
let now = 0;
Object.defineProperty(globalThis, 'performance', { value: { now: () => now } });
let frames = [];
globalThis.requestAnimationFrame = (step) => { frames.push(step); };
const frame = () => { const due = frames; frames = []; for (const step of due) step(); };
const wait = (ms) => { for (let i = 0; i < ms; i += 1) { now += 1; mock.timers.tick(1); } };

let calm = false;
let played = []; // every movement anything on the page was asked for: { node, frames }
const heard = new Map(); // what the document listens to
const listenTo = (type, hear) => heard.set(type, [...(heard.get(type) || []), hear]);
const fire = (type, target, more = {}) => { for (const hear of heard.get(type) || []) hear({ target, button: 0, pointerId: 1, ...more }); };

function el(tag, { dataset = {}, find = {}, ...more } = {}) {
  const classes = new Set();
  const node = {
    tag, dataset, parentElement: null, children: [], hidden: false, offsetWidth: 200, offsetHeight: 48, root: false, ...more,
    classList: { add: (name) => classes.add(name), remove: (...names) => names.forEach((name) => classes.delete(name)), contains: (name) => classes.has(name) },
    get isConnected() { return node.root || Boolean(node.parentElement?.isConnected); },
    appendChild(child) { child.parentElement = node; node.children.push(child); return child; },
    remove() { node.parentElement.children.splice(node.parentElement.children.indexOf(node), 1); node.parentElement = null; },
    getAttribute: (name) => more[name] ?? null,
    // closest() only has to answer the two things a press asks: what can be pressed, and which place it is in.
    closest(selector) {
      for (let one = node; one; one = one.parentElement) if (selector === '.spot' ? one.spot : one.tag === 'button' || one.dataset.thing) return one;
      return null;
    },
    querySelector: (selector) => node.querySelectorAll(selector)[0] || null,
    querySelectorAll: (selector) => find[selector] || (selector === 'button' ? node.children.filter((one) => one.tag === 'button') : []),
    animate(moved) { played.push({ node, frames: moved }); return { cancel() {} }; },
  };
  return node;
}

const app = el('main', { id: 'app', root: true });
const byId = new Map(['overlay', 'full', 'captions', 'handbar', 'toast', 'fade', 'cover'].map((id) => [id, app.appendChild(el('div', { id, hidden: true }))]));
byId.set('app', app);
globalThis.document = {
  addEventListener: listenTo,
  getElementById: (id) => byId.get(id),
  querySelector: () => null,
  querySelectorAll: () => [],
  createElement: (tag) => el(tag),
  head: { appendChild(link) { link.onload(); } }, // a stylesheet comes at once
  documentElement: { classList: { contains: (name) => name === 'calm' && calm } },
};
globalThis.window = { addEventListener: listenTo };
globalThis.MutationObserver = class { observe() {} takeRecords() {} };
globalThis.getComputedStyle = () => ({ opacity: '0', getPropertyValue: (name) => (new RegExp(`${name}:`).test(readFileSync(`${folder}/motion.css`, 'utf8')) ? '1' : '') });
globalThis.CSS = { escape: (text) => text };

const { startMotion, pressScale, phoneNews, PICTURES_OF, PRESS, LEAVE_MS } = await import(pathToFileURL(`${folder}/motion.js`));
await startMotion();

// A screen with one button on it, in the panel over the room.
function screenWith(more) {
  const screen = byId.get('overlay').appendChild(el('div'));
  return { screen, button: screen.appendChild(el('button', more)) };
}
const movement = () => played.filter((one) => one.frames.some((step) => 'scale' in step || 'translate' in step));

// ---- Reading the built files as text

const text = (name) => readFileSync(`${folder}/${name}`, 'utf8');
const code = (name) => text(name).replace(/\/\*[\s\S]*?\*\/|(?<![:'"`\\])\/\/.*$/gm, '');
const scripts = readdirSync(folder, { recursive: true }).filter((name) => /\.m?js$/.test(name));
const check = (true_, what) => { if (!true_) throw new Error(what); };

// Every class the page's other files give to something.
const classes = new Set();
for (const name of [...scripts.filter((one) => one !== 'motion.js'), 'index.html']) {
  const source = code(name);
  for (const pattern of [/\bclass(?:Name)?\s*[:=]\s*"([^"]*)"/g, /\bclass(?:Name)?\s*[:=]\s*'([^']*)'/g, /\bclass(?:Name)?\s*[:=]\s*`([^`]*)`/g, /classList\.(?:add|toggle)\(\s*'([^']*)'/g]) {
    for (const [, list] of source.matchAll(pattern)) for (const one of list.replace(/\$\{.*?\}/g, ' ').split(/\s+/)) if (one) classes.add(one);
  }
}

const tests = {
  // ---- What can be worked out without a page

  'every edge gives way by the same few pixels, and nothing shrinks under nine tenths'() {
    const moved = (long) => ((1 - pressScale(long, 40)) * long) / 2;
    for (const long of [100, 140, 200, 360, 700]) check(Math.abs(moved(long) - PRESS.givePx) < 1e-9, `a button ${long} wide: its ends move ${moved(long)} px, not ${PRESS.givePx}`);
    for (const [wide, high] of [[0, 0], [1, 1], [20, 20], [44, 44], [99, 30], [100, 100], [360, 48], [48, 360], [5000, 5000]]) {
      const scale = pressScale(wide, high);
      check(scale >= 0.9 && scale < 1, `${wide} by ${high}: scale ${scale}`);
      check(scale === pressScale(high, wide), `${wide} by ${high}: standing up it gives way differently`);
    }
    check(pressScale(30, 30) === 0.9, 'a small button stops at nine tenths');
  },

  'the phone knows its news: a page, another thread, a text, an answer, a price, a notice, nothing'() {
    const at = (more = {}) => ({ page: 'home', title: '', notice: '', bubbles: 0, open: [], price: '', ...more });
    const is = (before, after, wanted, what) => deepStrictEqual(phoneNews(at(before), at(after)), wanted, what);
    for (const [from, to, back] of [['home', 'texts', false], ['home', 'price', false], ['texts', 'thread', false], ['thread', 'texts', true], ['texts', 'home', true], ['price', 'home', true]]) {
      is({ page: from }, { page: to }, { kind: 'page', back }, `${from} to ${to}`);
    }
    const thread = (more = {}) => ({ page: 'thread', title: 'Sal', bubbles: 2, open: [true, true], ...more });
    is(thread(), thread({ title: 'Dee', bubbles: 5 }), { kind: 'page', back: false }, "another person's thread is a page, not three texts");
    is(thread(), thread({ bubbles: 4, open: [true, true, true] }), { kind: 'text', count: 2 }, 'two new texts, one with an order');
    is(thread(), thread({ open: [true, false] }), { kind: 'answered', order: 1 }, 'the second order was answered');
    is({ page: 'price', price: '$10' }, { page: 'price', price: '$11' }, { kind: 'price' }, 'a new price');
    is({ notice: 'Sal: you up?' }, { notice: 'Dee: saturday?' }, { kind: 'notice' }, 'a new notice');
    is(thread(), thread(), { kind: '' }, 'nothing changed');
  },

  // ---- What motion.js looks for is still there

  'every thing with pictures of its own is still a thing in the room, with its drawn part'() {
    const places = ['closet.js', 'table.js', 'door.js'];
    const stage = code('closetstage.js');
    for (const [id, [rendered, drawn]] of Object.entries(PICTURES_OF)) {
      const here = places.filter((name) => new RegExp(`\\bid: '${id}'`).test(code(name)));
      check(here.length > 0, `no thing called "${id}" in ${places.join(', ')}`);
      for (const part of drawn.split(' ').filter(Boolean)) {
        for (const name of here) check(code(name).includes(`data-part="${part}"`), `${name} has "${id}" but draws no data-part="${part}"`);
      }
      for (const [, name] of rendered.matchAll(/\.([\w-]+)/g)) check(new RegExp(`['"\` ]${name}['"\` ]`).test(stage), `closetstage.js makes no ".${name}" for "${id}"`);
    }
  },

  'every class and id motion.js looks for is still on the page'() {
    const motion = code('motion.js');
    for (const name of ['chip', 'word', 'hot', 'phone-page', 'bubble', 'order', 'price-big', 'notice', 'ask', 'held', 'haggle', 'fills', 'spot', 'stage', 'zone', 'phone', 'screen', 'screen-body', 'off']) {
      check(new RegExp(`\\.${name}(?![\\w-])|'${name}'`).test(motion), `motion.js no longer looks for "${name}": if that is meant, take it off this test's list`);
      check(classes.has(name), `nothing on the page has the class "${name}" any more`);
    }
    for (const id of ['overlay', 'full', 'toast', 'captions', 'handbar', 'fade', 'cover']) {
      check(motion.includes(`'${id}'`), `motion.js no longer looks for #${id}: take it off this test's list`);
      check(text('index.html').includes(`id="${id}"`), `index.html has no #${id} any more`);
    }
    // "open" is written inside the order's class, so it is looked for where it is written.
    check(/contains\('open'\)/.test(motion) && /class="order \$\{[^}]*'open'/.test(code('phone.js')), 'an order that waits for an answer is no longer marked "open"');
    check(motion.includes('.caller-neck') && code('callerstage.js').includes("'caller-neck'"), 'the people at the door have no ".caller-neck" to shake their head with');
    check(code('phone.js').includes('data-at="title"'), "the phone's title has no data-at=\"title\"");
    check(code('menus.js').includes('data-act="tab"'), 'the settings tabs have no data-act="tab"');
  },

  'panels leave in the time motion.js waits for them'() {
    const lengths = [...code('motion.css').matchAll(/\btransition:([^;}]+)/g)].map(([, value]) => value.trim()).filter((value) => value !== 'none');
    check(lengths.length > 0, 'motion.css has no transition');
    for (const value of lengths) {
      for (const [, number, unit] of value.matchAll(/([\d.]+)(ms|s)\b/g)) check(Math.round(number * (unit === 's' ? 1000 : 1)) === LEAVE_MS, `motion.css says "${value}", and LEAVE_MS is ${LEAVE_MS}`);
    }
  },

  'motion.js never sets a transform and never follows a moving finger'() {
    check(!/\btransform\b/.test(code('motion.js')), 'motion.js has "transform" in it: move with translate and scale');
    check(!/pointermove|touchmove|mousemove/.test(code('motion.js')), 'motion.js listens to a moving finger');
  },

  "motion.js is fetched at a touch, and nothing loads it before the title"() {
    check(/import\(\s*'\.\/motion\.js'\s*\)/.test(code('juice.js')), 'juice.js does not fetch motion.js with import()');
    for (const name of scripts) check(!/(?:^|[\n;])\s*(?:import|export)\s[^'";(]*?['"][./]*motion\.js['"]/.test(code(name)), `${name} imports motion.js outright`);
    check(!/motion\.(js|css)/.test(text('index.html')), 'index.html names motion.js or motion.css');
  },

  // ---- A press, played

  'a press lights the button and gives way, and even a quick tap shows for a moment'() {
    const { button } = screenWith();
    fire('pointerdown', button);
    check(button.classList.contains('pressed'), 'no "pressed" under the finger');
    check(movement().length === 1, 'it did not give way');
    fire('pointerup', button);
    frame();
    wait(PRESS.leastMs - 1);
    check(button.classList.contains('pressed'), `gone before ${PRESS.leastMs} ms`);
    wait(1);
    check(!button.classList.contains('pressed'), 'still pressed after the finger left');
  },

  'a touch that turns into a scroll lets go at once'() {
    const { button } = screenWith();
    fire('pointerdown', button);
    fire('pointercancel', button);
    check(!button.classList.contains('pressed'), 'still pressed');
  },

  'a button drawn anew under the finger comes back up in its new copy'() {
    const { screen, button } = screenWith({ dataset: { act: 'more' } });
    fire('pointerdown', button);
    fire('pointerup', button);
    button.remove();
    const copy = screen.appendChild(el('button', { dataset: { act: 'more' } }));
    frame();
    check(copy.classList.contains('pressed'), 'the new copy is not pressed');
    wait(PRESS.leastMs);
    check(!copy.classList.contains('pressed'), 'the new copy stays pressed');
    check(movement().some((one) => one.node === copy && one.frames.at(-1).scale === 1), 'the new copy does not come back up');
  },

  'a button that gives way keeps its edge under the finger'() {
    // It draws its edges in, and a finger right at one would lift beside it: the tap would be lost.
    const { button } = screenWith();
    fire('pointerdown', button);
    check(button.classList.contains('gives'), 'it shrinks without "gives", which keeps its edge where it was');
    fire('pointercancel', button);
    check(!button.classList.contains('gives'), 'the unseen edge stays after the finger left');
    check(/\.pressed\.gives[^{]*::before\s*{[^}]*inset: -\d+px/.test(text('motion.css')), 'motion.css no longer draws that edge');
  },

  'a disabled button does nothing'() {
    const { button } = screenWith({ disabled: true });
    fire('pointerdown', button);
    check(!button.classList.contains('pressed') && played.length === 0, 'it answered');
  },

  'with movement Reduced a press still lights up, and nothing moves'() {
    const picture = el('div');
    const spot = app.appendChild(el('section', { spot: true, find: { '[data-touch="pot"]': [picture] } }));
    const thing = spot.appendChild(el('g', { dataset: { thing: 'pot' } }));
    for (const reduced of [false, true]) {
      calm = reduced;
      played = [];
      const { button } = screenWith();
      const cannot = screenWith({ 'aria-disabled': 'true' }).button; // shakes its head, when things may move
      for (const node of [button, cannot, thing]) {
        fire('pointerdown', node);
        if (node !== thing) check(node.classList.contains('pressed'), 'no "pressed" under the finger');
        fire('pointerup', node);
        frame();
        wait(PRESS.leastMs);
      }
      if (reduced) check(movement().length === 0, `${movement().length} movements were played`);
      else check([button, cannot, picture].every((node) => movement().some((one) => one.node === node)), 'and with movement on they do move, or this test sees nothing');
    }
  },
};

let failed = 0;
for (const [name, play] of Object.entries(tests)) {
  calm = false;
  played = [];
  try {
    play();
    console.log(`  ✓ ${name}`);
  } catch (error) {
    failed += 1;
    console.log(`  ✗ ${name}\n      ${error.message}`);
  }
}
if (failed) {
  console.log(`FAILED: ${failed} of ${Object.keys(tests).length} tests of what answers a touch.`);
  process.exit(1);
}
console.log(`OK: ${Object.keys(tests).length} tests of what answers a touch.`);
