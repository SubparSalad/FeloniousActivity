// What Settings, About says about counting, while the counter (count.js) is on. The words follow
// docs/research/laws-and-legal-protection.md, which names the rule behind each line. The full
// notice is docs/legal/privacy-notice.md. Change both when what is counted changes.

import { ONLINE } from './online.js';
import { escapeHtml } from './words.js';

// Each line: what it's about, then the line.
const COUNTED = [
  ["What's counted.", 'Six moments, to see where players stop: the page opened, a run started or continued, a first harvest, a first sale, a day ended, and coming back on another day.'],
  ["What's sent.", "The game sends only the moment's name: not your own name, nothing you typed and nothing from the Sandbox. Your browser adds what it tells every website, such as its version and your language. There's no cookie, and nothing is counted before you've said you're an adult."],
  ['What the page looks at.', 'To tell a first time from a second, it looks at your sticker book and the days you played. Those stay here.'],
  ['Who counts.', "GoatCounter, run from Ireland on computers in Finland and Germany. Like any website, it sees your internet address. It says it forgets that within 8 hours, never writes it down, and keeps only totals, such as how many visits came from each country and kind of browser."],
  ['To switch it off.', 'Settings, Controls, Count my visits. It works at once.'],
];

export function countingPage(switches = ONLINE) {
  if (!switches.counter) return '';
  const lines = [...COUNTED, ['Questions?', `Write to ${switches.contact}.`]];
  return `<div class="set-row counting"><p><strong>What this page counts</strong></p>
      ${lines.map(([what, line]) => `<p class="dim small"><strong>${escapeHtml(what)}</strong> ${escapeHtml(line)}</p>`).join('')}
      <a class="btn wide" href="privacy.html" target="_blank" rel="noopener">Read the full privacy notice</a></div>`;
}
