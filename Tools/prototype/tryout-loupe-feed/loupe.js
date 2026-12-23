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
//   B  the glass rests at the top and steps aside when a finger comes near. You
//      slide anywhere to move a ring about the bud, and the picture only comes
//      into focus while your finger holds still
//
// In both the glass is never under the finger, and it shows the same stretch of
// bud on every phone, so a small phone judges as well as a big one. Arrow keys
// move it too (with Shift, in big steps), and Escape puts it down.

export const VIEW = 16.5;  // how much bud the glass shows, in bud units from its middle to its rim
const CELL = 5.6;          // one resin head to each square this wide, in bud units
const FINGER = 22;         // the finger's own radius on the screen
const HANDLE = 30;         // A: from the glass's rim to the finger
const CLEAR_OF = 4;        // B: the room left between a finger and a glass that stepped aside
const REACH_TOP = 58;      // A: the bud from here (in bud units) down to REACH_BOTTOM
const REACH_BOTTOM = 320;  //    can be put in the middle of the glass
const GAIN = 1.2;          // B: how far the ring goes for each pixel you slide
const STILL_PX = 6;        // B: more than this and your hand has moved
const SETTLE_MS = 180;     // B: how long still before it starts to focus
const FOCUS_MS = 550;      // B: and how long the focusing takes
const LIFT_MS = 100;       // B: a nudge this soon before the finger lifts was the lifting itself
const LIFT_PX = 20;        //    if it went no further than this
const FLASH_MS = 220;      // B: the rim lights as the picture arrives (not every phone can buzz)
const STEP = 6;            // arrow keys: bud units for each press
const STRIDE = 24;         // and with Shift

const HELP = {
  A: 'Drag the loupe by its handle.',
  B: 'Slide to aim. Hold still to focus.',
};
const LABEL = {
  A: 'A bud under a magnifying glass. Arrow keys move the glass.',
  B: 'A bud under a magnifying glass. Arrow keys aim the glass.',
};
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

export function createLoupe(game, { variant = 'A' } = {}) {
  const held = variant === 'B';
  const root = document.createElement('div');
  root.className = `screen loupe loupe-${held ? 'b' : 'a'}`;
  // Cut now isn't the `primary` button, so a keyboard that opens the loupe doesn't land on it.
  root.innerHTML = `
    <div class="loupe-head"><h2>The loupe</h2><p class="loupe-help">${HELP[held ? 'B' : 'A']}</p></div>
    <div class="loupe-stage"><canvas tabindex="0" role="application" aria-label="${LABEL[held ? 'B' : 'A']}"></canvas></div>
    <div class="screen-foot">
      <button type="button" class="btn" data-act="close">Put it down</button>
      <button type="button" class="btn loupe-cut" data-act="cut">Cut now</button>
    </div>`;
  const stage = root.querySelector('.loupe-stage');
  const canvas = root.querySelector('canvas');
  const ctx = canvas.getContext('2d');
  const far = document.createElement('canvas');      // the whole bud, painted once
  const glassArt = document.createElement('canvas'); // what's under the glass
  const soft = document.createElement('canvas');     // B: the same, out of focus
  const blurred = document.createElement('canvas');

  let pot = null;
  let shape = null;
  let frost = [];
  let shapeKey = '';
  let farKey = '';
  let artKey = '';
  let size = { w: 0, h: 0, dpr: 1 };
  let layout = null;                  // the glass's full radius, and where the bud goes
  let spot = { x: 150, y: held ? 236 : 190 }; // where on the bud the glass looks
  let pan = 0;                        // B: how far the bud has slid down behind the glass
  let glass = { x: 0, y: 0, r: 1 };
  let finger = null;                  // where the finger is (A: or was last)
  let pointer = null;                 // the finger that's down
  let anchor = null;                  // B: where the finger came to rest
  let applied = null;                 // B: how far along the finger's path the ring has followed
  let nudged = null;                  // B: the sharp picture a move has just broken
  let stillSince = 0;
  let keyed = false;                  // B: aimed with the keys, so it focuses without a finger
  let sharp = held ? 0 : 1;
  let side = 1;                       // the side of the finger the glass keeps to
  let frame = 0;
  let flashing = 0;
  let seen = [];
  let watcher = null;

  const ringRadius = () => Math.max(14, VIEW * layout.k);
  const toStage = (p) => ({ x: layout.ox + p.x * layout.k, y: layout.oy + pan + p.y * layout.k });
  const toBud = (p) => ({ x: (p.x - layout.ox) / layout.k, y: (p.y - layout.oy - pan) / layout.k });

  function arrange() {
    const { w, h } = size;
    const across = (w - 12) / 290; // the bud, leaves and all, across the screen
    if (held) {
      // The bud fills the stage, stem on the floor. The glass rests over its upper half, and
      // the bud slides down from under it when the ring goes up there.
      const r = Math.floor(clamp(Math.min(h * 0.26, w * 0.31), 24, 150));
      const k = Math.min(across, (h - 4) / 356);
      return { r, k, ox: w / 2 - 150 * k, oy: h - 2 - 376 * k };
    }
    // Never wider than lets it sit beside the finger, on either half of the phone.
    const r = Math.floor(clamp(Math.min((w / 2 - HANDLE) / 2, h * 0.24), 24, 84));
    // The glass can't leave the stage, so the bud sits where its top and bottom are both in
    // reach. On a very short stage a bigger bud counts for more than reaching all of it.
    const k = Math.min(across, h / 360, Math.max((h - 2 * r) / (REACH_BOTTOM - REACH_TOP), (h - r * 0.4 - 30) / 355));
    const low = r - REACH_TOP * k;
    const high = h - r - REACH_BOTTOM * k;
    const oy = low <= high ? clamp((h - 356 * k) / 2 - 20 * k, low, high) : (low + high) / 2;
    return { r, k, ox: w / 2 - 150 * k, oy };
  }

  // B: the glass at rest, or out of the way of a finger that has come near.
  function stepAside() {
    const { r } = layout;
    const { w } = size;
    const home = { x: w / 2, y: r + 6, r };
    const gap = FINGER + CLEAR_OF;
    if (!finger || Math.hypot(home.x - finger.x, home.y - finger.y) >= r + gap) return home;
    const beside = (s) => {
      // Along the top first, away from the finger...
      const dy = home.y - finger.y;
      const x = finger.x + s * Math.sqrt(Math.max(0, (r + gap) ** 2 - dy * dy));
      if (x >= r + 4 && x <= w - r - 4) return { s, x, y: home.y, r };
      // ...then into the corner, only as small as it takes to clear the finger.
      const a = s > 0 ? w - 4 - finger.x : finger.x - 4;
      const b = finger.y - 6;
      const most = a + b + gap - Math.sqrt(Math.max(0, 2 * (a + gap) * (b + gap)));
      const small = clamp(most, r * 0.45, r);
      return { s, x: s > 0 ? w - 4 - small : 4 + small, y: 6 + small, r: small };
    };
    const kept = beside(side);
    const other = beside(-side);
    // Stay on the same side unless the other one is clearly better, so it doesn't flutter.
    const better = other.r > kept.r + 8 || (other.r >= kept.r && Math.abs(other.x - home.x) + 60 < Math.abs(kept.x - home.x));
    const pick = better ? other : kept;
    side = pick.s;
    return { x: pick.x, y: pick.y, r: pick.r };
  }

  // Where the bud, the glass and the ring are now.
  function place() {
    const { r, k, oy } = layout;
    const { w, h } = size;
    if (held) {
      // The bud slides so the ring stays in sight below the glass at rest.
      const ring = ringRadius();
      const at = oy + spot.y * k;
      pan = clamp(at, 2 * r + 12 + ring, h - ring - 4) - at;
      glass = stepAside();
      return;
    }
    pan = 0;
    if (!finger) {
      const at = toStage(spot);
      glass = { x: clamp(at.x, r, w - r), y: clamp(at.y, r, h - r), r };
      spot = toBud(glass);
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
    // With no finger down the glass stays over the same spot; a resting one keeps its place,
    // and B measures its next move afresh.
    if (pointer === null) finger = null;
    anchor = null;
    nudged = null;
    draw();
  }

  // The bud as the naked eye sees it, repainted only when it changes.
  function paintFar() {
    const fill = pot.budFill ?? 1;
    const hairs = pot.hairShare ?? 0;
    const seed = pot.seed ?? 1;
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

  // What the glass sees, painted into a canvas of its own: the full glass's size, so a
  // glass that has stepped aside shows the same picture, smaller.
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
    seen = headsIn(shape, pot.seed ?? 1, pot, spot.x, spot.y, VIEW + CELL);
    for (const head of seen) paintHead(g, head, layout.r / VIEW);
  }

  // Out of focus: the same picture squeezed small and stretched back in two steps.
  function outOfFocus() {
    const small = Math.max(7, Math.round((glass.r * 2) / (1 + (1 - sharp) * 11)));
    soft.width = soft.height = small;
    const s = soft.getContext('2d');
    s.imageSmoothingQuality = 'high';
    s.drawImage(glassArt, 0, 0, small, small);
    blurred.width = blurred.height = small * 4;
    const b = blurred.getContext('2d');
    b.imageSmoothingQuality = 'high';
    b.drawImage(soft, 0, 0, small * 4, small * 4);
    return blurred;
  }

  const circle = (x, y, radius) => { ctx.beginPath(); ctx.arc(x, y, radius, 0, Math.PI * 2); };

  // B: the ring on the bud, where the glass is looking. Its marks show round a fingertip.
  function drawRing() {
    const at = toStage(spot);
    const radius = ringRadius();
    for (const [color, width] of [['rgba(8,10,8,0.6)', 5.5], ['#f2b134', 2.5]]) {
      ctx.strokeStyle = color;
      ctx.lineWidth = width;
      circle(at.x, at.y, radius);
      ctx.stroke();
      ctx.beginPath();
      for (const [dx, dy] of Object.values(ARROWS)) {
        ctx.moveTo(at.x + dx * radius, at.y + dy * radius);
        ctx.lineTo(at.x + dx * (radius + 9), at.y + dy * (radius + 9));
      }
      ctx.stroke();
    }
  }

  // A: the handle, from the rim down to the finger (or hanging ready to be taken).
  function drawHandle() {
    const to = finger || { x: glass.x, y: Math.min(size.h - 8, glass.y + glass.r + HANDLE) };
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
    ctx.drawImage(sharp >= 1 ? glassArt : outOfFocus(), x - r, y - r, r * 2, r * 2);
    ctx.restore();
    ctx.strokeStyle = 'rgba(0,0,0,0.45)';
    ctx.lineWidth = 3;
    circle(x, y, r + 1);
    ctx.stroke();
    ctx.strokeStyle = flashing ? '#ffffff' : '#b9c3cf';
    ctx.lineWidth = 5;
    circle(x, y, r - 2.5);
    ctx.stroke();
    ctx.strokeStyle = 'rgba(255,255,255,0.35)';
    ctx.lineWidth = 3;
    ctx.beginPath();
    ctx.arc(x, y, r - 10, Math.PI * 1.1, Math.PI * 1.4);
    ctx.stroke();
    // B: round the rim while the hand is still, until the picture arrives.
    const still = performance.now() - stillSince;
    if (held && sharp < 1 && (pointer !== null || keyed)) {
      ctx.strokeStyle = '#6fb7e9';
      ctx.lineWidth = 5;
      ctx.beginPath();
      ctx.arc(x, y, r - 2.5, -Math.PI / 2, -Math.PI / 2 + Math.PI * 2 * clamp(still / (SETTLE_MS + FOCUS_MS), 0, 1));
      ctx.stroke();
    }
  }

  function draw() {
    if (!layout || !pot) return;
    paintFar();
    place();
    paintGlass();
    ctx.setTransform(1, 0, 0, 1, 0, 0);
    ctx.clearRect(0, 0, canvas.width, canvas.height);
    ctx.drawImage(far, Math.round(layout.ox * size.dpr), Math.round((layout.oy + pan) * size.dpr));
    ctx.setTransform(size.dpr, 0, 0, size.dpr, 0, 0);
    ctx.lineCap = 'round';
    if (held) drawRing();
    else drawHandle();
    drawGlass();
  }

  // B: the picture sharpens while the finger rests.
  function focus() {
    frame = 0;
    if (pointer === null && !keyed) return;
    const next = clamp((performance.now() - stillSince - SETTLE_MS) / FOCUS_MS, 0, 1);
    const arrived = next === 1 && sharp < 1;
    sharp = next;
    if (arrived) {
      game.buzz();
      clearTimeout(flashing);
      flashing = setTimeout(() => { flashing = 0; draw(); }, FLASH_MS);
    }
    draw();
    if (sharp < 1) frame = requestAnimationFrame(focus);
  }

  const wakeFocus = () => { if (!frame && sharp < 1) frame = requestAnimationFrame(focus); };

  function stopFocus() {
    cancelAnimationFrame(frame);
    frame = 0;
    keyed = false;
  }

  const local = (event) => {
    const box = canvas.getBoundingClientRect();
    return { x: event.clientX - box.left, y: event.clientY - box.top };
  };

  // B: sliding moves the ring from wherever it is, so the finger can rest well clear of it.
  // A resting finger trembles; the ring only moves again once the finger clearly does.
  function aim(p) {
    const now = performance.now();
    if (!anchor) {
      anchor = p;
      applied = p;
      stillSince = now;
      return;
    }
    const moved = Math.hypot(p.x - anchor.x, p.y - anchor.y) > STILL_PX;
    if (moved && sharp >= 1) nudged = { spot, from: anchor, at: now };
    if (moved || now - stillSince < SETTLE_MS) {
      spot = keepOnBud(spot.x + ((p.x - applied.x) * GAIN) / layout.k, spot.y + ((p.y - applied.y) * GAIN) / layout.k, shape.wide);
      applied = p;
    }
    if (moved) {
      anchor = p;
      stillSince = now;
      sharp = 0;
    }
  }

  function moveTo(p) {
    finger = p;
    if (held) {
      aim(p);
      wakeFocus();
    }
    draw();
  }

  // `up`: the finger was lifted, rather than taken away by the phone.
  function release(up = false) {
    if (pointer === null) return;
    pointer = null;
    anchor = null;
    stopFocus();
    if (held) {
      // Lifting a finger often nudges it. That mustn't throw away the picture it was holding.
      if (up && nudged && performance.now() - nudged.at < LIFT_MS && Math.hypot(finger.x - nudged.from.x, finger.y - nudged.from.y) <= LIFT_PX) {
        spot = nudged.spot;
        sharp = 1;
      }
      finger = null; // the glass goes back to its place
    }
    nudged = null;
    draw();
  }

  canvas.addEventListener('pointerdown', (event) => {
    if (!layout || !pot || event.button !== 0) return;
    if (pointer !== null) {
      if (!event.isPrimary) return; // a second finger
      release(); // the first finger left without a word
    }
    event.preventDefault();
    pointer = event.pointerId;
    try { canvas.setPointerCapture(pointer); } catch { /* it's gone again already */ }
    anchor = null;
    nudged = null;
    keyed = false;
    game.sound('PickUp');
    moveTo(local(event));
  });
  canvas.addEventListener('pointermove', (event) => {
    if (event.pointerId === pointer) moveTo(local(event));
  });
  canvas.addEventListener('pointerup', (event) => { if (event.pointerId === pointer) release(true); });
  const taken = (event) => { if (event.pointerId === pointer) release(); };
  canvas.addEventListener('pointercancel', taken);
  canvas.addEventListener('lostpointercapture', taken);
  // No scrolling, pull-to-refresh, long-press menu or magnifier while it's in your hand.
  // Without this a quick drag also counts as a flick, and the next tap on a button is lost.
  for (const type of ['touchstart', 'touchmove']) canvas.addEventListener(type, (event) => event.preventDefault(), { passive: false });
  root.addEventListener('contextmenu', (event) => event.preventDefault());
  root.addEventListener('selectstart', (event) => event.preventDefault());

  // Listened for on the page while the screen is up, so a mouse click doesn't switch the keys off.
  function keys(event) {
    if (event.altKey || event.ctrlKey || event.metaKey) return;
    if (event.key === 'Escape') {
      event.preventDefault();
      game.close();
      return;
    }
    const arrow = ARROWS[event.key];
    if (!arrow) return;
    event.preventDefault();
    if (pointer !== null || !shape || !layout) return;
    const step = event.shiftKey ? STRIDE : STEP;
    finger = null;
    spot = keepOnBud(spot.x + arrow[0] * step, spot.y + arrow[1] * step, shape.wide);
    if (held) {
      keyed = true;
      sharp = 0;
      stillSince = performance.now();
      wakeFocus();
    }
    draw();
  }

  root.addEventListener('click', (event) => {
    const button = event.target.closest('[data-act]');
    // A second finger or a palm on a button while dragging does nothing.
    if (!button || pointer !== null) return;
    if (button.dataset.act === 'cut') game.cut();
    else game.close();
  });

  // The phone was put away mid-drag: the finger is gone when it comes back.
  const hidden = () => { if (document.hidden) release(); };

  const api = {
    el: root,
    region: 'full',
    opened(ui) {
      pot = ui.view.pot;
      // Only a screen at the very top of the phone has to keep clear of the notch.
      root.classList.toggle('at-top', root.getBoundingClientRect().top < 1);
      document.addEventListener('visibilitychange', hidden);
      document.addEventListener('keydown', keys);
      if (watcher) watcher.disconnect();
      watcher = new ResizeObserver(fit);
      watcher.observe(stage); // fires once the screen is on the page, too
      fit();
    },
    update(ui) {
      pot = ui.view.pot;
      draw();
    },
    // A new plant: the glass goes back to where it started.
    forget() {
      release();
      stopFocus();
      spot = { x: 150, y: held ? 236 : 190 };
      finger = null;
      shapeKey = '';
      sharp = held ? 0 : 1;
    },
    closed() {
      if (watcher) watcher.disconnect();
      watcher = null;
      document.removeEventListener('visibilitychange', hidden);
      document.removeEventListener('keydown', keys);
      stopFocus();
      clearTimeout(flashing);
      flashing = 0;
      pointer = null;
      anchor = null;
      if (held) finger = null;
    },
    // For the test: everything in the canvas's own pixels, and `origin` to place it on the page.
    get state() {
      const box = canvas.getBoundingClientRect();
      const count = { clear: 0, cloudy: 0, amber: 0 };
      for (const head of seen) count[head.kind] += 1;
      return {
        variant: held ? 'B' : 'A', origin: { x: box.left, y: box.top }, width: size.w, height: size.h,
        r: glass.r, rest: layout && layout.r, glass: { x: glass.x, y: glass.y }, finger: finger && { ...finger },
        spot: { ...spot }, bud: layout && { left: layout.ox, top: layout.oy + pan, k: layout.k },
        sharp, down: pointer !== null, count,
      };
    },
  };
  root.loupe = api;
  return api;
}
