// Val, who buys the extra: her on the stairs through the gap in the door, and her biscuit tin in
// the card under the room, with a slider for each jar. Her texts and knock come from the core
// (core/Val.cpp), and the two answers to her text are on the phone (phone.js, which asks valReply).
//
// The card is built only from what can't change while a thumb is on a slider (which jars there
// are). Every number on it is written into it afterwards, so a drag is never broken.

import { painter } from '../dom.js';
import { capital, escapeHtml } from '../words.js';

const grams = (value) => `${Number(value.toFixed(1))} g`;

export const jarName = (jar) => (jar.kind === 'stash' ? 'Stash jar' : jar.kind === 'gift' ? 'The branch' : `${jar.name}, harvest ${jar.number}`);

// What's under her text: the two answers, or when to listen for the trolley.
export function valReply(view, core) {
  if (view.val?.asking) {
    return `<div class="pair val-reply"><button class="btn primary" data-act="val" data-answer="yes">Come by</button>
      <button class="btn" data-act="val" data-answer="no">Not this week</button></div>`;
  }
  return view.val?.coming ? `<p class="status">Val knocks around ${core.clockText(view.val.visitMinute)}</p>` : '';
}

// The one line under the tin: what you'd be keeping the rest for.
export function leftLine(val, nameOf) {
  const left = `You'd have ${grams(val.left)} left.`;
  return val.regular ? `${left} ${nameOf(val.regular.name)} usually takes ${grams(val.regular.grams)}.` : left;
}

export function tinCard(jars) {
  const row = (jar) => `<label class="tin-jar"><span>${escapeHtml(capital(jarName(jar)))}<em data-tin="of-${jar.key}"></em></span>
    ${jar.moldy ? '<em class="bad">Moldy. She won\'t take it</em>'
      : `<input type="range" data-jar="${jar.key}" data-key="tin-${jar.key}" aria-label="${escapeHtml(jarName(jar))} into the tin" min="0" max="${jar.has}" step="0.1" value="0">`}</label>`;
  return `<div class="haggle tin"><p><strong>Val's tin</strong> · <span data-tin="price"></span></p>
    <p class="tin-total" data-tin="total" aria-live="polite"></p>
    ${jars.length ? `<div class="tin-jars">${jars.map(row).join('')}</div>` : '<p>You have no dry bud to pour.</p>'}
    <p class="small dim" data-tin="left"></p>
    <div class="pair"><button class="btn" data-act="val-tip">Tip it back</button><button class="btn primary" data-act="val-close"></button></div></div>`;
}

// A gray shape for now (her picture is the design's step 6): short and broad, a rain bonnet, a
// trolley at her heel, an orange price sticker she forgot on her sleeve.
const figure = () => `<g transform="translate(232 190)">
  <path d="M-34 40 C-40 90 -40 150 -34 214 L34 214 C40 150 40 90 34 40 C24 26 -24 26 -34 40 Z" fill="#737a80"/>
  <circle cx="0" cy="6" r="23" fill="#878e94"/>
  <path d="M-30 4 C-28 -30 28 -30 30 4 C16 -12 -16 -12 -30 4 Z" fill="#c9d4da" fill-opacity="0.65"/>
  <path d="M-12 24 L0 34 L12 24" fill="none" stroke="#c9d4da" stroke-width="2.4"/>
  <circle cx="-30" cy="92" r="6" fill="#e07b2a"/>
  <rect x="14" y="96" width="30" height="26" rx="4" fill="#9aa1a7" stroke="#5c6268" stroke-width="2"/>
  <path d="M26 150 h24 l-3 56 h-18 Z" fill="#5a4a48"/><path d="M28 162 h20 M29 176 h18 M30 190 h16" stroke="#7d5f5a" stroke-width="3"/>
  <circle cx="34" cy="214" r="6" fill="#2b2f33"/><circle cx="48" cy="214" r="6" fill="#2b2f33"/>
</g>`;

export default function tin(app) {
  const paint = painter();
  if (typeof document !== 'undefined') {
    const sheet = document.createElement('link');
    sheet.rel = 'stylesheet';
    sheet.href = new URL('./tin.css', import.meta.url).href;
    document.head.appendChild(sheet);
  }

  const send = (command) => {
    const reply = app.send(command);
    if (!reply.ok) app.refuse(reply.why);
    app.draw();
  };
  const here = () => app.room.spot === 'door' && app.view.door.open && Boolean(app.view.val?.here);
  const nameOf = (row) => app.rules.contacts.find((c) => c.row === row)?.displayName || row;

  // The numbers, written into the card that is on the screen.
  const fill = () => {
    const val = app.view.val;
    const card = typeof document === 'undefined' ? null : document.querySelector('#handbar .tin');
    if (!card || !val) return;
    const write = (name, text) => {
      const node = card.querySelector(`[data-tin="${name}"]`);
      if (node && node.textContent !== text) node.textContent = text;
    };
    const money = app.core.moneyText;
    write('price', `${money(val.perGramCents)} a gram at most`);
    write('total', `${grams(val.grams)} of ${grams(val.most)} · ${money(val.cents)}`);
    write('left', leftLine(val, nameOf));
    for (const jar of val.jars) {
      write(`of-${jar.key}`, `${grams(jar.put)} of ${grams(jar.has)} · ${jar.grade}`);
      const slider = card.querySelector(`input[data-jar="${jar.key}"]`);
      if (slider) {
        if (Number(slider.value) !== jar.put) slider.value = String(jar.put);
        slider.style.setProperty('--share', jar.has > 0 ? jar.put / jar.has : 0);
        slider.setAttribute('aria-valuetext', grams(jar.put));
      }
    }
    const close = card.querySelector('[data-act="val-close"]');
    const words = val.grams > 0 ? `Close the tin · ${money(val.cents)}` : 'Nothing for you';
    if (close.textContent !== words) close.textContent = words;
    card.querySelector('[data-act="val-tip"]').disabled = !(val.grams > 0);
  };

  if (typeof document !== 'undefined') {
    document.addEventListener('input', (event) => {
      const jar = event.target.dataset?.jar;
      if (!jar || !here()) return;
      app.game.valPut(jar, Number(event.target.value));
    });
  }

  return {
    game: {
      valAnswer(answer) { send(`val ${answer}`); },
      valNow() { send('val now'); }, // from the testers' page
      valPut(key, amount) {
        send(`val put ${key} ${Math.max(0, amount).toFixed(1)}`);
        app.sound.play('ChainTick');
        fill();
      },
    },
    acts: { 'val-tip': () => send('val tip'), 'val-close': () => send('val close') },
    hand() {
      if (!here()) return null;
      queueMicrotask(fill); // after the bar has taken the card
      return { over: true, html: tinCard(app.view.val.jars) };
    },
    cues: {
      ValPaid(cue) {
        app.sound.play('Cash');
        app.toast(`Val paid ${app.core.moneyText(cue.cents)} for ${grams(cue.grams)}`);
        app.forAMoment('cashAnim', Date.now(), 1100, 0);
      },
    },
    scenes: {
      door: (scene) => ({
        ...scene,
        // Before the door's own slab, so its chain stays in front of her.
        build: () => scene.build().replace('<g data-part="slab">', '<g data-part="val" clip-path="url(#door-gap)" pointer-events="none"></g><g data-part="slab">'),
        update(root, ui) {
          scene.update(root, ui);
          const there = ui.view.door.open && Boolean(ui.view.val?.here);
          paint(root, 'val', there, () => (there ? figure() : ''));
        },
      }),
    },
  };
}
