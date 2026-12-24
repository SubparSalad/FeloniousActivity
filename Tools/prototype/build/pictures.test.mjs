// The rendered pictures of the browser game: the light that is worked out on the phone
// (web/light.js), the shape of the plant (web/plantshape.js), and the lists that say where
// every thing is on its picture (web/pictures/). No browser and no game core needed, so it
// runs on the source folder as well as the built one.
//
// What it can't check is how the closet looks: that takes a browser and eyes. docs/look/visual-style.md
// says how to look.
//
// Usage: node pictures.test.mjs [web folder]

import { existsSync, readdirSync, readFileSync } from 'node:fs';
import { fileURLToPath, pathToFileURL } from 'node:url';
import { resolve } from 'node:path';
import { AT_FIRST_TOUCH, atFirstTouch } from './first-touch.mjs';

const folder = resolve(process.argv[2] || 'Tools/prototype/web');
const load = async (name) => (await import(pathToFileURL(`${folder}/${name}`)));
const { SLOTS, between, tone } = await load('light.js');
const { BURN_STEPS, SHADE_STEPS, YELLOW_STEPS, plantParts } = await load('plantshape.js');
const walls = (await load('pictures/closet-walls.js')).default;
const things = (await load('pictures/closet-things.js')).default;
const plant = (await load('pictures/plant.js')).default;
const roomLight = (await load('roomlight.js')).default;

const check = (true_, what) => { if (!true_) throw new Error(what); };
const near = (got, wanted, what, by = 0.0006) => check(Math.abs(got - wanted) <= by, `${what}: ${got}, not ${wanted}`);

// ---- Plants to try: every height, at every stage of health

const STAGES = [[0, 'Seed'], [3, 'Seedling'], [9, 'Vegetative'], [55, 'Flowering'], [66, 'Ripe'], [70, 'Overripe']];
const stageAt = (cm) => STAGES.filter(([from]) => cm >= from).pop()[1];
const healthy = (cm, more = {}) => ({ stage: stageAt(cm), size: Math.min(1, cm / 70), heightCm: cm, budFill: cm >= 55 ? Math.min(1.1, (cm - 50) / 20) : 0, ...more });
const HEIGHTS = [0, 2, 4, 9, 15, 22, 30, 40, 52, 60, 68, 85, 100, 130];
const TROUBLES = [{}, { droop: 0.5 }, { droop: 1 }, { yellowing: 0.3 }, { yellowing: 1 }, { tipBurn: 0.6 }, { tipBurn: 1 }, { legginess: 1 },
  { droop: 0.7, yellowing: 0.6, tipBurn: 0.4, legginess: 0.5 }, { stage: 'Dead' }];
const looks = [];
for (const cm of HEIGHTS) for (const trouble of TROUBLES) looks.push(healthy(cm, trouble));
// What the page could hand over on a bad day: nothing, nonsense, and numbers out of range.
const ODD = [{}, { stage: 'Vegetative' }, { stage: 'Ripe', heightCm: NaN, size: NaN }, { stage: 'Flowering', heightCm: -5, budFill: 9, droop: 4, yellowing: -2, tipBurn: 7, legginess: 3 },
  { stage: 'Nothing', heightCm: 40 }, { stage: 'Vegetative', heightCm: 1e6 }];

const everyPart = (parts) => [...parts.stem, ...parts.sprays, ...parts.leaves, ...parts.twigs, ...parts.buds];
const lookOf = (leaf) => `${leaf.picture}/${leaf.fine}/${leaf.yellow}/${leaf.burn}/${leaf.shade}`;

// ---- Picture files

// A picture kept in Git LFS is a few lines of text until "git lfs pull" fetches it.
const LFS = /^version https:\/\/git-lfs\.github\.com\/spec\/v1\n/;
// How wide and high a WebP picture is, from its first bytes. Null when it can't be told.
function webpSize(bytes) {
  if (bytes.length < 30 || bytes.toString('latin1', 0, 4) !== 'RIFF' || bytes.toString('latin1', 8, 12) !== 'WEBP') return null;
  const kind = bytes.toString('latin1', 12, 16);
  if (kind === 'VP8X') return [1 + bytes.readUIntLE(24, 3), 1 + bytes.readUIntLE(27, 3)];
  if (kind === 'VP8 ') return [bytes.readUInt16LE(26) & 0x3fff, bytes.readUInt16LE(28) & 0x3fff];
  if (kind === 'VP8L') { const bits = bytes.readUInt32LE(21); return [1 + (bits & 0x3fff), 1 + ((bits >> 14) & 0x3fff)]; }
  return null;
}
function pictureIs(file, size, what) {
  const path = `${folder}/pictures/${file}`;
  check(existsSync(path), `${what}: the picture ${file} isn't in pictures/`);
  const bytes = readFileSync(path);
  if (LFS.test(bytes.toString('latin1', 0, 60))) return; // not fetched here: its list can't be checked against it
  const real = webpSize(bytes);
  check(real, `${what}: ${file} isn't a WebP picture`);
  check(real[0] === size[0] && real[1] === size[1], `${what}: ${file} is ${real.join(' by ')}, and its list says ${size.join(' by ')}`);
}
const inside = (at, size, sheet) => at[0] >= 0 && at[1] >= 0 && at[0] + size[0] <= sheet[0] && at[1] + size[1] <= sheet[1];

const tests = {
  // ---- The light

  'the light turns into the colors the render tools make of it'() {
    // From Tools/browser-art/tone.py: tone([r, g, b]) for each of these. Change the curve in one and
    // the loose things (rendered there) no longer sit right on the walls (lit here).
    const SHARED = [
      [[0, 0, 0], [0, 0, 0]], [[0.05, 0.05, 0.05], [0.2425, 0.2425, 0.2425]], [[0.18, 0.18, 0.18], [0.5486, 0.5486, 0.5486]],
      [[0.5, 0.4, 0.3], [0.8025, 0.7562, 0.6875]], [[1.0, 0.8, 0.55], [0.899, 0.8791, 0.8365]], [[2.5, 2.0, 1.4], [0.9658, 0.9607, 0.9501]],
      [[8, 6, 4], [0.9989, 0.9971, 0.9935]], [[0.02, 0.3, 0.9], [0.126, 0.6875, 0.8935]],
    ];
    for (const [light, wanted] of SHARED) tone(light).forEach((v, i) => near(v, wanted[i], `tone(${light})[${i}]`));
    tone([0.5, 0.4, 0.3], 0.6).forEach((v, i) => near(v, [0.6875, 0.6285, 0.5486][i], `tone at exposure 0.6 [${i}]`));
    tone([-1, -0.5, 0]).forEach((v) => check(v === 0, 'light below nothing is nothing'));
  },

  'the phone, the fallback and the render tools use one curve'() {
    // The same numbers have to stand in the shader, in tone() beside it and in tone.py.
    const source = readFileSync(`${folder}/light.js`, 'utf8');
    const shader = source.slice(source.indexOf('const FRAGMENT'), source.indexOf('export function tone'));
    for (const number of ['2.51', '0.03', '2.43', '0.59', '0.14', '0.2126, 0.7152, 0.0722', 'smoothstep(0.55, 1.0, gray) * 0.6', '1.0 / 2.2']) {
      check(shader.includes(number), `the shader in light.js no longer has ${number} in it`);
    }
    const tools = fileURLToPath(new URL('../../browser-art/tone.py', import.meta.url));
    if (!existsSync(tools)) return; // run on a folder away from the repository
    const python = readFileSync(tools, 'utf8');
    for (const number of ['2.51', '0.03', '2.43', '0.59', '0.14', '0.2126, 0.7152, 0.0722', '0.55', '0.45', '0.6', 'GAMMA = 2.2']) {
      check(python.includes(number), `Tools/browser-art/tone.py no longer has ${number} in it`);
    }
  },

  'a lamp between two rendered heights is shared between them'() {
    const heights = walls.lampHeights;
    check(heights.length >= 2 && heights.every((h, i) => i === 0 || h > heights[i - 1]), 'the lamp heights go up');
    for (let cm = heights[0] - 20; cm <= heights[heights.length - 1] + 20; cm += 0.7) {
      const shares = between(heights, cm);
      check(shares.length >= 1 && shares.length <= 2, `at ${cm} cm: one or two lamps, not ${shares.length}`);
      near(shares.reduce((sum, [, share]) => sum + share, 0), 1, `at ${cm} cm the shares add up to one`, 1e-9);
      for (const [index, share] of shares) check(Number.isInteger(index) && index >= 0 && index < heights.length && share > 0, `at ${cm} cm: lamp ${index}, share ${share}`);
      if (shares.length === 2) check(shares[1][0] === shares[0][0] + 1 && heights[shares[0][0]] <= cm && cm <= heights[shares[1][0]], `at ${cm} cm: the two lamps are the ones it hangs between`);
    }
    for (const [i, h] of heights.entries()) check(between(heights, h).length === 1 && between(heights, h)[0][0] === i, `at exactly ${h} cm: that lamp alone`);
  },

  'every hour of the room has a light for every window and bulb in the pictures'() {
    for (const hour of ['day', 'dusk', 'night']) {
      check(roomLight[hour], `roomlight.js has no ${hour}`);
      for (const [name, light] of Object.entries(roomLight[hour])) {
        check(Array.isArray(light) && light.length === 4 && light.every((v) => Number.isFinite(v) && v >= 0), `${hour}, ${name}: a color and a strength`);
        if (name === 'sky') continue;
        for (const [target, entry] of Object.entries(walls.targets)) check(entry.lights[name], `${hour}: nothing in ${target} is lit by "${name}"`);
      }
    }
    check(roomLight.lamp.length === 4 && roomLight.lamp.every((v) => Number.isFinite(v) && v > 0), 'the grow lamp has a color and a strength');
  },

  'no more lights shine at once than the mixer has room for'() {
    for (const hour of ['day', 'dusk', 'night']) {
      const on = Object.entries(roomLight[hour]).filter(([name, light]) => name !== 'sky' && light[3] > 0).length;
      // The grow lamp fades between two of its rendered heights (closet), or leaks under the door (closet shut).
      check(on + 2 <= SLOTS, `${hour}: ${on} lights and the grow lamp's two are more than the mixer's ${SLOTS}`);
    }
  },

  // ---- The lists of the pictures

  'the walls are where their lists say'() {
    const [left, top, wide, high] = walls.view;
    for (const [name, entry] of Object.entries(walls.targets)) {
      check(entry.per > 0 && entry.ka > 0, `${name}: per and ka`);
      check(entry.at[0] >= left && entry.at[1] >= top && entry.at[0] + entry.size[0] / entry.per <= left + wide && entry.at[1] + entry.size[1] / entry.per <= top + high, `${name}: lies inside the view`);
      for (const [lamp, [x, y, most]] of Object.entries(entry.lights)) {
        check(inside([x, y], entry.tile, entry.sheet), `${name}, ${lamp}: its light is on the sheet`);
        check(most > 0, `${name}, ${lamp}: shines`);
      }
      for (const [lamp, at] of Object.entries(entry.dim || {})) {
        check(entry.lights[lamp], `${name}: a dim picture for "${lamp}", which isn't a light`);
        check(inside(at, entry.dimTile, entry.dimSheet), `${name}, ${lamp}: its dim picture is on the sheet`);
      }
      pictureIs(entry.a, entry.size, name);
      pictureIs(entry.l, entry.sheet, name);
      if (entry.d) pictureIs(entry.d, entry.dimSheet, name);
    }
    walls.lampHeights.forEach((_, i) => check(walls.targets.closet.lights[`lamp${i}`], `the closet has a picture of the lamp at height ${i}`));
    check(walls.targets['closet-shut'].lights.leak, 'the shut closet has the light that leaks under the door');
  },

  'every thing the closet shows is on its sheet'() {
    // The names closetstage.js asks for.
    const SHOWN = ['pot-empty', 'pot-dry', 'pot-wet', 'pot-soaked', 'can', 'can-pour', 'soil-bag', 'seeds', 'jar-1', 'jar-2', 'jar-3', 'lamp-high', 'lamp-mid', 'lamp-low'];
    for (const name of SHOWN) check(things.parts[name], `closet-things.js has no "${name}"`);
    for (const [name, part] of Object.entries(things.parts)) {
      check(inside(part.at, part.size, things.size), `${name}: lies on the sheet`);
      check(part.per > 0 && part.stands.every(Number.isFinite), `${name}: says where it stands`);
    }
    check(things.parts['can-pour'].spout.every(Number.isFinite), 'the tilted can says where its spout is');
    pictureIs(things.file, things.size, 'closet-things.js');
  },

  'every leaf and bud a plant can have is on the sheet'() {
    for (const [name, part] of Object.entries(plant.parts)) check(inside(part.at, part.size, plant.size), `${name}: lies on the sheet`);
    pictureIs(plant.file, plant.size, 'plant.js');
    for (const look of [...looks, ...ODD]) {
      for (const detail of ['full', 'light']) {
        const parts = plantParts(look, detail);
        for (const leaf of parts.leaves) check(plant.parts[leaf.picture], `a ${look.stage} plant of ${look.heightCm} cm wants the leaf "${leaf.picture}", which plant.js doesn't have`);
        for (const bud of parts.buds) {
          // The top bud ripens before your eyes: liveplant.js shows all three of its pictures.
          for (const ripeness of bud.in ? [bud.ripeness] : ['young', 'ripe', 'over']) check(plant.parts[`bud-${bud.shape}-${ripeness}`], `no picture "bud-${bud.shape}-${ripeness}"`);
        }
      }
    }
    // A burnt leaf is burnt from the end of each finger: the leaf pictures have to say where those are.
    for (const [name, part] of Object.entries(plant.parts)) if (/^leaf\d/.test(name)) check(Array.isArray(part.tips) && part.tips.length > 0, `${name}: says where its finger tips are`);
  },

  // ---- The stylesheets

  'no other stylesheet reaches into a stage'() {
    // The things on a stage have plain names: .lamp, .pot, .leaf. A rule for the same name in another
    // stylesheet restyles them without anybody noticing. (The page's old ".drip" made the drops under
    // the pot fall all the time.) So a stage's names and its animations' names are its own, except
    // these few that are meant to be shared.
    const SHARED = new Set(['stage', 'spot', 'away', 'calm', 'covered', 'on', 'now']);
    const STAGES = ['stage.css', 'closet.css', 'caller.css'];
    const plain = (file) => readFileSync(`${folder}/${file}`, 'utf8').replace(/\/\*[\s\S]*?\*\//g, '').replace(/url\([^)]*\)/g, '');
    const names = new Set();
    const moves = new Set();
    for (const file of STAGES) {
      for (const [, name] of plain(file).matchAll(/\.([a-zA-Z][\w-]*)/g)) if (!SHARED.has(name)) names.add(name);
      for (const [, name] of plain(file).matchAll(/@keyframes\s+([\w-]+)/g)) moves.add(name);
    }
    check(names.size > 20 && moves.size > 5, 'the stages have styles');
    for (const file of readdirSync(folder).filter((name) => name.endsWith('.css') && !STAGES.includes(name))) {
      const text = plain(file);
      for (const name of names) check(!new RegExp(`\\.${name}(?![\\w-])`).test(text), `${file} styles ".${name}", which is also the name of a thing on a stage: rename one of them`);
      for (const name of moves) check(!new RegExp(`@keyframes\\s+${name}(?![\\w-])`).test(text), `${file} has an animation called "${name}", and so has a stage: rename one of them`);
    }
  },

  'the clock is rendered where the game turns its hands'() {
    // The rendered clock has no hands: closet.js draws them over it, and draws the stand-in clock in the
    // same place. Move the clock in one file only and the hands turn beside it.
    const numbers = (text, pattern, what) => { const found = text.match(pattern); check(found, `${what} has no CLOCK any more`); return found[1].split(',').map(Number); };
    const game = numbers(readFileSync(`${folder}/closet.js`, 'utf8'), /const CLOCK = \[([^\]]+)\]/, 'closet.js');
    check(game.length === 3 && game.every(Number.isFinite), `closet.js: CLOCK is ${game}`);
    check(game[0] - 37.5 * game[2] > 4 && game[0] + 37.5 * game[2] < 70, `the clock (37.5 units across at full size) hangs from ${game[0] - 37.5 * game[2]} to ${game[0] + 37.5 * game[2]}: on the screen and at least 12 units clear of the door's casing at 82`);
    const tools = fileURLToPath(new URL('../../browser-art/closet.py', import.meta.url));
    if (!existsSync(tools)) return; // run on a folder away from the repository
    const render = numbers(readFileSync(tools, 'utf8'), /^CLOCK = \(([^)]+)\)/m, 'Tools/browser-art/closet.py');
    check(String(render) === String(game), `closet.py renders the clock at ${render} and closet.js turns its hands at ${game}`);
  },

  'nothing shows through the shut door while the drawing fades off the pictures'() {
    // Every part of the drawing fades by itself, so a shut door half faded shows what is under it.
    const game = readFileSync(`${folder}/closet.js`, 'utf8');
    check(/classList\.toggle\('door-shut', !view\.closet\.opened\)/.test(game), 'closet.js says on the drawing when the door is shut');
    check(/<g data-inside><rect [^>]*url\(#closet-back\)/.test(game), "closet.js marks the closet's inside, in the frame's part, with data-inside");
    // What is drawn before the door lies under it. These four are around the closet, not in it.
    const AROUND = ['wall', 'spill', 'frame', 'clock'];
    const drawn = [...game.slice(game.indexOf('build: () =>'), game.indexOf('update(root, ui)')).matchAll(/data-part="(\w+)"/g)].map(([, part]) => part);
    check(drawn.at(-1) === 'door' && drawn.length > AROUND.length + 1, `closet.js draws the door over everything else: ${drawn}`);
    const behind = ['[data-inside]', ...drawn.slice(0, -1).filter((part) => !AROUND.includes(part)).map((part) => `[data-part="${part}"]`)];
    const rules = [...readFileSync(`${folder}/closet.css`, 'utf8').replace(/\/\*[\s\S]*?\*\//g, '').matchAll(/([^{}]+)\{([^{}]*)\}/g)];
    const gone = new Set(rules.filter(([, , body]) => /visibility:\s*hidden/.test(body)).flatMap(([, names]) => names.split(',').map((name) => name.trim())));
    for (const part of behind) check(gone.has(`.door-shut.pictures-in ${part}`), `closet.css: ${part} is behind the shut door and has to go at once in the fade`);
  },

  'a click alone fetches the lit closet too'() {
    // A screen reader on a PC presses a button with a click, and no pointer or key event comes before it.
    const touches = /const touches = \[([^\]]*)\];/.exec(readFileSync(`${folder}/closet.js`, 'utf8'));
    check(touches, 'closet.js lists the events that fetch its stage in `touches`');
    for (const kind of ['pointerdown', 'keydown', 'click']) check(touches && touches[1].includes(`'${kind}'`), `closet.js fetches its stage at the first ${kind}`);
  },

  'nothing the game loads at its start pulls a rendered place in'() {
    // A place is fetched at the first touch, so that the game's start stays small: closet.js does it
    // with import() inside a handler. One ordinary import of a place's code in a file the start loads,
    // or one mention in index.html, would bring all of it down before the title.
    const early = readdirSync(folder).filter((name) => /\.(m?js|html)$/.test(name) && !atFirstTouch(name));
    check(early.includes('closet.js') && early.includes('index.html'), "the game's own files are in the folder");
    for (const file of early) {
      const text = readFileSync(`${folder}/${file}`, 'utf8');
      const pulled = file.endsWith('.html')
        ? AT_FIRST_TOUCH.filter((name) => new RegExp(`(^|[^\\w-])${name.replace('.', '\\.')}(?![\\w-])`).test(text))
        : [...text.replace(/\/\*[\s\S]*?\*\/|\/\/.*$/gm, '').matchAll(/(?:^|[\n;])\s*(?:import|export)\s[^'";(]*?['"]\.\/([^'"]+)['"]/g)].map(([, name]) => name).filter(atFirstTouch);
      check(pulled.length === 0, `${file} loads ${pulled.join(', ')} before the title: fetch it with import() at a touch instead`);
    }
    check(/import\('\.\/closetstage\.js'\)/.test(readFileSync(`${folder}/closet.js`, 'utf8')), 'closet.js fetches its stage with import()');
    // And the list is no longer than what is there: a name that has gone must go from the list too.
    for (const name of AT_FIRST_TOUCH) check(existsSync(`${folder}/${name}`), `first-touch.mjs lists ${name}, which isn't in the folder`);
  },

  // ---- The shape of the plant

  'a plant of any height and health is whole'() {
    for (const look of [...looks, ...ODD]) {
      for (const detail of ['full', 'light']) {
        const parts = plantParts(look, detail);
        const text = JSON.stringify(parts);
        const wrong = text.match(/NaN|undefined|Infinity|null/);
        check(!wrong, `${JSON.stringify(look)}: has "${wrong?.[0]}" in it`);
        const sprays = new Set(parts.sprays.map((spray) => spray.id));
        const ids = new Set();
        for (const [kind, list] of Object.entries({ stem: parts.stem, spray: parts.sprays, leaf: parts.leaves, twig: parts.twigs, bud: parts.buds })) {
          for (const part of list) {
            check(!ids.has(part.id + kind), `${JSON.stringify(look)}: two ${kind}s called "${part.id}"`);
            ids.add(part.id + kind);
            if (part.in) check(sprays.has(part.in), `${JSON.stringify(look)}: the ${kind} "${part.id}" is in the spray "${part.in}", which isn't there`);
          }
        }
        check(JSON.stringify(plantParts(look, detail)) === text, `${JSON.stringify(look)}: the same plant twice is the same parts`);
        // The whole plant is things for the phone to move: an old one can't move hundreds.
        check(everyPart(parts).length <= 200, `${JSON.stringify(look)}: ${everyPart(parts).length} parts is too many to move`);
      }
    }
  },

  'a seed is nothing to see, and a taller plant is taller'() {
    const seed = plantParts(healthy(0));
    check(seed.leaves.length === 0 && seed.buds.length === 0, 'a seed has no leaves');
    let last = 1;
    for (const cm of [3, 6, 12, 20, 35, 50, 68, 90]) {
      const top = plantParts(healthy(cm)).topY;
      check(top < last, `${cm} cm stands higher than the plant before it (${top}, after ${last})`);
      last = top;
    }
    check(plantParts(healthy(68)).buds.length > 0 && plantParts(healthy(40)).buds.length === 0, 'buds come with flowering, not before');
  },

  'a phone short of breath gets a lighter plant'() {
    for (const cm of [30, 52, 68, 100]) {
      const full = plantParts(healthy(cm), 'full');
      const light = plantParts(healthy(cm), 'light');
      check(light.leaves.length < full.leaves.length, `${cm} cm: the light plant has fewer leaves (${light.leaves.length} and ${full.leaves.length})`);
      check(light.topY === full.topY && light.sprays.length === full.sprays.length, `${cm} cm: and is as tall and as wide`);
    }
  },

  'trouble shows where it starts'() {
    const height = (leaf, parts) => leaf.y + (parts.sprays.find((spray) => spray.id === leaf.in)?.y || 0);
    const halves = (parts) => {
      const fans = parts.leaves.filter((leaf) => leaf.id.startsWith('f'));
      const middle = [...fans.map((leaf) => height(leaf, parts))].sort((a, b) => a - b)[Math.floor(fans.length / 2)];
      const mean = (list, key) => list.reduce((sum, leaf) => sum + leaf[key], 0) / Math.max(1, list.length);
      return { low: (key) => mean(fans.filter((leaf) => height(leaf, parts) > middle), key), high: (key) => mean(fans.filter((leaf) => height(leaf, parts) < middle), key) };
    };
    // Hunger yellows a plant from the bottom up. A lamp too close burns it from the top down.
    const hungry = halves(plantParts(healthy(40, { yellowing: 0.5 })));
    check(hungry.low('yellow') > hungry.high('yellow'), `yellow is lower down (${hungry.low('yellow')} below, ${hungry.high('yellow')} above)`);
    const burnt = halves(plantParts(healthy(40, { tipBurn: 0.5 })));
    check(burnt.high('burn') > burnt.low('burn'), `burn is higher up (${burnt.high('burn')} above, ${burnt.low('burn')} below)`);
    const well = plantParts(healthy(40));
    check(well.leaves.every((leaf) => leaf.yellow === 0 && leaf.burn === 0), 'a healthy plant has no yellow and no burn');
    // A thirsty plant hangs: its leaves are narrower to the eye. One starved of light is thin and has fewer pairs.
    const thirsty = plantParts(healthy(40, { droop: 1 }));
    check(thirsty.leaves.every((leaf, i) => leaf.squeeze <= well.leaves[i].squeeze), 'a thirsty plant hangs its leaves');
    const leggy = plantParts(healthy(40, { legginess: 1 }));
    check(leggy.sprays.length < well.sprays.length, `a leggy plant of the same height has fewer pairs (${leggy.sprays.length} and ${well.sprays.length})`);
    check(leggy.stem[0].wide < well.stem[0].wide, 'and a thinner stem');
    const dead = plantParts(healthy(40, { stage: 'Dead' }));
    check(dead.dead && dead.buds.length === 0 && dead.leaves.every((leaf) => leaf.picture.startsWith('dead')), 'a dead plant is dead leaves and no buds');
  },

  'leaves that look alike share a picture, and no plant needs many'() {
    // A leaf that isn't healthy and in full light is painted once and kept as a picture (liveplant.js).
    // Health comes in steps so that many leaves land on the same one.
    let most = 0;
    for (const look of [...looks, ...ODD]) {
      const parts = plantParts(look);
      for (const leaf of parts.leaves) {
        for (const [key, steps] of [['yellow', YELLOW_STEPS], ['burn', BURN_STEPS], ['shade', SHADE_STEPS]]) {
          near(leaf[key] * steps, Math.round(leaf[key] * steps), `${key} comes in ${steps} steps`, 1e-6);
          check(leaf[key] >= 0 && leaf[key] <= 1, `${key} is between none and all`);
        }
      }
      most = Math.max(most, new Set(parts.leaves.map(lookOf)).size);
    }
    check(most <= 60, `one plant needs ${most} different leaf pictures: too many to paint at once`);
  },
};

let failed = 0;
for (const [name, play] of Object.entries(tests)) {
  try {
    play();
    console.log(`  ✓ ${name}`);
  } catch (error) {
    failed += 1;
    console.log(`  ✗ ${name}\n      ${error.message}`);
  }
}
process.exit(failed ? 1 : 0);
