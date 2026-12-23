// Stand-in for the core, to try the loupe: a plant that ripens by the hour, a
// clock you can push on, and the answer after the cut. Every number here is made
// up. Thrown away once the real rules are in.
//
// Its shape follows "Ripeness worth reading" in the perfect weed simulator
// proposal: the hairs turn before the resin, strength peaks with the heads all
// cloudy and slides as amber spreads, the weight creeps on, and no two seeds
// ripen on the same hour. So the hour of the cut matters, and neither cutting
// tonight nor cutting in the morning is always right.

import { createLoupe } from './loupe.js';

export const VARIANTS = [
  { id: 'A', label: 'Drag the glass', pick: true },
  { id: 'B', label: 'Hold steady' },
];

export const START = 8;    // the first morning, 08:00
const BEGIN = 28;          // hours of ripening already behind the plant that morning
const EARLY_LATE = 7;      // a seed ripens up to this many hours early or late
const HAIR_DRIFT = 5;      // and its hairs run early or late on their own, which is why they're weak evidence
const PRICE = 10;          // dollars a gram, at full strength
const DAYS = 6;            // the best hour is looked for this far

const clamp = (v, lo, hi) => Math.min(hi, Math.max(lo, v));
const smooth = (t) => { const x = clamp(t, 0, 1); return x * x * (3 - 2 * x); };

// The same seed, the same plant.
function roll(n) {
  let x = Math.imul(n | 0, 2654435761) ^ 0x5bd1e995;
  x = Math.imul(x ^ (x >>> 15), 2246822519);
  x = Math.imul(x ^ (x >>> 13), 3266489917);
  return ((x ^ (x >>> 16)) >>> 0) / 4294967296;
}

export function plantFor(seed) {
  return { seed, offset: (roll(seed * 3 + 1) * 2 - 1) * EARLY_LATE, hairOffset: (roll(seed * 3 + 2) * 2 - 1) * HAIR_DRIFT };
}

// What the plant is like at an hour of the clock (08:00 on day 1 is hour 8).
export function ripeness(plant, hour) {
  const age = hour - START + BEGIN + plant.offset;
  const clearShare = 1 - smooth((age - 32) / 40);
  const amberShare = smooth((age - 66) / 30) * (1 - clearShare);
  const cloudyShare = Math.max(0, 1 - clearShare - amberShare);
  const strength = 0.55 * clearShare + cloudyShare + 0.55 * amberShare; // best with all cloudy
  const grams = 24 * (0.5 + 0.5 * smooth((age - 10) / 64) + 0.002 * clamp(age - 60, 0, 40)); // creeps on
  return {
    clearShare, cloudyShare, amberShare,
    hairShare: smooth((age + plant.hairOffset - 8) / 34), // turns well before the resin
    budFill: 0.75 + 0.25 * smooth((age - 20) / 50),
    strength,
    grams,
    worth: grams * strength * PRICE,
  };
}

// The hour the cut was worth most, of the hours the clock buttons can land on.
export function bestHour(plant) {
  let best = START;
  for (let hour = START; hour < START + DAYS * 24; hour += 3) if (ripeness(plant, hour).worth > ripeness(plant, best).worth) best = hour;
  return best;
}

const newPlant = () => ({ ...plantFor(1 + Math.floor(Math.random() * 1e6)), hour: START });

// Kept while you swap between A and B, so both look at the same plant.
let plant = newPlant();
let cut = false;

const clockText = (hour) => `Day ${Math.floor(hour / 24) + 1}, ${String(hour % 24).padStart(2, '0')}:00`;
const percent = (share) => `${Math.round(share * 100)}%`;
const dollars = (amount) => `$${Math.round(amount)}`;

function view() {
  const { clearShare, cloudyShare, amberShare, hairShare, budFill } = ripeness(plant, plant.hour);
  return { view: { pot: { clearShare, cloudyShare, amberShare, hairShare, budFill, seed: plant.seed } }, rules: { tuning: {} } };
}

const STYLE = `
.stand-clock { flex: 0 0 auto; display: flex; align-items: center; gap: 6px; padding: 2px 8px; background: var(--panel-2); touch-action: none; }
.stand-clock span { flex: 1; font-family: var(--mono); font-size: 13px; }
.stand-clock .btn { min-height: 40px; padding: 2px 10px; font-size: 14px; }
.stand-result p { margin: 0 0 10px; }
.stand-result .rows { margin-bottom: 12px; }
.stand-result .rows b { text-align: right; }
`;

export function mount(container, variant, tools) {
  const style = document.createElement('style');
  style.textContent = STYLE;
  const clock = document.createElement('div');
  clock.className = 'stand-clock';
  clock.innerHTML = '<span></span><button type="button" class="btn" data-wait="3">Wait 3 h</button><button type="button" class="btn" data-wait="morning">Till morning</button>';
  container.append(style, clock);
  let screen = null;
  let panel = null;

  // Someone on a keyboard is taken to the next thing to do, so they never lose their place.
  let keyboard = false;
  const typed = () => { keyboard = true; };
  const touched = () => { keyboard = false; };
  container.addEventListener('keydown', typed, true);
  container.addEventListener('pointerdown', touched, true);
  const land = (node) => { if (keyboard) node.focus(); };

  function clear() {
    if (screen) { screen.closed(); screen.el.remove(); screen = null; }
    if (panel) { panel.remove(); panel = null; }
  }

  function showClock() {
    clock.querySelector('span').textContent = clockText(plant.hour);
    clock.hidden = false;
  }

  const game = {
    send: () => ({ ok: true }),
    refuse: (why) => tools.toast(why),
    sound: (name) => tools.sound(name),
    buzz: () => tools.buzz(),
    cut() { cut = true; tools.sound('Snip'); tools.buzz(); result(); },
    close() { room(); },
  };

  function loupe() {
    clear();
    showClock();
    screen = createLoupe(game, { variant });
    container.append(screen.el);
    screen.opened(view());
    land(screen.el.querySelector('canvas'));
  }

  function room() {
    clear();
    showClock();
    panel = document.createElement('div');
    panel.className = 'screen';
    panel.innerHTML = `<div class="screen-body"><p class="dim">The loupe is on the table. The plant is where you left it.</p></div>
      <div class="screen-foot"><button type="button" class="btn primary">Pick up the loupe</button></div>`;
    panel.querySelector('button').addEventListener('click', loupe);
    container.append(panel);
    land(panel.querySelector('button'));
  }

  function result() {
    clear();
    clock.hidden = true;
    const now = ripeness(plant, plant.hour);
    const best = bestHour(plant);
    const top = ripeness(plant, best);
    const off = plant.hour - best;
    const when = off === 0 ? 'You cut on it.' : `You cut ${Math.abs(off)} h ${off < 0 ? 'before' : 'after'} it.`;
    panel = document.createElement('div');
    panel.className = 'screen stand-result';
    panel.innerHTML = `
      <div class="screen-head"><h2>Cut</h2></div>
      <div class="screen-body">
        <p class="dim">${clockText(plant.hour)}. The heads at the cut:</p>
        <div class="rows">
          <span>Clear</span><b>${percent(now.clearShare)}</b>
          <span>Cloudy</span><b>${percent(now.cloudyShare)}</b>
          <span>Amber</span><b>${percent(now.amberShare)}</b>
          <span>Hairs turned</span><b>${percent(now.hairShare)}</b>
          <span>Strength</span><b>${percent(now.strength)}</b>
          <span>Weight</span><b>${now.grams.toFixed(1)} g</b>
          <span>Worth</span><b>${dollars(now.worth)}</b>
        </div>
        <p><strong>Best hour it had: ${clockText(best)}.</strong> ${when} Then: ${top.grams.toFixed(1)} g, ${dollars(top.worth)}.</p>
        <p class="dim">Strongest all cloudy, weaker as amber spreads. Hair color is weak evidence.</p>
      </div>
      <div class="screen-foot"><button type="button" class="btn primary">New plant</button></div>`;
    panel.querySelector('button').addEventListener('click', () => {
      plant = newPlant();
      cut = false;
      loupe();
    });
    container.append(panel);
    land(panel.querySelector('button'));
  }

  clock.addEventListener('click', (event) => {
    const button = event.target.closest('[data-wait]');
    if (!button) return;
    if (button.dataset.wait === '3') plant.hour += 3;
    else plant.hour = (Math.floor((plant.hour - START) / 24) + 1) * 24 + START;
    showClock();
    if (screen) screen.update(view());
  });

  if (cut) result();
  else loupe();

  return {
    destroy() {
      clear();
      clock.remove();
      style.remove();
      container.removeEventListener('keydown', typed, true);
      container.removeEventListener('pointerdown', touched, true);
    },
  };
}
