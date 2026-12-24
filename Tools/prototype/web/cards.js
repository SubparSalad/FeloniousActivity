// The full-screen cards: the title, naming your product, Pruitt's note, the end
// of the day, pause and the eviction. Settings and the testers' page are in menus.js.

import { bag } from './art.js';
import { bookCount, newStickersHtml } from './book.js';
import { sparkles } from './closet.js';
import { copyText, setHtml, showQuestion } from './dom.js';
import { NAME_DRAFT } from './drafts.js';
import { eveningLine, eveningPollen, morningRows, overnight, overnightText, plantStands, pollenNews, tomorrowRows } from './morning.js';
import { FOR_ADULTS } from './notice.js';
import { drawPlant, drawPot } from './plant.js';
import { store } from './settings.js';
import { escapeHtml, gramsText, reasonText, startOverText } from './words.js';

export function make(className, html) {
  const node = document.createElement('div');
  node.className = className;
  if (html) node.innerHTML = html;
  return node;
}

// Runs a button's action by its data-act name.
export function wire(root, actions) {
  root.addEventListener('click', (event) => {
    const button = event.target.closest('[data-act]');
    if (!button || button.disabled || !actions[button.dataset.act]) return;
    actions[button.dataset.act](button, event);
  });
}

// Which numbers this run changed, and whether it plays at phone pace, for the cards that stop it.
// Nothing for a run at the PC game's pace by the game's own numbers.
function changedNumbers(core) {
  const lines = core.numbersText(core.numbers()).split('\n').filter(Boolean);
  const phone = core.phonePace();
  if (!lines.length && !phone) return '';
  const said = !phone ? lines : lines.length ? ['At phone pace', ...lines] : ['A shorter day, and the first customer knocks soon after the first text.'];
  return `<div class="card changed"><h3>${lines.length ? 'Sandbox run' : 'Phone pace'}</h3>${said.map((line) => `<p>${escapeHtml(line)}</p>`).join('')}</div>`;
}

// Where the browser won't keep the run. The title and the pause card hand the save over themselves;
// the end of the day, whose foot has no room for one more button, says where to find that.
const forgets = (core) => (core.storageFull ? "This device is out of storage, so your newest play isn't kept." : 'This browser forgets your run when it closes.');
const notKept = (core) => (core.hasSave() // not exportSave: after Delete everything the core still holds the run
  ? `<div class="keep">${forgets(core)} To keep it, copy the save.<button class="btn wide" data-act="keepsave">Copy the save</button><pre class="report small" data-at="keepspare" style="overflow-wrap: anywhere" hidden></pre></div>`
  : `<p class="keep">${forgets(core)}</p>`);
const copySave = (root, core, button) => copyText(core.exportSave(), button, root.querySelector('[data-at="keepspare"]'));

export function createTitle(game) {
  const root = make('screen title');
  let asking = false;
  let pasting = false;
  let hung = false; // the picture behind the title, fetched once
  const draw = (ui) => {
    const last = game.lastRun();
    const canContinue = ui.core.hasSave();
    const about = [...(last ? [`Day ${last.day}${last.morning ? ', morning' : ''}`, `${ui.core.moneyText(last.cents)} in the jar`] : []), ...(Object.keys(ui.core.savedNumbers()).length ? ['Sandbox'] : [])];
    setHtml(root, `<div class="title-top"><h1>Felonious<br>Activity</h1><p class="tag">Suspected of everything. Convicted of nothing.</p></div>
      ${asking ? `<div class="card ask"><p>${startOverText(last)}</p>
        <div class="pair"><button class="btn" data-act="fresh">Start over</button><button class="btn primary" data-act="keep">Keep my run</button></div></div>`
      : `<div class="stack">
        ${canContinue ? `<button class="btn primary wide" data-act="continue">Continue${about.length ? `<small>${about.join(' · ')}</small>` : ''}</button>` : ''}
        <button class="btn ${canContinue ? '' : 'primary'} wide" data-act="new">New run</button>
        <button class="btn wide" data-act="settings" style="grid-column: 1 / -1">Settings</button>
        ${pasting ? `<textarea class="paste" rows="2" aria-label="A copied save" placeholder="Paste a copied save here"></textarea><button class="btn wide" data-act="load">Load this save</button>${ui.core.hasSave() ? '<p class="dim small">This replaces the run you have now.</p>' : ''}`
    : '<button class="btn quiet wide" data-act="paste">Use a copied save</button>'}</div>`}
      ${ui.core.storageLasts ? '' : notKept(ui.core)}
      <p class="dim small foot">${FOR_ADULTS}</p>`);
  };
  let ui = null;
  wire(root, {
    continue: () => game.resume(),
    new: () => { if (ui.core.hasSave()) { asking = true; draw(ui); showQuestion(root); } else game.newRun(); },
    fresh: () => { asking = false; game.newRun(); },
    keep: () => { asking = false; draw(ui); },
    settings: () => game.open('settings'),
    keepsave: (button) => copySave(root, ui.core, button),
    paste: () => { pasting = true; draw(ui); },
    load: () => game.paste(root.querySelector('.paste').value),
  });
  return { el: root, region: 'full', pauses: true, opened(next) {
    ui = next;
    asking = false;
    pasting = false;
    draw(ui);
    // Fetched only now, so the title never waits for it. Where it doesn't arrive, the title stays plain.
    if (!hung) { hung = true; import('./titleart.js').then((art) => art.hangTitleArt(root)).catch(() => {}); }
  }, update(next) { ui = next; draw(ui); } };
}

export function createNote(game) {
  const root = make('note-view', '<div class="paper"><p data-at="text"></p></div><button class="btn" data-act="back">Put it back</button>');
  wire(root, { back: () => game.close() });
  return {
    el: root,
    region: 'room',
    opened(ui) {
      // One sentence per line, the way it hangs on the fridge.
      const text = ui.core.text(ui.rules.note).replace(/([.!?]) (?=\S)/g, '$1\n');
      root.querySelector('[data-at="text"]').textContent = text;
    },
    update() {},
  };
}

export function createNaming(game) {
  const root = make('screen naming', `
    <div class="screen-body">
      <p class="lead" data-at="prompt"></p>
      <p class="dim center" data-at="of"></p>
      <input class="name-box" data-at="box" type="text" autocomplete="off" autocapitalize="words" autocorrect="off" spellcheck="false" enterkeyhint="done" aria-label="Product name">
      <p class="name-info small"><span class="dim">Letters, numbers, spaces and - ' only</span><span class="dim" data-at="count"></span></p>
      <p class="bad" data-at="refusal" role="alert"></p>
      <div class="pair"><button class="btn" data-act="suggest">Suggest a name</button><button class="btn primary" data-act="done">Done</button></div>
      <svg class="label-preview" viewBox="-60 -66 120 72" aria-hidden="true" data-at="label"></svg>
    </div>`);
  const at = (name) => root.querySelector(`[data-at="${name}"]`);
  const box = at('box');
  let ui = null;

  function preview() {
    const most = ui.rules.tuning.NameMaxLength;
    const size = ui.rules.packages.find((p) => p.row === ui.view.scale.size);
    at('count').textContent = `${box.value.length} / ${most}`;
    at('label').innerHTML = bag(box.value || '?', size.displayName, 1.15);
  }
  // Its parents, mother first, which is what it is called until it has a name.
  const parents = () => { at('of').textContent = (ui.view.naming?.of || '').replaceAll(' x ', ' × '); };
  function done() {
    const reply = game.send(`name ${box.value.trim()}`);
    if (reply.ok) { store.write(NAME_DRAFT, null); return; }
    game.sound('Refuse');
    at('refusal').textContent = reply.why === 'NameRefused' ? ui.core.text(ui.rules.nameRefused) : reasonText(reply.why);
  }
  box.addEventListener('input', () => {
    // The box only takes what a label can carry.
    const clean = box.value.replace(/[^\p{L}\p{N} '\-]/gu, '').replace(/ {2,}/g, ' ');
    if (clean !== box.value) box.value = clean;
    at('refusal').textContent = '';
    store.write(NAME_DRAFT, box.value);
    preview();
  });
  box.addEventListener('keydown', (event) => { if (event.key === 'Enter') { event.preventDefault(); done(); } });
  wire(root, { suggest: () => game.send('suggest'), done });
  return {
    el: root,
    region: 'full',
    opened(next) {
      ui = next;
      box.maxLength = ui.rules.tuning.NameMaxLength;
      // A name typed before the page was closed is still there.
      box.value = String(store.read(NAME_DRAFT) ?? '').slice(0, box.maxLength);
      at('refusal').textContent = '';
      at('prompt').textContent = ui.core.text(ui.rules.namePrompt);
      parents();
      preview();
    },
    update(next) { ui = next; parents(); },
    suggested(text) {
      box.value = text;
      store.write(NAME_DRAFT, text);
      at('refusal').textContent = '';
      preview();
    },
  };
}

// Rows of a name and what there is to say about it, for a card.
const rowsHtml = (rows) => `<dl class="rows words">${rows.map(([name, text]) => `<dt>${name}</dt><dd>${escapeHtml(text)}</dd>`).join('')}</dl>`;

// Pollen since the last card (morning.js): the narrator's line, and the plant it happened to.
const pollenHtml = (news) => (news ? `<p class="lead line pollen-line">${escapeHtml(news.line)}</p>${news.where ? `<p class="dim">${news.where}</p>` : ''}` : '');

// Seven dots for the week: a ring on today, a bigger amber one with a $ on rent day.
function weekDots(today, rentDay) {
  let out = '';
  for (let i = 0; i < 7; i += 1) {
    const rent = i === rentDay;
    out += `<i class="${rent ? 'rent' : ''} ${i === today ? 'today' : ''} ${i < today ? 'past' : ''}">${rent ? '$' : ''}</i>`;
  }
  return `<div class="dots" aria-hidden="true">${out}</div>`;
}

export function createSummary(game) {
  const root = make('screen summary', '<div class="screen-body"></div><div class="screen-foot"></div>');
  const [body, foot] = root.children;
  wire(root, { wake: () => game.wake(), quit: () => game.quit(), book: () => game.open('book') });
  function draw(ui) {
    const { view, core, page } = ui;
    const s = view.summary;
    if (!s) return;
    const money = (cents, sign = '') => `${cents > 0 ? sign : ''}${core.moneyText(cents)}`;
    const days = s.daysUntilRent;
    const weekday = core.dayText(s.rentWeekday * 1440).split(' ')[0];
    const rent = days === 0 ? `Rent, ${core.moneyText(s.rentCents)}, was due today` : days === 1 ? `Rent, ${core.moneyText(s.rentCents)}, is due tomorrow` : `Rent, ${core.moneyText(s.rentCents)}, is due in ${days} days, on ${weekday}`;
    const row = (name, value, kind = '') => `<dt>${name}</dt><dd class="${kind}">${value}</dd>`;
    setHtml(body, `<p class="dim">${core.dayText((s.day - 1) * 1440)}</p><h1>End of the day</h1>
      ${s.moneyLine ? `<p class="lead line">${escapeHtml(core.text(s.moneyLine))}</p>` : ''}
      ${s.plantLine ? `<p class="lead line plant-line">${escapeHtml(core.text(s.plantLine))}</p>` : ''}
      ${pollenHtml(pollenNews(ui))}
      ${(s.harvests || []).map((lines) => `<div class="card"><h3>Sold out</h3>${lines.map((line) => `<p class="line">${escapeHtml(core.text(line))}</p>`).join('')}</div>`).join('')}
      ${newStickersHtml(ui)}
      <div class="card"><h3>Money</h3><dl class="rows">
        ${row('In', money(s.moneyInCents, '+'), s.moneyInCents ? 'good' : '')}${row('Out', money(s.moneyOutCents, '−'), s.moneyOutCents ? 'bad' : '')}${row('In the jar', money(s.cashCents))}</dl>
        <p class="rent-line">${rent}</p>${weekDots(s.weekday, s.rentWeekday)}</div>
      <div class="card"><h3>Tomorrow</h3>${rowsHtml(tomorrowRows(ui, page.evening))}</div>
      <div class="card"><h3>Product</h3><dl class="rows">
        ${row('Bags sold', s.bagsSold ? `${s.bagsSold} · ${gramsText(s.gramsSold)}` : '0')}${row('Bags on the table', s.bagsOnTable)}${row('Buds left', gramsText(s.gramsOnTrays))}
        ${row('Orders', s.ordersTexted)}${row('Customers lost', s.customersLost, s.customersLost ? 'bad' : '')}</dl></div>`);
    // Where the run won't be kept, the card says so and promises nothing.
    const saved = core.storageLasts
      ? `<p class="saved ${s.saved ? 'good' : 'dim'}">${s.saved ? '✓ Saved<span class="away">It\'s morning when you come back</span>' : 'Saving'}</p>`
      : `<p class="keep">${forgets(core)} To keep it, press Copy the save on the pause card or the title screen.</p>`;
    setHtml(foot, `${saved}
      <button class="btn" data-act="quit">${core.storageLasts ? 'Save and quit' : 'Quit to title'}</button><button class="btn primary" data-act="wake" ${s.saved ? '' : 'disabled'}>Wake up</button>`);
  }
  return { el: root, region: 'full', pauses: true, opened(ui) { draw(ui); body.scrollTop = 0; if (ui.view.book.new.length) game.sound('StepDone'); }, update: draw };
}

// The welcome back. The night is over and the day waits, stopped, behind this card: how the
// plant stands beside how it stood last night, and what else there is this morning.
export function createMorning(game) {
  const root = make('screen morning', '<div class="screen-body"></div><div class="screen-foot"><button class="btn primary" data-act="up">Get up</button></div>');
  const body = root.firstChild;
  wire(root, { up: () => game.getUp(), book: () => game.open('book') });
  // The closet's own pot and plant, drawn from the soil up, with a line where the top was.
  function picture(pot, night) {
    const plant = drawPlant(pot);
    const top = Math.min(plant.topY, -40) - 26;
    const was = night && night.grewCm && night.from > 0.02 ? plant.topY * night.from : 0;
    const drawn = night ? `<g class="grow-up" style="--from:${night.from.toFixed(3)}">${plant.svg}</g>` : plant.svg;
    return `<svg class="morning-plant" viewBox="-105 ${top.toFixed(1)} 210 ${(66 - top).toFixed(1)}" aria-hidden="true">
      ${drawPot({ hasSoil: pot.soil, planted: pot.stage === 'Seed', water: pot.soilWater, soaked: pot.rootsSoaked })}${drawn}${night && night.stage ? sparkles(plant.topY) : ''}
      ${was ? `<path class="last-night" d="M-100 ${was.toFixed(1)} H100"/><text class="last-night-word" x="-100" y="${(was - 5).toFixed(1)}">last night</text>` : ''}</svg>`;
  }
  function draw(ui) {
    const { view, core, page } = ui;
    const { pot } = view;
    const night = overnight(page.evening, view);
    const news = overnightText(night, pot);
    const stands = plantStands(pot);
    const line = eveningLine(ui, page.evening);
    setHtml(body, `<p class="dim">${core.dayText(view.clock.minute)}</p><h1>Good morning</h1>
      <div class="card">${pot.planted ? picture(pot, night) : ''}<p class="lead news">${news}</p>${news === stands ? '' : `<p class="dim">${stands}</p>`}
        ${line ? `<p class="line plant-line">${escapeHtml(line)}</p>` : ''}${pollenHtml(eveningPollen(ui, page.evening))}</div>
      ${newStickersHtml(ui)}
      <div class="card"><h3>Today</h3>${rowsHtml(morningRows(ui))}</div>`);
  }
  return {
    el: root,
    region: 'full',
    pauses: true,
    opened(ui) {
      draw(ui);
      body.scrollTop = 0;
      const night = overnight(ui.page.evening, ui.view);
      if (night && (night.grewCm || night.stage)) game.sound('Grow');
    },
    update: draw,
  };
}

export function createEviction(game) {
  const root = make('screen eviction');
  let numbers = {};
  wire(root, { fresh: () => game.newRun(numbers), quit: () => game.quit(), book: () => game.open('book') });
  function draw(ui) {
    const { view, core } = ui;
    if (!view.ending) return;
    numbers = core.numbers(); // starting over keeps them
    const changed = changedNumbers(core);
    const text = core.text(view.ending.line);
    // The first word is the headline, as on a notice.
    const [, head, rest] = text.match(/^(\S+)\s+([\s\S]*)$/) || [null, text, ''];
    const short = view.rent.cents - view.jar.cents;
    const money = (cents) => `<strong>${core.moneyText(cents)}</strong>`;
    const missing = short > 0 ? `<p>The rent was ${money(view.rent.cents)} and the jar held ${money(view.jar.cents)}. You were ${money(short)} short.</p>` : '';
    setHtml(root, `<div class="screen-body"><h1>${escapeHtml(head)}</h1><p class="lead">${escapeHtml(rest)}</p>${missing}
      ${changed}
      ${newStickersHtml(ui)}
      <div class="stack"></div></div>
      <div class="screen-foot"><button class="btn primary" data-act="fresh">Start over${Object.keys(numbers).length ? '<small>with these numbers</small>' : ''}</button><button class="btn" data-act="quit">Quit to title</button></div>`);
  }
  return { el: root, region: 'full', pauses: true, opened: draw, update: draw };
}

const CONTROLS = [
  ['Tap', 'Pick up, open, put down or use what you hold'],
  ['Press and hold', 'Pour, seal a bag, count the jar, sleep'],
  ['Drag', "Raise or lower the lamp on its chain. A tap above or below its middle does the same"],
  ['Swipe sideways', 'Turn to the door, the table, the closet or the bed. The row at the bottom does the same'],
  ['Shaking tile', 'Something over there wants you'],
];

export function createPause(game) {
  const root = make('screen pause');
  let shown = null;
  wire(root, { resume: () => game.back(), settings: () => game.open('settings'), quit: () => game.quit(), book: () => game.open('book'), keepsave: (button) => copySave(root, shown, button) });
  function draw(ui) {
    const { view, core } = ui;
    if (view.phase !== 'awake') return;
    shown = core;
    setHtml(root, `<div class="screen-body"><h1>Paused</h1><p class="dim">${core.dayText(view.clock.minute)} · ${core.clockText(view.clock.minute)}</p>
      <div class="stack"><button class="btn wide" data-act="book">Sticker book · ${bookCount(ui).have}/${bookCount(ui).of}</button><button class="btn wide" data-act="settings">Settings</button>
        <button class="btn wide" data-act="quit">Quit to title</button></div>
      ${core.storageLasts ? '<p class="dim small">Your run is saved as you play.</p>' : notKept(core)}
      ${changedNumbers(core)}
      <div class="card"><h3>Controls</h3><dl class="controls">${CONTROLS.map(([how, what]) => `<dt>${how}</dt><dd>${what}</dd>`).join('')}</dl></div></div>
      <div class="screen-foot"><button class="btn primary wide" data-act="resume">Resume</button></div>`);
  }
  return { el: root, region: 'full', pauses: true, opened: draw, update: draw };
}
