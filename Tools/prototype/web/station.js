// The scale and the bags, close up. Tap the tray to drop buds on the pan, or hold it to
// keep dropping them. The pan gives them back the same way, and a hold seals. The scale's
// own display is the only number: nothing here says whether a sealed bag came out light,
// and nothing but the player's own hand stops a hold at the right weight.

import * as art from './art.js';
import { painter, setHtml, wireHold, wireRepeat } from './dom.js';
import { nextGoal, sizesShown, waysToFill } from './goals.js';
import { bagPiles } from './table.js';
import { capital, escapeHtml, reasonText, sizeText } from './words.js';

const GRABS = [['handful', 'Handful'], ['pinch', 'Pinch'], ['crumb', 'Crumb']];
const HANDFULS_FROM = 14; // grams: a half and up start with handfuls, or it is a hundred pinches

// The size to weigh next: that of the first order, by the time of its knock, that a bag still has
// to be weighed for and can be. It is the one the goal strip asks for. Empty where there is none.
function sizeWanted({ view, rules }) {
  const orders = view.orders.filter((o) => ['Accepted', 'AtDoor'].includes(o.status)).sort((a, b) => a.visitMinute - b.visitMinute);
  const ways = waysToFill(view, rules.packages, orders);
  return orders.find((o) => ways.get(o.id)?.tray)?.package || '';
}

export function createStation(game) {
  const paint = painter();
  const root = document.createElement('div');
  root.className = 'station';
  root.innerHTML = `
    <div class="station-top">
      <div class="seg-row"><span class="seg-name">Making</span><div class="seg" data-at="sizes"></div></div>
      <div class="orders small" data-at="orders"></div>
    </div>
    <div class="station-table">
      <div class="station-board">
      <svg viewBox="0 0 360 372" preserveAspectRatio="xMidYMax meet" aria-hidden="true">
        <path d="M-200 -400 H560 V400 H-200 Z" fill="#6a5f52"/><path d="M-200 92 H560 M-200 252 H560" stroke="#5f5549" stroke-width="2"/>
        <g data-part="tray"></g>
        <g data-part="bags"></g>
        <g data-part="scale"></g>
        <g data-part="drop"></g>
      </svg>
      <button class="zone pan-zone" data-act="take" tabindex="-1" aria-label="Take buds back"></button>
      <button class="zone tray-zone" data-act="add" tabindex="-1" aria-label="Add buds to the pan"></button>
      </div>
      <div class="tray-tabs" data-at="trays"></div>
    </div>
    <div class="station-foot">
      <div class="seg-row"><span class="seg-name">Grab</span><div class="seg" data-at="grabs"></div></div>
      <div class="pair"><button class="btn" data-act="take" data-at="take">Take back</button><button class="btn primary" data-act="add" data-at="add">Tap or hold to add</button></div>
      <div class="pair"><button class="btn quiet" data-act="away">Step away</button><button class="btn fills" data-at="seal"><span data-label data-press="Press to seal">Hold to seal</span></button></div>
    </div>`;
  const at = (name) => root.querySelector(`[data-at="${name}"]`);

  let grab = 'pinch';
  let big = false; // whether the size showing is a half or more, so the grab changes with it, once
  let ui = null;
  let sealed = 0; // the label of the bag just made, for its little hop

  function draw() {
    const { view, rules, core } = ui;
    const { scale } = view;
    const trays = view.trays.filter((t) => t.where === 'table');
    const tray = trays.find((t) => t.key === scale.tray);
    const nowBig = scale.targetGrams >= HANDFULS_FROM;
    if (nowBig !== big) grab = nowBig ? 'handful' : 'pinch';
    big = nowBig;

    setHtml(at('sizes'), sizesShown(view, rules.packages).map((p) => `<button data-act="size" data-row="${p.row}" aria-pressed="${p.row === scale.size}">${sizeText(p.grams)}</button>`).join(''));
    setHtml(at('grabs'), GRABS.map(([row, name]) => `<button data-act="grab" data-row="${row}" aria-pressed="${row === grab}">${name}</button>`).join(''));
    const orders = view.orders.filter((o) => !['Texted', 'Offered'].includes(o.status));
    const nameOf = (row) => rules.contacts.find((c) => c.row === row)?.displayName || row;
    const texted = view.orders.find((o) => o.status === 'Texted');
    setHtml(at('orders'), orders.length ? `<span class="dim">To fill:</span> ${orders.map((o) => {
      const size = rules.packages.find((p) => p.row === o.package);
      return `<span class="nowrap">${escapeHtml(nameOf(o.customer))}, ${escapeHtml(size.displayName)}, ${core.clockText(o.visitMinute)}</span>`;
    }).join('<br>')}` : `<span class="dim">No orders to fill. ${texted ? `Answer ${escapeHtml(nameOf(texted.customer))}'s text on your phone` : 'Watch your phone for a text'}</span>`);
    // Two harvests of the same product are told apart by a number, oldest first.
    const trayName = (t) => {
      const alike = trays.filter((other) => other.kind === t.kind && other.product === t.product);
      return (t.product || 'Your harvest') + (alike.length > 1 ? ` ${alike.indexOf(t) + 1}` : '');
    };
    // An emptied tray drops out of the row, unless it is the one being weighed from.
    const tabs = trays.filter((t) => t.grams > 0 || t.key === scale.tray);
    const buttons = tabs.length > 1 ? tabs.map((t) => `<button data-act="tray" data-row="${t.key}" aria-pressed="${t.key === scale.tray}">${escapeHtml(trayName(t))}</button>`).join('') : '';
    // An empty tray says what comes next: what is on the pan, another tray, or the goal strip's
    // line, which the scale covers.
    let words = '';
    if (!tray || tray.grams <= 0) {
      const next = scale.reading > 0 ? 'Seal the pan, or take it back'
        : trays.some((t) => t.grams > 0 && !t.damp) ? 'Pick another tray below' : nextGoal(ui).text;
      words = `<p class="dim small center" style="width: 100%; margin: 0 0 4px">Nothing left on the tray. ${escapeHtml(next)}</p>`;
    }
    setHtml(at('trays'), words + buttons);

    paint(root, 'tray', [tray && tray.key, tray && Math.ceil(tray.grams * 2)], () => (tray
      ? `<g transform="translate(180 356)">${tray.kind === 'stash' ? `<g transform="translate(-134 -14) scale(1.35)">${art.jar(0)}</g>` : ''}<g transform="translate(${tray.kind === 'stash' ? 28 : 0} 0) scale(1.85)">${art.tray(tray.grams, Number(tray.key.replace(/\D/g, '')) || 3)}</g></g>` : ''));
    paint(root, 'scale', [scale.reading, scale.exact, scale.targetGrams], () => {
      // Ten grams fill the pan. A half or an ounce goes on heaping up above that.
      const heap = Math.max(0, scale.reading - 10);
      const pieces = Math.min(26, Math.ceil(scale.reading * 2.6)) + Math.min(30, Math.ceil(heap * 1.6));
      return `<g transform="translate(180 244) scale(2.5)">
        <ellipse cx="0" cy="-34" rx="42" ry="10" fill="#9aa4b0" stroke="#c5ccd6"/><ellipse cx="0" cy="-35" rx="36" ry="7.4" fill="#aeb7c2"/>
        <g transform="translate(0 -34)">${art.buds(pieces, 44 + Math.min(14, heap), 13 + Math.min(16, heap * 0.8), 21, 5)}</g>
        <path d="M-46 0 L-39 -26 C-20 -21 20 -21 39 -26 L46 0 Z" fill="#525a65" stroke="#8a94a1"/>
        <rect x="-31" y="-20" width="62" height="17" rx="2.5" fill="${scale.exact ? '#d4f8ba' : '#a9c7a0'}" stroke="${scale.exact ? '#ffffff' : '#6f8a68'}" stroke-width="${scale.exact ? 1.4 : 0.7}"/>
        <text x="3" y="-6.6" text-anchor="end" font-size="13.5" font-weight="700" fill="#16200f" style="font-family: var(--mono)">${scale.reading.toFixed(1)}</text>
        <text x="5" y="-6.6" font-size="7" font-weight="700" fill="#16200f">g</text>
        <text x="28.5" y="-12.5" text-anchor="end" font-size="4.6" fill="#33432b">TARGET</text>
        <text x="28.5" y="-5.8" text-anchor="end" font-size="6.8" font-weight="700" fill="#33432b" style="font-family: var(--mono)">${scale.targetGrams.toFixed(1)}</text></g>`;
    });
    const piles = bagPiles(view.bags);
    const gap = Math.min(62, 272 / Math.max(1, piles.length - 1));
    paint(root, 'bags', [piles, sealed], () => piles.map((pile, i) => {
      const size = rules.packages.find((p) => p.row === pile.size);
      const hop = pile.numbers.includes(sealed) ? ' class="hop"' : '';
      const stamp = hop ? '<g transform="translate(22 -40)"><g class="seal-stamp"><circle r="11" fill="#7cc48b" stroke="#101215" stroke-width="1.5"/><path d="M-5 0.5 l3.5 3.5 l6.5 -7.5" fill="none" stroke="#101215" stroke-width="2.6" stroke-linecap="round" stroke-linejoin="round"/></g></g>' : '';
      const down = 74 + (art.bagScale(size.grams) - 1) * 40; // a bigger bag sits lower, its tag stays on screen
      return `<g transform="translate(${44 + i * gap} ${down})"><g${hop}>${art.bag(pile.product, size.displayName, 1.1 * art.bagScale(size.grams), pile.grade, pile.cutDay)}</g>${stamp}${pile.numbers.length > 1 ? `<g transform="translate(20 ${pile.grade ? -40 : -56})"><circle r="10" fill="#101215" stroke="#f3f1ec"/><text y="4" text-anchor="middle" font-size="11" font-weight="700" fill="#f3f1ec">${pile.numbers.length}</text></g>` : ''}</g>`;
    }).join(''));

    const addWhy = !tray ? 'NothingToWeigh' : tray.grams <= 0 ? 'TrayEmpty' : view.can.seal === 'Damp' ? 'Damp' : '';
    const button = (name, why) => {
      const node = at(name);
      node.setAttribute('aria-disabled', String(Boolean(why)));
      node.title = why ? reasonText(why) : '';
    };
    button('add', addWhy);
    button('take', scale.reading <= 0 ? 'PanEmpty' : '');
    at('seal').setAttribute('aria-disabled', String(Boolean(view.can.seal)));
  }

  // One grab: the core decides how much a pinch really was.
  function move(verb) {
    const reply = game.send(`${verb} ${grab}`);
    if (reply.ok) game.sound('Buds');
    else game.refuse(reply.why);
    return reply.ok;
  }

  // The buttons, and the tray and the pan themselves: a tap is one grab, and holding goes on
  // grabbing at one steady beat, slow enough to let go in time.
  const hands = [...root.querySelectorAll('[data-act="add"], [data-act="take"]')].map((button) => wireRepeat(button, {
    delay: () => ui.rules.tuning.HoldGrabDelayMs,
    every: () => ui.rules.tuning.HoldGrabEveryMs,
    onStep: () => move(button.dataset.act),
  }));

  root.addEventListener('click', (event) => {
    const button = event.target.closest('[data-act]');
    if (!button) return;
    const { act, row } = button.dataset;
    if (act === 'size') { game.send(`size ${row}`); game.sound('Tap'); }
    if (act === 'grab') { grab = row; game.sound('Tap'); draw(); }
    if (act === 'tray') { const reply = game.send(`tray ${row}`); if (!reply.ok) game.refuse(reply.why); }
    if (act === 'away') game.close();
  });

  const seal = wireHold(at('seal'), {
    ms: () => ui.rules.tuning.HoldSealMs,
    settings: game.settings,
    onDone: () => {
      const reply = game.send('seal');
      if (!reply.ok) game.refuse(reply.why);
    },
  });

  return {
    el: root,
    region: 'room',
    opened(next) {
      ui = next;
      sealed = 0;
      seal.relabel();
      // Nothing chosen, or nothing left in it: start weighing from a tray with buds straight away.
      const trays = ui.view.trays.filter((t) => t.where === 'table');
      const chosen = trays.find((t) => t.key === ui.view.scale.tray);
      const usedUp = !chosen || (chosen.grams <= 0 && ui.view.scale.reading <= 0);
      let now = ui.view;
      const pick = (t) => { now = game.send(`tray ${t.key}`).view || now; };
      if (usedUp && trays.length) pick(trays.find((t) => t.grams > 0) || trays[0]);
      // Damp buds can't be bagged: with an empty pan, go on to a tray that can.
      for (const t of trays.filter((other) => other.grams > 0)) {
        if (now.can.seal !== 'Damp' || now.scale.reading > 0) break;
        pick(t);
      }
      // And on the size somebody is waiting for. Buds on the pan were weighed for the size showing.
      const size = sizeWanted(ui);
      if (size && size !== ui.view.scale.size && ui.view.scale.reading <= 0) game.send(`size ${size}`);
      draw();
    },
    update(next) {
      ui = next;
      draw();
    },
    closed() {
      for (const hand of hands) hand.stop();
    },
    bagSealed(number) {
      sealed = number;
      if (ui) draw();
    },
  };
}
