// The room: four places to stand (door, table, closet, bed), the things you
// can touch in each, and how touching works.
//
// The design's first rule is that the room is the interface. On a keyboard the
// game shows one prompt for the thing you look at ("E  Pick up phone"). A phone
// has no "look at", so here every thing you can use right now carries its verb
// as a small chip, and a thing you can't use yet says why when you touch it.
// A chip looks like a button, so it is one: pressing the words is pressing the thing.
//
// Three kinds of touch, the same three the design has:
//   tap   pick up, open, put down, use what you hold
//   hold  the safety holds (sleep, count the jar) and the long ones (pouring)
//   drag  the lamp on its chain
//
// A scene (closet.js, table.js, door.js, bed.js) draws its place and lists its
// things. This file owns the gestures, the chips and the row of places.

import { placeChip } from './chips.js';

const SVG_NS = 'http://www.w3.org/2000/svg';
export const SCENE_W = 360;
export const SCENE_H = 580;

const CHIP_PX = 13.5;         // the size of the words on a chip, in screen pixels
const HAND_PX = 58;           // the height of the bar that shows what you hold, at the normal text size
const HAND_GAP_PX = 14;       // the room it keeps above and below itself
const STRIP_PX = 70;          // and what the goal strip may take at the top, at the normal text size
const TAP_SLOP = 12;          // px a finger may wander and still count as a tap
const HOLD_SLOP = 60;         // px a finger may slide while holding before it lets go
const REASON_MS = 2600;       // how long a "can't yet" reason stays up
const ARMED_MS = 3000;        // press on and off: how long the second press may take
const POUR_EVERY_MS = 100;    // how often a long hold reports in
const WORD_PAD_PX = 9;        // how far around a chip a finger still means the chip

function set(node, attrs) {
  for (const [k, v] of Object.entries(attrs)) node.setAttribute(k, v);
}

function el(name, attrs = {}, parent = null) {
  const node = document.createElementNS(SVG_NS, name);
  set(node, attrs);
  if (parent) parent.appendChild(node);
  return node;
}

export function createRoom({ host, strip, scenes, settings, onSpot, onUse }) {
  const state = {
    spot: null,
    ui: null,
    signatures: new Map(),
    reasons: new Map(),   // thing id -> time its reason chip goes away
    armed: null,          // press on and off: { id, until }
    dragging: null,       // the id of the thing being dragged
    running: null,        // a long hold in progress: { thing, stop }
    textScale: 1,
    scale: 1,             // screen pixels to one scene unit
  };
  const parts = new Map(); // scene id -> { scene, section, svg, art, hots, words, chips, glow, above, shifts }

  host.innerHTML = '';
  strip.innerHTML = '';
  for (const scene of scenes) {
    const section = document.createElement('section');
    section.className = 'spot';
    section.dataset.spot = scene.id;
    section.setAttribute('aria-label', scene.name);
    // A scene made of rendered pictures keeps them on a stage under its drawing (stage.js).
    if (scene.stage) section.appendChild(scene.stage);
    const svg = el('svg', { viewBox: `0 0 ${SCENE_W} ${SCENE_H}`, preserveAspectRatio: 'xMidYMax meet', role: 'group' }, section);
    const art = el('g', { class: 'art' }, svg);
    art.innerHTML = scene.build();
    // The words of a thing with `chipUnder`, the pot, go under every thing's touch area instead: a tap
    // on the watering can must never start cutting the plant, wherever the words have ended up.
    const under = el('g', { class: 'words', 'aria-hidden': 'true' }, svg);
    const hots = el('g', { class: 'hots' }, svg);
    // The touch areas of the chips, over those of the things: whoever presses words means the words.
    const words = el('g', { class: 'words', 'aria-hidden': 'true' }, svg);
    const chips = el('g', { class: 'chips', 'pointer-events': 'none' }, svg);
    // The ring around what the goal strip points at, on a layer of its own (style.css says why).
    const glow = el('svg', { viewBox: `0 0 ${SCENE_W} ${SCENE_H}`, preserveAspectRatio: 'xMidYMax meet', class: 'glow', 'aria-hidden': 'true', 'pointer-events': 'none' }, section);
    // Chips drawn after the ringed one go over its ring, as they would in one picture.
    const above = el('svg', { viewBox: `0 0 ${SCENE_W} ${SCENE_H}`, preserveAspectRatio: 'xMidYMax meet', class: 'chips above', 'aria-hidden': 'true', 'pointer-events': 'none' }, section);
    host.appendChild(section);
    parts.set(scene.id, { scene, section, svg, art, under, hots, words, chips, glow, above, shifts: new Map() });

    const tab = document.createElement('button');
    tab.type = 'button';
    tab.dataset.spot = scene.id;
    tab.innerHTML = `<svg viewBox="0 0 30 26" aria-hidden="true">${scene.icon}</svg><span>${scene.name}</span>`;
    tab.addEventListener('click', () => {
      // Tapping the place you are in puts down the phone, or steps away from the scale.
      if (scene.id === state.spot && onSpot) onSpot(scene.id);
      goTo(scene.id);
    });
    strip.appendChild(tab);
  }

  // ---- Which place you face ----

  function goTo(id, instant = false) {
    const part = parts.get(id);
    if (!part) return;
    const calm = document.documentElement.classList.contains('calm');
    // The wait that follows the last movement (below) may still be running. This press is newer.
    clearTimeout(scrollTimer);
    host.scrollTo({ left: part.section.offsetLeft, behavior: instant || calm ? 'auto' : 'smooth' });
    setSpot(id);
  }

  function setSpot(id) {
    if (state.spot === id) return;
    stopRunning();
    state.spot = id;
    for (const tab of strip.children) {
      if (tab.dataset.spot === id) tab.setAttribute('aria-current', 'true');
      else tab.removeAttribute('aria-current');
    }
    if (onSpot) onSpot(id);
  }

  let scrollTimer = 0;
  host.addEventListener('scroll', () => {
    clearTimeout(scrollTimer);
    scrollTimer = setTimeout(() => {
      const index = Math.round(host.scrollLeft / Math.max(1, host.clientWidth));
      const scene = scenes[Math.max(0, Math.min(scenes.length - 1, index))];
      if (scene) setSpot(scene.id);
    }, 90);
  }, { passive: true });

  // Keep facing the same place when the screen turns or the window changes size,
  // and keep the words on the chips the same size on every screen.
  // The height also changes when the hand bar comes and goes, and that mustn't cut a turn short.
  let width = 0;
  const fit = () => {
    const scale = Math.min(host.clientWidth / SCENE_W, host.clientHeight / SCENE_H);
    state.scale = scale > 0 ? scale : 1;
    // The stages are stretched the same way as the drawings: to the bottom, in the middle (stage.css).
    host.style.setProperty('--u', state.scale.toFixed(5));
    host.style.setProperty('--sx', `${((host.clientWidth - SCENE_W * state.scale) / 2).toFixed(2)}px`);
    host.style.setProperty('--sy', `${(host.clientHeight - SCENE_H * state.scale).toFixed(2)}px`);
    const part = parts.get(state.spot);
    if (part && host.clientWidth !== width) host.scrollTo({ left: part.section.offsetLeft, behavior: 'auto' });
    width = host.clientWidth;
    refresh();
  };
  if (window.ResizeObserver) new ResizeObserver(fit).observe(host);
  else window.addEventListener('resize', fit);

  // Where the screen is taller than the drawing and the goal strip need, the spare room goes under
  // the drawing for good, as the hand bar's own place (style.css, "roomy"). Picking something up
  // then moves the room little or not at all. The frame's own height never depends on the bar.
  const frame = host.parentElement;
  const keep = () => {
    const text = parseFloat(getComputedStyle(document.documentElement).getPropertyValue('--ts')) || 1;
    const spare = frame.clientHeight - host.clientWidth * (SCENE_H / SCENE_W) - HAND_GAP_PX - STRIP_PX * text;
    const kept = Math.floor(Math.min(spare, HAND_PX * text));
    frame.classList.toggle('roomy', kept >= 12);
    frame.style.setProperty('--hand-keep', `${Math.max(0, kept)}px`);
  };
  if (window.ResizeObserver) new ResizeObserver(keep).observe(frame);
  else { window.addEventListener('resize', keep); keep(); }

  // Hints keep off the goal strip and the bar, so they are placed again when either changes size.
  if (window.ResizeObserver) {
    const again = new ResizeObserver(() => { state.signatures.clear(); if (state.ui) update(state.ui); });
    for (const id of ['goalstrip', 'handbar']) { const over = document.getElementById?.(id); if (over) again.observe(over); }
  }

  // ---- Drawing ----

  function update(ui) {
    state.ui = ui;
    state.textScale = settings.textScale();
    const now = performance.now();
    for (const part of parts.values()) {
      part.scene.update(part.art, ui);
      const things = part.scene.things(ui) || [];
      part.things = things;
      const shown = things.map((t) => chipFor(t, now));
      const signature = JSON.stringify([state.textScale, state.scale, Boolean(ui.page.held), ui.page.wanted, things.map((t, i) => [t.id, t.box, t.mode, shown[i]])]);
      if (state.signatures.get(part.scene.id) !== signature) {
        state.signatures.set(part.scene.id, signature);
        drawThings(part, things, shown);
      }
    }
  }

  // What a thing's chip says right now, or null for no chip.
  function chipFor(thing, now) {
    if (thing.shared) return null; // one chip speaks for a whole row
    if (state.running && state.running.thing.id === thing.id && thing.stopVerb) {
      return { text: thing.stopVerb, kind: 'go' };
    }
    if (state.armed && state.armed.id === thing.id && state.armed.until > now) {
      return { text: thing.againVerb || thing.verb, kind: 'go' };
    }
    const reasonUntil = state.reasons.get(thing.id) || 0;
    if (thing.reason && (thing.showReason || reasonUntil > now)) {
      return { text: thing.reason, kind: 'blocked' };
    }
    // The thing the goal strip points at keeps its word, whatever the hints setting says.
    if (thing.verb && !thing.reason && (settings.showsHint(thing.hintKey || thing.id) || (thing.alias || thing.id) === state.ui.page.wanted)) {
      return { text: thing.verb, kind: 'go', hint: thing.warning || null };
    }
    // Hints may be off, but a warning about what you would miss always shows.
    if (thing.warning) return { text: thing.warning, kind: 'go' };
    return null;
  }

  // A thing keeps its hit area for as long as it is there. A browser forgets a finger, and a
  // keyboard its place, when the part it is on goes away, even if one just like it takes over.
  function drawThings(part, things, shown) {
    for (const group of [...part.hots.children]) {
      if (!things.some((thing) => thing.id === group.dataset.thing)) group.remove();
    }
    const boxes = new Map(); // thing id -> where its chip is
    part.chips.innerHTML = '';
    part.glow.innerHTML = '';
    part.above.innerHTML = '';
    let layer = part.chips;
    const size = (CHIP_PX * state.textScale) / state.scale;
    // A hit area at least a fingertip wide, unless its neighbours stand right beside it:
    // then a wider one would take the taps meant for them.
    const hits = things.map(({ box: [x, y, w, h], packed }) => {
      const least = 44 / state.scale;
      const padX = packed ? 0 : Math.max(0, (least - w) / 2);
      const padY = Math.max(0, (least - h) / 2);
      return [x - padX, y - padY, w + padX * 2, h + padY * 2];
    });
    const edges = room(part);
    things.forEach((thing, index) => {
      const [x, y, w] = thing.box;
      const usable = Boolean(thing.verb) && !thing.reason;
      let group = part.hots.querySelector(`[data-thing="${CSS.escape(thing.id)}"]`);
      if (!group) {
        group = el('g', { class: 'hot', tabindex: '0', role: 'button', 'data-thing': thing.id });
        el('rect', { class: 'hit', rx: 6 }, group);
      }
      const here = part.hots.children[index] || null;
      if (group !== here) part.hots.insertBefore(group, here);
      set(group, {
        'aria-label': thing.reason ? `${thing.name}. ${thing.reason}` : `${thing.verb || ''} ${thing.name}`.trim(),
        'aria-disabled': Boolean(thing.reason),
      });
      const [hitX, hitY, hitW, hitH] = hits[index];
      set(group.firstChild, { x: hitX, y: hitY, width: hitW, height: hitH });

      const chip = shown[index];
      const [cx, cy] = thing.chipAt || [x + w / 2, y - 8];
      if (!chip) {
        // No words, but a quiet dot says "this is a thing" while hints are on.
        const spoken = thing.shared && settings.showsHint(thing.hintKey);
        if (settings.hintMode() !== 'Off' && !spoken && (usable || thing.reason)) {
          const [dotX, dotY] = thing.dotAt || [cx, cy + 4];
          el('circle', { class: 'dot', cx: dotX, cy: dotY, r: usable ? 2.6 : 2, 'fill-opacity': usable ? 0.85 : 0.4 }, layer);
        }
        return;
      }
      const wanted = chip.kind !== 'blocked' && (thing.alias || thing.id) === state.ui.page.wanted;
      const g = el('g', { class: `chip ${chip.kind === 'blocked' ? 'blocked' : ''}${wanted ? ' wanted' : ''}` }, layer);
      const rect = el('rect', { rx: size * 0.75 }, g);
      const label = el('text', { 'font-size': size, 'dominant-baseline': 'central' }, g);
      label.textContent = chip.text;
      let width = measure(label, chip.text, size) + size * 1.3;
      let height = size * 1.75;
      let hint = null;
      if (chip.hint) {
        hint = el('text', { class: 'hint', 'font-size': size, 'dominant-baseline': 'central' }, g);
        hint.textContent = chip.hint;
        width = Math.max(width, measure(hint, chip.hint, size) + size * 1.3);
        height = size * 3.1;
      }
      const holds = thing.mode === 'hold' && chip.kind === 'go';
      if (holds) width += size * 1.5;
      const wantX = Math.max(4, Math.min(SCENE_W - width - 4, cx - width / 2));
      // A chip stands on its spot and grows upward, or hangs under `chipUnder` and grows downward.
      // The bar for what you hold has its own room below.
      const wantY = Math.max(4, thing.chipUnder ? Math.min(thing.chipUnder, SCENE_H - height) : Math.min(cy, SCENE_H) - height);
      // A hint under your finger, or waiting for the second press, keeps its place beside its
      // spot: looked for again, it could jump away from the finger or against the drag.
      const inHand = state.dragging === thing.id || state.running?.thing.id === thing.id || (state.armed?.id === thing.id && state.armed.until > performance.now());
      const shift = inHand && part.shifts.get(thing.id);
      // A moved hint doesn't go further under the goal strip or the bar than its own spot is.
      const [left, top] = shift ? [Math.max(4, Math.min(SCENE_W - width - 4, wantX + shift[0])), wantY + shift[1]]
        : placeChip([wantX, wantY, width, height], hits, [...boxes.values()], {
          left: 4, right: SCENE_W - 4, top: Math.min(wantY, edges.top), bottom: Math.max(wantY + height, edges.bottom),
        }, hits[index]);
      part.shifts.set(thing.id, [left - wantX, top - wantY]);
      rect.setAttribute('x', left);
      rect.setAttribute('y', top);
      rect.setAttribute('width', width);
      rect.setAttribute('height', height);
      boxes.set(thing.id, [left, top, width, height]);
      if (wanted) {
        const ring = rect.cloneNode();
        ring.setAttribute('fill', 'none');
        part.glow.appendChild(ring);
        layer = part.above; // the chips after this one
      }
      const textX = left + size * 0.65 + (holds ? size * 1.5 : 0);
      label.setAttribute('x', textX);
      label.setAttribute('y', top + size * 0.9);
      if (hint) {
        hint.setAttribute('x', left + size * 0.65);
        hint.setAttribute('y', top + size * 2.2);
      }
      if (holds) {
        // The ring that fills while you hold.
        const r = size * 0.5;
        const ringX = left + size * 1.05;
        const ringY = top + size * 0.9;
        el('circle', { class: 'ring-track', cx: ringX, cy: ringY, r }, g);
        const ring = el('circle', {
          class: 'ring', cx: ringX, cy: ringY, r,
          'stroke-dasharray': `0 ${(2 * Math.PI * r).toFixed(2)}`,
          transform: `rotate(-90 ${ringX} ${ringY})`,
          'data-ring': thing.id,
        }, g);
        ring.dataset.length = String(2 * Math.PI * r);
      }
    });
    drawWords(part, things, boxes);
  }

  // The part of the room that nothing lies over, from under the goal strip to the bar for what you hold.
  function room(part) {
    const edges = { top: 4, bottom: SCENE_H };
    const matrix = part.chips.getScreenCTM?.();
    if (!matrix?.d) return edges;
    const inScene = (y) => (y - matrix.f) / matrix.d;
    const strip = document.getElementById('goalstrip');
    const bar = document.getElementById('handbar');
    if (strip && !strip.hidden) edges.top = Math.max(edges.top, inScene(strip.getBoundingClientRect().bottom) + 2);
    if (bar && !bar.hidden) edges.bottom = Math.min(edges.bottom, inScene(bar.getBoundingClientRect().top) - 2);
    return edges;
  }

  // Each chip's touch area is a little wider than the chip, up to half way to the next one. Like a
  // thing's own, it stays the same part of the page for as long as the thing is there, so a finger
  // that is down on it isn't forgotten when the words change under it.
  function drawWords(part, things, boxes) {
    for (const area of [...part.under.children, ...part.words.children]) {
      if (!things.some((thing) => thing.id === area.dataset.thing)) area.remove();
    }
    const most = WORD_PAD_PX / state.scale;
    for (const thing of things) {
      const layer = thing.chipUnder ? part.under : part.words;
      let area = layer.querySelector(`[data-thing="${CSS.escape(thing.id)}"]`);
      const box = boxes.get(thing.id);
      if (!box) {
        if (area) area.classList.add('off');
        continue;
      }
      if (!area) area = el('rect', { class: 'word', 'data-thing': thing.id }, layer);
      area.classList.remove('off');
      const [x, y, w, h] = box;
      let padX = most;
      let padY = most;
      for (const [id, [ox, oy, ow, oh]] of boxes) {
        if (id === thing.id) continue;
        const gapX = Math.max(ox - (x + w), x - (ox + ow));
        const gapY = Math.max(oy - (y + h), y - (oy + oh));
        // Beside each other they share the gap between them, and over each other the one above.
        if (gapX >= gapY) padX = Math.min(padX, Math.max(0, gapX / 2));
        else padY = Math.min(padY, Math.max(0, gapY / 2));
      }
      set(area, { x: x - padX, y: y - padY, width: w + padX * 2, height: h + padY * 2 });
    }
  }

  function measure(node, text, size) {
    try {
      const length = node.getComputedTextLength();
      if (length > 0) return length;
    } catch (error) {
      // Not laid out yet: fall through to a guess.
    }
    return text.length * size * 0.56;
  }

  function setRing(id, share) {
    const ring = host.querySelector(`[data-ring="${CSS.escape(id)}"]`);
    if (!ring) return;
    const length = Number(ring.dataset.length);
    ring.setAttribute('stroke-dasharray', `${(length * Math.max(0, Math.min(1, share))).toFixed(2)} ${length.toFixed(2)}`);
  }

  // ---- Touching ----

  // Follows one finger until it lifts. It listens on the window, because the
  // finger may slide off the thing it landed on.
  // The room acts when a finger lifts, and the browser sends that same tap's
  // click a moment later, to whatever is under the finger by then. If the tap
  // opened the phone, that could be its Accept button, so the click stops here.
  function swallowClick() {
    const stop = (e) => {
      if (e.detail === 0) return; // from a keyboard or a screen reader, not this tap
      e.stopPropagation();
      e.preventDefault();
      done();
    };
    const done = () => {
      clearTimeout(timer);
      window.removeEventListener('click', stop, true);
      window.removeEventListener('pointerdown', done, true);
    };
    const timer = setTimeout(done, 700);
    window.addEventListener('click', stop, true);
    window.addEventListener('pointerdown', done, true);
  }

  function follow(event, { move, end }) {
    const id = event.pointerId;
    const start = { x: event.clientX, y: event.clientY };
    const onMove = (e) => {
      if (e.pointerId === id && move) move(e, Math.hypot(e.clientX - start.x, e.clientY - start.y));
    };
    const stop = () => {
      window.removeEventListener('pointermove', onMove, true);
      window.removeEventListener('pointerup', onEnd, true);
      window.removeEventListener('pointercancel', onEnd, true);
    };
    const onEnd = (e) => {
      if (e.pointerId !== id) return;
      stop();
      swallowClick();
      if (end) end(e, Math.hypot(e.clientX - start.x, e.clientY - start.y), e.type === 'pointercancel');
    };
    window.addEventListener('pointermove', onMove, true);
    window.addEventListener('pointerup', onEnd, true);
    window.addEventListener('pointercancel', onEnd, true);
    return stop;
  }

  function findThing(target) {
    const node = target.closest ? target.closest('[data-thing]') : null;
    if (!node) return null;
    const section = node.closest('.spot');
    const part = section && parts.get(section.dataset.spot);
    const thing = part && (part.things || []).find((t) => t.id === node.dataset.thing);
    return thing ? { thing, part, node } : null;
  }

  function refuse(thing) {
    state.reasons.set(thing.id, performance.now() + REASON_MS);
    if (thing.onRefused) thing.onRefused(); // a second pot with nothing to do to it is still taken in hand
    if (onUse) onUse('refused', thing);
    refresh();
    setTimeout(refresh, REASON_MS + 30);
  }

  function refresh() {
    if (state.ui) update(state.ui);
  }

  function stopRunning() {
    if (!state.running) return;
    const { stop } = state.running;
    state.running = null;
    stop();
    refresh();
  }

  // A long hold: reports in every 100 ms with the real time since the last report.
  function startRunning(thing) {
    stopRunning();
    let last = performance.now();
    if (thing.onStart) thing.onStart();
    const timer = setInterval(() => {
      const now = performance.now();
      const ms = now - last;
      last = now;
      if (thing.onTick && thing.onTick(ms) === false) stopRunning();
    }, POUR_EVERY_MS);
    state.running = {
      thing,
      stop: () => {
        clearInterval(timer);
        if (thing.onEnd) thing.onEnd();
      },
    };
    settings.countUse(thing.hintKey || thing.id);
    refresh();
  }

  // A safety hold: the ring fills, then it happens once.
  function startHold(thing, event) {
    const started = performance.now();
    const length = Math.max(150, thing.holdMs || 800);
    let frame = 0;
    const stop = () => {
      cancelAnimationFrame(frame);
      setRing(thing.id, 0);
    };
    const letGo = follow(event, {
      move: (e, far) => { if (far > HOLD_SLOP) { letGo(); stop(); } },
      end: stop,
    });
    const step = () => {
      if (host.closest('[inert]')) { letGo(); stop(); return; } // something came up over the room
      const share = (performance.now() - started) / length;
      setRing(thing.id, share);
      if (share < 1) {
        frame = requestAnimationFrame(step);
        return;
      }
      letGo();
      stop();
      settings.countUse(thing.hintKey || thing.id);
      if (thing.onDone) thing.onDone();
    };
    if (onUse) onUse('hold-started', thing);
    frame = requestAnimationFrame(step);
  }

  // The second press of "press on and off".
  function pressToggle(thing) {
    const now = performance.now();
    if (thing.mode === 'pour') {
      if (state.running && state.running.thing.id === thing.id) stopRunning();
      else startRunning(thing);
      return;
    }
    if (state.armed && state.armed.id === thing.id && state.armed.until > now) {
      state.armed = null;
      settings.countUse(thing.hintKey || thing.id);
      if (thing.onDone) thing.onDone();
      refresh();
      return;
    }
    state.armed = { id: thing.id, until: now + ARMED_MS };
    refresh();
    setTimeout(refresh, ARMED_MS + 30);
  }

  host.addEventListener('pointerdown', (event) => {
    if (event.button > 0 || !event.isPrimary) return;
    const found = findThing(event.target);
    if (!found) return;
    const { thing } = found;
    const toggles = settings.holdMode() === 'Toggle';
    // A tap counts when the finger lifts close to where it landed, so a swipe
    // that starts on a thing still turns your head.
    const tap = (then) => follow(event, { end: (e, far, cancelled) => { if (!cancelled && far <= TAP_SLOP) then(); } });

    if (thing.reason || !thing.verb) {
      if (thing.reason) tap(() => refuse(thing));
      return;
    }

    if (thing.mode === 'drag') {
      event.preventDefault();
      // No dragging needed: a tap above the thing's middle nudges it up, below it down.
      // Not on its words, which lie across the middle.
      const hit = found.part.hots.contains(event.target) ? found.node.querySelector('.hit')?.getBoundingClientRect() : null;
      let wandered = 0; // the furthest the finger got: one that dragged and came back hasn't tapped
      const startX = event.clientX;
      const startY = event.clientY;
      state.dragging = thing.id;
      if (thing.onDragStart) thing.onDragStart();
      follow(event, {
        move: (e) => { wandered = Math.max(wandered, Math.hypot(e.clientX - startX, e.clientY - startY)); if (thing.onDrag) thing.onDrag((e.clientX - startX) / state.scale, (e.clientY - startY) / state.scale); },
        end: (e, far, cancelled) => {
          const tapped = !cancelled && Math.max(wandered, far) <= 4 && hit && thing.onNudge; // 4: under it, nothing has been dragged
          if (far > 4 || tapped) settings.countUse(thing.hintKey || thing.id);
          state.dragging = null;
          state.signatures.clear(); // its hint finds its place again
          if (thing.onDragEnd) thing.onDragEnd();
          if (tapped) thing.onNudge(e.clientY < hit.top + hit.height / 2 ? -1 : 1);
          refresh();
        },
      });
      return;
    }

    if ((thing.mode === 'hold' || thing.mode === 'pour') && toggles) {
      tap(() => pressToggle(thing));
      return;
    }

    if (thing.mode === 'pour') {
      event.preventDefault();
      startRunning(thing);
      const letGo = follow(event, {
        move: (e, far) => { if (far > HOLD_SLOP) { letGo(); stopRunning(); } },
        end: stopRunning,
      });
      return;
    }

    if (thing.mode === 'hold') {
      event.preventDefault();
      startHold(thing, event);
      return;
    }

    tap(() => {
      settings.countUse(thing.hintKey || thing.id);
      if (thing.onTap) thing.onTap();
    });
  });

  // A finger that holds or drags is the room's until it lifts, however far it drifts: the browser
  // must not take it for a swipe. Browsers ignore touch-action on the parts of a drawing, so the
  // touch itself is refused. It comes right after its pointerdown.
  let kept = false;
  host.addEventListener('pointerdown', (event) => { if (event.isPrimary) kept = event.defaultPrevented; });
  host.addEventListener('touchstart', (event) => { if (kept && event.cancelable) event.preventDefault(); }, { passive: false });

  // A keyboard works too: Enter or Space is a tap, and holds use press on and off.
  let keyHold = 0;
  host.addEventListener('keyup', () => clearTimeout(keyHold));
  host.addEventListener('keydown', (event) => {
    if (event.key !== 'Enter' && event.key !== ' ') return;
    const found = findThing(event.target);
    if (!found) return;
    event.preventDefault();
    if (event.repeat) return; // a key held down is one press, not one for every repeat
    const { thing } = found;
    if (thing.reason || !thing.verb) {
      if (thing.reason) refuse(thing);
      return;
    }
    if (thing.mode === 'pour') pressToggle(thing);
    else if (thing.mode === 'hold') {
      // Press, then press again. A key kept down for the length of the hold is the hold itself.
      pressToggle(thing);
      clearTimeout(keyHold);
      keyHold = setTimeout(() => { if (state.armed && state.armed.id === thing.id) pressToggle(thing); }, Math.max(150, thing.holdMs || 800));
    } else if (thing.mode === 'drag') {
      if (thing.onNudge) thing.onNudge(event.shiftKey ? 1 : -1);
    } else {
      settings.countUse(thing.hintKey || thing.id);
      if (thing.onTap) thing.onTap();
    }
  });

  // Tab can reach a thing in another place, and the browser then slides that place into view by
  // itself. Turn there at once, so that Enter straight after acts on what is in focus.
  host.addEventListener('focusin', (event) => {
    if (!event.target.matches(':focus-visible')) return; // a finger or a mouse is already facing it
    const section = event.target.closest('.spot');
    if (section && section.dataset.spot !== state.spot) goTo(section.dataset.spot, true);
  });

  // A pour switched on with a key ends when the keyboard moves on from the pot.
  host.addEventListener('focusout', (event) => {
    const found = state.running && findThing(event.target);
    if (found && found.thing.id === state.running.thing.id) stopRunning();
  });

  host.addEventListener('keydown', (event) => {
    if (event.key !== 'ArrowUp' && event.key !== 'ArrowDown') return;
    const found = findThing(event.target);
    if (!found || found.thing.mode !== 'drag' || !found.thing.onNudge) return;
    event.preventDefault();
    found.thing.onNudge(event.key === 'ArrowUp' ? -1 : 1);
  });

  // Something in another place wants you: its tile shakes until you turn to it.
  // `wanted` is the place the goal strip points at: a quiet dot, no shaking.
  function setCalling(ids, wanted = '') {
    for (const tab of strip.children) {
      tab.classList.toggle('wanted', tab.dataset.spot === wanted && wanted !== state.spot);
      tab.classList.toggle('calling', ids.includes(tab.dataset.spot) && tab.dataset.spot !== state.spot);
    }
  }

  function svgOf(id) {
    const part = parts.get(id);
    return part ? part.svg : null;
  }

  return { update, goTo, setCalling, stopRunning, refresh, svgOf, get spot() { return state.spot; } };
}
