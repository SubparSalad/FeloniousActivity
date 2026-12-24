// The price at the door. A bag in your hand that the scale calls off can go at the agreed price
// or at a price for what it weighs. And a caller who offers less than you asked: the card under the
// room, and your answers. How many
// there are goes by why they do it (the core's `push`): three when they try for less, two when the
// bag shows it's thin or when they named their price for good. A dollar apart there is no middle:
// it rounds up to your own price, which would be a sure sale at no cost.

import { bagWeight, escapeHtml } from '../words.js';
import { lastOfferButtons, priceChips } from '../receipt.js';

// The card comes up where the button just pressed was, so a second tap isn't an answer to it.
const DOUBLE_TAP_MS = 400;

const button = (act, name, money, what) => `<button class="btn" data-act="${act}">${name}<small>${money} · ${what}</small></button>`;

export function haggleCard(caller, { who, size, bag, fair }, core) {
  const money = core.moneyText;
  const hold = button('hold', 'Hold your price', money(caller.askCents), 'may walk away');
  const thin = caller.push === 'thin';
  const buttons = caller.final ? lastOfferButtons(caller, core)
    : thin ? hold + button('theirs', 'Charge what it weighs', money(caller.offerCents), 'a sure sale')
      : hold + (caller.push && caller.middleCents >= caller.askCents ? '' : button('middle', 'Meet in the middle', money(caller.middleCents), 'a sure sale'))
        + (caller.push ? button('theirs', 'Let them have it', money(caller.offerCents), 'what they offer') : '');
  const offer = `${escapeHtml(who)} offers <strong>${money(caller.offerCents)}</strong>`;
  const what = thin && bag ? `for what's in the bag: ${bagWeight(bag.grams, size.grams, fair)}` : `for ${escapeHtml(size.displayName)}`;
  return `<div class="haggle"><p>${offer} ${what}.</p>
      ${priceChips(caller.story, core)}<div class="pair">${buttons}</div></div>`;
}

// The bag in your hand isn't what they ordered, and it's your choice what to ask for it.
export function weighedCard(caller, held, { size, bag, fair }, core) {
  const money = core.moneyText;
  return `<div class="haggle"><p>This bag: ${bagWeight(bag.grams, size.grams, fair)}.</p>
      <div class="pair">${button('agreed', 'Agreed price', money(caller.bagPriceCents), held.thin ? 'more than it weighs' : 'the extra is a present')}${
  button('weighed', 'What it weighs', money(held.cents), held.thin ? 'a fair price' : 'they may say no')}</div></div>`;
}

export default function haggle(app) {
  let showing = ''; // which card is up
  let since = 0;    // and from when
  const meant = (act) => () => { if (performance.now() - since >= DOUBLE_TAP_MS) act(); };
  const answer = (choice) => meant(() => app.game.haggle(choice));
  return {
    game: {
      haggle(choice) {
        const reply = app.send(choice);
        if (!reply.ok) app.refuse(reply.why);
        app.settleHands();
        app.draw();
      },
      // Handing over the held bag, asking for what it weighs.
      handWeighed() {
        const number = app.page.heldBag;
        const reply = app.send(`offer ${number} weighed`);
        if (!reply.ok) { app.refuse(reply.why); return; }
        app.sound.play('PickUp', 'bag');
        if (!app.view.bags.some((b) => b.number === number)) app.page.held = '';
        app.draw();
      },
    },
    acts: {
      hold: answer('hold'), middle: answer('middle'), theirs: answer('theirs'),
      agreed: meant(() => app.game.handOver()), weighed: meant(() => app.game.handWeighed()),
    },
    hand() {
      const { view, rules, core, room, page } = app;
      const caller = view.door.caller;
      const held = caller?.status === 'AtDoor' ? caller.weighed?.find((w) => w.bag === page.heldBag) : null;
      if (room.spot !== 'door' || (caller?.status !== 'Haggling' && !held)) { showing = ''; return null; }
      const card = held ? `bag ${caller.order} ${held.bag}` : `haggle ${caller.order}`;
      if (card !== showing) { showing = card; since = performance.now(); }
      const words = {
        who: rules.contacts.find((c) => c.row === caller.customer).displayName,
        size: rules.packages.find((p) => p.row === caller.package),
        bag: view.bags.find((b) => b.number === (held ? held.bag : caller.bag)),
        fair: rules.fairBagGrams,
      };
      return { over: true, html: held ? weighedCard(caller, held, words, core) : haggleCard(caller, words, core) };
    },
  };
}
