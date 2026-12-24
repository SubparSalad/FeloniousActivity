// The file that puts the age question, the counter and the ad spot into the game
// (web/parts/website.js): the question comes first, nothing is counted before a Yes, each
// moment reaches the counter from the game's own hooks, and switched off none of it happens.
//
// Usage: node website.test.mjs <built web folder>

import { pathToFileURL } from 'node:url';
import { join, resolve } from 'node:path';
import { pretendPage } from './pretend-page.mjs';

const folder = resolve(process.argv[2] || '.');
pretendPage();
const load = (name) => import(pathToFileURL(join(folder, name)).href);
const { default: website } = await load('parts/website.js');
const { createParts } = await load('registry.js');

const check = (true_, what) => { if (!true_) throw new Error(what); };
const same = (a, b, what) => check(JSON.stringify(a) === JSON.stringify(b), `${what}: ${JSON.stringify(a)} is not ${JSON.stringify(b)}`);

const ON = { site: 'https://pretend.example', counter: 'https://pretend.example/count', adSpot: 'ours', pcGame: 'https://pretend.example/pc', ageQuestion: true };
const OFF = { site: '', counter: '', adSpot: 'off', pcGame: '', ageQuestion: false };
const NOTHING_KEPT = { read: () => undefined, write() {} };

// The page as far as the part can see it.
function page(switches, storage) {
  const kept = {};
  const store = storage || { read: (key) => kept[key], write: (key, value) => { kept[key] = value; } };
  const sent = [];
  let allow = true;
  const did = [];
  const app = {
    game: { close() { did.push('close'); }, wake() { did.push('wake'); } },
    store,
    settings: { mayCount: () => allow },
    view: { phase: 'awake', book: { counts: true, earned: [] } },
  };
  const made = website(app, { switches, send: (moment) => sent.push(moment) });
  const parts = createParts([() => made], app);
  const screens = parts.claimed('screens');
  const yes = () => {
    screens.age.opened();
    screens.age.el.all((node) => node.tag === 'button')[0].listeners.click();
  };
  return { app, parts, screens, sent, yes, did, stop: () => { allow = false; } };
}

// A first day, the way main.js tells it.
function firstDay({ app, parts }) {
  parts.tell('opened', 'title');
  parts.tell('welcomed', 1);
  parts.tell('harvested', true);
  parts.cue({ cue: 'Cash' });
  parts.tell('view', app.view, { ...app.view, phase: 'summary' });
}

const steps = {
  'switched off, nothing is asked, counted or shown'() {
    const it = page(OFF);
    same(it.parts.ask('front'), null, 'before the title');
    firstDay(it);
    same(it.sent, [], 'sent');
    same(it.parts.ask('beforeWake', { phase: 'summary', summary: { day: 2 } }), null, 'before the morning');
  },
  'the question comes first, and nothing is counted until it gets a Yes'() {
    const it = page(ON);
    same(it.parts.ask('front'), 'age', 'before the title');
    firstDay(it);
    same(it.sent, [], 'sent before a Yes');
    it.yes();
    same(it.parts.ask('front'), null, 'after a Yes');
    firstDay(it);
    same(it.sent, ['opened', 'played', 'first-harvest', 'first-sale', 'day-ended'], 'sent after a Yes');
  },
  'the Off switch stops it at once'() {
    const it = page(ON);
    it.yes();
    it.stop();
    firstDay(it);
    same(it.sent, [], 'sent');
  },
  'a night that was not the end of a day is not counted as one'() {
    const it = page(ON);
    it.yes();
    it.parts.tell('view', { phase: 'title' }, { phase: 'summary', book: it.app.view.book });
    same(it.sent, [], 'sent');
    it.parts.tell('view', it.app.view, { phase: 'evicted', book: it.app.view.book });
    same(it.sent, ['day-ended'], 'sent');
  },
  'the ad waits before the second morning, and comes down when the morning is there'() {
    const it = page(ON);
    same(it.parts.ask('beforeWake', { phase: 'summary', summary: { day: 1 } }), null, 'day 1');
    same(it.parts.ask('beforeWake', { phase: 'summary', summary: { day: 2 } }), 'adspot', 'day 2');
    check(it.screens.adspot.passing && it.screens.adspot.endsDay, 'it has to come down by itself, and count like the end of the day');
  },
  'after "Delete everything" the question is asked again, also where nothing can be stored'() {
    const it = page(ON, NOTHING_KEPT);
    it.yes();
    same(it.parts.ask('front'), null, 'after a Yes');
    it.parts.tell('forgotten');
    same(it.parts.ask('front'), 'age', 'after deleting');
  },
  'after "Delete everything" the next day is a day again, and today is not counted twice'() {
    const it = page(ON);
    it.yes();
    it.parts.tell('welcomed', 5);
    it.parts.tell('forgotten');
    it.sent.length = 0;
    it.parts.tell('welcomed', 1);
    same(it.sent, [], 'the same day');
    it.parts.tell('welcomed', 2);
    same(it.sent, ['opened', 'came-back', 'played'], 'the next day');
  },
  "Close never asks for the ad again, and takes it down when the day ended some other way"() {
    const it = page(ON);
    const ad = it.screens.adspot;
    const press = () => { it.did.length = 0; ad.el.all((node) => node.tag === 'button')[0].listeners.click(); return it.did; };
    ad.opened({ view: { phase: 'summary', summary: { day: 2 } } });
    same(press(), ['wake'], 'the usual way');
    ad.update({ view: { phase: 'summary', summary: { day: 3 } } });
    same(it.parts.ask('beforeWake', { phase: 'summary', summary: { day: 3 } }), null, 'a later day under the same ad');
    ad.update({ view: { phase: 'evicted' } });
    same(press(), ['close'], 'evicted under the ad');
  },
};

let failed = 0;
for (const [name, step] of Object.entries(steps)) {
  try {
    step();
    console.log(`  ✓ ${name}`);
  } catch (error) {
    failed += 1;
    console.log(`  ✗ ${name}\n      ${error.message}`);
  }
}
process.exit(failed ? 1 : 0);
