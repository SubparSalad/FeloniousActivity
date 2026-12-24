// The closet as you see it: the wall and its light, the pot, the plant, the lamp, the starter kit,
// and the door that swings. closet.js still decides what can be tapped and what every tap does;
// this only shows it. Until the pictures have arrived, and on a phone that can't show them,
// closet.js goes on drawing the closet the old way, so the game never waits for this.
//
// What is where:
//   the wall         one picture, lit by the light mixer (light.js) and redrawn only when a light changes
//   the door         the same wall rendered with the door shut, cut into still pictures: the leaf, which
//                    swings on a hinge in 3D, and the four strips of wall around it
//   everything else  small pictures (stage.js) that are moved, faded and swayed by CSS (closet.css)
//
// Nothing here is a canvas the game draws on by hand: on a slow phone every such canvas has to be
// handed to the screen again for each frame the page makes, whether it changed or not.

import walls from './pictures/closet-walls.js';
import thingList from './pictures/closet-things.js';
import plantList from './pictures/plant.js';
import ROOM_LIGHT from './roomlight.js';
import { between, createMixer } from './light.js';
import { createLivePlant } from './liveplant.js';
import { seedsLeft } from './words.js';
import { potDx, potsOf, crowded, moved, lampsOf, gapOf } from './pots.js';
import { CAN_OUT } from './closet.js';
import { PICTURES, calm, loadSheet, make, openStage, over, sharedStyles, sprite, still, styles } from './stage.js';

const SOIL = { x: 190, y: 424 };        // the middle of the soil, as in closet.js
const CM = 2.5;                         // scene units to a centimeter
const HOURS = { day: 'day', orange: 'dusk', dark: 'night' }; // the view's word for the window, and roomlight.js's
const DOOR = [97, 35, 244, 459];        // the door's leaf when shut: left, top, wide, high
const OPEN_ANGLE = 97;                  // degrees it stands open at, as it was rendered
const SWING_MS = 620;
const DUSK_MS = 2600;                   // how long one time of day takes to become the next
const RAIL_Y = 43;                      // the closet rail the lamp hangs from
const CAN_FOOT = [183, 488];            // where the can stood when it was rendered
const CAN_STANDS = 109;                 // and where it stands in the game: left of the pot, inside the place you tap for it (closet.js)
const BAG_BODY = [14, 8];               // where the soil bag itself begins in its picture, past the room left for its shadow (closet.css has its size)
// How the wall is painted while its light is changing, and when it has come to rest. A phone that
// draws with a graphics chip gets the first line; one that takes longer than SLOW_MS to draw the
// wall once (light.js measures it) gets the second: less sharp, less often, in fewer steps.
//   moving: the wall's sharpness while the light moves    every: milliseconds between paintings then
//   resting: its sharpness at rest                        step: the least share of a slow change (dusk) worth a painting
const QUICK = { moving: 0.5, every: 60, resting: 1, step: 0.05 };
const SLOW = { moving: 0.3, every: 140, resting: 0.75, step: 0.25 };
const SLOW_MS = 16;
const PAINT_REST_MS = 160;              // the light counts as at rest when it hasn't changed for this long
const LAMP_RESTS = 7;                    // the lamp's light stays this far above the plant's top, however low it is pulled
const BAG_LEFT = 9;                     // the soil bag sits this much left of where it was rendered, for the same reason
const POURS_AT = [25, -51];             // the tilted can's spout, from the middle of the soil (closet.css draws the water from here)
const LAMP_SEEN = { 'lamp-high': 100, 'lamp-mid': 230, 'lamp-low': 350 }; // the height each lamp picture is seen from
const JAR_FULL = 8;                     // grams that fill the stash jar, as art.js draws it

const clamp01 = (v) => Math.max(0, Math.min(1, v));
const smooth = (from, to, v) => { const t = clamp01((v - from) / (to - from)); return t * t * (3 - 2 * t); };
const strong = ([r, g, b, share]) => [r * share, g * share, b * share];
const lightOf = (hour) => Object.fromEntries(Object.entries(ROOM_LIGHT[hour]).map(([name, light]) => [name, strong(light)]));
const blend = (a, b, share) => Object.fromEntries(Object.keys(a).map((name) => [name, a[name].map((v, i) => v + (b[name][i] - v) * share)]));
const LAMP = strong(ROOM_LIGHT.lamp);

// Puts a grow lamp's light on the wall into `light`: its pictures for where it hangs and how high.
// `place` is 'lamp' for the one lamp in the middle, 'left' or 'right' for one of a pair (closet.py).
function lampLight(light, place, cm, share) {
  for (const [index, part] of between(walls.lampHeights, cm)) light[`${place}${index}`] = LAMP.map((v) => v * part * share);
}

// `stage` is the closet's own record of its pictures, which closet.js made with nothing in it:
// { node, ready, update(ui), topY(), whenReady() }. This fills it in. update() is good to call from
// the moment the pictures have come; `ready` turns true a moment later, when what it was told to
// show is really on the screen, and whenReady() is called for both.
export async function createClosetStage(stage) {
  const { node } = stage;
  const mixer = createMixer();
  try {
    const [things, plantPictures] = await Promise.all([
      loadSheet(thingList), loadSheet(plantList),
      mixer.add('closet', walls.targets.closet, PICTURES), mixer.add('closet-shut', walls.targets['closet-shut'], PICTURES),
      mixer.add('closet-kit', walls.targets['closet-kit'], PICTURES),
      sharedStyles, styles('closet.css'),
    ]);
    const built = build(node, things, plantPictures, mixer);
    openStage(node);
    let told = false;
    stage.topY = built.topY;
    stage.update = (ui) => {
      built.update(ui);
      if (told) return;
      told = true;
      // The leaves' pictures are made off to the side, and the wall is painted at the next frame: wait for both.
      const twoFrames = () => new Promise((resolve) => { requestAnimationFrame(() => requestAnimationFrame(resolve)); });
      built.settled().then(twoFrames, twoFrames).then(() => { stage.ready = true; stage.whenReady(); });
    };
    stage.whenReady();
  } catch (error) {
    // The pictures didn't come (no signal, or a phone too old for them): the drawing stays.
    node.remove();
  }
}

// Plays a one-off motion that a class stands for (closet.css), from its start, and takes the class off after.
function replay(node, name, ms) {
  node.classList.remove(name);
  void node.offsetWidth;
  node.classList.add(name);
  clearTimeout(node[`${name}Timer`]);
  node[`${name}Timer`] = setTimeout(() => node.classList.remove(name), ms);
}

function build(node, things, plantPictures, mixer) {
  const open = walls.targets.closet;
  const shut = walls.targets['closet-shut'];
  const [left, top, wide, high] = walls.view;

  // ---- The wall, and the door over it
  mixer.node.className = 'wall';
  mixer.node.style.cssText = `left:${left}px;top:${top}px;width:${wide}px;height:${high}px;`;
  node.appendChild(mixer.node);
  const inside = make('div', 'inside', node);
  // The shut closet is one rendered picture. The door's leaf is cut out of it, to swing, and what
  // is left around the leaf is cut into four strips, so that the hole needs no cutting at all.
  const shutBox = [shut.at[0], shut.at[1], shut.size[0] / shut.per, shut.size[1] / shut.per];
  const [doorLeft, doorTop, doorWide, doorHigh] = DOOR;
  const around = make('div', 'door-rest', node);
  const pieces = [
    [shutBox[0], shutBox[1], shutBox[2], doorTop - shutBox[1]],                                         // above the door
    [shutBox[0], doorTop, doorLeft - shutBox[0], doorHigh],                                             // left of it
    [doorLeft + doorWide, doorTop, shutBox[0] + shutBox[2] - doorLeft - doorWide, doorHigh],            // right of it
    [shutBox[0], doorTop + doorHigh, shutBox[2], shutBox[1] + shutBox[3] - doorTop - doorHigh],         // the floor before it
  ].map((box) => ({ box, picture: still(around, 'strip', box, shut.per) }));
  const hinge = make('div', 'door-swing', node);
  const leaf = still(hinge, 'door-leaf', DOOR, shut.per);
  pieces.push({ box: DOOR, picture: leaf });

  // ---- What stands in the closet, back to front
  // The wall's pictures have nothing where a third pot will stand. The corner with the shelf and the starter
  // kit's box is a picture of its own, lit like the wall and laid over it, until the soil, the seeds and the
  // jar move to the table. Its left and top edges fade out, so no seam shows where it ends.
  const kitWall = walls.targets['closet-kit'];
  const corner = still(inside, 'strip', [kitWall.at[0], kitWall.at[1], kitWall.size[0] / kitWall.per, kitWall.size[1] / kitWall.per], kitWall.per);
  const fade = 'linear-gradient(to right, transparent, #000 14px), linear-gradient(to bottom, transparent, #000 24px)';
  Object.assign(corner.node.style, { webkitMaskImage: fade, maskImage: fade, webkitMaskComposite: 'source-in', maskComposite: 'intersect' });
  const kit = {};
  for (const name of ['soil-bag', 'seeds']) { kit[name] = make('div', `kit ${name}`, inside); sprite(things, name, make('div', 'wiggle', kit[name]), [name === 'soil-bag' ? BAG_LEFT : 0, 0]); }
  const jars = [1, 2, 3].map((level) => sprite(things, `jar-${level}`, make('div', 'kit jar', inside)).parentNode);
  // Each pot is a set of its own, rendered for the middle one and moved to where it stands. They go
  // in under the lamp's light, so the light lies over every one of them.
  const units = new Map();
  const under = make('div', 'pots', inside);
  const potUnit = (key) => {
    if (units.has(key)) return units.get(key);
    const unit = make('div', 'pot-unit', under);
    unit.dataset.pot = key; // motion.js finds one pot's pictures by it
    const pot = make('div', 'pot', unit);
    sprite(things, 'pot-empty', pot);
    const soil = { dry: sprite(things, 'pot-dry', pot), wet: sprite(things, 'pot-wet', pot), soaked: sprite(things, 'pot-soaked', pot) };
    for (const [kind, picture] of Object.entries(soil)) picture.classList.add('soil', kind);
    const dimple = make('div', 'dimple', pot);
    // What is only seen for a moment: the bag tipped over the pot, the soil running out of it, the
    // dust that rises, and the seed on its way down. closet.css plays them when the pot says so.
    const bag = things.parts['soil-bag'];
    const tipping = make('div', 'tipping', pot);
    sprite(things, 'soil-bag', make('div', 'bag-body', tipping), [bag.stands[0] + BAG_BODY[0], bag.stands[1] + BAG_BODY[1]]);
    make('div', 'soil-stream', pot);
    for (let i = 0; i < 3; i += 1) make('i', `puff p${i}`, pot);
    make('i', 'seed-drop', pot);
    // Water that has run through: three drops off the bottom of a pot that got too much.
    for (let i = 1; i <= 3; i += 1) make('i', `seep seep-${i}`, pot);
    const plantSpot = make('div', 'plant-spot', unit);
    plantSpot.style.cssText = `left:${SOIL.x}px;top:${SOIL.y}px;`;
    const plant = createLivePlant(plantPictures);
    plantSpot.appendChild(plant.node);
    const made = { unit, pot, soil, dimple, plant, soiled: false, planted: false, first: true };
    units.set(key, made);
    return made;
  };
  potUnit('Pot1');
  const canSpot = make('div', 'kit can', inside);
  sprite(things, 'can', make('div', 'wiggle', canSpot), [CAN_FOOT[0] - CAN_STANDS, 0]);
  // A grow lamp: what it hangs from, itself, and what its light does in the air. A pair is two of these,
  // and each goes in at the same depth: cords behind the kit, the rest under the can.
  const rigs = [];
  const rig = () => {
    const behind = (tag, name, before) => { const node = make(tag, name, inside); inside.insertBefore(node, before); return node; };
    const cords = [-30, 30].map((dx) => { const cord = behind('div', 'cord', kit['soil-bag']); cord.style.top = `${RAIL_Y}px`; return [cord, dx]; });
    const [beam, pool, glare, dust, lamp] = ['beam', 'pool', 'glare', 'dust', 'lamp'].map((name) => behind('div', name, canSpot));
    for (let i = 0; i < 9; i += 1) make('i', `mote m${i}`, dust);
    lamp.dataset.touch = rigs.length ? 'lamp2' : 'lamp'; // a press moves the one pressed (motion.js)
    const views = Object.fromEntries(Object.entries(LAMP_SEEN).map(([name, seenY]) => [name, sprite(things, name, lamp, [0, seenY])]));
    const all = [...cords.map(([cord]) => cord), beam, pool, glare, dust, lamp];
    rigs.push({ cords, beam, pool, glare, dust, lamp, views, show: (on) => { for (const node of all) node.style.display = on ? '' : 'none'; } });
  };
  rig();
  const pourAt = make('div', 'pour-at', inside); // moved to the pot being watered
  const pouring = make('div', 'pouring', pourAt);
  const spout = things.parts['can-pour'].spout;
  sprite(things, 'can-pour', pouring, spout);
  // The water, from the spout to the soil: a still run, bright drops racing down it, and three
  // that jump where it lands. Each is a thing of its own that the phone moves by itself; drawn as
  // a moving dashed line, the page had to redo the whole drawing for every frame of it.
  const stream = make('div', 'water', pourAt);
  stream.style.cssText = `left:${SOIL.x + POURS_AT[0]}px;top:${SOIL.y + POURS_AT[1]}px;`;
  make('i', 'run', stream);
  for (let i = 0; i < 6; i += 1) make('i', `drop w${i}`, stream);
  for (let i = 1; i <= 3; i += 1) make('i', `splash s${i}`, stream);

  // ---- The light
  const pace = mixer.cost('closet', lightOf('day')) > SLOW_MS ? SLOW : QUICK;
  const now = { hour: '', room: null, lamps: [], lampShare: -1, lit: true, swing: -1, opened: null, first: true, grew: '', glow: false, poured: false };
  let stopDusk = null;
  let stopSwing = null;
  const dirty = { wall: false, door: false, queued: false, coarse: false, last: 0, rest: 0 };

  const paint = () => {
    dirty.queued = false;
    dirty.last = performance.now();
    if (dirty.door) {
      // The shut closet is drawn where the wall shows, its pieces are cut out of it, and the wall is put back below.
      const made = mixer.draw('closet-shut', { ...now.room, leak: LAMP.map((v) => v * Math.max(1, now.lamps.length)) });
      if (made) {
        for (const { box, picture } of pieces) {
          picture.take(made.canvas, made.x + (box[0] - shut.at[0]) * shut.per, made.y + (box[1] - shut.at[1]) * shut.per, box[2] * shut.per, box[3] * shut.per);
        }
      }
      dirty.wall = true;
    }
    if (dirty.wall) {
      const light = { ...now.room };
      if (now.lit && now.lampShare > 0.004) {
        const pair = now.lamps.length > 1;
        for (const one of now.lamps) lampLight(light, pair ? (one.sideCm < 0 ? 'left' : 'right') : 'lamp', one.heightCm, now.lampShare);
      }
      // The corner is drawn on the same canvas, cut out at once, and the wall is drawn over it again.
      // It has no pictures for a pair, and with one it is out of the way (pots.js).
      const cut = now.lamps.length > 1 ? null : mixer.draw('closet-kit', light);
      if (cut) corner.take(cut.canvas, cut.x, cut.y, cut.width, cut.height);
      mixer.show('closet', light, 1, dirty.coarse ? pace.moving : pace.resting);
    }
    dirty.wall = dirty.door = false;
  };
  // Painting the wall is the dearest thing the closet does. So while its light is on the move (the
  // door swinging, the lamp being dragged, dusk coming on) it is painted coarse and not too often,
  // and once more, sharp, when the light has come to rest. Nobody sees the difference in a moving light.
  const queue = () => {
    if (dirty.queued) return;
    dirty.queued = true;
    const wait = dirty.coarse ? Math.max(0, pace.every - (performance.now() - dirty.last)) : 0;
    if (wait > 4) setTimeout(() => requestAnimationFrame(paint), wait); else requestAnimationFrame(paint);
  };
  const repaint = (what, moving = false) => {
    dirty[what] = true;
    if (moving) {
      dirty.coarse = true;
      clearTimeout(dirty.rest);
      dirty.rest = setTimeout(() => { dirty.coarse = false; dirty.wall = true; queue(); }, PAINT_REST_MS);
    }
    queue();
  };
  mixer.onRestore(() => { repaint('wall'); repaint('door'); });

  // The door at `share` of the way open: 0 shut, 1 open. The leaf turns on its hinge, the lamp's
  // light comes out across the floor as it goes, and at the end the rendered open door takes over.
  const swingTo = (share) => {
    now.swing = share;
    const eased = share * share * (3 - 2 * share);
    leaf.node.style.transform = `rotateY(${(eased * OPEN_ANGLE).toFixed(2)}deg)`;
    leaf.node.style.opacity = 1 - smooth(0.86, 1, share);
    around.style.opacity = 1 - smooth(0.5, 0.96, share);
    hinge.style.visibility = around.style.visibility = share >= 1 ? 'hidden' : 'visible';
    inside.classList.toggle('shut', share <= 0);
    if (Math.abs(eased - now.lampShare) > 0.03 || share <= 0 || share >= 1) { now.lampShare = eased; repaint('wall', share > 0 && share < 1); }
  };

  const lampTo = ({ cords, beam, pool, glare, dust, lamp, views }, dx, heightCm, gapCm, bestCm, burnCm, topY) => {
    const x = SOIL.x + dx;
    // The lamp hangs where the game says, but never lower than the top of the plant: it would rest on it.
    const y = Math.min(SOIL.y - heightCm * CM, SOIL.y + Math.min(topY, 0) - LAMP_RESTS);
    lamp.style.transform = dx ? `translate(${dx}px, ${y.toFixed(1)}px)` : `translateY(${y.toFixed(1)}px)`;
    views['lamp-high'].style.opacity = 1 - smooth(150, 185, y);
    views['lamp-mid'].style.opacity = smooth(150, 185, y) * (1 - smooth(275, 310, y));
    views['lamp-low'].style.opacity = smooth(275, 310, y);
    for (const [cord, off] of cords) {
      cord.style.left = `${x + off}px`;
      cord.style.transform = `scaleY(${Math.max(1, y - 19 - RAIL_Y).toFixed(1)})`;
    }
    // What the light does in the air and on the plant says how far the lamp is: a wide soft pool
    // from far off, tight and bright close by, and a harsh white glare when it is close enough to burn.
    const landing = SOIL.y + Math.min(topY, 0);
    const gap = Math.max(4, gapCm);
    const reach = Math.max(22, Math.min(125, 18 + gap * 0.95));
    const strength = Math.max(0.3, Math.min(1.5, (bestCm / gap) ** 1.2));
    const harsh = gap < burnCm ? clamp01(0.55 + (burnCm - gap) / burnCm) : 0;
    beam.style.transform = `translate(${x}px,${y.toFixed(1)}px) scale(${(0.55 + reach / 125 * 0.6).toFixed(3)},${(Math.max(8, SOIL.y - y) / 100).toFixed(3)})`;
    beam.style.opacity = (0.5 + 0.3 * strength).toFixed(2);
    pool.style.transform = `translate(${x}px,${landing.toFixed(1)}px) scale(${(reach / 100).toFixed(3)})`;
    pool.style.opacity = Math.min(1, 0.3 + 0.45 * strength).toFixed(2);
    glare.style.transform = `translate(${x}px,${landing.toFixed(1)}px) scale(${(reach / 100).toFixed(3)})`;
    glare.style.opacity = harsh.toFixed(2);
    dust.style.transform = dx ? `translate(${dx}px, ${y.toFixed(1)}px)` : `translateY(${y.toFixed(1)}px)`;
  };

  return { topY: (key = 'Pot1') => SOIL.y + (units.get(key)?.plant.topY ?? 0), update, settled: () => Promise.all([...units.values()].map((one) => one.plant.settled())), pace };

  function update(ui) {
    const { view, page, rules } = ui;
    const pots = potsOf(view);
    const mine = view.potKey || 'Pot1';
    const first = now.first;
    now.first = false;

    // The hour. It comes on slowly, unless the game was just loaded or motion is turned down.
    const hour = HOURS[view.clock.window] || 'night';
    if (hour !== now.hour) {
      const from = now.room;
      const to = lightOf(hour);
      now.hour = hour;
      if (stopDusk) stopDusk();
      if (!from || first || calm() || node.classList.contains('away')) { now.room = to; repaint('wall'); if (now.swing < 1) repaint('door'); } else {
        let drawn = 0;
        stopDusk = over(DUSK_MS, (share) => {
          if (share < 1 && share - drawn < pace.step) return;   // twenty steps are plenty for a change this slow
          drawn = share;
          now.room = blend(from, to, share);
          repaint('wall', share < 1);
          if (now.swing < 1) repaint('door');
        });
      }
    }

    // The door.
    const opened = Boolean(view.closet.opened);
    if (opened !== now.opened) {
      const before = now.opened;
      now.opened = opened;
      if (stopSwing) stopSwing();
      if (opened === false || before === null) repaint('door');
      if (before === null || calm()) swingTo(opened ? 1 : 0);
      else {
        const start = now.swing;
        stopSwing = over(SWING_MS * Math.abs((opened ? 1 : 0) - start), (share) => swingTo(start + ((opened ? 1 : 0) - start) * share));
      }
    }
    leaf.node.classList.toggle('nudge', page.nudge === 'OpenCloset');

    // A pot taken away in the Sandbox, or a new run with fewer.
    for (const [key, one] of units) if (!pots.some((each) => each.key === key)) { one.unit.remove(); units.delete(key); }

    // The plants: leaf by leaf (liveplant.js).
    const grew = page.grew ? `${view.clock.day}/${page.grew.from}` : '';
    const pours = Boolean(page.pouring && page.held === 'can');
    for (const each of pots) {
      const one = potUnit(each.key);
      const look = each.pot;
      const here = each.key === mine;
      if (one.first) one.plant.show(look, 'now');
      else if (here && grew && grew !== now.grew) {
        // A night's growth: from last night's height to this morning's, slowly.
        one.plant.show({ ...look, heightCm: look.heightCm * page.grew.from }, 'now');
        one.plant.show(look, 'grow');
      } else one.plant.show(look, '');
      if (here && page.stageGlow && !now.glow) one.plant.react('cheer');
      if (here && pours && !now.poured) one.plant.react('perk');
    }
    now.grew = grew;
    now.glow = Boolean(page.stageGlow);
    now.poured = pours;

    // The lamp, and its light on the wall.
    const lamps = lampsOf(view);
    // The timer's dark hours: the lamp hangs there unlit, with no beam and no pool under it.
    const lit = view.lamp.on !== false;
    if (lit !== now.lit) { now.lit = lit; inside.classList.toggle('lamp-off', !lit); repaint('wall'); }
    if (lamps.length !== now.lamps.length || lamps.some((one, i) => Math.abs(one.heightCm - now.lamps[i].heightCm) > 0.05)) {
      const moved = lamps.length === now.lamps.length;
      const hung = now.lamps.length > 0 && !moved; // a lamp more or less: the shut door's light changes too
      now.lamps = lamps.map(({ sideCm, heightCm }) => ({ sideCm, heightCm }));
      repaint('wall', moved);
      if (hung && now.swing < 1) repaint('door');
    }
    // The lamp stops on the tallest plant.
    while (rigs.length < lamps.length) rig();
    const top = Math.min(0, ...pots.map((each) => (each.pot.planted ? potUnit(each.key).plant.topY : 0)));
    rigs.forEach((one, i) => {
      one.show(i < lamps.length);
      if (i < lamps.length) lampTo(one, potDx(lamps[i]), lamps[i].heightCm, gapOf(view, lamps[i]), rules.lamp.bestGapCm || 40, rules.lamp.burnGapCm || 25, top);
    });

    for (const each of pots) {
      const one = potUnit(each.key);
      const look = each.pot;
      const { unit, pot, soil, dimple } = one;
      const dx = potDx(each);
      unit.style.transform = dx ? `translateX(${dx}px)` : '';
      unit.style.setProperty('--dx', `${dx}px`);
      // The bag tips from where it stands (closet.css).
      unit.style.setProperty('--bag-x', `${276 + moved(view, 'soil')[0]}px`);
      unit.style.setProperty('--bag-y', `${295 + moved(view, 'soil')[1]}px`);
      unit.classList.toggle('mine', each.key === mine); // the pot in hand: the one that lifts (parts/potlift.js)
      // Dry soil is pale and wet soil nearly black: that is the water meter.
      const water = clamp01(look.soilWater);
      // Soil going in and a seed going down are worth watching, once, as they happen.
      if (!one.first && !calm()) {
        if (look.soil && !one.soiled) { replay(unit, 'filling', 1300); replay(inside, 'bag-out', 1300); }
        if (look.planted && !one.planted) replay(unit, 'sowing', 900);
      }
      one.first = false;
      one.soiled = Boolean(look.soil);
      one.planted = Boolean(look.planted);
      pot.classList.toggle('filled', Boolean(look.soil));
      // In steps of a fiftieth: while water is poured the number changes at every tick, and each
      // change that reaches the page starts a new fade there.
      soil.dry.style.opacity = look.soil ? 1 : 0;
      soil.wet.style.opacity = look.soil ? (Math.round(Math.min(1, water * 1.25) ** 0.9 * 50) / 50).toFixed(2) : 0;
      soil.soaked.style.opacity = !look.soil ? 0 : look.dripping ? 1 : look.rootsSoaked ? 0.8 : 0;
      dimple.classList.toggle('sown', look.stage === 'Seed');
      pot.classList.toggle('dripping', Boolean(look.soil && look.dripping));
    }
    pourAt.style.transform = view.potDx ? `translateX(${view.potDx}px)` : '';

    // The kit on its shelf and box, and the can.
    kit['soil-bag'].classList.toggle('taken', page.held === 'soil');
    kit['soil-bag'].firstChild.classList.toggle('nudge', page.nudge === 'FillPot');
    kit.seeds.classList.toggle('taken', page.held === 'seeds');
    kit.seeds.classList.toggle('spent', seedsLeft(view) < 1);
    kit.seeds.firstChild.classList.toggle('nudge', page.nudge === 'PlantSeed');
    const stash = view.trays.find((t) => t.where === 'closet');
    const level = stash ? Math.max(1, Math.min(3, Math.ceil((stash.grams / JAR_FULL) * 3))) : 0;
    jars.forEach((jar, i) => jar.classList.toggle('taken', level !== i + 1));
    const canHere = page.canAt === 'closet' && page.held !== 'can';
    canSpot.classList.toggle('taken', !canHere);
    canSpot.style.transform = pots.length > 1 ? `translateX(${CAN_OUT - CAN_STANDS}px)` : '';
    // With three pots the corner goes, and what stood on it is on the floor (pots.js).
    const shift = (thing) => { const [x, y] = moved(view, thing); return x || y ? `translate(${x}px, ${y}px)` : ''; };
    corner.node.style.visibility = crowded(view) ? 'hidden' : '';
    kit['soil-bag'].style.transform = shift('soil');
    kit.seeds.style.transform = shift('seeds');
    for (const jar of jars) jar.style.transform = shift('stash');
    canSpot.firstChild.classList.toggle('nudge', page.nudge === 'FirstWatering');
    pouring.classList.toggle('on', pours);
    stream.classList.toggle('on', pours);
  }
}
