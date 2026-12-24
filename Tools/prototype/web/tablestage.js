// The table as you see it: the room and the bare table as one rendered picture for each time of
// day, the loose things laid on it, and the words on the things that have them (the scale's reading,
// the phone's screen, the labels). table.js still decides what can be tapped and what every tap
// does; this only shows it. Until the pictures have arrived, and on a phone that can't show them,
// table.js goes on drawing the table the old way, so the game never waits for this.
//
// Nothing in this room's light moves, it only changes with the hour, so there is no light to mix
// here (the closet does that, with light.js). Each hour is a layer of its own: its room picture and
// its sheet of things. A new hour's layer fades in over the old one.
//
// What is where comes from the lists in pictures/ (table-room.js, table-things-*.js). A thing stands
// where its picture was rendered. The trays and the bags are rendered once, at the first place, and
// moved from there to the others.

import room from './pictures/table-room.js';
import dayThings from './pictures/table-things-day.js';
import duskThings from './pictures/table-things-dusk.js';
import nightThings from './pictures/table-things-night.js';
import { PICTURES, calm, loadSheet, make, openStage, sharedStyles, sprite } from './stage.js';
import { BAG_Y, TRAY_AT, bagPiles, onTable, pileSpots, trayPlaces } from './table.js';
import { capital, escapeHtml } from './words.js';

export const ROOM = room;
export const THINGS = { day: dayThings, dusk: duskThings, night: nightThings };
const HOURS = { day: 'day', orange: 'dusk', dark: 'night' }; // the view's word for the window, and the pictures'
export const hourOf = (window) => HOURS[window] || 'night';

const DUSK_MS = 2600;                  // how long one time of day takes to become the next
const RETRY_MS = 5000;                 // a picture that didn't come is asked for again after this, then after longer
const BAG_AT = [170, BAG_Y];           // where the bag was rendered: the first pile's place
const CAN_FOOT = [48, 412];            // where the can stands (table.py's SPOTS), for it to rock on
const JAR_FULL = 8;                    // grams that fill the stash jar, as art.js draws it
const TRAY_UP_TO = [0, 5, 11, 18, 28]; // the most buds tray-0 to tray-4 show; more is tray-5
const FINE = 4;                        // words are laid out this many times larger, then set on their face

// ---- What is shown: plain choices, which table.test.mjs tries

// How full a tray looks, 0 to 5: by the number of buds art.tray() would draw.
export function trayLevel(grams) {
  const buds = Math.min(34, Math.ceil(grams * 2.1));
  const level = TRAY_UP_TO.findIndex((most) => buds <= most);
  return level < 0 ? TRAY_UP_TO.length : level;
}

// How full the stash jar looks, 1 to 3.
export const jarLevel = (grams) => Math.max(1, Math.min(3, Math.ceil((grams / JAR_FULL) * 3)));

// A name too long for one line of a bag's label goes on two. The same as labelLines in art.js.
export function labelLines(name) {
  const text = String(name || '');
  if (text.length <= 12) return [text];
  const half = text.length / 2;
  const spaces = [...text.matchAll(/ /g)].map((found) => found.index);
  const at = spaces.length ? spaces.reduce((a, b) => (Math.abs(b - half) < Math.abs(a - half) ? b : a)) : Math.ceil(half);
  return [text.slice(0, at).trim(), text.slice(at).trim()];
}

// Everything the table shows, from the same state table.js draws it from.
export function tableShows(ui) {
  const { view, page, rules } = ui;
  const trays = onTable(ui);
  const jar = trays.find((tray) => tray.kind === 'stash');
  const piles = bagPiles(view.bags.filter((bag) => bag.number !== page.heldBag));
  const spots = pileSpots(piles.length);
  return {
    baggie: view.scale.baggies > 0,
    can: page.canAt === 'table' && page.held !== 'can',
    nudge: page.nudge === 'FirstWatering',
    jar: jar ? { level: jarLevel(jar.grams), key: jar.key, story: Boolean(jar.story) } : null,
    // `back` counts from the newest tray, in front, to the oldest.
    trays: trayPlaces(trays).map(({ tray, back, x, y }) => ({ key: tray.key, story: Boolean(tray.story), back, level: trayLevel(tray.grams), move: [x - TRAY_AT[0], y - TRAY_AT[1]] })),
    scale: { text: view.scale.reading.toFixed(1), exact: Boolean(view.scale.exact) },
    phone: { lit: Boolean(view.phone.lit), time: ui.timeText, buzzing: Boolean(page.buzzing) },
    piles: piles.map((pile, i) => ({
      key: JSON.stringify([pile.product, pile.size, pile.from, pile.grade]),
      first: pile.numbers[0],
      count: Math.min(3, pile.numbers.length),
      total: pile.numbers.length,
      move: spots.x(i) - BAG_AT[0],
      lines: labelLines(pile.product),
      size: capital(rules.packages.find((p) => p.row === pile.size).displayName),
      cutDay: pile.cutDay || 0,
    })),
  };
}

// What has come onto the table since it was last shown: those things settle into place.
export function arrivals(before, now) {
  if (!before) return { can: false, jar: false, trays: new Set(), bags: new Map() };
  const trays = new Set(before.trays.map((tray) => tray.key));
  const bags = new Map(before.piles.map((pile) => [pile.key, pile.count]));
  return {
    can: now.can && !before.can,
    jar: Boolean(now.jar) && !before.jar,
    trays: new Set(now.trays.filter((tray) => !trays.has(tray.key)).map((tray) => tray.key)),
    // For each pile, how many of its bags were there: the ones over that number are new.
    bags: new Map(now.piles.map((pile) => [pile.key, bags.get(pile.key) || 0])),
  };
}

// Which piles a bag has left since the table was last shown: its front bag lifts off and goes.
export function departures(before, now) {
  if (!before) return new Set();
  const totals = new Map(now.piles.map((pile) => [pile.key, pile.total]));
  return new Set(before.piles.filter((pile) => pile.total > (totals.get(pile.key) || 0)).map((pile) => pile.key));
}

// The width and height a face has, near enough, in scene units.
export function faceSize([a, b, c, d]) {
  const long = (p, q) => Math.hypot(q[0] - p[0], q[1] - p[1]);
  return [(long(a, b) + long(d, c)) / 2, (long(a, d) + long(b, c)) / 2];
}

// The CSS transform that lays a box `wide` by `high` exactly onto a face: its four corners, top left
// first and round with the clock. A face seen at a slant is no parallelogram, so it takes a matrix3d.
export function faceMatrix([[x0, y0], [x1, y1], [x2, y2], [x3, y3]], wide, high) {
  const [dx1, dx2, sx] = [x1 - x2, x3 - x2, x0 - x1 + x2 - x3];
  const [dy1, dy2, sy] = [y1 - y2, y3 - y2, y0 - y1 + y2 - y3];
  const under = dx1 * dy2 - dx2 * dy1;
  const g = (sx * dy2 - dx2 * sy) / under;
  const h = (dx1 * sy - sx * dy1) / under;
  const n = (v) => Number(v.toFixed(8));
  return `matrix3d(${n((x1 - x0 + g * x1) / wide)},${n((y1 - y0 + g * y1) / wide)},0,${n(g / wide)},`
    + `${n((x3 - x0 + h * x3) / high)},${n((y3 - y0 + h * y3) / high)},0,${n(h / high)},0,0,1,0,${n(x0)},${n(y0)},0,1)`;
}

// ---- Fetching

async function roomPicture(hour) {
  const image = new Image();
  image.src = PICTURES + room.hours[hour];
  await image.decode();
  return image;
}

async function thingsSheet(hour) {
  const sheet = await loadSheet(THINGS[hour]);
  await sheet.image.decode();
  return sheet;
}

// stage.js's styles() goes on even when a stylesheet can't be had. Without table.css the words would
// land anywhere and things that have gone would stay, so this one waits for it.
const ownStyles = () => new Promise((resolve, reject) => {
  const link = document.createElement('link');
  link.rel = 'stylesheet';
  link.href = new URL('./table.css', import.meta.url).href;
  link.onload = () => resolve();
  link.onerror = () => { link.remove(); reject(new Error("table.css didn't load")); };
  document.head.appendChild(link);
});

// `stage` is the table's own record of its pictures, which table.js made with nothing in it:
// { node, ready, update(ui), whenReady() }. This fills it in. `ready` turns true when what it was
// told to show is on the screen, and whenReady() is called for that.
export async function createTableStage(stage) {
  const { node } = stage;
  try {
    await Promise.all([sharedStyles, ownStyles()]);
    const built = build(node);
    const loaded = new Map(); // hour -> its two pictures, on their way or here
    const pictures = (hour) => {
      if (!loaded.has(hour)) {
        const both = Promise.all([roomPicture(hour), thingsSheet(hour)]).then(([background, things]) => ({ background, things }));
        loaded.set(hour, both);
        both.catch(() => loaded.delete(hour)); // try again the next time it is wanted
      }
      return loaded.get(hour);
    };
    // The other hours come after the one on the screen, one at a time, so that dusk finds its pictures there.
    const rest = async (first) => {
      for (const hour of Object.keys(THINGS)) if (hour !== first) await pictures(hour).catch(() => {});
    };
    let wanted = '';
    let ui = null;
    let wait = RETRY_MS;
    const want = (hour) => {
      wanted = hour;
      pictures(hour).then((got) => {
        // The first pictures to come go up even if the hour has moved on: the hour wanted now follows them.
        if (wanted !== hour && built.hung()) return;
        wait = RETRY_MS;
        const first = !built.hung();
        built.hang(got, hour, !first && !calm() && !node.classList.contains('away'));
        built.show(ui);
        if (!first) return;
        openStage(node);
        requestAnimationFrame(() => requestAnimationFrame(() => { stage.ready = true; stage.whenReady(); }));
        rest(hour);
      }).catch(() => {
        // A dropped line: what is up stays (the drawing, or the last hour's pictures), and this hour
        // is asked for again in a while, the next time the table is drawn after that.
        if (wanted !== hour) return;
        setTimeout(() => { if (wanted === hour) wanted = ''; }, wait);
        wait = Math.min(wait * 2, RETRY_MS * 12);
      });
    };
    stage.update = (next) => {
      ui = next;
      const hour = hourOf(next.view.clock.window);
      if (hour !== wanted) want(hour);
      built.show(next);
    };
    stage.whenReady();
  } catch (error) {
    node.remove(); // a phone too old for this: the drawing stays
  }
}

// ---- The stage

// Puts a thing that is leaving back on the table for as long as it takes to lift off it.
function lift(parent, ghost) {
  if (!ghost.animate) return;
  parent.appendChild(ghost);
  ghost.animate([{ opacity: 1, translate: '0 0' }, { opacity: 0, translate: '0 -22px' }], { duration: 160, easing: 'ease-in', fill: 'forwards' }).onfinish = () => ghost.remove();
}

// Starts a one-off motion that a class stands for (table.css), and takes the class off after.
function settle(node) {
  node.classList.add('tb-settle');
  node.addEventListener('animationend', () => node.classList.remove('tb-settle'), { once: true });
}

// Words on a face of a thing: an SVG laid out flat, `FINE` times as large as the face, and set on it.
function words(parent, corners) {
  const [wide, high] = faceSize(corners);
  const node = make('div', 'tb-face', parent);
  node.style.width = `${(wide * FINE).toFixed(2)}px`;
  node.style.height = `${(high * FINE).toFixed(2)}px`;
  node.style.transform = faceMatrix(corners, wide * FINE, high * FINE);
  let said = null;
  return (key, draw) => {
    if (key === said) return;
    said = key;
    node.innerHTML = `<svg width="${(wide * FINE).toFixed(2)}" height="${(high * FINE).toFixed(2)}" viewBox="0 0 ${wide.toFixed(2)} ${high.toFixed(2)}">${draw(wide, high)}</svg>`;
  };
}

const text = (x, y, size, fill, said, more = '') => `<text x="${x.toFixed(2)}" y="${y.toFixed(2)}" text-anchor="middle" font-size="${size.toFixed(2)}" fill="${fill}" ${more}>${escapeHtml(said)}</text>`;

// The scale's lit window: brighter when it reads to the tenth.
const reading = ({ text: said, exact }) => (wide, high) => (
  `<rect width="${wide}" height="${high}" rx="1" fill="${exact ? '#d5f7b9' : '#98b78f'}"/>`
  + `<text x="${(wide - 2.5).toFixed(2)}" y="${(high * 0.5).toFixed(2)}" text-anchor="end" dominant-baseline="central" font-size="${(high * 1.05).toFixed(2)}" font-weight="700" fill="#1a2417" style="font-family: var(--mono)">${said}</text>`);

// The phone's screen: the time, dim on dark glass, or lit with two lines of a message, as art.phone() draws.
const screen = ({ lit, time }) => (wide, high) => (lit
  // Lit, a message has come: the time along the top and the message in a white bubble, two lines of it.
  ? `<rect width="${wide}" height="${high}" rx="2.5" fill="#5d93cf"/><rect width="${wide}" height="${high * 0.45}" rx="2.5" fill="#7fb4ee"/>`
    + text(wide / 2, high * 0.27, high * 0.2, '#f4faff', time, 'font-weight="600"')
    + `<rect x="${wide * 0.07}" y="${high * 0.36}" width="${wide * 0.74}" height="${high * 0.54}" rx="${high * 0.14}" fill="#f4f8fc"/>`
    + `<path d="M${wide * 0.15} ${high * 0.53}H${wide * 0.68}M${wide * 0.15} ${high * 0.74}H${wide * 0.5}" stroke="#26435f" stroke-width="${high * 0.085}" stroke-linecap="round"/>`
  : `<rect width="${wide}" height="${high}" rx="2.5" fill="#101318"/>`
    + text(wide / 2, high * 0.5, Math.min(10.5, high * 0.55), '#8b93a0', time, 'dominant-baseline="central" font-weight="600"'));

// A bag's label: the product, on one line or two, and the size. Never the weight. The product's name is
// in Ash's hand, as on the drawn bag (art.bag, whose sizes these are).
const label = ({ lines, size, cutDay }) => (wide, high) => {
  const two = lines.length > 1;
  const longest = Math.max(1, ...lines.map((line) => line.length));
  // With a cut day under the size, everything above it moves up and closes up.
  const rows = cutDay ? (two ? [0.25, 0.48] : [0.34]) : two ? [0.36, 0.65] : [0.5];
  const name = Math.min(high * (two ? (cutDay ? 0.27 : 0.37) : (cutDay ? 0.42 : 0.5)), (wide - 3) / (longest * 0.46));
  const sizeAt = cutDay ? (two ? 0.71 : 0.64) : two ? 0.92 : 0.86;
  const small = high * (two ? (cutDay ? 0.22 : 0.27) : (cutDay ? 0.27 : 0.32));
  return lines.map((line, i) => text(wide / 2, high * rows[i], name, '#221e18', line, 'style="font-family: var(--hand)"')).join('')
    + text(wide / 2, high * sizeAt, small, '#332c22', size, 'font-weight="600"')
    + (cutDay ? text(wide / 2, high * 0.94, small, '#221e18', `cut day ${cutDay}`, 'style="font-family: var(--hand)"') : '');
};

// The box of baggies has its name on a paper label.
const boxName = (hour) => (wide, high) => (
  `<rect width="${wide}" height="${high}" rx="1.5" fill="${{ day: '#d6ccb6', dusk: '#c29a6c', night: '#a98a62' }[hour]}"/>`
  + text(wide / 2, high / 2, Math.min(high * 0.4, (wide - 4) / 5.4), '#2a241c', 'BAGGIES', 'dominant-baseline="central" font-weight="700"'));

// One hour's layer: its room and its things, back to front.
function hourLayer(hour, { background, things }) {
  const layer = make('div', `tb-layer tb-${hour}`);
  const [left, top, wide, high] = room.view;
  const back = background.cloneNode();
  back.alt = '';
  back.decoding = 'sync';
  back.className = 'tb-room';
  back.style.cssText = `left:${left}px;top:${top}px;width:${wide}px;height:${high}px;`;
  layer.appendChild(back);

  // Boxes inside boxes, one motion to each. The outermost says where; the next is what a finger
  // sinks (data-touch, motion.js).
  const box = (parent, className = 'tb-box') => make('div', className, parent);
  const touch = (id) => { const hit = box(layer); if (id) hit.dataset.touch = id; return hit; };
  const part = (name, parent) => sprite(things, name, parent);
  const face = (name, on, parent) => words(parent, things.parts[name].faces[on]);

  part('note', touch('note'));

  const can = box(touch('can'), 'tb-box tb-lift');
  const rock = box(can);
  rock.style.transformOrigin = `${CAN_FOOT[0]}px ${CAN_FOOT[1]}px`;
  const canIn = box(rock);
  part('can', canIn);

  const supply = box(layer);
  part('baggies', supply);
  face('baggies', 'label', supply)(hour, boxName(hour));
  const loose = box(layer);
  part('baggie', loose);

  // Three places for trays, the back one first. The jar stands behind the front tray.
  const slot = () => {
    const move = box(layer);
    const hit = box(move);
    const inner = box(hit);
    let level = null;
    return {
      move,
      hit,
      inner,
      fill(name) {
        if (name === level) return;
        level = name;
        inner.replaceChildren();
        part(name, inner);
      },
    };
  };
  const [far, middle, jar, near] = [slot(), slot(), slot(), slot()];
  const trays = [near, middle, far];

  part('scissors', box(layer));

  const scale = touch('scale');
  part('scale', scale);
  const display = face('scale', 'display', scale);

  const shake = box(touch('phone'));
  const corners = things.parts.phone.faces.screen;
  const middleOf = [0, 1].map((i) => corners.reduce((sum, corner) => sum + corner[i], 0) / 4);
  shake.style.transformOrigin = `${middleOf[0]}px ${middleOf[1]}px`;
  const glow = make('i', 'tb-glow', shake);
  glow.style.transform = `translate(${middleOf[0].toFixed(1)}px, ${middleOf[1].toFixed(1)}px)`;
  part('phone', shake);
  const glass = face('phone', 'screen', shake);

  const bags = box(layer);
  let piled = '';
  const piles = new Map(); // each pile's box, by its key

  // A tray or the jar: there or not, and tapped for a closer look only if its buds have a story.
  const stand = (place, there) => {
    place.move.classList.toggle('tb-hidden', !there);
    if (there?.story) place.hit.dataset.touch = `look-${there.key}`;
    else delete place.hit.dataset.touch;
  };

  return {
    node: layer,
    apply(shows, came, left) {
      can.classList.toggle('tb-gone', !shows.can);
      rock.classList.toggle('tb-nudge', shows.nudge);
      if (came?.can) settle(canIn);
      loose.classList.toggle('tb-hidden', !shows.baggie);

      trays.forEach((place, i) => {
        const tray = shows.trays.find((one) => one.back === i);
        stand(place, tray);
        if (!tray) return;
        place.move.style.transform = `translate(${tray.move[0]}px, ${tray.move[1]}px)`;
        place.fill(`tray-${tray.level}`);
        if (came?.trays.has(tray.key)) settle(place.inner);
      });
      stand(jar, shows.jar);
      if (shows.jar) {
        jar.fill(`jar-${shows.jar.level}`);
        if (came?.jar) settle(jar.inner);
      }

      display(`${shows.scale.text}/${shows.scale.exact}`, reading(shows.scale));
      glass(`${shows.phone.lit}/${shows.phone.time}`, screen(shows.phone));
      glow.classList.toggle('tb-lit', shows.phone.lit);
      shake.classList.toggle('tb-buzz', shows.phone.buzzing);

      const now = JSON.stringify(shows.piles);
      if (now === piled) return;
      piled = now;
      // The front bag of a pile that lost one goes up and away, as if picked up.
      const lifted = [...(left || [])].map((key) => piles.get(key)).filter(Boolean).map((move) => {
        const ghost = move.cloneNode(true);
        const hit = ghost.firstChild;
        delete hit.dataset.touch;
        while (hit.childElementCount > 1) hit.firstChild.remove(); // the front bag was put in last
        return ghost;
      });
      piles.clear();
      bags.replaceChildren();
      for (const pile of shows.piles) {
        const move = box(bags);
        piles.set(pile.key, move);
        move.style.transform = `translate(${pile.move}px, 0)`;
        const hit = box(move);
        hit.dataset.touch = `bag-${pile.first}`;
        // Up to three bags, each 4 units right and up of the one in front of it. The back one first.
        for (let n = pile.count - 1; n >= 0; n -= 1) {
          const place = box(hit);
          place.style.transform = `translate(${n * 4}px, ${-n * 4}px)`;
          const bag = box(place);
          part('bag', bag);
          face('bag', 'label', bag)('label', label(pile));
          if (came?.bags.has(pile.key) && n >= came.bags.get(pile.key)) settle(bag);
        }
      }
      for (const ghost of lifted) lift(bags, ghost);
    },
  };
}

function build(node) {
  // Over every hour's layer: dust in the window's light, and the night's weak bulb.
  const dust = make('div', 'tb-dust', node);
  for (let i = 0; i < 7; i += 1) make('i', 'tb-mote', dust);
  make('div', 'tb-veil', node);
  const layers = [];
  let shown = null;

  return {
    hung: () => layers.length > 0,

    // A new hour, over the one that is up: at once, or slowly.
    hang(got, hour, slowly) {
      const layer = hourLayer(hour, got);
      node.insertBefore(layer.node, dust);
      node.dataset.hour = hour;
      if (shown) layer.apply(shown, null);
      layers.push(layer);
      // When it has covered the layers under it, they go.
      const clear = () => { for (const old of layers.splice(0, Math.max(0, layers.indexOf(layer)))) old.node.remove(); };
      if (slowly && layer.node.animate) layer.node.animate([{ opacity: 0 }, { opacity: 1 }], { duration: DUSK_MS, easing: 'linear' }).onfinish = clear;
      else clear();
    },

    show(ui) {
      if (!layers.length || !ui) return;
      const now = tableShows(ui);
      const came = arrivals(shown, now);
      const left = calm() || node.classList.contains('away') ? new Set() : departures(shown, now);
      shown = now;
      for (const layer of layers) layer.apply(now, came, left);
    },
  };
}
