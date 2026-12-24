// A card over the whole game, for when it can't be played as it is: the phone is held
// sideways, or another tab has taken the run over. The day waits behind it.

import { deletedElsewhere } from './settings.js';

const CARDS = {
  sideways: `<svg viewBox="0 0 64 64" aria-hidden="true"><rect x="20" y="8" width="24" height="48" rx="5" fill="none" stroke="currentColor" stroke-width="3"/><path d="M28 50 h8" stroke="currentColor" stroke-width="3" stroke-linecap="round"/></svg>
    <h2>Turn your phone upright</h2><p class="dim">The game waits for you.</p>`,
  elsewhere: `<h2>This game is open in another tab</h2><p class="dim">Only one tab can keep your run. This one has stopped.</p>
    <button class="btn primary" type="button" data-act="here">Play here instead</button>`,
  deleted: `<h2>This run was deleted in another tab</h2><p class="dim">Everything was deleted there, so this game has stopped.</p>
    <button class="btn primary" type="button" data-act="here">Back to the title</button>`,
};

// The shape of the page says short and wide. The screen itself has the last word: a keyboard
// or a frame around the page can make an upright phone look sideways from in here.
const wideAndShort = window.matchMedia('(orientation: landscape) and (max-height: 520px) and (pointer: coarse)');
// A tablet lying down with its keyboard up is short too, so the card is for phone-sized screens.
const phoneSized = () => Math.min(window.screen.width, window.screen.height) <= 520;
const sideways = () => wideAndShort.matches && phoneSized() && !window.screen.orientation?.type.startsWith('portrait');

export function createCover({ el, game, takenOver, deleted, onCover, onHere }) {
  let shown = '';
  function check() {
    // Once deleted, only a fresh page will do (below), whatever the other tab does next.
    if (shown === 'deleted') return;
    const next = takenOver() ? (deleted() ? 'deleted' : 'elsewhere') : sideways() ? 'sideways' : '';
    if (next === shown) return;
    shown = next;
    el.hidden = !next;
    el.innerHTML = next ? CARDS[next] : '';
    game.inert = Boolean(next);
    if (next) onCover();
  }
  // After "Delete everything" in another tab, this page still holds what was deleted, such as the
  // sticker book with its names, and would write it back with its next run. So it starts over: at
  // the button on the card, or at once where there is no card to read, such as on the title.
  el.addEventListener('click', (event) => {
    if (!event.target.closest('[data-act="here"]')) return;
    if (shown === 'deleted') window.location.reload();
    else onHere();
  });
  wideAndShort.addEventListener('change', check);
  window.screen.orientation?.addEventListener('change', check);
  window.addEventListener('resize', check);
  window.addEventListener('storage', (event) => {
    check(); // another tab took the run, or deleted it
    if (deletedElsewhere(event) && shown !== 'deleted') window.location.reload();
  });
  document.addEventListener('visibilitychange', check);
  check();
  return { check, get shown() { return shown; } };
}
