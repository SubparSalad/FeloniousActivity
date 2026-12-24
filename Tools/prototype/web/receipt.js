// The price told as it was made: what the best bud this lamp can grow would fetch, what each
// step took off it, and what this one is worth. The close look (bud.js) and the door share
// it. At the door there are also the chips over a haggle, and the strip that says how a sale
// ended.

import { escapeHtml } from './words.js';

const STAY_MS = 6000;   // how long the strip stays, not counting the time a finger is on it
const LEAST_MS = 1500;  // and the least it has left once the finger lifts

// Each way a step can go: the word beside the step's name, and the words that stand alone.
// A step that went fine but still cost a little has a word of its own, so no tick claims more
// than the money says.
const KINDS = {
  Grow: { Fine: ['Fine'], Nearly: ['Nearly right'], Dry: ['Too dry', 'Grown too dry'], Soaked: ['Too wet', 'Grown too wet'], Hungry: ['Went hungry', 'Grown hungry'], Burnt: ['Burnt tips', 'Burnt tips'], Dim: ['Weak light', 'Weak light'], Airy: ['Broken nights', 'Loose, leafy buds'], Seeded: ['Went to seed', 'Seeds in the bud'], Uneven: ['Uneven care', 'Uneven care'] },
  Cut: { Fine: ['On time'], Nearly: ['Nearly on time'], Early: ['Too early', 'Cut early'], Late: ['Too late', 'Cut late'] },
  Trim: { Fine: ['Clean'], Nearly: ['Nearly clean'], Rough: ['Rough', 'Rough trim'] },
};
const kindWords = (step) => (KINDS[step.cause] || {})[step.kind === 'Fine' && step.cents < 0 ? 'Nearly' : step.kind] || [step.kind, `${step.cause}: ${step.kind}`];

// A tick for what went well and a point-down triangle for what cost money, so neither leans
// on its colour.
const MARKS = {
  fine: '<svg class="why-mark" viewBox="0 0 16 16" aria-hidden="true"><circle cx="8" cy="8" r="7" fill="none" stroke="currentColor" stroke-width="1.6"/><path d="M4.5 8.3 l2.4 2.4 l4.6 -5" fill="none" stroke="currentColor" stroke-width="2.2"/></svg>',
  loss: '<svg class="why-mark" viewBox="0 0 16 16" aria-hidden="true"><path d="M1 3 H15 L8 15 Z" fill="currentColor"/></svg>',
};

// Money without cents it doesn't need: $49, $7.40.
export const dollars = (core, cents) => core.moneyText(cents).replace(/\.00$/, '');

const change = (core, cents) => (cents ? `${cents < 0 ? '−' : '+'}${dollars(core, Math.abs(cents))}` : '');

function packageName(rules, row) {
  const found = rules.packages.find((p) => p.row === row);
  return found ? found.displayName : String(row).toLowerCase();
}

// The drawing is long, and nobody sees a bud before a run is under way, so it comes down at
// the first touch (main.js). Until then, and where it never arrives, its place on the card stays empty.
const BUD_VIEW = '0 0 360 400';
let drawing = null;
let coming = null;
export function loadBudPictures() {
  coming ??= import('./closeups/bud.js').then((made) => { drawing = made; }, () => { coming = null; });
  return coming;
}

// view crops the drawing for a small picture: left, top, width, height.
export function budPicture(look, kind, view = BUD_VIEW) {
  return `<svg class="${kind}" viewBox="${view}" aria-hidden="true">${drawing ? drawing.budCloseUp(look || {}) : ''}</svg>`;
}

// A bar of money: the part still there, the part this step took (striped), and where
// ordinary bud's price falls.
function bar(scale, keep, lost = 0, usual = 0) {
  const share = (cents) => `${Math.max(0, Math.min(100, (cents / scale) * 100)).toFixed(1)}%`;
  return `<span class="money-bar" aria-hidden="true"><i class="money-kept" style="width:${share(keep)}"></i>${lost > 0 ? `<i class="money-lost" style="left:${share(keep)};width:${share(lost)}"></i>` : ''}${usual ? `<i class="money-usual" style="left:${share(usual)}"></i>` : ''}</span>`;
}

// From the best this lamp can grow, down through the steps, to this bud. The stash jar was
// never grown here, so it has no steps: only what it's worth, beside ordinary bud.
export function priceStack(story, core, rules) {
  const price = story && story.price;
  if (!price) return '';
  const steps = price.steps || [];
  const scale = Math.max(price.bestCents, price.usualCents, price.worthCents, 1);
  let running = price.bestCents;
  const rows = steps.map((step) => {
    const before = running;
    running += step.cents;
    const fine = step.kind === 'Fine';
    return `<li class="${fine ? 'fine' : 'loss'}">${MARKS[fine ? 'fine' : 'loss']}<span class="what"><strong>${escapeHtml(step.cause)}</strong> ${escapeHtml(kindWords(step)[0])}</span><b>${change(core, step.cents)}</b>${step.cents >= 0 ? '' : bar(scale, running, before - running)}</li>`;
  }).join('');
  return `<ol class="price-stack">
    ${steps.length ? `<li class="best"><span class="what">Best this lamp can grow</span><b>${dollars(core, price.bestCents)}</b>${bar(scale, price.bestCents)}</li>${rows}` : ''}
    <li class="total"><span class="what">This bud: <strong>${dollars(core, price.worthCents)}</strong> ${escapeHtml(packageName(rules, price.package))}</span>${bar(scale, price.worthCents, 0, price.usualCents)}</li>
    <li class="usual-row"><i class="usual-key" aria-hidden="true"></i><span class="what">Ordinary bud: ${dollars(core, price.usualCents)}</span></li>
  </ol>`;
}

// The same story in a few small pieces: the grade, and each step that cost money. Spans, so
// that they can sit inside a button.
export function priceChips(story, core) {
  if (!story) return '';
  const steps = (story.price && story.price.steps) || [];
  const lost = steps.filter((step) => step.kind !== 'Fine');
  const chips = story.grade ? [`<span class="grade">${escapeHtml(story.grade)}</span>`] : [];
  for (const step of lost) chips.push(`<span class="loss">${MARKS.loss}<span>${escapeHtml(kindWords(step)[1])} ${change(core, step.cents)}</span></span>`);
  const slips = steps.filter((step) => step.kind === 'Fine').reduce((sum, step) => sum + step.cents, 0);
  if (slips < 0) chips.push(`<span class="loss">${MARKS.loss}<span>Small slips ${change(core, slips)}</span></span>`);
  else if (steps.length && !lost.length) chips.push(`<span class="fine">${MARKS.fine}<span>Nothing went wrong</span></span>`);
  return chips.length ? `<span class="why">${chips.join('')}</span>` : '';
}

// The haggle's two buttons once they have named their price for good. They stay where
// "Hold your price" and "Meet in the middle" were, and send the same two words.
export function lastOfferButtons(caller, core) {
  return `<button class="btn" data-act="hold">No deal<small>they'll leave</small></button>
    <button class="btn" data-act="middle">Take ${dollars(core, caller.offerCents)}<small>their only offer</small></button>`;
}

// How a sale ended, in one line.
export function saleWords(cue, core, rules) {
  const contact = rules.contacts.find((c) => c.row === cue.customer);
  const who = contact ? contact.displayName : cue.customer;
  return cue.result === 'Sold' ? `${who} paid ${dollars(core, cue.paidCents)}` : `${who} left. You asked ${dollars(core, cue.askCents)}`;
}

// The strip that slides up over the door after a sale. It isn't a card: the room around it
// works as ever, and it goes by itself. A tap on it opens the whole price of that bag.
export function createReceipt(game, host) {
  const strip = document.createElement('button');
  strip.type = 'button';
  strip.className = 'receipt';
  strip.hidden = true;
  host.appendChild(strip);

  let sale = null;     // the cue, while the strip has something to say
  let left = 0;        // how much longer it stays
  let since = 0;       // when the countdown last started
  let timer = 0;
  let touched = false; // a finger, a mouse or the keyboard is on it

  function stop() {
    if (!timer) return;
    clearTimeout(timer);
    timer = 0;
    left = Math.max(0, left - (performance.now() - since));
  }
  function run() {
    if (timer || touched || !sale || strip.hidden) return;
    since = performance.now();
    timer = setTimeout(drop, left);
  }
  function drop() {
    stop();
    sale = null;
    touched = false;
    strip.hidden = true;
  }
  function touch(on) {
    touched = on;
    if (on) { stop(); return; }
    left = Math.max(left, LEAST_MS);
    run();
  }

  for (const type of ['pointerenter', 'pointerdown', 'focus']) strip.addEventListener(type, () => touch(true));
  for (const type of ['pointerleave', 'pointercancel', 'blur']) strip.addEventListener(type, () => touch(false));
  strip.addEventListener('click', () => {
    const cue = sale;
    if (!cue) return;
    drop();
    game.sound('Tap');
    game.openBud(cue);
  });

  return {
    // The Priced cue. Without a story there is nothing to tell.
    priced(cue, core, rules) {
      if (!cue.story) return;
      drop();
      sale = cue;
      left = STAY_MS;
      strip.innerHTML = `${budPicture(cue.story.look, 'bud-small', '55 0 250 400')}<strong>${escapeHtml(saleWords(cue, core, rules))}</strong><span class="receipt-more" aria-hidden="true">›</span>${priceChips(cue.story, core)}`;
    },
    // With every draw. It waits while a card is up, and walking away from the door, or out of
    // the day, is the end of it.
    update({ covered, spot, phase, above }) {
      if (!sale) return;
      if (spot !== 'door' || phase !== 'awake') { drop(); return; }
      if (covered) { stop(); strip.hidden = true; touched = false; return; }
      // Over the bar that shows what you hold, when there is one.
      strip.style.bottom = `${above.hidden ? 8 : above.offsetHeight + 16}px`;
      strip.hidden = false;
      run();
    },
  };
}
