// Curing jars, by hand: fill a glass jar from the tray, squeeze a bud, lift the
// lid and put it back. Each of the three can be done two ways, so a phone tester
// can say which one feels better. How damp a jar is shows only in signs: how a
// bud behaves between the fingers, fog on the glass, and the smell.
//
// The page plays the hands. The core only hears `fill <jar> <grams>` and
// `lid <jar> on|off`, and this screen only reads `view`.

import { buds } from './art.js';

export const VARIANTS = {
  fill: {
    title: 'Filling a jar',
    options: [
      { key: 'tip', name: 'Tip the tray and pour', pick: true },
      { key: 'flick', name: 'Flick pinches of bud in' },
    ],
  },
  squeeze: {
    title: 'Squeezing a bud',
    options: [
      { key: 'hold', name: 'Press and hold with one thumb', pick: true }, // phone games are played one-handed
      { key: 'pinch', name: 'Pinch it with two fingers' },
    ],
  },
  lid: {
    title: 'The lid',
    options: [
      { key: 'twist', name: 'Twist it off and on', pick: true },
      { key: 'pull', name: 'Pull it off, push it on' },
    ],
  },
};

// Every number below is picked for feel. Distances are screen pixels, times seconds.
const BUDS_A_JAR = 20;          // one bud weighs a twentieth of what the jar holds, so a big harvest fits one jar
const ASLEEP = 40;              // still frames before a jar's buds stop being worked out
const GRAVITY = 1500;
const TIP_TRAVEL = 135;         // finger travel from a flat tray to a tipped one
const POUR_FROM = 0.6;          // how far up before buds roll off
const POUR_EVERY = [0.3, 0.085]; // between two buds: barely tipped, tipped right up
const FLICK_SPEED = 220;        // upward, px a second, to count as a flick
const TWIST_OPEN = 140;         // sideways travel to unscrew
const TWIST_CLOSE = 100;
const BREAK_AT = 0.3;           // share of the twist where the seal gives
const PULL_BREAK = 60;          // pull before the lid comes free
const SNAP_ON = 44;             // how near the mouth a lid jumps on
const HOLD_FULL = 0.85;         // seconds of holding to squeeze right down
const LINGER = 2.4;             // a squeezed bud stays out this long after you let go
const TAU = Math.PI * 2;

const FEEL = {
  crisp: 'Crackles, and sheds crumbs.',
  soft: 'Gives, then slowly springs back.',
  fog: 'Squelches, and stays squashed.',
};
const FULL_WORDS = 'Full. No room for more.';
const DONE_WORDS = 'This jar has its harvest. Use an empty one.';
const SWEATING = 'Still sweating. A quick lift won’t clear it.';
const TONES = ['#6f9355', '#7da262', '#628549'];

const clamp = (x, low = 0, high = 1) => Math.max(low, Math.min(high, x));
const mix = (a, b, t) => a + (b - a) * t;
const ease = (t) => t * t * (3 - 2 * t);
const toward = (from, to, rate, dt) => from + (to - from) * (1 - Math.exp(-rate * dt));
// Even the first faint fog has to be seen on a small screen.
const misted = (fog) => clamp(fog * 6) * (0.38 + 0.62 * fog);

// The same scatter every time, so nothing jumps about between two draws.
function scatter(seed) {
  let n = (Math.imul(seed, 2654435761) >>> 0) || 1;
  return () => {
    n = (Math.imul(n, 1664525) + 1013904223) >>> 0;
    return n / 4294967296;
  };
}

function roundBox(ctx, x, y, w, h, r) {
  const c = Math.min(r, w / 2, h / 2);
  ctx.beginPath();
  ctx.moveTo(x + c, y);
  ctx.arcTo(x + w, y, x + w, y + h, c);
  ctx.arcTo(x + w, y + h, x, y + h, c);
  ctx.arcTo(x, y + h, x, y, c);
  ctx.arcTo(x, y, x + w, y, c);
  ctx.closePath();
}

function dot(ctx, x, y, rx, ry, rot, fill, stroke, width = 0.8) {
  ctx.beginPath();
  ctx.ellipse(x, y, rx, ry, rot, 0, TAU);
  ctx.fillStyle = fill;
  ctx.fill();
  if (stroke) {
    ctx.lineWidth = width;
    ctx.strokeStyle = stroke;
    ctx.stroke();
  }
}

// One small bud, drawn once and stamped many times. The same greens as art.js.
function budSprite(r, seed, dpr) {
  const size = Math.ceil(r * 2.8);
  const canvas = document.createElement('canvas');
  canvas.width = canvas.height = Math.ceil(size * dpr);
  const ctx = canvas.getContext('2d');
  ctx.scale(dpr, dpr);
  ctx.translate(size / 2, size / 2);
  const random = scatter(seed);
  dot(ctx, 0, 0, r * 0.95, r * 0.84, 0, TONES[seed % 3], '#3f5734', 1);
  for (let i = 0; i < 9; i += 1) {
    const angle = (i / 9) * TAU + random() * 0.5;
    const far = r * (0.38 + random() * 0.35);
    dot(ctx, Math.cos(angle) * far, Math.sin(angle) * far * 0.85, r * 0.36, r * 0.29, angle, TONES[(seed + i) % 3], '#46613a', 0.7);
  }
  ctx.lineCap = 'round';
  for (let i = 0; i < 6; i += 1) {
    const x = (random() - 0.5) * r * 1.3;
    const y = (random() - 0.5) * r * 1.1;
    ctx.beginPath();
    ctx.moveTo(x, y);
    ctx.quadraticCurveTo(x + r * 0.2, y - r * 0.28, x + (random() - 0.2) * r * 0.45, y - r * 0.32);
    ctx.strokeStyle = '#d08a4a';
    ctx.lineWidth = 1.1;
    ctx.stroke();
  }
  return { canvas, size };
}

export function createJars(game) {
  const root = document.createElement('div');
  root.className = 'screen jars';
  root.innerHTML = `
    <div class="screen-head"><h2>Curing jars</h2><button class="btn quiet" type="button" data-act="back" hidden>Back</button></div>
    <p class="jars-help" data-at="help"></p>
    <div class="jars-shelf" role="group" aria-label="The shelf"></div>
    <div class="jars-bench" data-at="bench">
      <canvas data-at="canvas" aria-label="The picked jar close up, with the tray under it"></canvas>
      <div class="jars-smell" data-at="smell" role="status"></div>
      <div class="jars-feel" data-at="feel" role="status"></div>
    </div>`;
  const at = (name) => root.querySelector(`[data-at="${name}"]`);
  const canvas = at('canvas');
  const ctx = canvas.getContext('2d');
  const shelf = root.querySelector('.jars-shelf');
  let shelfButtons = [];
  const motion = window.matchMedia ? window.matchMedia('(prefers-reduced-motion: reduce)') : { matches: false };
  const still = () => motion.matches || document.documentElement.classList.contains('calm');

  const ways = { fill: 'tip', squeeze: 'hold', lid: 'twist' };
  let view = null;
  let picked = 0;
  let g = null;               // where everything is, in the bench's own pixels
  let sprites = [];
  let jars = new Map();       // id -> what this jar looks like right now
  let trayGrams = 0;
  let tip = { p: 0, v: 0, want: 0 };
  let flying = [];
  let held = [];              // the pinch of bud between your fingers
  let crumbs = [];
  let hand = null;            // the bud you're squeezing
  let gesture = null;
  let pourWait = 0;
  let frame = 0;
  let last = 0;
  let observer = null;
  let feelTimer = 0;
  let log = [];               // every sound and buzz, for the test
  const heard = {};

  function note(entry) {
    log.push(entry);
    if (log.length > 400) log.splice(0, 200);
  }

  function sound(name, gap = 0) {
    const now = performance.now();
    if (gap && now - (heard[name] || 0) < gap) return;
    heard[name] = now;
    note(name);
    game.sound(name);
  }

  function buzz(name, gap = 0) {
    const now = performance.now();
    const key = `buzz:${name}`;
    if (gap && now - (heard[key] || 0) < gap) return;
    heard[key] = now;
    note(key);
    game.buzz(name);
  }

  const jarView = (id = picked) => view.jars.find((j) => j.id === id);
  const jar = (id = picked) => jars.get(id);
  // What a jar takes: the weight of the harvest it is for. An empty one takes what's in the tray.
  const holds = (v) => v.holds || view.tray.grams || 8;
  const budGrams = (id = picked) => holds(jarView(id)) / BUDS_A_JAR;
  const budsFor = (grams, id = picked) => Math.max(0, Math.ceil(grams / budGrams(id) - 0.01));

  // The jar to stand at: one half poured, else an empty one while the tray has buds, else the first with buds.
  function pickJar() {
    const half = view.jars.find((v) => v.pouring); // less than it holds can also mean bagged from, or dried out
    const empty = view.jars.find((v) => !v.grams);
    const full = view.jars.find((v) => v.grams > 0);
    const want = half || (view.tray.grams > 0.05 ? empty || full : full || empty) || view.jars[0];
    if (want) picked = want.id;
  }

  // ---------- Words ----------

  function say(text, ms = 2600) {
    const el = at('feel');
    el.textContent = text;
    el.classList.toggle('show', !!text);
    clearTimeout(feelTimer);
    if (text) feelTimer = setTimeout(() => el.classList.remove('show'), ms);
  }

  function smellDrifts(words) {
    const el = at('smell');
    el.textContent = words;
    el.classList.remove('drift');
    if (!words) return;
    void el.offsetWidth; // start the drift again
    el.classList.add('drift');
  }

  function helpText() {
    if (!view || !jar()) return '';
    const j = jar();
    const { where, turn } = j.lid;
    if (where === 'on') {
      if (ways.lid === 'pull') return 'Pull the lid up to open it.';
      return turn < 1 ? 'Keep twisting the lid.' : 'Twist the lid sideways to open it.';
    }
    if (where === 'seated') return 'Twist it tight, or pull it back off.';
    if (where === 'held') return 'Bring the lid down onto the jar.';
    if (hand) return ways.squeeze === 'pinch' ? 'Pinch the bud with two fingers.' : 'Press and hold to squeeze.';
    const v = jarView();
    const fill = ways.fill === 'tip' ? 'Drag the tray up to pour.' : 'Flick bud from the tray into the jar.';
    if (!v.grams) return view.tray.grams > 0.05 ? fill : 'Nothing to jar. Take a branch down first.';
    const squeeze = ways.squeeze === 'pinch' ? 'Pinch a bud in the jar.' : 'Hold a bud in the jar.';
    if (view.tray.grams > 0.05 && v.pouring) return fill;
    return v.sign === 'crisp' ? `${squeeze.slice(0, -1)}, or lid on.` : 'Sweaty? Leave the lid off a while.';
  }

  function help() {
    const text = helpText();
    const el = at('help');
    if (el.textContent !== text) el.textContent = text;
  }

  // ---------- The shelf ----------

  function shelfSvg(v, mine) {
    const rows = Math.ceil((v.grams / holds(v)) * 8 - 0.01);
    let heap = '';
    for (let row = 0; row < rows; row += 1) heap += `<g transform="translate(0 ${-4 - row * 3.8})">${buds(6, 29, 3, 6 + v.id * 11 + row, 4.2)}</g>`;
    const fog = mine.lid.where === 'on' ? misted(v.fog) : 0;
    let out = `<rect x="-17" y="-38" width="34" height="38" rx="6" fill="#9fb0bd" fill-opacity="0.22" stroke="#b5c4cf"/>
      ${heap}`;
    if (fog) {
      const random = scatter(v.id * 13);
      out += `<rect x="-16" y="-37" width="32" height="36" rx="5" fill="#d6e4f0" fill-opacity="${(0.5 * fog).toFixed(2)}"/>`;
      for (let i = 0; i < 9; i += 1) out += `<circle cx="${(-13 + random() * 26).toFixed(1)}" cy="${(-32 + random() * 27).toFixed(1)}" r="${(1 + random()).toFixed(1)}" fill="#ffffff" fill-opacity="${fog.toFixed(2)}"/>`;
    }
    out += mine.lid.where === 'on' || mine.lid.where === 'seated'
      ? '<rect x="-18" y="-45" width="36" height="9" rx="2.5" fill="#7b828c" stroke="#a5adb8"/><rect x="-14" y="-44" width="28" height="4" rx="1" fill="#e7dfc9"/>'
      : '<g transform="translate(25 -1) rotate(-72)"><rect x="-1" y="-5" width="30" height="8" rx="2.5" fill="#7b828c" stroke="#a5adb8"/></g>';
    return `<svg viewBox="-36 -49 72 52" aria-hidden="true">${out}<text x="-27" y="-2" text-anchor="middle" font-size="11" font-weight="700" fill="#a7adb6">${v.id}</text></svg>`;
  }

  function drawShelf() {
    const ids = view.jars.map((v) => v.id);
    if (shelfButtons.map((b) => b.dataset.jar).join() !== ids.join()) {
      shelf.innerHTML = ids.map((id) => `<button type="button" data-jar="${id}" aria-pressed="false" aria-label="Jar ${id}"></button>`).join('');
      shelfButtons = [...shelf.children];
    }
    for (const button of shelfButtons) {
      const id = Number(button.dataset.jar);
      const v = jarView(id);
      const mine = jar(id);
      const key = `${budsFor(v.grams, id)}|${mine.lid.where}|${v.fog.toFixed(2)}`;
      if (button.dataset.look !== key) {
        button.dataset.look = key;
        button.innerHTML = shelfSvg(v, mine);
        const open = mine.lid.where === 'on' ? '' : ', lid off';
        const fogged = v.fog && mine.lid.where === 'on' ? ', fog on the glass' : '';
        button.setAttribute('aria-label', `Jar ${id}${v.grams ? '' : ', empty'}${open}${fogged}`);
      }
      button.setAttribute('aria-pressed', String(id === picked));
    }
  }

  // ---------- Where things are ----------

  function measure() {
    const box = at('bench').getBoundingClientRect();
    if (box.width < 40 || box.height < 40) return false;
    const W = box.width;
    const H = box.height;
    const dpr = Math.min(window.devicePixelRatio || 1, 2.5);
    if (g && g.W === W && g.H === H && g.dpr === dpr) return false;
    canvas.width = Math.round(W * dpr);
    canvas.height = Math.round(H * dpr);
    const jw = clamp(Math.min(W * 0.5, (H - 190) / 1.25), 104, 204);
    const jh = jw * 1.18;
    const bottom = H - 92 - Math.max(0, H - 390) * 0.12;
    const mouth = bottom - jh;
    g = {
      W, H, dpr, jw, jh, bottom, mouth,
      cx: W / 2,
      neck: jw * 0.41,
      half: jw / 2,
      shoulder: jh * 0.1,
      br: jw * 0.124,
      trayY: Math.min(H - 34, bottom + 90),
      tw: Math.min(190, W * 0.56),
      rest: { x: W - jw * 0.28 - 10, y: Math.max(40, mouth - 80) }, // all of the lid stays on screen
    };
    sprites = [0, 1, 2, 3, 4, 5].map((i) => budSprite(g.br * 1.06, 40 + i, dpr));
    at('smell').style.top = `${Math.max(2, mouth - 34)}px`;
    at('feel').style.top = `${Math.max(2, mouth - 66)}px`;
    return true;
  }

  // ---------- The buds in a jar ----------

  let budSerial = 1;

  function newBud(x, y, vx = 0, vy = 0) {
    budSerial += 1;
    return { x, y, px: x - vx / 180, py: y - vy / 180, rot: (budSerial * 2.4) % TAU, look: budSerial % 6 };
  }

  // A jar that already holds some: drop them in one at a time, unseen, so they
  // lie the way poured buds do.
  function pile(count) {
    const heap = { buds: [], sleep: 0 };
    const random = scatter(17 + count);
    for (let i = 0; i < count; i += 1) {
      const x = g.cx + (random() - 0.5) * g.half * 1.3;
      const y = Math.max(g.mouth + g.br, g.bottom - g.br * 2 - Math.floor(i / 4) * g.br * 1.5);
      heap.buds.push(newBud(x, y, 0, 120));
      heap.sleep = 0;
      for (let k = 0; k < 7; k += 1) settle(heap, 1 / 60);
    }
    for (let k = 0; k < 80; k += 1) { heap.sleep = 0; settle(heap, 1 / 60); }
    return heap.buds;
  }

  // Position-based: move, then push apart and back inside the glass.
  function settle(j, dt) {
    if (j.sleep > ASLEEP) return 0;
    const steps = 3;
    const h = dt / steps;
    const calm = still(); // reduced motion: they still drop, but don't slide or roll about
    const slide = calm ? 0.7 : 0.975;
    const min = g.br * 1.8;
    const floor = g.bottom - g.br - 3;
    let fastest = 0;
    for (let s = 0; s < steps; s += 1) {
      for (const b of j.buds) {
        const vx = clamp((b.x - b.px) * slide, -3, 3);
        let vy = clamp((b.y - b.py) * 0.975, -3, 9);
        if (vy < 0) vy *= 0.7; // bud doesn't bounce: without this, one landing hard on another throws it out
        b.px = b.x;
        b.py = b.y;
        b.x += vx;
        b.y += vy + GRAVITY * h * h;
        if (!calm) b.rot += vx / g.br;
        b.ox = b.px;
        b.oy = b.py;
      }
      for (let pass = 0; pass < 3; pass += 1) {
        for (let i = 0; i < j.buds.length; i += 1) {
          const a = j.buds[i];
          for (let k = i + 1; k < j.buds.length; k += 1) {
            const b = j.buds[k];
            const dx = b.x - a.x;
            const dy = b.y - a.y;
            const d2 = dx * dx + dy * dy;
            if (d2 >= min * min) continue;
            const d = Math.sqrt(d2) || 0.01;
            const push = Math.min((min - d) * 0.42, g.br * 0.12) / d; // eased apart, not flung
            a.x -= dx * push;
            a.y -= dy * push;
            b.x += dx * push;
            b.y += dy * push;
          }
        }
        for (const b of j.buds) {
          const wide = b.y < g.mouth + g.shoulder ? g.neck - g.br * 0.8 : g.half - g.br - 1;
          b.x = clamp(b.x, g.cx - wide, g.cx + wide);
          if (b.y > floor) {
            b.y = floor;
            b.px = mix(b.px, b.x, 0.35); // the floor grips
          }
        }
      }
      for (const b of j.buds) fastest = Math.max(fastest, Math.abs(b.x - b.ox), Math.abs(b.y - b.oy));
    }
    j.sleep = fastest < 0.05 ? j.sleep + 1 : 0;
    return fastest;
  }

  function rebuild(id, v) {
    const old = jars.get(id);
    const off = v.lidOff;
    const mine = {
      buds: pile(budsFor(v.grams, id)),
      grams: v.grams,
      sleep: 0,
      fog: v.fog,
      bob: { y: 0, v: 0 },
      wiggle: 0,
      lid: old ? old.lid : { where: off ? 'off' : 'on', turn: 1, x: 0, y: 0, s: 1, lift: 0, dir: 1 },
    };
    jars.set(id, mine);
    if (!old && off) Object.assign(mine.lid, { x: g.rest.x, y: g.rest.y, s: 0.62 });
    mine.sleep = ASLEEP + 1;
  }

  function sync() {
    for (const id of [...jars.keys()]) if (!jarView(id)) jars.delete(id); // poured into, sold out: gone from the shelf
    if (!jarView()) pickJar();
    for (const v of view.jars) {
      const mine = jars.get(v.id);
      if (!mine || Math.abs(mine.grams - v.grams) > 0.25) rebuild(v.id, v);
      else mine.grams = v.grams;
      const lid = jars.get(v.id).lid;
      // The core has the last word on whether a lid is on.
      if (v.lidOff && lid.where === 'on' && lid.turn >= 1) Object.assign(lid, { where: 'off', x: g.rest.x, y: g.rest.y, s: 0.62 });
      if (!v.lidOff && (lid.where === 'off' || lid.where === 'seated')) Object.assign(lid, { where: 'on', turn: 1 });
    }
    trayGrams = view.tray.grams;
  }

  // A thump the jar can feel: a heavier jar moves less and slower.
  function thump(mine, hard = 1) {
    if (still()) return;
    mine.bob.v += (70 * hard) / (1 + mine.grams * 0.35);
  }

  // ---------- Filling ----------

  // A jar with its harvest takes no more, however much has come out of it since.
  const done = (v) => v.grams > 0 && !v.pouring;
  const room = () => (done(jarView()) ? 0 : holds(jarView()) - jar().grams - (flying.length + held.length) * budGrams());
  const trayLeft = () => trayGrams - (flying.length + held.length) * budGrams();

  function traySlot(i) {
    const rows = [11, 9, 7, 3];
    let row = 0;
    let first = 0;
    while (row < rows.length - 1 && i >= first + rows[row]) {
      first += rows[row];
      row += 1;
    }
    const step = (g.tw - 32) / 10;
    const random = scatter(200 + i);
    return {
      x: (i - first - (rows[row] - 1) / 2) * step + (random() - 0.5) * 5,
      y: -10 - row * g.br * 0.46 + (random() - 0.5) * 3,
      rot: random() * TAU,
      look: i % 6,
    };
  }

  // The tray's place. The first half of the drag brings its lip over the mouth,
  // the second half tips it about that lip.
  function trayPose(p = tip.p) {
    const lift = ease(clamp(p / 0.55));
    const angle = 0.06 * lift + 0.4 * clamp((p - 0.45) / 0.55);
    const lipX = mix(g.cx + g.tw / 2, g.cx - g.jw * 0.06, lift);
    const lipY = mix(g.trayY, g.mouth - 24, lift);
    return { x: lipX - (g.tw / 2) * Math.cos(angle), y: lipY - (g.tw / 2) * Math.sin(angle), angle };
  }

  function fromTray(pose, x, y) {
    const c = Math.cos(pose.angle);
    const s = Math.sin(pose.angle);
    return { x: pose.x + x * c - y * s, y: pose.y + x * s + y * c };
  }

  function pour(dt) {
    pourWait -= dt;
    if (!gesture || gesture.kind !== 'tip' || tip.p < POUR_FROM || pourWait > 0) return;
    if (room() < 0.05) return;
    if (trayLeft() < 0.05) {
      if (!gesture.ran) say('The tray is empty.');
      gesture.ran = true;
      return;
    }
    const share = clamp((tip.p - POUR_FROM) / (0.97 - POUR_FROM));
    pourWait = mix(POUR_EVERY[0], POUR_EVERY[1], share);
    const lip = fromTray(trayPose(), g.tw / 2 - 4, -g.br * 0.7);
    const wobble = Math.random();
    flying.push({ ...newBud(lip.x, lip.y), jar: picked, vx: 45 + wobble * 45, vy: 20 + Math.random() * 40, spin: 3 + wobble * 6, inside: false, age: 0 });
    sound('Pour', 150);
    buzz('Small', 90);
  }

  function land(b, speed) {
    const before = jar(b.jar).grams;
    const takes = holds(jarView(b.jar));
    const one = budGrams(b.jar);
    // The last bud takes whatever crumbs are left: the core pours no more than the tray has.
    const last = trayGrams - one < one * 0.5;
    const reply = game.send(`fill ${b.jar} ${(last ? trayGrams + 0.2 : one).toFixed(3)}`);
    if (!reply.ok) {
      game.refuse(reply.why);
      return;
    }
    const mine = jar(b.jar);
    mine.buds.push(newBud(b.x, b.y, b.vx * 0.3, Math.min(b.vy, 420) * 0.25));
    mine.grams += last ? trayGrams : one;
    mine.sleep = 0;
    trayGrams = last ? 0 : Math.max(0, trayGrams - one);
    const share = before / takes;
    thump(mine, clamp(speed / 500, 0.4, 1.3));
    // Glass rings while it's bare, then bud lands on bud, and near the top it only rustles.
    if (mine.buds.length <= 3) sound('Clink', 90);
    sound(share > 0.7 ? 'Rustle' : 'Settle', 70);
    buzz(share > 0.7 ? 'Soft' : 'Small', 70);
    if (mine.grams >= takes - 0.05) {
      sound('Clip');
      buzz('Pop');
      say(FULL_WORDS);
    }
  }

  function fly(dt) {
    const keep = [];
    for (const b of flying) {
      b.age += dt;
      const wasY = b.y;
      b.vy += GRAVITY * dt;
      b.x += b.vx * dt;
      b.y += b.vy * dt;
      b.rot += b.spin * dt;
      // The rim: two round edges to clatter against.
      for (const side of [-1, 1]) {
        const rx = g.cx + side * (g.neck + 3);
        const dx = b.x - rx;
        const dy = b.y - g.mouth;
        const d = Math.hypot(dx, dy) || 0.01;
        const near = g.br * 0.6 + 4;
        if (d < near && !b.inside && b.vy > 0) {
          const nx = dx / d;
          const ny = dy / d;
          const dot2 = b.vx * nx + b.vy * ny;
          b.x = rx + nx * near;
          b.y = g.mouth + ny * near;
          if (dot2 < 0) {
            b.vx -= 1.45 * dot2 * nx;
            b.vy -= 1.45 * dot2 * ny;
            sound('Clink', 90);
            buzz('Small', 90);
          }
        }
      }
      const off = Math.abs(b.x - g.cx);
      if (b.y < g.mouth) b.high = true;
      if (!b.inside && wasY <= g.mouth && b.y > g.mouth && off < g.neck) b.inside = true;
      if (b.inside) {
        const wide = b.y < g.mouth + g.shoulder ? g.neck - g.br * 0.7 : g.half - g.br - 1;
        if (off > wide) {
          b.x = g.cx + Math.sign(b.x - g.cx) * wide;
          b.vx *= -0.3;
        }
        const mine = jar(b.jar);
        const floor = g.bottom - g.br - 3 + mine.bob.y;
        const hit = b.vy > 0 && (b.y >= floor || mine.buds.some((o) => Math.hypot(o.x - b.x, o.y + mine.bob.y - b.y) < g.br * 1.65));
        if (hit) {
          b.y = Math.min(b.y, floor);
          b.y -= mine.bob.y;
          land(b, b.vy);
          continue;
        }
      } else if (b.high && b.vy > 0 && b.y > g.mouth && b.y < g.bottom && off < g.half + g.br * 0.5) {
        b.x = g.cx + Math.sign(b.x - g.cx || 1) * (g.half + g.br * 0.5); // down the outside of the glass
        b.vx = Math.sign(b.x - g.cx) * 40;
      }
      if (b.y > g.trayY - 14 && b.vy > 0 && !b.inside) {
        sound('Rustle', 120); // missed: it's back in the tray
        continue;
      }
      if (b.age > 4) continue;
      keep.push(b);
    }
    flying = keep;
  }

  function flickAway(event) {
    const { samples } = gesture;
    // The speed of the last tenth of a second of movement. A finger that stopped
    // and rested before lifting hasn't flicked anything.
    const up = point(event);
    const tail = samples[samples.length - 1];
    if (Math.hypot(up.x - tail.x, up.y - tail.y) > 2) samples.push({ t: event.timeStamp, ...up });
    const end = samples[samples.length - 1];
    const recent = samples.filter((s) => end.t - s.t <= 100);
    const first = recent.length > 1 ? recent[0] : samples[Math.max(0, samples.length - 2)];
    const span = Math.max(16, end.t - first.t) / 1000;
    const rested = event.timeStamp - end.t > 140;
    const vx = rested ? 0 : (end.x - first.x) / span;
    const vy = rested ? 0 : (end.y - first.y) / span;
    const overMouth = end.y < g.mouth + 12 && Math.abs(end.x - g.cx) < g.neck;
    const flicked = vy < -FLICK_SPEED;
    if (!flicked && !overMouth) {
      held = [];
      sound('Rustle');
      return;
    }
    const gone = held;
    held = [];
    gone.forEach((b, i) => {
      let ux = 0;
      let uy = 40;
      if (flicked && b.y > g.mouth - 20) {
        // Aim help: high enough to clear the rim, and most of the way to the middle.
        const rise = b.y - g.mouth;
        const least = Math.sqrt(2 * GRAVITY * Math.max(20, rise + 34));
        const most = Math.sqrt(2 * GRAVITY * Math.max(60, b.y - 14));
        const up = clamp(-vy, least, Math.max(least, most));
        const time = (up + Math.sqrt(Math.max(0, up * up - 2 * GRAVITY * rise))) / GRAVITY;
        const ideal = (g.cx + (i - 0.5) * g.br * 1.1 - b.x) / time;
        ux = mix(clamp(vx, -600, 600), ideal, 0.82);
        uy = -up * (1 - i * 0.025);
      } else {
        ux = (g.cx - b.x) * 1.5;
      }
      flying.push({ ...b, jar: picked, vx: ux, vy: uy, spin: ux / 30 + 4, inside: false, age: 0 });
    });
    sound('Rustle');
    buzz('Small');
  }

  // ---------- The lid ----------

  const lidWidth = () => g.jw * 0.9;

  function lidSpot(mine = jar()) {
    const { lid } = mine;
    if (lid.where === 'on' || lid.where === 'seated') return { x: g.cx, y: g.mouth + mine.bob.y + 4 - (1 - lid.turn) * 7 - lid.lift, s: 1 };
    return { x: lid.x, y: lid.y, s: lid.s };
  }

  function onLid(p) {
    const mine = jar();
    const spot = lidSpot(mine);
    const lid = mine.lid;
    if (lid.where === 'on' || lid.where === 'seated') {
      return Math.abs(p.x - spot.x) < lidWidth() / 2 + 14 && p.y > spot.y - 52 && p.y < spot.y + 16;
    }
    return Math.hypot(p.x - spot.x, p.y - (spot.y - 8)) < 46;
  }

  function lidCameOff(how) {
    const smell = jarView().smell;
    game.send(`lid ${picked} off`);
    smellDrifts(smell);
    say('');
    if (how === 'twist') {
      sound('Clink');
      buzz('Soft');
    }
  }

  function lidWentOn() {
    const { grams, sign } = jarView();
    game.send(`lid ${picked} on`);
    Object.assign(jar().lid, { where: 'on', turn: 1, lift: 0 });
    smellDrifts('');
    say(grams && sign !== 'crisp' ? SWEATING : '');
    thump(jar(), 1.2);
  }

  function seat() {
    const { lid } = jar();
    Object.assign(lid, { where: 'seated', turn: 0, lift: 0 });
    sound('Settle');
    buzz('Small');
    thump(jar(), 0.8);
  }

  function lidDown(p) {
    const { lid } = jar();
    gesture = { kind: 'lid', x: p.x, y: p.y, turn: lid.turn, dir: 0, broke: lid.turn < 1 - BREAK_AT + 0.001, creaked: false, step: 0, away: false };
    if (lid.where === 'off') {
      lid.where = 'held';
      const spot = { x: lid.x, y: lid.y };
      gesture.grab = { x: spot.x - p.x, y: spot.y - p.y };
      gesture.to = spot;
      sound('Tick');
      buzz('Small');
    }
  }

  function takeUp(p, fromY) {
    const { lid } = jar();
    Object.assign(lid, { where: 'held', x: g.cx, y: fromY, s: 1, lift: 0, turn: 1 });
    gesture.grab = { x: 0, y: -22 };
    gesture.to = { x: p.x, y: p.y - 22 };
    gesture.away = false;
  }

  function lidMove(p) {
    const { lid } = jar();
    const dx = p.x - gesture.x;
    const dy = p.y - gesture.y;
    if (lid.where === 'held') {
      gesture.to = { x: p.x + gesture.grab.x, y: p.y + gesture.grab.y };
      const d = Math.hypot(gesture.to.x - g.cx, gesture.to.y - g.mouth);
      if (d > SNAP_ON + 14) gesture.away = true;
      if (gesture.away && d < SNAP_ON) {
        if (ways.lid === 'pull') {
          sound('Clink');
          buzz('Pop');
          lidWentOn();
          gesture = { kind: 'done' };
        } else {
          seat();
          gesture = { kind: 'lid', x: p.x, y: p.y, turn: 0, dir: 0, broke: true, creaked: true, step: 0, away: false };
        }
      }
      return;
    }
    if (ways.lid === 'pull') {
      if (Math.abs(dx) > 50 && Math.abs(dx) > Math.abs(dy) * 2) say('This one pulls straight up.', 1600);
      const up = Math.max(0, -dy);
      lid.lift = up * 0.16;
      if (!still()) jar().bob.y = -Math.min(PULL_BREAK, up) * 0.14; // the jar comes up with it
      if (up > 20 && !gesture.creaked) {
        gesture.creaked = true;
        sound('Creak');
        buzz('Soft');
      }
      if (up >= PULL_BREAK) {
        const from = lidSpot().y;
        takeUp(p, from);
        sound('Pop');
        buzz('Pop');
        jar().bob.v = still() ? 0 : 90;
        lidCameOff('pull');
      }
      return;
    }
    if (lid.where === 'seated' && !gesture.dir && dy < -30 && Math.abs(dy) > Math.abs(dx)) {
      takeUp(p, lidSpot().y); // not tightened yet: it just lifts off again
      sound('Tick');
      return;
    }
    if (!gesture.dir && Math.abs(dx) > 9 && Math.abs(dx) > Math.abs(dy)) gesture.dir = Math.sign(dx);
    if (!gesture.dir) {
      if (lid.where === 'on' && dy < -45) say('It screws on. Twist it sideways.', 1600);
      return;
    }
    lid.dir = gesture.dir;
    const travel = gesture.dir * dx;
    if (lid.where === 'on') {
      const done = clamp(1 - gesture.turn + travel / TWIST_OPEN);
      if (!gesture.broke) {
        // Stuck: it gives a little and no more, until the seal lets go.
        lid.turn = 1 - (done < BREAK_AT ? done * 0.25 : done);
        if (done > 0.08 && !gesture.creaked) {
          gesture.creaked = true;
          sound('Creak');
          buzz('Soft');
        }
        if (done >= BREAK_AT) {
          gesture.broke = true;
          sound('Pop');
          buzz('Pop');
          thump(jar(), 1);
        }
        return;
      }
      lid.turn = 1 - done;
      const step = Math.floor((done - BREAK_AT) / 0.12);
      if (step > gesture.step) {
        gesture.step = step;
        sound('Tick');
        buzz('Small');
      }
      if (done >= 1) {
        Object.assign(lid, { where: 'off', x: g.cx, y: g.mouth - 14, s: 1, turn: 1 });
        gesture = { kind: 'done' };
        lidCameOff('twist');
      }
    } else if (lid.where === 'seated') {
      const done = clamp(gesture.turn + Math.abs(travel) / TWIST_CLOSE);
      lid.turn = done;
      const step = Math.floor(done / 0.2);
      if (step > gesture.step && done < 1) {
        gesture.step = step;
        sound('Tick');
        buzz('Small');
      }
      if (done >= 1) {
        sound('Clip');
        buzz('Pop');
        lidWentOn();
        gesture = { kind: 'done' };
      }
    }
  }

  function lidUp(cancelled) {
    const mine = jar();
    const { lid } = mine;
    if (lid.where === 'held') {
      const near = !cancelled && gesture.away && Math.hypot(gesture.to.x - g.cx, gesture.to.y - g.mouth) < SNAP_ON + 24;
      if (near && ways.lid === 'pull') {
        sound('Clink');
        buzz('Pop');
        lidWentOn();
      } else if (near) seat();
      else {
        lid.where = 'off';
        sound('Tick');
      }
      return;
    }
    if (ways.lid === 'pull' && lid.lift > 0) sound('Tick'); // it didn't come: back down it drops
    lid.lift = 0;
    if (lid.where === 'on' && !gesture.broke) lid.turn = 1; // the seal held: back it creeps
  }

  function moveLid(dt) {
    for (const [id, mine] of jars) {
      const { lid } = mine;
      if (lid.where === 'off') {
        const rate = still() ? 1000 : 11;
        lid.x = toward(lid.x, g.rest.x, rate, dt);
        lid.y = toward(lid.y, g.rest.y, rate, dt);
        lid.s = toward(lid.s, 0.62, rate, dt);
      } else if (lid.where === 'held' && id === picked && gesture && gesture.to) {
        // A little behind the finger: it has some weight.
        const rate = still() ? 1000 : 22;
        lid.x = toward(lid.x, gesture.to.x, rate, dt);
        lid.y = toward(lid.y, gesture.to.y, rate, dt);
        lid.s = toward(lid.s, 1, rate, dt);
      }
    }
  }

  // ---------- Squeezing ----------

  // The bud you've taken out, in its own little space: 0,0 is the middle and
  // 1 is its radius. Small pointed calyces, orange hairs, frost and leaf tips.
  function makeBud() {
    const random = scatter(picked * 97 + 5);
    const spread = () => {
      const y = -0.96 + random() * 1.84;
      const half = 0.78 * Math.sqrt(Math.max(0, 1 - ((y - 0.16) / 1.14) ** 2));
      return { x: (random() * 2 - 1) * half, y };
    };
    const calyces = [];
    for (let i = 0; i < 100; i += 1) {
      const p = spread();
      calyces.push({ ...p, r: 0.11 + random() * 0.06, rot: Math.atan2(p.x, 0.75) + (random() - 0.5) * 0.7, tone: Math.floor(random() * 3), gone: false });
    }
    calyces.sort((a, b) => a.y - b.y);
    const hairs = Array.from({ length: 55 }, () => ({ ...spread(), turn: (random() - 0.5) * 3.4, long: 0.1 + random() * 0.12, colour: random() < 0.7 ? '#d08a4a' : '#e0a866' }));
    const frost = Array.from({ length: 90 }, () => ({ ...spread(), r: 0.6 + random() * 1.1 }));
    const leaves = Array.from({ length: 7 }, (_, i) => ({ angle: -Math.PI / 2 + (i - 3) * 0.78 + (random() - 0.5) * 0.35, far: 0.98 + random() * 0.24 }));
    return { calyces, hairs, frost, leaves };
  }

  function takeOut() {
    const sign = jarView().sign;
    hand = { jar: picked, sign, bud: makeBud(), out: 0, q: 0, v: 0, input: 0, peak: 0, rest: 0, hold: 0, idle: 0, back: false, ids: [], d0: 0, axis: 0, hits: 0, said: false, touched: false, lone: 0 };
    smellDrifts('');
    say('');
    sound('Rustle');
    buzz('Small');
  }

  const squeezeCentre = () => ({ x: g.cx, y: g.mouth + g.jh * 0.46, r: g.jw * 0.42 });

  function shed(count) {
    const c = squeezeCentre();
    for (let i = 0; i < count; i += 1) {
      const side = Math.random() < 0.5 ? -1 : 1;
      const x = c.x + side * c.r * (0.25 + Math.random() * 0.45);
      const y = c.y + (Math.random() - 0.35) * c.r;
      const floor = g.bottom + 5 + Math.random() * 9;
      crumbs.push({ x, y: still() ? floor : y, vx: still() ? 0 : side * (20 + Math.random() * 110), vy: still() ? 0 : -40 - Math.random() * 140, floor, r: 1.6 + Math.random() * 2.6, rot: Math.random() * TAU, tone: i % 3, age: 0 });
    }
    // And bits come off the bud itself, from the outside in.
    let off = 3;
    for (const c2 of hand.bud.calyces) {
      if (off <= 0) break;
      if (!c2.gone && Math.random() < 0.3) {
        c2.gone = true;
        off -= 1;
      }
    }
    if (crumbs.length > 90) crumbs.splice(0, crumbs.length - 90);
  }

  // What the fingers are asking for, 0 to 1.
  function squeezeInput(dt) {
    const fingers = hand.ids.map((id) => pointers.get(id)).filter(Boolean);
    if (ways.squeeze === 'hold') {
      if (!fingers.length) {
        hand.hold = 0;
        return 0;
      }
      hand.hold += dt;
      return clamp(hand.hold / HOLD_FULL);
    }
    if (fingers.length < 2) {
      hand.d0 = 0;
      // One finger dragging about: say what's missing.
      if (fingers.length === 1 && Math.hypot(fingers[0].x - fingers[0].x0, fingers[0].y - fingers[0].y0) > 24 && !hand.lone) {
        hand.lone = 1;
        say('Use two fingers, one each side.');
      }
      return 0;
    }
    const [a, b] = fingers;
    const d = Math.hypot(b.x - a.x, b.y - a.y);
    let axis = Math.atan2(b.y - a.y, b.x - a.x);
    if (axis > Math.PI / 2) axis -= Math.PI;
    if (axis < -Math.PI / 2) axis += Math.PI;
    if (!hand.d0) {
      hand.d0 = d;
      hand.axis = axis;
    }
    let turn = axis - hand.axis;
    if (turn > Math.PI / 2) turn -= Math.PI;
    if (turn < -Math.PI / 2) turn += Math.PI;
    hand.axis += turn * Math.min(1, dt * 14);
    return clamp((hand.d0 - d) / Math.max(44, hand.d0 * 0.55));
  }

  function squeeze(dt) {
    if (!hand) return;
    hand.out = clamp(hand.out + (hand.back ? -1 : 1) * dt * (still() ? 30 : 6.5));
    if (hand.back && hand.out <= 0) {
      hand = null;
      help();
      return;
    }
    const was = hand.input;
    const input = hand.back ? 0 : squeezeInput(dt);
    hand.input = input;
    const pressing = input > 0.02;
    if (pressing) {
      hand.idle = 0;
      hand.said = false;
      hand.touched = true;
    } else hand.idle += dt;
    if (!hand.ids.length) hand.hits = 0;

    // Each sign answers in its own way: what it sounds like, and when.
    const crossed = (mark) => was < mark && input >= mark;
    if (hand.sign === 'crisp') {
      [[0.22, 'Crackle', 'Small', 7], [0.5, 'Crackle', 'Small', 9], [0.8, 'Crumble', 'Pop', 14]].forEach(([mark, noise, shake, bits], i) => {
        if (!crossed(mark) || hand.hits > i) return;
        hand.hits = i + 1;
        sound(noise);
        buzz(shake);
        shed(bits);
        hand.q += 0.035; // it gives way all at once, then holds again
      });
    } else if (hand.sign === 'soft') {
      if (crossed(0.12)) {
        sound('Rustle', 250);
        buzz('Soft', 150);
      }
      if (crossed(0.85)) buzz('Soft', 150);
    } else {
      if (crossed(0.12)) {
        sound('Squish', 180);
        buzz('Soft', 150);
      }
      if (crossed(0.7)) {
        sound('Squish', 180);
        buzz('Soft', 150);
      }
    }

    if (hand.sign === 'crisp') {
      if (pressing) {
        hand.v = 0;
        hand.q = toward(hand.q, 0.27 * input ** 0.55 + hand.hits * 0.022, 28, dt);
      } else {
        // Springs straight back, with a quiver.
        const [k, c] = still() ? [260, 32] : [330, 13];
        for (let i = 0; i < 3; i += 1) {
          hand.v += (-k * hand.q - c * hand.v) * (dt / 3);
          hand.q += hand.v * (dt / 3);
        }
      }
    } else if (hand.sign === 'soft') {
      const want = 0.56 * ease(input);
      if (pressing && want >= hand.q) hand.q = toward(hand.q, want, 11, dt);
      else hand.q = toward(hand.q, want, pressing ? 2.4 : 1.35, dt); // comes back slowly
    } else {
      const want = 0.72 * input ** 0.8;
      if (pressing) hand.q = want > hand.q ? toward(hand.q, want, 24, dt) : toward(hand.q, Math.max(want, hand.peak * 0.82), 3, dt);
      else hand.q = toward(hand.q, hand.peak * 0.8, 2.5, dt); // and stays that way
    }
    hand.peak = Math.max(hand.peak, hand.q);
    hand.rest = hand.sign === 'fog' ? hand.peak * 0.8 : 0;

    if (!pressing && hand.touched && !hand.said && !hand.ids.length && hand.peak > 0.12) {
      hand.said = true;
      say(FEEL[hand.sign], 3200);
      if (hand.sign === 'soft') sound('Tick');
    }
    if (!hand.ids.length && !hand.back && hand.idle > (hand.touched ? LINGER : 5)) hand.back = true;
  }

  // ---------- Fingers ----------

  const pointers = new Map();

  function point(event) {
    const box = canvas.getBoundingClientRect();
    return { x: event.clientX - box.left, y: event.clientY - box.top };
  }

  function nag(text) {
    say(text, 1800);
    jar().wiggle = still() ? 0 : 1;
    sound('Clink', 200);
    buzz('Small', 200);
  }

  const onTray = (p) => p.y > g.trayY - Math.max(52, g.br * 3.2) && Math.abs(p.x - g.cx) < g.tw / 2 + 24;
  const onJar = (p) => Math.abs(p.x - g.cx) < g.jw * 0.82 && p.y > g.mouth - 14 && p.y < g.bottom + 14;

  function down(event) {
    if (!view || !g || event.button > 0) return;
    event.preventDefault();
    const p = point(event);
    const finger = { x: p.x, y: p.y, x0: p.x, y0: p.y, t: event.timeStamp };
    pointers.set(event.pointerId, finger);
    try { canvas.setPointerCapture(event.pointerId); } catch (error) { /* gone already */ }

    // A second finger joins a squeeze. Nothing else takes two.
    if (hand && !hand.back && gesture && gesture.kind === 'squeeze') {
      if (hand.ids.length < 2 && ways.squeeze === 'pinch') {
        hand.ids.push(event.pointerId);
        hand.d0 = 0;
        buzz('Small', 120);
      }
      return;
    }
    if (gesture) return;

    const mine = jar();
    const { where } = mine.lid;
    if (hand) {
      if (onJar(p) || (Math.abs(p.x - g.cx) < g.W * 0.45 && p.y > g.mouth - 20 && p.y < g.bottom + 30)) {
        hand.back = false;
        hand.ids.push(event.pointerId);
        hand.d0 = 0;
        hand.lone = 0;
        gesture = { kind: 'squeeze' };
        return;
      }
      hand.back = true; // a touch anywhere else puts it back
    }
    if (onLid(p)) {
      lidDown(p);
      gesture.id = event.pointerId;
      help();
      return;
    }
    const capped = where === 'on' || where === 'seated';
    if (onTray(p)) {
      if (capped) { nag('The lid’s on. Open it first.'); return; }
      if (trayGrams < 0.05) { nag('The tray is empty.'); return; }
      if (room() < 0.05) { nag(jarView().grams < holds(jarView()) - 0.05 ? DONE_WORDS : FULL_WORDS); return; }
      say('');
      if (ways.fill === 'tip') {
        gesture = { kind: 'tip', id: event.pointerId, y: p.y, rattled: false };
        pourWait = 0;
        sound('Rustle');
        buzz('Soft');
      } else {
        const count = Math.min(2, budsFor(Math.min(trayLeft(), room())));
        if (!count) return;
        held = Array.from({ length: count }, (_, i) => newBud(p.x + (i - 0.5) * g.br, g.trayY - 24));
        gesture = { kind: 'flick', id: event.pointerId, samples: [{ t: event.timeStamp, ...p }] };
        sound('Rustle');
        buzz('Soft');
      }
      return;
    }
    if (onJar(p)) {
      if (capped) { nag('The lid’s on.'); return; }
      if (where !== 'off') return;
      if (!mine.buds.length) { nag('Nothing in it yet.'); return; }
      takeOut();
      hand.ids.push(event.pointerId);
      gesture = { kind: 'squeeze' };
      help();
    }
  }

  function move(event) {
    const finger = pointers.get(event.pointerId);
    if (!finger) return;
    const p = point(event);
    finger.x = p.x;
    finger.y = p.y;
    if (!gesture) return;
    if (gesture.kind === 'lid' && gesture.id === event.pointerId) {
      const { id } = gesture;
      lidMove(p);
      if (gesture) gesture.id = id;
      help();
      drawShelf();
    } else if (gesture.kind === 'tip' && gesture.id === event.pointerId) {
      tip.want = clamp((gesture.y - p.y) / TIP_TRAVEL);
    } else if (gesture.kind === 'flick' && gesture.id === event.pointerId) {
      gesture.samples.push({ t: event.timeStamp, ...p });
      if (gesture.samples.length > 12) gesture.samples.shift();
    }
  }

  function end(event, cancelled) {
    if (!pointers.has(event.pointerId)) return;
    const squeezing = hand && gesture && gesture.kind === 'squeeze';
    if (squeezing) {
      hand.ids = hand.ids.filter((id) => id !== event.pointerId);
      hand.d0 = 0;
      pointers.delete(event.pointerId);
      if (!hand.ids.length) gesture = null;
      return;
    }
    if (gesture && gesture.id === event.pointerId) {
      if (gesture.kind === 'lid') lidUp(cancelled);
      else if (gesture.kind === 'tip') {
        tip.want = 0;
        if (tip.p > 0.25) sound('Settle');
      } else if (gesture.kind === 'flick') {
        if (cancelled) held = [];
        else flickAway(event);
      }
      gesture = null;
    }
    pointers.delete(event.pointerId);
    help();
    drawShelf();
  }

  // Lets go of everything: for a way changing, a jar changing and leaving the screen.
  function drop() {
    if (gesture && gesture.kind === 'lid') lidUp(true);
    gesture = null;
    pointers.clear();
    held = [];
    tip = { p: 0, v: 0, want: 0 };
    if (hand) {
      hand = null;
      say('');
    }
  }

  canvas.addEventListener('pointerdown', down);
  canvas.addEventListener('pointermove', move);
  canvas.addEventListener('pointerup', (event) => end(event, false));
  canvas.addEventListener('pointercancel', (event) => end(event, true));
  canvas.addEventListener('lostpointercapture', (event) => end(event, true));
  canvas.addEventListener('contextmenu', (event) => event.preventDefault());

  root.addEventListener('click', (event) => {
    const button = event.target.closest('[data-jar]');
    if (!button || !view) return;
    const id = Number(button.dataset.jar);
    if (id === picked) return;
    drop();
    picked = id;
    flying = [];
    crumbs = [];
    say('');
    smellDrifts('');
    const mine = jar();
    mine.fog = jarView().fog;
    thump(mine, 1.4);
    sound('Clink');
    buzz('Small');
    drawShelf();
    help();
  });

  // ---------- Each frame ----------

  function step(dt) {
    // The tray swings after the finger. A full one is slower to move.
    const k = 210 - 90 * clamp(trayGrams / 12);
    const c = 2 * Math.sqrt(k) * (still() ? 1 : 0.72);
    for (let i = 0; i < 3; i += 1) {
      tip.v += ((tip.want - tip.p) * k - tip.v * c) * (dt / 3);
      tip.p += tip.v * (dt / 3);
    }
    if (gesture && gesture.kind === 'tip' && tip.p > 0.3 && !gesture.rattled) {
      gesture.rattled = true;
      sound('Rustle');
    }
    pour(dt);
    fly(dt);
    held.forEach((b, i) => {
      const finger = gesture && pointers.get(gesture.id);
      if (!finger) return;
      const rate = still() ? 1000 : 26 - i * 8;
      b.x = toward(b.x, finger.x + (i - 0.5) * g.br * 1.2, rate, dt);
      b.y = toward(b.y, finger.y - 30 - i * 5, rate, dt);
      b.rot += (finger.x - b.x) * 0.004;
    });
    for (const [id, other] of jars) {
      settle(other, dt);
      for (let i = 0; i < 3; i += 1) {
        other.bob.v += (-other.bob.y * 420 - other.bob.v * 17) * (dt / 3);
        other.bob.y += other.bob.v * (dt / 3);
      }
      other.wiggle = Math.max(0, other.wiggle - dt * 2.6);
      const v = jarView(id);
      const fog = v.lidOff ? 0 : v.fog;
      other.fog = toward(other.fog, fog, fog > other.fog ? 1.6 : 3.2, dt);
    }
    moveLid(dt);
    squeeze(dt);
    for (const c2 of crumbs) {
      c2.age += dt;
      if (c2.y < c2.floor) {
        c2.vy += GRAVITY * 0.55 * dt;
        c2.x += c2.vx * dt;
        c2.y = Math.min(c2.floor, c2.y + c2.vy * dt);
        c2.rot += c2.vx * dt * 0.08;
      }
    }
    crumbs = crumbs.filter((c2) => c2.age < 7);
  }

  // ---------- Drawing ----------

  function stamp(b, x = b.x, y = b.y, scale = 1) {
    const sprite = sprites[b.look];
    ctx.save();
    ctx.translate(x, y);
    ctx.rotate(b.rot);
    const size = sprite.size * scale;
    ctx.drawImage(sprite.canvas, -size / 2, -size / 2, size, size);
    ctx.restore();
  }

  function glassPath() {
    const { cx, mouth, bottom, neck, half, shoulder } = g;
    ctx.beginPath();
    ctx.moveTo(cx - neck, mouth);
    ctx.lineTo(cx - neck, mouth + shoulder * 0.5);
    ctx.quadraticCurveTo(cx - half, mouth + shoulder * 0.7, cx - half, mouth + shoulder * 1.6);
    ctx.lineTo(cx - half, bottom - 18);
    ctx.quadraticCurveTo(cx - half, bottom, cx - half + 18, bottom);
    ctx.lineTo(cx + half - 18, bottom);
    ctx.quadraticCurveTo(cx + half, bottom, cx + half, bottom - 18);
    ctx.lineTo(cx + half, mouth + shoulder * 1.6);
    ctx.quadraticCurveTo(cx + half, mouth + shoulder * 0.7, cx + neck, mouth + shoulder * 0.5);
    ctx.lineTo(cx + neck, mouth);
  }

  function drawFog(amount) {
    const fog = misted(amount);
    if (fog < 0.01) return;
    const { cx, mouth, bottom, half, jh } = g;
    ctx.save();
    glassPath();
    ctx.clip();
    const milk = ctx.createLinearGradient(0, mouth, 0, bottom);
    milk.addColorStop(0, `rgba(214,228,240,${0.62 * fog})`);
    milk.addColorStop(0.55, `rgba(214,228,240,${0.42 * fog})`);
    milk.addColorStop(1, `rgba(214,228,240,${0.56 * fog})`);
    ctx.fillStyle = milk;
    ctx.fillRect(cx - half, mouth, half * 2, bottom - mouth);
    const random = scatter(picked * 31 + 2);
    const time = still() ? 0 : performance.now() / 1000;
    for (let i = 0; i < 70; i += 1) {
      const x = cx + (random() - 0.5) * half * 1.86;
      let y = mouth + 8 + random() * (jh - 18);
      const r = 1.1 + random() * random() * 3.6;
      const runs = i % 14 === 0;
      if (runs) {
        const fall = (time * (9 + random() * 8) + random() * 200) % (bottom - y);
        ctx.strokeStyle = `rgba(20,26,32,${0.28 * fog})`; // the clear track it leaves
        ctx.lineWidth = 2;
        ctx.beginPath();
        ctx.moveTo(x, y);
        ctx.lineTo(x, y + fall);
        ctx.stroke();
        y += fall;
      }
      dot(ctx, x, y, r, r * (runs ? 1.45 : 1.08), 0, `rgba(188,212,232,${0.75 * fog})`, `rgba(70,96,120,${0.55 * fog})`, 0.7);
      dot(ctx, x - r * 0.3, y - r * 0.35, r * 0.32, r * 0.32, 0, `rgba(255,255,255,${0.95 * fog})`);
    }
    ctx.restore();
  }

  function drawJar(mine) {
    const { cx, mouth, bottom, neck, half, jw, jh, br } = g;
    const shake = mine.wiggle ? Math.sin(performance.now() / 22) * 4 * mine.wiggle : 0;
    // Its shadow tightens as it sits down.
    dot(ctx, cx, bottom + 9, half * (1.05 + mine.bob.y * 0.004), 9, 0, 'rgba(0,0,0,0.4)');
    ctx.save();
    ctx.translate(shake, mine.bob.y);
    glassPath();
    ctx.fillStyle = 'rgba(159,176,189,0.16)';
    ctx.fill();
    // The buds round the back of the jar: the same heap, shifted and dimmed, for depth.
    ctx.save();
    glassPath();
    ctx.clip();
    ctx.globalAlpha = 0.42 * clamp((mine.buds.length - 3) / 6); // one or two loose buds have nothing behind
    for (const b of mine.buds) stamp(b, b.x - ((b.x - cx) / half) * br, b.y - br * 0.55, 0.92);
    ctx.restore();
    for (const b of mine.buds) stamp(b);
    drawFog(mine.fog);
    glassPath();
    ctx.strokeStyle = '#b5c4cf';
    ctx.lineWidth = 3;
    ctx.stroke();
    ctx.lineCap = 'round';
    ctx.strokeStyle = 'rgba(255,255,255,0.3)';
    ctx.lineWidth = Math.max(4, jw * 0.035);
    ctx.beginPath();
    ctx.moveTo(cx - half + 10, mouth + jh * 0.24);
    ctx.lineTo(cx - half + 10, bottom - 22);
    ctx.stroke();
    ctx.strokeStyle = '#b5c4cf';
    ctx.lineWidth = 2;
    for (const y of [mouth + 3, mouth + 9]) {
      ctx.beginPath();
      ctx.moveTo(cx - neck - 3, y + 2);
      ctx.lineTo(cx + neck + 3, y - 2);
      ctx.stroke();
    }
    dot(ctx, cx, mouth, neck + 2, Math.max(4, br * 0.3), 0, 'rgba(0,0,0,0)', '#dbe6ee', 2);
    ctx.restore();
  }

  function drawLid(mine) {
    const { lid } = mine;
    const spot = lidSpot(mine);
    const lw = lidWidth();
    const shake = mine.wiggle && lid.where === 'on' ? Math.sin(performance.now() / 22) * 6 * mine.wiggle : 0;
    ctx.save();
    ctx.translate(spot.x + shake, spot.y);
    ctx.scale(spot.s, spot.s);
    if (lid.where === 'off') ctx.rotate(0.22);
    const loose = lid.where === 'on' || lid.where === 'seated' ? 1 - lid.turn : 0;
    if (loose) ctx.rotate(Math.sin(loose * 9) * 0.035);
    if (lid.where === 'held' || lid.where === 'off') dot(ctx, 0, 10, lw * 0.42, 6, 0, 'rgba(0,0,0,0.3)');
    roundBox(ctx, -lw / 2, -20, lw, 22, 5);
    ctx.fillStyle = '#7b828c';
    ctx.fill();
    ctx.strokeStyle = '#a5adb8';
    ctx.lineWidth = 1.5;
    ctx.stroke();
    // Ridges that go round as you twist.
    const phase = loose * lid.dir * 4.2;
    ctx.lineWidth = 2;
    for (let i = 0; i < 24; i += 1) {
      const a = (i / 24) * TAU + phase;
      if (Math.cos(a) <= 0.05) continue;
      const x = Math.sin(a) * (lw / 2 - 4);
      ctx.strokeStyle = i % 8 === 0 ? '#eef2f6' : `rgba(210,218,228,${0.25 + 0.5 * Math.cos(a)})`;
      ctx.beginPath();
      ctx.moveTo(x, -16);
      ctx.lineTo(x, -2);
      ctx.stroke();
    }
    roundBox(ctx, -lw / 2 + 5, -29, lw - 10, 11, 4);
    ctx.fillStyle = '#e7dfc9';
    ctx.fill();
    ctx.strokeStyle = '#b9b19c';
    ctx.lineWidth = 1.5;
    ctx.stroke();
    ctx.setLineDash([5, 3]);
    ctx.strokeStyle = '#6b6456';
    ctx.beginPath();
    ctx.moveTo(-lw * 0.28, -23.5);
    ctx.lineTo(lw * 0.28, -23.5);
    ctx.stroke();
    ctx.setLineDash([]);
    ctx.restore();
    // Arrows on a lid that's waiting to be twisted or pulled.
    if (lid.where === 'on' && lid.turn >= 1 && !gesture && !lid.lift) drawHint(spot.x, spot.y - 40);
    if (lid.where === 'seated' && !gesture) drawHint(spot.x, spot.y - 40);
  }

  function drawHint(x, y) {
    ctx.strokeStyle = 'rgba(242,177,52,0.85)';
    ctx.lineWidth = 2.5;
    ctx.lineCap = 'round';
    ctx.lineJoin = 'round';
    ctx.beginPath();
    if (ways.lid === 'twist') {
      ctx.moveTo(x - 26, y + 4);
      ctx.quadraticCurveTo(x, y - 6, x + 26, y + 4);
      ctx.moveTo(x - 17, y - 5);
      ctx.lineTo(x - 26, y + 4);
      ctx.lineTo(x - 14, y + 6);
      ctx.moveTo(x + 17, y - 5);
      ctx.lineTo(x + 26, y + 4);
      ctx.lineTo(x + 14, y + 6);
    } else {
      ctx.moveTo(x, y + 8);
      ctx.lineTo(x, y - 12);
      ctx.moveTo(x - 8, y - 3);
      ctx.lineTo(x, y - 12);
      ctx.lineTo(x + 8, y - 3);
    }
    ctx.stroke();
  }

  function drawTray() {
    const pose = trayPose();
    const w = g.tw / 2;
    dot(ctx, g.cx, g.trayY + 14, w * (1 - 0.45 * clamp(tip.p)), 8, 0, `rgba(0,0,0,${0.4 - 0.2 * clamp(tip.p)})`);
    ctx.save();
    ctx.translate(pose.x, pose.y);
    ctx.rotate(pose.angle);
    ctx.beginPath();
    ctx.moveTo(-w + 8, -14);
    ctx.lineTo(w - 8, -14);
    ctx.lineTo(w + 6, 10);
    ctx.lineTo(-w - 6, 10);
    ctx.closePath();
    ctx.fillStyle = '#59616c';
    ctx.fill();
    ctx.strokeStyle = '#8a94a1';
    ctx.lineWidth = 2;
    ctx.stroke();
    roundBox(ctx, -w + 6, -11, g.tw - 12, 14, 4);
    ctx.fillStyle = '#3b4149';
    ctx.fill();
    const out = flying.length + held.length;
    const count = Math.max(0, budsFor(trayGrams) - out);
    const slide = clamp(tip.p) ** 2;
    for (let i = 0; i < count; i += 1) {
      const slot = traySlot(i);
      // Tipped, the heap slides down to the lip.
      const x = mix(slot.x, w - 14 - (w - slot.x) * 0.62, slide);
      stamp(slot, x, slot.y, 0.74);
    }
    ctx.beginPath();
    ctx.moveTo(-w - 4, 4);
    ctx.lineTo(w + 4, 4);
    ctx.strokeStyle = '#8a94a1';
    ctx.lineWidth = 3;
    ctx.stroke();
    ctx.restore();
    if (tip.p < 0.05 && !gesture && jar() && jar().lid.where === 'off' && !hand && trayGrams > 0.05 && room() > 0.05) {
      drawArrowUp(g.cx + g.tw / 2 + 16 > g.W - 10 ? g.W - 16 : g.cx + g.tw / 2 + 16, g.trayY - 12);
    }
  }

  function drawArrowUp(x, y) {
    ctx.strokeStyle = 'rgba(242,177,52,0.85)';
    ctx.lineWidth = 2.5;
    ctx.lineCap = 'round';
    ctx.lineJoin = 'round';
    ctx.beginPath();
    ctx.moveTo(x, y + 14);
    ctx.lineTo(x, y - 10);
    ctx.moveTo(x - 7, y - 2);
    ctx.lineTo(x, y - 10);
    ctx.lineTo(x + 7, y - 2);
    ctx.stroke();
  }

  // Where a point of the bud ends up when it's squeezed: dented most where the
  // fingers are, and bulging the other way.
  function warp(x, y, q, r) {
    const c = Math.cos(hand.axis);
    const s = Math.sin(hand.axis);
    const along = x * c + y * s;
    const across = -x * s + y * c;
    const u = along * (1 - q * (0.3 + 0.48 * Math.exp(-(across * across) / 0.22)));
    const v = across * (1 + 0.24 * q);
    return [(u * c - v * s) * r, (u * s + v * c) * r];
  }

  function squashed(x, y, q, rot, paint) {
    ctx.save();
    ctx.translate(x, y);
    ctx.rotate(hand.axis);
    ctx.scale(1 - 0.42 * q, 1 + 0.12 * q);
    ctx.rotate(rot - hand.axis);
    paint();
    ctx.restore();
  }

  function outline(q, r, grow) {
    ctx.beginPath();
    for (let i = 0; i <= 36; i += 1) {
      const a = (i / 36) * TAU;
      const [x, y] = warp(Math.cos(a) * 0.68 * grow * (1 + 0.14 * Math.sin(a)), 0.1 + Math.sin(a) * 0.9 * grow, q, r);
      if (i) ctx.lineTo(x, y);
      else ctx.moveTo(x, y);
    }
    ctx.closePath();
  }

  function drawBud(r, q, wet) {
    const { calyces, hairs, frost, leaves } = hand.bud;
    ctx.lineCap = 'round';
    // The stem it was picked by.
    ctx.strokeStyle = '#6d8a52';
    ctx.lineWidth = r * 0.13;
    ctx.beginPath();
    ctx.moveTo(...warp(0, 0.7, q, r));
    ctx.lineTo(...warp(0.08, 1.2, q, r));
    ctx.stroke();
    for (const leaf of leaves) {
      const tip = warp(Math.cos(leaf.angle) * leaf.far * 0.9, 0.1 + Math.sin(leaf.angle) * leaf.far * 1.08, q, r);
      const base = warp(Math.cos(leaf.angle) * 0.3, 0.1 + Math.sin(leaf.angle) * 0.35, q, r);
      const nx = (tip[1] - base[1]) * 0.2;
      const ny = (base[0] - tip[0]) * 0.2;
      const mx = (tip[0] + base[0]) / 2;
      const my = (tip[1] + base[1]) / 2;
      ctx.beginPath();
      ctx.moveTo(...base);
      ctx.quadraticCurveTo(mx + nx, my + ny, ...tip);
      ctx.quadraticCurveTo(mx - nx, my - ny, ...base);
      ctx.fillStyle = '#4f6c3c';
      ctx.fill();
    }
    outline(q, r, 1);
    ctx.fillStyle = '#4d6639';
    ctx.fill();
    for (const leaf of calyces) {
      if (leaf.gone) continue;
      const [x, y] = warp(leaf.x, leaf.y, q, r);
      const w = leaf.r * r;
      squashed(x, y, q, leaf.rot, () => {
        ctx.beginPath();
        ctx.moveTo(0, -w * 1.45);
        ctx.quadraticCurveTo(w * 1.3, -w * 0.2, 0, w);
        ctx.quadraticCurveTo(-w * 1.3, -w * 0.2, 0, -w * 1.45);
        ctx.fillStyle = TONES[leaf.tone];
        ctx.fill();
        ctx.lineWidth = 1.1;
        ctx.strokeStyle = '#3f5734';
        ctx.stroke();
        dot(ctx, -w * 0.22, -w * 0.3, w * 0.2, w * 0.42, -0.2, `rgba(255,255,255,${0.1 + 0.28 * wet})`);
      });
    }
    ctx.lineWidth = 1.6;
    for (const hair of hairs) {
      const [x, y] = warp(hair.x, hair.y, q, r);
      const far = hair.long * r;
      ctx.strokeStyle = hair.colour;
      ctx.beginPath();
      ctx.moveTo(x, y);
      ctx.quadraticCurveTo(x + Math.sin(hair.turn) * far * 0.9, y - Math.cos(hair.turn) * far * 0.3, x + Math.sin(hair.turn * 0.5) * far, y - Math.cos(hair.turn * 0.5) * far);
      ctx.stroke();
    }
    ctx.fillStyle = 'rgba(240,246,236,0.62)';
    for (const speck of frost) {
      const [x, y] = warp(speck.x, speck.y, q, r);
      ctx.fillRect(x, y, speck.r, speck.r);
    }
    if (wet) {
      outline(q, r, 0.96);
      ctx.fillStyle = `rgba(14,30,14,${0.24 * wet})`;
      ctx.fill();
    }
  }

  function drawHand() {
    if (!hand) return;
    const c = squeezeCentre();
    const t = ease(hand.out);
    ctx.fillStyle = `rgba(10,11,13,${0.66 * t})`;
    ctx.fillRect(0, 0, g.W, g.bottom + 2);
    const x = mix(g.cx, c.x, t);
    const y = mix(g.bottom - g.br * 3, c.y, t);
    const r = mix(g.br * 1.2, c.r, t);
    const q = hand.q;
    ctx.save();
    ctx.translate(x, y);
    drawBud(r, q, hand.sign === 'fog' ? clamp(q * 2.2) : 0);
    // Your finger and thumb. They stop where the bud stops them.
    if (hand.out > 0.6) {
      const pads = hand.ids.length || hand.q > 0.04;
      const gap = r * 0.76 * (1 - 0.78 * q) + 15 + (pads ? 0 : 16);
      ctx.rotate(hand.axis);
      for (const side of [-1, 1]) {
        roundBox(ctx, side * gap - 13, -28, 26, 60, 13);
        ctx.fillStyle = pads ? 'rgba(238,231,216,0.86)' : 'rgba(238,231,216,0.2)';
        ctx.fill();
        ctx.strokeStyle = pads ? '#f2b134' : 'rgba(242,177,52,0.6)';
        ctx.lineWidth = 2;
        ctx.stroke();
      }
    }
    ctx.restore();
  }

  function draw() {
    const mine = jar();
    ctx.setTransform(g.dpr, 0, 0, g.dpr, 0, 0);
    ctx.clearRect(0, 0, g.W, g.H);
    // The bench.
    ctx.fillStyle = '#1a1d22';
    ctx.fillRect(0, g.bottom + 2, g.W, g.H - g.bottom - 2);
    ctx.fillStyle = '#464c56';
    ctx.fillRect(0, g.bottom + 2, g.W, 3);
    // A tipped tray goes in front of the jar's neck, a flat one sits on the bench.
    if (tip.p <= 0.12) drawTray();
    drawJar(mine);
    if (tip.p > 0.12) drawTray();
    drawLid(mine);
    for (const b of flying) stamp(b);
    drawHand();
    for (const b of held) stamp(b, b.x, b.y, 1.08);
    for (const c of crumbs) {
      ctx.globalAlpha = clamp((7 - c.age) / 1.5);
      dot(ctx, c.x, c.y, c.r, c.r * 0.65, c.rot, c.tone === 0 ? '#c9a86a' : TONES[c.tone], '#3f5734', 0.6);
    }
    ctx.globalAlpha = 1;
  }

  function loop(now) {
    frame = requestAnimationFrame(loop);
    const dt = clamp((now - last) / 1000, 0.001, 0.034);
    last = now;
    if (!view || !g) return;
    step(dt);
    draw();
  }

  // ---------- For the page ----------

  function resized() {
    if (!view || !measure()) return;
    drop();
    flying = [];
    crumbs = [];
    jars = new Map();
    sync();
    drawShelf();
    help();
    draw();
    if (!frame) { last = performance.now(); frame = requestAnimationFrame(loop); }
  }

  // The page says where Back goes. A page that doesn't, like the try-out, gets no button.
  const backButton = root.querySelector('[data-act="back"]');
  backButton.addEventListener('click', () => game.back());

  return {
    el: root,
    region: 'full',
    opened(ui) {
      view = ui.view;
      backButton.hidden = !game.back;
      // Set up first: a bench that isn't on the screen yet can't be measured, and calls back when it is.
      if (window.ResizeObserver && !observer) {
        observer = new ResizeObserver(resized);
        observer.observe(at('bench'));
      }
      if (measure()) jars = new Map();
      if (!g) return;
      // The jar last stood at stays picked, unless it's full and the tray wants another.
      if (view.tray.grams > 0.05 && jarView() && done(jarView())) pickJar();
      sync();
      for (const [id, mine] of jars) mine.fog = jarView(id).fog;
      say('');
      smellDrifts('');
      drawShelf();
      help();
      draw();
      last = performance.now();
      if (!frame) frame = requestAnimationFrame(loop);
    },
    update(ui) {
      view = ui.view;
      if (!g) return;
      sync();
      drawShelf();
      help();
    },
    // Everything starts over. The chosen ways stay chosen.
    forget() {
      jars = new Map();
      picked = 0;
      flying = [];
      crumbs = [];
      hand = null;
      g = null;
      view = null;
    },
    closed() {
      if (g && view) drop();
      flying = [];
      crumbs = [];
      cancelAnimationFrame(frame);
      frame = 0;
      clearTimeout(feelTimer);
      if (observer) observer.disconnect();
      observer = null;
    },
    use(action, key) {
      if (!VARIANTS[action] || !VARIANTS[action].options.some((o) => o.key === key)) return;
      if (g && view) {
        drop();
        // A lid left half way by one way would puzzle the other.
        for (const [, { lid }] of action === 'lid' ? jars : []) {
          if (lid.where === 'seated') Object.assign(lid, { where: 'off', x: g.cx, y: g.mouth, s: 1, turn: 1 });
          if (lid.where === 'on') Object.assign(lid, { turn: 1, lift: 0 });
        }
      }
      ways[action] = key;
      say('');
      if (g && view) help();
    },
    // For the test: where things are on the page, and what the hands are doing.
    get state() {
      const box = canvas.getBoundingClientRect();
      const on = (x, y) => ({ x: box.left + x, y: box.top + y });
      const mine = g && jar();
      if (!mine) return { picked, ways: { ...ways } };
      const spot = lidSpot(mine);
      const c = squeezeCentre();
      return {
        picked,
        ways: { ...ways },
        still: still(),
        points: {
          lid: on(spot.x, spot.y - 10 * spot.s),
          mouth: on(g.cx, g.mouth),
          jar: on(g.cx, g.mouth + g.jh * 0.62),
          bud: on(c.x, c.y),
          tray: on(g.cx, g.trayY - 8),
        },
        size: { jar: g.jw, bud: c.r },
        buds: mine.buds.length,
        // How far the highest bud sits above the mouth, in buds. Above zero means one is poking out.
        over: mine.buds.length ? (g.mouth - Math.min(...mine.buds.map((b) => b.y))) / g.br : -9,
        flying: flying.length,
        held: held.length,
        settled: mine.sleep > ASLEEP,
        lid: { where: mine.lid.where, turn: mine.lid.turn },
        fog: mine.fog,
        tip: tip.p,
        hand: hand && { sign: hand.sign, q: hand.q, peak: hand.peak, rest: hand.rest, out: hand.out, fingers: hand.ids.length, gone: hand.bud.calyces.filter((x) => x.gone).length },
        crumbs: crumbs.length,
        words: { feel: at('feel').classList.contains('show') ? at('feel').textContent : '', smell: at('smell').textContent, help: at('help').textContent },
        log: log.slice(-200),
      };
    },
    clearLog() { log = []; },
  };
}
