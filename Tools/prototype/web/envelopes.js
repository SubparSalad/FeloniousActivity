// The shelf of seed envelopes, each marked with the parents' names, mother first, or with the name
// the player gave the cross. A seed is planted from here into a pot with soil and no plant. Where
// there is one envelope more than the shelf holds, one is picked to tip out, with a second tap to be sure.
// The rules are the core's: view.envelopes says what is there, "sow <lot>" plants and "tip <lot>" throws away.

import { potsOf } from './pots.js';
import { escapeHtml } from './words.js';

const HOLDS = ['no', 'one', 'two', 'three', 'four', 'five'];

export default function envelopesScreen(app, root) {
  const css = document.createElement('link');
  css.rel = 'stylesheet';
  css.href = new URL('./envelopes.css', import.meta.url).href;
  document.head.append(css);

  root.classList.add('envelopes');
  root.innerHTML = `<div class="screen-head"><h2>Seed envelopes</h2></div>
    <div class="screen-body"><p class="envelopes-said" data-said></p><div class="envelopes-shelf" data-list></div></div>
    <div class="screen-foot"><button class="btn primary" data-done>Put them away</button></div>`;
  const said = root.querySelector('[data-said]');
  const list = root.querySelector('[data-list]');
  const done = root.querySelector('[data-done]');
  let shown = '';
  let asked = 0; // the envelope that has had its first tap
  let last = null;

  const crossed = (name) => escapeHtml(name.replaceAll(' x ', ' × '));
  // The pots a seed can go in now.
  const ready = (view) => potsOf(view).filter((one) => one.pot?.soil && !one.pot.planted);

  const card = ({ lot, name, of, generation, seeds }, over, pots, several) => `<article class="envelope">
    <h3>${crossed(name)}</h3>
    ${of ? `<p class="envelope-of">${crossed(of)}</p>` : ''}
    <p>${generation ? `F${generation} · ` : ''}${seeds === 1 ? '1 seed' : `${seeds} seeds`}</p>
    ${over ? `<button class="btn" data-tip="${lot}">${asked === lot ? 'Sure? Tap again' : 'Tip it out'}</button>`
    : `<div class="envelope-pots">${pots.map((key) => `<button class="btn" data-sow="${lot}" data-pot="${key}">${several ? `Plant in pot ${key.slice(3)}` : 'Plant one'}</button>`).join('')}</div>`}
  </article>`;

  const update = (ui) => {
    last = ui;
    const shelf = ui.view.envelopes;
    if (!shelf) return;
    const over = shelf.over > 0;
    if (!over) asked = 0;
    const pots = ready(ui.view).map((one) => one.key);
    const several = potsOf(ui.view).length > 1;
    const html = shelf.list.map((one) => card(one, over, pots, several)).join('');
    const words = over ? `The shelf holds ${HOLDS[shelf.shelf] ?? shelf.shelf}. Pick one to tip out.`
      : !shelf.list.length ? 'The shelf is empty.'
        : pots.length ? 'Each is marked with its parents, the mother first.'
          : `To plant one, ${several ? 'a pot' : 'the pot'} needs soil and no plant.`;
    if (html + words === shown) return;
    shown = html + words;
    list.innerHTML = html;
    said.textContent = words;
    done.hidden = over;
  };

  // Back to the closet, to the pot it went into.
  function sow(lot, key) {
    const reply = app.send(`sow ${lot}${last.view.pots ? ` ${key}` : ''}`);
    if (!reply.ok) { app.refuse(reply.why); return; }
    app.sound.play('Pat');
    app.screens.trim.forget(key);
    app.seen();
    app.game.back();
    app.game.focusPot(key);
  }

  list.addEventListener('click', (event) => {
    const button = event.target.closest('[data-tip]');
    if (!button) {
      const plant = event.target.closest('[data-sow]');
      if (plant) sow(Number(plant.dataset.sow), plant.dataset.pot);
      return;
    }
    const lot = Number(button.dataset.tip);
    if (asked !== lot) {
      asked = lot;
      update(last);
      return;
    }
    asked = 0;
    const reply = app.send(`tip ${lot}`);
    if (reply.ok) app.sound.play('Paper'); else app.refuse(reply.why);
    app.draw();
  });
  done.addEventListener('click', () => {
    app.seen();
    app.game.back();
  });

  return {
    opened(ui) {
      asked = 0;
      shown = '';
      update(ui);
    },
    update,
  };
}
