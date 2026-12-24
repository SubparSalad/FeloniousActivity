// The moments that fill the screen with a picture of their own: the end of a day on the windowsill,
// the week's rent going under the landlord's door, the first sale into the jar, and the eviction out in
// the hall (docs/look/visual-style.md, "The big moments"). The first harvest's close look gets its
// reveal here too.
//
// Nothing here is a rule, and no other file has to know about it beyond moments.js, which says when
// a screen is up. The pictures are rendered (Tools/browser-art/sill.py and hall.py) and fetched
// some seconds after the first touch, never with the start. Where one hasn't arrived, the game
// stays as it was. With camera movement on Reduced the pictures still show, and hold still.

import { store } from './settings.js';
import { calm, styles } from './stage.js';

// ---- What can be worked out without a page (moments.test.mjs plays these)

// How full the jar on the windowsill is drawn, in quarters of the week's rent. Money that is there
// at all shows, and a jar that has the rent in it is full.
export function jarQuarters(cash, rent) {
  if (!(cash > 0)) return 0;
  return Math.max(1, Math.min(4, Math.floor((cash / Math.max(rent, 1)) * 4)));
}

// Which of the two first sales this is, if either: the first ever (`first`), or the first of bud you
// grew yourself (`own`). `sold` is how many sales the run has made, this one among them.
export function saleKind({ sold, everSold, ownBud, ownShown }) {
  if (sold <= 1 && !everSold) return 'first';
  return ownBud && !ownShown ? 'own' : '';
}

// How many of the run's orders were sold, from what the phone shows.
export const soldOrders = (view) => (view?.phone?.threads || [])
  .reduce((all, thread) => all + (thread.entries || []).filter((entry) => entry.order?.status === 'Sold').length, 0);

const OWN_SOLD = 'fa.ownSale'; // the moment for your own bud has been shown (about.js tells of it)
const WIDE = 720;              // every picture's shape
const HIGH = 1560;
const SALE_BEAT_MS = 900;      // the cash lands inside a second of a sale, and the scene follows it

const url = (file) => new URL(`./pictures/${file}`, import.meta.url).href;
const place = ({ x, y, w, h }) => `left:${x}%;top:${y}%;width:${w}%;height:${h}%`;
const full = (file, name) => `<img class="bm-full ${name || ''}" src="${url(file)}" alt="">`;
const strip = (file, i, count, style, name) => `<div class="bm-tile ${name || ''}" style="${style};background-image:url(${url(file)});background-size:${count * 100}% 100%;background-position:${count > 1 ? (i / (count - 1)) * 100 : 0}% 0"></div>`;

const view = () => window.fa?.view;

export function startBigMoments({ moves, later, watch, HEAVY }) {
  let lists = null;          // { room, hall }, once they and the stylesheet are here
  const here = new Set();    // the moments whose pictures have arrived
  let up = null;             // the moment over the screen right now: { close }
  let beforeTrim = null;     // while a plant is trimmed: the harvests that were there already
  let sales = null;          // the sales counted so far

  async function fetchAll() {
    try {
      const [room, hall] = await Promise.all([import('./pictures/moments-room.js'), import('./pictures/moments-hall.js'), styles('bigmoments.css')]);
      // A stylesheet that failed to come would leave the pictures lying in the page: play as before.
      if (!getComputedStyle(document.documentElement).getPropertyValue('--bigmoments')) return;
      lists = { room: room.default, hall: hall.default };
    } catch { return; }
    const { room: { night, sale }, hall: { rent, evicted } } = lists;
    const files = {
      night: [night.plate, night.jar.file],
      sale: [sale.plate, sale.after.file, sale.notes.file],
      rent: [rent.plate, rent.dark, rent.envelope.file],
      evicted: [evicted.plate, evicted.off, evicted.open],
    };
    for (const [name, all] of Object.entries(files)) {
      Promise.all(all.map((file) => Object.assign(new Image(), { src: url(file) }).decode())).then(() => {
        here.add(name);
        if (name === 'rent') document.documentElement.dataset.rentScene = 'here'; // soundscene.js times the rent by it
      }, () => {});
    }
  }
  // Not at once: the closet's own pictures come first.
  setTimeout(fetchAll, 2500);

  const box = (name, html) => Object.assign(document.createElement('div'), { className: name, innerHTML: html });

  // Makes the frame cover its holder, as object-fit: cover does. `fromTop` keeps the top of the
  // picture where the top of the screen is.
  function cover(holder, frame, fromTop) {
    const { clientWidth: width, clientHeight: height } = holder;
    if (!width || !height) return;
    const scale = Math.max(width / WIDE, height / HIGH);
    Object.assign(frame.style, {
      width: `${WIDE * scale}px`, height: `${HIGH * scale}px`,
      left: `${(width - WIDE * scale) / 2}px`, top: `${fromTop ? 0 : (height - HIGH * scale) / 2}px`,
    });
  }

  const jolt = (node, at) => later(node, [{ translate: '0 0' }, { translate: '0 9px', offset: 0.2 }, { translate: '0 -3px', offset: 0.55 }, { translate: '0 0' }], 280, at, 'ease-out');

  // ---- The picture behind a card (the end of a day, the eviction)

  const behind = new WeakMap(); // screen -> the box of its picture

  function hang(screen, name, html, fromTop) {
    const host = screen.parentNode;
    if (!host || behind.has(screen) || !here.has(name)) return behind.get(screen);
    const art = box(`bm-art bm-${name}`, `<div class="bm-frame">${html}</div><div class="bm-scrim"></div>`);
    art.setAttribute('aria-hidden', 'true');
    host.insertBefore(art, screen);
    screen.classList.add('bm-over');
    behind.set(screen, art);
    const frame = art.firstElementChild;
    const fit = () => { cover(art, frame, fromTop); if (name === 'night') clearJar(screen, frame); };
    fit();
    const sized = new ResizeObserver(fit);
    sized.observe(art);
    // The picture goes with its screen: when something else is in front, it fades out and goes.
    let gone = false;
    const leave = () => {
      // motion.js moves a screen that is on its way out into a wrapper, so it is no longer in its panel.
      if (gone || screen.parentNode === host) return;
      gone = true;
      behind.delete(screen); // a screen that comes straight back gets a picture of its own
      sized.disconnect();
      const fade = art.animate && !calm() ? art.animate([{ opacity: 1 }, { opacity: 0 }], { duration: 160, fill: 'forwards' }) : null;
      const remove = () => art.remove();
      if (fade) fade.finished.then(remove, remove); else remove();
    };
    watch(host, { childList: true, subtree: true, attributes: true, attributeFilter: ['class'] }, leave);
    if (name === 'night') {
      const body = screen.querySelector('.screen-body');
      if (body) watch(body, { childList: true }, fit); // it may be drawn again
    }
    return art;
  }

  // The cards start below the jar, so that it is seen: the first of them is pushed down to there.
  function clearJar(screen, frame) {
    const card = screen.querySelector('.screen-body > .card');
    if (!card || !lists) return;
    const { jar } = lists.room.night;
    const bottom = frame.offsetTop + frame.offsetHeight * ((jar.box.y + jar.box.h) / 100);
    card.style.marginTop = '12px';
    const top = card.getBoundingClientRect().top - screen.getBoundingClientRect().top + screen.scrollTop;
    const body = screen.querySelector('.screen-body');
    card.style.marginTop = `${Math.max(12, 12 + bottom - top - body.scrollTop)}px`;
  }

  const jarTile = (level) => {
    const { jar } = lists.room.night;
    return strip(jar.file, level, jar.tiles, place(jar.box), 'bm-jar');
  };

  // The end of a day: the windowsill, with the jar as full as it is.
  function night(screen) {
    const summary = view()?.summary;
    if (!summary || !lists || !here.has('night')) return null;
    const level = jarQuarters(summary.cashCents, summary.rentCents);
    return hang(screen, 'night', `${full(lists.room.night.plate)}${jarTile(level)}`, true);
  }

  // Money the day brought in flies from its line on the card to the jar, and the jar fills. `at` is
  // when it leaves. Gives back what ends it at once.
  function payIn(screen, at) {
    const art = behind.get(screen);
    const summary = view()?.summary;
    const row = screen.querySelector('.card dl.rows dd');
    const jar = art?.querySelector('.bm-jar');
    if (!summary || !jar || !row || !(summary.moneyInCents > 0) || !here.has('sale')) return null;
    const after = jarQuarters(summary.cashCents, summary.rentCents);
    const before = jarQuarters(summary.cashCents - summary.moneyInCents + summary.moneyOutCents, summary.rentCents);
    const frame = art.firstElementChild;
    if (after > before) {
      frame.insertAdjacentHTML('beforeend', jarTile(before));
      const old = frame.lastElementChild;
      const lands = at + 520 + 180;
      const fade = later(old, [{ opacity: 1 }, { opacity: 0 }], 260, lands, 'ease-in');
      if (fade) fade.finished.then(() => old.remove(), () => old.remove()); else old.remove();
    }
    const from = row.getBoundingClientRect();
    const to = jar.getBoundingClientRect();
    const app = document.getElementById('app').getBoundingClientRect();
    const { notes } = lists.room.sale;
    const layer = box('bm-flight', '');
    layer.setAttribute('aria-hidden', 'true');
    document.getElementById('app').appendChild(layer);
    const size = 74;
    const flights = [0, 1, 2].map((i) => {
      layer.insertAdjacentHTML('beforeend', strip(notes.file, i, notes.tiles, `left:0;top:0;width:${size}px;height:${size}px`, 'bm-fly'));
      const note = layer.lastElementChild;
      const x0 = from.left - app.left - size / 2;
      const y0 = from.top - app.top - size / 2;
      const x1 = to.left - app.left + to.width / 2 - size / 2 + (i - 1) * 8;
      const y1 = to.top - app.top + to.height * 0.35 - size / 2;
      return note.animate([
        { translate: `${x0}px ${y0}px`, scale: 0.5, opacity: 0, rotate: '-20deg' },
        { opacity: 1, offset: 0.15 },
        { translate: `${(x0 + x1) / 2 + (i - 1) * 40}px ${Math.min(y0, y1) - 40}px`, scale: 1, rotate: `${(i - 1) * 18}deg`, offset: 0.55 },
        { translate: `${x1}px ${y1}px`, scale: 0.55, opacity: 0.9, rotate: `${(i - 1) * 30}deg` },
      ], { duration: 520, delay: at + i * 90, easing: 'cubic-bezier(0.45, 0.05, 0.55, 0.95)', fill: 'both' });
    });
    const end = () => { flights.forEach((one) => one.cancel()); layer.remove(); };
    flights[2].finished.then(() => layer.remove(), () => {});
    later(jar, [{ scale: 1 }, { scale: 1.045, offset: 0.4 }, { scale: 1 }], 260, at + 520 + 180, 'ease-out');
    return end;
  }

  // ---- A moment that covers the whole screen for a few seconds, and goes on a tap

  function overlay(name, html, words, holdMs, then, fadeIn) {
    if (up) up.close();
    const app = document.getElementById('app');
    const node = box(`bm-moment bm-${name}`, `<div class="bm-frame">${html}</div><div class="bm-scrim"></div><div class="bm-words">${words}</div>`);
    node.setAttribute('role', 'dialog');
    node.setAttribute('aria-label', node.querySelector('.bm-title').textContent);
    node.tabIndex = -1;
    app.appendChild(node);
    cover(node, node.firstElementChild, false);
    const sized = new ResizeObserver(() => cover(node, node.firstElementChild, false));
    sized.observe(node);
    let closed = false;
    const close = () => {
      if (closed) return;
      closed = true;
      clearTimeout(timer);
      removeEventListener('keydown', keys, true);
      sized.disconnect();
      if (up === handle) up = null;
      if (then) then(); // the card beneath is staged while this one fades
      if (held?.isConnected) held.focus?.({ preventScroll: true });
      const remove = () => node.remove();
      // It goes on taking taps while it fades, so that a double tap does not press what is beneath.
      if (!node.animate || calm()) { node.style.opacity = '0'; setTimeout(remove, 260); return; }
      node.animate([{ opacity: 1 }, { opacity: 0 }], { duration: 260, fill: 'forwards' }).finished.then(remove, remove);
    };
    const keys = (event) => {
      if (!['Escape', 'Enter', ' '].includes(event.key)) return;
      event.preventDefault();
      event.stopPropagation();
      if (!event.repeat) close(); // a key held since before the scene came up does not end it
    };
    const timer = setTimeout(close, holdMs);
    node.addEventListener('click', close);
    addEventListener('keydown', keys, true);
    const held = document.activeElement; // "Wake up" or "Done": the keyboard goes back to it
    node.focus({ preventScroll: true });
    const handle = { close, node };
    up = handle;
    if (fadeIn && node.animate && !calm()) node.animate([{ opacity: 0 }, { opacity: 1 }], { duration: 240 });
    return node;
  }

  const title = (node, at) => later(node, [{ opacity: 0, scale: 1.7 }, { opacity: 1, scale: 1 }], 240, at, 'cubic-bezier(0.6, 0, 0.9, 0.5)');
  const rise = (node, at) => later(node, [{ opacity: 0, translate: '0 14px' }, { opacity: 1, translate: '0 0' }], 320, at);

  // The week's rent goes under the landlord's door, to the sounds of RentPaid (soundscene.js).
  // False when there is nothing to show, so the card comes up as ever.
  function rent(then) {
    if (!here.has('rent')) return false;
    const { rent: list } = lists.hall;
    const { box: at, file } = list.envelope;
    const node = overlay('rent', `${full(list.plate)}${full(list.dark, 'bm-off')}<img class="bm-envelope" style="${place(at)}" src="${url(file)}" alt="">`,
      '<p class="bm-title">Rent paid</p><p class="bm-sub">The room is yours for another week.</p>', calm() ? 2600 : 4700, then, false); // the lifting black brings it in
    if (calm()) return true;
    const envelope = node.querySelector('.bm-envelope');
    const under = ((list.foot - (at.y + at.h / 2)) / at.h) * 100;
    // Carried in from below, set down with a thump, pushed under the door. One movement from 0.65 s to 3.05 s.
    later(node.firstElementChild, [{ scale: 1.07 }, { scale: 1 }], 4700, 0, 'ease-out');
    envelope.animate?.([
      { translate: '0 120%', scale: 1.5, opacity: 0, easing: 'cubic-bezier(0.55, 0, 0.75, 0.9)' },
      { opacity: 1, offset: 0.15 },
      { translate: '0 0', scale: '1 1', opacity: 1, offset: 0.604 },
      { translate: '0 0', scale: '1.05 0.92', offset: 0.632 },
      { translate: '0 0', scale: '1 1', offset: 0.67 },
      { translate: '0 0', scale: '1 1', opacity: 1, offset: 0.75, easing: 'ease-in' },
      { translate: `0 ${under * 0.85}%`, scale: '0.55 0.35', opacity: 1, offset: 0.962 },
      { translate: `0 ${under}%`, scale: '0.5 0.2', opacity: 0 },
    ], { delay: 650, duration: 2400, fill: 'both' });
    const off = node.querySelector('.bm-off');
    off.style.opacity = '1'; // the light inside stays off once it has gone off
    later(off, [{ opacity: 0 }, { opacity: 1 }], 90, 3180, 'linear');
    jolt(node.firstElementChild, 3180);
    title(node.querySelector('.bm-title'), 3300);
    rise(node.querySelector('.bm-sub'), 3520);
    return true;
  }

  // The first money in the jar, to the sounds of Cash and Tally.
  function sale(kind, line) {
    if (!here.has('sale')) return false;
    const { plate, after, notes, mouth } = lists.room.sale;
    const wide = notes.w;
    const high = (wide * WIDE) / HIGH;
    const cx = mouth.x + mouth.w / 2;
    const cy = mouth.y + mouth.h / 2;
    const flying = [0, 1, 2, 3].map((i) => strip(notes.file, i, notes.tiles, `left:${cx - wide / 2}%;top:${cy - high / 2}%;width:${wide}%;height:${high}%`, 'bm-note')).join('');
    const words = `<p class="bm-title">${kind === 'own' ? 'Your own bud' : 'First sale'}</p><p class="bm-sub"></p>`;
    const tile = `<img class="bm-after" style="${place(after.box)}" src="${url(after.file)}" alt="">`;
    const node = overlay('sale', `${full(plate)}${calm() ? '' : flying}${tile}`, words, calm() ? 2600 : 3800, null, true);
    node.querySelector('.bm-sub').textContent = line;
    if (calm()) return true;
    later(node.firstElementChild, [{ scale: 1.08 }, { scale: 1 }], 3800, 0, 'ease-out');
    node.querySelectorAll('.bm-note').forEach((note, i) => {
      const side = (i % 2 ? 1 : -1) * (30 + i * 12);
      const fall = later(note, [
        { translate: `${side}% -520%`, rotate: `${side}deg`, scale: 1.25, opacity: 0 },
        { opacity: 1, offset: 0.12 },
        { translate: `${side * 0.25}% -130%`, rotate: `${-side * 0.5}deg`, scale: 0.9, opacity: 1, offset: 0.7 },
        { translate: '0 10%', rotate: `${side * 0.2}deg`, scale: 0.35, opacity: 0 },
      ], 620, 150 + i * 220, 'cubic-bezier(0.4, 0, 0.9, 0.6)');
      note.style.opacity = '0';
      if (!fall) note.remove();
    });
    later(node.querySelector('.bm-after'), [{ opacity: 0 }, { opacity: 1 }], 420, 850, 'ease-in');
    jolt(node.firstElementChild, 1350);
    title(node.querySelector('.bm-title'), 750);
    rise(node.querySelector('.bm-sub'), 1000);
    return true;
  }

  // The receipt strip at the door comes up with every sale. The first ones get their moment.
  function watchReceipt(receipt) {
    sales = soldOrders(view());
    watch(receipt, { attributes: true, attributeFilter: ['hidden'], childList: true }, () => {
      if (receipt.hidden) return;
      const now = soldOrders(view());
      if (now <= sales) { sales = now; return; }
      const sold = now;
      sales = now;
      const kind = saleKind({
        sold,
        everSold: Boolean(view()?.book?.earned?.includes('OpenForBusiness')),
        ownBud: Boolean(receipt.querySelector('.why .fine, .why .loss')), // bud you grew has steps to tell of
        ownShown: Boolean(store.read(OWN_SOLD)),
      });
      if (!kind || view()?.phase !== 'awake') return;
      const line = receipt.querySelector('strong')?.textContent || '';
      // The receipt and the cash are seen to land first. Then the scene.
      setTimeout(() => {
        if (view()?.phase === 'awake' && sale(kind, line) && kind === 'own') store.write(OWN_SOLD, true);
      }, SALE_BEAT_MS);
    });
  }

  // ---- The eviction, out in the hall

  // Hangs its picture, and gives back when the door slams, in ms after the card comes up: 0 when
  // there is nothing to show.
  function eviction(screen) {
    if (!lists || !here.has('evicted')) return 0;
    const { evicted } = lists.hall;
    const art = hang(screen, 'evicted', `${full(evicted.open, 'bm-open')}${full(evicted.plate, 'bm-shut')}${full(evicted.off, 'bm-off')}`, false);
    if (!art) return 0;
    if (calm()) return 0;
    return 1900; // the thud of Evicted (sound-takes.js), with its 0.2 s of wait
  }

  function slam(screen, at) {
    const art = behind.get(screen);
    if (!art || !at) return;
    const frame = art.firstElementChild;
    later(art.querySelector('.bm-shut'), [{ opacity: 0 }, { opacity: 1 }], 90, at, 'linear');
    later(frame, [{ scale: 1.06 }, { scale: 1 }], at + 600, 0, 'ease-out');
    jolt(frame, at + 60);
    // The tube stutters as the lock turns.
    later(art.querySelector('.bm-off'), [{ opacity: 0 }, { opacity: 0.9, offset: 0.2 }, { opacity: 0, offset: 0.35 }, { opacity: 0.7, offset: 0.6 }, { opacity: 0 }], 420, at + 650, 'steps(8, end)');
  }

  // ---- The first harvest, looked at closely

  // The bud alone, as big as the screen, before the card that says what it is worth.
  function harvest(screen) {
    const panel = screen.querySelector('.bud-panel');
    const drawing = panel?.querySelector('svg');
    if (!lists || !drawing || view()?.book?.earned?.includes('FromScratch')) return;
    const enter = () => {
      if (calm()) return;
      later(panel, [{ opacity: 0, scale: 1.3 }, { opacity: 1, scale: 1 }], 600, 0, 'cubic-bezier(0.2, 0.7, 0.2, 1)');
      later(panel.querySelector('.bud-stamp'), [{ opacity: 0, scale: 2.2 }, { opacity: 1, scale: 1 }], 200, 650, 'cubic-bezier(0.6, 0, 0.9, 0.5)');
      jolt(panel, 850);
    };
    const node = overlay('harvest', '', '<p class="bm-title">First harvest</p><p class="bm-sub"></p>', calm() ? 2600 : 3200, enter, true);
    node.querySelector('.bm-sub').textContent = screen.querySelector('h1, h2')?.textContent || '';
    const bud = drawing.cloneNode(true);
    bud.setAttribute('class', 'bm-big-bud');
    node.querySelector('.bm-frame').appendChild(bud);
    if (calm()) return;
    later(bud, [{ opacity: 0, scale: 0.55, translate: '0 8%' }, { opacity: 1, scale: 1.04, translate: '0 0', offset: 0.75 }, { opacity: 1, scale: 1 }], 1200, 150, 'cubic-bezier(0.2, 0.7, 0.2, 1)');
    later(node.firstElementChild, [{ scale: 1 }, { scale: 1.05 }], 3200, 0, 'linear');
    title(node.querySelector('.bm-title'), 800);
    rise(node.querySelector('.bm-sub'), 1050);
  }

  const harvests = () => (view()?.trays || []).filter((tray) => tray.kind === 'harvest').map((tray) => tray.key);

  // Every screen that comes up is told of here, so that a harvest can be told from any other close look.
  function screenUp(screen) {
    if (screen.classList.contains('trim')) { beforeTrim = harvests(); return; }
    // Only a harvest that is new: a trim that was stopped halfway leaves none.
    const cut = screen.classList.contains('bud') && beforeTrim !== null && harvests().some((key) => !beforeTrim.includes(key));
    if (cut) harvest(screen);
    landing = cut;
    if (screen.classList.contains('bud')) beforeTrim = null; // the naming card may come first
  }

  // The buds you cut go to the table, where they are weighed: they fly to its tab.
  let landing = false;
  document.addEventListener('click', (event) => {
    if (!landing || !event.target.closest?.('.screen.bud [data-act="back"]')) return;
    landing = false;
    const tab = document.querySelector('#spotstrip [data-spot="table"]');
    const app = document.getElementById('app');
    if (!tab || calm() || !tab.animate) return;
    const to = tab.getBoundingClientRect();
    const from = app.getBoundingClientRect();
    const layer = box('bm-flight', '');
    layer.setAttribute('aria-hidden', 'true');
    app.appendChild(layer);
    const flights = [0, 1, 2, 3].map((i) => {
      const bud = box('bm-bud', '');
      layer.appendChild(bud);
      const x0 = from.width / 2 - 13 + (i - 1.5) * 30;
      const y0 = from.height * 0.34;
      const x1 = to.left - from.left + to.width / 2 - 13;
      const y1 = to.top - from.top + to.height / 2 - 13;
      return bud.animate([
        { translate: `${x0}px ${y0}px`, scale: 0.6, opacity: 0 },
        { opacity: 1, offset: 0.15 },
        { translate: `${(x0 + x1) / 2 + (i - 1.5) * 34}px ${(y0 + y1) / 2 - 50}px`, scale: 1.15, offset: 0.5 },
        { translate: `${x1}px ${y1}px`, scale: 0.55, opacity: 1 },
      ], { duration: 520, delay: i * 60, easing: 'cubic-bezier(0.5, 0, 0.8, 0.7)', fill: 'both' });
    });
    flights[3].finished.then(() => {
      layer.remove();
      moves(tab, [{ scale: 1 }, { scale: 1.14, offset: 0.4 }, { scale: 1 }], 240, HEAVY);
    }, () => layer.remove());
  }, true);

  return { night, payIn, rent, eviction, slam, screenUp, watchReceipt, over: () => up };
}
