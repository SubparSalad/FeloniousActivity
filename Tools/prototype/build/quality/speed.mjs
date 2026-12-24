// Quality lines about speed and loading: L1 to L4, L6 to L8, T2 and T4 of docs/browser/mobile-quality.md.
// L1 to L3 are what ../budget.mjs prints. The rest is timed on the pretend phone, its processor slowed.
// A time is the middle of three tries, so one hiccup of a busy computer decides nothing.

import { execFile } from 'node:child_process';
import { join } from 'node:path';
import { readPicture, SLOW } from './phone.mjs';
import { goTo, newRun, playUntil, neverPay } from './stages.mjs';

export const alone = true; // other work on the computer would spoil every time taken here

const FRAME_MS = 34, HOLD_MS = 50;      // L4 and T4: the slowest frame, and the longest the page may be held
const SHOW_MS = 100, HALF_MS = 50;      // L6 and T2: a press shows within this; half of them within HALF_MS
const SHARE = 0.95;                     // "95 of 100". L6 gives no share: this is the old audit's
const GIVE_UP_MS = 3000;                // a press that shows nothing by now counts as this slow
const ROUNDS = 40, GROWTH = 0.15;       // L7: the last ten rounds against the second ten
const BUSY = 0.10, REST_MS = 1500;      // L8: the share of the time, and how long each look lasts

const kept = new WeakMap();             // what has been measured already, for each lab
function once(lab, key, make) {
  if (!kept.has(lab)) kept.set(lab, new Map());
  const map = kept.get(lab);
  if (!map.has(key)) map.set(key, make());
  return map.get(key);
}
const mid = (list) => [...list].sort((a, b) => a - b)[Math.floor(list.length / 2)];
// One cell of a table: no bar, no new line, and short.
const said = (words) => { const text = words.replace(/[\s|]+/g, ' ').trim(); return text.length <= 260 ? text : `${text.slice(0, 257)}...`; };
const some = (list, n = 3) => list.slice(0, n).join(', ') + (list.length > n ? ` and ${list.length - n} more` : '');

// ---- L1 to L3: what budget.mjs prints. Its limits are its own: they aren't repeated here.

const budget = ({ lab, folder, repo }) => once(lab, 'budget', () => new Promise((done) => {
  execFile(process.execPath, [join(repo, 'Tools/prototype/build/budget.mjs'), folder], { timeout: 240000 }, (error, out) => {
    const lines = String(out).split('\n');
    // The line that starts so: { verdict: 'OK' | 'OVER' | 'FAIL', got, limit }, or null.
    const find = (start) => {
      const found = lines.map((line) => line.match(/^(OK|OVER|FAIL)\s+(.*)$/)).find((m) => m && m[2].startsWith(start));
      if (!found) return null;
      const [, got = '', limit = ''] = found[2].match(/: ([\d.]+ \w+)\. The budget is ([\d.]+ \w+)/) ?? [];
      return { verdict: found[1], text: found[2], got, limit };
    };
    done({ find, timed: !/TIME NOT CHECKED|not measured/.test(out), failed: !lines.some((l) => /^(OK|OVER|FAIL) /.test(l)) && String(error) });
  });
}));
const noBudget = (b) => ({ pass: null, said: said(`Not measured: the budget check printed no such line. ${b.failed || ''}`) });

async function L1(ctx) {
  const b = await budget(ctx);
  const line = b.find('Files before the title screen'), elsewhere = b.find('The page also gets files from somewhere else');
  if (!line) return noBudget(b);
  if (line.verdict !== 'OK' || elsewhere) return { pass: false, said: said(`${line.got} before the title, budget ${line.limit}.${elsewhere ? ' It also fetches from another site, which is not counted.' : ''}`) };
  if (line.text.includes('only a guess')) return { pass: null, said: said(`About ${line.got} before the title, budget ${line.limit}, but only guessed from index.html: no browser ran.`) };
  return { pass: true, said: said(`${line.got} zipped before the title, budget ${line.limit}.`) };
}

async function L2(ctx) {
  const b = await budget(ctx);
  const line = b.find('Time to the title screen');
  if (!line) return noBudget(b);
  if (!line.got) return { pass: null, said: 'Not measured: the budget check could not time the title screen.' };
  return { pass: line.verdict === 'OK', said: said(`${line.got} to the title on a slow phone and connection, budget ${line.limit}.`) };
}

async function L3(ctx) {
  const b = await budget(ctx);
  const before = b.find('Files before the title screen'), early = b.find('Asked for before the title screen');
  if (!before) return noBudget(b);
  if (early) return { pass: false, said: said(`Asked for before the title, and has to wait for the first touch: ${early.text.split(': ').pop()}.`) };
  if (!b.timed || before.text.includes('only a guess')) return { pass: null, said: 'Not measured: no browser opened the page to see what it asks for.' };
  return { pass: true, said: 'Music, the close-up drawings and the rendered places all wait for the first touch.' };
}

// ---- The phone: saves to start from, and what the page notes down while we touch it

// In the page: __watch() times every frame until __done(), and marks the start in Chrome's trace. The
// times the page's code stood waiting for the graphics to finish a drawing are noted on the way.
// __arm() times the next press: __shown from the finger to the first picture in which `shown` is true, and
// __lit from the finger coming down to the first picture in which the pressed thing looks different at all.
const NOTES = `(() => {
  const waits = [];
  const noted = (on, name, counts = () => true) => {
    const real = on?.[name];
    if (real) on[name] = function (...a) {
      const from = performance.now();
      try { return real.apply(this, a); } finally { if (counts(a)) waits.push([from, performance.now() - from]); }
    };
  };
  noted(window.WebGLRenderingContext?.prototype, 'readPixels');
  noted(window, 'createImageBitmap', (a) => a[0] instanceof HTMLCanvasElement);
  window.__watch = (frames) => {
    const w = window.__w = { from: performance.now(), frame: 0, last: 0, on: true };
    console.timeStamp('watch');
    const step = (t) => { if (!w.on) return; if (w.last) w.frame = Math.max(w.frame, t - w.last); w.last = t; requestAnimationFrame(step); };
    if (frames) requestAnimationFrame(step);
  };
  window.__done = () => { __w.on = false; console.timeStamp('done'); return { frame: __w.frame, from: __w.from, waits: waits.filter(([at]) => at >= __w.from) }; };
  const LOOKS = ['color', 'backgroundColor', 'backgroundImage', 'borderColor', 'boxShadow', 'outlineStyle', 'opacity', 'filter', 'transform', 'translate', 'scale'];
  const lookOf = (node) => { const s = getComputedStyle(node); return LOOKS.map((name) => s[name]).join(); };
  window.__arm = (shown, before, event) => {
    window.__lit = new Promise((done) => addEventListener('pointerdown', (press) => {
      const node = press.target.closest('button, [role=button], [data-thing], input') ?? press.target, place = node.closest('.spot');
      const old = new Set(document.getAnimations()), was = lookOf(node), parts = place?.childElementCount;
      const look = () => {
        const ms = performance.now() - press.timeStamp;
        const other = !node.isConnected || lookOf(node) !== was || (place && place.childElementCount !== parts) || document.getAnimations().some((a) => !old.has(a) && node.contains(a.effect?.target));
        if (other) setTimeout(() => done(performance.now() - press.timeStamp), 0);
        else if (ms > 300) done(null);
        else requestAnimationFrame(look);
      };
      requestAnimationFrame(look);
    }, { capture: true, once: true }));
    window.__before = before ? eval(before) : null;
    window.__shown = new Promise((done) => addEventListener(event, (press) => {
      const look = () => {
        const ms = performance.now() - press.timeStamp;
        if (eval(shown)) setTimeout(() => done(performance.now() - press.timeStamp), 0);
        else if (ms > ${GIVE_UP_MS}) done(${GIVE_UP_MS});
        else requestAnimationFrame(look);
      };
      requestAnimationFrame(look);
    }, { capture: true, once: true }));
  };
})();`;

// Presses a thing and says how long the answer took to be on the screen.
async function press(phone, where, shown, { before = '', event = 'pointerup' } = {}) {
  await phone.run((s, b, e) => __arm(s, b, e), shown, before, event);
  await phone.tap(where);
  const show = await phone.run(() => __shown);
  phone.lit = await phone.run(() => __lit); // null when nothing showed until the finger was up
  return show;
}

// Moments of a run, saved: a young plant, a ripe one, a bag made, a text waiting, a knock at the door.
const saves = (lab) => once(lab, 'saves', async () => {
  const phone = await lab.phone();
  try {
    await newRun(phone);
    const out = {};
    for (const [name, stop] of [['young', 'seedling'], ['ripe', 'ready'], ['bagged', 'bag'], ['text', 'text'], ['knock', 'knock']]) {
      await playUntil(phone, stop, { days: 30 });
      // A sale needs a bag of the size the one at the door wants: others are sent away until one does.
      for (let i = 0; name === 'knock' && i < 6 && !await phone.run(() => fa.view.orders.some((o) => o.status === 'AtDoor' && fa.view.bags.some((b) => b.size === o.package))); i += 1) {
        await phone.run(() => { fa.game.send('door open'); fa.game.send('door close'); });
        await playUntil(phone, stop, { days: 30 });
      }
      await phone.run(() => { if (fa.view.phase === 'summary') fa.game.send('wake'); });
      out[name] = await phone.run(() => fa.core.exportSave());
    }
    // And the morning after a rent day that couldn't be paid: the next night ends the run.
    await neverPay(phone, 'rent');
    await phone.run(() => fa.game.send('wake'));
    out.broke = await phone.run(() => fa.core.exportSave());
    return out;
  } finally { await phone.close(); }
});

async function load(phone, save, place) {
  await phone.run((s) => { fa.game.close(); fa.game.paste(s); }, save);
  await phone.wait(100);
  await phone.until(() => fa.view.phase === 'awake' && !document.getElementById('fade').classList.contains('dark'));
  await phone.wait(300);
  await goTo(phone, place);
}

// A slowed phone that has had a real first touch, so the closet's pictures and the sound are in.
async function warmPhone(lab, save) {
  const phone = await lab.phone({ slow: SLOW, init: NOTES });
  await load(phone, save, 'table');
  await phone.tap('#spotstrip [data-spot=closet]');
  await phone.wait(2000);
  return phone;
}

// Watches the page while `act` runs: { frame: the slowest one, hold: the longest task, work: the longest
// task less its waiting for a drawing, waited: the share of all the busy time that was such waiting }.
// This computer draws in software, so a long wait for a drawing says little about a phone, which has a
// chip for it. Only `work` is surely the game's own. `frames` false leaves a resting page at rest.
async function watched(phone, act, frames = true) {
  const events = [];
  let ended;
  const all = new Promise((done) => { ended = done; });
  const hear = (method, params) => { if (method === 'Tracing.dataCollected') events.push(...params.value); else if (method === 'Tracing.tracingComplete') ended(); };
  phone.listeners.add(hear);
  let page;
  try {
    await phone.send('Tracing.start', { categories: 'toplevel,devtools.timeline,disabled-by-default-devtools.timeline', transferMode: 'ReportEvents' });
    try {
      await phone.run((f) => __watch(f), frames);
      await phone.wait(100);
      await act();
      await phone.wait(150);
      page = await phone.run(() => __done());
    } finally { await phone.send('Tracing.end'); await all; }
  } finally { phone.listeners.delete(hear); }
  const mark = (name) => events.find((e) => e.name === 'TimeStamp' && e.args?.data?.message === name);
  const from = mark('watch'), to = mark('done');
  if (!from || !to) throw new Error('Chrome traced nothing.');
  const mine = events.filter((e) => e.pid === from.pid && e.tid === from.tid && e.ph === 'X' && e.ts + e.dur > from.ts && e.ts < to.ts);
  // The page's notes and the trace's commits, both as [start, length] on the trace's clock.
  const waits = [...page.waits.map(([at, ms]) => [from.ts + (at - page.from) * 1000, ms * 1000]), ...mine.filter((e) => e.name === 'Commit').map((e) => [e.ts, e.dur])];
  let hold = 0, work = 0, busy = 0, waited = 0;
  for (const task of mine.filter((e) => e.name.endsWith('RunTask'))) {
    const still = waits.filter(([at]) => at >= task.ts && at < task.ts + task.dur).reduce((sum, [, us]) => sum + us, 0);
    hold = Math.max(hold, task.dur / 1000);
    work = Math.max(work, (task.dur - still) / 1000);
    busy += task.dur;
    waited += Math.min(still, task.dur);
  }
  return { frame: page.frame, hold, work, waited: busy ? waited / busy : 0 };
}

// ---- L4 and T4: the moments of play, each watched for slow frames and holds

// A finger that goes to and fro for two seconds. Says how many places the thing was seen in.
async function toAndFro(phone, where, dx, dy, value) {
  const p = await phone.find(where);
  if (!p) throw new Error(`Nothing to drag: ${where}`);
  const seen = new Set();
  const touch = (type, f) => phone.touch(type, [{ x: p.x + dx * f, y: p.y + dy * f }]);
  await touch('touchStart', 0);
  for (const from = Date.now(); Date.now() - from < 2000;) {
    await touch('touchMove', Math.sin((Date.now() - from) / 160));
    await phone.wait(16);
    seen.add(await phone.run(value));
  }
  await phone.touch('touchEnd');
  return seen.size;
}

async function trimAll(phone) {
  for (let i = 0; i < 10 && await phone.run(() => fa.open === 'trim' && fa.screens.trim.state.cuts < fa.screens.trim.state.total); i += 1) {
    await phone.until(() => fa.screens.trim.state.ready, 8000);
    await phone.tap('.trim [data-act=snip]');
  }
  await phone.until(() => fa.open !== 'trim', 10000);
}
const holdBag = (phone) => phone.run(() => {
  const bag = fa.view.bags.find((b) => b.size === fa.view.door.caller.package) || fa.view.bags[0];
  fa.game.pickUp(`bag:${bag.number}`);
});

// name: [save, place, what the finger does]. Each says false if the game didn't do its part.
const MOMENTS = {
  idle: ['young', 'closet', (phone) => phone.wait(1200)],
  'lamp drag': ['young', 'closet', async (phone) => (await toAndFro(phone, '[data-thing=lamp]', 0, 70, () => fa.view.lamp.heightCm)) > 3],
  'price slider': ['bagged', 'table', async (phone) => (await toAndFro(phone, '.phone input[type=range]', 90, 0, () => document.querySelector('.phone input[type=range]').value)) > 2],
  pouring: ['young', 'closet', async (phone) => {
    const before = await phone.run(() => { fa.game.pickUp('can'); return fa.view.pot.soilWater; });
    await phone.wait(300);
    await phone.run(() => __watch()); // picking the can up isn't pouring
    await phone.tap('[data-thing=pot]', 1500);
    await phone.wait(300);
    return phone.run((b) => fa.view.pot.soilWater > b, before);
  }],
  trimming: ['ripe', 'closet', async (phone) => {
    await phone.tap('[data-thing=pot]');
    await phone.until(() => fa.open === 'trim', 5000);
    await trimAll(phone);
    await phone.wait(500);
  }],
  scale: ['bagged', 'table', async (phone) => {
    await phone.tap('[data-thing=scale]');
    await phone.wait(300);
    const before = await phone.run(() => fa.view.scale.reading);
    await phone.tap('.station .pair [data-act=add]', 700);
    const added = await phone.run((b) => fa.view.scale.reading > b, before);
    await phone.tap('.station [data-at=seal]', 1200);
    await phone.wait(300);
    return added;
  }],
  phone: ['text', 'table', async (phone) => {
    await phone.tap('[data-thing=phone]');
    await phone.wait(500);
    for (const act of ['accept', 'back', 'back', 'price', 'back', 'down']) {
      if (await phone.find(`.phone [data-act=${act}]`)) await phone.tap(`.phone [data-act=${act}]`);
      await phone.wait(150);
    }
    return (await phone.run(() => fa.open)) === '';
  }],
  'a sale': ['knock', 'door', async (phone) => {
    const jar = await phone.run(() => fa.view.jar.cents);
    await phone.tap('[data-thing=door]');
    await phone.until(() => fa.view.door.caller, 5000);
    await phone.wait(200);
    await holdBag(phone);
    await phone.wait(200);
    await phone.tap('[data-thing=gap]');
    await phone.wait(600);
    if (await phone.run(() => fa.view.door.caller?.status === 'Haggling')) await phone.tap('#handbar [data-act=middle]');
    await phone.wait(1000);
    return phone.run((c) => fa.view.jar.cents > c, jar);
  }],
};

// Two tries on the same side of every limit already settle where the middle of three is.
async function middles(one, limits) {
  const tries = [await one(), await one()];
  const side = (value, key) => limits[key].filter((max) => value > max).length;
  if (Object.keys(limits).some((key) => side(tries[0][key], key) !== side(tries[1][key], key))) tries.push(await one());
  return Object.fromEntries(Object.keys(limits).map((key) => {
    const all = tries.map((t) => t[key]);
    return [key, Math.round(all.length === 3 ? mid(all) : side(all[0], key) ? Math.min(...all) : Math.max(...all))];
  }));
}
const LIMITS = { frame: [FRAME_MS], hold: [HOLD_MS], work: [FRAME_MS, HOLD_MS] };

// The first touch of a visit happens once for each phone: it starts the sound and fetches the closet.
const firstTouch = (lab) => once(lab, 'first touch', () => middles(async () => {
  const phone = await lab.phone({ slow: SLOW, init: NOTES });
  try {
    await newRun(phone, { touch: false });
    let show;
    const got = await watched(phone, async () => {
      show = await press(phone, '[data-thing=closet-door]', 'fa.view.closet.opened');
      await phone.wait(1500);
    });
    return { ...got, show };
  } finally { await phone.close(); }
}, { ...LIMITS, show: [HALF_MS, SHOW_MS] }));

// Plays the moments not yet watched, on one phone between them: each starts from a save of its own.
async function moments(lab, names) {
  const all = [];
  let phone;
  try {
    for (const name of names) {
      all.push([name, await once(lab, `moment ${name}`, async () => {
        const [save, place, act] = MOMENTS[name];
        try {
          const from = (await saves(lab))[save];
          phone ??= await warmPhone(lab, from);
          return await middles(async () => {
            await load(phone, from, place);
            if (name === 'price slider') { await phone.run(() => fa.game.openPrice()); await phone.wait(600); }
            let did;
            const got = await watched(phone, async () => { did = await act(phone); });
            return { ...got, still: did === false ? 1 : 0 };
          }, { ...LIMITS, still: [0] });
        } catch (error) {
          return { error: error.message };
        }
      })]);
    }
  } finally { await phone?.close(); }
  return all;
}

// Over a limit by the game's own work; or only while waiting for this computer to draw.
const ownFault = (m) => m.work > HOLD_MS || (m.work > FRAME_MS && m.frame > FRAME_MS);
const lateAtAll = (m) => m.frame > FRAME_MS || m.hold > HOLD_MS;

async function L4({ lab }) {
  const all = [['first touch', await firstTouch(lab)], ...await moments(lab, Object.keys(MOMENTS).filter((n) => n !== 'price slider'))];
  const missed = all.filter(([, m]) => m.error || m.still).map(([name]) => name);
  const seen = all.filter(([, m]) => !m.error);
  const bad = seen.filter(([, m]) => ownFault(m)).sort((a, b) => b[1].work - a[1].work);
  const drawn = seen.filter(([, m]) => lateAtAll(m) && !ownFault(m));
  const most = (key) => Math.max(0, ...seen.map(([, m]) => m[key]));
  const not = missed.length ? ` Couldn't play: ${some(missed)}.` : '';
  if (bad.length) return { pass: false, said: said(`The game's own work holds the page up to ${most('work')} ms (limit ${HOLD_MS}, a frame ${FRAME_MS}), in ${bad.length} of ${seen.length} moments: ${some(bad.map(([name, m]) => `${name} ${m.work} ms`), 4)}.${not}`) };
  if (drawn.length) return { pass: null, said: said(`Frames up to ${most('frame')} ms in ${some(drawn.map(([name]) => name))}, waiting on drawing, which this computer does in software: needs a real phone. The game's own work: ${most('work')} ms at most.${not}`) };
  return { pass: missed.length ? null : true, said: said(`Slowest frame ${most('frame')} ms (limit ${FRAME_MS}), longest hold ${most('hold')} ms (limit ${HOLD_MS}), in ${seen.length} moments from the first touch to a sale.${not}`) };
}

async function T4({ lab }) {
  const all = await moments(lab, ['lamp drag', 'price slider']);
  const names = (list) => some(list.map(([name]) => name.replace(' drag', '')));
  const missed = all.filter(([, m]) => m.error);
  const stuck = all.filter(([, m]) => m.still);
  const late = all.filter(([, m]) => m.frame > FRAME_MS);
  const own = late.filter(([, m]) => m.work > FRAME_MS);
  const words = all.filter(([, m]) => !m.error).map(([name, m]) => `${name.replace(' drag', '')} ${m.frame} ms at worst`).join(', ');
  const why = `${late.length && !own.length ? ' The slow frames waited on drawing, which this computer does in software: needs a real phone.' : ''}${stuck.length ? ` The ${names(stuck)} didn't follow the finger.` : ''}${missed.length ? ` Couldn't drag the ${names(missed)}.` : ''}`;
  const pass = own.length || stuck.length ? false : late.length || missed.length ? null : true;
  return { pass, said: said(`Dragged for 2 s: ${words} (limit ${FRAME_MS} ms a frame).${why}`) };
}

// ---- L6 and T2: press to picture

const is = (name) => `fa.open === '${name}'`;
const spots = "document.getElementById('spots').scrollLeft";
const faded = (then) => `document.getElementById('fade').classList.contains('dark') || ${then}`;
const inner = (selector) => `document.querySelector('${selector}')?.innerHTML`;
// A place shows when the room starts to slide to it. (The game's own note of where you stand isn't the picture.)
const to = (spot) => [spot, `#spotstrip [data-spot=${spot}]`, `${spots} !== __before`, { before: spots }];
const back = (from, then) => [`back to ${then || 'the room'}`, `${from} [data-act=back]`, is(then)];

// [name, what to press, true once it shows, options]. It starts at the table and ends there. `page: false`
// is a press that opens nothing: it counts for T2 and not for L6.
const TOUR = [
  to('door'), to('closet'), to('bed'), to('table'),
  ['pause card', '#pause-button', is('pause')],
  ['settings', '.pause [data-act=settings]', is('settings')],
  ['sound settings', '.settings-screen [data-act=tab][data-value=Sound]', "document.querySelector('.settings-screen [data-value=Sound][aria-pressed=true]')"],
  ['control settings', '.settings-screen [data-act=tab][data-value=Controls]', "document.querySelector('.settings-screen [data-value=Controls][aria-pressed=true]')"],
  ['a setting', '.settings-screen [data-act=pick][aria-pressed=false]', `${inner('.settings-screen .screen-body')} !== __before`, { before: inner('.settings-screen .screen-body'), page: false }],
  ['about page', '.settings-screen [data-act=tab][data-value=About]', "document.querySelector('.settings-screen [data-act=reset]').hidden"],
  ["testers' page", '.settings-screen [data-act=testers]', is('playtest')],
  ['Sandbox', '.playtest [data-act=sliders]', is('sliders')],
  back('.screen.sliders', 'playtest'),
  back('.playtest', 'settings'),
  ["testers' page", '.settings-screen [data-act=testers]', is('playtest')],
  ['run walk-through', '.playtest [data-act=walk]', "document.querySelector('.playtest.walking .walk-head')", { after: () => { fa.game.back(); fa.game.back(); } }],
  ['sticker book', '.pause [data-act=book]', is('book')],
  back('.book', 'pause'),
  ['resume', '.pause [data-act=resume]', is('')],
  ["Pruitt's note", '[data-thing=note]', is('note')],
  back('.note-view', ''),
  ['phone', '[data-thing=phone]', is('phone')],
  ['texts', '.phone [data-act=texts]', "document.querySelector('.phone[data-page=texts]')"],
  ['a thread', '.phone [data-act=thread]', "document.querySelector('.phone[data-page=thread] .bubble')"],
  ['back to texts', '.phone [data-act=back]', "document.querySelector('.phone[data-page=texts]')"],
  ['phone home', '.phone [data-act=back]', "document.querySelector('.phone[data-page=home]')"],
  ['price page', '.phone [data-act=price]', "document.querySelector('.phone[data-page=price] .price-big')"],
  ['price step', '.phone [data-act=more]', `${inner('.phone .price-big')} !== __before`, { before: inner('.phone .price-big'), page: false }],
  ['phone back', '.phone [data-act=back]', "document.querySelector('.phone[data-page=home]')"],
  ['put the phone down', '.phone [data-act=down]', is('')],
  ['scale', '[data-thing=scale]', `${is('station')} && ${inner('.station [data-at=sizes]')}`],
  ['leave the scale', '.station [data-act=away]', is('')],
  ['bud close-up', '[data-thing^=look-]', `${is('bud')} && document.querySelector('.screen.bud svg.bud-big *')`],
  back('.screen.bud', ''),
  ['pause card', '#pause-button', is('pause')],
  ['title screen', '.pause [data-act=quit]', `${is('title')} && ${inner('.screen.title')}`],
  ['settings', '.title [data-act=settings]', is('settings')],
  back('.settings-screen', 'title'),
  ['Continue', '.title [data-act=continue]', faded(is(''))],
];

const presses = (lab) => once(lab, 'presses', async () => {
  const times = new Map(); // name -> { tries, page, lit }
  const missed = new Set();
  const note = (name, ms, page = true) => { if (!times.has(name)) times.set(name, { tries: [], page, lit: [] }); times.get(name).tries.push(ms); };
  const from = await saves(lab);
  const phone = await warmPhone(lab, from.bagged);
  const step = async ([name, where, shown, how = {}]) => {
    try { note(name, await press(phone, where, shown, how), how.page !== false); times.get(name).lit.push(phone.lit); } catch { missed.add(name); }
    if (how.after) await phone.run(how.after); // a way out that isn't timed
    await phone.wait(how.before === spots ? 450 : 150);
  };
  // Three goes at something that needs a moment of its own set up first.
  const thrice = async (name, set) => {
    for (let i = 0; i < 3; i += 1) {
      try { await set(); } catch { missed.add(name); }
    }
  };
  try {
    for (let pass = 0; pass < 3; pass += 1) {
      await load(phone, from.bagged, 'table');
      await phone.run(() => { for (const t of fa.view.phone.threads) if (t.unread) fa.game.send(`read ${t.contact}`); });
      for (const each of TOUR) {
        await step(each);
        if (each[0] === 'Continue') await phone.wait(700);
      }
    }
    // The cards of a night, of a harvest, of a sale and of the end.
    await thrice('end of day card', async () => {
      await load(phone, from.young, 'bed');
      // Sleeping takes a hold, so the press is made up: an event of its own, and the sleep.
      await phone.run((s) => __arm(s, '', 'slept'), faded(is('summary')));
      await phone.run(() => { dispatchEvent(new Event('slept')); fa.game.sleep(); });
      note('end of day card', await phone.run(() => __shown));
      await phone.until(() => fa.open === 'summary' && !document.querySelector('.summary [data-act=wake]')?.disabled, 8000);
      await phone.wait(300);
      await step(['quit at night', '.summary [data-act=quit]', is('title')]);
      await step(['Continue', '.title [data-act=continue]', faded(is('morning'))]);
      await phone.until(() => fa.open === 'morning', 8000);
      await phone.wait(400);
      await step(['get up', '.morning [data-act=up]', faded(is(''))]);
      await phone.wait(600);
    });
    await thrice('trim screen', async () => {
      await load(phone, from.ripe, 'closet');
      await step(['trim screen', '[data-thing=pot]', is('trim')]);
      for (let i = 0; i < 3; i += 1) {
        await phone.until(() => fa.screens.trim.state.ready, 8000);
        await step(['snip', '.trim [data-act=snip]', 'fa.screens.trim.state.cuts > __before', { before: 'fa.screens.trim.state.cuts', event: 'pointerdown', page: false }]);
      }
    });
    await thrice('hand over', async () => {
      await load(phone, from.knock, 'door');
      await step(['open the door', '[data-thing=door]', 'fa.view.door.open']);
      await phone.until(() => fa.view.door.caller, 5000);
      await phone.wait(300);
      await holdBag(phone);
      await phone.wait(300);
      await step(['hand over', '[data-thing=gap]', "fa.view.door.caller?.status === 'Haggling' || fa.view.jar.cents > __before", { before: 'fa.view.jar.cents' }]);
    });
    await thrice('eviction card', async () => {
      await load(phone, from.broke, 'bed');
      await phone.run((s) => __arm(s, '', 'slept'), faded(is('eviction')));
      await phone.run(() => { dispatchEvent(new Event('slept')); fa.game.sleep(); });
      note('eviction card', await phone.run(() => __shown));
      await phone.until(() => fa.open === 'eviction', 5000);
    });
  } finally { await phone.close(); }
  const list = [...times].map(([name, t]) => ({ name, page: t.page, ms: Math.round(mid(t.tries)), tries: t.tries,
    lit: t.lit.length && t.lit.every((ms) => ms !== null) ? Math.round(mid(t.lit)) : null }));
  return { list, missed: [...missed] };
});

// A picture that comes late must come in gradually: films the closet while its pictures are held back.
// 'fades', 'pops', or null when the film can't tell. The frames are small, so none is lost to their size.
const lateFade = (lab) => once(lab, 'late fade', async () => {
  const one = async () => {
    const phone = await lab.phone();
    const shots = [];
    const hear = (method, params) => {
      if (method !== 'Page.screencastFrame') return;
      shots.push({ at: params.metadata.timestamp * 1000, png: params.data });
      phone.send('Page.screencastFrameAck', { sessionId: params.sessionId }).catch(() => {});
    };
    try {
      await newRun(phone, { touch: false });
      phone.late(/\.webp$/, 1500);
      phone.listeners.add(hear);
      await phone.send('Page.startScreencast', { format: 'png', maxWidth: 130, maxHeight: 282 });
      const from = Date.now();
      await phone.tap('[data-thing=closet-door]');
      await phone.wait(6000);
      await phone.send('Page.stopScreencast');
      const all = shots.map((s) => ({ at: s.at - from, picture: readPicture(Buffer.from(s.png, 'base64')) }));
      // The drawing that stands in is up well before the pictures can be.
      const start = all.findLastIndex((s) => s.at < 1300);
      if (start < 0 || start === all.length - 1) return null;
      const before = all[start].picture, after = all.at(-1).picture;
      // The points that differ between the drawing and the pictures, and how far along each frame is.
      const at = [];
      for (let i = 0; i < before.data.length; i += 4) {
        const d = [0, 1, 2].map((c) => after.data[i + c] - before.data[i + c]);
        if (Math.abs(d[0]) + Math.abs(d[1]) + Math.abs(d[2]) > 30) at.push([i, d]);
      }
      if (at.length < before.width * before.height * 0.1) return null;
      const along = all.slice(start + 1).map(({ picture }) => {
        let top = 0, bottom = 0;
        for (const [i, d] of at) for (let c = 0; c < 3; c += 1) { top += (picture.data[i + c] - before.data[i + c]) * d[c]; bottom += d[c] * d[c]; }
        return top / bottom;
      });
      const between = along.filter((p) => p > 0.15 && p < 0.85).length;
      return between >= 2 ? 'fades' : between === 0 ? 'pops' : null;
    } finally { phone.late(null); await phone.close(); }
  };
  // A halfway picture can't be made up, so one film that shows the fade settles it. A film that lost
  // frames could look like a pop, so that takes two of three.
  const first = await one();
  if (first === 'fades') return first;
  const tries = [first, await one()];
  if (tries[0] !== tries[1]) tries.push(await one());
  return tries.find((t, i) => tries.indexOf(t) !== i) ?? null;
});

const within = (list, ms) => list.filter((v) => v <= ms).length / list.length;

async function L6({ lab }) {
  const { list, missed } = await presses(lab);
  const pages = list.filter((s) => s.page);
  if (!pages.length) return { pass: null, said: 'Not measured: none of the screens could be opened.' };
  const fade = await lateFade(lab);
  const share = within(pages.flatMap((s) => s.tries), SHOW_MS);
  const slow = pages.filter((s) => s.ms > SHOW_MS).sort((a, b) => b.ms - a.ms);
  const worst = pages.reduce((a, b) => (b.ms > a.ms ? b : a));
  const speed = slow.length ? `Over ${SHOW_MS} ms: ${some(slow.map((s) => `${s.name} ${s.ms}`))}.` : `Slowest of ${pages.length}: ${worst.name}, ${worst.ms} ms.`;
  const words = `${Math.round(share * 100)} of 100 openings show within ${SHOW_MS} ms. ${speed} Late pictures ${fade === 'fades' ? 'fade in' : fade === 'pops' ? 'pop in at once' : "weren't judged"}.${missed.length ? ` Couldn't open: ${some(missed)}.` : ''}`;
  if (share < SHARE || slow.length || fade === 'pops') return { pass: false, said: said(words) };
  return { pass: fade === 'fades' && !missed.length ? true : null, said: said(words) };
}

// A press shows when the thing under the finger looks pressed. Where it never does, it shows only when
// what it opens does, counted from the finger lifting.
async function T2({ lab }) {
  const { list } = await presses(lab);
  const first = await firstTouch(lab);
  const all = [...list.map((s) => ({ name: s.name, ms: s.lit ?? s.ms })), { name: 'first touch', ms: first.show }];
  const ms = all.map((s) => s.ms);
  const worst = all.reduce((a, b) => (b.ms > a.ms ? b : a));
  const words = `${ms.length} presses: middle ${Math.round(mid(ms))} ms, ${Math.round(within(ms, HALF_MS) * 100)} of 100 within ${HALF_MS} and ${Math.round(within(ms, SHOW_MS) * 100)} within ${SHOW_MS}. Slowest: ${worst.name}, ${Math.round(worst.ms)} ms.`;
  if (ms.length < 20) return { pass: null, said: said(`Only ${words}`) };
  return { pass: within(ms, HALF_MS) >= 0.5 && within(ms, SHOW_MS) >= SHARE, said: said(words) };
}

// ---- L7: memory, over rounds of the same play

// One round, in the page: a harvest is cut and trimmed, a bag weighed, a bag sold, the screens
// opened, and a night slept. It starts from the same two saves each time, so nothing should pile up.
const ROUND = async (ripe, knock) => {
  const frame = () => new Promise((done) => requestAnimationFrame(() => setTimeout(done, 0)));
  const paste = async (save, place) => { fa.game.close(); fa.page.held = ''; fa.screens.trim.forget(); fa.take(fa.core.importSave(save)); fa.room.goTo(place, true); await frame(); };
  await paste(ripe, 'closet');
  fa.game.cut();
  await frame();
  for (let i = 0; i < 12; i += 1) fa.take(fa.core.tick(250));
  const trimmed = fa.game.send('trim 8 8').ok;
  if (trimmed) fa.game.harvested();
  await frame();
  if (fa.view.naming?.open) fa.game.send('name Test Batch');
  fa.game.close();
  fa.room.goTo('table', true);
  for (const name of ['station', 'phone', 'book', 'note']) { fa.game.open(name); await frame(); fa.game.close(); await frame(); }
  await paste(knock, 'door');
  const jar = fa.view.jar.cents;
  fa.game.openDoor();
  await frame();
  const bag = fa.view.bags.find((b) => b.size === fa.view.door.caller?.package) || fa.view.bags[0];
  if (bag) { fa.game.pickUp(`bag:${bag.number}`); fa.game.handOver(); await frame(); }
  if (fa.view.door.caller?.status === 'Haggling') fa.game.haggle('middle');
  await frame();
  const sold = fa.view.jar.cents > jar;
  for (const place of ['closet', 'bed']) { fa.room.goTo(place, true); await frame(); }
  fa.game.open('pause'); fa.game.open('settings'); await frame(); fa.game.close();
  fa.game.send('sleep');
  await frame();
  fa.game.send('wake');
  await frame();
  return { trimmed, sold };
};

async function L7({ lab }) {
  const from = await saves(lab);
  const phone = await lab.phone();
  const rounds = [];
  let trims = 0, sales = 0;
  try {
    await load(phone, from.ripe, 'closet');
    await phone.tap('#spotstrip [data-spot=closet]');
    await phone.wait(1500);
    for (let i = 0; i < ROUNDS; i += 1) {
      const did = await phone.run(ROUND, from.ripe, from.knock);
      trims += did.trimmed ? 1 : 0;
      sales += did.sold ? 1 : 0;
      await phone.send('HeapProfiler.collectGarbage');
      const heap = await phone.send('Runtime.getHeapUsage');
      const { metrics } = await phone.send('Performance.getMetrics');
      const n = (name) => metrics.find((m) => m.name === name)?.value ?? 0;
      rounds.push({ 'script memory': heap.usedSize, 'other data': heap.backingStorageSize, 'page parts': n('Nodes'), listeners: n('JSEventListeners') });
    }
  } finally { await phone.close(); }
  const mean = (key, a) => rounds.slice(a, a + 10).reduce((sum, r) => sum + r[key], 0) / 10;
  const growth = Object.keys(rounds[0]).map((key) => ({ key, was: mean(key, 10), now: mean(key, ROUNDS - 10) }));
  const grew = growth.filter((g) => g.now > g.was * (1 + GROWTH));
  const show = (g) => (g.key.includes('memory') || g.key.includes('data') ? `${g.key} ${(g.was / 1e6).toFixed(1)} to ${(g.now / 1e6).toFixed(1)} MB` : `${g.key} ${Math.round(g.was)} to ${Math.round(g.now)}`);
  const played = `${ROUNDS} rounds with ${trims} harvests and ${sales} sales`;
  if (grew.length) return { pass: false, said: said(`Memory grows over ${played}: ${grew.map(show).join(', ')} (rounds 11-20 to 31-40).`) };
  const all = trims === ROUNDS && sales === ROUNDS;
  return { pass: all ? true : null, said: said(`Flat over ${played}: ${show(growth[0])}, ${show(growth[2])} (rounds 11-20 to 31-40, limit +${GROWTH * 100}%).`) };
}

// ---- L8: the page left alone

async function L8({ lab }) {
  const from = await saves(lab);
  const phone = await warmPhone(lab, from.young);
  const got = [];
  try {
    for (const place of ['door', 'table', 'closet', 'bed']) {
      await load(phone, from.young, place);
      await phone.wait(1000);
      const now = async () => Object.fromEntries((await phone.send('Performance.getMetrics')).metrics.map((m) => [m.name, m.value]));
      const look = async () => {
        const a = await now();
        await phone.wait(REST_MS);
        const b = await now();
        return { busy: (100 * (b.TaskDuration - a.TaskDuration)) / (b.Timestamp - a.Timestamp) };
      };
      const { busy } = await middles(look, { busy: [BUSY * 100] });
      const waited = busy < BUSY * 100 ? 0 : (await watched(phone, () => phone.wait(REST_MS), false)).waited;
      got.push([place, busy, busy * (1 - waited)]);
    }
  } finally { await phone.close(); }
  const words = got.map(([place, busy]) => `${place} ${busy}%`).join(', ');
  const over = got.filter(([, busy]) => busy >= BUSY * 100);
  const own = over.filter(([, , work]) => work >= BUSY * 100);
  const why = over.length && !own.length ? ' Over only by waiting for drawing, which this computer does in software: needs a real phone.' : '';
  return { pass: own.length ? false : over.length ? null : true, said: said(`Busy with nobody touching: ${words} (must be under ${BUSY * 100}%).${why}`) };
}

export const measures = { L1, L2, L3, L4, L6, L7, L8, T2, T4 };
