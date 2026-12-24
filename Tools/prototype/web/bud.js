// Look closely: the bud big, its grade stamped on it, what you can see, and the price as it
// was made. It opens by itself when a harvest has just been trimmed, from a tray of buds or
// the stash jar on the table, and from the strip at the door.

import { setHtml } from './dom.js';
import { budPicture, dollars, loadBudPictures, priceStack, saleWords } from './receipt.js';
import { escapeHtml, gramsText } from './words.js';

const GRADES = ['Shake', 'Mids', 'Good', 'Loud', 'Exotic']; // worst first
const THIN = 0.85; // a harvest under this share of what the lamp can grow is worth a line

// The grade, with a row of five pips under it to show where it stands.
function stamp(story) {
  if (!story.grade) return '';
  const rank = GRADES.indexOf(story.grade) + 1;
  const pips = rank ? `<span class="pips" role="img" aria-label="${rank} of ${GRADES.length}">${GRADES.map((g, i) => `<i class="${i < rank ? 'on' : ''}"></i>`).join('')}</span>` : '';
  return `<div class="bud-stamp"><strong>${escapeHtml(story.grade)}</strong>${pips}${story.flawless ? '<em>Flawless</em>' : ''}</div>`;
}

// The label on a jar, in the hand of whoever wrote it: what was done, never how it turned out.
// `named` puts what is in the jar before it, where nothing else says so.
export function labelTape(label, core, named = false) {
  if (!label || !(named || label.lines.length)) return '';
  const lines = label.lines.map((line) => `<span>${escapeHtml(core.text(line))}</span>`).join('');
  return `<p class="jar-label ${label.hand === 'Player' ? 'mine' : ''}">${named ? `<b>${escapeHtml(label.name)}</b>` : ''}${lines}</p>`;
}

export function createBud(game) {
  const root = document.createElement('div');
  root.className = 'screen bud';
  root.innerHTML = '<div class="screen-body"></div><div class="screen-foot"><button class="btn primary" data-act="back">Done</button></div>';
  const body = root.firstChild;
  let subject = null; // a tray's key, or the cue of a sale at the door
  let told = null;    // what was last on the card: a sold-out tray keeps its story until you leave

  function read({ view, core, rules }) {
    if (typeof subject !== 'string') {
      if (subject && subject.story) told = { story: subject.story, title: saleWords(subject, core, rules) };
      return;
    }
    const tray = view.trays.find((t) => t.key === subject);
    if (tray && tray.story) told = { story: tray.story, title: tray.product || (tray.story.stash ? 'Stash jar' : 'Your harvest') };
  }

  function draw(ui) {
    read(ui);
    if (!told) return;
    const { core, rules, view } = ui;
    const { story, title } = told;
    const { price } = story;
    const thin = story.harvestGrams > 0 && story.bestGrams > 0 && story.harvestGrams < story.bestGrams * THIN;
    setHtml(body, `<h1>${escapeHtml(title)}</h1>
      <div class="bud-columns"><div>
        <div class="bud-panel">${budPicture(story.look, 'bud-big')}${stamp(story)}</div>
        ${labelTape(story.label, core)}
        ${(story.lines || []).map((line) => `<p class="line">${escapeHtml(core.text(line))}</p>`).join('')}
        ${thin ? `<p class="thin">${gramsText(story.harvestGrams)}. This lamp can grow about ${Math.round(story.bestGrams)} g.</p>` : ''}
      </div><div>
        ${priceStack(story, core, rules)}
        ${price ? `<div class="per-gram"><p><strong>${dollars(core, price.perGramCents)} a gram</strong><span>this bud</span></p>
          <p><strong>${dollars(core, view.phone.priceCents)} a gram</strong><span>your phone asks</span></p></div>
          <button class="btn wide" data-act="price">Your price on the phone</button>` : ''}
      </div></div>`);
  }

  root.addEventListener('click', (event) => {
    const button = event.target.closest('[data-act]');
    if (!button) return;
    game.sound('Tap');
    if (button.dataset.act === 'price') game.openPrice();
    else game.back();
  });

  return {
    el: root,
    region: 'full',
    pauses: true,
    // Say what to look at before opening: a tray's key, or a Priced cue.
    show(what) { subject = what; told = null; },
    opened(ui) {
      draw(ui);
      body.scrollTop = 0;
      loadBudPictures().then(() => draw(ui));
      if (told) game.send(`saw bud ${told.story.stash ? 'stash' : 'own'}`);
    },
    update: draw,
  };
}
