// What answers a touch: whatever you press gives way under the finger and comes back when you let
// go, a thing you can't use yet shakes its head, and cards, pages and messages slide in and out
// instead of being there from one moment to the next (docs/browser/mobile-quality.md, lines T1 and M4).
//
// Nothing here is a rule of the game, and no other file has to know about it. It listens to the
// page's own touches and watches the places where cards and messages appear. What moves does so by
// `translate`, `scale` and opacity alone, so a phone's graphics chip can do it, and it never holds
// up a tap: a card on its way in already works, and one on its way out lets every tap through.
//
// The movements that belong to one thing alone, such as a leaf falling at a snip, are in moments.js.
//
// It is fetched at the first touch (juice.js), so the title screen doesn't wait for it. How a place
// moves is in docs/look/visual-style.md, "How things move". With camera movement on Reduced, a press
// still lights up and nothing moves.
//
// A new place needs nothing for the light under the finger. To let a picture in it give way as
// well, put data-touch="<the id of the thing>" on the box that holds the picture.

import { inFront, startMoments } from './moments.js';
import { calm, styles } from './stage.js';

export const PRESS = { downMs: 70, leastMs: 70, backMs: 170, givePx: 5, sinkPx: 2.5 };
export const ARRIVE_MS = 260;
export const LEAVE_MS = 150; // motion.css has the same number for the panels

const EASE = 'cubic-bezier(0.2, 0.8, 0.2, 1)';     // cards and screens: quick, then calm
const HEAVY = 'cubic-bezier(0.45, 0, 0.3, 1)';     // the room
const SPRINGY = 'cubic-bezier(0.3, 1.9, 0.5, 1)';  // the closet, under its lamp

const byId = (id) => document.getElementById(id);

// ---- What can be worked out without a page (motion.test.mjs plays these)

// The two ends of a button give way by the same few pixels, so a wide one doesn't leap and a small one still shows it.
export const pressScale = (wide, high) => Math.max(0.9, 1 - (2 * PRESS.givePx) / Math.max(wide, high, 1));

const DEPTH = { home: 0, texts: 1, price: 1, thread: 2 };

// What is new on the phone, between two looks at it: { page, title, notice, bubbles, open, price }.
// `open` says of every order on the page whether it still waits for an answer.
export function phoneNews(before, now) {
  if (before.page !== now.page) return { kind: 'page', back: DEPTH[now.page] < DEPTH[before.page] };
  if (before.title !== now.title) return { kind: 'page', back: false };
  if (now.bubbles > before.bubbles) return { kind: 'text', count: now.bubbles - before.bubbles };
  const answered = now.open.findIndex((waits, i) => before.open[i] && !waits);
  if (answered >= 0) return { kind: 'answered', order: answered };
  if (now.price !== before.price) return { kind: 'price' };
  if (now.notice !== before.notice) return { kind: 'notice' };
  return { kind: '' };
}

// The pictures of a thing in the room, for the places that don't say so themselves with data-touch.
// The first list is for a rendered place, the second for a drawn one. A thing that isn't here only
// lights up: a door doesn't sink into the floor.
export const PICTURES_OF = {
  pot: ['.pot, .plant-spot', 'pot plant'],
  lamp: ['.lamp', 'lamp'],
  soil: ['.kit.soil-bag', ''],
  seeds: ['.kit.seeds', ''],
  stash: ['.kit.jar', ''],
  can: ['.kit.can', 'can'],
  phone: ['', 'phone'],
  scale: ['', 'scale'],
  jar: ['', 'jar'],
};

// Who shakes their head when the game says no to a tap on a thing that looked ready, such as handing
// over a bag that is too light: the caller, and the bag that stays in your hand.
const SAYS_NO = { gap: '.stage:not([hidden]) .caller-neck, [data-part="caller"]' };

// ---- Moving things

// Behind the black of a new day nobody sees anything move.
const dark = () => Number(getComputedStyle(byId('fade')).opacity) > 0.5;

const moves = (node, frames, ms, easing = EASE, fill = 'none') => (node && node.animate ? node.animate(frames, { duration: ms, easing, fill }) : null);

// From a little way off and unseen, to wherever it belongs.
function arrive(node, { x = 0, y = 12, ms = ARRIVE_MS, from = 0 } = {}) {
  if (node && !calm() && !dark()) moves(node, [{ opacity: from, translate: `${x}px ${y}px`, offset: 0 }], ms);
}

// Something the page has already let go of fades where it stood. `box` is where that was, inside #app or
// inside `into`. It lies in a wrapper that is inert: a hold that was going on in it stops (wireHold in
// dom.js looks for that), no tap or key reaches it, and what the game shows again simply moves out of it.
function fadeAway(node, box, { y = 0, layer = 'auto', into = byId('app') } = {}) {
  if (!node || !box || calm() || dark()) return;
  const ghost = document.createElement('div');
  ghost.className = 'leaving';
  ghost.setAttribute('aria-hidden', 'true');
  ghost.setAttribute('inert', '');
  ghost.style.cssText = `left:${box.left}px;top:${box.top}px;width:${box.width}px;height:${box.height}px;z-index:${layer}`;
  ghost.appendChild(node);
  into.appendChild(ghost);
  scrollBack(node);
  moves(ghost, [{ opacity: 1 }, { opacity: 0, translate: `0 ${y}px` }], LEAVE_MS, 'ease-in', 'forwards');
  setTimeout(() => ghost.remove(), LEAVE_MS);
}

// How far things were scrolled at the last touch: a browser forgets it when the game takes a screen away.
let scrolled = [];
const SCROLLS = '.screen-body, .phone-page';
function rememberScroll() {
  scrolled = [...document.querySelectorAll('#overlay, #full')].flatMap((host) => [...host.querySelectorAll(SCROLLS)])
    .filter((node) => node.scrollTop > 0).map((node) => [node, node.scrollTop]);
}
function scrollBack(screen) {
  for (const [node, top] of scrolled) if (screen.contains(node)) node.scrollTop = top;
}

function boxOf(node) {
  const app = byId('app').getBoundingClientRect();
  const box = node.getBoundingClientRect();
  return { left: box.left - app.left, top: box.top - app.top, width: box.width, height: box.height };
}

// ---- Pressing

const PRESSABLE = 'button, [role="button"], [data-thing], input[type="range"]';
const presses = new Map(); // a finger, or the keyboard -> what it has hold of
let moments = null;       // the movements of single things (moments.js)
let refusedAt = 0;        // when the game last said no in a message

// The light that lies over a thing in the room while a finger is on it.
function light(section, box, kind) {
  const place = section.getBoundingClientRect();
  const node = document.createElement('i');
  node.className = `touch-light ${kind}`;
  node.style.cssText = `left:${box.left - place.left}px;top:${box.top - place.top}px;width:${box.width}px;height:${box.height}px`;
  section.appendChild(node);
  return node;
}

function picturesOf(section, id) {
  const own = section.querySelectorAll(`[data-touch="${CSS.escape(id)}"]`);
  // With several pots each has an id of its own (closet.js), and its pictures a wrapper of their own.
  const pot = /^pot-(Pot\d)$/.exec(id);
  const kind = pot ? 'pot' : id;
  if (own.length || !PICTURES_OF[kind]) return [...own];
  const [rendered, drawn] = PICTURES_OF[kind];
  const stage = section.querySelector('.stage:not([hidden])');
  const within = (pot && stage?.querySelector(`.pot-unit[data-pot="${pot[1]}"]`)) || stage;
  if (stage) return rendered ? [...within.querySelectorAll(rendered)] : [];
  return drawn.split(' ').filter(Boolean).flatMap((part) => [...section.querySelectorAll(`[data-part="${part}"]`)]);
}

// The words that lie inside a touch area. room.js draws them anew whenever something changes.
function wordsIn(section, area) {
  if (!area) return null;
  const { left, right, top, bottom } = area.getBoundingClientRect();
  return [...section.querySelectorAll('.chip')].find((chip) => {
    const box = chip.getBoundingClientRect();
    const [x, y] = [box.left + box.width / 2, box.top + box.height / 2];
    return x >= left && x <= right && y >= top && y <= bottom;
  }) || null;
}

function pressThing(node, press) {
  const section = node.closest('.spot');
  const id = node.dataset.thing;
  const hot = section.querySelector(`.hot[data-thing="${CSS.escape(id)}"]`);
  const word = () => section.querySelector(`.word[data-thing="${CSS.escape(id)}"]:not(.off)`);
  const words = wordsIn(section, word());
  press.refused = Boolean(hot) && hot.getAttribute('aria-disabled') === 'true';
  press.warm = section.dataset.spot === 'closet' && id !== 'closet-door';
  press.lights = [];
  // The lamp is dragged about, and its light can't be left behind on the wall.
  if (hot && !/^lamp2?$/.test(id)) press.lights.push(light(section, hot.firstElementChild.getBoundingClientRect(), press.warm ? 'warm' : ''));
  if (words) press.lights.push(light(section, words.getBoundingClientRect(), 'on-words'));
  press.pictures = picturesOf(section, id);
  if (!calm()) press.held = press.pictures.map((one) => moves(one, [{ translate: '0 0' }, { translate: `0 ${PRESS.sinkPx}px` }], PRESS.downMs, 'ease-out', 'forwards'));
  press.words = () => wordsIn(section, word());
  if (!press.refused) press.endHold = moments.hold(id, section, press.pictures);
}

function pressButton(node, press) {
  press.refused = node.getAttribute('aria-disabled') === 'true';
  press.data = JSON.stringify(node.dataset);
  // The screens draw their buttons anew when something changes. So that the new one can come back up
  // in its place, remember what it stood in, up to its own screen and no further.
  press.homes = [];
  for (let home = node.parentElement; home && !['overlay', 'full', 'room', 'app'].includes(home.id); home = home.parentElement) press.homes.push(home);
  node.classList.add('pressed');
  // A button that fills while it's held shows the hold itself, and the tray and the pan have no edges.
  if (calm() || node.type === 'range' || node.classList.contains('zone') || node.classList.contains('fills')) return;
  node.classList.add('gives'); // the finger is still on it where it gave way (motion.css)
  press.scale = pressScale(node.offsetWidth, node.offsetHeight);
  press.held = [moves(node, [{ scale: 1 }, { scale: press.scale }], PRESS.downMs, 'ease-out', 'forwards')];
}

function press(key, target) {
  const node = target && target.closest ? target.closest(PRESSABLE) : null;
  if (!node || node.disabled) return;
  letGo(key, true);
  const one = { node, since: performance.now(), held: [] };
  presses.set(key, one);
  if (node.dataset.thing && node.closest('.spot')) pressThing(node, one);
  else pressButton(node, one);
}

// The button that was pressed, or the one that has been drawn in its place.
function buttonNow({ node, homes, data }) {
  if (node.isConnected) return node;
  const home = homes.find((one) => one.isConnected);
  return (home && data !== '{}' && [...home.querySelectorAll('button')].find((one) => JSON.stringify(one.dataset) === data)) || null;
}

const NO = [0, -5, 4, -3, 2, 0].map((x) => ({ translate: `${x}px 0` }));

function comeBack(one, cancelled) {
  const refused = one.refused || (one.pictures && refusedAt >= one.since);
  const says = refused && !cancelled && !calm() ? 'no' : '';
  for (const node of one.lights || []) {
    const gone = moves(node, [{ opacity: 1 }, { opacity: 0 }], PRESS.backMs, 'ease-out', 'forwards');
    if (gone) gone.onfinish = () => node.remove();
    else node.remove();
  }
  for (const held of one.held) if (held) held.cancel();
  // A quick second tap has it already: it is down again, and stays so.
  if ([...presses.values()].some((other) => other.node === one.node)) return;
  if (one.pictures) {
    if (says) {
      const who = SAYS_NO[one.node.dataset.thing];
      const others = who && !one.refused ? [...document.querySelectorAll(who), document.querySelector('#handbar .held')] : [];
      for (const node of [...one.pictures, ...others, one.words()]) moves(node, NO, 260, 'linear');
    }
    else if (one.held.length) for (const node of one.pictures) moves(node, [{ translate: `0 ${PRESS.sinkPx}px` }, { translate: '0 0' }], one.warm ? 320 : 240, one.warm ? SPRINGY : HEAVY);
    return;
  }
  one.node.classList.remove('pressed', 'gives');
  const node = buttonNow(one);
  if (!node) return;
  node.classList.remove('pressed');
  if (says) moves(node, NO, 260, 'linear');
  else if (one.scale) moves(node, [{ scale: one.scale }, { scale: 1 }], PRESS.backMs);
}

// A finger lifts, and the browser's click comes right after: the game has answered by the next frame.
// A tap can be over before the screen has shown it, so what was pressed stays down for a moment at least.
function letGo(key, cancelled) {
  const one = presses.get(key);
  if (!one) return;
  presses.delete(key);
  if (one.endHold) one.endHold();
  if (cancelled) { comeBack(one, true); return; }
  requestAnimationFrame(() => {
    const node = one.data && buttonNow(one);
    if (node && node !== one.node) {
      node.classList.add('pressed');
      if (one.scale) one.held = [moves(node, [{ scale: one.scale }, { scale: one.scale }], PRESS.leastMs, 'linear', 'forwards')];
    }
    setTimeout(comeBack, Math.max(0, PRESS.leastMs - (performance.now() - one.since)), one, false);
  });
}

function listen() {
  const passive = { capture: true, passive: true };
  document.addEventListener('pointerdown', (event) => { if (event.button <= 0) press(event.pointerId, event.target); }, passive);
  document.addEventListener('pointerup', (event) => letGo(event.pointerId, false), passive);
  document.addEventListener('pointercancel', (event) => letGo(event.pointerId, true), passive);
  document.addEventListener('keydown', (event) => { if (!event.repeat && (event.key === 'Enter' || event.key === ' ')) press('key', event.target); }, passive);
  document.addEventListener('keyup', () => letGo('key', false), passive);
  const everything = () => { for (const key of [...presses.keys()]) letGo(key, true); };
  window.addEventListener('blur', everything);
  document.addEventListener('visibilitychange', everything);
}

// ---- Cards, pages and messages

function watch(node, what, seen) {
  if (!node) return;
  const observer = new MutationObserver((records) => {
    seen(records);
    observer.takeRecords(); // what this file did itself is no news
  });
  observer.observe(node, what);
}

// How far away each screen starts: the phone comes up out of your pocket, a note off the table.
const FROM_BELOW = { phone: 40, 'note-view': 26, station: 18 };

const fromBelow = (screen) => FROM_BELOW[screen.classList[0]] || 14;

function watchPanel(host) {
  let up = host.hidden ? null : inFront(host.children); // the screen that was in it at the last look
  if (up) moments.screenUp(up, false);
  watch(host, { childList: true, attributes: true, attributeFilter: ['hidden'] }, () => {
    const before = up;
    up = host.hidden ? null : inFront(host.children);
    if (up === before) return;
    const gone = before && !before.isConnected ? before : null;
    if (!up) {
      // The game is done with it and has hidden the panel. motion.css keeps the panel in sight for as
      // long as it takes to fade, so the screen goes back in and fades with it.
      if (gone) fadeAway(gone, { left: 0, top: 0, width: host.clientWidth, height: host.clientHeight }, { y: fromBelow(gone) * 0.6, into: host });
      return;
    }
    for (const old of host.querySelectorAll(':scope > .leaving')) old.remove();
    if (!before && !calm() && !dark()) moves(host, [{ opacity: 0, offset: 0 }], 160);
    // One screen after another in the same panel: the old one fades over the new.
    if (gone) fadeAway(gone, boxOf(host), { layer: host.id === 'full' ? 11 : 7 });
    arrive(up, { y: fromBelow(up), from: before ? 0 : 1 });
    if (up.classList.contains('phone')) watchPhone(up);
    moments.screenUp(up, !before);
  });
}

const looks = new WeakMap(); // the phone's page -> what was on it at the last look

function lookAt(phone) {
  const text = (selector) => phone.querySelector(selector)?.textContent || '';
  return {
    page: phone.dataset.page,
    title: text('[data-at="title"]'),
    notice: text('.notice'),
    bubbles: phone.querySelectorAll('.bubble').length,
    open: [...phone.querySelectorAll('.order')].map((order) => order.classList.contains('open')),
    price: text('.price-big'),
  };
}

function watchPhone(phone) {
  const page = phone.querySelector('.phone-page');
  const known = looks.has(page);
  looks.set(page, lookAt(phone)); // it has only just come up: nothing on it is news
  if (known) return;
  watch(page, { childList: true }, () => {
    const now = lookAt(phone);
    const news = phoneNews(looks.get(page), now);
    looks.set(page, now);
    if (news.kind === 'page') {
      for (const node of [page, phone.querySelector('[data-at="title"]')]) arrive(node, { x: news.back ? -24 : 24, y: 0, ms: 220 });
    } else if (news.kind === 'text') {
      for (const bubble of [...page.querySelectorAll('.bubble')].slice(-news.count)) {
        arrive(bubble, { y: 14 });
        if (bubble.nextElementSibling?.classList.contains('order')) arrive(bubble.nextElementSibling, { y: 22, ms: 300 });
      }
    } else if (news.kind === 'answered') arrive(page.querySelectorAll('.order')[news.order], { y: 5, from: 0.3, ms: 200 });
    else if (news.kind === 'price' && !calm()) moves(page.querySelector('.price-big'), [{ scale: 1.07, offset: 0 }], 160);
    else if (news.kind === 'notice') arrive(page.querySelector('.notice'), { y: -10 });
  });
}

function watchCaptions(host) {
  const stood = new Map(); // a line -> where it was in the column, which itself moves when a screen opens
  const inside = (line) => {
    const [column, box] = [boxOf(host), boxOf(line)];
    return { ...box, left: box.left - column.left, top: box.top - column.top };
  };
  watch(host, { childList: true }, (records) => {
    for (const line of records.flatMap((record) => [...record.removedNodes])) {
      const was = stood.get(line);
      const column = boxOf(host);
      if (was && !line.isConnected) fadeAway(line, { ...was, left: column.left + was.left, top: column.top + was.top }, { y: -6, layer: 14 });
      stood.delete(line);
    }
    for (const line of host.children) {
      const before = stood.get(line);
      const now = inside(line);
      stood.set(line, now);
      if (!before) arrive(line, { y: -10, ms: 220 });
      else if (before.top !== now.top && !calm()) moves(line, [{ translate: `0 ${before.top - now.top}px` }, { translate: '0 0' }], 180);
    }
  });
}

// The bar for what you hold, and the card of somebody haggling, which lies in the same place.
function watchHand(bar) {
  const kindOf = (node) => (!node ? '' : node.classList.contains('held') ? node.querySelector('strong')?.textContent : node.className);
  let shown = bar.firstElementChild;
  let kind = kindOf(shown);
  let stood = shown && boxOf(shown);
  watch(bar, { childList: true }, () => {
    const now = bar.firstElementChild;
    const nowKind = kindOf(now);
    if (!now) fadeAway(shown, stood, { y: 12, layer: 4 });
    stood = now && boxOf(now);
    if (now && nowKind !== kind) arrive(now, now.classList.contains('haggle') ? { y: 30 } : { y: 16, ms: 200 });
    else if (now && nowKind === 'haggle' && now.textContent !== shown.textContent) arrive(now.querySelector('p'), { y: 6, ms: 200 }); // another offer
    shown = now;
    kind = nowKind;
  });
}

// Something that is always on the page and shows itself now and then, such as a message at the bottom.
// The strip after a sale isn't here: it slides up by itself (bud.css), and motion.css lets it fade.
function watchShown(node, how) {
  let shown = node && !node.hidden;
  watch(node, { attributes: true, attributeFilter: ['hidden'], childList: true }, () => {
    const news = !node.hidden;
    if (news && node.id === 'toast') refusedAt = performance.now();
    if (news) arrive(node, shown ? { ...how, from: 0.4, y: how.y / 2 } : how);
    shown = news;
  });
}

// "Are you sure?" and the tabs of the settings change part of a screen that stays up. Both come of a tap.
function watchTaps() {
  document.addEventListener('click', (event) => {
    const asked = document.querySelector('.ask');
    const stood = asked && boxOf(asked);
    const askedOn = asked && asked.closest('.screen');
    const tab = event.target.closest?.('[data-act="tab"]');
    const screen = tab && tab.closest('.screen');
    requestAnimationFrame(() => {
      const asks = document.querySelector('.ask');
      if (asks && !asked) arrive(asks, { y: 14 });
      if (askedOn && askedOn.isConnected && !askedOn.contains(asked) && !asks) fadeAway(asked, stood, { y: 8, layer: 11 });
      if (screen && screen.isConnected) arrive(screen.querySelector('.screen-body'), { y: 8, ms: 200 });
    });
  }, true);
  for (const type of ['pointerup', 'keydown']) document.addEventListener(type, rememberScroll, { capture: true, passive: true });
}

let started = false;
export async function startMotion() {
  if (started) return;
  started = true;
  // Without its styles what leaves would push the room about, so then the game stays as it was.
  await styles('motion.css');
  if (!getComputedStyle(document.documentElement).getPropertyValue('--motion')) return;
  moments = startMoments({ moves, dark, watch, NO, EASE, HEAVY });
  listen();
  watchTaps();
  for (const id of ['overlay', 'full']) watchPanel(byId(id));
  watchCaptions(byId('captions'));
  watchHand(byId('handbar'));
  watchShown(byId('toast'), { y: 14, ms: 200 });
  watchShown(byId('cover'), { y: 0 });
}
