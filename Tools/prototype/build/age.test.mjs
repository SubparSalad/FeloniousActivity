// The age question (web/age.js): when it is due, what Yes and No do, and what is kept. It needs
// no game core, so it runs on the source folder too, with a stand-in for the browser's page.
//
// Usage: node age.test.mjs [web folder]

import { pathToFileURL, fileURLToPath } from 'node:url';
import { resolve } from 'node:path';
import { pretendPage } from './pretend-page.mjs';

const folder = resolve(process.argv[2] || fileURLToPath(new URL('../web', import.meta.url)));

const head = pretendPage();
// The browser's storage, so the game's own store and its "Delete everything" can be used as they are.
const kept = new Map();
const methods = {
  getItem: (key) => (kept.has(key) ? kept.get(key) : null),
  setItem: (key, value) => kept.set(key, String(value)),
  removeItem: (key) => kept.delete(key),
  key: (index) => [...kept.keys()][index],
  get length() { return kept.size; },
};
// As a browser's does, it lists what is kept as its names, and lets one be deleted like an object's.
globalThis.localStorage = new Proxy(methods, {
  ownKeys: () => [...kept.keys()],
  getOwnPropertyDescriptor: (target, key) => (kept.has(key) ? { value: kept.get(key), enumerable: true, configurable: true } : undefined),
  deleteProperty: (target, key) => { kept.delete(key); return true; },
});
const { createAge, ADULT } = await import(pathToFileURL(`${folder}/age.js`));
const { store } = await import(pathToFileURL(`${folder}/settings.js`));
const { aboutPage } = await import(pathToFileURL(`${folder}/about.js`));
const check = (true_, what) => { if (!true_) throw new Error(what); };

const ON = { ageQuestion: true };
const OFF = { ageQuestion: false };

// A card as the page would open it, on an empty device unless told otherwise.
function card({ switches = ON, on = store, fresh = true } = {}) {
  if (fresh) kept.clear();
  const calls = [];
  const age = createAge({ close: () => calls.push('close') }, { switches, store: on });
  return { age, calls };
}
const all = (age, tag) => age.el.all((n) => n.tag === tag);
const buttons = (age) => all(age, 'button');
const press = (age, words) => {
  const button = buttons(age).find((b) => b.textContent === words);
  check(button, `no button "${words}"`);
  button.listeners.click();
};
const yes = (age) => press(age, "Yes, I'm an adult");
const no = (age) => press(age, 'No');

const steps = {
  'what this page keeps names the answer, only while the question is on'() {
    const said = "That you said you're an adult";
    check(aboutPage(false, ON).includes(said), 'on, the list leaves it out');
    check(!aboutPage(false).includes(said), 'the page we build says it keeps an answer it never asks for');
  },
  'switched off, it is never due, whatever is stored'() {
    for (const value of [undefined, true, false, 'true', 1]) {
      kept.clear();
      if (value !== undefined) store.write(ADULT, value);
      check(!card({ switches: OFF, fresh: false }).age.due(), `due with ${value} stored`);
    }
    kept.clear();
    check(!createAge({}).due(), 'the game as it ships asks');
  },
  'it is a screen that covers everything and stops the game'() {
    const { age } = card();
    check(age.region === 'full' && age.pauses === true, 'not a full screen');
    check(typeof age.due === 'function' && typeof age.opened === 'function' && typeof age.update === 'function', 'a part is missing');
  },
  'a new player is asked, in the agreed words'() {
    const { age } = card();
    check(age.due(), 'not due');
    age.opened();
    check(all(age, 'h1').map((n) => n.textContent).join() === 'This game is for adults', 'the heading');
    const said = all(age, 'p').map((n) => n.textContent);
    check(said.join('|') === "It's a made-up story about growing and selling cannabis.|Are you an adult where you live?", said.join('|'));
    check(buttons(age).map((b) => b.textContent).join('|') === "Yes, I'm an adult|No", 'the buttons');
    check(age.el.className.startsWith('screen title'), age.el.className);
    age.update();
    check(buttons(age).length === 2, 'an update changed the card');
  },
  'both answers look alike'() {
    const { age } = card();
    age.opened();
    const looks = buttons(age).map((b) => b.className);
    check(looks.length === 2 && looks.every((l) => l === 'btn wide'), looks.join(' / '));
  },
  'Yes is stored, closes once and is not asked again'() {
    const { age, calls } = card();
    age.opened();
    yes(age);
    check(store.read(ADULT) === true, 'not stored as true');
    check(calls.join() === 'close', `closed ${calls.length} times`);
    check(!age.due(), 'still due');
    check(!card({ fresh: false }).age.due(), 'asked again on the next visit');
  },
  'only a real true counts as a Yes'() {
    for (const value of [false, 'true', 1, {}]) {
      kept.clear();
      store.write(ADULT, value);
      check(card({ fresh: false }).age.due(), `${JSON.stringify(value)} let somebody in`);
    }
  },
  'No stores nothing, leaves no button and says goodbye'() {
    const { age, calls } = card();
    age.opened();
    no(age);
    check(kept.size === 0, `stored ${[...kept.keys()]}`);
    check(calls.length === 0, 'the game was closed');
    check(buttons(age).length === 0, 'a button is left');
    check(all(age, 'h1').map((n) => n.textContent).join() === 'This one is for adults only', 'the heading');
    check(all(age, 'p').map((n) => n.textContent).join('|') === 'Thanks for being honest. You can close this page.', 'the text');
    check(age.due(), 'no longer due');
    check(card({ fresh: false }).age.due(), 'not asked on the next visit');
  },
  'after No, a screen reader is taken to the new heading'() {
    const { age } = card();
    age.opened();
    document.activeElement = null;
    no(age);
    const [heading] = all(age, 'h1');
    check(document.activeElement === heading, 'focus did not move');
    check(heading.attributes.tabindex === '-1', 'the heading cannot take focus');
  },
  'opening again asks again, unless No was pressed'() {
    const { age } = card();
    age.opened();
    age.opened();
    check(buttons(age).length === 2 && all(age, 'h1').length === 1, 'the question was doubled or lost');
    no(age);
    age.opened();
    check(buttons(age).length === 0, 'No was forgotten');
    const again = card().age;
    again.opened();
    check(buttons(again).length === 2, 'a new page did not ask');
  },
  '"Delete everything" makes it due again'() {
    const { age } = card();
    age.opened();
    yes(age);
    store.clear();
    check(age.due(), 'the same page does not ask again');
    check(card({ fresh: false }).age.due(), 'the next visit does not ask');
    age.opened();
    check(buttons(age).length === 2, 'no question to answer');
  },
  "the key begins with 'fa.', which is all that \"Delete everything\" removes"() {
    check(ADULT === 'fa.adult', ADULT);
  },
  'where nothing can be kept, a Yes still counts for this visit'() {
    const deaf = { read: () => null, write() {} };
    const { age, calls } = card({ on: deaf });
    check(age.due(), 'not asked');
    age.opened();
    yes(age);
    check(calls.join() === 'close' && !age.due(), 'the Yes was lost');
    check(card({ on: deaf }).age.due(), 'the next visit should ask');
  },
  'the words hold no digit'() {
    const { age } = card();
    age.opened();
    const asked = age.el.textContent;
    no(age);
    const said = `${asked} ${age.el.textContent}`;
    check(said.includes('adult') && !/\d/.test(said), said);
  },
  'its style goes in once'() {
    card();
    card();
    check(head.all((n) => n.id === 'age-css').length === 1, `${head.all((n) => n.id === 'age-css').length} style tags`);
  },
};

let failed = 0;
for (const [name, play] of Object.entries(steps)) {
  try {
    play();
    console.log(`  ✓ ${name}`);
  } catch (error) {
    failed += 1;
    console.log(`  ✗ ${name}\n      ${error.message}`);
  }
}
process.exit(failed ? 1 : 0);
