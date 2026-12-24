// The Back button closes what is open in the game and only then leaves the page (web/parts/back.js).
//
// The browser is played by hand here: its history, its popstate, and screens with the buttons
// the real ones have.
//
// Usage: node back.test.mjs [web folder]

import { strict as assert } from 'node:assert';
import { resolve } from 'node:path';
import { pathToFileURL } from 'node:url';

const folder = resolve(process.argv[2] || 'Tools/prototype/web');
const { default: back, SPARES } = await import(pathToFileURL(`${folder}/parts/back.js`));

// Entry 0 is whatever was there before the game, entry 1 the game's own page.
function browser() {
  const listeners = {};
  const entries = [null, null];
  const nodes = { cover: { hidden: true }, fade: { classList: { contains: () => false } } };
  let at = 1;
  const waiting = [];
  const emit = (type, event) => (listeners[type] || []).forEach((run) => run(event));
  const move = (by) => waiting.push(() => {
    if (at + by < 0 || at + by >= entries.length || at === 0) return; // nowhere to go, or gone
    at += by;
    if (at > 0) emit('popstate', { state: entries[at] });
  });
  const win = {
    history: {
      get state() { return entries[at]; },
      pushState(state) { entries.splice(at + 1, Infinity, state); at += 1; },
      go: move,
      back: () => move(-1),
    },
    document: { getElementById: (id) => nodes[id] },
    addEventListener(type, run) { (listeners[type] ||= []).push(run); },
  };
  const settle = () => { while (waiting.length) waiting.shift()(); };
  return {
    win,
    nodes,
    touch: () => emit('click', { isTrusted: true }),
    key: (key) => emit('keydown', { isTrusted: true, key }),
    press: () => emit('click', { isTrusted: false }),
    back() { move(-1); settle(); },
    forward() { move(1); settle(); },
    get left() { return at === 0; },
    get at() { return at; },
  };
}

// A screen with some buttons: { '[data-act="back"]': () => ..., hidden: true }.
function screen(buttons = {}, traits = {}) {
  const made = Object.entries(buttons).map(([selector, run]) => ({
    selector, disabled: false, hidden: false, click: run, getClientRects() { return this.hidden ? [] : [1]; },
  }));
  return { ...traits, buttons: made, el: { querySelectorAll: (selector) => made.filter((button) => button.selector === selector) } };
}

function game({ phase = 'awake' } = {}) {
  const page = browser();
  const did = [];
  const app = { view: { phase }, core: { takenOver: false }, open: '', screens: {} };
  app.game = {
    open(name) { did.push(`open ${name}`); app.open = name; },
    back() { did.push('back'); app.open = ''; },
    close() { did.push('close'); app.open = ''; },
  };
  back(app, { win: page.win });
  return { page, app, did, show(name, made) { app.screens[name] = made; app.open = name; } };
}

const tests = {
  'in the room, Back pauses, and Back on the pause card carries on'() {
    const { page, app, did, show } = game();
    app.screens.pause = screen({}, { escapes: true });
    page.touch();
    page.back();
    assert.deepEqual(did, ['open pause']);
    page.back();
    assert.deepEqual(did, ['open pause', 'back']);
    assert.equal(page.left, false);
  },

  'a screen is left by its own button, a page at a time, then put down'() {
    const { page, app, did, show } = game();
    const phone = screen({ '[data-act="back"]': () => { did.push('page back'); phone.buttons[0].hidden = true; page.press(); } }, { region: 'room' });
    show('phone', phone);
    page.touch();
    page.back();
    page.back();
    assert.deepEqual(did, ['page back', 'close']);
    assert.equal(app.open, '');
    assert.equal(page.left, false);
  },

  'the careful way out comes first'() {
    const { page, did, show } = game();
    show('males', screen({ '[data-act="stop"]': () => did.push('stop'), '[data-act="back"]': () => did.push('the plant') }));
    page.touch();
    page.back();
    assert.deepEqual(did, ['the plant']);
  },

  'a card that waits for an answer stays, and its buttons are left alone'() {
    for (const name of ['naming', 'summary', 'morning', 'eviction']) {
      const { page, app, did, show } = game({ phase: name === 'eviction' ? 'evicted' : 'summary' });
      show(name, screen({ '[data-act="done"]': () => did.push('answered') }, { region: 'full' }));
      page.touch();
      page.back();
      assert.deepEqual([did, app.open, page.left], [[], name, false], name);
    }
  },

  'Back on the title leaves, in one press'() {
    const { page, show } = game({ phase: 'title' });
    show('title', screen());
    page.touch();
    page.back();
    assert.equal(page.left, true);
  },

  'a screen opened from the title closes first'() {
    const { page, did, show } = game({ phase: 'title' });
    show('book', screen({}, { escapes: true }));
    page.touch();
    page.back();
    assert.deepEqual([did, page.left], [['back'], false]);
  },

  'Back with no touch since the last one still has a spare, and they do run out'() {
    const { page, app, did, show } = game();
    app.screens.pause = screen({}, { escapes: true });
    page.touch();
    for (let i = 0; i < SPARES; i += 1) page.back();
    assert.equal(did.length, SPARES);
    assert.equal(page.left, false);
    page.back(); // somebody pressing Back over and over wants out
    assert.equal(page.left, true);
  },

  'a touch fills the spares again, and only up to the number'() {
    const { page } = game();
    page.touch();
    page.touch();
    assert.equal(page.at, 1 + SPARES);
    page.back();
    page.touch();
    assert.equal(page.at, 1 + SPARES);
  },

  'the game pressing its own button lays no spares'() {
    const { page } = game();
    page.press();
    assert.equal(page.at, 1);
  },

  'a phone turned sideways stays in the game'() {
    const { page, did } = game();
    page.nodes.cover.hidden = false; // the card asking for it to be turned upright
    page.touch();
    page.back();
    assert.deepEqual([did, page.left], [[], false]);
  },

  'a key on its own lays no spares, since Chrome would skip them'() {
    const { page } = game();
    page.key('Escape');
    page.key('Alt');
    assert.equal(page.at, 1);
  },

  'going Forward does nothing'() {
    const { page, app, did } = game();
    app.screens.pause = screen({}, { escapes: true });
    page.touch();
    page.back();
    page.forward();
    assert.deepEqual(did, ['open pause']);
  },

  'during the fade to night Back does nothing, and a tab that lost the run lets it leave'() {
    const night = game();
    night.page.nodes.fade.classList.contains = () => true;
    night.page.touch();
    night.page.back();
    assert.deepEqual([night.did, night.page.left], [[], false]);
    const lost = game();
    lost.page.nodes.cover.hidden = false;
    lost.app.core.takenOver = true;
    lost.page.touch();
    lost.page.back();
    assert.deepEqual([lost.did, lost.page.left], [[], true]);
  },

  'where there is no window, the part does nothing'() {
    assert.deepEqual(back({}, { win: undefined }), {});
  },
};

let failed = 0;
for (const [name, test] of Object.entries(tests)) {
  try {
    test();
    console.log(`  ok   ${name}`);
  } catch (error) {
    failed += 1;
    console.log(`  FAIL ${name}: ${error.message}`);
  }
}
if (failed) process.exit(1);
