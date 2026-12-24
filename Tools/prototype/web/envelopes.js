// The shelf of seed envelopes, each marked with the parents' names, mother first. Where there is one
// more than the shelf holds, one is picked to tip out, with a second tap to be sure.
// The rules are the core's: view.envelopes says what is there, and "tip <lot>" throws one away.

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

  const card = ({ lot, name, seeds }, over) => `<article class="envelope">
    <h3>${escapeHtml(name.replaceAll(' x ', ' × '))}</h3>
    <p>${seeds === 1 ? '1 seed' : `${seeds} seeds`}</p>
    ${over ? `<button class="btn" data-tip="${lot}">${asked === lot ? 'Sure? Tap again' : 'Tip it out'}</button>` : ''}
  </article>`;

  const update = (ui) => {
    last = ui;
    const shelf = ui.view.envelopes;
    if (!shelf) return;
    const over = shelf.over > 0;
    if (!over) asked = 0;
    const html = shelf.list.map((one) => card(one, over)).join('');
    if (html === shown) return;
    shown = html;
    list.innerHTML = html;
    said.textContent = over ? `The shelf holds ${HOLDS[shelf.shelf] ?? shelf.shelf}. Pick one to tip out.` : 'Each is marked with its parents, the mother first.';
    done.hidden = over;
  };

  list.addEventListener('click', (event) => {
    const button = event.target.closest('[data-tip]');
    if (!button) return;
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
