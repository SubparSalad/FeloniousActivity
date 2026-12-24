// A caller who offers less than you asked: the card under the room, and your two answers.

import { escapeHtml } from '../words.js';
import { lastOfferButtons, priceChips } from '../receipt.js';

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
    acts: { hold: answer('hold'), middle: answer('middle') },
    hand() {
      const { view, rules, core, room } = app;
      const caller = view.door.caller;
      if (room.spot !== 'door' || caller?.status !== 'Haggling') return null;
      const who = rules.contacts.find((c) => c.row === caller.customer);
      const size = rules.packages.find((p) => p.row === caller.package);
      const buttons = caller.final ? lastOfferButtons(caller, core) : `<button class="btn" data-act="hold">Hold your price<small>${core.moneyText(caller.askCents)} · may walk away</small></button>
      <button class="btn" data-act="middle">Meet in the middle<small>${core.moneyText(caller.middleCents)} · a sure sale</small></button>`;
      return {
        over: true,
        html: `<div class="haggle"><p>${escapeHtml(who.displayName)} offers <strong>${core.moneyText(caller.offerCents)}</strong> for ${escapeHtml(size.displayName)}.</p>
      ${priceChips(caller.story, core)}<div class="pair">${buttons}</div></div>`,
      };
    },
  };
}
