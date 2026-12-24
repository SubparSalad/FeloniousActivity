// The sticker book's small parts, which the goal strip and the cards show (docs/browser/mobile-game.md,
// step 4). The game core counts and decides; these only draw what it reports. A sticker goes in at
// the end of the day it was earned. The book itself is in bookscreen.js.
import { escapeHtml } from './words.js';

// One small drawing for each of the achievements' paths.
const GLYPHS = {
  Grower: '<path d="M24 36 V20 M24 26 C16 26 12 20 12 14 C20 14 24 18 24 26 M24 22 C24 14 30 10 36 10 C36 18 32 22 24 22"/>',
  FairDealing: '<path d="M24 12 V36 M14 17 H34 M14 17 L10 27 H18 Z M34 17 L30 27 H38 Z M18 36 H30"/>',
  People: '<circle cx="18" cy="19" r="5"/><circle cx="31" cy="21" r="4"/><path d="M9 35 C10 28 26 28 27 35 M27 31 C32 27 39 30 39 35"/>',
  Money: '<circle cx="24" cy="24" r="13"/><path d="M28 19 C24 16 19 18 20 22 C21 25 28 23 28 27 C28 31 23 32 19 29 M24 14 V34"/>',
  GettingBy: '<path d="M11 24 L24 13 L37 24 M15 21 V36 H33 V21 M21 36 V28 H27 V36"/>',
  TheRoom: '<path d="M24 11 L28 20 L38 21 L30 28 L33 38 L24 32 L15 38 L18 28 L10 21 L20 20 Z"/>',
};
const OTHER = GLYPHS.TheRoom;

export function stickerSvg(path, earned) {
  return `<svg class="sticker ${earned ? `got path-${path}` : 'empty'}" viewBox="0 0 48 48" aria-hidden="true"><circle class="disc" cx="24" cy="24" r="22"/>${earned ? `<g class="glyph">${GLYPHS[path] || OTHER}</g>` : ''}</svg>`;
}

export function bookCount(ui) {
  const earned = ui.view.book.earned;
  return { have: ui.rules.jobs.filter((job) => earned.includes(job.row)).length, of: ui.rules.jobs.length };
}

// Whether there is anything to show for the book yet: the first day is for the first steps.
export function bookOpen(view) {
  return Boolean(view.book) && (view.clock.day > 1 || view.book.earned.length > 0 || view.book.names.length > 0);
}

// The stickers that went in at the last end of a day, for the cards that follow it.
export function newStickersHtml(ui) {
  const fresh = ui.rules.jobs.filter((job) => ui.view.book.new.includes(job.row));
  if (!fresh.length) return '';
  return `<div class="card new-stickers"><h3>New in your sticker book</h3><ul class="sticker-news">${fresh.map((job) => `<li>${stickerSvg(job.path, true)}<span><strong>${escapeHtml(job.title)}</strong><small class="dim">${escapeHtml(job.what)}</small></span></li>`).join('')}</ul>
    <button class="btn wide" data-act="book">Open the sticker book</button></div>`;
}
