// The room at night. Get into the closet and feel the pot's weight without
// letting light reach a flowering plant: switch off first, then work by feel.
//
// 'feel': your thumb is your hand. Brushing a thing draws its outline and
//         names it. Slide onto the handle or the pot and you have hold of it.
// 'eyes': wait in the dark and shapes slowly come up. A lit room spoils it.
//
// The page plays the hands. It sends `light on|off` and `closet open|shut`.
// Whether the night broke is the core's call, read back as ui.view.plant.broken.
// Any look into a lit room breaks it, however quick, so `closet open` goes out
// as soon as the door shows a gap, and the door never rests part way. The
// phone's screen doesn't count and there's no torch.

export const VARIANTS = [
  { id: 'feel', label: 'Feel your way', pick: true },
  { id: 'eyes', label: 'Let eyes adjust' },
];

const WIDE = 340;        // the drawing
const TALL = 312;
const CLOSET_LEFT = 170; // where the sliding door stands when it's shut
const CLOSET_WIDTH = 160;
const SLIDE = 120;       // how far its edge, and your thumb, travel from shut to open
const COMMIT = 0.25;     // pulled this far the door goes the rest of the way; less, and it goes back
const LIFT_MOST = 64;    // how high the pot comes off the floor
const LIFT_JUDGE = 30;   // hold it above this to feel what it weighs
const JUDGE_MS = 600;
const ADAPT_MS = 5000;   // 'eyes': this long in the dark and the shapes are up
// Thumb movements, in screen px so they're the same on every phone.
const TAP = 10;          // less than this was a tap
const WOBBLE = 8;        // a held thing doesn't budge until you've pulled this far
const FLICK = 18;        // the shortest flick of the switch
// A thumb that strays from the switch is feeling around, not flicking: sideways
// (in the drawing), further up or down than any flick goes, or back the way it came.
const REACH_X = 50;
const REACH_Y = 150;
const BACK = 14;

// Where things are, in the drawing: x, y, width, height. Earlier ones are on top.
// `grip`: your thumb can hold it from where it lands. `slide`: or catch it on the way past.
const THINGS = [
  { id: 'switch', short: 'Switch', name: 'Light switch', box: [28, 100, 68, 86], sound: 'Tap' },
  { id: 'handle', short: 'Handle', name: 'Closet handle', box: [146, 120, 72, 74], sound: 'ChainTick', grip: true, slide: true },
  { id: 'door', short: 'Door', name: 'Closet door', box: [170, 8, 160, 292], sound: 'PutDown', grip: true, label: 200 },
  { id: 'pot', short: 'Pot', name: 'The pot', box: [204, 222, 92, 76], sound: 'Soil', grip: true, slide: true, inside: true },
  { id: 'leaves', short: 'Leaves', name: 'Leaves', box: [204, 30, 90, 192], sound: 'Paper', inside: true, label: 46 },
  { id: 'can', short: 'Can', name: 'Watering can', box: [92, 204, 70, 62], sound: 'PickUp' },
  { id: 'mattress', short: 'Mattress', name: 'Mattress', box: [4, 268, 150, 44], sound: 'Pat' },
];

const AROUND_POT = ['handle', 'door', 'pot', 'leaves'];
const CLOSET = `
  <rect x="${CLOSET_LEFT}" y="8" width="${CLOSET_WIDTH}" height="292" fill="#23262c" stroke="#8b929e" stroke-width="5"/>`;
const PLANT = `<g transform="translate(250 292) scale(0.85) translate(-270 -346)">
  <path d="M270 276V100" stroke="#5f7a45" stroke-width="8" stroke-linecap="round"/>
  <g fill="#6c9150" stroke="#46613a" stroke-width="2">
    <path d="M270 110q-22-34 0-62q22 28 0 62z"/><path d="M270 160q-60 4-64-44q46-4 64 44z"/><path d="M270 160q60 4 64-44q-46-4-64 44z"/>
    <path d="M270 222q-62 8-68-38q48-8 68 38z"/><path d="M270 222q62 8 68-38q-48-8-68 38z"/>
  </g>
  <path d="M226 280h88l-12 66h-64z" fill="#9a6a4c"/>
  <ellipse cx="270" cy="280" rx="44" ry="9" fill="#46352a"/></g>`;
const ROOM = `
  <rect x="0" y="0" width="${WIDE}" height="${TALL}" fill="#565d68"/>
  <rect x="0" y="286" width="${WIDE}" height="${TALL - 286}" fill="#3f444d"/>
  <rect x="6" y="272" width="144" height="36" rx="13" fill="#8d8577"/>
  <rect x="13" y="277" width="40" height="22" rx="9" fill="#cfc8b8"/>
  <path d="M100 224h40v40h-40z M140 232l18-12 M106 224q14-22 28 0" fill="#7d93a8" stroke="#c4d2df" stroke-width="4"/>
  <rect x="40" y="112" width="44" height="62" rx="6" fill="#d9d4c7"/>
  <rect x="54" y="126" width="16" height="34" rx="4" fill="#8e897d"/>`;

// The window is the one thing you can always make out.
const windowArt = (day) => `<rect x="18" y="14" width="96" height="66" rx="4" fill="${day ? '#bfe0f5' : '#141d33'}" stroke="${day ? '#e8eef3' : '#2c3854'}" stroke-width="5"/>
  ${day ? '' : '<circle cx="90" cy="34" r="9" fill="#c9d3ee" opacity="0.8"/>'}<path d="M66 14v66" stroke="${day ? '#e8eef3' : '#2c3854'}" stroke-width="4"/>`;

let rooms = 0; // each screen needs its own name for the closet's clip

const clock = (hour) => `${((Math.floor(hour) + 11) % 12) + 1} ${Math.floor(hour) % 24 < 12 ? 'a.m.' : 'p.m.'}`;

export function createDarkRoom(game, { variant } = {}) {
  const eyes = variant === 'eyes';
  const things = THINGS.map((t) => ({ ...t })); // the handle and the door move
  const thing = (id) => things.find((t) => t.id === id);
  rooms += 1;
  const inCloset = `dark-closet-${rooms}`;
  const root = document.createElement('div');
  root.className = `screen hand darkroom ${eyes ? 'eyes' : 'feel'}`;
  root.innerHTML = `
    <div class="hand-head">
      <div class="dark-top"><h2>Dark room</h2><span class="dark-when"><span data-at="when"></span><span class="dark-night"> · the plant's night</span></span><button type="button" class="btn quiet hand-done" data-act="done">Done</button></div>
      <div class="dark-slot">
        <p data-at="help" aria-live="polite"></p>
        <div class="dark-leak" data-at="leak" role="alert"><b>Light got in. This night is broken.</b><span data-at="more"></span></div>
      </div>
    </div>
    <div class="dark-stage">
      <svg viewBox="0 0 ${WIDE} ${TALL}" preserveAspectRatio="xMidYMid meet" aria-label="The room in the dark">
        <rect x="0" y="0" width="${WIDE}" height="${TALL}" fill="#05070a"/>
        <clipPath id="${inCloset}"><rect x="${CLOSET_LEFT}" y="8" width="${CLOSET_WIDTH}" height="292"/></clipPath>
        <g data-at="lit">${ROOM}${CLOSET}<g clip-path="url(#${inCloset})"><g data-at="potart">${PLANT}</g></g><g data-at="doorart"></g></g>
        <g data-at="window"></g>
        <g data-at="ghosts"></g>
        <g data-at="held"></g>
        <circle data-at="hand" class="dark-hand" r="24" cx="-200" cy="-200"/>
        ${[...things].reverse().map((t) => `<rect class="dark-hit" data-thing="${t.id}" x="${t.box[0]}" y="${t.box[1]}" width="${t.box[2]}" height="${t.box[3]}"/>`).join('')}
      </svg>
      <p class="dark-name"><span data-at="name"></span></p>
    </div>`;
  const at = (name) => root.querySelector(`[data-at="${name}"]`);
  const svg = root.querySelector('svg');
  const hit = (id) => root.querySelector(`[data-thing="${id}"]`);

  let view = null;
  let tuning = null;
  let door = 0;          // 0 shut, 1 wide open
  let openSent = false;
  let broken = false;
  let weighed = false;
  let done = false;
  let leaving = 0;     // done: the screen is about to go
  let drag = null;       // your thumb, while it's down
  let over = '';         // the thing under it
  let named = '';        // the thing whose name is showing
  let words = '';        // or what's showing instead
  let lift = 0;          // the pot, off the floor
  let want = 0;          // where your thumb has it
  let heldSince = 0;     // when the pot got high enough to judge
  let adapted = 0;       // 'eyes': 0 black, 1 all the shapes you'll get
  let frame = 0;
  let last = 0;
  const known = new Set();

  const dayOutside = () => view.clock.hour >= tuning.WindowLightFrom && view.clock.hour < tuning.WindowLightTo;
  const lit = () => view.room.light || dayOutside();
  const wet = () => view.pot.soilWater >= 0.5;
  // What's behind the door is only in reach when it's open.
  const reachable = (t) => (t.inside ? door > 0.5 : true);
  const perPx = () => 1 / svg.getScreenCTM().a; // drawing units in one screen px

  function nameOf(id) {
    if (id === 'leaves' && !lit()) return 'Leaves: too dark to read';
    if (id === 'handle' && door > 0.5) return 'Door edge: drag left to shut';
    return thing(id).name;
  }

  function help() {
    let text;
    if (view.room.light) text = 'Lights out first: tap the switch.';
    else if (dayOutside()) text = 'The window is still light. That gets in too.';
    else if (done && door === 0) text = 'Done. The plant never saw a thing.';
    else if (weighed && door > 0) text = 'Felt it. Now drag the door shut.';
    else if (door > 0.5) text = 'Drag the pot up and hold it to feel its weight.';
    else if (eyes) text = adapted < 1 ? 'Wait for your eyes, or feel for the handle.' : 'Pull the closet handle to the right.';
    else text = 'Slide your thumb to find the closet handle, then pull right.';
    const more = door > 0 ? 'Shut the closet.' : 'Broken nights can bring male flowers.';
    for (const [name, value] of [['help', text], ['more', more], ['when', clock(view.clock.hour)], ['name', words || (named ? nameOf(named) : '')]]) {
      if (at(name).textContent !== value) at(name).textContent = value;
    }
  }

  function ghost(t) {
    const [x, y, w, h] = t.box;
    return `<rect x="${x + 3}" y="${y + 3}" width="${w - 6}" height="${h - 6}" rx="12" class="${t.id === over ? 'on' : ''}"/>
      <text x="${x + w / 2}" y="${y + (t.label || h / 2)}" text-anchor="middle" dominant-baseline="central">${t.short}</text>`;
  }

  // Big text makes wide labels: keep them on the drawing.
  function fitLabels() {
    for (const label of at('ghosts').querySelectorAll('text')) {
      const { x, width } = label.getBBox();
      const push = x < 3 ? 3 - x : Math.min(0, WIDE - 3 - x - width);
      if (push) label.setAttribute('x', Number(label.getAttribute('x')) + push);
    }
  }

  // The pot in your hand: its shape, the floor it left, and how high it is.
  // The height shows beside your thumb, where the thumb doesn't cover it.
  function heldArt() {
    const top = 236 - lift;
    const hold = heldSince && !weighed ? Math.min(1, (performance.now() - heldSince) / JUDGE_MS) : 0;
    return `<path class="dark-gauge" d="M188 292V${292 - LIFT_MOST}M179 ${292 - LIFT_JUDGE}h18"/>
      <path class="dark-gauge-at" d="M188 292V${(292 - lift).toFixed(1)}"/>
      <path class="dark-floor" d="M206 295h88"/>
      <path class="dark-pot" d="M212.6 ${top.toFixed(1)}h74.8l-10.2 56h-54.4z"/>
      ${hold ? `<path class="dark-hold" d="M214 ${(top - 14).toFixed(1)}h${(1 + 71 * hold).toFixed(1)}"/>` : ''}`;
  }

  // The door, and the touch areas that move with it.
  function place() {
    const edge = CLOSET_LEFT + SLIDE * door;
    const width = CLOSET_LEFT + CLOSET_WIDTH - edge;
    at('doorart').innerHTML = `<rect x="${edge}" y="8" width="${width}" height="292" fill="#77674f" stroke="#a9987b" stroke-width="3"/>
      <rect x="${edge + 7}" y="134" width="10" height="46" rx="5" fill="#e3c77a"/>`;
    thing('handle').box = [Math.min(edge - 24, WIDE - 72), 120, 72, 74];
    thing('door').box = [Math.min(edge, CLOSET_LEFT + CLOSET_WIDTH - 48), 8, Math.max(48, width), 292];
    for (const id of ['handle', 'door']) {
      hit(id).setAttribute('x', thing(id).box[0]);
      hit(id).setAttribute('width', thing(id).box[2]);
    }
    for (const t of things) if (t.inside) hit(t.id).style.display = reachable(t) ? '' : 'none';
  }

  function draw() {
    const seeing = lit();
    const room = at('lit');
    const shapes = !seeing && eyes ? adapted : 0;
    const holding = !seeing && (lift > 0 || (drag && drag.grip && drag.grip.id === 'pot'));
    room.style.display = seeing || shapes > 0 ? '' : 'none';
    room.style.filter = seeing ? '' : 'grayscale(1) brightness(0.42)';
    room.style.opacity = seeing ? '' : String(shapes);
    at('potart').setAttribute('transform', `translate(0 ${(-lift).toFixed(1)})`);
    at('window').innerHTML = windowArt(dayOutside());
    // With the pot in your hand, the closet's outlines step out of its way.
    at('ghosts').innerHTML = seeing ? '' : things.filter((t) => known.has(t.id) && reachable(t) && !(holding && AROUND_POT.includes(t.id))).map(ghost).join('');
    fitLabels();
    at('held').innerHTML = holding ? heldArt() : '';
    at('hand').style.display = seeing ? 'none' : '';
    at('leak').dataset.state = broken ? 'broken' : '';
    at('help').style.visibility = broken ? 'hidden' : '';
    help();
  }

  function setDoor(value) {
    let next = Math.max(0, Math.min(1, value));
    if (next < 0.01) next = 0; // a gap too thin to see
    if (next === door) return;
    door = next;
    if (!openSent && door > 0) {
      openSent = true;
      game.sound('Creak');
      const reply = game.send('closet open');
      if (!reply.ok) game.refuse(reply.why);
    } else if (openSent && door === 0) {
      openSent = false;
      game.sound('DoorClose');
      game.buzz();
      if (weighed && !broken && !done) { done = true; game.sound('StepDone'); leaving = setTimeout(() => { leaving = 0; game.close(); }, 1600); }
      game.send('closet shut');
    }
    place();
    draw();
  }

  function flick(on) {
    if (on === view.room.light) return;
    game.sound('PutDown');
    game.sound('Tap');
    game.buzz();
    if (on) adapted = 0;
    const reply = game.send(`light ${on ? 'on' : 'off'}`);
    if (!reply.ok) game.refuse(reply.why);
  }

  function point(event) {
    const p = new DOMPoint(event.clientX, event.clientY).matrixTransform(svg.getScreenCTM().inverse());
    return [p.x, p.y];
  }
  const thingAt = ([x, y]) => things.find((t) => reachable(t)
    && x >= t.box[0] && x <= t.box[0] + t.box[2] && y >= t.box[1] && y <= t.box[1] + t.box[3]);

  function moveHand([x, y]) {
    at('hand').setAttribute('cx', x);
    at('hand').setAttribute('cy', y);
  }

  // Your thumb passes over something: outline it and name it.
  function brush(t) {
    const id = t ? t.id : '';
    if (id === over) return;
    over = id;
    named = id;
    words = '';
    if (!t) return;
    known.add(id);
    game.sound(t.sound);
    game.buzz();
  }

  const take = (t, event, slid) => ({ id: t.id, x: event.clientX, y: event.clientY, from: door, slid, moved: false });

  // Move what your thumb holds. Until it first budges, the pull is measured from
  // wherever the thumb last turned the right way, so arriving from any side works.
  function pull(event) {
    const grip = drag.grip;
    let dx = event.clientX - grip.x;
    let dy = event.clientY - grip.y;
    const way = grip.from < 0.5 ? 1 : -1; // a shut door pulls right, an open one left
    const along = grip.id === 'pot' ? -dy : way * dx;
    const across = Math.abs(grip.id === 'pot' ? dx : dy);
    if (!grip.moved) {
      if (along < 0 || across > Math.max(WOBBLE, along)) {
        grip.x = event.clientX;
        grip.y = event.clientY;
        dx = 0;
        dy = 0;
      } else if (along >= WOBBLE) grip.moved = true;
    }
    if (!grip.moved) return;
    if (grip.id === 'pot') want = Math.max(0, Math.min(LIFT_MOST, -dy * perPx()));
    else setDoor(grip.from + (dx * perPx()) / SLIDE);
  }

  function down(event) {
    if (drag) return;
    event.preventDefault();
    const p = point(event);
    const t = thingAt(p);
    drag = {
      pointer: event.pointerId, x: event.clientX, y: event.clientY, far: 0, up: 0, down: 0,
      flick: Boolean(t) && t.id === 'switch', grip: null,
    };
    svg.setPointerCapture(event.pointerId);
    if (!lit()) moveHand(p);
    over = null; // whatever it lands on is new, even nothing
    brush(t);
    if (t && t.grip) drag.grip = take(t, event, false);
    draw();
  }

  // How far the thumb has been from where it landed, and whether it left the switch.
  function track(event, p) {
    const dy = event.clientY - drag.y;
    drag.far = Math.max(drag.far, Math.hypot(event.clientX - drag.x, dy));
    drag.up = Math.max(drag.up, -dy);
    drag.down = Math.max(drag.down, dy);
    const [x, , w] = thing('switch').box;
    if (Math.abs(p[0] - (x + w / 2)) > REACH_X || Math.abs(dy) > REACH_Y) drag.flick = false;
  }

  function move(event) {
    if (!drag || event.pointerId !== drag.pointer) return;
    const p = point(event);
    track(event, p);
    if (!lit()) moveHand(p);
    if (drag.grip) {
      pull(event);
      // Caught on the way past and not pulled: wander off and you've let go.
      const t = thingAt(p);
      if (drag.grip.slid && !drag.grip.moved && (!t || t.id !== drag.grip.id)) drag.grip = null;
    }
    if (!drag.grip) {
      const t = thingAt(p);
      const arrived = (t ? t.id : '') !== over;
      brush(t);
      if (arrived && t && t.slide) drag.grip = take(t, event, true);
    }
    draw();
  }

  function up(event) {
    if (!drag || event.pointerId !== drag.pointer) return;
    const lifted = event.type === 'pointerup';
    if (lifted) track(event, point(event));
    const { grip } = drag;
    const tapped = drag.far < TAP;
    if (grip && grip.id !== 'pot') {
      if (lifted && tapped) words = door > 0.5 ? 'Drag it left to shut' : 'Pull it to the right';
      // The door never rests part way, however the touch ended.
      if (door > 0 && door < 1) setDoor(Math.abs(door - grip.from) >= COMMIT ? Math.round(1 - grip.from) : Math.round(grip.from));
    }
    // In the light a tap flips the switch. In the dark it takes a flick, so feeling for it is safe.
    if (drag.flick && lifted) {
      const dx = event.clientX - drag.x;
      const dy = event.clientY - drag.y;
      const [went, back] = dy < 0 ? [drag.up, drag.down] : [drag.down, drag.up];
      const flicked = Math.abs(dy) >= FLICK && Math.abs(dy) > Math.abs(dx) && back <= BACK && Math.abs(dy) > went / 2;
      if (view.room.light && tapped) flick(false);
      else if (flicked) flick(dy < 0);
      else if (!view.room.light) words = 'Flick up to turn it on';
    }
    drag = null;
    want = 0;
    over = '';
    moveHand([-200, -200]);
    draw();
  }

  function step(now) {
    const dt = Math.min(0.1, Math.max(0, (now - last) / 1000));
    last = now;
    let changed = false;
    if (lift !== want) {
      // A wet pot is slow to come up after your thumb, a dry one hops.
      const before = lift;
      lift += (want - lift) * Math.min(1, dt * (wet() ? 6 : 18));
      if (Math.abs(want - lift) < 0.5) lift = want;
      if (before > 3 && lift <= 3 && want === 0) { game.sound(wet() ? 'PutDown' : 'Tap'); game.buzz(); }
      changed = true;
    }
    if (lift >= LIFT_JUDGE && want >= LIFT_JUDGE && !weighed) {
      heldSince = heldSince || now;
      if (now - heldSince >= JUDGE_MS) {
        weighed = true;
        game.sound('Soil');
        game.buzz();
        words = wet() ? 'Heavy. Still wet.' : 'Not heavy. It needs water.';
      }
      changed = true;
    } else heldSince = 0;
    if (eyes && !lit() && adapted < 1) {
      adapted = Math.min(1, adapted + (dt * 1000) / ADAPT_MS);
      changed = true;
    }
    if (changed) draw();
    frame = requestAnimationFrame(step);
  }

  svg.addEventListener('pointerdown', down);
  svg.addEventListener('pointermove', move);
  svg.addEventListener('pointerup', up);
  svg.addEventListener('pointercancel', up);
  // Only the drawing's own capture: a rect under the thumb gives its capture up to us.
  svg.addEventListener('lostpointercapture', (event) => { if (event.target === svg) up(event); });

  // Labels are drawn in drawing units but read in screen px, so they need the scale.
  function measure() {
    const scale = svg.getScreenCTM();
    if (scale && scale.a) svg.style.setProperty('--u', String(1 / scale.a));
  }
  new ResizeObserver(() => { if (view && frame) { measure(); draw(); } }).observe(root.querySelector('.dark-stage'));

  function read(ui) {
    view = ui.view;
    if (view.plant.broken && !broken) {
      done = false;
      game.sound('Nick');
      game.buzz();
    }
    broken = view.plant.broken;
  }

  root.querySelector('[data-act="done"]').addEventListener('click', () => game.close());

  return {
    el: root,
    region: 'full',
    opened(ui) {
      tuning = ui.rules.tuning;
      view = ui.view;
      broken = view.plant.broken;
      openSent = view.closet.open;
      door = openSent ? 1 : 0;
      // Nothing carries over from the last visit.
      weighed = false;
      done = false;
      drag = null;
      over = '';
      named = '';
      words = '';
      lift = 0;
      want = 0;
      heldSince = 0;
      adapted = 0;
      known.clear();
      moveHand([-200, -200]);
      place();
      measure();
      draw();
      last = performance.now();
      cancelAnimationFrame(frame);
      frame = requestAnimationFrame(step);
    },
    update(ui) { read(ui); draw(); },
    closed() {
      clearTimeout(leaving);
      leaving = 0;
      cancelAnimationFrame(frame);
      frame = 0;
      drag = null;
      want = 0;
      // You shut the closet behind you, so no light is left on the plant unwatched.
      if (view && openSent) { openSent = false; game.send('closet shut'); }
    },
    get state() { return { door, broken, weighed, done, lift, adapted, roomLight: view.room.light }; },
  };
}
