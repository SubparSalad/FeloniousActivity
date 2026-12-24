// The movements that belong to one thing you do (docs/mobile-quality.md, line M3): the front door
// swings on its hinge, buds fall on the pan, a snipped leaf drops, the notes ripple while you count
// the jar, and the end of the day comes up card by card as the black lifts.
//
// Like motion.js, which starts this and lends it its tools, it knows nothing of the rules. It watches
// the pictures the game draws and moves what is new in them. Whatever it finds is already in its
// right place, so nothing waits for a movement, and a drawing this file doesn't recognize just stands
// there as before. A touch during the end-of-day card finishes it at once.

import { calm } from './stage.js';
import { startBigMoments } from './bigmoments.js';
import { countAt } from './juice.js';

// ---- What can be worked out without a page (motion.test.mjs plays these)

const dollars = new Intl.NumberFormat('en-US', { style: 'currency', currency: 'USD' });

// "+$1,234.50" is { sign: '+', cents: 123450 }. Anything that isn't written exactly like that is null.
export function centsIn(text) {
  const [, sign, sum] = String(text).match(/^([+−]?)(\$[\d,]+\.\d\d)$/) || [];
  if (!sum) return null;
  const cents = Math.round(Number(sum.replace(/[$,]/g, '')) * 100);
  return dollars.format(cents / 100) === sum ? { sign, cents } : null;
}

// The day's money, `ms` after it began to count: first what came in, then what went out, and the jar
// rises and falls with them.
export const MONEY = { inMs: 420, outAt: 380, outMs: 360 };
export const MONEY_MS = MONEY.outAt + MONEY.outMs;
export function moneyAt(day, ms) {
  const came = countAt(0, day.in, ms / MONEY.inMs);
  const went = countAt(0, day.out, (ms - MONEY.outAt) / MONEY.outMs);
  if (ms >= MONEY_MS) return { in: day.in, out: day.out, jar: day.jar };
  return { in: came, out: went, jar: Math.max(0, day.jar - day.in + day.out + came - went) };
}

// Of two looks at the same row of pictures, what is new in the second and what has gone from the first.
export function changed(before, now) {
  const left = [...now];
  const gone = before.filter((one) => {
    const at = left.indexOf(one);
    if (at >= 0) left.splice(at, 1);
    return at < 0;
  });
  return { gone, came: left };
}

// Whether the rent went out of the jar this evening: it's the rent's own day of the week, and at least
// that much went out. By then the card already speaks of the next one, a week from now.
export function rentTaken(itsDay, out, line) {
  const rent = centsIn(String(line).match(/\$[\d,]+\.\d\d/)?.[0]);
  const went = centsIn(out);
  return Boolean(itsDay && rent && went && rent.cents > 0 && went.cents >= rent.cents);
}

// The screen that lies in front in a panel. The title's picture stays behind the others for good, and what
// is fading out doesn't count.
export const inFront = (screens) => [...screens].reverse().find((one) => !one.classList.contains('leaving') && !one.classList.contains('title-art') && !one.classList.contains('bm-art')) || null;

// How long the notes ripple: as long as the jar is held for (HoldCountMs in tuning.csv).
const COUNT_MS = 800;
const LIE_DOWN_MS = 1000; // HoldSleepMs

// ---- On the page

export function startMoments({ moves, dark, watch, NO, EASE, HEAVY }) {
  const byId = (id) => document.getElementById(id);
  const still = () => calm() || dark();
  const later = (node, frames, ms, delay, easing = EASE) => (node && node.animate ? node.animate(frames, { duration: ms, delay, easing, fill: 'backwards' }) : null);
  // The moments with a picture of their own (the end of a day, the rent, the first sale, eviction).
  const big = startBigMoments({ moves, later, watch, HEAVY });

  // ---- The front door, on its hinge

  function watchDoor(slab) {
    const isOpen = () => slab.firstElementChild?.tagName === 'path';
    let open = isOpen();
    watch(slab, { childList: true }, () => {
      const was = open;
      open = isOpen();
      if (open === was || still()) return;
      const [leaf, ...rest] = [...slab.children];
      if (!open) {
        moves(leaf, [{ scale: '0.49 1' }, { scale: '1 1' }], 300, 'cubic-bezier(0.5, 0, 0.75, 0.6)');
        for (const node of rest) later(node, [{ opacity: 0 }, { opacity: 1 }], 60, 260);
        return;
      }
      // The leaf, its panels and its knob turn away together. The chain is let out behind them.
      const [panels, chain, knob, bolt] = rest;
      for (const node of [leaf, panels, knob]) moves(node, [{ scale: '2.04 1' }, { scale: '1 1' }], 380, HEAVY);
      for (const node of [chain, bolt]) later(node, [{ opacity: 0 }, { opacity: 1 }], 140, 240);
    });
  }

  // ---- What is put down on the table, and what is picked up from it

  function watchRow(row) {
    const lifting = new WeakSet(); // on its way up and out: no longer one of the row
    const lying = () => [...row.children].filter((node) => !lifting.has(node));
    const looksOf = (list) => list.map((node) => node.innerHTML);
    let nodes = lying();
    let seen = looksOf(nodes);
    watch(row, { childList: true }, () => {
      const [old, before] = [nodes, seen];
      nodes = lying();
      seen = looksOf(nodes);
      if (still()) return;
      const { gone, came } = changed(before, seen);
      if (gone.length && !came.length) {
        for (const look of gone) {
          const node = old[before.indexOf(look)];
          lifting.add(node);
          row.appendChild(node);
          const lifted = moves(node, [{ opacity: 1 }, { opacity: 0, translate: '0 -22px' }], 150, 'ease-in');
          if (lifted) lifted.onfinish = () => node.remove(); else node.remove();
        }
      }
      if (came.length && !gone.length) for (const look of came) moves(nodes[seen.indexOf(look)], [{ opacity: 0, translate: '0 -16px' }, { opacity: 1, offset: 0.4 }, { translate: '0 0' }], 200, 'ease-in');
    });
  }

  // ---- The scale: buds fall on the pan and are lifted off it, and it gives under them

  const known = new WeakSet();
  const firstLook = (node) => node && !known.has(node) && Boolean(known.add(node));

  function watchScale(station) {
    const scale = station.querySelector('[data-part="scale"]');
    if (!firstLook(scale)) return;
    // Every bud is two shapes, and the ones already lying there keep their places.
    const heapNow = () => scale.querySelector(':scope > g > g');
    const budsIn = (heap) => (heap ? [...heap.children].reduce((all, node, i) => (i % 2 ? all[all.length - 1].push(node) : all.push([node]), all), []) : []);
    const read = () => Number.parseFloat(scale.querySelector('text')?.textContent) || 0;
    let buds = budsIn(heapNow());
    let grams = read();
    watch(scale, { childList: true }, () => {
      const [old, had] = [buds, grams];
      const heap = heapNow();
      buds = budsIn(heap);
      grams = read();
      if (grams === had || still()) return;
      const more = grams > had;
      if (more) {
        // A small pinch may not add a bud to the picture: then the top one is seen falling.
        const fell = buds.slice(Math.min(old.length, buds.length - 1));
        fell.forEach((bud, i) => bud.forEach((node) => later(node, [{ opacity: 0, translate: '0 -26px' }, { opacity: 1, offset: 0.35 }, { translate: '0 0' }], 170, Math.min(i, 8) * 22, 'ease-in')));
      } else if (heap) {
        for (const bud of old.slice(Math.min(buds.length, old.length - 1))) {
          for (const shape of bud) {
            const node = heap.appendChild(shape);
            const lifted = moves(node, [{ opacity: 1 }, { opacity: 0, translate: '0 -24px' }], 160, 'ease-in');
            if (lifted) lifted.onfinish = () => node.remove(); else node.remove();
          }
        }
      }
      later(scale, [{ translate: '0 0' }, { translate: `0 ${more ? 3 : -2}px`, offset: 0.3 }, { translate: '0 0' }], 180, more ? 120 : 0, 'ease-out');
    });
  }

  // ---- The trim: the blades close, the leaf falls, and the bud feels it

  function watchTrim(trim) {
    const at = (name) => trim.querySelector(`[data-at="${name}"]`);
    const leaf = at('leaf');
    if (!firstLook(leaf)) return;
    const falls = document.createElementNS('http://www.w3.org/2000/svg', 'g');
    falls.setAttribute('class', 'falls');
    leaf.before(falls);
    watch(leaf, { childList: true }, (records) => {
      if (still()) return;
      const word = at('word');
      const next = leaf.firstElementChild;
      if (next) moves(leaf, [{ opacity: 0, translate: '0 -6px' }, { opacity: 1, translate: '0 0' }], 160);
      if (!word.textContent) return; // the first leaf of a stem: nothing has been cut
      // Its stalk, the line to cut along, the blade of the leaf, and the two marks.
      const blade = records.flatMap((record) => [...record.removedNodes]).filter((node) => node.nodeType === 1)[2];
      if (blade) {
        falls.replaceChildren(blade);
        const { x, width } = blade.getBBox();
        const side = x + width / 2 < 180 ? -1 : 1;
        const fall = moves(blade, [{ opacity: 1 }, { opacity: 1, offset: 0.55 }, { opacity: 0, translate: `${side * 14}px 150px`, rotate: `${side * 38}deg` }], 460, 'cubic-bezier(0.5, 0, 0.9, 0.6)');
        if (fall) fall.onfinish = () => blade.remove(); else blade.remove();
      }
      trim.querySelectorAll('[data-at="blades"] path').forEach((path, i) => moves(path, [{ rotate: '0deg' }, { rotate: `${i ? -15 : 15}deg`, offset: 0.35 }, { rotate: '0deg' }], 150, 'ease-out'));
      if (word.classList.contains('nick')) moves(at('bud'), NO, 200, 'linear');
      else moves(at('bud'), [{ translate: '0 0' }, { translate: '0 2.5px', offset: 0.3 }, { translate: '0 0' }], 180, 'ease-out');
      if (next) { moves(word, [{ opacity: 0.3, translate: '0 6px' }, { opacity: 1, translate: '0 0' }], 140); return; }
      // The last leaf is off. The bud is held up to the light, and the clean cuts are counted out.
      moves(at('bud'), [{ translate: '0 0' }, { translate: '0 -12px', offset: 0.45 }, { translate: '0 0' }], 700, HEAVY);
      moves(word, [{ opacity: 0, scale: 1.3 }, { opacity: 1, scale: 1 }], 220);
      [...trim.querySelectorAll('.trim-count .clean')].forEach((dot, i) => later(dot, [{ translate: '0 0' }, { translate: '0 -5px', offset: 0.4 }, { translate: '0 0' }], 200, 120 + i * 45, 'ease-out'));
    });
  }

  // ---- The row of choices: the mark slides from the old one to the new one

  function watchChoices() {
    document.addEventListener('click', (event) => {
      const row = event.target.closest?.('.seg');
      const old = row && row.querySelector('[aria-pressed="true"]');
      if (!old || calm()) return;
      const place = [...document.querySelectorAll('.seg')].indexOf(row);
      const [from, was] = [old.getBoundingClientRect(), JSON.stringify(old.dataset)];
      requestAnimationFrame(() => {
        if (calm()) return; // it was the very switch for this
        const now = document.querySelectorAll('.seg')[place]?.querySelector('[aria-pressed="true"]');
        if (!now || JSON.stringify(now.dataset) === was) return;
        const to = now.getBoundingClientRect();
        const app = byId('app').getBoundingClientRect();
        const mark = document.createElement('i');
        mark.className = 'choice-slides';
        mark.style.cssText = `left:${to.left - app.left}px;top:${to.top - app.top}px;width:${to.width}px;height:${to.height}px`;
        byId('app').appendChild(mark);
        const slide = moves(mark, [{ opacity: 1, translate: `${from.left - to.left}px ${from.top - to.top}px`, scale: `${from.width / to.width} 1` }, { opacity: 1, translate: '0 0', scale: '1 1', offset: 0.8 }, { opacity: 0 }], 220);
        if (slide) slide.onfinish = () => mark.remove(); else mark.remove();
      });
    }, true);
  }

  // One layer of a place, a little nearer and `y` px lower. The pictures and the drawing over them each grow
  // from a point of their own (stage.css), so the way to the middle of the place is made up for here.
  function closer(section, layer, scale, y) {
    const [x0, y0] = getComputedStyle(layer).transformOrigin.split(' ').map(Number.parseFloat);
    const back = (long, from) => (long / 2 - from) * (1 - scale);
    return { translate: `${back(section.clientWidth, (layer.offsetLeft || 0) + x0)}px ${back(section.clientHeight, (layer.offsetTop || 0) + y0) + y}px`, scale };
  }

  // ---- What goes on for as long as you hold it. Each gives back what ends it.

  const holds = {
    // The notes in the jar are thumbed through, from the bottom up.
    jar(section, pictures) {
      const notes = pictures.flatMap((picture) => [...picture.querySelectorAll('rect[transform]')]);
      const gap = notes.length ? Math.min(90, (COUNT_MS * 0.45) / notes.length) : 0;
      const ripple = notes.flatMap((note, i) => [0, 1].map((round) => later(note, [{ translate: '0 0' }, { translate: '3px -4px', offset: 0.4 }, { translate: '0 0' }], 180, (round * COUNT_MS) / 2 + i * gap, 'ease-out')));
      const shaken = pictures.map((picture) => moves(picture.firstElementChild, [0, -1.5, 1.5, -1.5, 1.5, 0].map((x) => ({ translate: `${x}px 0` })), COUNT_MS, 'ease-in-out'));
      return () => {
        for (const one of shaken) one?.cancel();
        for (const one of ripple) if (one && one.currentTime < one.effect.getTiming().delay) one.cancel(); // a note in the air lands
      };
    },
    // The room sinks past you as you lie down, and comes back if you think better of it.
    mattress(section) {
      const down = [...section.children].map((layer) => moves(layer, [{ translate: '0 0', scale: 1 }, closer(section, layer, 1.05, -10)], LIE_DOWN_MS, 'ease-in', 'forwards'));
      return () => {
        // It's getting dark: let it get dark first.
        if (byId('fade').classList.contains('dark')) { setTimeout(() => down.forEach((one) => one?.cancel()), 330); return; }
        [...section.children].forEach((layer, i) => {
          const { translate, scale } = getComputedStyle(layer);
          down[i]?.cancel();
          moves(layer, [{ translate, scale }, { translate: '0 0', scale: 1 }], 220, HEAVY);
        });
      };
    },
  };
  // The room says whether a hold is going on: the ring over the thing is filling (room.js). It empties when
  // the finger has slid off, when something came up over the room and when the hold is done. And it never
  // fills for a second finger, or for the first of two presses.
  function hold(id, section, pictures) {
    if (!holds[id] || calm()) return null;
    const fills = () => Number.parseFloat(section.querySelector(`[data-ring="${id}"]`)?.getAttribute('stroke-dasharray')) > 0;
    let giveBack = null;
    let over = false;
    let empty = 0; // frames in a row. A ring that has just been drawn anew is empty for one
    const end = () => {
      if (over) return;
      over = true;
      if (giveBack) giveBack();
    };
    const follow = () => {
      if (over) return;
      empty = fills() ? 0 : empty + 1;
      if (empty > 3) { end(); return; }
      if (!empty && !giveBack) giveBack = holds[id](section, pictures);
      requestAnimationFrame(follow);
    };
    requestAnimationFrame(follow);
    return end;
  }

  // ---- When the black lifts

  let running = []; // the movements of the card that is coming up, and what ends its counting
  function finish() {
    const all = running;
    running = [];
    for (const end of all) end();
  }
  const staged = (animation) => { if (animation) running.push(() => { if (animation.playState === 'running') animation.finish(); }); };

  // One thing after another, each from a little below.
  const inTurn = (nodes, from, apart) => nodes.forEach((node, i) => staged(later(node, [{ opacity: 0, translate: '0 18px' }, { opacity: 1, translate: '0 0' }], 320, from + Math.min(i, 6) * apart)));

  function countTheDay(card, delay) {
    const cells = [...card.querySelectorAll('dd')].slice(0, 3);
    const read = cells.map((cell) => centsIn(cell.textContent));
    if (read.length < 3 || read.some((one) => !one)) return;
    const day = { in: read[0].cents, out: read[1].cents, jar: read[2].cents };
    if (!day.in && !day.out) return;
    const said = cells.map((cell) => cell.textContent);
    const write = (sums) => [sums.in, sums.out, sums.jar].forEach((cents, i) => {
      const text = `${cents ? read[i].sign : ''}${dollars.format(cents / 100)}`;
      if (cells[i].textContent !== text) cells[i].textContent = text;
    });
    const began = performance.now() + delay;
    let frame = 0;
    const end = () => {
      cancelAnimationFrame(frame);
      cells.forEach((cell, i) => { cell.textContent = said[i]; });
    };
    const step = () => {
      const ms = performance.now() - began;
      if (ms >= MONEY_MS || !card.isConnected) { end(); return; }
      write(moneyAt(day, ms));
      frame = requestAnimationFrame(step);
    };
    step();
    running.push(end);
  }

  // The money of an evening the rent was paid carries a stamp that says so.
  const moneyCard = (summary) => summary.querySelector('.rent-line')?.closest('.card');
  function stampOf(summary) {
    const card = moneyCard(summary);
    if (!card) return null;
    const stamped = card.querySelector('.paid-stamp');
    if (stamped || !rentTaken(card.querySelector('.dots .rent.today'), card.querySelectorAll('dd')[1]?.textContent, card.querySelector('.rent-line').textContent)) return stamped;
    const stamp = document.createElement('span');
    stamp.className = 'paid-stamp';
    stamp.textContent = 'Rent paid';
    card.classList.add('stamped');
    card.querySelector('h3').after(stamp);
    return stamp;
  }

  function endOfDay(summary) {
    const body = summary.querySelector('.screen-body');
    const pieces = [...body.children];
    inTurn(pieces, 60, 80);
    const card = moneyCard(summary);
    const stamp = stampOf(summary);
    landStickers(body, pieces);
    if (!card) return;
    const up = 60 + Math.min(pieces.indexOf(card), 6) * 80 + 220;
    countTheDay(card, up);
    const paid = big.payIn(summary, up);
    if (paid) running.push(paid);
    if (!stamp) return;
    const lands = up + MONEY_MS + 60;
    staged(later(stamp, [{ opacity: 0, scale: 2 }, { opacity: 1, scale: 1 }], 170, lands, 'cubic-bezier(0.6, 0, 0.9, 0.5)'));
    // Not filled backwards: that would hold the card still while it is still on its way up.
    staged(card.animate?.([{ translate: '0 0' }, { translate: '0 4px', offset: 0.3 }, { translate: '0 0' }], { delay: lands + 165, duration: 200, easing: 'ease-out' }));
  }

  // A new sticker comes out of the dark in the middle of the screen and lands in the book's row.
  function landStickers(body, pieces) {
    const news = body.querySelector('.new-stickers');
    if (!news) return;
    const from = 60 + Math.min(pieces.indexOf(news), 6) * 80 + 160;
    news.querySelectorAll('.sticker').forEach((sticker, i) => {
      const box = sticker.getBoundingClientRect();
      const x = window.innerWidth / 2 - (box.left + box.width / 2);
      const y = window.innerHeight * 0.4 - (box.top + box.height / 2);
      staged(later(sticker, [{ opacity: 0, translate: `${x}px ${y}px`, scale: 3 }, { opacity: 1, offset: 0.2 }, { opacity: 1, translate: '0 0', scale: 1 }], 560, from + i * 160, 'cubic-bezier(0.5, 0, 0.7, 0.6)'));
      staged(later(sticker.closest('li') || news, [{ scale: 1 }, { scale: 1.06, offset: 0.4 }, { scale: 1 }], 220, from + i * 160 + 560, 'ease-out'));
    });
  }

  // The one word falls, the page feels it, and then it says why. Where the hall is pictured, the
  // word falls as the door slams.
  function eviction(screen) {
    const body = screen.querySelector('.screen-body');
    const [word, ...rest] = body.children;
    const slam = big.eviction(screen);
    big.slam(screen, slam);
    const at = slam || 260;
    staged(later(word, [{ opacity: 0, scale: 1.7 }, { opacity: 1, scale: 1 }], 240, at, 'cubic-bezier(0.6, 0, 0.9, 0.5)'));
    staged(later(body, [{ translate: '0 0' }, { translate: '0 7px', offset: 0.25 }, { translate: '0 0' }], 260, at + 240, 'ease-out'));
    inTurn(rest, at + (slam ? 900 : 500), 180);
  }

  // The screen that lies over everything now, if there is one.
  const topScreen = () => ['full', 'overlay'].map(byId).filter((host) => !host.hidden).map((host) => inFront(host.children)).find(Boolean) || null;

  // The rent's own evening has its moment first, and the card is staged as it goes.
  function dayOver(screen) {
    big.night(screen); // the black can lift before the screen is told of: hang the picture now
    if (stampOf(screen) && big.rent(() => { if (screen.isConnected && !calm()) endOfDay(screen); })) return;
    if (!calm()) endOfDay(screen);
  }

  function cameUp(screen) {
    finish();
    if (screen?.classList.contains('summary')) dayOver(screen);
    else if (calm()) return; // the pictures hang there, still: nothing moves
    else if (!screen) {
      // Back in the room: it comes to rest around you as your eyes open.
      const here = document.querySelector(`.spot[data-spot="${document.querySelector('#spotstrip [aria-current="true"]')?.dataset.spot}"]`);
      for (const layer of here ? here.children : []) moves(layer, [closer(here, layer, 1.05, 10), { translate: '0 0', scale: 1 }], 700);
    } else if (screen.classList.contains('eviction')) eviction(screen);
    else if (screen.classList.contains('morning')) inTurn([...screen.querySelector('.screen-body').children], 60, 80);
  }

  function watchBlack(fade) {
    let black = fade.classList.contains('dark');
    watch(fade, { attributes: true, attributeFilter: ['class'] }, () => {
      const was = black;
      black = fade.classList.contains('dark');
      if (was && !black) cameUp(topScreen());
    });
    for (const type of ['pointerdown', 'keydown']) document.addEventListener(type, finish, { capture: true, passive: true });
  }

  // A screen has come up in its panel (motion.js). `alone` when there was none there before.
  function screenUp(screen, alone) {
    big.screenUp(screen);
    if (screen.classList.contains('station')) watchScale(screen);
    if (screen.classList.contains('trim')) watchTrim(screen);
    if (screen.classList.contains('eviction')) {
      big.eviction(screen); // its picture hangs before the black lifts
      return;
    }
    if (!screen.classList.contains('summary')) return;
    stampOf(screen);
    big.night(screen);
    const body = screen.querySelector('.screen-body');
    if (firstLook(body)) watch(body, { childList: true }, () => stampOf(screen)); // it may be drawn again
    if (alone && !still()) cameUp(screen); // you fell asleep on your feet: no black to wait for
  }

  // The strip that says how a sale ended: the first sales get a moment of their own.
  function watchSales(room) {
    if (!room?.querySelector) return;
    let watching = false;
    const look = () => {
      const receipt = room.querySelector(':scope > .receipt');
      if (!receipt || watching) return;
      watching = true;
      big.watchReceipt(receipt);
    };
    look();
    if (!watching) watch(room, { childList: true }, look);
  }

  const part = (spot, id) => document.querySelector(`.spot[data-spot="${spot}"] [data-part="${id}"]`);
  if (part('door', 'slab')) watchDoor(part('door', 'slab'));
  for (const id of ['can', 'bags']) if (part('table', id)) watchRow(part('table', id));
  watchChoices();
  watchBlack(byId('fade'));
  watchSales(byId('room'));
  return { hold, screenUp };
}
