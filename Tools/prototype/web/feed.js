// Feeding, by hand: read the leaves, measure a capful from the bottle, tip it
// into the watering can. The cap has one line. Nothing says how full it is, or
// whether the plant wants any: that's the player's call, and leaving the food
// out is just as good a choice.
//
// The page plays the hands and draws what it is given. The core only hears
// `feed <capfuls>`, where 1.00 is filled exactly to the line.
//
// Two ways of doing it (opts.variant):
//   A  hold the bottle and it pours, faster the longer you hold; carry the cap
//      to the can.
//   B  tilt the bottle by dragging it, so the angle sets the flow; swipe the
//      cap over into the can.

// It draws its own can and buds: art.js needs words.js, which the try-out
// page doesn't carry.

const CAP_MOST = 1.5;          // the rim of the cap; anything more runs off
const CAP = { x: 172, floor: 182, width: 70, perCapful: 64 }; // the line is at 1.00
const HOLD_RATE = [0.22, 0.9]; // A: capfuls a second, at first and at most
const HOLD_RAMP_S = 1.6;       // A: how long until it's at its fastest
const DRIP = 0.04;             // A: what still runs out after you let go
const FLOW_FROM = 55;          // B: degrees of tilt where the food reaches the neck
const TILT_MOST = 112;
const TILT_PX = 150;           // B: how far the finger travels for a full tilt
const CAN_AT = 232;            // A: let the cap go right of this and it tips in
const HELP = {
  A: 'Hold the bottle. Carry the cap to the can.',
  B: 'Drag the bottle down. Swipe the cap to the can.',
};
const WHERE = ['A bottom leaf', 'A lower leaf', 'A middle leaf', 'A top leaf'];

const clamp = (v, lo, hi) => Math.max(lo, Math.min(hi, Number.isFinite(v) ? v : lo));
const clamp01 = (v) => clamp(v, 0, 1);
const f1 = (n) => n.toFixed(1);

function mix(from, to, t) {
  const rgb = (hex) => [1, 3, 5].map((i) => parseInt(hex.slice(i, i + 2), 16));
  const a = rgb(from);
  const b = rgb(to);
  return `#${a.map((v, i) => Math.round(v + (b[i] - v) * clamp01(t)).toString(16).padStart(2, '0')).join('')}`;
}

const CAN = `<path d="M-15 0 L-17 -27 L15 -27 L13 0 Z" fill="#6d7f92" stroke="#98abc0"/>
  <path d="M-16 -9 L-34 -27 L-39 -24" fill="none" stroke="#98abc0" stroke-width="4.5" stroke-linecap="round"/>
  <path d="M14 -23 C30 -24 30 -5 12 -5" fill="none" stroke="#98abc0" stroke-width="3.5"/>
  <path d="M-10 -27 C-8 -40 8 -40 10 -27" fill="none" stroke="#98abc0" stroke-width="3"/>`;

// The bud at the top: small lumps stacked narrower as they go up.
function topBud(fill, seed) {
  const count = Math.round(6 + fill * 16);
  let out = '';
  for (let i = 0; i < count; i += 1) {
    const up = i / count;
    const x = (((i * 37 + seed * 11) % 17) / 17 - 0.5) * (16 + fill * 26) * (1 - up * 0.7);
    const y = -up * (20 + fill * 30);
    const r = (4 + fill * 5) * (1 - up * 0.35);
    out += `<ellipse cx="${f1(x)}" cy="${f1(y)}" rx="${f1(r)}" ry="${f1(r * 0.82)}" fill="${['#6f9355', '#7da262', '#628549'][i % 3]}" stroke="#46613a" stroke-width="0.7"/>`
      + `<path d="M${f1(x)} ${f1(y - r * 0.3)} l${f1(r * 0.5)} ${f1(-r * 0.5)}" stroke="#d08a4a" stroke-width="0.9"/>`;
  }
  return out;
}

// One finger of a leaf, lying along +x from (0, 0). A burnt one ends brown,
// and the brown end hooks upwards, so it reads without colour too.
function finger(length, width, fill, edge, burn) {
  const half = (from) => `C${f1(length * 0.3)} ${f1(from * width)} ${f1(length * 0.7)} ${f1(from * width * 0.8)} ${f1(length)} 0`;
  let out = `<path d="M0 0 ${half(-1)} C${f1(length * 0.7)} ${f1(width * 0.8)} ${f1(length * 0.3)} ${f1(width)} 0 0Z" fill="${fill}" stroke="${edge}" stroke-width="0.8"/>`
    + `<path d="M0 0 L${f1(length * 0.82)} 0" stroke="${edge}" stroke-width="0.6" opacity="0.7"/>`;
  if (burn > 0.03) {
    const from = length * (1 - clamp(0.12 + burn * 0.36, 0, 0.45));
    const w = width * 0.45;
    const curl = length * 0.22 * burn;
    out += `<path d="M${f1(from)} ${f1(-w)} Q${f1(length * 0.95)} ${f1(-w * 0.7)} ${f1(length + 1)} ${f1(-curl * 0.4)} Q${f1(length * 0.93)} ${f1(w * 0.6)} ${f1(from)} ${f1(w)} L${f1(from + length * 0.05)} 0Z" fill="#8a5a24" stroke="#4a2c12" stroke-width="0.8"/>`
      + `<path d="M${f1(length)} ${f1(-curl * 0.3)} q${f1(curl * 0.8)} ${f1(-curl * 0.3)} ${f1(curl * 0.2)} ${f1(-curl * 1.2)}" fill="none" stroke="#3d2716" stroke-width="${f1(1 + burn * 2)}" stroke-linecap="round"/>`;
  }
  return out;
}

// A fan leaf pointing along +x. pale and burn are 0 to 1, for this leaf.
function fan(length, fingers, pale, burn, lush, droop) {
  const fill = mix(mix('#5d9c47', '#2f6b2c', lush), '#d8d06a', pale * 1.1);
  const edge = mix(mix('#3f7436', '#234a22', lush), '#8f8a3c', pale);
  const middle = (fingers - 1) / 2;
  let out = '';
  for (let i = 0; i < fingers; i += 1) {
    const off = i - middle;
    const reach = length * (1 - 0.2 * Math.abs(off));
    out += `<g transform="rotate(${f1(off * (26 - droop * 12) + droop * 25)})">${finger(reach, reach * 0.16, fill, edge, burn)}</g>`;
  }
  return out;
}

// How each leaf of this plant shows what it was given. Old, low leaves go pale
// first; tips burn all over, the new growth a little more.
function leafLooks(pot) {
  const yellow = clamp01(pot.yellowing);
  const tips = clamp01(pot.tipBurn);
  const seedling = pot.stage === 'Seedling';
  const levels = seedling ? [0] : clamp01(pot.size) < 0.35 ? [0, 1, 2] : [0, 1, 2, 3];
  return levels.map((level) => ({
    level,
    pale: clamp01(yellow * 2.2 - level * 0.55),
    burn: clamp01(tips * (0.85 + level * 0.1)),
    lush: clamp01(tips * 3),           // lush dark green comes just before trouble
    droop: clamp01((tips - 0.55) * 2), // and a bad case hangs
  }));
}

function plantSvg(pot) {
  const size = clamp01(pot.size);
  const seedling = pot.stage === 'Seedling';
  const tall = seedling ? 56 : 90 + size * 125;
  const looks = leafLooks(pot);
  const seed = Math.abs(Math.trunc(pot.seed || 0));
  const base = 236;
  let out = `<path d="M180 ${base} V${f1(base - tall)}" stroke="#5f7a45" stroke-width="${f1(3 + size * 6)}" stroke-linecap="round" fill="none"/>`;
  looks.forEach((look) => {
    const share = looks.length === 1 ? 0.75 : 0.3 + (look.level / looks.length) * 0.66;
    const y = base - tall * share;
    const length = seedling ? 46 : (62 + size * 48) * (1 - look.level * 0.11);
    for (const side of [-1, 1]) {
      const jitter = ((seed + look.level * 7 + (side > 0 ? 3 : 0)) % 9) - 4;
      const lift = (look.level * 9) - 2 + jitter - look.droop * 24;
      out += `<g data-leaf="${look.level}" class="feed-leaf" transform="translate(180 ${f1(y)}) scale(${side} 1) rotate(${f1(-lift)})">
        <path d="M0 0 H16" stroke="#6c8c4e" stroke-width="3"/><g transform="translate(14 0)">${fan(length, seedling ? 3 : 5, look.pale, look.burn, look.lush, look.droop)}</g></g>`;
    }
  });
  if (clamp01(pot.budFill) > 0.02) {
    const fill = clamp01(pot.budFill);
    out += `<g transform="translate(180 ${f1(base - tall + 14)})">${topBud(fill, seed)}</g>`;
  } else {
    const top = fan(22, 3, 0, looks[looks.length - 1].burn, looks[0].lush, 0);
    out += `<g transform="translate(180 ${f1(base - tall)}) rotate(-90)">${top}</g>`;
  }
  return `${out}<path d="M132 ${base - 2} H228 L218 264 H142 Z" fill="#6b5346" stroke="#927565"/><ellipse cx="180" cy="${base - 2}" rx="48" ry="6" fill="#3a2f28"/>`;
}

const BOTTLE = `<rect x="-13" y="0" width="26" height="5" rx="2" fill="#93a386"/>
  <path d="M-10 4 H10 V26 C28 34 30 40 30 52 V122 Q30 130 22 130 H-22 Q-30 130 -30 122 V52 C-30 40 -28 34 -10 26 Z" fill="#3f4a3a" stroke="#93a386" stroke-width="2"/>
  <rect x="-25" y="62" width="50" height="44" rx="3" fill="#e6dfcd"/>
  <text x="0" y="89" text-anchor="middle" font-size="14" font-weight="700" fill="#3a332b">FOOD</text>`;

export function createFeed(game, { variant = 'B' } = {}) {
  const way = variant === 'A' ? 'A' : 'B';
  const half = CAP.width / 2;
  const rim = CAP.floor - CAP.perCapful * CAP_MOST;
  const line = CAP.floor - CAP.perCapful;

  const root = document.createElement('div');
  root.className = 'screen feed';
  root.dataset.way = way;
  root.innerHTML = `
    <div class="screen-head"><h2>Feeding</h2><button type="button" class="btn quiet small" data-act="close">Put it down</button></div>
    <div class="feed-plant">
      <svg viewBox="0 0 360 268" preserveAspectRatio="xMidYMax meet" role="img" aria-label="The plant. Tap a leaf to look closer." data-at="plant"></svg>
      <span class="feed-hint">Tap a leaf to look closer</span>
      <div class="feed-close" data-at="close" hidden>
        <svg viewBox="0 -110 260 220" preserveAspectRatio="xMidYMid meet" aria-hidden="true" data-at="leaf"></svg>
        <span data-at="where"></span><button type="button" class="btn small" data-act="back">Back</button>
      </div>
    </div>
    <p class="feed-help">${HELP[way]}</p>
    <div class="feed-bench">
      <svg viewBox="0 0 360 204" preserveAspectRatio="xMidYMid meet" data-at="bench" aria-label="Bottle, cap and watering can">
        <path d="M6 ${CAP.floor + 3} H354" stroke="#464c56" stroke-width="3"/>
        <g transform="translate(300 ${CAP.floor}) scale(2.1)">${CAN}</g>
        <g data-at="bottle">${BOTTLE}</g>
        <path data-at="stream" stroke="#b98a3c" stroke-linecap="round" fill="none"/>
        <g data-at="cap">
          <rect data-at="liquid" x="${CAP.x - half + 3}" width="${CAP.width - 6}" y="${CAP.floor}" height="0" fill="#b98a3c"/>
          <path d="M${CAP.x - half} ${rim} V${CAP.floor - 6} q0 6 6 6 H${CAP.x + half - 6} q6 0 6 -6 V${rim}" fill="#dfe6ee" fill-opacity="0.12" stroke="#e8edf3" stroke-width="3"/>
          <path data-at="line" d="M${CAP.x - half - 7} ${line} h20 M${CAP.x + half + 7} ${line} h-20" stroke="#f3f1ec" stroke-width="2.5"/>
          <path d="M${CAP.x - half + 13} ${line} H${CAP.x + half - 13}" stroke="#f3f1ec" stroke-width="1" stroke-dasharray="3 4" opacity="0.7"/>
        </g>
        <rect data-grab="bottle" x="0" y="20" width="118" height="184" fill="transparent"/>
        <rect data-grab="cap" x="${CAP.x - 48}" y="62" width="96" height="140" fill="transparent"/>
      </svg>
      <button type="button" class="btn small feed-back" data-act="empty" hidden>Pour it back</button>
      <span class="feed-word" data-at="word" role="status"></span>
    </div>`;
  const at = (name) => root.querySelector(`[data-at="${name}"]`);
  const bench = at('bench');

  let amount = 0;
  let tilt = 0;
  let pot = null;
  let potKey = '';
  let looking = null;  // the level of the leaf under the eye
  let grip = null;     // { what, id, start, at }
  let held = 0;        // A: seconds the bottle has been held this time
  let drip = 0;        // A: what's still to run out
  let swing = 0;       // the cap's tip into the can, in degrees
  let carry = [0, 0];
  let frame = 0;
  let last = 0;
  let tipping = 0;

  const rate = () => {
    if (grip && grip.what === 'bottle') {
      if (way === 'A') return HOLD_RATE[0] + (HOLD_RATE[1] - HOLD_RATE[0]) * clamp01(held / HOLD_RAMP_S) ** 2;
      return tilt <= FLOW_FROM ? 0 : 0.1 + 1.1 * ((tilt - FLOW_FROM) / (TILT_MOST - FLOW_FROM)) ** 2;
    }
    return drip > 0 ? 0.2 : 0;
  };

  function draw() {
    // The bottle stands on the left, and moves over the cap as it tips.
    const share = clamp01(tilt / TILT_MOST);
    const over = clamp01(share * 1.7);
    const mouthX = 58 + (CAP.x - 8 - 58) * over;
    const mouthY = 52 - 26 * over;
    at('bottle').setAttribute('transform', `translate(${f1(mouthX)} ${f1(mouthY)}) rotate(${f1(tilt)})`);
    const height = CAP.perCapful * amount;
    at('liquid').setAttribute('y', f1(CAP.floor - height));
    at('liquid').setAttribute('height', f1(height));
    const flow = rate();
    at('stream').setAttribute('d', flow > 0 ? `M${f1(mouthX + 1)} ${f1(mouthY + 3)} q7 3 7 15 V${f1(CAP.floor - Math.max(3, height))}${amount >= CAP_MOST ? ` M${CAP.x + half} ${rim} q8 4 7 24 V${CAP.floor}` : ''}` : '');
    at('stream').setAttribute('stroke-width', f1(1.5 + flow * 6));
    const lean = swing / TILT_MOST;
    at('cap').setAttribute('transform', `translate(${f1(carry[0] + lean * 66)} ${f1(carry[1] - lean * 28)}) rotate(${f1(swing)} ${CAP.x + half} ${rim})`);
    root.querySelector('[data-act="empty"]').hidden = !(amount > 0) || tipping !== 0 || Boolean(grip);
  }

  function step(now) {
    frame = 0;
    const dt = Math.min(0.05, Math.max(0, (now - last) / 1000));
    last = now;
    const pouring = grip && grip.what === 'bottle';
    if (pouring && way === 'A') {
      held += dt;
      tilt = Math.min(TILT_MOST - 8, tilt + dt * 500);
    }
    const flow = rate();
    let more = flow * dt;
    if (!pouring && drip > 0) { more = Math.min(drip, more); drip -= more; }
    amount = Math.min(CAP_MOST, amount + more);
    // Let go, and the bottle stands itself back up.
    if (!pouring && drip <= 0) tilt = Math.max(0, tilt - dt * 360);
    draw();
    if (pouring || drip > 0 || tilt > 0) frame = requestAnimationFrame(step);
  }

  function run() {
    if (frame) return;
    last = performance.now();
    frame = requestAnimationFrame(step);
  }

  function rest() { // the cap back in its place
    carry = [0, 0];
    swing = 0;
    draw();
  }

  function tip() {
    const line2 = `feed ${amount.toFixed(2)}`;
    grip = null;
    const reply = game.send(line2);
    if (!reply.ok) { game.refuse(reply.why); rest(); return; }
    game.sound('PotDrips');
    game.buzz();
    amount = 0;
    at('word').textContent = 'Into the can.';
    carry = way === 'A' ? [88, -40] : [0, 0];
    swing = TILT_MOST;
    tipping = setTimeout(() => { tipping = 0; rest(); }, 700);
    draw();
  }

  function point(event) {
    const p = new DOMPoint(event.clientX, event.clientY).matrixTransform(bench.getScreenCTM().inverse());
    return [p.x, p.y];
  }

  bench.addEventListener('pointerdown', (event) => {
    const what = event.target.dataset.grab;
    if (!what || grip || tipping || !event.isPrimary) return;
    event.preventDefault();
    if (what === 'cap' && !(amount > 0)) return;
    grip = { what, id: event.pointerId, start: point(event), screen: [event.clientX, event.clientY] };
    try { bench.setPointerCapture(event.pointerId); } catch { /* a made-up pointer */ }
    at('word').textContent = '';
    if (what === 'bottle') {
      held = 0;
      drip = 0;
      game.sound('PickUp');
      run();
    } else drip = 0;
    draw();
  });

  bench.addEventListener('pointermove', (event) => {
    if (!grip || event.pointerId !== grip.id) return;
    const dx = event.clientX - grip.screen[0];
    const dy = event.clientY - grip.screen[1];
    if (grip.what === 'bottle') {
      if (way === 'B') tilt = clamp(((dx + dy) / TILT_PX) * TILT_MOST, 0, TILT_MOST);
      return;
    }
    if (way === 'A') {
      const [x, y] = point(event);
      carry = [clamp(x - grip.start[0], -60, 150), clamp(y - grip.start[1], -90, 16)];
    } else {
      swing = clamp(dx * 1.25, 0, TILT_MOST);
      if (swing >= 100) { tip(); return; }
    }
    draw();
  });

  function release(event, cancelled) {
    if (!grip || event.pointerId !== grip.id) return;
    const { what } = grip;
    grip = null;
    if (what === 'bottle') {
      if (way === 'A' && !cancelled && held > 0.15 && amount < CAP_MOST) drip = DRIP;
      run();
    } else if (way === 'A' && !cancelled && CAP.x + carry[0] >= CAN_AT) tip();
    else rest();
    draw();
  }
  bench.addEventListener('pointerup', (event) => release(event, false));
  bench.addEventListener('pointercancel', (event) => release(event, true));

  function drawClose() {
    const look = pot && leafLooks(pot).find((l) => l.level === looking);
    at('close').hidden = !look;
    if (!look) { looking = null; return; }
    at('where').textContent = pot.stage === 'Seedling' ? 'A first leaf' : WHERE[look.level];
    at('leaf').innerHTML = `<path d="M0 0 H30" stroke="#6c8c4e" stroke-width="5"/><g transform="translate(28 0)">${fan(200, 5, look.pale, look.burn, look.lush, look.droop)}</g>`;
  }

  // Ask what is under the finger: a phone may hand the tap to the leaf next door.
  at('plant').addEventListener('pointerup', (event) => {
    const leaf = document.elementFromPoint(event.clientX, event.clientY)?.closest('[data-leaf]');
    if (!leaf) return;
    looking = Number(leaf.dataset.leaf);
    game.sound('Paper');
    drawClose();
  });

  root.addEventListener('click', (event) => {
    const button = event.target.closest('[data-act]');
    if (!button) return;
    if (button.dataset.act === 'close') game.close();
    else if (button.dataset.act === 'back') { looking = null; drawClose(); }
    else if (button.dataset.act === 'empty') { amount = 0; drip = 0; at('word').textContent = ''; draw(); }
  });

  function update(ui) {
    pot = ui.view.pot;
    const key = [pot.stage, pot.size, pot.budFill, pot.yellowing, pot.tipBurn, pot.seed].join();
    if (key === potKey) return;
    potKey = key;
    at('plant').innerHTML = plantSvg(pot);
    at('word').textContent = '';
    drawClose();
  }

  function still() { // nothing in the hand
    grip = null;
    drip = 0;
    tilt = 0;
    cancelAnimationFrame(frame);
    frame = 0;
    clearTimeout(tipping);
    tipping = 0;
    rest();
  }

  return {
    el: root,
    region: 'full',
    opened(ui) {
      looking = null;
      potKey = '';
      at('word').textContent = '';
      still();
      update(ui);
    },
    update,
    // A new plant: an empty cap.
    forget() { amount = 0; potKey = ''; still(); },
    closed: still,
    // For the test.
    get state() { return { way, amount, tilt, looking, pouring: Boolean(grip && grip.what === 'bottle') || drip > 0 }; },
  };
}
