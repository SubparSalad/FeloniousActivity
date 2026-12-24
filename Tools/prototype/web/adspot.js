// The one place for an ad: a card of its own after End of the day, before the morning
// (docs/research/ads-and-visitor-counts.md). For now it can only hold our own card for the PC
// game. It is switched off in online.js.
//
// The rules: never on day 1, once a day at most, a clear Close button, and nothing to win by
// looking. The day has ended by then, so it can't cover a knock at the door or a hand game.

import { ONLINE } from './online.js';

const CSS = `
.adspot .screen-body { display: flex; flex-direction: column; justify-content: center; gap: 12px; }
.adspot h1, .adspot p { margin: 0; text-wrap: balance; }
.adspot h1 { font-size: var(--fs-title); line-height: 1.15; }
.adspot a.btn { margin-top: 8px; text-decoration: none; }
`;

function addStyle() {
  if (!document.head || document.getElementById('adspot-css')) return;
  const style = document.createElement('style');
  style.id = 'adspot-css';
  style.textContent = CSS;
  document.head.appendChild(style);
}

function make(tag, className = '', text = '') {
  const node = document.createElement(tag);
  if (className) node.className = className;
  if (text) node.textContent = text;
  return node;
}

function ourCard({ pcGame }) {
  const link = make('a', 'btn wide', 'See the PC game');
  link.setAttribute('href', pcGame);
  link.setAttribute('target', '_blank'); // beside this page, so the run stays open
  link.setAttribute('rel', 'noopener noreferrer');
  return [
    make('p', 'dim small', 'An ad for our own game'),
    make('h1', '', 'Felonious Activity on PC'),
    make('p', '', "The same rented room in full 3D. You walk around it and do everything by hand. It's still being made."),
    link,
  ];
}

export function createAdSpot(game, { switches = ONLINE } = {}) {
  addStyle();
  const root = make('div', 'screen adspot');
  const body = make('div', 'screen-body');
  const foot = make('div', 'screen-foot');
  // Close sits where Wake up was a moment ago, so a second tap by accident closes the ad and
  // doesn't open it.
  const close = make('button', 'btn primary', 'Close, and start the day');
  close.setAttribute('type', 'button');
  let seen; // the game as last drawn
  // A day can end differently under the ad, such as in a game with friends that fell behind.
  close.addEventListener('click', () => (seen?.phase === 'summary' ? game.wake() : game.close()));
  foot.append(close);
  root.append(body, foot);

  // Google's ads get their card here once Google has said yes. Until then that switch shows nothing.
  const filled = switches.adSpot === 'ours' && Boolean(switches.pcGame);
  let shownOn = 0; // the last day it showed on

  return {
    el: root,
    region: 'full',
    pauses: true,
    // Asked when you wake up. False starts the morning at once.
    due: (view) => filled && view.phase === 'summary' && view.summary.day > 1 && view.summary.day !== shownOn,
    opened(ui) {
      seen = ui.view;
      shownOn = ui.view.summary.day;
      body.replaceChildren(...ourCard(switches));
    },
    // Close must never ask for the ad again, whichever day has ended by now.
    update(ui) {
      seen = ui.view;
      if (ui.view.phase === 'summary') shownOn = ui.view.summary.day;
    },
  };
}
