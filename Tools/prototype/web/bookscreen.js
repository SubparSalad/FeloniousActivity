// The sticker book: the jobs still to do, the stickers for the ones done, and every name you
// made up with its best harvest and, for a cross, its parents and generation. No title needs it,
// so it is fetched at the first touch (main.js, later.js).
import { bookCount, stickerSvg } from './book.js';
import { setHtml } from './dom.js';
import { escapeHtml, gramsText } from './words.js';

const titleOf = (job, earned) => (job.spoiler && !earned ? '???' : job.title);
const whatOf = (job, earned) => (job.spoiler && !earned ? 'A secret one.' : job.what);

// "2 of 5", or the money made towards the sum.
function progressHtml(ui, job) {
  if (!job.of) return '';
  const have = ui.view.book.have[job.row] || 0;
  const amount = (value) => (job.money ? ui.core.moneyText(value * 100).replace(/\.00$/, '') : String(value));
  const done = have >= job.of;
  return `<span class="job-progress"><i style="width:${Math.min(100, Math.round((have / job.of) * 100))}%"></i></span><small class="dim">${done ? 'Done. It goes in tonight' : `${amount(have)} of ${amount(job.of)}`}</small>`;
}

// What a name was bred from, mother first, and from F2 on which generation it has reached.
const familyOf = ({ of, generation }) => (of ? `${escapeHtml(of.replaceAll(' x ', ' × '))}${generation > 1 ? ` · F${generation}` : ''}` : '');
const namesHtml = (products, line) => (products.length ? `<dl class="rows names">${products.map((product) => `<dt>${escapeHtml(product.name)}</dt><dd>${line(product)}</dd>`).join('')}</dl>` : '');

// Your products: the names the book keeps. A Sandbox run keeps none, so its own crosses are shown under them.
function productsHtml({ names, bred = [] }) {
  const kept = namesHtml(names, (product) => `${product.of ? `${familyOf(product)}<br>` : ''}${product.grams ? `Best harvest ${gramsText(product.grams)}` : 'Harvest not recorded'}`);
  const here = bred.length ? `<p class="dim">Bred in this Sandbox run. Not kept in the book.</p>${namesHtml(bred, familyOf)}` : '';
  return kept + here || '<p class="dim">When you breed a strain of your own, its name goes here.</p>';
}

function bookHtml(ui) {
  const { view, rules } = ui;
  const earned = new Set(view.book.earned);
  const todo = rules.jobs.filter((job) => !earned.has(job.row));
  const count = bookCount(ui);
  const jobs = todo.map((job) => `<li>${stickerSvg(job.path, false)}<span><strong>${escapeHtml(titleOf(job, false))}</strong><small class="dim">${escapeHtml(whatOf(job, false))}</small>${progressHtml(ui, job)}</span></li>`).join('');
  const stickers = rules.jobs.map((job) => `<li>${stickerSvg(job.path, earned.has(job.row))}<small class="${earned.has(job.row) ? '' : 'dim'}">${escapeHtml(titleOf(job, earned.has(job.row)))}</small></li>`).join('');
  return `<h1>Sticker book</h1><p class="dim">${count.have} of ${count.of}. A sticker goes in at the end of the day you earn it.</p>
    ${view.book.counts ? '' : '<p class="bad">This is a Sandbox run, so nothing new goes in the book.</p>'}
    <div class="card"><h3>Jobs</h3>${todo.length ? `<ul class="jobs">${jobs}</ul>` : '<p>Every sticker is in the book.</p>'}</div>
    <div class="card"><h3>Stickers</h3><ul class="stickers">${stickers}</ul></div>
    <div class="card"><h3>Your products</h3>${productsHtml(view.book)}</div>`;
}

export function createBook(game) {
  const root = document.createElement('div');
  root.className = 'screen book';
  root.innerHTML = '<div class="screen-body"></div><div class="screen-foot"><button class="btn primary" data-act="back">Back</button></div>';
  const body = root.firstChild;
  root.addEventListener('click', (event) => { if (event.target.closest('[data-act="back"]')) game.back(); });
  const draw = (ui) => { if (ui.view.book) setHtml(body, bookHtml(ui)); };
  return { el: root, region: 'full', pauses: true, opened(ui) { draw(ui); body.scrollTop = 0; }, update: draw };
}
