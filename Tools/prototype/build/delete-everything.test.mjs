// "Delete everything" (Settings, About): nothing it deletes may stay or come back. From the friends
// page it takes the solo run too, another tab starts over and doesn't write its sticker book back,
// and the visitor counter still counts the next day.
//
// Usage: node delete-everything.test.mjs <built web folder>

import { readFileSync } from 'node:fs';
import { join, resolve } from 'node:path';
import { pathToFileURL } from 'node:url';
import { runInNewContext } from 'node:vm';

const folder = resolve(process.argv[2] || 'Saved/Prototype/web');
const load = (file) => import(pathToFileURL(join(folder, file)).href);
const check = (true_, what) => { if (!true_) throw new Error(what); };
const same = (got, want, what) => check(JSON.stringify(got) === JSON.stringify(want), `${what}: got ${JSON.stringify(got)}, wanted ${JSON.stringify(want)}`);

// A browser's storage, as far as the page can tell: its methods come from a class, which the friends
// page changes, and its names can be listed and deleted like an object's.
function storageOf(kept) {
  class Storage {
    get length() { return kept.size; }
    key(index) { return [...kept.keys()][index] ?? null; }
    getItem(name) { return kept.get(String(name)) ?? null; }
    setItem(name, value) { kept.set(String(name), String(value)); }
    removeItem(name) { kept.delete(String(name)); }
  }
  const storage = new Proxy(new Storage(), {
    ownKeys: () => [...kept.keys()],
    getOwnPropertyDescriptor: (target, name) => (kept.has(name) ? { value: kept.get(name), writable: true, enumerable: true, configurable: true } : undefined),
    deleteProperty: (target, name) => { kept.delete(name); return true; },
    get: (target, name) => Reflect.get(target, name, storage),
  });
  return { Storage, storage };
}

// Turns a storage into the friends page's, with the page's own script.
function asFriendsPage(Storage, storage, search) {
  const script = readFileSync(join(folder, 'friends/start.js'), 'utf8');
  // Only its first part matters here: the rest builds the page, and waits for a fetch that never comes.
  runInNewContext(script, { window: { localStorage: storage }, Storage, location: { search }, URLSearchParams, fetch: () => new Promise(() => {}), URL });
}

const ALL_KINDS = [
  'felonious-prototype.save', 'felonious-prototype.book', 'felonious-prototype.logs', 'felonious-prototype.log.abc',
  'fa.settings', 'fa.visits', 'fa.draft.name',
  'crew/felonious-prototype.save', 'crew/felonious-prototype.book', 'crew/guest/felonious-prototype.save',
  'crew/friends.history', 'crew/friends.name', 'crew/fa.visits',
];
const NOT_OURS = ['somebody-elses', 'fable'];

async function onDevice(run) {
  const kept = new Map([...ALL_KINDS, ...NOT_OURS].map((name) => [name, '1']));
  const { Storage, storage } = storageOf(kept);
  const before = globalThis.localStorage;
  Object.defineProperty(globalThis, 'localStorage', { value: storage, configurable: true });
  try {
    await run(kept, Storage, storage);
  } finally {
    Object.defineProperty(globalThis, 'localStorage', { value: before, configurable: true });
  }
}

// A window with just what cover.js asks of one.
function pretendWindow() {
  const heard = {};
  const window = {
    reloads: 0,
    location: { reload: () => { window.reloads += 1; } },
    screen: { width: 400, height: 800 },
    matchMedia: () => ({ matches: false, addEventListener() {} }),
    addEventListener: (type, run) => { (heard[type] ??= []).push(run); },
    say: (type, event) => { for (const run of heard[type] ?? []) run(event); },
  };
  return window;
}

async function tab() {
  const window = pretendWindow();
  globalThis.window = window;
  globalThis.document = { addEventListener() {} };
  const { createCover } = await import(`${pathToFileURL(join(folder, 'cover.js')).href}?${Math.random()}`);
  const it = { window, taken: false, save: true, pressed: 0, onHere: 0 };
  let click;
  const el = { addEventListener: (type, run) => { click = run; } };
  it.cover = createCover({ el, game: {}, takenOver: () => it.taken, deleted: () => !it.save, onCover() {}, onHere: () => { it.onHere += 1; } });
  it.press = () => click({ target: { closest: () => true } });
  it.gone = (key) => window.say('storage', { key, newValue: null });
  return it;
}

const steps = {
  async 'from the game page it takes everything kept, and nothing else'() {
    const { store } = await load('settings.js');
    await onDevice((kept) => {
      store.clear();
      same([...kept.keys()], NOT_OURS, 'what is left');
    });
  },

  async 'from the friends page it takes the solo run and the settings too'() {
    const { store } = await load('settings.js');
    for (const search of ['', '?join=ABCDE']) {
      await onDevice((kept, Storage, storage) => {
        asFriendsPage(Storage, storage, search);
        store.clear();
        same([...kept.keys()], NOT_OURS, `what is left${search && ' for a guest'}`);
      });
    }
  },

  async 'only deleting everything sounds like it to another tab'() {
    const { deletedElsewhere } = await load('settings.js');
    const gone = (key) => deletedElsewhere({ key, newValue: null });
    for (const key of ['fa.settings', 'felonious-prototype.book', 'felonious-prototype.logs', 'crew/felonious-prototype.book', 'crew/guest/felonious-prototype.logs',
      'crew/friends.history', 'crew/friends.guest.history', 'crew/friends.name', null]) check(gone(key), `${key} going is missed`);
    // These go in ordinary play: a new owner of the run, an eviction, an old log, a friends save.
    for (const key of ['felonious-prototype.owner', 'felonious-prototype.save', 'felonious-prototype.log.abc', 'felonious-prototype.try',
      'crew/friends.history.saved', 'fa.visits']) check(!gone(key), `${key} going is taken for deleting`);
    check(!deletedElsewhere({ key: 'fa.settings', newValue: '{}' }), 'a changed setting is taken for deleting');
  },

  async 'a tab on the title starts over, so that it writes nothing back'() {
    const it = await tab();
    it.gone('felonious-prototype.book');
    same(it.window.reloads, 1, 'reloads');
  },

  async 'a tab with a run says it was deleted, and keeps saying it when the other tab starts a new run'() {
    const it = await tab();
    it.taken = true;
    it.save = false;
    it.gone('felonious-prototype.save');
    it.gone('felonious-prototype.book');
    same([it.cover.shown, it.window.reloads], ['deleted', 0], 'the card waits to be read');
    it.save = true; // the other tab has started a new run
    it.window.say('storage', { key: 'felonious-prototype.save', newValue: 'x' });
    same(it.cover.shown, 'deleted', 'no "Play here instead", which would carry the old book on');
    it.press();
    same([it.window.reloads, it.onHere], [1, 0], 'reloads, and not the old way on');
  },

  async 'a tab whose run another tab took still plays on as before'() {
    const it = await tab();
    it.taken = true;
    it.window.say('storage', { key: 'felonious-prototype.owner', newValue: 'x' });
    same(it.cover.shown, 'elsewhere', 'the card');
    it.press();
    same([it.window.reloads, it.onHere], [0, 1], 'no reload');
  },

  async 'a friends window that deleted is out of the room: it is not made host, and writes nothing'() {
    const { createMember } = await load('friends/member.js');
    const asked = [];
    const note = (what) => () => { asked.push(what); };
    const real = {
      view: () => ({ phase: 'awake' }), forget: note('forget'), hasSave: () => true, rules: { tuning: {} },
      follow: { record: note('record'), takeOver: note('takeOver'), keepSave: note('keepSave'), line: () => ({ cues: [] }), savedText: () => '' },
    };
    const written = [];
    const keep = { read: () => null, write: () => written.push('copy'), erase: note('erase'), saved: () => null, save: () => written.push('save') };
    const member = createMember(real, () => null, { keep, clock: { now: () => 0, every() {} } });
    member.connect({ send() {} });
    member.core.forget();
    member.onMessage({ t: 'welcome', seat: 2, host: 2, term: 1 }); // the room names this window
    member.beat();
    member.keep();
    same([asked, written, member.hosting()], [['erase', 'forget'], [], false], 'what it did after deleting');
  },

  async 'the visitor counter counts the next day, on a page left open'() {
    const { createCounter } = await load('count.js');
    const { ONLINE } = await load('online.js');
    let time = new Date(2026, 11, 24, 12).getTime();
    const sent = [];
    const counter = createCounter({ switches: { ...ONLINE, site: 'https://game.example', counter: 'https://pretend.example/count' }, send: (moment) => sent.push(moment), clock: () => time });
    counter.opened(1);
    counter.forget();
    counter.opened(1); // the title, after deleting
    same(sent, ['opened'], 'the same day is not counted twice');
    time += 86400000;
    counter.opened(1); // a run starts: the device says this is the first day again
    same(sent, ['opened', 'opened'], 'the next day');
    counter.opened(1);
    same(sent, ['opened', 'opened'], 'and only once');
  },
};

let failed = 0;
for (const [name, step] of Object.entries(steps)) {
  try {
    await step();
    console.log(`  ✓ ${name}`);
  } catch (error) {
    failed += 1;
    console.log(`  ✗ ${name}\n      ${error.message}`);
  }
}
process.exit(failed ? 1 : 0);
