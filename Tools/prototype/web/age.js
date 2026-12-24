// The question before the title screen: are you an adult? The game is about cannabis, so a
// website of its own should ask (docs/research/ads-and-visitor-counts.md). It is switched off
// in online.js. Yes is remembered on this device. No is not, and leaves a card with no
// buttons, so the page has to be opened again.

import { ONLINE } from './online.js';
import { store as realStore } from './settings.js';

export const ADULT = 'fa.adult';

// A legal check may change these words.
const WORDS = {
  heading: 'This game is for adults',
  story: "It's a made-up story about growing and selling cannabis.",
  question: 'Are you an adult where you live?',
  yes: "Yes, I'm an adult",
  no: 'No',
  refusedHeading: 'This one is for adults only',
  refusedText: 'Thanks for being honest. You can close this page.',
};

const CSS = `
.age .title-top p { margin-top: 12px; }
.age h1, .age p { text-wrap: balance; } /* no single word left on the last line */
.age h1:focus { outline: none; } /* focus is only there so a screen reader reads it out */
/* A low, wide window on a computer: a smaller heading, so both answers are in view. */
@media (orientation: landscape) and (max-height: 520px) {
  .age.title h1 { margin-top: 0; font-size: min(calc(var(--fs-title) * 1.15), 36px); }
  .age .title-top p { margin-top: 6px; }
  .age .stack { margin-bottom: 0; }
}
`;

function addStyle() {
  if (!document.head || document.getElementById('age-css')) return;
  const style = document.createElement('style');
  style.id = 'age-css';
  style.textContent = CSS;
  document.head.appendChild(style);
}

function make(tag, className = '', text = '') {
  const node = document.createElement(tag);
  if (className) node.className = className;
  if (text) node.textContent = text;
  return node;
}

export function createAge(game, { switches = ONLINE, store = realStore } = {}) {
  addStyle();
  const root = make('div', 'screen title age');
  let refused = false;
  let unkept = false; // the browser couldn't keep a Yes, so it counts until the page closes

  const answer = (words, run) => {
    const button = make('button', 'btn wide', words);
    button.setAttribute('type', 'button');
    button.addEventListener('click', run);
    return button;
  };
  const yes = () => {
    store.write(ADULT, true);
    unkept = store.read(ADULT) !== true;
    game.close();
  };
  const no = () => {
    refused = true;
    draw();
  };

  function draw() {
    const heading = make('h1', '', refused ? WORDS.refusedHeading : WORDS.heading);
    heading.setAttribute('tabindex', '-1');
    const top = make('div', 'title-top');
    top.append(heading, make('p', 'dim', refused ? WORDS.refusedText : WORDS.story));
    if (refused) {
      root.replaceChildren(top);
      heading.focus();
      return;
    }
    const answers = make('div', 'stack');
    answers.append(make('p', '', WORDS.question), answer(WORDS.yes, yes), answer(WORDS.no, no));
    root.replaceChildren(top, answers);
  }

  return {
    el: root,
    region: 'full',
    pauses: true,
    due: () => Boolean(switches.ageQuestion) && !unkept && store.read(ADULT) !== true,
    opened: draw,
    update() {},
    // After "Delete everything" the question is asked again, also where nothing can be stored.
    forget() { unkept = false; refused = false; },
  };
}
