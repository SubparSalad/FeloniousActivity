// The loupe: a big bud, and a glass you drag over it by its handle. It floats past your finger,
// always sharp. Under the glass are resin heads, each one of three kinds, in the shares the view
// gives. The kinds differ by shape and see-through, not only by colour:
//   clear   a hollow glass bead, the bud shows through it
//   cloudy  a solid, milky ball
//   amber   a flat, dark-rimmed disc with a dimple
// The screen says nothing about whether this bud is ripe. It draws, and the player judges; the card
// in the loupe's case says what each kind usually means. It reads the view and never decides
// anything: "Cut now" sends the same cut as tapping the plant.
// The glass is never under the finger, and it shows the same stretch of bud on every phone, so a
// small phone judges as well as a big one. Arrow keys move it too (with Shift, in big steps), and
// Escape puts it down. Fetched at the tap that picks the loupe up (parts/loupe.js).

export const VIEW = 16.5;  // how much bud the glass shows, in bud units from its middle to its rim
const CELL = 5.6;          // one resin head to each square this wide, in bud units
const FINGER_ROOM = 30;    // from the glass's rim to the finger
const REACH_TOP = 58;      // the bud from here (in bud units) down to REACH_BOTTOM
const REACH_BOTTOM = 320;  //    can be put in the middle of the glass
const STEP = 6;            // arrow keys: bud units for each press
const STRIDE = 24;         // and with Shift

// The card in the loupe's case (DT_Barks, Card_Loupe_60x; build/loupe.test.mjs holds them together).
export const CARD = 'When to cut: look at the tiny heads on the stalks, not the hairs. Clear: usually too soon. Cloudy: usually at its strongest. Amber: usually more weight, less strength and sleepier.';
const ARROWS = { ArrowLeft: [-1, 0], ArrowRight: [1, 0], ArrowUp: [0, -1], ArrowDown: [0, 1] };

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
  const cy = clamp(y, 54, 330);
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
      const amberHere = clamp(amber - 0.45 * n * Math.min(amber, 1 - amber), 0, 1);
      const r = hash(seed, i, j, 4);
      const kind = r < clearHere ? 'clear' : r >= 1 - amberHere ? 'amber' : 'cloudy';
      out.push({ kind, x: hx, y: hy, size: 0.85 + hash(seed, i, j, 5) * 0.3, lean: (hash(seed, i, j, 6) - 0.5) * 1.4 });
    }
  }
  return out;
}

const TONES = ['#5f8248', '#6d9253', '#55753f'];

// `near` is the part being looked at, {x, y, r} in bud units: the rest needn't be drawn.
function paintBud(ctx, shape, hairShare, { hairWidth = 1.3, hairAlpha = 1, near = null } = {}) {
  const outside = (x, y, reach) => near && (x - near.x) ** 2 + (y - near.y) ** 2 > (near.r + reach) ** 2;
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
    if (outside(x + side * 38 * size, y, 60)) continue;
    ctx.fillStyle = '#4f7040';
    ctx.beginPath();
    ctx.moveTo(x, y);
    ctx.quadraticCurveTo(x + side * 40 * size, y - 26 * size, x + side * 76 * size, y - 8 * size);
    ctx.quadraticCurveTo(x + side * 38 * size, y + 14 * size, x, y + 8);
    ctx.fill();
  }
  for (const c of shape.calyces) {
    if (outside(c.x, c.y, c.ry + 3)) continue;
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
  ctx.globalAlpha = hairAlpha;
  for (const h of shape.hairs) {
    if (outside(h.sx, h.sy, h.length + 6)) continue;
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
  ctx.globalAlpha = 1;
}

// From far off the resin is only frost: every kind looks alike.
function frostOn(shape, seed) {
  return headsIn(shape, seed, { clearShare: 1, amberShare: 0 }, 150, 190, 230)
    .filter((head) => hash(seed, Math.round(head.x), Math.round(head.y), 7) <= 0.45);
}

function paintHead(ctx, head, zoom) {
  const r = CELL * 0.4 * head.size; // in bud units: the glass scales it up
  const px = 1 / zoom;              // one screen pixel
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
    ctx.fillStyle = '#d08a1c';
    ctx.strokeStyle = '#3d2205';
    ctx.lineWidth = 2.5 * px;
    ctx.beginPath();
    ctx.ellipse(0, 0, r * 1.22, r * 0.78, 0, 0, Math.PI * 2);
    ctx.fill();
    ctx.stroke();
    ctx.fillStyle = '#3d2205';
    ctx.beginPath();
    ctx.ellipse(0, 0, r * 0.46, r * 0.24, 0, 0, Math.PI * 2);
    ctx.fill();
  }
  ctx.restore();
}

// `app` is what the page lets a part use, `root` the screen's own element (later.js).
export default function loupe(app, root) {
  const sheet = document.createElement('link');
  sheet.rel = 'stylesheet';
  sheet.href = new URL('./loupescreen.css', import.meta.url).href;
  document.head.appendChild(sheet);
  root.className = 'screen loupe';
  // Cut now isn't the `primary` button, so a keyboard that opens the loupe doesn't land on it.
  root.innerHTML = `
    <div class="loupe-head"><h2>The loupe</h2><p class="loupe-help">Drag it by the handle.</p><p class="loupe-card">${CARD}</p></div>
    <div class="loupe-stage"><canvas tabindex="0" role="application" aria-label="A bud under a magnifying glass. Arrow keys move the glass."></canvas><p class="loupe-dark" hidden>Too dark to see. Switch the light on.</p></div>
    <div class="screen-foot">
      <button type="button" class="btn" data-act="close">Put it down</button>
      <button type="button" class="btn loupe-cut" data-act="cut">Cut now</button>
    </div>`;
  const stage = root.querySelector('.loupe-stage');
  const canvas = root.querySelector('canvas');
  const dark = root.querySelector('.loupe-dark');
  const cutButton = root.querySelector('[data-act="cut"]');
  const ctx = canvas.getContext('2d');
  const far = document.createElement('canvas');      // the whole bud, painted once
  const glassArt = document.createElement('canvas'); // what's under the glass

  let pot = null;
  let lit = true;
  let shape = null;
  let frost = [];
  let shapeKey = '';
  let farKey = '';
  let artKey = '';
  let plant = null;                   // whose bud the glass was last on
  let size = { w: 0, h: 0, dpr: 1 };
  let layout = null;                  // the glass's radius, and where the bud goes
  const START = { x: 150, y: 190 };
  let spot = { ...START };            // where on the bud the glass looks
  let glass = { x: 0, y: 0, r: 1 };
  let finger = null;                  // where the finger is, or was last
  let pointer = null;                 // the finger that's down
  let side = 1;                       // the side of the finger the glass keeps to
  let seen = [];
  let watcher = null;

  const toStage = (p) => ({ x: layout.ox + p.x * layout.k, y: layout.oy + p.y * layout.k });
  const toBud = (p) => ({ x: (p.x - layout.ox) / layout.k, y: (p.y - layout.oy) / layout.k });

  function arrange() {
    const { w, h } = size;
    const across = (w - 12) / 290; // the bud, leaves and all, across the screen
    // Never wider than lets it sit beside the finger, on either half of the phone.
    const r = Math.floor(clamp(Math.min((w / 2 - FINGER_ROOM) / 2, h * 0.24), 24, 84));
    // The glass can't leave the stage, so the bud sits where its top and bottom are both in
    // reach. On a very short stage a bigger bud counts for more than reaching all of it.
    const k = Math.min(across, h / 360, Math.max((h - 2 * r) / (REACH_BOTTOM - REACH_TOP), (h - r * 0.4 - 30) / 355));
    const low = r - REACH_TOP * k;
    const high = h - r - REACH_BOTTOM * k;
    const oy = low <= high ? clamp((h - 356 * k) / 2 - 20 * k, low, high) : (low + high) / 2;
    return { r, k, ox: w / 2 - 150 * k, oy };
  }

  // Where the glass is now: beside the finger, or over the spot it was left on.
  function place() {
    const { r } = layout;
    const { w, h } = size;
    if (!finger) {
      const at = toStage(spot);
      glass = { x: clamp(at.x, r, w - r), y: clamp(at.y, r, h - r), r };
      spot = toBud(glass);
      return;
    }
    const reach = r + FINGER_ROOM;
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
    glass = { x: clamp(x, r, w - r), y, r };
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
    artKey = '';
    if (pointer === null) finger = null; // with no finger down the glass stays over the same spot
    draw();
  }

  // The bud as the naked eye sees it, repainted only when it changes.
  function paintFar() {
    const fill = pot.budFill ?? 1;
    const hairs = pot.hairShare ?? 0;
    const seed = pot.budSeed ?? 1;
    const key = `${seed}/${fill.toFixed(2)}`;
    if (key !== shapeKey) {
      shapeKey = key;
      shape = budShape(seed, fill);
      frost = frostOn(shape, seed);
      farKey = '';
      artKey = '';
    }
    const drawn = `${key}/${hairs.toFixed(2)}/${layout.k}`;
    if (drawn === farKey) return;
    farKey = drawn;
    const scale = size.dpr * layout.k;
    far.width = Math.ceil(300 * scale);
    far.height = Math.ceil(390 * scale);
    const f = far.getContext('2d');
    f.setTransform(scale, 0, 0, scale, 0, 0);
    paintBud(f, shape, hairs);
    f.fillStyle = 'rgba(232,240,226,0.34)';
    for (const head of frost) f.fillRect(head.x, head.y, 1.3, 1.3);
  }

  // What the glass sees, painted into a canvas of its own.
  function paintGlass() {
    const { dpr } = size;
    const px = Math.ceil(layout.r * 2 * dpr);
    const key = [px, spot.x, spot.y, pot.clearShare, pot.amberShare, pot.hairShare, shapeKey].join();
    if (key === artKey) return;
    artKey = key;
    if (glassArt.width !== px || glassArt.height !== px) glassArt.width = glassArt.height = px;
    const g = glassArt.getContext('2d');
    const zoom = (dpr * layout.r) / VIEW;
    const look = () => g.setTransform(zoom, 0, 0, zoom, px / 2 - spot.x * zoom, px / 2 - spot.y * zoom);
    g.setTransform(1, 0, 0, 1, 0, 0);
    g.fillStyle = '#1b2118';
    g.fillRect(0, 0, px, px);
    look();
    paintBud(g, shape, pot.hairShare ?? 0, { hairWidth: 0.8, hairAlpha: 0.6, near: { x: spot.x, y: spot.y, r: VIEW + CELL } });
    // Shade the skin and hairs a little, so the heads stand out.
    g.setTransform(1, 0, 0, 1, 0, 0);
    g.fillStyle = 'rgba(10,18,8,0.32)';
    g.fillRect(0, 0, px, px);
    look();
    seen = headsIn(shape, pot.budSeed ?? 1, pot, spot.x, spot.y, VIEW + CELL);
    for (const head of seen) paintHead(g, head, layout.r / VIEW);
  }

  const circle = (x, y, radius) => { ctx.beginPath(); ctx.arc(x, y, radius, 0, Math.PI * 2); };

  // The handle, from the rim down to the finger (or hanging ready to be taken).
  function drawHandle() {
    const to = finger || { x: glass.x, y: Math.min(size.h - 8, glass.y + glass.r + FINGER_ROOM) };
    const angle = Math.atan2(to.y - glass.y, to.x - glass.x);
    ctx.strokeStyle = '#8b95a3';
    ctx.lineWidth = 12;
    ctx.beginPath();
    ctx.moveTo(glass.x + Math.cos(angle) * glass.r, glass.y + Math.sin(angle) * glass.r);
    ctx.lineTo(to.x, to.y);
    ctx.stroke();
    ctx.fillStyle = '#8b95a3';
    circle(to.x, to.y, 13);
    ctx.fill();
  }

  function drawGlass() {
    const { x, y, r } = glass;
    ctx.save();
    circle(x, y, r);
    ctx.clip();
    ctx.imageSmoothingQuality = 'high';
    ctx.drawImage(glassArt, x - r, y - r, r * 2, r * 2);
    ctx.restore();
    ctx.strokeStyle = 'rgba(0,0,0,0.45)';
    ctx.lineWidth = 3;
    circle(x, y, r + 1);
    ctx.stroke();
    ctx.strokeStyle = '#b9c3cf';
    ctx.lineWidth = 5;
    circle(x, y, r - 2.5);
    ctx.stroke();
    ctx.strokeStyle = 'rgba(255,255,255,0.35)';
    ctx.lineWidth = 3;
    ctx.beginPath();
    ctx.arc(x, y, r - 10, Math.PI * 1.1, Math.PI * 1.4);
    ctx.stroke();
  }

  function draw() {
    if (!layout || !pot) return;
    ctx.setTransform(1, 0, 0, 1, 0, 0);
    ctx.clearRect(0, 0, canvas.width, canvas.height);
    if (!lit) return;
    paintFar();
    place();
    paintGlass();
    ctx.setTransform(1, 0, 0, 1, 0, 0);
    ctx.drawImage(far, Math.round(layout.ox * size.dpr), Math.round(layout.oy * size.dpr));
    ctx.setTransform(size.dpr, 0, 0, size.dpr, 0, 0);
    ctx.lineCap = 'round';
    drawHandle();
    drawGlass();
  }

  // What the view says now: the bud, whether there's light to see it by, and whether it can be cut.
  function take(ui) {
    pot = ui.view.pot;
    lit = ui.view.light.lit || ui.view.lamp.on !== false;
    dark.hidden = lit;
    cutButton.disabled = pot.harvest === 'no';
    if (pot.budSeed !== plant) { // another plant: the glass goes back to where it started
      plant = pot.budSeed;
      spot = { ...START };
      finger = null;
    }
  }

  const local = (event) => {
    const box = canvas.getBoundingClientRect();
    return { x: event.clientX - box.left, y: event.clientY - box.top };
  };
  const release = () => { pointer = null; };
  const moveTo = (p) => { finger = p; draw(); };

  canvas.addEventListener('pointerdown', (event) => {
    if (!layout || !pot || !lit || event.button !== 0) return;
    if (pointer !== null) {
      if (!event.isPrimary) return; // a second finger
      release(); // the first finger left without a word
    }
    event.preventDefault();
    pointer = event.pointerId;
    try { canvas.setPointerCapture(pointer); } catch { /* it's gone again already */ }
    app.game.sound('PickUp');
    moveTo(local(event));
  });
  canvas.addEventListener('pointermove', (event) => { if (event.pointerId === pointer) moveTo(local(event)); });
  for (const type of ['pointerup', 'pointercancel', 'lostpointercapture']) {
    canvas.addEventListener(type, (event) => { if (event.pointerId === pointer) release(); });
  }
  // No scrolling, pull-to-refresh, long-press menu or magnifier while it's in your hand.
  // Without this a quick drag also counts as a flick, and the next tap on a button is lost.
  for (const type of ['touchstart', 'touchmove']) canvas.addEventListener(type, (event) => event.preventDefault(), { passive: false });
  root.addEventListener('contextmenu', (event) => event.preventDefault());
  root.addEventListener('selectstart', (event) => event.preventDefault());

  // Listened for on the page while the screen is up, so a mouse click doesn't switch the keys off.
  function keys(event) {
    if (event.altKey || event.ctrlKey || event.metaKey) return;
    const arrow = ARROWS[event.key];
    if (!arrow) return;
    event.preventDefault();
    if (pointer !== null || !shape || !layout) return;
    const step = event.shiftKey ? STRIDE : STEP;
    finger = null;
    spot = keepOnBud(spot.x + arrow[0] * step, spot.y + arrow[1] * step, shape.wide);
    draw();
  }

  root.addEventListener('click', (event) => {
    const button = event.target.closest('[data-act]');
    // A second finger or a palm on a button while dragging does nothing.
    if (!button || pointer !== null) return;
    if (button.dataset.act === 'cut') app.game.cut();
    else app.game.back();
  });

  return {
    opened(ui) {
      if (!ui.view.pot.loupe) { app.game.back(); return; } // no bud to hold it to any more
      take(ui);
      // Only a screen at the very top of the phone has to keep clear of the notch.
      root.classList.toggle('at-top', root.getBoundingClientRect().top < 1);
      document.addEventListener('keydown', keys);
      watcher?.disconnect();
      watcher = new ResizeObserver(fit);
      watcher.observe(stage); // fires once the screen is on the page, too
      fit();
    },
    update(ui) {
      // A friend cut it, or it died, while the loupe was up.
      if (!ui.view.pot.loupe) { app.game.back(); return; }
      take(ui);
      draw();
    },
    closed() {
      watcher?.disconnect();
      watcher = null;
      document.removeEventListener('keydown', keys);
      pointer = null;
    },
    // For the tests: what is under the glass, and `origin` to place the canvas on the page.
    get state() {
      const box = canvas.getBoundingClientRect();
      const count = { clear: 0, cloudy: 0, amber: 0 };
      for (const head of seen) count[head.kind] += 1;
      return { origin: { x: box.left, y: box.top }, width: size.w, height: size.h, glass: { ...glass }, spot: { ...spot }, lit, count };
    },
  };
}
