// A caller who offers less than you asked: the card under the room, and your answers. How many
// there are goes by why they do it (the core's `push`): three when they try for less, two when the
// bag shows it's thin or when they named their price for good. A dollar apart there is no middle:
// it rounds up to your own price, which would be a sure sale at no cost.

import { bagWeight, escapeHtml } from '../words.js';
import { lastOfferButtons, priceChips } from '../receipt.js';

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

export default function haggle(app) {
  const answer = (choice) => () => app.game.haggle(choice);
  return {
    game: {
      haggle(choice) {
        const reply = app.send(choice);
        if (!reply.ok) app.refuse(reply.why);
        app.settleHands();
        app.draw();
      },
    },
    acts: { hold: answer('hold'), middle: answer('middle'), theirs: answer('theirs') },
    hand() {
      const { view, rules, core, room } = app;
      const caller = view.door.caller;
      if (room.spot !== 'door' || caller?.status !== 'Haggling') return null;
      const words = {
        who: rules.contacts.find((c) => c.row === caller.customer).displayName,
        size: rules.packages.find((p) => p.row === caller.package),
        bag: view.bags.find((b) => b.number === caller.bag),
        fair: rules.fairBagGrams,
      };
      return { over: true, html: haggleCard(caller, words, core) };
    },
  };
}
