// Captions. Version one has no recorded voices, so these are the dialogue:
// speech always shows, with the speaker's name first. Sounds that matter show
// only when Sound captions is on.
//
// They sit at the top of the screen, because on a phone your hands cover the bottom.

import { escapeHtml } from './words.js';

const MOST_LINES = 2;

export function createCaptions(host, settings) {
  let waiting = [];
  let timer = 0;

  // Long enough to read: a second, plus one for every 15 letters.
  const readingMs = (text) => (1000 + (text.length / 15) * 1000) * settings.captionTime();

  function show(html, kind, ms) {
    const node = document.createElement('div');
    node.className = `caption ${kind}`;
    node.innerHTML = html;
    host.appendChild(node);
    while (host.children.length > MOST_LINES) host.firstChild.remove();
    setTimeout(() => node.remove(), ms);
  }

  function next() {
    timer = 0;
    const item = waiting.shift();
    if (!item) return;
    const ms = readingMs(item.text);
    const who = item.who ? `<span class="who">${escapeHtml(item.who.toUpperCase())}</span>` : '';
    // Whoever is at the door moves their mouth to it (callerstage.js).
    if (item.who && globalThis.CustomEvent) globalThis.dispatchEvent?.(new CustomEvent('speech', { detail: { text: item.text } }));
    // A person says one line at a time, so two of them never cover the face that is saying it. A
    // thought stays up a little longer while the next one comes.
    show(who + escapeHtml(item.text), item.who ? 'speech' : 'thought', ms * (waiting.length && !item.who ? 1.25 : 1));
    if (waiting.length) timer = setTimeout(next, item.who ? ms : ms * 0.75);
  }

  return {
    // Everything somebody says in one breath. A new breath takes the place of
    // the old one, but a thought of your own never talks over a person.
    say(lines) {
      const spoken = lines.some((line) => line.who);
      for (const node of [...host.children]) {
        if (spoken || node.classList.contains('thought')) node.remove();
      }
      if (!spoken && waiting.length) {
        waiting.push(...lines);
        return;
      }
      waiting = lines.slice();
      clearTimeout(timer);
      next();
    },
    sound(text) {
      if (!text || !settings.get('SoundCaptions')) return;
      if ([...host.children].some((n) => n.dataset.sound === text)) return;
      show(escapeHtml(text), 'sound', 2600 * settings.captionTime());
      host.lastChild.dataset.sound = text;
    },
    // Looking closely at something ends a thought, but never cuts off a person.
    quiet() {
      for (const node of [...host.children]) {
        if (node.classList.contains('thought')) node.remove();
      }
    },
    clear() {
      waiting = [];
      clearTimeout(timer);
      host.innerHTML = '';
    },
  };
}
