// The Sandbox: a few of the game's numbers as sliders, for the next run.
//
// Which numbers, how far each goes and what the game has now all come from the core, which
// reads them from Tools/balance/levers.csv and the game's own tables. The page only keeps
// which stop each slider is on. The next run plays at the pace Settings say, and "the game's"
// number is the one that pace has.

import { copyText, moveSlider, setHtml, showQuestion, slider } from './dom.js';
import { store } from './settings.js';
import { escapeHtml, startOverText } from './words.js';

const KEY = 'fa.numbers'; // what the sliders were left on

// The numbers with their places in the tables, for whoever puts them there, and the line that
// measures what they do to a week. phone: the next run's pace.
function forCopying(core, changed, picks, phone) {
  // A number goes into every set of rules that holds the same one, so they stay in step. One that
  // differs between the paces goes into this pace's alone.
  const placeOf = (s) => {
    const other = core.slidersFor(!phone).find(({ name }) => name === s.name);
    const rows = other.game === s.game ? s.rows : s.rows.filter((row) => (row === core.phoneRow) === phone);
    return rows.length > 1 ? `rows ${rows.slice(0, -1).join(', ')} and ${rows.at(-1)}` : `row ${rows[0]}`;
  };
  const lines = changed.map((s) => `- ${core.numbersText({ [s.name]: picks[s.name] }, phone)}. In ${s.table}: ${placeOf(s)}, column ${s.column}.`);
  const tries = changed.map((s) => `--try ${s.name}=${picks[s.name]}`).join(' ');
  return [`Numbers I tried in the Sandbox of the browser prototype${phone ? ', at phone pace' : ''}:`, '', ...lines, '',
    `To play 100 simulated first weeks per kind of player with them, on your PC${phone ? " (at the PC game's pace)" : ''}:`, `bash Tools/balance-sweep.sh ${tries}`].join('\n');
}

export function createSliders(game) {
  const root = document.createElement('div');
  root.className = 'screen sliders';
  root.innerHTML = `<div class="screen-head"><h2>Sandbox</h2></div>
    <div class="screen-body"><p class="dim">Play by your own rules. The normal game stays as it is.</p>
      <div data-at="rows"></div>
      <div class="pair" data-at="moved"></div>
      <pre class="report small" data-at="spare" hidden></pre></div>
    <div class="screen-foot" data-at="foot"></div>`;
  const at = (name) => root.querySelector(`[data-at="${name}"]`);
  let core = null;
  let phone = false; // whether the next run plays at a phone's pace
  let sliders = []; // and the sliders as it has them
  let picks = {}; // what the sliders were left on, such as { Rent: 200 }
  let asking = false;
  let loose = false; // whether that run also gets loose seeds (your-own-cross.md, the Sandbox's)
  let pots = 1;      // and how many pots it starts with
  let lamps = 1;     // and lamps

  const find = (name) => sliders.find((s) => s.name === name);
  const valueOf = ({ name, game: own }) => picks[name] ?? own;
  // The sliders away from the game's own number. A pick can be that number at one pace and not at the other.
  const changed = () => sliders.filter((s) => valueOf(s) !== s.game);

  function rows() {
    return sliders.map((s) => {
      const value = valueOf(s);
      return `<div class="set-row ${value !== s.game ? 'moved' : ''}" data-row="${s.name}"><p class="number"><strong>${escapeHtml(s.title)}</strong><output>${s.text(value)}</output></p>
        <div class="slide-row"><i style="--share:${s.stops.indexOf(s.game) / (s.stops.length - 1)}"></i>${slider({ key: s.name, label: escapeHtml(s.title), min: 0, max: s.stops.length - 1, step: 1, value: s.stops.indexOf(value), words: s.text(value) })}</div>
        <p class="dim small">${escapeHtml(s.means)} The game: ${s.text(s.game)}</p></div>`;
    }).join('');
  }

  function buttons() {
    const off = changed().length ? '' : 'disabled';
    setHtml(at('moved'), `<button class="btn quiet" data-act="reset" ${off}>Put everything back</button><button class="btn quiet" data-act="copy" ${off}>Copy my numbers</button>`);
    setHtml(at('foot'), asking ? `<div class="card ask"><p>${startOverText(game.lastRun())}</p>
        <div class="pair"><button class="btn" data-act="fresh">Start over</button><button class="btn primary" data-act="keep">Keep my run</button></div>
        <button class="btn quiet wide" data-act="back">Back</button></div>`
      : '<div class="pair"><button class="btn" data-act="back">Back</button><button class="btn primary" data-act="start">Start a run with these</button></div><button class="btn quiet wide" data-act="seeds">Start one with two pots to breed</button><button class="btn quiet wide" data-act="pots">Start one with two pots</button><button class="btn quiet wide" data-act="three">Start one with three pots</button><button class="btn quiet wide" data-act="pair">Start one with three pots and two lamps</button>');
  }

  function draw() {
    at('rows').innerHTML = rows(); // always: a thumb has moved what was drawn before
    at('spare').hidden = true;
    buttons();
  }

  // The slider under the thumb stays, and everything that says its number moves along.
  root.addEventListener('input', (event) => {
    const s = find(event.target.dataset.key);
    const value = s.stops[Number(event.target.value)];
    if (value === s.game) delete picks[s.name];
    else picks[s.name] = value;
    store.write(KEY, picks);
    const row = event.target.closest('.set-row');
    row.classList.toggle('moved', value !== s.game);
    row.querySelector('output').textContent = s.text(value);
    moveSlider(event.target, s.text(value));
    game.sound('ChainTick');
    at('spare').hidden = true;
    buttons();
  });

  const ask = (seeds, count = 1, hung = 1) => { loose = seeds; pots = count; lamps = hung; if (core.hasSave()) { asking = true; buttons(); showQuestion(root); } else game.newRun(picks, loose, pots, lamps); };

  const actions = {
    back: () => game.back(),
    reset: () => { picks = {}; store.write(KEY, picks); draw(); },
    copy: (button) => copyText(forCopying(core, changed(), picks, phone), button, at('spare')),
    start: () => ask(false),
    seeds: () => ask(true, 2), // loose seeds, and a second pot for the pollen to reach
    pots: () => ask(false, 2),
    three: () => ask(false, 3),
    pair: () => ask(false, 3, 2),
    fresh: () => game.newRun(picks, loose, pots, lamps),
    keep: () => { asking = false; buttons(); },
  };
  root.addEventListener('click', (event) => {
    const button = event.target.closest('[data-act]');
    if (button && !button.disabled) actions[button.dataset.act](button);
  });

  return {
    el: root,
    region: 'full',
    pauses: true,
    opened(ui) {
      core = ui.core;
      phone = game.settings.get('PhonePace');
      sliders = core.slidersFor(phone);
      asking = false;
      // Left on a stop that is gone since: the game's own number again.
      const left = store.read(KEY) || {};
      picks = Object.fromEntries(sliders.filter((s) => s.stops.includes(left[s.name])).map((s) => [s.name, left[s.name]]));
      draw();
      root.querySelector('.screen-body').scrollTop = 0;
    },
    update() {},
  };
}
