// The visitor counter (web/count.js): six moments and nothing else, each at most once an opening.
// The robot plays real weeks on the real game core, and the counter hears them the way the page
// will tell it. What would go out is caught by a pretend fetch, so nothing leaves the computer.
//
// Usage: node count.test.mjs <built web folder>

import { join, resolve } from 'node:path';
import { pathToFileURL } from 'node:url';
import { Robot, open } from './robot.mjs';

const folder = resolve(process.argv[2] || 'Saved/Prototype/web');
const check = (true_, what) => { if (!true_) throw new Error(what); };
const same = (got, want, what) => check(JSON.stringify(got) === JSON.stringify(want), `${what}: got ${JSON.stringify(got)}, wanted ${JSON.stringify(want)}`);
const load = (file) => import(pathToFileURL(join(folder, file)).href);
const { countRow, createCounter } = await load('count.js');
const { ONLINE } = await load('online.js');

const SIX = ['opened', 'played', 'first-harvest', 'first-sale', 'day-ended', 'came-back'];
const ON = { ...ONLINE, site: 'https://game.example', counter: 'https://pretend.example/count' };
const WEEK = { style: 'Careful', seed: 3, days: 9, reopen: [], pace: 'phone' };

// A counter that keeps what it would send in a list.
function watched(options = {}) {
  const sent = [];
  const counter = createCounter({ switches: ON, send: (moment) => sent.push(moment), ...options });
  return { counter, sent };
}

// A week of the real game, telling the counter each moment as it happens. `after` are lines sent
// right after "new", as the page does for a Sandbox run or to hand over the sticker book.
async function playWeek(counter, { after = [], heard = () => {} } = {}) {
  const raw = await open(folder, 'sim.mjs');
  const view = {};
  const times = { sales: 0, harvests: 0, nights: 0 };
  const ask = (line) => {
    const answer = raw(line);
    const reply = JSON.parse(answer);
    Object.assign(view, reply.view);
    return { answer, reply };
  };
  const note = (moment) => {
    counter.note(moment, view.book);
    heard(moment);
  };
  const call = (line) => {
    const phase = view.phase;
    const { answer, reply } = ask(line);
    if (/^new /.test(line)) {
      for (const extra of after) check(ask(extra).reply.ok, `"${extra.split(' ')[0]}" was refused`);
      note('played');
    }
    if (reply.cues?.some((cue) => cue.cue === 'Cash')) { times.sales += 1; note('first-sale'); }
    if (phase === 'awake' && view.phase === 'summary') { times.nights += 1; note('day-ended'); }
    if (/^trim \d/.test(line) && reply.ok) { times.harvests += 1; note('first-harvest'); }
    return answer;
  };
  new Robot(call, WEEK).play();
  return { times, view, book: () => JSON.parse(raw('book')).book };
}

// Stands in for the browser's fetch and address bar while `run` goes.
async function pretendBrowser(origin, fetch, run) {
  const before = { fetch: globalThis.fetch, location: globalThis.location };
  const calls = [];
  globalThis.location = { origin };
  globalThis.fetch = (address, options) => {
    calls.push([String(address), options]);
    return fetch();
  };
  try {
    await run();
  } finally {
    Object.assign(globalThis, before);
  }
  return calls;
}

const steps = {
  async 'without a yes to looking at what the game keeps, only what needs no look is counted'() {
    const { counter, sent } = watched({ mayLook: () => false });
    counter.opened(5);
    await playWeek(counter);
    counter.opened(6);
    same(sent, ['opened', 'played', 'day-ended'], 'sent');
  },
  async 'About says what is counted, by whom and how to stop it, only while the counter is on'() {
    const { aboutPage } = await load('about.js');
    const page = aboutPage(false, { ...ON, contact: 'a<b@pretend.example' });
    for (const words of ['Six moments', 'GoatCounter', 'Count my visits', 'a&lt;b@pretend.example', 'href="privacy.html"']) check(page.includes(words), `About leaves out ${words}`);
    check(!/counted|GoatCounter|privacy\.html/.test(aboutPage(false)), 'the page we build talks about counting');
  },
  'a first visit, which the page knows as day 0 until a run starts, is one opening'() {
    const { counter, sent } = watched();
    counter.opened(0);
    counter.opened(1);
    same(sent, ['opened'], 'sent');
  },
  async 'its Off switch is in the settings only while the counter is on'() {
    const { ROWS } = await load('settings.js');
    same(ROWS.some((row) => row.key === 'CountVisits'), false, 'the page we build shows the Off switch');
    const [row] = countRow(ON);
    const like = ROWS.find((one) => one.key === 'Vibration'); // another plain On and Off
    same(Object.keys(row), Object.keys(like), 'the shape of its row');
    same([row.key, row.tab, row.fallback], ['CountVisits', like.tab, true], 'its row');
  },
  async 'a week of the real game counts each moment once'() {
    const { counter, sent } = watched();
    counter.opened(1);
    const { times } = await playWeek(counter);
    same(sent, ['opened', 'played', 'first-sale', 'day-ended', 'first-harvest'], 'sent');
    same(counter.noted, sent, 'noted');
    check(times.sales > 1 && times.harvests > 1 && times.nights > 1, `too quiet a week to prove anything: ${JSON.stringify(times)}`);
    console.log(`    in that week: ${times.sales} sales, ${times.harvests} harvests, ${times.nights} nights`);
  },

  async 'a player with both stickers already gets neither first counted'() {
    const first = await playWeek(watched().counter);
    const { counter, sent } = watched();
    counter.opened(2);
    const second = await playWeek(counter, { after: [`book new ${first.book()}`] });
    for (const sticker of ['FromScratch', 'OpenForBusiness']) check(second.view.book.earned.includes(sticker), `the book handed over has no ${sticker}`);
    check(second.times.sales > 0 && second.times.harvests > 0, 'nothing was sold or harvested');
    same(sent, ['opened', 'came-back', 'played', 'day-ended'], 'sent');
  },

  async 'a Sandbox run counts nothing but the opening'() {
    const { counter, sent } = watched();
    counter.opened(1);
    const { times, view } = await playWeek(counter, { after: ['sandbox'] });
    check(view.book.counts === false, 'the core did not take it for a Sandbox run');
    check(times.sales > 0 && times.harvests > 0 && times.nights > 0, 'nothing happened in it');
    same(sent, ['opened'], 'sent');
  },

  async 'Off pressed in the middle stops it at once'() {
    let on = true;
    let before;
    let later = 0;
    const { counter, sent } = watched({ allowed: () => on });
    counter.opened(1);
    await playWeek(counter, {
      heard(moment) {
        if (!on && /^first-/.test(moment)) later += 1;
        if (moment === 'day-ended' && on) { on = false; before = [...sent]; }
      },
    });
    check(before?.includes('day-ended'), 'nothing was counted before Off');
    check(later > 0, 'there was nothing left to count after Off');
    same(sent, before, 'sent after Off');
    counter.opened(5);
    same(counter.noted, before, 'noted after Off');
  },

  async 'with the switch off, all six stay empty'() {
    const all = (counter) => {
      counter.opened(2);
      for (const moment of SIX) counter.note(moment, { counts: true, earned: [] });
      return counter.noted;
    };
    same([...all(watched().counter)].sort(), [...SIX].sort(), 'the same calls with the switch on');
    const off = watched({ switches: ONLINE });
    same(all(off.counter), [], 'noted');
    await playWeek(off.counter);
    same([off.counter.noted, off.sent], [[], []], 'after a week');
    const calls = await pretendBrowser('https://game.example', async () => {}, () => same(all(createCounter()), [], 'the counter as shipped'));
    same(calls, [], 'fetched');
  },

  'coming back another day counts again, and the same day does not'() {
    const { counter, sent } = watched();
    const book = { counts: true, earned: [] };
    counter.opened(1);
    counter.note('played', book);
    counter.opened(1);
    counter.note('played', book);
    same(sent, ['opened', 'played'], 'the same day');
    counter.opened(2);
    counter.note('played', book);
    const twice = ['opened', 'played', 'opened', 'came-back', 'played'];
    same(sent, twice, 'the next day');
    counter.opened(1); // the phone's clock can be wrong
    counter.note('played', book);
    same(sent, twice, 'an earlier day');
    same(counter.noted, twice, 'noted keeps the whole list');
  },

  'no book notes nothing, and a moment it does not know throws'() {
    const { counter, sent } = watched();
    counter.note('played');
    counter.note('day-ended', undefined);
    same(sent, [], 'with no book');
    counter.note('played', { counts: true, earned: [] });
    same(sent, ['played'], 'with one');
    for (const each of [counter, watched({ switches: ONLINE }).counter]) {
      let thrown = false;
      try { each.note('first-kiss', { counts: true, earned: [] }); } catch { thrown = true; }
      check(thrown, 'an unknown moment went through');
    }
  },

  async 'what goes out is exactly GoatCounter\'s address, with nothing about the player'() {
    const calls = await pretendBrowser('https://game.example', async () => {}, () => {
      const counter = createCounter({ switches: ON });
      counter.opened(2);
      for (const moment of SIX.slice(1, -1)) counter.note(moment, { counts: true, earned: [] });
    });
    same(calls.map(([address]) => address), ['?p=%2F', '?p=came-back&e=true', '?p=played&e=true', '?p=first-harvest&e=true', '?p=first-sale&e=true', '?p=day-ended&e=true']
      .map((query) => `https://pretend.example/count${query}`), 'addresses');
    const options = { mode: 'no-cors', credentials: 'omit', referrerPolicy: 'no-referrer', cache: 'no-store', keepalive: true };
    for (const [, got] of calls) same(got, options, 'options');
  },

  async 'a copy anywhere but the game\'s own site counts nothing'() {
    const open = (switches) => () => createCounter({ switches }).opened(1);
    same((await pretendBrowser('https://game.example', async () => {}, open(ON))).length, 1, 'on the site itself');
    same((await pretendBrowser('https://game.example', async () => {}, open({ ...ON, site: 'https://Game.example:443' }))).length, 1, 'the same site written another way');
    for (const origin of ['http://localhost:8000', 'https://elsewhere.example', 'http://game.example', 'null']) {
      same(await pretendBrowser(origin, async () => {}, open(ON)), [], origin);
    }
    same(await pretendBrowser('https://game.example', async () => {}, open({ ...ON, site: '' })), [], 'no site set');
  },

  async 'no signal never reaches the player'() {
    const loose = [];
    const catchIt = (error) => loose.push(error.message);
    process.on('unhandledRejection', catchIt);
    const calls = await pretendBrowser('https://game.example', () => Promise.reject(new TypeError('no signal')), async () => {
      createCounter({ switches: ON }).opened(1);
      await new Promise((done) => setTimeout(done, 10));
    });
    process.off('unhandledRejection', catchIt);
    same(calls.length, 1, 'tries');
    same(loose, [], 'errors let loose');
  },
};

let failed = 0;
console.log('The visitor counter:');
for (const [name, step] of Object.entries(steps)) {
  try {
    await step();
    console.log(`  ✓ ${name}`);
  } catch (error) {
    console.log(`  ✗ ${name}: ${error.message}`);
    failed += 1;
  }
}
process.exit(failed ? 1 : 0);
