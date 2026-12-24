// Movement, rewards, pressed looks and buzzes: lines M1 to M6, P3, T1 and T5 of docs/browser/mobile-quality.md.
// M3, M4, M6 and P3 share one tour of the game that films each act. Films are upset by other work.

import { changed, readPicture, sleep } from './phone.mjs';
import { goTo, newRun, playUntil, atTheDoor } from './stages.mjs';

export const alone = true;

const CHANGE_PX = 12;          // fewer changed points than this is noise, not a new picture
const GAP_MS = 200;            // changes further apart than this are separate swaps, not one movement
const MOVING = 3;              // "a movement is three or more" different pictures, a swap is one
const FRAME_MS = 17;           // a film can be one screen frame out
const ARRIVE = [200, 300];     // M4's own numbers, and its limit for anything
const MOST_MS = 400;
const M1_PX = 2000;            // M1's own numbers
const M2_MS = 5000;            // M2's own number
const M2_FILM_MS = 6000;       // a little over one such stretch
const M2_SOMEBODY_PX = 5000;   // somebody in an empty doorway changes more points than this
const LAND_MS = 100;           // M5's own number
const REWARD_MS = 1000;        // M6: "inside one second"
const TRAVEL_PX = 60;          // ours: less than this is a wobble, not a flight
const NEAR_PX = 80;            // ours: a flight that ends this close to a counter lands on it
const WINDUP_MS = 80;          // ours: something must happen this long before the thing leaves
const PRESS_SHARE = 0.10;      // T1: a tenth of the thing's points, each by more than 8 of 255
const TOUCH_BUZZ_MS = 40;      // ours: the longest buzz that still counts as short

// Runs in the page before its own code. Idle loops (sway, dust, glow) are slow and the loops an act
// starts (pouring, rattling) are fast, so stopping the slow ones leaves only what the act moves.
// The class "qm" hides what never counts: hint chips and rings, clocks, captions and toasts. It also
// hides the first sale's full-screen scene, which would otherwise be filmed as part of the receipt under it.
const PAGE = `(() => {
  const still = () => { if (window.__still) for (const a of document.getAnimations()) { const t = a.effect?.getComputedTiming(); if (t && t.iterations === Infinity && t.duration >= 1500) a.cancel(); } requestAnimationFrame(still); };
  requestAnimationFrame(still);
  addEventListener('DOMContentLoaded', () => {
    const s = document.createElement('style');
    s.textContent = 'html.qm .chips, html.qm .glow, html.qm #captions, html.qm #toast, html.qm [data-part="clock"], html.qm [data-part="phone"] text, html.qm .phone-status, html.qm .phone-clock, html.qm [data-at="blades"], html.qm .bm-moment.bm-sale { visibility: hidden !important } html.qm #spotstrip button.calling svg { animation: none !important }';
    document.head.append(s);
  });
  window.__press = (spot, id) => {
    const node = document.querySelector('.spot[data-spot="' + spot + '"] .hots [data-thing="' + id + '"]');
    if (!node) return false;
    for (const type of ['keydown', 'keyup']) node.dispatchEvent(new KeyboardEvent(type, { key: 'Enter', bubbles: true }));
    return true;
  };
  // Lets game time pass at once, watering and setting the lamp on the way, until the condition holds.
  window.__skip = (condition) => {
    const done = new Function('v', 'return ' + condition);
    let v = fa.view;
    for (let i = 0; i < 60000; i += 1) {
      if (done(v)) { fa.take({ view: v }); return true; }
      if (v.phase === 'summary') { fa.take({ view: v }); fa.game.send('wake'); v = fa.view; continue; }
      if (v.phase !== 'awake') return false;
      if (v.pot.planted && v.pot.soilLook === 'pale') { for (let n = 0; n < 40 && fa.view.pot.soilLook !== 'dark'; n += 1) if (!fa.game.send('pour 250').ok) break; fa.game.send('pour end'); v = fa.view; }
      const best = fa.core.rules.lamp.bestGapCm;
      if (v.pot.planted && i % 400 === 0 && Math.abs(v.lamp.gapCm - best) > 5) { fa.game.send('lamp ' + Math.round(v.lamp.heightCm - v.lamp.gapCm + best)); fa.game.send('lamp end'); v = fa.view; }
      // Only a tick that says something is handed to the page: drawing every one takes seconds a day.
      const reply = fa.core.tick(250);
      v = reply.view || v;
      if ((reply.cues || []).length || v.phase !== 'awake' || i % 200 === 199) { fa.take(reply); v = fa.view; }
    }
    return false;
  };
  // The movements the page starts, with the time each takes by the page's own word: { ms, eased }. What
  // goes on for ever (a plant swaying) or belongs to the strip, a hint, a knock, a finger or whoever stands at the door isn't one of them. The
  // biggest thing that moves is the card itself: a sticker on it may take its own time.
  window.__told = () => {
    const old = new Set(document.getAnimations()), told = new Map();
    let on = true;
    const look = () => {
      if (!on) return;
      for (const one of document.getAnimations()) {
        const node = one.effect?.target;
        if (old.has(one) || told.has(one) || !node || node.closest('#goalstrip, #spotstrip, .glow, .touch-light, .pressed, .chips, .nudge, .caller-pic, .bm-moment.bm-sale')) continue;
        if (node.closest('#spots') && !document.getElementById('full').hidden) continue; // the room, behind a card
        const time = one.effect.getComputedTiming(), ways = [time.easing, ...one.effect.getKeyframes().map((k) => k.easing)];
        const box = node.getBoundingClientRect();
        if (Number.isFinite(time.endTime) && time.duration > 0) told.set(one, { what: node.id || String(node.getAttribute('class')), size: Math.round(box.width * box.height / 1000), ms: Math.round(time.endTime), eased: ways.some((way) => way && way !== 'linear') });
      }
      requestAnimationFrame(look);
    };
    look();
    return () => { on = false; const all = [...told.values()]; return all.length ? all.reduce((a, b) => (b.size > a.size || (b.size === a.size && b.ms > a.ms) ? b : a)) : null; };
  };
  // Watches what travels across the screen and which numbers change, until __rec.stop().
  window.__rec = () => {
    let from = performance.now();
    const paths = new Map(), numbers = new Map(), touched = new Set();
    const watch = new MutationObserver((all) => { for (const m of all) if (m.target.nodeType === 1) touched.add(m.target); });
    watch.observe(document.getElementById('app'), { subtree: true, attributes: true, attributeFilter: ['style', 'transform'] });
    const key = (node) => { let out = ''; for (let n = node; n && n.id !== 'app'; n = n.parentElement) out += n.tagName + [...(n.parentElement?.children ?? [])].indexOf(n) + '/'; return out; };
    const mid = (r) => ({ x: r.x + r.width / 2, y: r.y + r.height / 2 });
    let on = true;
    const look = () => {
      if (!on) return;
      const at = performance.now() - from;
      for (const node of new Set([...document.getAnimations().map((a) => a.effect?.target), ...touched])) {
        if (!node?.isConnected || node.closest('#fade, #captions, #toast')) continue;
        const r = node.getBoundingClientRect();
        if (!r.width || r.width > 180 || r.height > 180 || Number(getComputedStyle(node).opacity) < 0.1) continue;
        if (!paths.has(node)) paths.set(node, []);
        paths.get(node).push({ at, ...mid(r) });
      }
      for (const node of document.querySelectorAll('#app *')) {
        const own = [...node.childNodes].filter((n) => n.nodeType === 3).map((n) => n.textContent).join('').trim();
        const number = !own.includes(':') && own.replaceAll(',', '').match(/\\d+(\\.\\d+)?/);
        if (!number || node.closest('#captions, #toast') || !node.getClientRects().length) continue;
        const k = key(node), list = numbers.get(k) ?? numbers.set(k, []).get(k);
        if (list.at(-1)?.value !== Number(number[0])) list.push({ at, value: Number(number[0]), ...mid(node.getBoundingClientRect()) });
      }
      requestAnimationFrame(look);
    };
    look();
    window.__rec.mark = () => { from = performance.now(); paths.clear(); numbers.clear(); };
    window.__rec.stop = () => {
      on = false; watch.disconnect();
      const flights = [...paths.values()].map((p) => {
        const far = (a, b) => Math.hypot(a.x - b.x, a.y - b.y), end = p.at(-1);
        const left = p.find((q) => far(q, p[0]) > 4), landed = p.find((q) => far(q, end) < 4);
        return { far: far(p[0], end), from: left?.at ?? 0, to: landed?.at ?? 0, x: end.x, y: end.y };
      });
      return { flights, counts: [...numbers.values()].filter((l) => l.length > 1) };
    };
  };
})();`;

const phoneFor = (lab, more = {}) => lab.phone({ ...more, init: PAGE });
const press = async (p, spot, id) => { if (!(await p.run((s, i) => __press(s, i), spot, id))) throw new Error(`no ${id} at the ${spot}`); };
const click = async (p, selector) => { if (!(await p.run((s) => { const b = document.querySelector(s); b?.click(); return Boolean(b); }, selector))) throw new Error(`no button ${selector}`); };
const skip = async (p, condition) => { if (!(await p.run((c) => __skip(c), condition))) throw new Error(`never came: ${condition}`); };
const send = (p, line) => p.run((l) => fa.game.send(l), line);

// Where a box is on screen. A spec is a selector, or [place, x, y, width, height] in the room's drawing.
const boxOf = (p, specs) => p.run((specs) => {
  const rects = specs.map((spec) => {
    if (typeof spec === 'string') return document.querySelector(spec)?.getBoundingClientRect();
    const [spot, x, y, w, h] = spec, m = document.querySelector(`.spot[data-spot="${spot}"] svg[role="group"]`).getScreenCTM();
    return { x: m.a * x + m.e, y: m.d * y + m.f, width: w * m.a, height: h * m.d };
  }).filter((r) => r && r.width && r.height);
  if (!rects.length) return null;
  const x = Math.min(...rects.map((r) => r.x)), y = Math.min(...rects.map((r) => r.y));
  return { x, y, width: Math.max(...rects.map((r) => r.x + r.width)) - x, height: Math.max(...rects.map((r) => r.y + r.height)) - y };
}, specs);

// What one box did on a film: how many new pictures in a row (run), and how long until it looked as at the end.
function read(shots, box, skipped, after = 0) {
  const look = (a, b) => changed(a, b, { box, skip: skipped });
  let last = shots[0].picture, run = 0, chain = 0, before = -Infinity, first = null;
  for (const shot of shots.slice(1)) {
    if (shot.at < after) { last = shot.picture; continue; }
    if (look(last, shot.picture) < CHANGE_PX) continue;
    last = shot.picture;
    chain = shot.at - before <= GAP_MS ? chain + 1 : 1;
    before = shot.at;
    first ??= shot.at;
    run = Math.max(run, chain);
  }
  if (first === null) return { run: 0, moved: false, ms: null };
  let settled = shots.length - 1;
  while (settled > 1 && shots[settled - 1].at >= first && look(shots[settled - 1].picture, last) < box.width * box.height * 0.02) settled -= 1;
  return { run, moved: run >= MOVING, ms: Math.max(0, shots[settled].at - first) + FRAME_MS };
}

// phone.film at half the frame rate: decoding every frame makes the tour take twice as long.
async function film(p, act, ms) {
  const got = [];
  const keep = (method, params) => {
    if (method !== 'Page.screencastFrame') return;
    got.push({ at: params.metadata.timestamp * 1000, png: params.data });
    p.send('Page.screencastFrameAck', { sessionId: params.sessionId }).catch(() => {});
  };
  p.listeners.add(keep);
  await p.send('Page.startScreencast', { format: 'png', everyNthFrame: 2 });
  await sleep(100);
  const from = Date.now();
  await act?.();
  await sleep(Math.max(0, ms - (Date.now() - from)));
  await p.send('Page.stopScreencast');
  p.listeners.delete(keep);
  return got.filter((shot) => shot.at >= from).map(({ at, png }) => ({ at: Math.round(at - from), picture: readPicture(Buffer.from(png, 'base64')) }));
}

// Films an act and reads each named box. `boxes` is { name: { at: [specs], strip, after } }.
async function shoot(p, act, boxes, { ms = 600, all = false } = {}) {
  await p.run((all) => { window.__still = true; document.documentElement.classList.toggle('qm', !all); }, all);
  await p.wait(60);
  const before = await p.picture();
  const where = {};
  for (const [name, b] of Object.entries(boxes)) where[name] = await boxOf(p, b.at);
  const found = await boxOf(p, ['#goalstrip']); // its tick and its pop stick out of it
  const strip = found && { x: 0, y: 0, width: 390, height: found.y + found.height + 10 };
  let failed = null; // thrown after the film, or the camera would be left running
  const work = async () => { await p.run(() => { window.__rec?.mark?.(); window.__heard = __told(); }); await act(); };
  const shots = [{ at: -1, picture: before }, ...(await film(p, () => work().catch((error) => { failed = error; }), ms))];
  const told = await p.run(() => window.__heard?.() ?? null);
  if (failed) throw failed;
  const out = {};
  for (const [name, b] of Object.entries(boxes)) {
    // The box before and after the act, leaving out one that was in a place not yet turned to.
    const seen = [where[name], await boxOf(p, b.at)].filter((r) => r && r.x + r.width > 0 && r.x < 390);
    const x = Math.min(...seen.map((r) => r.x)), y = Math.min(...seen.map((r) => r.y));
    const both = seen.length && { x, y, width: Math.max(...seen.map((r) => r.x + r.width)) - x, height: Math.max(...seen.map((r) => r.y + r.height)) - y };
    const skip = [b.strip ? null : strip, b.less ? await boxOf(p, b.less) : null].filter(Boolean);
    out[name] = { ...(both ? read(shots, both, skip, b.after) : { run: 0, moved: false, ms: null }), told };
  }
  return out;
}

// ---- The tour: M3, M4, M6 and P3

const WHOLE = { at: ['#app'] };
const room = (spot, x, y, w, h) => ({ at: [[spot, x, y, w, h]] });
const POT = [128, 250, 124, 240], DOOR = [80, 86, 204, 414];

// What the tour does with one phone, writing into `out`.
function tools(p, out) {
  const { acts, cards, rewards, missed } = out;
  // One part of the tour. If it can't be staged, its acts stay untried and are never counted as moving.
  const part = async (name, work) => { try { await work(); } catch (error) { missed.push(`${name}: ${error.message.split('\n')[0]}`); await p.run(() => fa.game.close()).catch(() => {}); } };
  const act = async (name, work, box = WHOLE, more) => { const got = await shoot(p, work, { box, ...more?.boxes }, more); acts[name] = got.box.moved; return got; };
  const card = async (name, open, close, at = ['#app'], more = {}) => {
    const c = (cards[name] ??= {});
    if (open) c.in = (await shoot(p, open, { box: { at, strip: more.strip } }, more)).box;
    await p.wait(150);
    if (!close) return;
    if (c.in && popped(c.in)) { await close(); await p.wait(200); } // it has failed already: no need to film it leaving
    else c.out = (await shoot(p, close, { box: { at, strip: more.strip } }, more)).box;
  };
  const reward = async (name, ones, work) => {
    await p.run(() => __rec());
    const got = await work();
    const { flights, counts } = await p.run(() => __rec.stop());
    const counted = counts.filter((list) => list.length >= (ones ? 2 : 3));
    const lands = flights.filter((f) => f.far >= TRAVEL_PX && counted.some((list) => Math.hypot(f.x - list.at(-1).x, f.y - list.at(-1).y) <= NEAR_PX));
    const end = lands.length ? Math.min(...lands.map((f) => f.to)) : null;
    rewards[name] = { counted: counted.length > 0, lands: lands.length > 0, quick: end !== null && end <= REWARD_MS, windup: lands.some((f) => f.from >= WINDUP_MS) };
    return got;
  };
  return { part, act, card, reward };
}
const fetchPictures = async (p) => {
  await p.run(() => document.getElementById('app').dispatchEvent(new PointerEvent('pointerdown', { bubbles: true })));
  await p.wait(1800);
};

// The first days of one run: most of the forty acts.
async function firstDays(lab, out) {
  const { acts, cards, rewards } = out;
  const p = await phoneFor(lab);
  const { part, act, card, reward } = tools(p, out);

  await part('start', async () => {
    await act('New run / Continue', () => p.run(() => { const core = fa.core, begin = core.newGame; core.newGame = (c) => { core.newGame = begin; return begin.call(core, { ...c, seed: 7 }); }; document.querySelector('[data-act="new"]').click(); }), WHOLE, { ms: 1400 });
    await p.until(() => fa.view.phase === 'awake');
    await fetchPictures(p);
    await act('Tap a place tab / swipe', () => click(p, '#spotstrip [data-spot="door"]'), { at: ['#spots'] });
    await goTo(p, 'closet');
    const got = await act('Open closet door', () => press(p, 'closet', 'closet-door'), room('closet', 96, 34, 246, 450), { boxes: { step: { at: ['#goalstrip'], strip: true } } });
    acts['Goal step ticked'] = got.step.moved;
    await p.wait(1200);
    await act('Tap a thing that is not ready', () => press(p, 'closet', 'pot'), room('closet', ...POT));
    await act('Pick up', () => press(p, 'closet', 'soil'), { at: [['closet', 250, 260, 56, 66], '#handbar'] });
    await act('Fill pot with soil', () => press(p, 'closet', 'pot'), room('closet', 96, 200, 210, 290), { ms: 2200 });
    await press(p, 'closet', 'seeds');
    await act('Plant a seed', () => press(p, 'closet', 'pot'), room('closet', ...POT), { ms: 1400 });
    await act('Drag the lamp', async () => { const at = await p.find('.spot[data-spot="closet"] [data-thing="lamp"]'); await p.drag(at, 0, 70, 500); }, room('closet', 96, 34, 246, 300), { ms: 1200 });
    await goTo(p, 'table');
    await press(p, 'table', 'can');
    await goTo(p, 'closet');
    await act('Pour water', () => press(p, 'closet', 'pot'), room('closet', 96, 250, 210, 240), { ms: 1100 });
    await press(p, 'closet', 'pot');
    await p.run(() => fa.game.putDown(true));
    await act('Seedling comes up', () => skip(p, "v.pot.stage !== 'Seed'"), room('closet', ...POT), { ms: 1200 });
    await p.wait(1000);
    const stage = await p.run(() => fa.view.pot.stage);
    await act('New stage while watching', () => skip(p, `v.phase === 'awake' && v.pot.stage !== '${stage}'`), room('closet', 96, 34, 246, 450), { ms: 1800 });
  });

  await part('phone', async () => {
    await goTo(p, 'table');
    await act('Text arrives', () => skip(p, "v.orders.some((o) => o.status === 'Texted')"), room('table', 30, 420, 120, 90), { ms: 1200 });
    await p.wait(1000);
    const open = await act('Open the phone', () => press(p, 'table', 'phone'), { at: ['#spots'] });
    cards.phone = { in: open.box };
    await click(p, '.phone [data-act="back"]'); // to the list of texts
    const thread = await act('Open a thread', () => click(p, '.phone .notice[data-act="thread"]'), { at: ['.phone'] });
    cards['phone thread'] = { in: thread.box };
    await p.wait(500);
    await card('phone thread', null, () => click(p, '.phone [data-act="back"]'), ['.phone']);
    await click(p, '.phone .notice[data-act="thread"]');
    await p.wait(500);
    // An order keeps the price it had when you said yes, and the first customer only argues about a raised one.
    await p.run(() => { fa.game.send(`price ${fa.view.phone.priceCents + fa.core.rules.tuning.PriceStepCents}`); });
    await act('Accept / Decline', () => click(p, '.phone [data-act="accept"]'), { at: ['.phone'] });
    await click(p, '.phone [data-act="back"]');
    await click(p, '.phone [data-act="back"]'); // home
    await card('phone list of texts', () => click(p, '.phone [data-act="texts"]'), () => click(p, '.phone [data-act="back"]'), ['.phone']);
    await card('phone price page', () => click(p, '.phone [data-act="price"]'), () => click(p, '.phone [data-act="back"]'), ['.phone']);
    await click(p, '.phone [data-act="price"]');
    // Setting a price is both: the number goes up, and then it's yours.
    await act('Set price', async () => { await click(p, '.phone [data-act="more"]'); await p.wait(400); await click(p, '.phone [data-act="set"]'); }, { at: ['.phone'] }, { ms: 1000 });
    await card('phone', null, () => click(p, '.phone [data-act="down"]'), ['#spots']);
  });

  await part('scale', async () => {
    await p.run(() => { fa.game.send('stash'); fa.room.goTo('table', true); });
    await p.wait(500);
    const open = await act('Open the scale', () => press(p, 'table', 'scale'), { at: ['#spots'] });
    cards.scale = { in: open.box };
    await act('Choose size / grab', () => click(p, '.station [data-act="size"][aria-pressed="false"]'), { at: ['.station'] });
    await p.run(() => { const size = fa.view.orders.find((o) => o.status !== 'Texted')?.package ?? 'Quarter'; fa.game.send(`size ${size}`); });
    await act('Add bud / take back', () => click(p, '.station [data-act="add"]'), { at: ['.station'] });
    await p.run(() => {
      const need = fa.core.rules.packages.find((r) => r.row === fa.view.scale.size).grams;
      for (let n = 0; n < 60 && fa.view.scale.reading < need - 0.05; n += 1) { const left = need - fa.view.scale.reading; if (!fa.game.send(`add ${left > 1.6 ? 'handful' : left > 0.3 ? 'pinch' : 'crumb'}`).ok) break; }
    });
    await click(p, '.station .fills'); // the first of two presses, as with "press on and off"
    await reward('a sealed bag', true, () => act('Seal', () => click(p, '.station .fills'), { at: ['.station'] }, { ms: 1800 }));
    await card('scale', null, () => click(p, '.station [data-act="away"]'), ['#spots']);
  });

  await part('door', async () => {
    await goTo(p, 'door');
    await act('A knock', () => skip(p, 'v.door.knocking'), room('door', ...DOOR), { ms: 1100 });
    await p.wait(800);
    await act('Open the front door', () => press(p, 'door', 'door'), room('door', ...DOOR));
    await p.wait(600);
    await act('Hand over, refused', () => p.run(() => { fa.page.held = 'bag:99'; fa.game.handOver(); }), room('door', 180, 162, 104, 300));
    // This first customer argues the price: hand over the size they asked for and film the offer.
    if (await p.run(() => { const bag = fa.view.bags.find((b) => b.size === fa.view.door.caller?.package); if (bag) fa.game.pickUp(`bag:${bag.number}`); return Boolean(bag); })) {
      await p.wait(500);
      // Read on the bar it arrives in, so the caller moving behind it can't stand in for it.
      const offer = await shoot(p, () => p.run(() => fa.game.handOver()), { box: { at: ['#handbar'] } }, { ms: 900 });
      if (await p.run(() => fa.view.door.caller?.status === 'Haggling')) { acts['Haggle offer appears'] = offer.box.moved; cards['haggle card'] = { in: offer.box }; }
      await p.wait(500);
    }
    await act('Close door / turn away', () => press(p, 'door', 'door'), room('door', ...DOOR), { ms: 1100 });
  });

  await part('sale', async () => {
    await p.wait(800);
    for (let n = 0; ; n += 1) { // somebody at the door who wants a size that is bagged
      await playUntil(p, 'caller', { days: 9 });
      if (await p.run(() => fa.view.bags.some((b) => b.size === fa.view.door.caller.package))) break;
      if (n > 5) throw new Error('nobody came for a size that was bagged');
      await send(p, 'door open');
      await send(p, 'door close'); // the robot turns them away and carries on
    }
    await goTo(p, 'door');
    await p.run(() => fa.game.pickUp(`bag:${fa.view.bags.find((b) => b.size === fa.view.door.caller.package).number}`));
    await p.wait(500);
    const sale = (work) => reward('cash', false, async () => {
      const got = await act('Sale: cash', work, { at: ['#spots'] }, { ms: 1700, boxes: { receipt: { at: ['.receipt'] } } });
      if (await p.run(() => Boolean(document.querySelector('.receipt:not([hidden])')))) cards.receipt = { in: got.receipt };
      return got;
    });
    // Taken at once, or argued about first: the sale is whichever touch brings the cash.
    const argues = await p.run(() => fa.view.door.caller.askCents > fa.view.door.caller.offerCents && fa.view.door.caller.status === 'Haggling');
    if (!argues) await sale(() => p.run(() => fa.game.handOver()));
    if (await p.run(() => fa.view.door.caller?.status === 'Haggling')) await sale(() => p.run(() => fa.game.haggle('middle')));
    if (cards.receipt) await card('receipt', null, () => p.run(() => fa.room.goTo('table', true)), ['.receipt']);
  });

  await part('jar', async () => {
    await p.wait(1500);
    await goTo(p, 'door');
    await press(p, 'door', 'jar');
    await act('Count the jar', () => press(p, 'door', 'jar'), room('door', 300, 272, 66, 92));
  });

  await part('day one ends', async () => {
    await p.run(() => fa.game.close());
    await skip(p, 'v.mattress.lit');
    await goTo(p, 'bed');
    await p.wait(1500);
    let got;
    await reward('the end of the day', false, async () => {
      got = await reward('a sticker', true, () => act('End-of-day summary', () => send(p, 'sleep'), { at: ['#full'], strip: true, less: ['.new-stickers'] }, { ms: 1500, boxes: { sticker: { at: ['.new-stickers'] } } }));
    });
    cards['end of day card'] = { in: got.box };
    if (await p.run(() => Boolean(document.querySelector('.new-stickers')))) acts['New sticker'] = got.sticker.moved;
    await p.wait(500);
    let grew = false;
    const woke = await shoot(p, async () => { await click(p, '#full [data-act="wake"]'); grew = await p.until(() => Boolean(fa.page.grew?.grewCm), 1500).catch(() => false); }, { box: WHOLE, plant: { at: [['closet', ...POT]], after: 650 } }, { ms: 2400 });
    acts['Wake up'] = woke.box.moved;
    if (grew) acts['Overnight growth'] = woke.plant.moved;
  });

  await part('a night', async () => {
    await p.wait(2000);
    await goTo(p, 'bed');
    await skip(p, 'v.mattress.lit');
    await press(p, 'bed', 'mattress');
    const got = await act('Sleep', () => press(p, 'bed', 'mattress'), WHOLE, { ms: 1500 });
    cards['end of day card after sleeping'] = { in: got.box };
    await p.wait(300);
    await p.hide();
    await card('morning card', () => p.show(30), () => click(p, '#full [data-act="up"]'));
  });

  await p.close();
}

// What needs a run of its own: the harvest, the rent, the eviction and a text arriving in an open phone.
async function otherRuns(lab, out) {
  const { acts, cards } = out;
  let p = await phoneFor(lab);
  let { part, act, card, reward } = tools(p, out);
  await part('harvest', async () => {
    await newRun(p);
    for (const line of ['closet', 'soil', 'seed']) await send(p, line);
    await skip(p, "v.pot.harvest === 'ready' || v.pot.harvest === 'late'");
    await goTo(p, 'closet');
    await p.wait(1500);
    await act('Tap Harvest', () => press(p, 'closet', 'pot'), WHOLE);
    await p.until(() => fa.view.trim?.open && fa.screens.trim.state.ready);
    const snip = () => p.run(() => fa.screens.trim.el.dispatchEvent(new PointerEvent('pointerdown', { bubbles: true })));
    await act('Snip', snip, { at: ['#full'] });
    for (;;) {
      await p.until(() => fa.screens.trim.state.ready);
      if (await p.run(() => fa.screens.trim.state.cuts >= fa.screens.trim.state.total - 1)) break;
      await snip();
    }
    await reward('a harvest', false, () => act('Trim finished', snip, WHOLE, { ms: 4200 }));
    await p.until(() => !fa.view.trim?.open);
    await p.wait(1000);
    await p.run(() => fa.game.close());
    await card('harvest close-up card', () => p.run(() => fa.game.openBud(fa.view.trays.filter((t) => t.kind === 'harvest').pop().key)), () => p.run(() => fa.game.close()));
    await p.run(() => { fa.room.goTo('table', true); fa.game.open('station'); });
    await p.run(() => {
      fa.game.send('cross'); // only a strain of your own asks for a name, and this command stands in for breeding
      fa.game.send(`tray ${fa.view.trays.find((t) => t.kind === 'harvest').key}`);
      fa.game.send('size Eighth');
      for (let n = 0; n < 4; n += 1) fa.game.send('add handful');
    });
    await click(p, '.station .fills');
    const naming = await act('Name the product', () => click(p, '.station .fills'));
    if (!(await p.run(() => Boolean(fa.view.naming?.open)))) { delete acts['Name the product']; throw new Error('no naming card came'); }
    cards['naming card'] = { in: naming.box };
    await click(p, '#full [data-act="suggest"]');
    await card('naming card', null, () => click(p, '#full [data-act="done"]'));
  });
  await p.close();

  for (const [name, rent, label] of [['Rent paid', 20, 'the rent'], ['Eviction', 500, null]]) {
    p = await phoneFor(lab);
    ({ part, act, reward } = tools(p, out));
    await part(name, async () => {
      await newRun(p, { numbers: { Rent: rent } });
      await skip(p, 'v.rent.daysUntil <= 0 && v.mattress.lit');
      await goTo(p, 'bed');
      await p.wait(1500);
      const film = () => act(name, () => send(p, 'sleep'), { at: [label ? '#full .rent-line' : '#full', '#full'], strip: true }, { ms: 1500 });
      // Its card isn't one of M4's: it comes up behind the same black as the end of day card, filmed above.
      if (label) await reward(label, false, film); else await film();
    });
    await p.close();
  }

  p = await phoneFor(lab);
  ({ part, card } = tools(p, out));
  await part('a message arriving', async () => {
    await newRun(p);
    await p.run(() => fa.game.open('phone'));
    await card('message arriving', () => skip(p, 'v.phone.threads.length > 0'), null, ['.phone']);
  });
  await p.close();
}

// The cards, panels and pop-ups that any run can open on its first morning.
async function popUps(lab, out) {
  const p = await phoneFor(lab);
  const { part, act, card } = tools(p, out);
  const { cards } = out;
  await part('cards', async () => {
    await newRun(p);
    const pause = await act('Pause / resume / settings / book / note', () => click(p, '#pause-button'));
    cards['pause card'] = { in: pause.box };
    await card('pause card', null, () => click(p, '#full [data-act="resume"]'));
    await click(p, '#pause-button');
    await card('settings', () => click(p, '#full [data-act="settings"]'), () => click(p, '#full [data-act="back"]'));
    await card('sticker book', () => click(p, '#full [data-act="book"]'), () => click(p, '#full [data-act="back"]'));
    await p.run(() => fa.game.close());
    for (const name of ['sandbox', 'playtest report']) {
      await card(name, () => p.run((n) => fa.game.open(n), name === 'sandbox' ? 'sliders' : 'playtest'), () => p.run(() => fa.game.close()));
    }
    await goTo(p, 'table');
    await card("Pruitt's note", () => press(p, 'table', 'note'), () => click(p, '#overlay [data-act="back"]'));
    await card('hand bar', () => press(p, 'table', 'can'), () => p.run(() => fa.game.putDown()), ['#handbar']);
    await card('toast', () => p.run(() => fa.game.refuse('HasSoil')), null, ['#toast'], { all: true });
    await p.wait(2400);
    await card('caption', () => p.run(() => fa.game.countJar()), null, ['#captions'], { all: true });
  });

  await p.close();
}

async function walk(lab) {
  const out = { acts: {}, cards: {}, rewards: {}, missed: [] };
  await Promise.all([firstDays(lab, out), otherRuns(lab, out), popUps(lab, out)]);
  return out;
}

const tours = new WeakMap();
const tour = (lab) => tours.get(lab) ?? tours.set(lab, walk(lab)).get(lab);

// The first score's forty, in its order. The order also keeps two runs' wording the same.
const FORTY = ['New run / Continue', 'Tap a place tab / swipe', 'Open closet door', 'Pick up', 'Fill pot with soil', 'Plant a seed', 'Pour water', 'Drag the lamp',
  'Seedling comes up', 'New stage while watching', 'Overnight growth', 'Tap Harvest', 'Snip', 'Trim finished', 'Open the scale', 'Choose size / grab', 'Add bud / take back',
  'Seal', 'Name the product', 'Text arrives', 'Open the phone', 'Open a thread', 'Accept / Decline', 'Set price', 'A knock', 'Open the front door', 'Close door / turn away',
  'Hand over, refused', 'Haggle offer appears', 'Sale: cash', 'Count the jar', 'Sleep', 'End-of-day summary', 'New sticker', 'Wake up', 'Rent paid', 'Eviction',
  'Pause / resume / settings / book / note', 'Tap a thing that is not ready', 'Goal step ticked'];
const ACTS = FORTY.length;
async function M3({ lab }) {
  const { acts, missed } = await tour(lab);
  const tried = FORTY.filter((name) => name in acts), still = tried.filter((name) => !acts[name]);
  const said = `${tried.length - still.length} of ${ACTS} move${tried.length < ACTS ? ` (${tried.length} tried)` : ''}.${still.length ? ` Still: ${still.slice(0, 5).join(', ')}${still.length > 5 ? ` and ${still.length - 5} more` : ''}.` : ''}`;
  return { pass: still.length ? false : tried.length === ACTS ? true : null, said, detail: { acts, missed } };
}

// A card pops when no in-between picture was seen. Where the page says no time of its own, one that's all
// but there in the first picture pops as well, whatever twitches in a corner afterwards.
const popped = (shot) => !shot.moved || (!shot.told && shot.ms <= 2 * FRAME_MS);
// How long it took: the page's own time where it has one, because the end of an eased movement is too
// small to see on a film. Else what the film shows.
const took = (shot) => shot.told?.ms ?? shot.ms;
async function M4({ lab }) {
  const { cards, missed } = await tour(lab);
  const fault = ({ in: a, out: b }) => {
    const give = (shot) => (shot.told ? 0 : FRAME_MS);
    if (a && popped(a)) return 'cuts in';
    if (a && took(a) > MOST_MS + give(a)) return `takes ${took(a)} ms`;
    if (a && (took(a) < ARRIVE[0] - give(a) || took(a) > ARRIVE[1] + give(a))) return `arrives in ${took(a)} ms`;
    if (a?.told && !a.told.eased) return 'moves without easing';
    if (b && popped(b)) return 'cuts out';
    // Into a night the whole screen goes black, which may take as long as a card's way in.
    if (b && took(b) > (b.told?.what === 'fade' || !a ? ARRIVE[1] : took(a))) return `leaves in ${took(b)} ms`;
    return '';
  };
  const order = ['pause card', 'phone', 'scale', 'settings', 'haggle card', 'sticker book'], rank = (name) => (order.indexOf(name) + 1 || order.length + 1);
  const list = Object.entries(cards).filter(([, c]) => c.in || c.out).map(([name, c]) => [name, fault(c)]).sort((a, b) => rank(a[0]) - rank(b[0]) || a[0].localeCompare(b[0]));
  const bad = list.filter(([, f]) => f), cut = bad.filter(([, f]) => f === 'cuts in'), slow = bad.filter(([, f]) => f.startsWith('takes'));
  const said = bad.length
    ? `${list.length - bad.length} of ${list.length} cards, pages and messages arrive right.${cut.length ? ` ${cut.length} cut in (${cut.slice(0, 3).map(([n]) => n).join(', ')}).` : ''}${slow.length ? ` Over ${MOST_MS} ms: ${slow[0][0]}.` : ''}${cut.length || slow.length ? '' : ` Such as ${bad[0][0]}: ${bad[0][1]}.`}`
    : `${list.length} cards, pages and messages watched: each comes in ${ARRIVE.join(' to ')} ms, eased, and leaves no slower.`;
  // Without the page's own word on its easing, a film can't tell it in so short a movement.
  const sure = list.every(([name]) => cards[name].in?.told || !cards[name].in) && !missed.length;
  return { pass: bad.length ? false : sure ? true : null, said, detail: { list, cards, missed } };
}

const REWARDS = 6;
function rewardLine(rewards, keys, good) {
  const names = ['cash', 'a sealed bag', 'a harvest', 'a sticker', 'the rent', 'the end of the day'].filter((name) => name in rewards), ok = names.filter((n) => keys.every((k) => rewards[n][k]));
  return { ok, names, said: `${ok.length} of ${REWARDS} ${good}${ok.length ? `: ${ok.join(', ')}` : ''}.${names.length > ok.length ? ` Not: ${names.filter((n) => !ok.includes(n)).join(', ')}.` : ''}` };
}
async function M6({ lab }) {
  const { rewards } = await tour(lab);
  const { ok, names, said } = rewardLine(rewards, ['windup', 'lands', 'counted', 'quick'], 'rewards wind up, fly to a counter and land inside 1 s');
  return { pass: ok.length < names.length ? false : names.length === REWARDS ? true : null, said, detail: rewards };
}
async function P3({ lab }) {
  const { rewards } = await tour(lab);
  const { ok, names, said } = rewardLine(rewards, ['lands', 'counted'], 'rewards are seen landing where a number counts up');
  return { pass: ok.length < names.length ? false : names.length === REWARDS ? true : null, said, detail: rewards };
}

// ---- M1 and M2: does anything move by itself

async function M1({ lab }) {
  // The same run on four phones at once, one facing each place.
  const look = async (spot) => {
    const p = await lab.phone();
    await newRun(p);
    await playUntil(p, 'seedling');
    const day = await p.run(() => fa.view.clock.window);
    await p.run(() => { fa.game.close(); const s = document.createElement('style'); s.textContent = '.chips, .glow, #captions, #toast, #goalstrip, #pause-button, [data-part="clock"], [data-part="phone"] text { visibility: hidden !important }'; document.head.append(s); });
    await goTo(p, spot);
    await p.wait(1500);
    const box = (await p.find('#spots')).box, pictures = [await p.picture()];
    for (let i = 0; i < 2; i += 1) { await p.wait(1930); pictures.push(await p.picture()); }
    await p.close();
    return [spot, pictures.slice(1).map((picture, i) => changed(pictures[i], picture, { box })), day];
  };
  const looks = await Promise.all(['door', 'table', 'closet', 'bed'].map(look));
  const got = Object.fromEntries(looks.map(([spot, px]) => [spot, px])), day = looks[0][2];
  const still = Object.keys(got).filter((spot) => Math.min(...got[spot]) < M1_PX);
  const said = `Changed px 2 s apart, least to most: ${Object.entries(got).map(([s, n]) => `${s} ${Math.min(...n)} to ${Math.max(...n)}`).join(', ')}. Needs ${M1_PX} every time.`;
  return { pass: day !== 'day' ? null : still.length === 0, said, detail: { got, day } };
}

async function M2({ lab }) {
  const p = await lab.phone();
  await newRun(p);
  await playUntil(p, 'caller');
  await goTo(p, 'door');
  await p.run(() => { const s = document.createElement('style'); s.textContent = '.chips, .glow, #captions, #toast, .hallway-flicker { visibility: hidden !important }'; document.head.append(s); }); // the hall's lamp flickers whoever stands there
  // Everybody who can stand there, one after another in the same doorway.
  const { names: callers, stand } = await atTheDoor(p);
  const box = await boxOf(p, [['door', ...DOOR]]);
  const longest = async (ms) => {
    const start = await p.picture(), shots = await film(p, null, ms);
    let last = start, at = 0, worst = 0;
    for (const shot of shots) if (changed(last, shot.picture, { box, by: 8 }) >= 4) { worst = Math.max(worst, shot.at - at); at = shot.at; last = shot.picture; }
    return Math.max(worst, ms - at);
  };
  const stills = {}, unseen = [];
  for (const name of callers) {
    await stand(''); // the one before goes first
    await p.wait(3000);
    const empty = await p.picture();
    await stand(name);
    await p.wait(3500); // their pictures are fetched, and they walk up
    if (changed(empty, await p.picture(), { box, by: 8 }) >= M2_SOMEBODY_PX) stills[name] = await longest(M2_FILM_MS); else unseen.push(name);
  }
  await p.close();
  if (!Object.keys(stills).length) throw new Error('nobody could be stood in the doorway');
  const worst = Math.max(...Object.values(stills)), frozen = Object.keys(stills).filter((n) => stills[n] > M2_MS);
  const said = frozen.length
    ? `${frozen.length} of ${callers.length} callers (${frozen.join(', ')}) stayed frozen in the doorway for ${(worst / 1000).toFixed(0)} s of film. The line asks for a breath, blink or shift every ${M2_MS / 1000} s.`
    : `${Object.keys(stills).join(', ')} never stand still in the doorway for more than ${(worst / 1000).toFixed(1)} s, against ${M2_MS / 1000}.${unseen.length ? ` Not seen there: ${unseen.join(', ')}.` : ''}`;
  if (!frozen.length && unseen.length) return { pass: null, said, detail: { stills, unseen } };
  return { pass: worst <= M2_MS, said, detail: { stills, unseen } };
}

// ---- M5: a tap during a movement

// Taps `selector` and gives the ms from the finger lifting until `done` is true in the page, or null.
async function land(p, selector, done) {
  const at = await p.find(selector);
  if (!at) return null;
  await p.run((done) => {
    window.__landed = null;
    window.__watch?.disconnect(); // the last tap's watcher must not answer for this one
    const test = new Function('return ' + done);
    let up = null;
    addEventListener('pointerup', () => { up = performance.now(); }, { capture: true, once: true });
    window.__watch = new MutationObserver(() => { if (up !== null && window.__landed === null && test()) window.__landed = performance.now() - up; });
    window.__watch.observe(document.getElementById('app'), { subtree: true, attributes: true, childList: true });
  }, done);
  await p.tap(at, 20);
  await p.wait(450);
  return p.run(() => window.__landed);
}

async function M5({ lab }) {
  const took = {};
  const on = (screen) => `document.getElementById('app').dataset.screen === '${screen}'`;
  let p = await lab.phone();
  await newRun(p);
  await p.tap('#spotstrip [data-spot="door"]');
  await p.wait(60);
  took.turning = await land(p, '#spotstrip [data-spot="bed"]', `document.querySelector('#spotstrip [data-spot="bed"]').hasAttribute('aria-current')`);
  await goTo(p, 'closet');
  await p.tap('#pause-button');
  took['card arriving'] = await land(p, '#full [data-act="resume"]', on(''));
  await playUntil(p, 'caller');
  await goTo(p, 'door');
  await p.run(() => { fa.game.pickUp(`bag:${fa.view.bags.find((b) => b.size === fa.view.door.caller.package).number}`); fa.game.handOver(); if (fa.view.door.caller?.status === 'Haggling') fa.game.haggle('middle'); });
  await p.wait(450);
  took['cash flight'] = await land(p, '#pause-button', on('pause'));
  await p.close();

  p = await lab.phone();
  await newRun(p);
  await playUntil(p, 'accepted');
  await p.run(() => {
    fa.game.send('stash'); fa.room.goTo('table', true); fa.game.open('station');
    fa.game.send('tray ' + fa.view.trays.find((t) => t.where === 'table').key);
    for (let n = 0; n < 3; n += 1) fa.game.send('add handful');
    fa.game.send('seal');
  });
  await p.wait(350);
  took.stamp = await land(p, '.station [data-act="away"]', on(''));
  // The fade to black around a night: first while it darkens, then while the morning comes up.
  const night = async (wait) => {
    await p.run(() => fa.game.close());
    await p.run(() => { for (let i = 0; i < 20000 && fa.view.phase === 'awake' && !fa.view.mattress.lit; i += 1) fa.take(fa.core.tick(250)); fa.room.goTo('bed', true); });
    await p.wait(500);
    await p.run(() => { fa.game.sleep(); });
    await p.wait(wait);
  };
  await night(60);
  took['fade to black'] = await land(p, '#spotstrip [data-spot="table"]', `document.querySelector('#spotstrip [data-spot="table"]').hasAttribute('aria-current')`);
  await p.wait(500);
  await p.run(() => { fa.game.send('wake'); });
  await night(380);
  took['fade back in'] = await land(p, '#full [data-act="wake"]', `document.getElementById('fade').classList.contains('dark')`);
  await p.close();

  const late = Object.entries(took).filter(([, ms]) => ms === null || ms > LAND_MS);
  const good = Object.keys(took).length - late.length;
  const said = late.length
    ? `${good} of ${Object.keys(took).length} movements take a tap inside ${LAND_MS} ms. ${late.map(([name, ms]) => (ms === null ? `A tap during the ${name} is thrown away` : `During the ${name} it took ${Math.round(ms)} ms`)).join('. ')}.`
    : `A tap landed inside ${Math.ceil(Math.max(...Object.values(took)))} ms while turning, during a card, the cash, the stamp and both halves of a fade.`;
  return { pass: late.length === 0, said, detail: took };
}

// ---- T1: everything looks pressed

// What can be pressed right now: [{ key, name, x, y, box }], with a point that really hits it.
// A drop-down list isn't here: the phone itself answers that touch, with a picker of its own.
const PRESSABLE = () => [...document.querySelectorAll('button, .spot .hots [data-thing]')].flatMap((node) => {
  if (node.disabled || node.getAttribute('aria-disabled') === 'true' || node.closest('[inert]')) return [];
  const r = (node.querySelector('rect.hit') ?? node).getBoundingClientRect();
  const x0 = Math.max(0, r.x), x1 = Math.min(innerWidth, r.right), y0 = Math.max(0, r.y), y1 = Math.min(innerHeight, r.bottom);
  if (x1 - x0 < 8 || y1 - y0 < 8 || getComputedStyle(node).visibility === 'hidden') return [];
  for (const [fx, fy] of [[0.5, 0.5], [0.5, 0.8], [0.5, 0.2], [0.25, 0.5], [0.75, 0.5]]) {
    const x = x0 + (x1 - x0) * fx, y = y0 + (y1 - y0) * fy, hit = document.elementFromPoint(x, y);
    const mine = node.contains(hit); // for a thing in a room: on the thing itself, not on the words over it
    if (!mine) continue;
    const spot = node.closest('.spot')?.dataset.spot, screen = document.getElementById('app').dataset.screen || 'room';
    const looks = ['primary', 'quiet', 'small', 'wide', 'step', 'app', 'notice'].filter((c) => node.classList.contains(c)).join(' ');
    const kind = node.dataset.thing ? `${spot} ${node.dataset.thing.replace(/-.*\d+$/, '')}`
      : node.closest('#spotstrip') ? `tab ${node.dataset.spot}` : node.id || node.classList.contains('goal-line') ? (node.id || 'goal line')
        : `${screen} ${node.dataset.act ?? ''} ${looks}`;
    const name = node.dataset.thing ? node.getAttribute('aria-label').split('.')[0]
      : node.closest('#spotstrip') ? `${node.textContent.trim()} tab` : (node.textContent.trim() || node.getAttribute('aria-label') || node.className).slice(0, 24);
    return [{ key: kind, name, x, y, box: { x: x0, y: y0, width: x1 - x0, height: y1 - y0 } }];
  }
  return [];
});

async function T1({ lab }) {
  const missed = [];
  // One part of the game on a phone of its own, so that the parts can run at once.
  const part = async (name, work) => {
    const seen = new Map(), p = await phoneFor(lab);
    // A pretend finger never sets the browser's "being pressed" style here, as a real one does, so it
    // is switched on for what the finger is on and everything around that.
    const force = async (spot, on) => {
      const { result } = await p.send('Runtime.evaluate', { expression: `(() => { const out = []; for (let n = document.elementFromPoint(${spot.x}, ${spot.y}); n; n = n.parentElement) out.push(n); return out; })()` });
      const { result: list } = await p.send('Runtime.getProperties', { objectId: result.objectId, ownProperties: true });
      await p.send('DOM.getDocument', {});
      const ids = [];
      for (const item of list.filter((l) => /^\d+$/.test(l.name))) ids.push((await p.send('DOM.requestNode', { objectId: item.value.objectId })).nodeId);
      for (const nodeId of on) await p.send('CSS.forcePseudoState', { nodeId, forcedPseudoClasses: [] });
      return ids;
    };
    const sweep = async () => {
      await p.run(() => { window.__still = true; });
      await p.wait(250);
      for (const thing of await p.run(PRESSABLE)) {
        if (seen.has(thing.key)) continue;
        const ids = await force(thing, []);
        const clip = async () => readPicture(Buffer.from((await p.send('Page.captureScreenshot', { format: 'png', clip: { ...thing.box, scale: 1 } })).data, 'base64'));
        const before = await clip();
        const down = Date.now();
        await p.touch('touchStart', [thing]);
        for (const nodeId of ids) await p.send('CSS.forcePseudoState', { nodeId, forcedPseudoClasses: ['active'] });
        await sleep(Math.max(0, 70 - (Date.now() - down)));
        const during = await clip();
        await p.touch('touchCancel');
        for (const nodeId of ids) await p.send('CSS.forcePseudoState', { nodeId, forcedPseudoClasses: [] });
        seen.set(thing.key, { name: thing.name, share: changed(before, during) / (before.width * before.height) });
        await p.wait(60);
      }
    };
    const open = async (name) => { await p.run((n) => { fa.game.close(); fa.game.open(n); }, name); await sweep(); };
    const places = async () => { for (const spot of ['closet', 'table', 'door', 'bed']) { await goTo(p, spot); await sweep(); } };
    await p.send('DOM.enable');
    await p.send('CSS.enable');
    await p.run(() => { const s = document.createElement('style'); s.textContent = '#captions, #toast { display: none !important }'; document.head.append(s); });
    try { await fetchPictures(p); await work({ p, sweep, open, places }); } catch (error) { missed.push(`${name}: ${error.message.split('\n')[0]}`); }
    await p.close();
    return seen;
  };
  const found = await Promise.all([
    part('menus', async ({ p, sweep, open, places }) => {
      await sweep();
      await open('settings');
      for (const tab of ['Sound', 'Captions']) { await click(p, `.tabs [data-value="${tab}"]`); await sweep(); }
      await open('sliders');
      await newRun(p);
      await places();
      await press(p, 'closet', 'closet-door');
      await goTo(p, 'closet');
      await sweep();
      await p.run(() => fa.game.pickUp('can'));
      await sweep();
      await p.run(() => fa.game.putDown(true));
      for (const name of ['pause', 'book', 'playtest']) await open(name);
      await goTo(p, 'table');
      await open('note');
      await p.run(() => fa.game.close());
    }),
    part('phone and scale', async ({ p, sweep, open, places }) => {
      await newRun(p);
      await playUntil(p, 'text');
      await goTo(p, 'table');
      await open('phone');
      for (const act of ['back', 'back', 'price']) { await click(p, `.phone [data-act="${act}"]`); await sweep(); }
      await p.run(() => fa.game.close());
      await playUntil(p, 'accepted');
      await p.run(() => fa.game.send('stash'));
      await goTo(p, 'table');
      await open('station');
      await p.run(() => fa.game.close());
      await playUntil(p, 'caller');
      await goTo(p, 'door');
      await sweep();
      await p.run(() => { fa.game.pickUp(`bag:${fa.view.bags[0].number}`); });
      await sweep();
      await p.run(() => fa.game.handOver());
      await p.wait(600);
      await sweep();
      await playUntil(p, 'summary');
      await sweep();
      await p.hide();
      await p.show(30);
      await sweep();
    }),
    part('harvest', async ({ p, sweep, open, places }) => {
      await newRun(p);
      await playUntil(p, 'trim');
      await sweep();
      await p.run(() => { for (let i = 0; i < 60; i += 1) fa.take(fa.core.tick(250)); fa.game.send('trim 8 8'); fa.game.harvested(); });
      await sweep();
      await p.run(() => {
        fa.game.close(); fa.room.goTo('table', true); fa.game.open('station');
        for (const line of ['cross', 'tray ' + fa.view.trays.find((t) => t.kind === 'harvest').key, 'size Eighth', 'add handful', 'add handful', 'seal']) fa.game.send(line);
      });
      await sweep();
      if (!(await p.run(() => Boolean(fa.view.naming?.open)))) throw new Error('no naming card came');
    }),
    part('eviction', async ({ p, sweep, open, places }) => {
      await newRun(p, { numbers: { Rent: 500 } });
      await skip(p, "v.phase === 'summary' && v.rent.daysUntil <= 0");
      await send(p, 'wake');
      await p.wait(800);
      await sweep();
    }),
  ]);
  const seen = new Map();
  for (const map of found) for (const [key, thing] of map) if (!seen.has(key)) seen.set(key, thing);
  const all = [...seen.values()], flat = all.filter((t) => t.share < PRESS_SHARE);
  const rooms = [...seen].filter(([key, t]) => /^(door|table|closet|bed) /.test(key) && t.share < PRESS_SHARE).length;
  // One of a kind for the examples, the things a player touches most first.
  const worst = ['closet ', 'tab ', 'pause', 'table ', 'door '].map((start) => [...seen].find(([key, t]) => key.startsWith(start) && t.share < PRESS_SHARE)?.[1]).filter(Boolean);
  const said = flat.length
    ? `${all.length - flat.length} of ${all.length} things look pressed. No clear change on ${[rooms && `${rooms} things in the rooms`, flat.length > rooms && `${flat.length - rooms} buttons`].filter(Boolean).join(' and ')}, such as ${(worst.length ? worst : flat).slice(0, 4).map((t) => t.name).join(', ')}.`
    : `All ${all.length} things tried change at least a tenth of their points within 100 ms.`;
  return { pass: flat.length ? false : missed.length ? null : true, said, detail: { seen: [...seen], missed } };
}

// ---- T5: the buzz

async function T5({ lab }) {
  // A phone that can't buzz.
  let p = await lab.phone({ init: "Object.defineProperty(Navigator.prototype, 'vibrate', { value: undefined, configurable: true });" });
  await click(p, '[data-act="settings"]');
  const offered = await p.run(() => [...document.querySelectorAll('.set-row strong')].some((s) => /vibrat|buzz/i.test(s.textContent)));
  await p.close();
  // And one that can: what it buzzes for a touch, a thing done, a slip and a no.
  p = await lab.phone({ init: 'window.__buzz = []; navigator.vibrate = (pattern) => { __buzz.push([pattern].flat()); return true; };' });
  await newRun(p);
  const buzz = async (work) => { await p.run(() => { __buzz.length = 0; }); await work(); await p.wait(500); return p.run(() => __buzz.map((b) => b.join('-')).at(-1) ?? 'nothing'); };
  await p.run(() => fa.game.openCloset());
  await p.wait(900);
  const got = {};
  got.touch = await buzz(() => p.run(() => fa.game.pickUp('soil')));
  await p.run(() => fa.game.putDown(true));
  got.no = await buzz(async () => { await goTo(p, 'closet'); await p.tap('.spot[data-spot="closet"] [data-thing="pot"]'); });
  await playUntil(p, 'accepted');
  await p.run(() => {
    fa.game.send('stash'); fa.room.goTo('table', true); fa.game.open('station');
    fa.game.send('tray ' + fa.view.trays.find((t) => t.where === 'table').key);
    for (let n = 0; n < 3; n += 1) fa.game.send('add handful');
  });
  await p.wait(900);
  got.done = await buzz(() => p.run(() => { fa.game.send('seal'); }));
  // A slip: the blades left to run past the mark, so the bud is nicked.
  await playUntil(p, 'trim');
  await p.until(() => fa.screens.trim.state.ready);
  got.careful = await buzz(async () => {
    await p.run(() => new Promise((done) => { const cut = () => { const s = fa.screens.trim.state; if (s.ready && s.share > s.to + 0.03) { fa.screens.trim.el.dispatchEvent(new PointerEvent('pointerdown', { bubbles: true })); done(); } else requestAnimationFrame(cut); }; cut(); }));
  });
  await p.close();
  const faults = [];
  if (offered) faults.push('The Vibration switch shows on a phone that cannot buzz');
  if (got.touch === 'nothing' || got.touch.split('-').reduce((a, b) => a + Number(b), 0) > TOUCH_BUZZ_MS) faults.push(`A touch gives ${got.touch}, not a short buzz`);
  if (got.no === 'nothing') faults.push('A no gives no buzz');
  for (const kind of ['done', 'careful', 'no']) if (got[kind] !== 'nothing' && got[kind] === got.touch) faults.push(`"${kind}" buzzes the same as a touch`);
  if (got.done === 'nothing' || got.careful === 'nothing') faults.push(`${got.done === 'nothing' ? 'Done' : 'A slip'} gives no buzz`);
  const said = faults.length ? `${faults.join('. ')}.` : `Touch ${got.touch}, done ${got.done}, careful ${got.careful}, no ${got.no} (ms). Hidden without a buzzer. Whether they feel right needs a hand.`;
  return { pass: faults.length ? false : null, said, detail: { offered, got } };
}

export const measures = { M1, M2, M3, M4, M5, M6, P3, T1, T5 };
