// Choosing a seed, by hand: two packets on the table, each printed with what it
// promises, so they compare row by row. Pick one up, turn it over, shake a few
// seeds out to look at them, put it back, then commit to one.
//
// The page plays the hands. The core only hears which packet: `seed <row>`.
// The data has no quality per packet, so every seed shaken out is a good one.
//
// With Large or Largest text, or a table too small for the full print, a packet
// keeps its name and price. The rest of its words are listed underneath, the two
// packets side by side, where the list can be scrolled.

import { seedPacket } from '../art.js';
import { capital, escapeHtml } from '../words.js';

export const VARIANTS = [
  { id: 'hand', label: 'Pick it up', pick: true },
  { id: 'pot', label: 'Drag to the pot' },
];

const W = 144;          // a packet's own size; the table scales it
const H = 214;
const MOST = 1.2;       // how much a big phone enlarges them
const SEEDS_H = 34;     // the room under a packet for what's shaken out
const READ_MIN = 64;    // big print: the least the list underneath gets
const SHAKE_PX = 14;    // how far a swing has to go to count
const HINTS = {
  table: 'Pick a packet up.',
  held: 'Swipe across to turn it. Shake it up and down.',
  pot: 'Tap to turn, shake for seeds, drag one to the pot.',
};

const seedSvg = (i) => {
  const tilt = [-24, 31, 8, -52, 60][i % 5];
  return `<svg viewBox="-14 -12 28 24" aria-hidden="true"><g transform="rotate(${tilt})">
    <ellipse rx="11" ry="8.5" fill="#4a3424" stroke="#a98c6c" stroke-width="1.2"/>
    <path d="M-8 -2 C-3 -6 2 1 8 -3 M-7 3 C-1 0 3 7 7 3" fill="none" stroke="#7b5c3f" stroke-width="1.5" stroke-linecap="round"/>
    <ellipse cx="-3" cy="-4" rx="3" ry="1.4" fill="#d9c5a5" opacity="0.55"/></g></svg>`;
};

const count = (n, word) => `${n} ${word}${n === 1 ? '' : 's'}`;
const harvest = (seed) => `about ${count(seed.days, 'day')}`;
const flowering = (seed, nightHours) => (seed.byLight ? `With ${nightHours}+ dark hours every night` : 'On its own clock, no timer');
const blurb = (seed) => `${seed.blurb.split('. ')[0]}.`;

// What one face of a packet prints. Name, price and how it flowers sit in the
// same places on both faces and on both packets.
function face(seed, back, nightHours) {
  const middle = back
    ? `<span class="pk-blurb">${escapeHtml(blurb(seed))}</span>
      <svg viewBox="-20 -38 40 40" aria-hidden="true">${seedPacket(seed.left)}</svg>
      <span>${seed.female}% female</span>`
    : `<span class="pk-facts">
        <span><i>Harvest</i><span>${harvest(seed)}</span></span>
        <span><i>Size</i><span>${escapeHtml(seed.size)}</span></span>
        <span class="pk-smell"><i>Smell</i><span>${escapeHtml(seed.scent)}</span></span>
      </span>`;
  const left = seed.left ? [`${count(seed.left, 'seed')} left`, `${seed.left} left`] : ['No seeds left', 'None left'];
  return `<strong class="pk-name">${escapeHtml(seed.name)}</strong>
    <span class="pk-price"><b>$${seed.price}</b><span class="pk-long">${left[0]}</span><span class="pk-short">${left[1]}</span></span>
    ${middle}
    <span class="pk-flowers"><small>Flowers</small>${flowering(seed, nightHours)}</span>`;
}

// Big print: the packets' words row by row, the left packet's and then the right's.
function compare(seeds, nightHours) {
  const rows = [['Harvest', harvest], ['Size', (s) => s.size], ['Smell', (s) => s.scent], ['Flowers', (s) => flowering(s, nightHours)], ['About', blurb]];
  return rows.map(([name, of]) => `<dt>${name}</dt>${seeds.map((seed) => `<dd>${escapeHtml(of(seed))}</dd>`).join('')}`).join('');
}

export function createPackets(game, { variant = 'hand' } = {}) {
  const toPot = variant === 'pot';
  const root = document.createElement('div');
  root.className = `screen pk pk-${toPot ? 'pot' : 'hand'}`;
  root.innerHTML = `
    <div class="screen-head"><h2>Pick a seed</h2><button type="button" class="btn quiet" data-act="stop">Stop</button></div>
    <div class="pk-table" data-at="table">
      <div class="pk-seeds" data-at="seeds" aria-live="polite"></div>
    </div>
    ${toPot ? '<button type="button" class="pk-potbtn" data-at="pot" aria-label="Plant the packet you last touched"><svg viewBox="0 0 120 76" aria-hidden="true"><path d="M14 16 H106 L94 74 H26 Z" fill="#6a5f55" stroke="#93877a" stroke-width="2"/><rect x="8" y="6" width="104" height="14" rx="3" fill="#7b6f63" stroke="#a3978a" stroke-width="2"/><ellipse cx="60" cy="9" rx="44" ry="4" fill="#3a2d23"/></svg><span>Plant here</span></button>' : ''}
    <div class="pk-read" data-at="read">
      <p class="pk-hint" data-at="hint" aria-live="polite"></p>
      <dl class="pk-compare" data-at="list" hidden></dl>
    </div>
    ${toPot ? '' : `<div class="screen-foot"><button type="button" class="btn" data-act="back">Put back</button><button type="button" class="btn primary" data-act="plant">Plant this one</button></div>`}`;
  const at = (name) => root.querySelector(`[data-at="${name}"]`);
  const table = at('table');

  let packets = [];
  let held = null;   // hand: the packet in your hand. pot: the one last touched
  let chosen = null;
  let leaving = 0;     // planted: the screen is about to go
  let grip = null;
  let asked = null;  // pot: a first tap on the pot asked about this packet
  let note = '';     // pot: what the pot said when tapped with no packet touched yet
  let nightHours = 0;
  let spilled = '';  // the seeds as drawn, so they only drop in when they're new
  let listed = '';   // the big print list as written
  let resized = 0;
  // A frame later: laying out can change the table's size, which this is watching.
  const watch = new ResizeObserver(() => { cancelAnimationFrame(resized); resized = requestAnimationFrame(layout); });

  // Prints both faces again, if anything on them has changed.
  function print(packet) {
    const faces = `<div class="pk-turn"><div class="pk-face">${face(packet.seed, false, nightHours)}</div><div class="pk-face back">${face(packet.seed, true, nightHours)}</div></div>`;
    if (faces === packet.faces) return false;
    const again = packet.faces !== '';
    packet.faces = faces;
    packet.el.innerHTML = faces;
    if (again) place(packet); // at once, or a turned packet would be seen to flip again
    return true;
  }

  function build(seeds) {
    for (const packet of packets) packet.el.remove();
    packets = seeds.slice(0, 2).map((seed, i) => {
      const el = document.createElement('div');
      el.className = 'pk-packet';
      el.tabIndex = 0;
      el.setAttribute('role', 'button');
      el.dataset.row = seed.row;
      table.appendChild(el);
      const packet = { seed, el, i, faces: '', turns: 0, out: 0, x: 0, y: 0, w: W, h: H, s: 1, room: 0, dx: 0, dy: 0, angle: 0 };
      print(packet);
      el.addEventListener('pointerdown', (event) => down(event, packet));
      el.addEventListener('pointermove', (event) => move(event, packet));
      el.addEventListener('pointerup', (event) => up(event, packet));
      el.addEventListener('pointercancel', (event) => { if (grip && event.pointerId === grip.id) drop(packet); });
      el.addEventListener('keydown', (event) => key(event, packet));
      return packet;
    });
  }

  function place(packet) {
    const { el, x, y, w, h, s, dx, dy, angle, i } = packet;
    const lean = !toPot && held !== packet ? (i ? 1.5 : -1.5) : 0;
    el.style.transform = `translate(${(x + dx - w / 2).toFixed(1)}px, ${(y + dy - h / 2).toFixed(1)}px) scale(${s.toFixed(3)}) rotate(${lean}deg)`;
    el.firstElementChild.style.transform = `rotateY(${angle}deg)`;
    const back = Math.abs(Math.round(angle / 180)) % 2 === 1;
    el.children[0].children[0].setAttribute('aria-hidden', String(back));
    el.children[0].children[1].setAttribute('aria-hidden', String(!back));
  }

  function layout() {
    table.style.height = '';
    // A phone held sideways: the stylesheet puts the table in a column of its own.
    const sideways = getComputedStyle(root).display === 'grid';
    const cramped = () => table.clientHeight < H * 0.85 + SEEDS_H + 8 || table.clientWidth < (W * 0.85 + 14) * 2;
    const big = document.documentElement.matches('.ts-large, .ts-largest') || (sideways && cramped());
    root.classList.toggle('pk-big', big);
    at('list').hidden = !big;
    words(); // before measuring: how long they are is part of the layout
    const w = table.clientWidth || 320;
    // Big print: as wide as half the table, and as tall as what's printed.
    const wide = big ? Math.floor(w / 2 - 4) : W;
    for (const packet of packets) {
      packet.el.style.width = `${wide}px`;
      packet.el.style.height = ''; // as tall as what's printed, to be measured
    }
    const tall = big ? Math.max(...packets.map((packet) => packet.el.offsetHeight)) : H;
    for (const packet of packets) {
      packet.w = wide;
      packet.h = tall;
      packet.el.style.height = `${tall}px`;
    }
    if (big && !sideways) {
      // Upright, the table takes what the packets need and the list takes the rest.
      const others = [...root.children].filter((part) => part !== table && part !== at('read'));
      const free = root.clientHeight - others.reduce((sum, part) => sum + part.offsetHeight, 0);
      table.style.height = `${Math.min(tall + SEEDS_H + 8, free - READ_MIN)}px`;
    }
    // Both packets stay on the table, side by side, so they can be compared
    // while one of them is in your hand.
    const h = table.clientHeight;
    // Big print is never enlarged, and only shrunk when it can't fit otherwise.
    const fits = big ? 1 : Math.min(MOST, (w / 2 - 14) / W);
    const s = Math.max(0.5, Math.min(fits, (h - SEEDS_H - 8) / tall));
    const top = Math.max(4, (h - tall * s - SEEDS_H) / 2);
    for (const packet of packets) {
      const mine = !toPot && held === packet;
      packet.s = s;
      const edge = big ? 0.25 : 0.26; // big print needs every pixel of its half
      packet.x = w * (packet.i ? 1 - edge : edge);
      packet.y = top + (tall * s) / 2 - (mine ? Math.min(6, top - 3) : 0);
      packet.room = top;
      packet.el.classList.toggle('inhand', mine);
      packet.el.classList.toggle('pk-aside', !toPot && Boolean(held) && !mine);
      packet.el.classList.toggle('planted', chosen === packet.seed.row);
      place(packet);
    }
    // Seeds lie under the packet they came out of.
    const seeds = at('seeds');
    seeds.style.top = `${top + tall * s + 3}px`;
    const drawn = packets.map((p) => `<div style="left:${p.i * 50}%">${Array.from({ length: p.out }, (_, i) => seedSvg(i + p.i * 2)).join('')}</div>`).join('');
    if (drawn !== spilled) seeds.innerHTML = spilled = drawn;
    const rows = big ? compare(packets.map((p) => p.seed), nightHours) : '';
    if (rows !== listed) at('list').innerHTML = listed = rows;
  }

  function words() {
    const picked = packets.find((p) => p.seed.row === chosen);
    let text = note || (toPot ? HINTS.pot : held ? HINTS.held : HINTS.table);
    if (held && held.out) text = 'Dark and firm: good seed.';
    if (held && !held.seed.left) text = 'None left in this one.';
    if (held && asked && asked.row === held.seed.row) text = `Plant ${held.seed.name}? Tap the pot again.`;
    if (picked) text = `${picked.seed.name} it is.`;
    if (at('hint').textContent !== text) {
      at('hint').textContent = text;
      at('read').scrollTop = 0; // big print: what's new is at the top of the list
    }
    if (toPot) {
      if (!grip) at('pot').classList.toggle('ready', Boolean(asked) && !picked);
      return;
    }
    root.querySelector('[data-act="back"]').disabled = !held || Boolean(chosen);
    const plant = root.querySelector('[data-act="plant"]');
    plant.disabled = !held || Boolean(chosen) || !held.seed.left;
    // Big print: one word, so the button stays one line tall.
    plant.textContent = chosen ? 'Chosen' : root.classList.contains('pk-big') ? 'Plant' : 'Plant this one';
  }

  // Back flat on the table, shut, with its seeds tipped back in.
  function settle(packet) {
    packet.out = 0;
    packet.turns = 0;
    packet.angle = 0;
  }

  function lift(packet) {
    if (held && held !== packet) settle(held);
    held = packet;
    game.sound('PickUp');
    layout();
  }

  function putBack() {
    if (!held || chosen) return;
    settle(held);
    held = null;
    game.sound('PutDown');
    layout();
  }

  function turn(packet, way = 1) {
    packet.turns += way;
    packet.angle = packet.turns * 180;
    game.sound('Paper');
    place(packet);
  }

  function spill(packet) {
    if (packet.out >= Math.min(5, packet.seed.left)) return;
    packet.out += 1;
    game.sound('Buds');
    game.buzz();
    layout();
  }

  function plant(packet) {
    if (chosen || !packet || !packet.seed.left) return;
    const reply = game.send(`seed ${packet.seed.row}`);
    if (!reply.ok) { game.refuse(reply.why); return; }
    chosen = packet.seed.row;
    asked = null;
    game.sound('Soil');
    game.buzz();
    layout();
    leaving = setTimeout(() => { leaving = 0; game.close(); }, 1600);
  }

  // A tap on the pot asks first. Only a second tap, or a drag, plants.
  function askPot() {
    if (chosen) return;
    if (!held) { note = 'Tap a packet first, or drag one here.'; words(); return; }
    if (!held.seed.left) { words(); return; }
    if (asked && asked.row === held.seed.row) {
      if (performance.now() - asked.at > 400) plant(held); // a double tap isn't an answer
      return;
    }
    asked = { row: held.seed.row, at: performance.now() };
    words();
  }

  // The packet itself has to be brought down to the pot: shaking it in place never
  // gets there. What lights the pot is exactly what lifting the finger will do.
  function wouldPlant(packet) {
    if (!toPot || !packet.seed.left) return false;
    const pot = at('pot').getBoundingClientRect();
    const box = table.getBoundingClientRect();
    const x = box.left + packet.x + packet.dx;
    const y = box.top + packet.y + packet.dy;
    return x > pot.left - 20 && x < pot.right + 20 && y > pot.top - 30;
  }

  function down(event, packet) {
    if (grip || chosen) return;
    event.preventDefault();
    try { packet.el.setPointerCapture(event.pointerId); } catch (error) { /* the pointer is gone already */ }
    grip = { id: event.pointerId, x: event.clientX, y: event.clientY, axis: '', from: event.clientY, dir: 0, swings: 0 };
    asked = null;
    note = '';
    if (toPot) { held = packet; words(); at('pot').classList.remove('ready'); }
  }

  function move(event, packet) {
    if (!grip || event.pointerId !== grip.id) return;
    const dx = event.clientX - grip.x;
    const dy = event.clientY - grip.y;
    if (!grip.axis) {
      if (Math.hypot(dx, dy) < 8) return;
      grip.axis = Math.abs(dx) > Math.abs(dy) ? 'x' : 'y';
      if (!toPot && held !== packet) lift(packet);
      packet.el.classList.add('dragging');
      table.classList.add('carrying');
    }
    // A swing counts when the finger turns round after going far enough.
    const travel = event.clientY - grip.from;
    if (grip.dir && Math.sign(travel) === grip.dir) grip.from = event.clientY;
    else if (Math.abs(travel) > SHAKE_PX) {
      grip.dir = Math.sign(travel);
      grip.from = event.clientY;
      grip.swings += 1;
      if (grip.swings >= 3 && grip.swings % 2 === 1) spill(packet);
    }
    if (toPot) {
      packet.dx = dx;
      packet.dy = dy;
      grip.lit = wouldPlant(packet);
      at('pot').classList.toggle('ready', grip.lit);
      packet.el.classList.toggle('over', grip.lit);
    } else if (grip.axis === 'x') packet.angle = packet.turns * 180 + Math.max(-180, Math.min(180, dx * 1.6));
    else packet.dy = Math.max(-Math.max(8, packet.room), Math.min(30, dy));
    place(packet);
  }

  function up(event, packet) {
    if (!grip || event.pointerId !== grip.id) return;
    const { axis, lit } = grip;
    const dx = event.clientX - grip.x;
    if (!axis) {
      grip = null;
      if (toPot || held === packet) turn(packet);
      else lift(packet);
      return;
    }
    packet.el.classList.remove('dragging'); // so the turn that follows is seen
    if (!toPot && axis === 'x' && Math.abs(dx) > 40) turn(packet, Math.sign(dx));
    drop(packet);
    if (lit) plant(packet);
  }

  // The finger is off it: the packet goes back to its place.
  function drop(packet) {
    grip = null;
    packet.dx = 0;
    packet.dy = 0;
    packet.angle = packet.turns * 180;
    packet.el.classList.remove('dragging', 'over');
    table.classList.remove('carrying');
    if (toPot) at('pot').classList.remove('ready');
    place(packet);
  }

  function key(event, packet) {
    if (chosen) return;
    if (event.key === 'Enter' || event.key === ' ') { if (toPot) { held = packet; asked = null; note = ''; } if (toPot || held === packet) turn(packet); else lift(packet); }
    else if (event.key === 'ArrowDown' && (toPot || held === packet)) { held = packet; note = ''; spill(packet); }
    else if (event.key === 'Escape') putBack();
    else return;
    event.preventDefault();
    words();
  }

  root.addEventListener('click', (event) => {
    if (event.target.closest('.pk-potbtn')) askPot();
    const button = event.target.closest('[data-act]');
    if (!button) return;
    if (button.dataset.act === 'back') putBack();
    if (button.dataset.act === 'plant') plant(held);
    if (button.dataset.act === 'stop') game.close();
  });

  return {
    el: root,
    region: 'full',
    // One screen, opened many times: everything about the last visit goes. What's
    // chosen and how many seeds are left come from the view.
    opened(ui) {
      held = null;
      grip = null;
      asked = null;
      note = '';
      chosen = ui.view.chosen || null;
      nightHours = ui.rules.tuning.NightHoursNeeded;
      at('seeds').innerHTML = spilled = '';
      table.classList.remove('carrying');
      build(ui.view.seeds);
      watch.observe(root);
      watch.observe(table);
      layout();
      at('read').scrollTop = 0;
    },
    // What's printed follows the view: seeds left, and which one is chosen.
    update(ui) {
      let stale = false;
      const next = ui.view.chosen || null;
      if (next !== chosen) {
        chosen = next;
        stale = true;
      }
      nightHours = ui.rules.tuning.NightHoursNeeded;
      for (const packet of packets) {
        packet.seed = ui.view.seeds.find((seed) => seed.row === packet.seed.row) || packet.seed;
        if (print(packet)) stale = true;
        packet.out = Math.min(packet.out, packet.seed.left);
      }
      if (stale) layout();
    },
    closed() {
      clearTimeout(leaving);
      leaving = 0;
      grip = null;
      asked = null;
      note = '';
      table.classList.remove('carrying');
      cancelAnimationFrame(resized);
      watch.disconnect();
    },
    get state() {
      return { held: held && held.seed.row, chosen, asked: asked && asked.row, packets: packets.map((p) => ({ row: p.seed.row, back: Math.abs(p.turns) % 2 === 1, out: p.out, name: capital(p.seed.name) })) };
    },
  };
}
