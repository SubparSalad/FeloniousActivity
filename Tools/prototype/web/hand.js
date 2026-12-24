// The bar under the room: what you're holding, who is waiting at the door, or what a part
// (registry.js) has to put there instead.

import * as art from './art.js';
import { setHtml } from './dom.js';
import { bagWeight, capital, escapeHtml } from './words.js';

// What can be held besides a bag: its name, its drawing, how big to draw it, and the words
// under the name.
const ITEMS = {
  soil: ['Soil bag', () => art.soilBag(), 0.62],
  seeds: ['Seed packet', () => art.seedPacket(1), 1],
  can: ['Watering can', () => art.can(), 0.86, (app) => (app.room.spot !== 'closet' ? 'For the pot in the closet' : '')],
  stash: ['Stash jar', () => art.jar(8), 0.82, () => 'Take it to the table'],
};

export function createHand(app, bar, parts) {
  const items = { ...ITEMS, ...parts.claimed('held', Object.keys(ITEMS)) };
  const acts = {
    down: () => app.game.putDown(),
    table: () => app.room.goTo('table'),
    ...parts.claimed('acts', ['down', 'table']),
  };
  bar.addEventListener('click', (event) => {
    const button = event.target.closest('[data-act]');
    if (button) acts[button.dataset.act]?.(button);
  });

  return function drawHand(now) {
    const { view, page, rules, room } = app;
    const caller = view.door.caller;
    const size = (row) => rules.packages.find((p) => p.row === row);
    const card = parts.ask('hand', now); // a part's card lies over the room
    let html = card ? card.html : '';
    if (!card && page.held) {
      let name = '';
      let more = '';
      let drawing_ = '';
      if (page.heldBag) {
        const bag = view.bags.find((b) => b.number === page.heldBag);
        name = bag.product;
        const { displayName, grams } = size(bag.size);
        more = [capital(displayName), bagWeight(bag.grams, grams, rules.fairBagGrams), bag.grade].filter(Boolean).join(' · ');
        drawing_ = `<g transform="translate(0 20) scale(0.7)">${art.bag(bag.product, size(bag.size).displayName, 1, bag.grade, bag.cutDay)}</g>`;
      } else {
        const [words, picture, scale, hint] = items[page.held];
        name = words;
        more = hint ? hint(app) : '';
        drawing_ = `<g transform="translate(0 18) scale(${scale})">${picture()}</g>`;
      }
      html = `<div class="held"><svg viewBox="-24 -24 48 48" aria-hidden="true">${drawing_}</svg><span><strong>${escapeHtml(name)}</strong>${more ? `<em class="${page.heldBag ? '' : 'hint'}">${escapeHtml(more)}</em>` : ''}</span>
      ${page.held === 'stash' ? '<button class="btn small" data-act="table">To the table</button>' : `<button class="btn small" data-act="down"${page.pouring ? ' style="visibility:hidden" disabled' : ''}>Put down</button>`}</div>`; // hidden, not gone, while pouring: the bar keeps its height under the finger
    } else if (!card && room.spot === 'door' && caller) {
      const who = rules.contacts.find((c) => c.row === caller.customer);
      html = `<div class="held"><span><strong>${escapeHtml(who.displayName)} wants ${escapeHtml(size(caller.package).displayName)}</strong><em class="hint">${view.bags.length ? 'Your bags are on the table' : 'Nothing is bagged yet'}</em></span><button class="btn small" data-act="table">${view.bags.length ? 'Get a bag' : 'To the table'}</button></div>`;
    }
    setHtml(bar, html);
    bar.hidden = !html;
    // A card over the room is one to settle: nothing behind it needs touching.
    bar.classList.toggle('over', Boolean(card?.over));
  };
}
