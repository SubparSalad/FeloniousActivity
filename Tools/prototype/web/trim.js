// Trimming, by hand: eight small leaves around a bud, or fewer on a plant with
// next to nothing on it. The blades slide down each stem towards the bud, and a
// tap closes them. Close to the bud is a
// clean cut, too soon leaves a stub, too late nicks the bud.
//
// The page plays the hands. The core only hears how many cuts were clean.

import { buds } from './art.js';
import { trimDraft } from './drafts.js';
import { store } from './settings.js';

const CLEAN_FROM = 0.60;   // how far along the stem the good stretch starts
const CLEAN_TO = 0.90;     // and where the bud begins
const SWEEP_MS = [1500, 900]; // one trip down the stem: the first leaf, the last leaf
const PAUSE_MS = 380;      // between two leaves
const WORDS = { clean: 'Clean', stub: 'Left a stub', nick: 'Nicked the bud' };

// Which plant is in the pot, as far as the page is told: every harvest adds a
// tray, and nothing but sowing lowers the seeds left. With friends, somebody
// else's window can do either, or start a new run (a new seed for its dice),
// and this one only finds out when it next looks.
const plantIn = (view, run) => ({
  run,
  harvests: view.trays.filter((t) => t.key.startsWith('Tray')).length,
  seeds: view.packets ? view.packets.kinds.reduce((sum, kind) => sum + kind.left, 0) : view.pot.seeds,
});
const newPlant = (was, now) => was.run !== now.run || was.harvests !== now.harvests || now.seeds < was.seeds;

// budFill is what's on the stem, as a share of the most the plant could carry.
// From this much up (a little over a gram) there's a whole stem to trim. Under
// it, the stem, the buds and the number of snips shrink with what's there.
const WHOLE_STEM = 0.04;

// How much of a whole stem this is, 0 to 1, and how many leaves it has to snip.
export function stemFor(budFill, cuts) {
  const amount = Math.max(0, Math.min(1, budFill / WHOLE_STEM));
  const snips = amount >= 1 ? cuts : Math.max(1, Math.round(cuts / (amount >= 0.5 ? 2 : 4)));
  return { amount, snips };
}

// The core always counts its own number of cuts, so fewer snips are told as the
// same share of that many: 1 clean of 2 is 4 of 8.
export const cleanOfCuts = (clean, snips, cuts) => Math.round((clean / snips) * cuts);

// Where each leaf grows: up the bud, left and right in turn. On a short stem
// they sit lower, and closer in.
function leafAt(index, total, amount) {
  const side = index % 2 ? 1 : -1;
  const y = 290 - (28 + (index / Math.max(1, total - 1)) * 176) * amount;
  const lean = 0.5 - (index / total) * 0.35;
  return { side, x: 180 + side * (16 + 24 * amount), y, dx: side * 92, dy: -92 * lean };
}

const HELP = 'Tap to snip when the blades are inside the marks, close to the bud.';
// What a seeded plant says about her seeds, and the colour they have in the bud.
const SEEDS = {
  dark: { fill: '#4a3020', edge: '#1f130b', said: "There are dark seeds in the buds. They're ripe. " },
  pale: { fill: '#dfe6b4', edge: '#7d8a52', said: "The seeds are pale: cut now and they won't sprout. " },
};

export function createTrim(game) {
  const root = document.createElement('div');
  root.className = 'screen trim';
  root.innerHTML = `
    <div class="screen-head"><h2>Trim the buds</h2></div>
    <p class="trim-help">${HELP}</p>
    <svg viewBox="0 0 360 400" preserveAspectRatio="xMidYMid meet" aria-hidden="true">
      <path d="M180 352 V300" stroke="#5f7a45" stroke-width="9" stroke-linecap="round"/>
      <g data-at="done"></g><g data-at="bud"></g><g data-at="leaf"></g><g data-at="blades"></g>
      <text x="180" y="386" text-anchor="middle" class="trim-word" data-at="word"></text>
    </svg>
    <div class="trim-count" data-at="count" aria-hidden="true"></div>
    <div class="screen-foot"><button class="btn quiet" data-act="stop">Stop</button><button class="btn primary snip" data-act="snip">Snip</button></div>`;
  const at = (name) => root.querySelector(`[data-at="${name}"]`);

  let total = 8;      // leaves to snip on this stem
  let cuts = 8;       // and how many the core counts
  let amount = 1;     // how much of a whole stem this is
  let results = [];    // kept if you stop half way: what's cut stays cut
  let plant = null;    // and the plant they were cut from
  let onPot = 'Pot1'; // whose cuts `results` are
  let finishing = 0;
  let opened = 0;      // when this visit began, and the shortest one the core believes
  let shortest = 0;
  let began = 0;       // when the blades started down this stem
  let playing = false;
  let frame = 0;
  let share = 0;
  let budKey = '';
  let seeded = '';    // '', or how her seeds look
  let bare = '';      // the help line, before what is said about seeds

  function leafSvg(leaf, cut) {
    const { x, y, dx, dy, side } = leaf;
    const tipX = x + dx;
    const tipY = y + dy;
    const at2 = (t) => [tipX + (x - tipX) * t, tipY + (y - tipY) * t];
    const [ax, ay] = at2(0.42);
    const blade = `<path d="M${tipX} ${tipY} C${tipX - side * 8} ${tipY + 26} ${ax + side * 8} ${ay + 20} ${ax} ${ay} C${ax + side * 2} ${ay - 20} ${tipX - side * 22} ${tipY - 18} ${tipX} ${tipY} Z" fill="#6c9150" stroke="#46613a" stroke-width="1.5"/>`;
    if (cut) return '';
    const [sx, sy] = at2(CLEAN_FROM);
    const [ex, ey] = at2(CLEAN_TO);
    const length = Math.hypot(ex - sx, ey - sy) || 1;
    const nx = -(ey - sy) / length;
    const ny = (ex - sx) / length;
    const mark = (px, py) => `<path d="M${px + nx * 17} ${py + ny * 17} L${px - nx * 17} ${py - ny * 17}" stroke="#6fb7e9" stroke-width="3" stroke-linecap="round"/>`;
    return `<path d="M${ax} ${ay} L${x - side * 12} ${y + 4}" stroke="#7fa060" stroke-width="6" stroke-linecap="round"/>
      <path d="M${sx} ${sy} L${ex} ${ey}" stroke="#cfe9fb" stroke-width="6"/>${blade}${mark(sx, sy)}${mark(ex, ey)}`;
  }

  function drawBud() {
    const nicks = results.filter((r) => r === 'nick').length;
    const key = `${nicks} ${seeded}`;
    if (key === budKey) return;
    budKey = key;
    let out = '';
    const rows = 1 + Math.round(8 * amount);
    for (let row = 0; row < rows; row += 1) {
      const y = 300 - row * 27;
      const width = (92 - Math.abs(row - 3.2) * 9) * (0.25 + 0.75 * amount);
      out += `<g transform="translate(180 ${y})">${buds(Math.max(3, Math.round(9 * amount)), width, 20, 31 + row, 7 + 5.5 * amount)}</g>`;
    }
    // Seeds sit among the buds, the same places every time.
    const look = SEEDS[seeded];
    for (let i = 0; look && i < Math.round(4 + 10 * amount); i += 1) {
      const y = 296 - ((i * 0.618) % 1) * 27 * (rows - 1);
      const x = 180 + (((i * 0.377) % 1) - 0.5) * 100 * amount;
      out += `<ellipse cx="${x.toFixed(1)}" cy="${y.toFixed(1)}" rx="7" ry="5" transform="rotate(${(i * 67) % 180} ${x.toFixed(1)} ${y.toFixed(1)})" fill="${look.fill}" stroke="${look.edge}" stroke-width="1.5"/>`;
    }
    at('bud').innerHTML = out;
  }

  // Her seeds can turn dark while the scissors are out.
  function sayHelp(view) {
    seeded = view.pot.seeded || '';
    root.querySelector('.trim-help').textContent = (SEEDS[seeded]?.said || '') + bare;
  }

  function drawDone() {
    at('done').innerHTML = results.map((result, i) => {
      if (result !== 'stub') return '';
      const leaf = leafAt(i, total, amount);
      return `<path d="M${leaf.x - leaf.side * 12} ${leaf.y + 4} l${leaf.dx * 0.42} ${leaf.dy * 0.42}" stroke="#7fa060" stroke-width="6" stroke-linecap="round"/>`;
    }).join('');
    at('count').innerHTML = Array.from({ length: total }, (_, i) => `<i class="${results[i] || (i === results.length ? 'now' : '')}"></i>`).join('');
  }

  function nextLeaf() {
    began = performance.now() + PAUSE_MS;
    share = 0;
    at('leaf').innerHTML = results.length < total ? leafSvg(leafAt(results.length, total, amount)) : '';
  }

  function step() {
    frame = 0;
    if (!playing) return;
    const index = results.length;
    if (index < total) {
      const pace = SWEEP_MS[0] + (SWEEP_MS[1] - SWEEP_MS[0]) * (index / Math.max(1, total - 1));
      const t = Math.max(0, (performance.now() - began) / pace);
      // Down the stem and back again, so waiting for the next pass is always allowed.
      const wave = t % 2;
      share = wave < 1 ? wave : 2 - wave;
      const leaf = leafAt(index, total, amount);
      const x = leaf.x + leaf.dx * (1 - share);
      const y = leaf.y + leaf.dy * (1 - share);
      const angle = (Math.atan2(-leaf.dy, -leaf.dx) * 180) / Math.PI;
      // The blades are drawn once and then only moved: a phone does that far quicker than new ones.
      const blades = at('blades');
      if (!blades.firstElementChild) {
        blades.innerHTML = `<g>
        <path d="M-30 -9 L0 -1 L30 -9" fill="none" stroke="#eef2f6" stroke-width="5" stroke-linecap="round" stroke-linejoin="round"/>
        <path d="M-30 9 L0 1 L30 9" fill="none" stroke="#b9c3cf" stroke-width="5" stroke-linecap="round" stroke-linejoin="round"/></g>`;
      }
      blades.firstElementChild.setAttribute('transform', `translate(${x.toFixed(1)} ${y.toFixed(1)}) rotate(${(angle + 90).toFixed(1)})`);
    }
    frame = requestAnimationFrame(step);
  }

  function snip() {
    if (!playing || results.length >= total || performance.now() < began) return;
    const result = share > CLEAN_TO ? 'nick' : share >= CLEAN_FROM ? 'clean' : 'stub';
    results.push(result);
    store.write(trimDraft(onPot), { plant, results });
    game.sound(result === 'nick' ? 'Nick' : 'Snip');
    game.buzz();
    at('word').textContent = WORDS[result];
    at('word').setAttribute('class', `trim-word ${result}`);
    drawBud();
    drawDone();
    if (results.length < total) {
      nextLeaf();
      return;
    }
    at('leaf').innerHTML = '';
    at('blades').innerHTML = '';
    finish();
  }

  function finish() {
    playing = false;
    const clean = results.filter((r) => r === 'clean').length;
    at('word').textContent = `${clean} of ${total} clean`;
    at('word').setAttribute('class', 'trim-word');
    clearTimeout(finishing);
    finishing = setTimeout(() => {
      const reply = game.send(`trim ${cleanOfCuts(clean, total, cuts)} ${cuts}`);
      if (reply.ok) game.harvested();
      // The core's clock stands still while the page is hidden or sideways: wait for it.
      else if (reply.why === 'TooFast') finish();
      else { game.refuse(reply.why); forget(); start(); }
    }, Math.max(900, opened + shortest - performance.now()));
  }

  function start() {
    budKey = '';
    playing = true;
    at('word').textContent = '';
    drawBud();
    drawDone();
    nextLeaf();
    if (results.length >= total) { at('blades').innerHTML = ''; finish(); return; }
    if (!frame) frame = requestAnimationFrame(step);
  }

  function forget(of = onPot) {
    if (of === onPot) results = [];
    store.write(trimDraft(of), null);
  }

  // The whole picture is the button, so nobody has to aim at a small one.
  root.addEventListener('pointerdown', (event) => {
    if (event.target.closest('[data-act="stop"]')) return;
    event.preventDefault();
    snip();
  });
  root.addEventListener('click', (event) => {
    const button = event.target.closest('[data-act]');
    if (!button) return;
    if (button.dataset.act === 'stop') {
      if (results.length < total) game.send('trim cancel'); // after the last cut, it's done
    }
    else if (event.detail === 0) snip(); // a keyboard's Enter or Space
  });

  return {
    el: root,
    region: 'full',
    opened(ui) {
      cuts = ui.rules.tuning.TrimCuts;
      ({ amount, snips: total } = stemFor(ui.view.pot.budFill, cuts));
      opened = performance.now();
      shortest = cuts * ui.rules.tuning.TrimMinMsPerCut + 400;
      const early = ui.view.pot.harvest === 'early';
      const thin = amount < 1 ? `There's hardly anything on it${early ? ' yet' : ''}. ` : '';
      bare = early
        ? `${thin || "It isn't ripe yet, so you'll get less. "}Stop leaves it growing. To cut now, tap when the blades are inside the marks.`
        : thin + HELP;
      sayHelp(ui.view);
      // A bud cut before its time is a thinner one.
      const width = 0.6 + 0.4 * Math.min(1, ui.view.pot.budFill);
      at('bud').setAttribute('transform', `translate(${180 * (1 - width)} 0) scale(${width} 1)`);
      // Leaves cut before the page was closed are still cut, on the same plant.
      // A draft kept by an earlier build is only the list, with no plant noted.
      const pot = ui.view.potKey || 'Pot1';
      if (pot !== onPot) { results = []; plant = null; onPot = pot; }
      const saved = store.read(trimDraft(onPot));
      const list = Array.isArray(saved) ? saved : saved?.results;
      if (!results.length && Array.isArray(list)) {
        results = list.slice(0, total);
        plant = saved.plant ?? null;
      }
      const now = plantIn(ui.view, ui.core.truth().seed);
      // With several pots the trays and seeds move for the others too: there a plant is known to be gone
      // only by this window sowing or finishing it, or seeing its pot empty (friends/core.js).
      if (plant && (ui.view.potKey ? plant.run !== now.run : newPlant(plant, now))) forget();
      plant = now;
      start();
    },
    update(ui) {
      // The pot is empty once the last cut is in: what was on the stem stays on the screen.
      if (!playing || !ui.view.pot.planted || (ui.view.pot.seeded || '') === seeded) return;
      sayHelp(ui.view);
      drawBud();
    },
    // This window sowed, or this plant is done: the next bud starts uncut.
    forget,
    // Another run is opening: it reads its own cuts.
    letGo() { results = []; },
    closed() {
      playing = false;
      clearTimeout(finishing);
      cancelAnimationFrame(frame);
      frame = 0;
    },
    // For the test: where the blades are, and whether a tap now would be clean.
    get state() { return { share, ready: performance.now() >= began, cuts: results.length, total, from: CLEAN_FROM, to: CLEAN_TO }; },
  };
}
