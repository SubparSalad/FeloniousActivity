// The loupe: a big bud, and a glass you move over it with a finger. Under the
// glass are resin heads, each one of three kinds, in the shares the view gives.
// The kinds differ by shape and see-through, not only by colour:
//   clear   a hollow glass bead, the bud shows through it
//   cloudy  a solid, milky ball
//   amber   a flat, dark-rimmed disc with a dimple
// The screen says nothing about ripeness. It draws, and the player judges.
//
// Two ways of holding it:
//   A  you drag the loupe by its handle: it floats past your finger, always sharp
//   B  the glass stays at the top, you slide a ring about the bud below, and the
//      picture only comes into focus while your finger holds still

const ZOOM = 4.4;        // screen pixels for one bud unit, inside the glass
const CELL = 5.6;        // one resin head to each square this wide, in bud units
const FINGER = 22;       // the finger's own radius on the screen
const HANDLE = 30;       // A: from the glass's rim to the finger
const GAIN = 1.2;        // B: how far the ring goes for each pixel you slide
const STILL_PX = 5;      // B: more than this and your hand has moved
const SETTLE_MS = 180;   // B: how long still before it starts to focus
const FOCUS_MS = 550;    // B: and how long the focusing takes

const HELP = {
  A: 'Drag the loupe by its handle.',
  B: 'Slide to aim. Hold still to focus.',
};

// A whole number in, the same scatter out, every time.
function hash(a, b, c, d = 0) {
  let n = Math.imul(a | 0, 374761393) ^ Math.imul(b | 0, 668265263) ^ Math.imul(c | 0, 2246822519) ^ Math.imul(d | 0, 3266489917);
  n = Math.imul(n ^ (n >>> 13), 1274126177);
  n = Math.imul(n ^ (n >>> 16), 2654435761);
  return ((n ^ (n >>> 15)) >>> 0) / 4294967296;
}

// Smooth bumps from -1 to 1, so one side of the bud can be a little ahead.
function noise(seed, x, y) {
  const ix = Math.floor(x);
  const iy = Math.floor(y);
  const ease = (t) => t * t * (3 - 2 * t);
  const fx = ease(x - ix);
  const fy = ease(y - iy);
  const at = (i, j) => hash(seed, i, j, 91) * 2 - 1;
  const top = at(ix, iy) + (at(ix + 1, iy) - at(ix, iy)) * fx;
  const low = at(ix, iy + 1) + (at(ix + 1, iy + 1) - at(ix, iy + 1)) * fx;
  return top + (low - top) * fy;
}

const clamp = (v, lo, hi) => Math.min(hi, Math.max(lo, v));

// How far the bud reaches to each side, `up` it: 0 the bottom row, 1 the top.
const halfWidth = (up, wide) => (34 + 82 * Math.sin(Math.PI * (0.16 + up * 0.76))) * wide;

// A spot kept on the bud, so the glass never looks at nothing.
function keepOnBud(x, y, wide) {
  const cy = clamp(y, 40, 335);
  const reach = halfWidth(clamp((326 - cy) / 278, 0, 1), wide) * 0.75;
  return { x: clamp(x, 150 - reach, 150 + reach), y: cy };
}

// The bud, in its own units: 300 wide, 380 tall. Calyces from the bottom up,
// with a few hairs on each.
export function budShape(seed, budFill = 1) {
  const wide = 0.68 + 0.32 * clamp(budFill, 0, 1);
  const calyces = [];
  const hairs = [];
  const rows = 12;
  for (let row = 0; row < rows; row += 1) {
    const up = row / (rows - 1);
    const y = 326 - up * 278;
    const half = halfWidth(up, wide);
    const count = Math.max(2, Math.round(half / 19) + 1);
    for (let i = 0; i < count; i += 1) {
      const r = (k) => hash(seed, row, i, k);
      const across = count === 1 ? 0 : (i / (count - 1)) * 2 - 1;
      const x = 150 + across * half * 0.8 + (r(1) - 0.5) * 16;
      const cy = y + (r(2) - 0.5) * 16 + Math.abs(across) * 9;
      const size = (20 + r(3) * 9) * (1 - up * 0.2) * (0.85 + 0.15 * wide);
      calyces.push({ x, y: cy, rx: size * 0.78, ry: size, rot: across * 0.7 + (r(4) - 0.5) * 0.5, tone: Math.floor(r(5) * 3), order: r(6) });
      for (let h = 0; h < 2; h += 1) {
        const s = (k) => hash(seed, row * 40 + i, h, k);
        const angle = -Math.PI / 2 + across * 1.1 + (s(7) - 0.5) * 2.4;
        const length = 12 + s(8) * 16;
        const sx = x + (s(9) - 0.5) * size;
        const sy = cy + (s(10) - 0.5) * size;
        hairs.push({ sx, sy, angle, length, bend: (s(11) - 0.5) * 1.6, turns: s(12) });
      }
    }
  }
  calyces.sort((a, b) => a.order - b.order);
  return { calyces, hairs, wide };
}

function onBud(shape, x, y) {
  for (const c of shape.calyces) {
    const dx = x - c.x;
    const dy = y - c.y;
    if (Math.abs(dx) > c.ry || Math.abs(dy) > c.ry) continue;
    const cos = Math.cos(c.rot);
    const sin = Math.sin(c.rot);
    const u = (dx * cos + dy * sin) / c.rx;
    const v = (-dx * sin + dy * cos) / c.ry;
    if (u * u + v * v <= 1.08) return true;
  }
  return false;
}

// The resin heads within `radius` of a spot. The same seed, spot and shares give
// the same heads. As the shares move on, a head only goes clear, cloudy, amber.
export function headsIn(shape, seed, look, x, y, radius) {
  const clear = clamp(look.clearShare, 0, 1);
  const amber = clamp(look.amberShare, 0, 1);
  const out = [];
  for (let j = Math.floor((y - radius) / CELL); j <= Math.floor((y + radius) / CELL); j += 1) {
    for (let i = Math.floor((x - radius) / CELL); i <= Math.floor((x + radius) / CELL); i += 1) {
      if (hash(seed, i, j, 1) > 0.86) continue; // bare skin
      const hx = (i + 0.5 + (hash(seed, i, j, 2) - 0.5) * 0.6) * CELL;
      const hy = (j + 0.5 + (hash(seed, i, j, 3) - 0.5) * 0.6) * CELL;
      if ((hx - x) ** 2 + (hy - y) ** 2 > radius * radius || !onBud(shape, hx, hy)) continue;
      const n = noise(seed, hx / 80, hy / 80);
      // Nothing moves when every head is the same kind.
      const clearHere = clamp(clear + 0.3 * n * Math.min(clear, 1 - clear), 0, 1);
      const amberHere = clamp(amber - 0.6 * n * Math.min(amber, 1 - amber), 0, 1);
      const r = hash(seed, i, j, 4);
      const kind = r < clearHere ? 'clear' : r >= 1 - amberHere ? 'amber' : 'cloudy';
      out.push({ kind, x: hx, y: hy, size: 0.85 + hash(seed, i, j, 5) * 0.3, lean: (hash(seed, i, j, 6) - 0.5) * 1.4 });
    }
  }
  return out;
}

const TONES = ['#5f8248', '#6d9253', '#55753f'];

function paintBud(ctx, shape, hairShare, hairWidth = 1.3) {
  ctx.lineCap = 'round';
  ctx.strokeStyle = '#4d6238';
  ctx.lineWidth = 13;
  ctx.beginPath();
  ctx.moveTo(150, 376);
  ctx.lineTo(150, 70);
  ctx.stroke();
  // Small leaves poking out at the sides.
  for (const [y, side, size] of [[318, -1, 1], [296, 1, 0.9], [210, -1, 0.8], [178, 1, 0.75], [105, -1, 0.55]]) {
    const x = 150 + side * 66 * shape.wide;
    ctx.fillStyle = '#4f7040';
    ctx.beginPath();
    ctx.moveTo(x, y);
    ctx.quadraticCurveTo(x + side * 40 * size, y - 26 * size, x + side * 76 * size, y - 8 * size);
    ctx.quadraticCurveTo(x + side * 38 * size, y + 14 * size, x, y + 8);
    ctx.fill();
  }
  for (const c of shape.calyces) {
    ctx.fillStyle = TONES[c.tone];
    ctx.strokeStyle = '#35492b';
    ctx.lineWidth = 1.4;
    ctx.beginPath();
    ctx.ellipse(c.x, c.y, c.rx, c.ry, c.rot, 0, Math.PI * 2);
    ctx.fill();
    ctx.stroke();
    ctx.strokeStyle = 'rgba(190,220,150,0.28)';
    ctx.lineWidth = 2.2;
    ctx.beginPath();
    ctx.ellipse(c.x, c.y, c.rx * 0.6, c.ry * 0.68, c.rot, Math.PI * 1.05, Math.PI * 1.6);
    ctx.stroke();
  }
  for (const h of shape.hairs) {
    const turned = h.turns < hairShare;
    const ex = h.sx + Math.cos(h.angle) * h.length;
    const ey = h.sy + Math.sin(h.angle) * h.length;
    const mx = (h.sx + ex) / 2 - Math.sin(h.angle) * h.bend * h.length * 0.5;
    const my = (h.sy + ey) / 2 + Math.cos(h.angle) * h.bend * h.length * 0.5;
    ctx.strokeStyle = turned ? '#cc7a30' : '#e4e2cc';
    ctx.lineWidth = hairWidth;
    ctx.beginPath();
    ctx.moveTo(h.sx, h.sy);
    ctx.quadraticCurveTo(mx, my, ex, ey);
    // A turned hair curls in at the tip.
    if (turned) ctx.quadraticCurveTo(ex + 4, ey - 1, ex + 1, ey + 4);
    ctx.stroke();
  }
}

// From far off the resin is only frost: every kind looks alike.
function paintFrost(ctx, shape, seed) {
  ctx.fillStyle = 'rgba(232,240,226,0.34)';
  for (const head of headsIn(shape, seed, { clearShare: 1, amberShare: 0 }, 150, 190, 230)) {
    if (hash(seed, Math.round(head.x), Math.round(head.y), 7) > 0.45) continue;
    ctx.fillRect(head.x, head.y, 1.3, 1.3);
  }
}

function paintHead(ctx, head) {
  const r = CELL * 0.4 * head.size; // in bud units: the glass scales it up
  const px = 1 / ZOOM;              // one screen pixel
  const circle = (x, y, radius) => { ctx.beginPath(); ctx.arc(x, y, radius, 0, Math.PI * 2); };
  ctx.save();
  ctx.translate(head.x, head.y);
  // The stalk it stands on.
  ctx.strokeStyle = 'rgba(214,230,200,0.6)';
  ctx.lineWidth = 2 * px;
  ctx.beginPath();
  ctx.moveTo(head.lean * r, r * 1.8);
  ctx.lineTo(0, 0);
  ctx.stroke();
  if (head.kind === 'clear') {
    ctx.fillStyle = 'rgba(255,255,255,0.08)';
    ctx.strokeStyle = 'rgba(245,252,255,0.95)';
    ctx.lineWidth = 1.5 * px;
    circle(0, 0, r * 0.9);
    ctx.fill();
    ctx.stroke();
    ctx.fillStyle = '#fff';
    circle(-r * 0.34, -r * 0.34, r * 0.17);
    ctx.fill();
  } else if (head.kind === 'cloudy') {
    ctx.fillStyle = '#e9ece4';
    ctx.strokeStyle = '#a9b3a4';
    ctx.lineWidth = 1.5 * px;
    circle(0, 0, r);
    ctx.fill();
    ctx.stroke();
    ctx.fillStyle = '#fff';
    circle(-r * 0.22, -r * 0.24, r * 0.48);
    ctx.fill();
  } else {
    ctx.rotate(head.lean * 0.4);
    ctx.fillStyle = '#c07d1f';
    ctx.strokeStyle = '#3d2205';
    ctx.lineWidth = 2.5 * px;
    ctx.beginPath();
    ctx.ellipse(0, 0, r * 1.22, r * 0.74, 0, 0, Math.PI * 2);
    ctx.fill();
    ctx.stroke();
    ctx.fillStyle = '#3d2205';
    ctx.beginPath();
    ctx.ellipse(0, 0, r * 0.46, r * 0.22, 0, 0, Math.PI * 2);
    ctx.fill();
  }
  ctx.restore();
}

export function createLoupe(game, { variant = 'A' } = {}) {
  const held = variant === 'B';
  const root = document.createElement('div');
  root.className = `screen loupe loupe-${held ? 'b' : 'a'}`;
  root.innerHTML = `
    <div class="screen-head"><h2>The loupe</h2></div>
    <p class="loupe-help">${HELP[held ? 'B' : 'A']}</p>
    <div class="loupe-stage"><canvas role="img" aria-label="A bud under a magnifying glass"></canvas></div>
    <div class="screen-foot">
      <button type="button" class="btn" data-act="close">Put it down</button>
      <button type="button" class="btn primary" data-act="cut">Cut now</button>
    </div>`;
  const stage = root.querySelector('.loupe-stage');
  const canvas = root.querySelector('canvas');
  const ctx = canvas.getContext('2d');
  const far = document.createElement('canvas');  // the whole bud, painted once
  const soft = document.createElement('canvas'); // B: the glass before it's in focus
  const glassArt = document.createElement('canvas');

  let pot = null;
  let shape = null;
  let farKey = '';
  let size = { w: 0, h: 0, dpr: 1 };
  let layout = null;
  let spot = { x: 150, y: 190 }; // where on the bud the glass looks
  let glass = { x: 0, y: 0 };
  let finger = null;             // where the finger is, or last was
  let pointer = null;            // the finger that's down
  let anchor = null;             // B: where the finger came to rest
  let stillSince = 0;
  let sharp = held ? 0 : 1;
  let side = 1;
  let frame = 0;
  let seen = [];
  let watcher = null;

  function arrange() {
    const { w, h } = size;
    // The bud itself runs from about 20 to 375 of its own units.
    const fitBud = (top, room) => {
      const k = Math.min((w - 12) / 290, room / 355);
      return { k, ox: w / 2 - 150 * k, oy: top + (room - 355 * k) / 2 - 20 * k };
    };
    if (held) {
      const r = Math.floor(Math.min(h * 0.22, w * 0.34, 140));
      return { r, ...fitBud(r * 2 + 14, h - r * 2 - 18) };
    }
    // Never wider than lets it sit beside the finger, on either half of the phone.
    const r = Math.floor(Math.min(84, (w / 2 - HANDLE) / 2));
    return { r, ...fitBud(r * 0.4, h - r * 0.4 - 30) };
  }

  const toStage = (p) => ({ x: layout.ox + p.x * layout.k, y: layout.oy + p.y * layout.k });
  const toBud = (p) => ({ x: (p.x - layout.ox) / layout.k, y: (p.y - layout.oy) / layout.k });

  function place() {
    const { r } = layout;
    const { w, h } = size;
    if (held) {
      glass = { x: w / 2, y: r + 6 };
      return;
    }
    if (!finger) {
      glass = toStage(spot);
      return;
    }
    const reach = r + HANDLE;
    const up = finger.y - reach;
    let x = finger.x;
    let y = Math.min(up, h - r);
    if (up < r) {
      // No room above: swing round to the side, the same distance from the finger.
      y = r;
      const out = Math.sqrt(Math.max(0, reach * reach - (finger.y - y) ** 2));
      const fits = (s) => finger.x + s * out >= r && finger.x + s * out <= w - r;
      if (!fits(side)) side = -side;
      x = finger.x + side * out;
    } else side = finger.x < w / 2 ? 1 : -1;
    glass = { x: clamp(x, r, w - r), y };
    spot = toBud(glass);
  }

  function fit() {
    const box = stage.getBoundingClientRect();
    const dpr = Math.min(3, window.devicePixelRatio || 1);
    if (!box.width || !box.height) return;
    size = { w: box.width, h: box.height, dpr };
    canvas.width = Math.round(size.w * dpr);
    canvas.height = Math.round(size.h * dpr);
    layout = arrange();
    farKey = '';
    finger = null;
    draw();
  }

  function paintFar() {
    const key = `${pot.seed}/${pot.budFill.toFixed(2)}/${pot.hairShare.toFixed(2)}`;
    if (key === farKey) return;
    farKey = key;
    shape = budShape(pot.seed, pot.budFill);
    far.width = canvas.width;
    far.height = canvas.height;
    const f = far.getContext('2d');
    const { dpr } = size;
    f.setTransform(dpr * layout.k, 0, 0, dpr * layout.k, dpr * layout.ox, dpr * layout.oy);
    paintBud(f, shape, pot.hairShare);
    paintFrost(f, shape, pot.seed);
  }

  // What the glass sees, painted into a canvas of its own.
  function paintGlass() {
    const { r } = layout;
    const { dpr } = size;
    const px = Math.ceil(r * 2 * dpr);
    if (glassArt.width !== px) glassArt.width = glassArt.height = px;
    const g = glassArt.getContext('2d');
    g.setTransform(1, 0, 0, 1, 0, 0);
    g.fillStyle = '#1b2118';
    g.fillRect(0, 0, px, px);
    g.setTransform(dpr * ZOOM, 0, 0, dpr * ZOOM, px / 2 - spot.x * dpr * ZOOM, px / 2 - spot.y * dpr * ZOOM);
    paintBud(g, shape, pot.hairShare, 0.8);
    // Shade the skin a little, so pale heads stand out.
    g.globalCompositeOperation = 'source-atop';
    g.setTransform(1, 0, 0, 1, 0, 0);
    g.fillStyle = 'rgba(10,18,8,0.28)';
    g.fillRect(0, 0, px, px);
    g.globalCompositeOperation = 'source-over';
    g.setTransform(dpr * ZOOM, 0, 0, dpr * ZOOM, px / 2 - spot.x * dpr * ZOOM, px / 2 - spot.y * dpr * ZOOM);
    seen = headsIn(shape, pot.seed, pot, spot.x, spot.y, r / ZOOM + CELL);
    for (const head of seen) paintHead(g, head);
  }

  function draw() {
    if (!layout || !pot) return;
    place();
    paintFar();
    paintGlass();
    const { r } = layout;
    const { w, h, dpr } = size;
    ctx.setTransform(1, 0, 0, 1, 0, 0);
    ctx.clearRect(0, 0, canvas.width, canvas.height);
    ctx.drawImage(far, 0, 0);
    ctx.setTransform(dpr, 0, 0, dpr, 0, 0);
    ctx.lineCap = 'round';

    if (held) {
      // The ring on the bud: what the glass is looking at.
      const at = toStage(spot);
      ctx.strokeStyle = '#f2b134';
      ctx.lineWidth = 2.5;
      ctx.beginPath();
      ctx.arc(at.x, at.y, Math.max(12, (r / ZOOM) * layout.k), 0, Math.PI * 2);
      ctx.stroke();
    } else {
      // The handle, from the rim down to the finger.
      const to = finger || { x: glass.x, y: Math.min(h - 8, glass.y + r + HANDLE) };
      const angle = Math.atan2(to.y - glass.y, to.x - glass.x);
      ctx.strokeStyle = '#8b95a3';
      ctx.lineWidth = 12;
      ctx.beginPath();
      ctx.moveTo(glass.x + Math.cos(angle) * r, glass.y + Math.sin(angle) * r);
      ctx.lineTo(to.x, to.y);
      ctx.stroke();
      ctx.fillStyle = '#8b95a3';
      ctx.beginPath();
      ctx.arc(to.x, to.y, 13, 0, Math.PI * 2);
      ctx.fill();
    }

    ctx.save();
    ctx.beginPath();
    ctx.arc(glass.x, glass.y, r, 0, Math.PI * 2);
    ctx.clip();
    if (sharp >= 1) ctx.drawImage(glassArt, glass.x - r, glass.y - r, r * 2, r * 2);
    else {
      // Out of focus: the same picture squeezed small and stretched back.
      const blur = 1 + (1 - sharp) * 11;
      const small = Math.max(8, Math.round((r * 2) / blur));
      soft.width = soft.height = small;
      const s = soft.getContext('2d');
      s.imageSmoothingQuality = 'high';
      s.drawImage(glassArt, 0, 0, small, small);
      ctx.imageSmoothingQuality = 'high';
      ctx.drawImage(soft, glass.x - r, glass.y - r, r * 2, r * 2);
    }
    ctx.restore();
    ctx.strokeStyle = '#b9c3cf';
    ctx.lineWidth = 5;
    ctx.beginPath();
    ctx.arc(glass.x, glass.y, Math.min(r - 2.5, w / 2), 0, Math.PI * 2);
    ctx.stroke();
    ctx.strokeStyle = 'rgba(255,255,255,0.35)';
    ctx.lineWidth = 3;
    ctx.beginPath();
    ctx.arc(glass.x, glass.y, r - 10, Math.PI * 1.1, Math.PI * 1.4);
    ctx.stroke();
  }

  // B: the picture sharpens while the finger rests.
  function focus() {
    frame = 0;
    if (pointer === null) return;
    const next = clamp((performance.now() - stillSince - SETTLE_MS) / FOCUS_MS, 0, 1);
    if (next !== sharp) {
      const arrived = next === 1;
      sharp = next;
      draw();
      if (arrived) game.buzz();
    }
    if (sharp < 1) frame = requestAnimationFrame(focus);
  }

  const local = (event) => {
    const box = canvas.getBoundingClientRect();
    return { x: event.clientX - box.left, y: event.clientY - box.top };
  };

  function moveTo(p) {
    finger = p;
    if (held) {
      // Sliding moves the ring from wherever it is, so the finger can rest well clear of it.
      if (!anchor) {
        anchor = p;
        stillSince = performance.now();
      } else if (Math.hypot(p.x - anchor.x, p.y - anchor.y) > STILL_PX) {
        spot = keepOnBud(spot.x + ((p.x - anchor.x) * GAIN) / layout.k, spot.y + ((p.y - anchor.y) * GAIN) / layout.k, shape.wide);
        anchor = p;
        stillSince = performance.now();
        sharp = 0;
      }
      if (!frame && sharp < 1) frame = requestAnimationFrame(focus);
    }
    draw();
  }

  canvas.addEventListener('pointerdown', (event) => {
    if (pointer !== null || !layout) return;
    const p = local(event);
    // B: a finger on the glass would hide it, so the glass takes no touches.
    if (held && p.y < layout.r * 2 + 12) return;
    event.preventDefault();
    pointer = event.pointerId;
    canvas.setPointerCapture(pointer);
    anchor = null;
    game.sound('PickUp');
    moveTo(p);
  });
  canvas.addEventListener('pointermove', (event) => {
    if (event.pointerId === pointer) moveTo(local(event));
  });
  const lift = (event) => {
    if (event.pointerId !== pointer) return;
    pointer = null;
    cancelAnimationFrame(frame);
    frame = 0;
  };
  // Without this a quick drag counts as a flick, and the next tap on a button is lost stopping it.
  canvas.addEventListener('touchmove', (event) => event.preventDefault(), { passive: false });
  canvas.addEventListener('pointerup', lift);
  canvas.addEventListener('pointercancel', lift);

  root.addEventListener('click', (event) => {
    const button = event.target.closest('[data-act]');
    if (!button) return;
    if (button.dataset.act === 'cut') game.cut();
    else game.close();
  });

  function read(ui) {
    pot = ui.view.pot;
    draw();
  }

  const api = {
    el: root,
    region: 'full',
    opened(ui) {
      pot = ui.view.pot;
      if (watcher) watcher.disconnect();
      watcher = new ResizeObserver(fit);
      watcher.observe(stage); // fires once the screen is on the page, too
      fit();
    },
    update: read,
    // A new plant: the glass goes back to where it started.
    forget() {
      spot = { x: 150, y: 190 };
      finger = null;
      anchor = null;
      farKey = '';
      sharp = held ? 0 : 1;
    },
    closed() {
      if (watcher) watcher.disconnect();
      watcher = null;
      cancelAnimationFrame(frame);
      frame = 0;
      pointer = null;
    },
    // For the test: everything in the canvas's own pixels, and `origin` to place it on the page.
    get state() {
      const box = canvas.getBoundingClientRect();
      const count = { clear: 0, cloudy: 0, amber: 0 };
      for (const head of seen) count[head.kind] += 1;
      return {
        variant: held ? 'B' : 'A', origin: { x: box.left, y: box.top }, width: size.w, height: size.h,
        r: layout && layout.r, glass: { ...glass }, finger: finger && { ...finger }, spot: { ...spot },
        bud: layout && { left: layout.ox, top: layout.oy, k: layout.k }, sharp, count,
      };
    },
  };
  root.loupe = api;
  return api;
}
