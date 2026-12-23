// A stand-in for the core, for trying the feeding screen. Every number here is
// made up, and all of it is thrown away once the real rules are in.
//
// They're set so the design's "Hunger that comes" holds: a plant never fed
// shows pale lower leaves about a day before it's ripe and loses about a fifth
// of its weight; one capful at that sign fixes it; one with every can burns.
// And so the line in the cap matters, a brimful one shows on the tips by itself.

import { createFeed } from './feed.js';

export const VARIANTS = [
  { id: 'A', label: 'Hold to pour' },
  { id: 'B', label: 'Tilt to pour', pick: true },
];

const DAYS = 8;           // ripe on the last
const START_FOOD = 1.5;   // what the soil holds on day 1, in capfuls
const HUNGER_LINE = 0.45; // with less than this left after a day, the low leaves pale
const BURN_LINE = 1.6;    // with more than this left, the tips burn
const BRIM = 1.25;        // a cap filled past this burns a little, however hungry
const SOIL_MOST = 3.5;    // anything more washes through
const BEST_GRAMS = 30;
const HUNGER_COST = 3.6;  // grams for each capful short, each day
const BURN_COST = 1.5;    // grams for each capful too many
const BURN_MOST = 2.2;    // the most burnt tips take in one day

// What the plant is on each day, and what it takes out of the soil that day.
function growth(day) {
  if (day <= 2) return { stage: 'Seedling', size: 0.08 + day * 0.04, budFill: 0, use: 0.05 };
  if (day <= 6) return { stage: 'Vegetative', size: 0.2 + (day - 2) * 0.17, budFill: 0, use: 0.3 };
  return { stage: 'Flowering', size: 0.95, budFill: Math.min(1, (day - 6) * 0.3), use: 0.35 };
}

const clamp01 = (v) => Math.max(0, Math.min(1, v));

export function createSim() {
  const sim = { day: 1, soil: START_FOOD, yellowing: 0, tipBurn: 0, fed: 0, log: [], done: false };
  sim.pot = () => {
    const { stage, size, budFill } = growth(sim.day);
    return { stage, size, budFill, yellowing: sim.yellowing, tipBurn: sim.tipBurn, seed: 41 };
  };
  sim.feed = (capfuls) => {
    if (sim.done) return { ok: false, why: 'This run is over.' };
    if (sim.fed > 0) return { ok: false, why: "The can's already mixed for today." };
    if (!(capfuls >= 0 && capfuls <= 1.5)) return { ok: false, why: "That isn't an amount." };
    sim.fed = capfuls;
    sim.soil += capfuls;
    return { ok: true };
  };
  sim.nextDay = () => {
    if (sim.done) return;
    const left = sim.soil - growth(sim.day).use;
    const short = Math.max(0, HUNGER_LINE - left);
    const over = Math.max(0, left - BURN_LINE) + Math.max(0, sim.fed - BRIM);
    sim.soil = Math.min(SOIL_MOST, Math.max(0, left));
    // Fed again, the leaves come back quickly. Burnt tips take longer to grow out.
    sim.yellowing = clamp01(sim.yellowing + (short > 0 ? short * 0.5 : -0.25));
    sim.tipBurn = clamp01(sim.tipBurn + (over > 0 ? Math.min(0.25, 0.08 + over * 0.1) : -0.04));
    const hunger = short * HUNGER_COST;
    const burn = Math.min(BURN_MOST, over * BURN_COST);
    sim.log.push({ day: sim.day, fed: sim.fed, hunger, burn, cost: hunger + burn });
    sim.fed = 0;
    if (sim.day >= DAYS) sim.done = true;
    else sim.day += 1;
  };
  // Grown on to ripe with no more food, so a run stopped early is scored the same way.
  sim.finish = () => {
    while (!sim.done) sim.nextDay();
    const lost = sim.log.reduce((sum, d) => sum + d.cost, 0);
    return { days: sim.log, grams: Math.max(0, BEST_GRAMS - lost), best: BEST_GRAMS };
  };
  return sim;
}

// What a day cost, in words, for the answer at the end.
function costOf(d) {
  if (d.cost < 0.05) return 'no loss';
  return `−${d.cost.toFixed(1)} g, ${d.burn > d.hunger ? 'burnt' : 'hungry'}`;
}

export function mount(container, variant, tools) {
  let sim = createSim();
  let screen = null;
  const sent = [];

  const box = document.createElement('div');
  box.style.cssText = 'flex:1;min-height:0;display:flex;flex-direction:column';
  // The try-out's own frame keeps clear of the phone's edges.
  box.style.setProperty('--feed-safe-top', '0px');
  box.style.setProperty('--feed-safe-bottom', '0px');
  const bar = document.createElement('div');
  bar.className = 'feed-stand';
  bar.style.cssText = 'flex:0 0 auto;display:flex;gap:6px;align-items:center;padding:4px 8px calc(4px + env(safe-area-inset-bottom, 0px));border-top:2px dashed var(--world-line);touch-action:manipulation';
  bar.innerHTML = `<span data-at="day" style="font-size:13px;color:var(--dim);white-space:nowrap"></span>
    <button type="button" class="btn small" data-act="next" style="flex:1;min-height:40px;padding:6px;font-size:14px">Next day</button>
    <button type="button" class="btn small" data-act="end" style="flex:1.4;min-height:40px;padding:6px;font-size:14px">See how it went</button>`;
  container.append(box, bar);

  const ui = () => ({ view: { pot: sim.pot() }, rules: { tuning: {} } });
  const day = () => { bar.querySelector('[data-at="day"]').textContent = `Day ${sim.day}`; };

  const game = {
    send(line) {
      sent.push(line);
      const match = /^feed (\d\.\d\d)$/.exec(line);
      return match ? sim.feed(Number(match[1])) : { ok: false, why: 'Unknown command.' };
    },
    refuse(why) { tools.toast(why); },
    sound: tools.sound,
    buzz: tools.buzz,
    close() {
      screen.closed();
      const away = document.createElement('div');
      away.className = 'screen';
      away.style.cssText = 'align-items:center;justify-content:center;gap:12px;padding:16px;text-align:center';
      away.innerHTML = '<p>You put it down.</p><button type="button" class="btn primary">Pick it up again</button>';
      away.querySelector('button').addEventListener('click', show);
      box.replaceChildren(away);
    },
  };

  function show() {
    box.replaceChildren(screen.el);
    screen.opened(ui());
    bar.hidden = false;
    day();
  }

  function reveal() {
    const result = sim.finish();
    screen.closed();
    const panel = document.createElement('div');
    panel.className = 'screen feed-result';
    const rows = result.days.map((d) => `<tr><td>Day ${d.day}</td><td>${d.fed > 0 ? `${d.fed.toFixed(2)} capfuls` : 'no food'}</td><td>${costOf(d)}</td></tr>`).join('');
    panel.innerHTML = `<div class="screen-head"><h2>How it went</h2></div>
      <div class="screen-body"><p><strong>${result.grams.toFixed(1)} g</strong> of a possible ${result.best} g.</p>
      <table style="width:100%;border-spacing:0 4px;text-align:left"><tbody>${rows}</tbody></table></div>
      <div class="screen-foot"><button type="button" class="btn primary">Start over</button></div>`;
    panel.querySelector('button').addEventListener('click', () => { sim = createSim(); screen.forget(); show(); });
    box.replaceChildren(panel);
    bar.hidden = true;
  }

  bar.addEventListener('click', (event) => {
    const button = event.target.closest('[data-act]');
    if (!button) return;
    if (button.dataset.act === 'end') { reveal(); return; }
    sim.nextDay();
    if (sim.done) { reveal(); return; }
    if (box.firstChild === screen.el) screen.update(ui());
    day();
  });

  screen = createFeed(game, { variant });
  show();
  // For the test.
  window.feedTry = { get screen() { return screen; }, get sim() { return sim; }, sent };

  return { destroy() { screen.closed(); delete window.feedTry; box.remove(); bar.remove(); } };
}
