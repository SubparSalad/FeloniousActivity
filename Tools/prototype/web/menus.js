// Settings and the testers' page. No title needs them, so this file and what only it
// brings in (about.js, privacy.js) are fetched at the first touch (main.js, later.js).

import { aboutPage } from './about.js';
import { make, wire } from './cards.js';
import { copyText, moveSlider, setHtml, showQuestion, slider } from './dom.js';
import { ABOUT, ROWS, TABS } from './settings.js';
import { escapeHtml } from './words.js';

// The looks of the testers' page and of the walk through a run, fetched with them.
let looks = null;
function walkLooks() {
  if (looks) return;
  looks = document.createElement('link');
  looks.rel = 'stylesheet';
  looks.href = new URL('./walk.css', import.meta.url).href;
  looks.onerror = () => { looks.remove(); looks = null; };
  document.head.appendChild(looks);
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
  walkLooks();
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
      walkLooks(); // again, if they never arrived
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
