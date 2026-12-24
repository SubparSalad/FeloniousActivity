// The phone, in your hand: a home page, the texts, and your price.
//
// The game keeps running while you look at it, and the row of places stays in
// view, so a knock can still reach you.

import { labelTape } from './bud.js';
import { setHtml } from './dom.js';
import { canFill, nextGoal, sizesShown } from './goals.js';
import { valReply } from './parts/tin.js';
import { ORDER_STATUS, capital, escapeHtml, reasonText, sizeText } from './words.js';

const DOUBLE_TAP_MS = 400;    // a second tap this soon after a text opens wasn't meant for its buttons

export function createPhone(game) {
  const root = document.createElement('div');
  root.className = 'phone';
  root.innerHTML = `
    <div class="phone-body">
      <div class="phone-status"><span data-at="time"></span><span data-at="day"></span></div>
      <div class="phone-title"><button class="btn quiet back" data-act="back" aria-label="Back">‹</button><h2 data-at="title"></h2></div>
      <div class="phone-page" data-at="page"></div>
      <button class="btn primary putdown next-text" data-act="next" hidden></button>
      <button class="btn putdown" data-act="down">Put the phone down</button>
    </div>`;
  const at = (name) => root.querySelector(`[data-at="${name}"]`);

  let page = 'home';      // home, thread or price
  let contact = '';
  let draft = null;       // the price you are about to set, in cents
  let ui = null;
  let openedAt = 0;       // when the text on the page came up
  let wanted = '';        // the page to come up on, when something else sent you here
  let keyboard = false;   // the last thing used was a keyboard, not a finger or a mouse
  let offering = 0;       // the order whose smaller bags are showing
  document.addEventListener('keydown', () => { keyboard = true; }, true);
  document.addEventListener('pointerdown', () => { keyboard = false; }, true);

  const nameOf = (row) => {
    const found = ui.rules.contacts.find((c) => c.row === row);
    return found ? found.contactName || found.displayName : row;
  };
  const threadOf = (row) => ui.view.phone.threads.find((t) => t.contact === row);

  // Nobody has written yet: say so, and what to do meanwhile (the goal strip's own line, which
  // the phone covers).
  const noTexts = () => `<p class="dim no-texts">No texts yet<br><span class="small">${escapeHtml(nextGoal(ui).text)}</span></p>`;

  // Under a text about a bag: the label of the jar or the harvest it was filled from.
  function labelOf(key) {
    const tray = key && ui.view.trays.find((t) => t.key === key);
    return tray && tray.story ? labelTape(tray.story.label, ui.core, true) : '';
  }

  // A small label above a text when it came on another day or much later.
  function stamp(minute) {
    const now = ui.view.clock.minute;
    const day = Math.floor(now / 1440) - Math.floor(minute / 1440);
    const when = day === 0 ? 'Today' : day === 1 ? 'Yesterday' : ui.core.dayText(minute);
    return `${when} ${ui.core.clockText(minute)}`;
  }

  // Short of what they asked for: "Offer less", then a button for each smaller bag you could fill,
  // with its price. With only one to offer, the button says it straight away.
  function lessButtons(order) {
    const bags = order.less || [];
    if (!bags.length) return '';
    const what = (bag) => ui.rules.packages.find((p) => p.row === bag.size).displayName;
    const button = (bag, words) => `<button class="btn wide" data-act="offer-bag" data-id="${order.id}" data-size="${bag.size}">${escapeHtml(words)} · ${ui.core.moneyText(bag.priceCents)}</button>`;
    if (bags.length === 1) return `<div class="less">${button(bags[0], `Offer ${what(bags[0])}`)}</div>`;
    if (offering !== order.id) return `<div class="less"><button class="btn wide" data-act="offer-less" data-id="${order.id}">Offer less</button></div>`;
    return `<div class="less"><p class="dim small">Offer them:</p>${bags.map((bag) => button(bag, capital(what(bag)))).join('')}</div>`;
  }

  // They want it for less, by text: the same three answers as at the door. A dollar apart there is
  // no middle, as at the door.
  function pushButtons(order) {
    const { push } = order;
    if (!push) return '';
    const button = (how, words, cents) => `<button class="btn wide" data-act="reply" data-id="${order.id}" data-how="${how}">${words} · ${ui.core.moneyText(cents)}</button>`;
    return `<div class="less"><p class="small">They want it for less. Say nothing and you hold your price.</p>${
      button('hold', 'Hold your price', push.askCents)}${push.middleCents < push.askCents ? button('middle', 'Meet in the middle', push.middleCents) : ''}${
      button('theirs', 'Let them have it', push.offerCents)}</div>`;
  }

  function orderCard(order) {
    const size = ui.rules.packages.find((p) => p.row === order.package);
    const texted = order.status === 'Texted';
    const cannot = reasonText(ui.view.can.accept);
    // Saying yes is still the player's call: there may be a plant to cut before the knock.
    // With a smaller bag to offer, the card says you're short, so Accept needn't say it again.
    const offerable = Boolean(order.less);
    const short = texted && (offerable || (!cannot && !canFill(ui.view, ui.rules.packages, order)));
    const answer = texted
      ? `${short ? '<p class="small bad">Not enough bud for this one yet</p>' : ''}<div class="pair"><button class="btn primary" data-act="accept" data-id="${order.id}" ${cannot ? 'aria-disabled="true"' : ''}>Accept${cannot && !offerable ? `<small>${escapeHtml(cannot)}</small>` : ''}</button>
         <button class="btn" data-act="decline" data-id="${order.id}">Decline</button></div>${lessButtons(order)}`
      : `<p class="status ${order.status === 'Sold' ? 'good' : ''}">${escapeHtml(ORDER_STATUS[order.status] || order.status)}${order.status === 'Offered' ? '<span class="thinking-dots"><i>.</i><i>.</i><i>.</i></span>' : ''}</p>${pushButtons(order)}`;
    return `<div class="order ${texted ? 'open' : ''}">
      <p class="order-size"><strong>${escapeHtml(capital(size.displayName))}</strong> · ${sizeText(size.grams)}</p>
      <p class="dim small">Knocks around ${ui.core.clockText(order.visitMinute)}</p>
      <p class="dim small">Your price: ${ui.core.moneyText(order.bagPriceCents)}</p>${answer}</div>`;
  }

  // The newest text of a thread in one line, saying when it was yours.
  const preview = (entry) => `${entry.mine ? 'You: ' : ''}${escapeHtml(ui.core.text(entry.line))}`;

  const PAGES = {
    home() {
      const { phone } = ui.view;
      const newest = phone.threads[0];
      const last = newest && newest.entries[newest.entries.length - 1];
      // The clock is filled in after: drawing the page again every minute would take the
      // button from under a mouse that is pressing it.
      return `<p class="phone-clock" data-at="clock"></p>
        ${last ? `<button class="notice" data-act="thread" data-contact="${escapeHtml(newest.contact)}"><strong>${escapeHtml(nameOf(newest.contact))}</strong><span>${preview(last)}</span></button>` : noTexts()}
        <div class="apps">
          <button class="app texts" data-act="texts"><span>Texts</span>${phone.unread ? `<b>${phone.unread}</b>` : ''}</button>
          <button class="app price" data-act="price"><span>Price</span></button>
        </div>`;
    },
    texts() {
      const { threads } = ui.view.phone;
      if (!threads.length) return noTexts();
      return threads.map((t) => {
        const last = t.entries[t.entries.length - 1];
        return `<button class="notice" data-act="thread" data-contact="${escapeHtml(t.contact)}"><strong>${escapeHtml(nameOf(t.contact))}${t.unread ? ` <b class="badge">${t.unread}</b>` : ''}</strong><span>${preview(last)}</span></button>`;
      }).join('');
    },
    thread() {
      const thread = threadOf(contact);
      if (!thread) return '';
      let before = -999;
      return thread.entries.map((entry) => {
        const label = entry.minute - before > 90 ? `<p class="stamp">${stamp(entry.minute)}</p>` : '';
        before = entry.minute;
        return `${label}<p class="bubble ${contact === 'Pruitt' ? 'mono' : ''}${entry.mine ? ' mine' : ''}">${escapeHtml(ui.core.text(entry.line))}</p>${labelOf(entry.about)}${entry.order ? orderCard(entry.order) : ''}`;
      }).join('') + (contact === 'Val' ? valReply(ui.view, ui.core) : '');
    },
    price() {
      const { price, packages, tuning } = ui.rules;
      const now = ui.view.phone.priceCents;
      if (draft === null) draft = now;
      const share = (draft - price.minCents) / (price.maxCents - price.minCents);
      const sizes = sizesShown(ui.view, packages);
      const cheaper = sizes.filter((s) => s.share < 1).map((s) => `${s.displayName} at ${Math.round(s.share * 100)}%`);
      return `<p class="dim center">Your price per gram</p>
        <p class="price-big">${ui.core.moneyText(draft)}</p>
        <p class="dim center small">Now: ${ui.core.moneyText(now)}</p>
        <div class="price-row"><button class="btn step" data-act="less" aria-label="Lower">−</button>
          <input type="range" data-act="slide" aria-label="Price per gram" min="${price.minCents}" max="${price.maxCents}" step="${tuning.PriceStepCents}" value="${draft}" style="--share:${share}">
          <button class="btn step" data-act="more" aria-label="Raise">+</button></div>
        <div class="price-ends dim small"><span>${ui.core.moneyText(price.minCents)}</span><span>${ui.core.moneyText(price.maxCents)}</span></div>
        <table class="price-table"><thead><tr><th>A bag at this price</th><th></th><th>On the street</th></tr></thead><tbody>
        ${sizes.map((p) => `<tr data-row="${p.row}"><td>${escapeHtml(capital(p.displayName))} · ${sizeText(p.grams)}</td><td><strong>${ui.core.moneyText(p.bagCents[draft])}</strong></td><td class="dim">${ui.core.moneyText(p.streetCents)}</td></tr>`).join('')}</tbody></table>
        ${cheaper.length ? `<p class="dim center small">Big bags go cheaper a gram: ${cheaper.join(', ')} of your price</p>` : ''}
        <button class="btn primary wide" data-act="set" ${draft === now ? 'disabled' : ''}>${draft === now ? 'This is your price' : 'Set price'}</button>
        <p class="dim center small">Counts from your next yes</p>`;
    },
  };

  const TITLES = { home: () => '', texts: () => 'Texts', thread: () => nameOf(contact), price: () => 'Price' };

  function draw(scroll = false) {
    if (!ui) return;
    const time = ui.core.clockText(ui.view.clock.minute);
    const show = (name) => { const node = at(name); if (node && node.textContent !== time) node.textContent = time; };
    show('time');
    const day = ui.core.dayText(ui.view.clock.minute);
    if (at('day').textContent !== day) at('day').textContent = day;
    const title = TITLES[page]();
    if (at('title').textContent !== title) at('title').textContent = title;
    root.dataset.page = page;
    // The slider is being dragged: redrawing it would drop it from under the finger.
    if (page === 'price' && sliding) return;
    const changed = setHtml(at('page'), PAGES[page]());
    show('clock');
    // Somebody else has written too: the glow is off by now, so say so here.
    const waiting = page === 'thread' && ui.view.phone.threads.find((t) => t.unread && t.contact !== contact);
    const next = root.querySelector('.next-text');
    next.hidden = !waiting;
    if (waiting) {
      const label = `Next text: ${nameOf(waiting.contact)}`;
      if (next.textContent !== label) next.textContent = label;
      next.dataset.contact = waiting.contact;
    }
    if (changed && scroll) at('page').scrollTop = at('page').scrollHeight;
    return changed;
  }

  // Somebody on a keyboard always has a button under Enter. Picking the phone up takes the keyboard
  // off whatever it covers. After that it is taken only when nothing has it: the button it was on
  // went away with its page. (The game's own choice on opening can be a button that is hidden.)
  function keepKeyboard(pickedUp = false) {
    if (!keyboard || !root.isConnected) return;
    const on = document.activeElement;
    const usable = (button) => button.getClientRects().length > 0 && !button.disabled;
    const elsewhere = on && on !== document.body && !(root.contains(on) && !usable(on));
    if (elsewhere && !pickedUp) return;
    // The smaller bags after "Offer less" (a second Enter must not say yes to the full one), then an
    // order to answer, then a text to open, then the next unread one, then putting it down. A lone
    // "Offer an eighth" that was there from the start doesn't come before Accept.
    const sizes = offering && `[data-at="page"] [data-act="offer-bag"][data-id="${offering}"]`;
    const best = [sizes, '[data-at="page"] .btn.primary', '[data-at="page"] .notice', '.next-text', '[data-act="down"]']
      .map((selector) => selector && root.querySelector(selector)).find((button) => button && usable(button));
    if (best) best.focus({ preventScroll: true });
  }

  function openThread(row) {
    contact = row;
    page = 'thread';
    offering = 0;
    openedAt = performance.now();
    const thread = threadOf(row);
    if (thread && thread.unread) game.send(`read ${row}`);
    draw(true);
    at('page').scrollTop = at('page').scrollHeight;
  }

  let sliding = false;
  root.addEventListener('input', (event) => {
    if (event.target.dataset.act !== 'slide') return;
    draft = Number(event.target.value);
    // Update the words around the slider by hand and leave the slider alone.
    const share = (draft - ui.rules.price.minCents) / (ui.rules.price.maxCents - ui.rules.price.minCents);
    event.target.style.setProperty('--share', share);
    at('page').querySelector('.price-big').textContent = ui.core.moneyText(draft);
    at('page').querySelectorAll('.price-table tbody tr').forEach((row) => {
      const size = ui.rules.packages.find((p) => p.row === row.dataset.row);
      row.children[1].firstChild.textContent = ui.core.moneyText(size.bagCents[draft]);
    });
  });
  root.addEventListener('pointerdown', (event) => { if (event.target.dataset.act === 'slide') sliding = true; });
  for (const type of ['pointerup', 'pointercancel', 'change']) {
    root.addEventListener(type, () => {
      if (!sliding && type !== 'change') return; // a keyboard moves the slider without a pointer
      sliding = false;
      draw();
    });
  }

  root.addEventListener('click', (event) => {
    const button = event.target.closest('[data-act]');
    if (!button) return;
    const { act } = button.dataset;
    const step = ui.rules.tuning.PriceStepCents;
    const { minCents, maxCents } = ui.rules.price;
    if (act === 'slide') return;
    const answers = ['accept', 'decline', 'offer-less', 'offer-bag', 'reply', 'val'].includes(act);
    if (answers && performance.now() - openedAt < DOUBLE_TAP_MS) return;
    if (act !== 'down') game.sound('Tap');
    if (act === 'down') { game.close(); return; }
    if (act === 'back') { page = page === 'thread' ? 'texts' : 'home'; draft = null; }
    if (act === 'texts') page = 'texts';
    if (act === 'price') { page = 'price'; draft = null; game.send('saw prices'); }
    if (act === 'thread' || act === 'next') { openThread(button.dataset.contact); keepKeyboard(); return; }
    if (act === 'less') draft = Math.max(minCents, draft - step);
    if (act === 'more') draft = Math.min(maxCents, draft + step);
    if (act === 'set') { game.send(`price ${draft}`); draft = null; }
    if (act === 'accept') {
      if (button.getAttribute('aria-disabled') === 'true') { game.sound('Refuse'); return; }
      game.send(`accept ${button.dataset.id}`);
      openedAt = performance.now(); // a push can come back where Accept was: a double tap mustn't answer it
    }
    if (act === 'reply') game.send(`reply ${button.dataset.id} ${button.dataset.how}`);
    if (act === 'decline') game.send(`decline ${button.dataset.id}`);
    if (act === 'val') game.valAnswer(button.dataset.answer);
    // The sizes come up where the finger is, so the second tap of a double tap must not pick one.
    if (act === 'offer-less') { offering = Number(button.dataset.id); openedAt = performance.now(); button.blur(); }
    if (act === 'offer-bag') game.send(`less ${button.dataset.id} ${button.dataset.size}`);
    draw(answers);
    keepKeyboard();
  });

  return {
    el: root,
    region: 'room',
    // Before opening it: come up on the price page, and leave any unread text unread.
    toPrice() { wanted = 'price'; },
    // Picking it up opens the newest text you haven't read, or the home page.
    opened(next) {
      ui = next;
      draft = null;
      const unread = ui.view.phone.threads.find((t) => t.unread);
      if (wanted) {
        page = wanted;
        wanted = '';
        draw();
        if (page === 'price') game.send('saw prices');
      } else if (unread) openThread(unread.contact);
      else { page = 'home'; draw(); }
      keepKeyboard(true);
    },
    // Put down, it is on its home page again. Left on somebody's texts, it would mark their next
    // one as read on the way back into your hand, before it has picked what to open.
    closed() {
      page = 'home';
      contact = '';
    },
    update(next) {
      const before = ui && threadOf(contact) ? threadOf(contact).entries.length : 0;
      // A push that has just arrived brings its buttons up under a finger. In a friend's room that
      // is after the host answers, so the guard starts here as well.
      const pushes = (seen) => (seen?.view.phone.threads || []).reduce((count, t) => count + t.entries.filter((entry) => entry.order?.push).length, 0);
      if (ui && pushes(next) > pushes(ui)) openedAt = performance.now();
      ui = next;
      const thread = page === 'thread' && threadOf(contact);
      if (thread && thread.unread) game.send(`read ${contact}`);
      // A new text or a lapsed order can take away the button the keyboard was on.
      if (draw(Boolean(thread && thread.entries.length !== before))) keepKeyboard();
    },
  };
}
