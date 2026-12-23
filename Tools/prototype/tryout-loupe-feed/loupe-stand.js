// Stand-in for the core, to try the loupe: a plant that ripens by the hour, a
// clock you can push on, and the answer after the cut. Every number here is made
// up. Thrown away once the real rules are in.

import { createLoupe } from './loupe.js';

export const VARIANTS = [
  { id: 'A', label: 'Drag the glass', pick: true },
  { id: 'B', label: 'Hold steady' },
];

const START = 8; // the first morning, 08:00
const EARLY_LATE = 6; // hours a plant can be ahead or behind

const smooth = (t) => { const x = Math.min(1, Math.max(0, t)); return x * x * (3 - 2 * x); };

// What the plant is like `age` hours into its ripening.
export function ripeness(age) {
  const clear = 1 - smooth((age - 4) / 56);
  const amber = smooth((age - 46) / 74) * (1 - clear);
  const cloudy = Math.max(0, 1 - clear - amber);
  return {
    clearShare: clear,
    cloudyShare: cloudy,
    amberShare: amber,
    hairShare: smooth((age + 14) / 56),            // turns well before the resin
    budFill: 0.7 + 0.3 * smooth(age / 80),
    strength: 0.5 * clear + cloudy + 0.62 * amber, // best with the most cloudy
    grams: 18 + 8 * smooth((age + 10) / 130),      // creeps up
  };
}

export function bestAge() {
  let best = 0;
  for (let age = 0; age <= 160; age += 1) if (ripeness(age).strength > ripeness(best).strength) best = age;
  return best;
}

function newPlant(number) {
  return {
    number,
    offset: Math.round(Math.random() * EARLY_LATE * 2) - EARLY_LATE,
    seed: 1 + Math.floor(Math.random() * 1e6),
    hour: START,
  };
}

// Kept while you swap between A and B, so both look at the same plant.
let plant = newPlant(1);
let cut = false;

const clockText = (hour) => `Day ${Math.floor(hour / 24) + 1}, ${String(((hour % 24) + 24) % 24).padStart(2, '0')}:00`;
const percent = (share) => `${Math.round(share * 100)}%`;
const ageNow = () => plant.hour - START + plant.offset;

function view() {
  const now = ripeness(ageNow());
  const { clearShare, cloudyShare, amberShare, hairShare, budFill } = now;
  return { view: { pot: { clearShare, cloudyShare, amberShare, hairShare, budFill, seed: plant.seed } }, rules: { tuning: {} } };
}

const STYLE = `
.stand-clock { flex: 0 0 auto; display: flex; align-items: center; gap: 6px; padding: 4px 8px; background: var(--panel-2); }
.stand-clock span { flex: 1; font-family: var(--mono); font-size: 13px; }
.stand-clock .btn { min-height: 40px; padding: 4px 10px; font-size: 14px; }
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
  }

  function result() {
    clear();
    clock.hidden = true;
    const now = ripeness(ageNow());
    const best = bestAge();
    const off = ageNow() - best;
    const when = off === 0 ? 'You cut on the best hour.' : `You cut ${Math.abs(off)} h ${off < 0 ? 'before' : 'after'} it.`;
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
        </div>
        <p><strong>Best hour it had: ${clockText(best - plant.offset + START)}.</strong> ${when}</p>
        <p class="dim">Clear is early, cloudy is the peak, amber is fading and sleepier. Hair colour is weak evidence.</p>
      </div>
      <div class="screen-foot"><button type="button" class="btn primary">New plant</button></div>`;
    panel.querySelector('button').addEventListener('click', () => {
      plant = newPlant(plant.number + 1);
      cut = false;
      loupe();
    });
    container.append(panel);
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

  return { destroy() { clear(); clock.remove(); style.remove(); } };
}
