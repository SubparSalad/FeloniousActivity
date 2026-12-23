// A stand-in for the core, for trying the feeding screen. Every number here is
// made up, and all of it is thrown away once the real rules are in.

import { createFeed } from './feed.js';

export const VARIANTS = [
  { id: 'A', label: 'Hold to pour' },
  { id: 'B', label: 'Tilt to pour', pick: true },
];

const DAYS = 8;
const HUNGER_LINE = 0.5; // food in the soil, in capfuls: under this, the low leaves pale
const BURN_LINE = 1.6;   // over this, the tips burn
const BEST_GRAMS = 30;

// What the plant is on each day, and what it takes out of the soil that day.
function growth(day) {
  if (day <= 2) return { stage: 'Seedling', size: 0.08 + day * 0.04, budFill: 0, use: 0.05 };
  if (day <= 6) return { stage: 'Vegetative', size: 0.2 + (day - 2) * 0.17, budFill: 0, use: 0.3 };
  return { stage: 'Flowering', size: 0.95, budFill: Math.min(1, (day - 6) * 0.25), use: 0.35 };
}

export function createSim() {
  const sim = { day: 1, soil: 1, yellowing: 0, tipBurn: 0, fed: 0, log: [], done: false };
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
    const hunger = Math.max(0, HUNGER_LINE - (sim.soil - growth(sim.day).use));
    sim.soil = Math.max(0, sim.soil - growth(sim.day).use);
    const excess = Math.max(0, sim.soil - BURN_LINE);
    sim.yellowing = Math.min(1, Math.max(0, sim.yellowing + (hunger > 0 ? hunger * 0.5 : -0.25)));
    sim.tipBurn = Math.min(1, Math.max(0, sim.tipBurn + (excess > 0 ? 0.1 + excess * 0.3 : -0.04)));
    // Too much costs more than too little: it's the usual mistake, and it shows.
    sim.log.push({ day: sim.day, fed: sim.fed, cost: Math.min(8, hunger * 6 + excess * 7) });
    sim.fed = 0;
    if (sim.day >= DAYS) sim.done = true;
    else sim.day += 1;
  };
  sim.finish = () => {
    if (!sim.done) { sim.nextDay(); sim.done = true; }
    const lost = sim.log.reduce((sum, d) => sum + d.cost, 0);
    return { days: sim.log, grams: Math.max(0, BEST_GRAMS - lost), best: BEST_GRAMS };
  };
  return sim;
}

export function mount(container, variant, tools) {
  let sim = createSim();
  let screen = null;
  const sent = [];

  const box = document.createElement('div');
  box.style.cssText = 'flex:1;min-height:0;display:flex;flex-direction:column';
  const bar = document.createElement('div');
  bar.className = 'feed-stand';
  bar.style.cssText = 'flex:0 0 auto;display:flex;gap:6px;align-items:center;padding:6px 8px calc(6px + env(safe-area-inset-bottom, 0px));border-top:2px dashed var(--world-line)';
  bar.innerHTML = `<span data-at="day" style="font-size:13px;color:var(--dim);white-space:nowrap"></span>
    <button type="button" class="btn small" data-act="next" style="flex:1;padding:6px;font-size:14px">Next day</button>
    <button type="button" class="btn small" data-act="end" style="flex:1.4;padding:6px;font-size:14px">See how it went</button>`;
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
    const rows = result.days.map((d) => `<tr><td>Day ${d.day}</td><td>${d.fed > 0 ? `${d.fed.toFixed(2)} capfuls` : 'no food'}</td><td>${d.cost >= 0.05 ? `−${d.cost.toFixed(1)} g` : 'no loss'}</td></tr>`).join('');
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
