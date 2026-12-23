// Picking male flowers, by hand: after broken nights a female plant grows a few
// small smooth pale-green pods, in little bunches at the joints, behind the
// buds. Turn the plant to find them, part the bud, and pinch the pods off one
// at a time. Buds and leaves never come off.
//
// The page plays the hands. The core only hears each one picked: `flower pick <i>`.

import { buds } from '../art.js';

export const VARIANTS = [
  { id: 'close', label: 'Look closer', pick: true },
  { id: 'hold', label: 'Pinch on the plant' },
];

const REACH_PX = 24;   // half of a finger's target
const PULL_PX = 46;    // how far a pinch has to travel before the pod comes off
const PART_PX = 30;    // how far a finger pushes the bud aside
const HOLD_MS = 220;   // how long a finger rests before it has a grip
const LEAVE_MS = 1600; // how long "some are left" stays up before the screen goes
const DONE_MS = 1600;  // and how long the last pod's good news does
const TURN = 0.014;    // radians for each pixel dragged
const TIERS = [252, 215, 178, 141, 104, 68];
const PODS = [[1, 16], [-11, 9], [11, 10]]; // where a joint's pods hang, behind its bud
const HINTS = {
  close: 'Drag to turn the plant. Tap a bud to look closer.',
  hold: 'Drag to turn. Hold a bud to part it.',
  shut: 'Push the bud aside to look behind it.',
  pods: 'Male flowers. Pull each pod off.',
  hairs: 'Only pale hairs here. Nothing to pick.',
  clear: 'Nothing left on this one.',
  stays: 'Buds and leaves stay on.',
  grip: 'Now pull: one pod comes off.',
};

const f = (n) => n.toFixed(1);
const maleFlowers = (n) => `${n} male flower${n === 1 ? '' : 's'}`;

const podSvg = (x, y) => `<path d="M0 1 Q${f(x * 0.7)} ${f(y * 0.3)} ${f(x)} ${f(y - 4)}" fill="none" stroke="#9dbb74" stroke-width="1.5"/>
  <path d="M${f(x)} ${f(y - 5.5)} C${f(x + 6)} ${f(y - 5)} ${f(x + 6.5)} ${f(y + 3)} ${f(x)} ${f(y + 6.5)} C${f(x - 6.5)} ${f(y + 3)} ${f(x - 6)} ${f(y - 5)} ${f(x)} ${f(y - 5.5)} Z" fill="#cde59d" stroke="#57713a" stroke-width="0.9"/>
  <ellipse cx="${f(x - 2)}" cy="${f(y - 1)}" rx="1.1" ry="2.2" fill="#f2f9da"/>`;

// A joint, drawn around (0, 0): two small leaves, the two pale hairs of its
// female flower and the bud, in two halves that part. Any pods still on it hang
// behind the bud. `open` runs from 0, shut, to 1, parted. `pull` draws one pod
// out of place, under a finger.
function jointSvg(node, picked, open = node.parted ? 1 : 0, pull = null) {
  const leaf = (angle) => `<path transform="rotate(${angle})" d="M0 0 C7 -7 17 -8 26 0 C17 8 7 7 0 0 Z" fill="#577a43" stroke="#3d5630" stroke-width="0.8"/>`;
  const half = (side) => `<g transform="translate(${f(side * (4.5 + 13 * open))} ${f(4 - 2 * open)}) rotate(${f(side * 32 * open)})">${buds(6, 13, 19, node.seed * 2 + (side > 0 ? 1 : 0), 5.4)}</g>`;
  const pods = node.pods.map((i, slot) => {
    let [x, y] = PODS[slot];
    if (picked.has(i)) return open ? `<path d="M0 1 l${f(x * 0.4)} ${f(y * 0.4)}" stroke="#9dbb74" stroke-width="2" stroke-linecap="round"/>` : '';
    if (pull && pull.slot === slot) { x += pull.x; y += pull.y; }
    return podSvg(x, y);
  }).join('');
  return `${leaf(14)}${leaf(166)}
    <path d="M0 0 C-1 -11 -6 -17 -11 -25 M0 0 C1 -11 6 -17 11 -25" fill="none" stroke="#f4f1e4" stroke-width="1.8" stroke-linecap="round"/>
    ${open < 1 ? pods : ''}${half(-1)}${half(1)}${open < 1 ? '' : pods}`;
}

const fanLeaf = () => [-70, -36, 0, 36, 70].map((a) => {
  const long = a === 0 ? 44 : Math.abs(a) < 50 ? 37 : 26;
  return `<path transform="rotate(${a})" d="M0 6 C-10 -${long * 0.35} -6 -${long * 0.8} 0 -${long} C6 -${long * 0.8} 10 -${long * 0.35} 0 6 Z" fill="#4d6c3d" stroke="#355029" stroke-width="1"/>`;
}).join('') + '<path d="M0 22 V4" stroke="#5f7a45" stroke-width="3"/>';

// Three joints at each height, a third of a turn apart. The bunches of pods are
// spread so no single side shows them all.
function grow(total) {
  const nodes = [];
  TIERS.forEach((y, tier) => {
    for (let k = 0; k < 3; k += 1) {
      nodes.push({ y: y + [0, -13, 11][k], angle: k * 2.094 + tier * 0.75 + (Math.random() - 0.5) * 0.35, r: 126 - tier * 11, seed: tier * 3 + k + 11, pods: [], parted: false });
    }
  });
  // Two or three pods to a bunch. Each bunch goes to the free joint nearest its
  // own share of the way round, one at each height while there are heights left.
  const bunches = Math.min(nodes.length, Math.max(1, Math.floor(total / 2)));
  const start = Math.random() * 6.28;
  const heights = TIERS.map((_, tier) => tier).sort(() => Math.random() - 0.5);
  const joints = [];
  for (let b = 0; b < bunches; b += 1) {
    const want = start + (b * 6.283) / bunches;
    const tier = heights[b % heights.length];
    const near = (n) => Math.cos(nodes[n].angle - want) - (Math.floor(n / 3) === tier ? 0 : 2);
    const best = nodes.map((_, n) => n).filter((n) => !joints.includes(nodes[n])).sort((x, y) => near(y) - near(x))[0];
    joints.push(nodes[best]);
  }
  for (let i = 0; i < total; i += 1) joints[i % joints.length].pods.push(i);
  // Big leaves that hide a joint until the plant is turned. Some hide nothing.
  const hidden = joints.slice(0, 3).concat(nodes.filter((n) => !n.pods.length).slice(0, 3));
  const leaves = hidden.map((n, j) => ({ y: n.y + 14, angle: n.angle + (j % 2 ? 0.3 : -0.3), r: Math.min(n.r + 18, 118), tilt: j % 2 ? 35 : -35 }));
  return { total, nodes, leaves };
}

// A point on the screen, in a drawing's own units.
function inside(drawing, x, y) {
  const point = drawing.createSVGPoint();
  point.x = x;
  point.y = y;
  return point.matrixTransform(drawing.getScreenCTM().inverse());
}

export function createFlowers(game, { variant = 'close' } = {}) {
  const hold = variant === 'hold';
  const root = document.createElement('div');
  root.className = `screen fl fl-${hold ? 'hold' : 'close'}`;
  root.innerHTML = `
    <div class="screen-head"><h2>Male flowers</h2><button type="button" class="btn quiet" data-act="stop">Stop</button></div>
    <div class="fl-stage">
      <svg viewBox="0 26 320 296" preserveAspectRatio="xMidYMid meet" data-at="svg" tabindex="0" role="application" aria-label="The plant. Arrow keys turn it.">
        <g data-at="plant"></g><g data-at="grip"></g>
      </svg>
      <div class="fl-loupe" data-at="loupe" hidden>
        <svg viewBox="-36 -37 72 72" data-at="lens" role="button" tabindex="0" aria-label="Up close"></svg>
        <button type="button" class="btn" data-act="back">Back to the plant</button>
      </div>
    </div>
    <p class="fl-hint" data-at="hint" aria-live="polite"></p>
    <div class="fl-count" data-at="count"></div>`;
  const at = (name) => root.querySelector(`[data-at="${name}"]`);
  const svg = at('svg');
  const lens = at('lens');

  let total = 5;
  let plant = null;
  let picked = new Set();
  let rot = 0;
  let close = null;     // the joint under the glass
  let drag = null;      // a finger on the plant
  let pinch = null;     // a finger on the glass
  let holding = 0;
  let closing = 0;
  let leaving = 0;      // Stop was pressed with some left: the screen is about to go
  let sending = false;

  // How many are still on a joint, and on the whole plant.
  const onJoint = (node) => node.pods.filter((i) => !picked.has(i)).length;
  const toGo = () => Math.max(0, total - picked.size);

  const spot = (item) => {
    const a = item.angle + rot;
    const z = Math.cos(a);
    return { x: 160 + Math.sin(a) * item.r, y: item.y + z * 7, z, s: 0.82 + z * 0.22 };
  };

  function draw() {
    const things = [];
    for (const node of plant.nodes) {
      const p = spot(node);
      things.push({ z: p.z, html: `<g opacity="${f(p.z > 0.1 ? 1 : 0.45)}"><path d="M160 ${node.y + 16} Q${f((160 + p.x) / 2)} ${f(p.y + 14)} ${f(p.x)} ${f(p.y)}" fill="none" stroke="#5f7a45" stroke-width="${f(3 + p.z)}"/>
        <g transform="translate(${f(p.x)} ${f(p.y)}) scale(${f(p.s)})">${jointSvg(node, picked)}</g></g>` });
    }
    for (const leaf of plant.leaves) {
      const p = spot(leaf);
      things.push({ z: p.z + 0.05, html: `<g opacity="${f(p.z > 0 ? 1 : 0.4)}" transform="translate(${f(p.x)} ${f(p.y)}) scale(${f(p.s)}) rotate(${leaf.tilt})">${fanLeaf()}</g>` });
    }
    things.push({ z: 0, html: '<path d="M160 290 V50" stroke="#5f7a45" stroke-width="9" stroke-linecap="round"/>' });
    things.sort((a, b) => a.z - b.z);
    at('plant').innerHTML = `${things.map((t) => t.html).join('')}<path d="M112 286 H208 L196 318 H124 Z" fill="#6a5f55" stroke="#93877a" stroke-width="2"/>`;
  }

  function count() {
    const left = toGo();
    at('count').innerHTML = `${Array.from({ length: total }, (_, i) => `<i class="${i < picked.size ? 'done' : ''}"></i>`).join('')}<span>${left ? `${picked.size} picked, ${left} left` : `All ${total} picked`}</span>`;
  }

  const say = (words) => { at('hint').textContent = words; };
  const allPicked = () => `All ${maleFlowers(total)} picked.`;
  const idle = () => (!toGo() ? allPicked() : hold ? HINTS.hold : HINTS.close);
  const atJoint = (node) => (!node.parted ? HINTS.shut : onJoint(node) ? HINTS.pods : node.pods.length ? HINTS.clear : HINTS.hairs);
  const offWords = () => (toGo() ? `Off it comes. ${toGo()} to go.` : allPicked());

  function part(node) {
    if (node.parted) return;
    node.parted = true;
    game.sound('Paper');
    draw();
  }

  // One pod off a joint: the one under the finger, or the next one there.
  function off(node, slot = node.pods.findIndex((i) => !picked.has(i))) {
    const i = node.pods[slot];
    if (i === undefined || picked.has(i)) return false;
    sending = true; // the game may redraw before the count is kept here
    const reply = game.send(`flower pick ${i}`);
    sending = false;
    if (!reply.ok) { game.refuse(reply.why); return false; }
    picked.add(i);
    game.sound('Snip');
    game.buzz();
    if (!toGo()) {
      game.sound('StepDone');
      leaving = setTimeout(() => { leaving = 0; game.close(); }, DONE_MS);
    }
    draw();
    count();
    return true;
  }

  // ----- The glass -----

  function drawLens(open, pull) {
    lens.innerHTML = `<circle cy="-1" r="35" fill="#22272e" stroke="#6f7784" stroke-width="0.8"/>
      <path d="M0 33 V-35" stroke="#5f7a45" stroke-width="4"/>${jointSvg(close, picked, open, pull)}`;
  }

  function lookAt(node) {
    close = node;
    at('loupe').hidden = false;
    drawLens();
    say(atJoint(node));
    game.sound('Tap');
  }

  function away() {
    clearTimeout(closing);
    close = null;
    pinch = null;
    at('loupe').hidden = true;
    say(idle());
  }

  function partHere() {
    part(close);
    drawLens();
    say(atJoint(close));
  }

  function pickHere(slot) {
    if (!off(close, slot)) { drawLens(); return; }
    drawLens();
    say(offWords());
    if (!onJoint(close)) closing = setTimeout(away, 700);
  }

  lens.addEventListener('pointerdown', (event) => {
    if (!close || pinch || leaving) return;
    event.preventDefault();
    try { lens.setPointerCapture(event.pointerId); } catch (error) { /* the pointer is gone already */ }
    let slot = -1;
    if (close.parted) {
      // The pod nearest the finger, if one is in reach.
      const p = inside(lens, event.clientX, event.clientY);
      let best = REACH_PX / lens.getScreenCTM().a;
      close.pods.forEach((i, n) => {
        const far = Math.hypot(p.x - PODS[n][0], p.y - PODS[n][1]);
        if (!picked.has(i) && far < best) { best = far; slot = n; }
      });
    }
    if (slot >= 0) say(HINTS.pods);
    pinch = { id: event.pointerId, x: event.clientX, y: event.clientY, slot };
  });
  lens.addEventListener('pointermove', (event) => {
    if (!pinch || event.pointerId !== pinch.id || !close) return;
    const dx = event.clientX - pinch.x;
    const dy = event.clientY - pinch.y;
    const long = Math.hypot(dx, dy);
    if (!close.parted) {
      // The bud goes as far as the finger pushes it.
      if (long >= PART_PX) { pinch = null; partHere(); }
      else drawLens(long / PART_PX);
      return;
    }
    if (pinch.slot < 0) {
      if (long >= PULL_PX) say(HINTS.stays); // a bud or a leaf doesn't come off
      return;
    }
    if (long >= PULL_PX) {
      const { slot } = pinch;
      pinch = null;
      pickHere(slot);
      return;
    }
    // It gives a little before it lets go.
    const give = 0.55 / lens.getScreenCTM().a;
    drawLens(1, { slot: pinch.slot, x: dx * give, y: dy * give });
  });
  lens.addEventListener('pointerup', (event) => {
    if (!pinch || event.pointerId !== pinch.id) return;
    pinch = null;
    if (!close) return;
    if (!close.parted) partHere(); // a tap parts it too
    else drawLens();
  });
  lens.addEventListener('pointercancel', () => { pinch = null; if (close) drawLens(); });
  lens.addEventListener('keydown', (event) => {
    if (event.key === 'Escape') away();
    if ((event.key !== 'Enter' && event.key !== ' ') || !close || leaving) return;
    event.preventDefault();
    if (!close.parted) partHere();
    else if (onJoint(close)) pickHere();
    else away();
  });

  // ----- The plant -----

  // The front joint under a finger, if any.
  function under(x, y) {
    const p = inside(svg, x, y);
    const reach = REACH_PX / svg.getScreenCTM().a;
    let best = null;
    let bestScore = 1;
    for (const node of plant.nodes) {
      const s = spot(node);
      if (s.z < 0.15) continue;
      const score = Math.hypot(p.x - s.x, p.y - s.y - 5) / reach - s.z * 0.15;
      if (score < bestScore) { best = node; bestScore = score; }
    }
    return best;
  }

  // The joint in your fingers, bud parted, drawn bigger on top of the plant.
  function fingers(node, pull) {
    if (!node) { at('grip').innerHTML = ''; return; }
    const s = spot(node);
    const x = Math.max(40, Math.min(280, s.x));
    const y = Math.max(66, Math.min(282, s.y));
    at('grip').innerHTML = `<circle cx="${f(x)}" cy="${f(y)}" r="37" fill="#22272e" stroke="#f2b134" stroke-width="3"/>
      <g transform="translate(${f(x)} ${f(y)}) scale(1.3)">${jointSvg(node, picked, 1, pull)}</g>`;
  }

  function release() {
    clearTimeout(holding);
    drag = null;
    if (plant) { fingers(null); draw(); }
  }

  svg.addEventListener('pointerdown', (event) => {
    if (drag || close || leaving) return;
    event.preventDefault();
    try { svg.setPointerCapture(event.pointerId); } catch (error) { /* the pointer is gone already */ }
    drag = { id: event.pointerId, x: event.clientX, y: event.clientY, rot, turning: false, gripped: null, spent: false, node: under(event.clientX, event.clientY) };
    if (hold && drag.node) {
      holding = setTimeout(() => {
        if (!drag || drag.turning) return;
        drag.gripped = drag.node;
        part(drag.node);
        fingers(drag.node);
        game.sound('PickUp');
        game.buzz();
        say(onJoint(drag.node) ? HINTS.grip : atJoint(drag.node));
      }, HOLD_MS);
    }
  });

  svg.addEventListener('pointermove', (event) => {
    if (!drag || event.pointerId !== drag.id || drag.spent) return;
    const dx = event.clientX - drag.x;
    const dy = event.clientY - drag.y;
    const node = drag.gripped;
    if (node) {
      if (Math.hypot(dx, dy) >= PULL_PX) {
        drag.gripped = null;
        drag.spent = true; // one pull, one pod
        fingers(null);
        if (!onJoint(node)) say(node.pods.length ? HINTS.clear : HINTS.stays);
        else if (off(node)) say(offWords());
        return;
      }
      // The next pod follows the finger a little before it gives.
      const give = 0.4 / svg.getScreenCTM().a;
      fingers(node, { slot: node.pods.findIndex((i) => !picked.has(i)), x: dx * give, y: dy * give });
      return;
    }
    if (!drag.turning && Math.hypot(dx, dy) < 9) return;
    drag.turning = true;
    clearTimeout(holding);
    rot = drag.rot + dx * TURN;
    draw();
  });

  svg.addEventListener('pointerup', (event) => {
    if (!drag || event.pointerId !== drag.id) return;
    const { turning, node, gripped, spent } = drag;
    release();
    if (turning || spent || !node) return;
    if (!hold) lookAt(node);
    else if (gripped) say(idle());
    else say('Hold still a moment, then pull.');
  });
  svg.addEventListener('pointercancel', release);
  svg.addEventListener('keydown', (event) => {
    if (event.key !== 'ArrowLeft' && event.key !== 'ArrowRight') return;
    event.preventDefault();
    rot += event.key === 'ArrowLeft' ? -0.35 : 0.35;
    draw();
  });

  // ----- Leaving -----

  // What's picked stays picked: the core heard each one as it came off.
  // With some still on, say how many before going. A second press goes at once.
  function stop() {
    const left = toGo();
    if (!left || leaving) {
      clearTimeout(leaving);
      leaving = 0;
      game.close();
      return;
    }
    release();
    away();
    say(`${maleFlowers(left)} still on the plant.`);
    root.classList.add('leaving');
    leaving = setTimeout(() => { leaving = 0; game.close(); }, LEAVE_MS);
  }

  root.addEventListener('click', (event) => {
    const button = event.target.closest('[data-act]');
    if (!button) return;
    if (button.dataset.act === 'back') away();
    if (button.dataset.act === 'stop') stop();
  });

  function renew() {
    plant = grow(total);
    picked = new Set();
    rot = Math.random() * 6.28;
  }

  function catchUp(known) {
    for (let i = 0; picked.size < Math.min(total, known); i += 1) picked.add(i);
  }

  return {
    el: root,
    region: 'full',
    // One screen, opened many times: the last visit's fingers, timers, words and
    // parted buds go. What's picked comes from the view.
    opened(ui) {
      total = ui.rules.tuning.MaleFlowers;
      const known = ui.view.plant.picked || 0;
      // What's picked stays picked, until there is a new plant.
      if (!plant || plant.total !== total || known < picked.size) renew();
      catchUp(known);
      for (const node of plant.nodes) node.parted = false;
      clearTimeout(leaving);
      leaving = 0;
      sending = false;
      root.classList.remove('leaving');
      release(); // no finger on the plant, and the plant redrawn
      away();    // no glass, and the first words again
      count();
    },
    // The count can move without these hands: follow it.
    update(ui) {
      const known = ui.view.plant && ui.view.plant.picked;
      if (sending || !plant || typeof known !== 'number' || Math.min(total, known) === picked.size) return;
      if (known < picked.size) renew();
      catchUp(known);
      release(); // lets go of any finger, and redraws
      away();
      count();
    },
    forget() { plant = null; picked = new Set(); },
    closed() {
      clearTimeout(holding);
      clearTimeout(closing);
      clearTimeout(leaving);
      leaving = 0;
      drag = null;
      pinch = null;
      fingers(null);
      root.classList.remove('leaving');
    },
    // For the test: where each joint and pod is on the screen.
    get state() {
      const onScreen = (drawing, x, y) => { const m = drawing.getScreenCTM(); return { x: x * m.a + m.e, y: y * m.d + m.f }; };
      return {
        total, picked: picked.size, rot, leaving: Boolean(leaving),
        close: close && {
          at: plant.nodes.indexOf(close), parted: close.parted,
          pods: close.pods.map((i, slot) => ({ i, gone: picked.has(i), ...onScreen(lens, ...PODS[slot]) })),
        },
        nodes: plant.nodes.map((node) => {
          const s = spot(node);
          return { pods: node.pods.slice(), left: onJoint(node), parted: node.parted, z: s.z, ...onScreen(svg, s.x, s.y + 5) };
        }),
      };
    },
  };
}
