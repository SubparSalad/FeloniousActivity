// The card at the end of a run: three stars, the three goals behind them, a few
// numbers, and one button. A finished run can keep playing; an evicted one starts over.
//
// It takes a plain object and reads nothing from the game, so whoever joins it to the
// page decides where the numbers come from (resultModel says which are used). Every
// field but `ending` may be missing: its row is left out, and a goal nobody judged
// says so instead of counting as missed. Everything is written as text, never as HTML.
//
// Buds are judged in grade words only. No score or percentage is ever shown.

import { gramsText } from './words.js';

const GOALS = [
  ['keptRoom', 'Rent on time'],
  ['goodBud', 'Quality bud'],
  ['earnedEnough', 'Earned enough'],
];
// The game's grade words, worst to best. Anything else handed in stays off the card.
const GRADES = ['Shake', 'Mids', 'Good', 'Loud', 'Exotic'];
const HEADLINES = ['Still standing', 'Scraped by', 'Solid run', 'Clean sweep'];
const MARKS = { met: ['Met', 'M5 13 l4.5 4.5 l10 -11'], missed: ['Missed', 'M6 6 l12 12 M18 6 l-12 12'], unknown: ['Not counted', 'M6 12 h12'] };
const STAR = 'M50 6 L62.6 34.6 L93.7 37.8 L70.4 58.6 L77 89.2 L50 73.4 L23 89.2 L29.6 58.6 L6.3 37.8 L37.4 34.6 Z';

const isNumber = (v) => typeof v === 'number' && Number.isFinite(v);
const count = (v) => (isNumber(v) && v >= 0 ? Math.round(v).toLocaleString('en-US') : '');
const words = (v) => (typeof v === 'string' ? v.trim() : isNumber(v) ? String(v) : '');
const money = (usd) => {
  if (!isNumber(usd)) return '';
  const cents = Number.isInteger(usd) ? 0 : 2;
  return `${usd < 0 ? '−' : ''}$${Math.abs(usd).toLocaleString('en-US', { minimumFractionDigits: cents, maximumFractionDigits: cents })}`;
};
const grams = (v) => (isNumber(v) && v >= 0 ? gramsText(v) : '');
const scored = (text) => /%|percent|\bscor(e[ds]?|ing)\b/i.test(text);

// What the card says, as plain data. A stat is { label, value, bad? }.
export function resultModel(result) {
  const r = result || {};
  const evicted = r.ending === 'Evicted';
  const goals = GOALS.map(([key, name]) => {
    const state = r[key] === true ? 'met' : r[key] === false ? 'missed' : 'unknown';
    return { key, name, state, word: MARKS[state][0], detail: '' };
  });
  // A star for each goal met, as in the game's rule, so the stars and the headline never argue
  // with the goals under them. A number handed in counts only when no goal was judged. An
  // evicted run has none.
  const judged = goals.some((g) => g.state !== 'unknown');
  const handed = isNumber(r.stars) ? Math.max(0, Math.min(3, Math.round(r.stars))) : 0;
  const stars = evicted ? 0 : judged ? goals.filter((g) => g.state === 'met').length : handed;
  const [rent, bud, earned] = goals;

  const paid = count(r.rentsPaid);
  const due = count(r.rentsDue);
  if (due === '0') rent.detail = 'No rent came due';
  else if (paid) {
    rent.detail = due ? `Rent paid ${paid} of ${due}` : `Rents paid: ${paid}`;
    // All paid in the end and still no star reads as a mistake unless it says why.
    if (rent.state === 'missed' && !evicted && paid === due) rent.detail += ', but late';
  }

  // A best bud graded Good can pass or miss the star, so the words say which it did.
  const grade = GRADES.includes(r.bestGrade) ? r.bestGrade : '';
  if (r.harvests === 0) bud.detail = 'Nothing harvested';
  else if (grade && bud.state === 'missed') bud.detail = `Your best: ${grade}, not quite there`;
  else if (grade) bud.detail = `Your best: ${grade}`;

  const got = money(r.earnedUSD);
  if (got) earned.detail = money(r.targetUSD) ? `${got} earned, goal ${money(r.targetUSD)}` : `${got} earned`;

  const stats = [];
  const stat = (label, value, bad = false) => { if (value) stats.push({ label, value, bad }); };
  stat('In the jar', money(r.cashUSD));
  stat('Harvests', count(r.harvests));
  stat('Sold', [count(r.bags) && `${count(r.bags)} ${r.bags === 1 ? 'bag' : 'bags'}`, grams(r.grams)].filter(Boolean).join(' · '));
  stat('Still unsold', grams(r.leftGrams));
  stat('Customers lost', count(r.customersLost), r.customersLost > 0);
  stat('Nights rent was late', count(r.lateNights), r.lateNights > 0);
  for (const line of Array.isArray(r.lines) ? r.lines : []) {
    const item = line || {};
    const label = words(item.label);
    const value = words(item.value);
    if (label && !scored(label) && !scored(value)) stat(label, value);
  }

  const day = count(r.day);
  return {
    evicted,
    stars,
    // Said only when a goal shows as met under three empty stars.
    starsNote: evicted && goals.some((g) => g.state === 'met') ? 'No stars after an eviction.' : '',
    tone: evicted ? 'evicted' : `stars-${stars}`,
    kicker: [day && `Day ${day}`, evicted ? 'The room is gone' : 'Run finished'].filter(Boolean).join(' · '),
    headline: evicted ? 'Evicted' : HEADLINES[stars],
    note: words(r.note),
    goals,
    stats,
    button: evicted ? 'Start over' : 'Keep playing',
  };
}

const CSS = `
.result-card { outline: none; overflow: hidden; }
.result-card .screen-body { padding-top: calc(14px + env(safe-area-inset-top, 0px)); text-align: center; overflow-wrap: anywhere; }
.result-card .screen-body:focus-visible { outline: 2px solid var(--focus); outline-offset: -4px; }
.result-card .screen-body > * + *, .result-card .result-head > * + * { margin-top: 10px; }
.result-card .result-kicker { margin: 0; color: var(--dim); font-size: var(--fs-small); font-weight: 600; }
.result-card h1 { margin-top: 4px; font-size: min(calc(var(--fs-title) * 1.45), 13vw); }
.result-card.stars-3 { background: radial-gradient(120% 55% at 50% 0%, #4a3810 0%, var(--panel) 70%); }
.result-card.stars-3 h1 { color: var(--focus); }
.result-card.evicted { background: radial-gradient(120% 55% at 50% 0%, #4a1f17 0%, var(--panel) 70%); box-shadow: inset 0 6px 0 var(--bad); }
.result-card.evicted h1 { color: var(--bad); text-transform: uppercase; letter-spacing: 0.06em; }
.result-stars { display: flex; justify-content: center; align-items: flex-end; gap: 6px; }
.result-star { width: 76px; height: 76px; overflow: visible; }
.result-star:nth-child(2) { width: 98px; height: 98px; margin-bottom: 10px; }
.result-star path { fill: none; stroke: var(--world-line); stroke-width: 4; stroke-dasharray: 7 6; stroke-linejoin: round; }
.result-star.won path { fill: var(--focus); stroke: #ffe09a; stroke-dasharray: none; }
.result-star.won { animation: result-pop 0.45s cubic-bezier(0.2, 1.6, 0.4, 1) both; filter: drop-shadow(0 0 10px rgba(242, 177, 52, 0.45)); }
.result-star:nth-child(1).won { animation-delay: 0.25s; }
.result-star:nth-child(2).won { animation-delay: 0.65s; }
.result-star:nth-child(3).won { animation-delay: 1.05s; }
@keyframes result-pop { from { opacity: 0; transform: scale(0.2) rotate(-35deg); } to { opacity: 1; transform: none; } }
.result-note { margin-bottom: 0; font-size: var(--fs-caption); }
.result-card .result-why { margin-bottom: 0; color: var(--dim); font-size: var(--fs-small); }
.result-card ul, .result-card dl { margin: 0; padding: 0; list-style: none; text-align: left; }
/* The mark stands in the left padding. The word takes the right while there's room for it, and drops below when there isn't, so no name has to break inside a word. */
.result-goal { position: relative; display: flex; flex-wrap: wrap; align-items: center; align-content: center; column-gap: 10px; min-height: 49px; padding: 8px 10px 8px 50px; border: 1.5px solid #2c3037; border-radius: 12px; background: var(--panel-2); }
.result-goal + .result-goal { margin-top: 6px; }
.result-goal svg { position: absolute; left: 10px; top: calc(50% - 15px); width: 30px; height: 30px; padding: 4px; border-radius: 50%; fill: none; stroke: currentColor; stroke-width: 3.4; stroke-linecap: round; stroke-linejoin: round; }
.result-goal .result-what { flex: 1 1 8em; min-width: 0; }
.result-goal strong, .result-goal small { display: block; }
.result-goal small { color: var(--dim); font-size: var(--fs-small); }
.result-goal .result-word { margin-left: auto; font-weight: 700; font-size: var(--fs-small); }
/* Bigger text: the word moves up beside the name, so the line under it gets the width. */
:root.ts-large .result-goal .result-what, :root.ts-largest .result-goal .result-what { display: contents; }
:root.ts-large .result-goal strong, :root.ts-largest .result-goal strong { flex: 1 1 auto; }
:root.ts-large .result-goal .result-word, :root.ts-largest .result-goal .result-word { order: 1; }
:root.ts-large .result-goal small, :root.ts-largest .result-goal small { order: 2; flex: 1 0 100%; }
.result-goal.met { border-color: var(--good); }
.result-goal.met svg, .result-goal.met .result-word { color: var(--good); }
.result-goal.met svg { background: rgba(111, 183, 233, 0.18); }
.result-goal.missed { border-style: dashed; border-color: var(--bad); }
.result-goal.missed svg, .result-goal.missed .result-word { color: var(--bad); }
.result-goal.unknown svg, .result-goal.unknown .result-word { color: var(--dim); }
.result-card .rows { grid-template-columns: minmax(0, 1fr); }
/* A label and its value share a line while both fit. When they don't, the value goes under it. */
.result-row { display: flex; flex-wrap: wrap; align-items: baseline; column-gap: 12px; }
.result-card .rows dt { min-width: 0; color: var(--dim); }
.result-card .rows dd { margin: 0 0 0 auto; min-width: 0; text-align: right; font-weight: 600; }
/* More below the fold: the last line fades and an arrow sits on the edge, until you get there. */
.result-card .screen-foot { position: relative; }
.result-more { position: absolute; left: 0; right: 0; bottom: 100%; display: flex; justify-content: center; align-items: flex-end; height: 40px; background: linear-gradient(transparent, var(--panel)); pointer-events: none; }
.result-more svg { width: 44px; height: 18px; margin-bottom: -9px; padding: 2px 10px; border: 1.5px solid var(--world-line); border-radius: 9px; background: var(--panel-3); fill: none; stroke: var(--text); stroke-width: 3; stroke-linecap: round; stroke-linejoin: round; }
.result-card .screen-foot .btn { flex-basis: 100%; min-height: 56px; font-size: calc(var(--fs-body) * 1.2); }
.result-card .screen-foot .btn:focus-visible { outline: 2px solid var(--focus); outline-offset: 3px; } /* the amber border alone is there with or without focus */
:root.calm .result-star.won { animation: none; }
@media (prefers-reduced-motion: reduce) { .result-star.won { animation: none; } }
@media (max-height: 700px) {
  .result-star { width: 60px; height: 60px; }
  .result-star:nth-child(2) { width: 76px; height: 76px; margin-bottom: 8px; }
}
/* A phone held sideways: the headline and stars on the left and the goals beside them, so all three are
   in view. Bigger text doesn't fit side by side, and goes back to one column by itself. The page stays
   480px wide however wide the screen is, so nothing here is sized by the screen's width. */
@media (orientation: landscape) and (max-height: 520px) {
  .result-card .screen-body { display: flex; flex-wrap: wrap; align-content: flex-start; align-items: flex-start; gap: 10px 12px; padding-top: calc(8px + env(safe-area-inset-top, 0px)); }
  .result-card .screen-body > * + * { margin-top: 0; }
  .result-card .result-head { flex: 1 1 11em; min-width: 0; }
  .result-card .screen-body > ul { flex: 1 1 16em; min-width: 0; }
  .result-card .screen-body > .card { flex: 1 0 100%; }
  .result-card h1 { font-size: min(calc(var(--fs-title) * 1.2), 40px); }
  .result-star { width: 48px; height: 48px; }
  .result-star:nth-child(2) { width: 62px; height: 62px; margin-bottom: 6px; }
  .result-goal { align-items: baseline; padding-top: 5px; padding-bottom: 5px; }
  .result-goal .result-what { display: contents; }
  .result-goal strong { flex: 1 1 auto; }
  .result-goal .result-word { order: 1; }
  .result-goal small { order: 2; flex: 1 0 100%; }
  .result-card .screen-foot { padding-top: 8px; padding-bottom: calc(8px + env(safe-area-inset-bottom, 0px)); }
  .result-card .screen-foot .btn { min-height: 44px; }
}
`;

function addStyle() {
  if (!document.head || document.getElementById('resultcard-css')) return;
  const style = document.createElement('style');
  style.id = 'resultcard-css';
  style.textContent = CSS;
  document.head.appendChild(style);
}

function make(tag, className = '', text = '') {
  const node = document.createElement(tag);
  if (className) node.className = className;
  if (text) node.textContent = text;
  return node;
}

// A drawing that says nothing to a screen reader: the words beside it do.
function drawing(className, box, d) {
  const svg = document.createElementNS('http://www.w3.org/2000/svg', 'svg');
  svg.setAttribute('class', className);
  svg.setAttribute('viewBox', box);
  svg.setAttribute('aria-hidden', 'true');
  svg.setAttribute('focusable', 'false');
  const path = document.createElementNS('http://www.w3.org/2000/svg', 'path');
  path.setAttribute('d', d);
  svg.appendChild(path);
  return svg;
}

let made = 0; // for ids that stay apart if a second card is ever made

// `show(result)` draws the card. `opened()` is for the page's screen list: it moves focus
// in, and also draws if it is handed a result. The button calls its callback once each time
// the card is drawn or opened, so a card that comes up again is never a dead end. It ignores
// presses for the first `tapGuardMs`: a tap meant for what was there before would answer the
// card unread.
export function createResultCard({ onKeepPlaying, onStartOver, tapGuardMs = 400 } = {}) {
  addStyle();
  made += 1;
  const id = `result-${made}`;
  const root = make('div', 'screen result-card');
  root.setAttribute('role', 'dialog');
  root.setAttribute('aria-modal', 'true');
  root.setAttribute('aria-labelledby', `${id}-title`);
  // Each goal by itself: the list's own name would be read instead of what's in it.
  root.setAttribute('aria-describedby', [`${id}-stars`, `${id}-why`, ...GOALS.map(([key]) => `${id}-${key}`)].join(' '));
  root.setAttribute('tabindex', '-1');
  const body = make('div', 'screen-body');
  body.setAttribute('tabindex', '0'); // so a keyboard can scroll it on a small phone
  const foot = make('div', 'screen-foot');
  const more = make('div', 'result-more'); // says there is more below, to the eye only
  more.setAttribute('aria-hidden', 'true');
  more.appendChild(drawing('', '0 0 24 14', 'M4 3 l8 8 l8 -8'));
  const button = make('button', 'btn primary');
  button.setAttribute('type', 'button');
  foot.append(more, button);
  root.append(body, foot);

  let evicted = false;
  let pressed = false;
  let readyAt = 0;
  const arm = () => {
    pressed = false;
    readyAt = performance.now() + tapGuardMs;
  };
  button.addEventListener('click', () => {
    if (pressed || performance.now() < readyAt) return;
    pressed = true;
    const call = evicted ? onStartOver : onKeepPlaying;
    if (call) call();
  });
  // The body ends in 16px of padding, which is nothing to miss.
  const cueMore = () => { more.hidden = !(body.scrollHeight - body.clientHeight - body.scrollTop > 20); };
  body.addEventListener('scroll', cueMore, { passive: true });
  // Turning the phone changes the size of the body, and bigger text the size of what's in it.
  const watch = typeof ResizeObserver === 'function' ? new ResizeObserver(cueMore) : null;
  // Tab stays on the card: the numbers, then the button, and round again.
  root.addEventListener('keydown', (event) => {
    if (event.key !== 'Tab') return;
    event.preventDefault();
    const stops = [body, button];
    const at = stops.indexOf(document.activeElement);
    stops[at < 0 ? (event.shiftKey ? 1 : 0) : 1 - at].focus();
  });

  function show(result) {
    const model = resultModel(result);
    evicted = model.evicted;
    root.className = `screen result-card ${model.tone}`;

    const kicker = make('p', 'result-kicker', model.kicker);
    const title = make('h1', '', model.headline);
    title.id = `${id}-title`;
    const top = make('div');
    top.append(kicker, title);

    const stars = make('div', 'result-stars');
    stars.id = `${id}-stars`;
    stars.setAttribute('role', 'img');
    stars.setAttribute('aria-label', `${model.stars} of 3 stars`);
    for (let i = 0; i < 3; i += 1) stars.appendChild(drawing(`result-star${i < model.stars ? ' won' : ''}`, '0 0 100 96', STAR));

    const goals = make('ul');
    goals.setAttribute('aria-label', 'Star goals');
    for (const goal of model.goals) {
      const what = make('span', 'result-what');
      what.appendChild(make('strong', '', goal.name));
      if (goal.detail) what.appendChild(make('small', '', goal.detail));
      const item = make('li', `result-goal ${goal.state}`);
      item.id = `${id}-${goal.key}`;
      item.append(drawing('', '0 0 24 24', MARKS[goal.state][1]), what, make('span', 'result-word', goal.word));
      goals.appendChild(item);
    }

    const head = make('div', 'result-head');
    head.append(top, stars);
    if (model.starsNote) {
      const why = make('p', 'result-why', model.starsNote);
      why.id = `${id}-why`;
      head.appendChild(why);
    }
    if (model.note) head.appendChild(make('p', 'result-note line', model.note));
    const parts = [head, goals];
    if (model.stats.length) {
      const list = make('dl', 'rows');
      for (const { label, value, bad } of model.stats) {
        const row = make('div', 'result-row');
        row.append(make('dt', '', label), make('dd', bad ? 'bad' : '', value));
        list.appendChild(row);
      }
      const card = make('div', 'card');
      card.appendChild(list);
      parts.push(card);
    }
    body.replaceChildren(...parts);
    button.textContent = model.button;
    body.scrollTop = 0;
    if (watch) {
      watch.disconnect();
      for (const node of [body, ...parts]) watch.observe(node);
    }
    cueMore();
    arm();
  }

  return {
    el: root,
    region: 'full',
    pauses: true,
    show,
    opened(result) {
      if (result && result.ending) show(result);
      body.scrollTop = 0;
      cueMore();
      arm();
      root.focus({ preventScroll: true });
    },
    update() {},
  };
}
