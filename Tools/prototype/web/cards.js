// The full-screen cards: the title, naming your product, Pruitt's note, the end
// of the day, pause, settings, the testers' page and the eviction.

import { aboutPage } from './about.js';
import { bag } from './art.js';
import { bookCount, newStickersHtml } from './book.js';
import { sparkles } from './closet.js';
import { copyText, moveSlider, setHtml, showQuestion, slider } from './dom.js';
import { NAME_DRAFT } from './drafts.js';
import { eveningLine, morningRows, overnight, overnightText, plantStands, tomorrowRows } from './morning.js';
import { FOR_ADULTS } from './notice.js';
import { drawPlant, drawPot } from './plant.js';
import { ABOUT, ROWS, store, TABS } from './settings.js';
import { escapeHtml, gramsText, reasonText, startOverText } from './words.js';

function make(className, html) {
  const node = document.createElement('div');
  node.className = className;
  if (html) node.innerHTML = html;
  return node;
}

// Runs a button's action by its data-act name.
function wire(root, actions) {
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
      preview();
    },
    update(next) { ui = next; },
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
        ${line ? `<p class="line plant-line">${escapeHtml(line)}</p>` : ''}</div>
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

export function createSettingsScreen(game) {
  const { settings } = game;
  const root = make('screen settings-screen', `<div class="screen-head"><h2>Settings</h2></div>
    <div class="seg tabs" data-at="tabs"></div><div class="screen-body" data-at="rows"></div>
    <div class="screen-foot"><button class="btn" data-act="reset">Put everything back</button><button class="btn primary" data-act="back">Done</button></div>`);
  const at = (name) => root.querySelector(`[data-at="${name}"]`);
  let tab = TABS[0];
  let asking = false;

  function control(row) {
    const value = settings.get(row.key);
    if (row.options) return `<div class="seg">${row.options.map(([v, name]) => `<button data-act="pick" data-key="${row.key}" data-value="${v}" aria-pressed="${v === value}">${name}</button>`).join('')}</div>`;
    if ('min' in row) return `<div class="slide-row">${slider({ key: row.key, label: row.name, min: row.min, max: row.max, step: row.step, value, words: value + row.unit })}<output>${value}${row.unit}</output></div>`;
    return `<div class="seg"><button data-act="pick" data-key="${row.key}" data-value="true" aria-pressed="${value === true}">On</button><button data-act="pick" data-key="${row.key}" data-value="false" aria-pressed="${value === false}">Off</button></div>`;
  }
  function draw() {
    setHtml(at('tabs'), TABS.map((t) => `<button data-act="tab" data-value="${t}" aria-pressed="${t === tab}">${t}</button>`).join(''));
    setHtml(at('rows'), tab === ABOUT ? aboutPage(asking)
      : ROWS.filter((r) => r.tab === tab).map((row) => `<div class="set-row"><p><strong>${row.name}</strong></p>${control(row)}<p class="dim small">${escapeHtml(row.help)}</p></div>`).join(''));
    root.querySelector('[data-act="reset"]').hidden = tab === ABOUT;
  }
  root.addEventListener('input', (event) => {
    const { key } = event.target.dataset;
    if (!key) return;
    const row = ROWS.find((r) => r.key === key);
    const value = Number(event.target.value);
    settings.set(key, value);
    moveSlider(event.target, `${value}${row.unit}`);
    event.target.nextElementSibling.textContent = `${value}${row.unit}`;
  });
  root.addEventListener('change', (event) => { if (event.target.dataset.key) game.sound(event.target.dataset.key === 'CuesVolume' ? 'PhoneBuzz' : 'ScaleBeep'); });
  wire(root, {
    back: () => game.back(),
    tab: (button) => { tab = button.dataset.value; asking = false; at('rows').scrollTop = 0; draw(); },
    pick: (button) => {
      const row = ROWS.find((r) => r.key === button.dataset.key);
      const raw = button.dataset.value;
      settings.set(row.key, row.options ? row.options.find(([v]) => String(v) === raw)[0] : raw === 'true');
      if (row.key === 'Vibration' && raw === 'true') game.buzz();
      draw();
    },
    reset: () => { settings.reset(); draw(); },
    ask: () => { asking = true; draw(); showQuestion(root); },
    keep: () => { asking = false; draw(); },
    forget: () => { tab = TABS[0]; game.forget(); },
    testers: () => game.open('playtest'),
  });
  return { el: root, region: 'full', pauses: true, opened() { asking = false; draw(); }, update() {} };
}

// For whoever runs the fun check, behind "For testers" at the foot of Settings, About: the Sandbox,
// the walk through a run and the report. Everything stays on this device until the
// person playing copies it out themselves.
export function createPlaytest(game) {
  const root = make('screen playtest', `<div class="screen-head"><h2>For testers</h2><button class="btn quiet" data-act="back">Done</button></div>
    <div class="screen-body"><div class="card"><h3>Sandbox</h3><p class="dim small">Change the rent and other numbers, then start a run with them.</p><button class="btn wide" data-act="sliders">Open the Sandbox</button></div>
      <div class="card"><h3>Val</h3><p class="dim small">She texts this minute, whatever the day and however little you have.</p><button class="btn wide" data-act="valNow">Have Val text now</button></div>
      <div class="card runs" data-at="runs"><h3>Step through a run</h3><p class="dim small">Every moment in order: what happened, the plant, the cash and where you were stuck.</p>
        <label class="run-choice"><span class="dim small">Which one</span><select data-at="run"></select></label>
        <div class="run-buttons"><button class="btn primary" data-act="walk">Step through it</button><button class="btn" data-act="log">Copy the log</button></div></div>
      <h3>All runs together</h3><p class="dim small">Everything here is made on this device from the logs of your runs. It stays here unless you copy it out.</p>
      <pre class="report small" data-at="report">Working it out…</pre></div>
    <div class="screen-foot"><button class="btn" data-act="save" data-at="save">Copy the save</button><button class="btn" data-act="copy" data-at="copy">Copy the report</button></div><div class="walk-host" data-at="walk"></div>`);
  const at = (name) => root.querySelector(`[data-at="${name}"]`);
  let ui = null;
  let runs = []; // newest first
  let report = '';
  const chosen = () => runs.find((run) => run.id === at('run').value);
  function runName({ started, realMinutes, numbers, phone }) {
    const when = new Date(started).toLocaleString(undefined, { day: 'numeric', month: 'short', hour: 'numeric', minute: '2-digit' });
    return `${when}, ${Math.max(1, Math.round(realMinutes))} min${numbers ? ', Sandbox' : ''}${phone ? ', phone pace' : ''}`;
  }
  function stopWalking() {
    root.classList.remove('walking');
    at('walk').replaceChildren();
  }
  async function walk(button) {
    const words = button.textContent;
    button.textContent = 'Working it out…';
    button.disabled = true;
    try {
      // The walk-through is fetched at this tap, so it costs the game's start nothing.
      const [{ openWalk }, steps] = await Promise.all([import('./walk.js'), ui.core.steps(chosen().id)]);
      root.classList.add('walking');
      openWalk(at('walk'), steps, stopWalking);
    } catch (error) {
      at('report').textContent = 'This run could not be played again.';
    }
    button.textContent = words;
    button.disabled = false;
  }
  wire(root, {
    back: () => game.back(),
    sliders: () => game.open('sliders'),
    valNow: (button) => { game.valNow(); button.textContent = 'She has texted'; },
    walk,
    log: (button) => copyText(ui.core.exportLog(chosen().id), button, at('report')),
    copy: (button) => copyText(report, button, at('report')),
    save: (button) => copyText(ui.core.exportSave(), button, at('report')),
  });
  return {
    el: root,
    region: 'full',
    pauses: true,
    async opened(next) {
      ui = next;
      stopWalking();
      runs = ui.core.logs().filter((run) => run.text).reverse();
      at('run').replaceChildren(...runs.map((run) => new Option(runName(run), run.id)));
      at('runs').hidden = !runs.length; // nothing to step through before the first run
      report = '';
      at('save').disabled = !ui.core.exportSave();
      at('copy').disabled = true; // until there is something to copy
      at('report').textContent = 'Working it out…';
      try {
        report = await ui.core.report(ui.core.logs().map((l) => l.id));
        at('report').textContent = report || 'Nothing to report yet.';
        at('copy').disabled = !report;
      } catch (error) {
        at('report').textContent = 'The report could not be made.';
      }
    },
    update() {},
  };
}
