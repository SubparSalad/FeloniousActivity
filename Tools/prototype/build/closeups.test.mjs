// The close-up drawings (web/closeups/): every state they offer draws, and no
// value the page could hand them breaks a picture. No browser and no game core
// needed, so it runs on the source folder as well as the built one.
//
// Usage: node closeups.test.mjs [web folder]

import { pathToFileURL } from 'node:url';
import { resolve } from 'node:path';

const folder = resolve(process.argv[2] || 'Tools/prototype/web');
const load = (name) => import(pathToFileURL(`${folder}/closeups/${name}.js`));
const NAMES = ['bud', 'line', 'jars', 'loupe', 'leaves', 'things', 'males'];
const modules = {};
for (const name of NAMES) modules[name] = await load(name);

const check = (true_, what) => { if (!true_) throw new Error(what); };

// Every tag closed, every attribute quoted, and no number that came out wrong.
function sound(svg, what) {
  check(typeof svg === 'string', `${what}: not text`);
  const wrong = svg.match(/NaN|undefined|Infinity|\[object|null/);
  check(!wrong, `${what}: has "${wrong?.[0]}" in it`);
  check(!/\sid=/.test(svg), `${what}: has an id, which would clash with a second copy`);
  const open = [];
  for (const tag of svg.match(/<[^>]*>?/g) || []) {
    check(/^<\/?[a-zA-Z][\w-]*(\s+[\w:-]+(="[^"<]*")?)*\s*\/?>$/.test(tag), `${what}: broken tag ${tag.slice(0, 80)}`);
    const name = tag.match(/^<\/?([\w-]+)/)[1];
    if (tag.startsWith('</')) check(open.pop() === name, `${what}: </${name}> closes the wrong tag`);
    else if (!tag.endsWith('/>')) open.push(name);
  }
  check(open.length === 0, `${what}: <${open.pop()}> is never closed`);
  const elements = (svg.match(/<[a-zA-Z]/g) || []).length;
  check(elements <= 800, `${what}: ${elements} shapes is too many for a phone`);
}

// What a page with a bug might send. Text must come out as text, never as tags.
const NASTY = '<script>"&';
const JUNK = [NaN, -5, 1e9, 'nonsense', undefined, true];
const junk = (value) => Object.fromEntries(['trim', 'health', 'ripeness', 'trouble', 'nicks', 'budSeeds', 'seeds', 'seed', 'state', 'dry', 'mold', 'fill', 'fog', 'lid',
  'width', 'grams', 'push', 'press', 'feel', 'clear', 'cloudy', 'amber', 'hairs', 'hunger', 'burn', 'droop', 'left', 'cap', 'pour', 'kind',
  'onHours', 'start', 'hour', 'override', 'sex', 'open', 'picked', 'touching', 'exact'].map((key) => [key, value]));
const named = { name: NASTY, note: NASTY, label: NASTY, lines: [NASTY, NASTY] };

const tests = {
  'every state in every gallery draws': () => {
    for (const name of NAMES) {
      const { gallery } = modules[name];
      check(gallery.length > 0, `${name}: nothing in its gallery`);
      for (const item of gallery) {
        const svg = item.svg();
        sound(svg, `${name}: ${item.title}`);
        check(svg.length > 0, `${name}: ${item.title} is empty`);
        check(svg === item.svg(), `${name}: ${item.title} differs from one draw to the next`);
        check(item.view.length === 2 && item.view.every((n) => n > 0), `${name}: ${item.title} has no size`);
      }
    }
  },
  'junk values and odd names leave a whole picture': () => {
    const { bud, line, jars, loupe, leaves, things, males } = modules;
    const takesValues = {
      budCloseUp: bud.budCloseUp, dryLine: line.dryLine, closetRail: line.closetRail, branchCloseUp: line.branchCloseUp,
      neighborsCloseUp: line.neighborsCloseUp, clipTag: line.clipTag, stemTest: line.stemTest, weighBranch: line.weighBranch,
      jarCloseUp: jars.jarCloseUp, shelfJar: jars.shelfJar, jarShelf: jars.jarShelf, squeezeCloseUp: jars.squeezeCloseUp,
      loupeView: loupe.loupeView, leafCloseUp: leaves.leafCloseUp, foodCloseUp: things.foodCloseUp,
      seedPacketCloseUp: things.seedPacketCloseUp, timerDial: things.timerDial, jointCloseUp: males.jointCloseUp,
      maleCluster: males.maleCluster,
    };
    for (const [name, draw] of Object.entries(takesValues)) {
      sound(draw(), `${name}()`);
      for (const value of JUNK) sound(draw({ ...junk(value), ...named }), `${name}(all ${String(value)})`);
    }
    for (const value of JUNK) {
      sound(things.foodBottle(value, value), `foodBottle(${String(value)})`);
      sound(things.wallSwitch(value), `wallSwitch(${String(value)})`);
    }
    const clips = [{ dry: NaN, mold: 'x', tag: NASTY, seed: -1 }, null, 7];
    sound(line.dryLine({ clips }), 'dryLine with odd clips');
    sound(jars.jarShelf({ jars: [{ fill: NaN, label: NASTY }, null, 'x'] }), 'jarShelf with odd jars');
  },
  'every value the notes list changes the picture': () => {
    const { bud, line, jars, loupe, leaves, things, males } = modules;
    // [name, function, what it starts from, { value: another setting of it }]
    const table = [
      ['budCloseUp', bud.budCloseUp, {}, { trim: 0.5, health: 0.3, ripeness: 'early', trouble: 'burn', nicks: 3, budSeeds: 4, seed: 9999 }],
      ['dryLine', line.dryLine, { clips: 3 }, { width: 200, clips: [{ dry: 1 }, null, null] }],
      ['closetRail', line.closetRail, { clips: 2 }, { width: 100, clips: 3 }],
      ['branchCloseUp', line.branchCloseUp, {}, { dry: 1, mold: 1, seed: 9999, name: 'Porch' }],
      ['branchCloseUp note', line.branchCloseUp, { name: 'Porch' }, { note: 'day 2' }],
      ['neighborsCloseUp', line.neighborsCloseUp, { touching: false }, { dry: 1, mold: 1, touching: true, seed: 9999 }],
      ['clipTag', line.clipTag, { name: 'A' }, { name: 'B', note: 'day 2' }],
      ['stemTest', line.stemTest, { dry: 0, push: 1 }, { dry: 1, push: 0.2 }],
      ['weighBranch', line.weighBranch, { grams: 10 }, { grams: 20, dry: 1, exact: true, seed: 9999 }],
      ['jarCloseUp', jars.jarCloseUp, { fill: 0.6 }, { fill: 0.2, lid: false, fog: 0.8, mold: 0.8, label: 'Ash', seed: 9999 }],
      ['shelfJar', jars.shelfJar, { fill: 0.6 }, { fill: 0.2, lid: false, fog: 0.8, mold: 0.8, label: 'Ash', seed: 9999 }],
      ['jarShelf', jars.jarShelf, { jars: [{}] }, { jars: [{}, {}], width: 200 }],
      ['squeezeCloseUp', jars.squeezeCloseUp, { feel: 'damp' }, { feel: 'crisp', press: 0.2 }],
      ['loupeView', loupe.loupeView, { clear: 1, cloudy: 1, amber: 1, hairs: 0 }, { clear: 6, cloudy: 6, amber: 6, hairs: 1, seed: 9999 }],
      ['leafCloseUp', leaves.leafCloseUp, {}, { hunger: 1, burn: 1, droop: 1, seed: 9999 }],
      ['foodCloseUp', things.foodCloseUp, { left: 0.5 }, { left: 'full', cap: 'off', pour: 0.5 }],
      ['seedPacketCloseUp', things.seedPacketCloseUp, {}, { kind: 'light', name: 'Other', lines: ['One'], left: 1 }],
      ['timerDial', things.timerDial, {}, { onHours: 12, start: 2, hour: 23, override: true }],
      ['jointCloseUp', males.jointCloseUp, { sex: 'male' }, { sex: 'female', open: 1, picked: [0, 1] }],
      // The flowers only scatter once they are open.
      ['maleCluster', males.maleCluster, {}, { open: 1 }],
      ['maleCluster open', males.maleCluster, { open: 1 }, { seed: 9999 }],
      ['jointCloseUp open', males.jointCloseUp, { sex: 'male', open: 1 }, { seed: 9999 }],
    ];
    const dead = [];
    for (const [name, draw, from, others] of table) {
      const first = draw(from);
      for (const [key, value] of Object.entries(others)) {
        if (draw({ ...from, [key]: value }) === first) dead.push(`${name}.${key}`);
      }
    }
    if (things.foodBottle(0.5, true) === things.foodBottle(1, true)) dead.push('foodBottle.left');
    if (things.foodBottle(0.5, true) === things.foodBottle(0.5, false)) dead.push('foodBottle.capOn');
    if (things.wallSwitch(true) === things.wallSwitch(false)) dead.push('wallSwitch.on');
    check(dead.length === 0, `these change nothing: ${dead.join(', ')}`);
  },
  'a barely burnt leaf still draws': () => {
    for (let burn = 0.001; burn <= 0.08; burn += 0.0025) sound(modules.leaves.leafCloseUp({ burn }), `leaf with burn ${burn}`);
  },
  'a jar with a little in it does not look empty': () => {
    const { shelfJar, jarCloseUp } = modules.jars;
    for (const [name, draw] of [['shelfJar', shelfJar], ['jarCloseUp', jarCloseUp]]) {
      check(draw({ fill: 0.05 }) !== draw({ fill: 0 }), `${name}: a little looks like nothing`);
      check(draw({ fill: 0.1 }) !== draw({ fill: 0.35 }), `${name}: 10% and 35% look the same`);
    }
  },
  'the stem does not answer before it is bent': () => {
    for (const dry of [0, 0.7, 1]) {
      const svg = modules.line.stemTest({ dry, push: 0 });
      check(!/Snaps|Creaks|crk|Bends/.test(svg), `stem at dry ${dry} answers with no push`);
    }
  },
  'a tap on a tag lands on its clip': () => {
    const [spot] = modules.line.lineLayout('line', { clips: [{ tag: 'd1' }] });
    check(spot.box[1] <= spot.y - 24, `the box starts at ${spot.box[1]}, under the tag`);
  },
  'a shelf list with holes still draws': () => {
    const jars = new Array(8);
    jars[2] = { fill: 0.5 };
    sound(modules.jars.jarShelf({ jars }), 'jarShelf with holes');
    check(modules.jars.shelfLayout({ jars }).length === 8, 'every hole keeps its place');
  },
  'the timer says the minute it was given': () => {
    for (let h = 0; h < 24; h += 1) {
      for (let m = 0; m < 60; m += 1) {
        const clock = `${String(h).padStart(2, '0')}:${String(m).padStart(2, '0')}`;
        check(modules.things.timerDial({ hour: h + m / 60 }).includes(clock), `${clock} is shown as something else`);
      }
    }
  },
  'odd packet lines and an open bottle draw as they should': () => {
    const { seedPacketCloseUp, foodBottle } = modules.things;
    sound(seedPacketCloseUp({ lines: [null, undefined, 'One line'] }), 'packet with missing lines');
    check(foodBottle(1, 'off') === foodBottle(1, false), "foodBottle does not take 'off'");
  },
  'nothing at all draws a picture': () => {
    for (const [name, module] of Object.entries(modules)) {
      for (const [fn, draw] of Object.entries(module)) {
        if (/CloseUp$|^(dryLine|closetRail|clipTag|stemTest|weighBranch|shelfJar|jarShelf|loupeView|timerDial|maleCluster)$/.test(fn)) sound(draw(null), `${name}.${fn}(null)`);
      }
    }
  },
  'the lens never un-ripens a head': () => {
    const { headCounts } = modules.loupe;
    let last = [20, 0, 0];
    for (let i = 0; i <= 2000; i += 1) {
      const t = i / 1000;
      const now = headCounts({ clear: Math.max(0, 1 - t), cloudy: Math.min(t, 2 - t), amber: Math.max(0, t - 1) }, 20);
      check(now[0] <= last[0] && now[2] >= last[2], `at ${t}: ${last} became ${now}`);
      check(now[0] + now[1] + now[2] === 20, `at ${t}: ${now} is not 20 heads`);
      last = now;
    }
    const huge = headCounts({ clear: 1e308, cloudy: 1e308, amber: 0 }, 20);
    check(huge[2] === 0, `huge shares gave ${huge}`);
  },
  'a long name is never cut through an emoji': () => {
    for (let n = 20; n < 50; n += 1) {
      const text = `a${'\u{1F33F}'.repeat(n)}`;
      const svg = modules.things.seedPacketCloseUp({ name: text, lines: [text] });
      check(!/[\uD800-\uDBFF](?![\uDC00-\uDFFF])|(?<![\uD800-\uDBFF])[\uDC00-\uDFFF]/.test(svg), `half an emoji with ${n}`);
    }
  },
  'the stem and the squeeze wait to be asked': () => {
    check(!/Snaps|Creaks|crk|Bends/.test(modules.line.stemTest({ dry: 1 })), 'stemTest answers with no push given');
    check(!/crumbles|springs|Mushy/.test(modules.jars.squeezeCloseUp({ feel: 'crisp' })), 'squeezeCloseUp answers with no press given');
    check(/Snaps/.test(modules.line.stemTest({ dry: 0, push: 1, state: 'snaps' })), 'stemTest does not take the game\'s own state');
  },
  'a plant not yet ready is drawn as cut early': () => {
    const { budCloseUp } = modules.bud;
    check(budCloseUp({ ripeness: 'no' }) === budCloseUp({ ripeness: 'early' }), "'no' is drawn as ripe");
  },
  'nearly equal jars still differ': () => {
    const { shelfJar, jarCloseUp } = modules.jars;
    check(jarCloseUp({ fill: 0.22 }) !== jarCloseUp({ fill: 0.27 }), 'close-up: 22% and 27% look the same');
    check(shelfJar({ fill: 0.25 }) !== shelfJar({ fill: 0.31 }), 'shelf: 25% and 31% look the same');
  },
  'the layouts match what was asked for': () => {
    const { line, jars } = modules;
    check(line.lineLayout('line', { clips: 6 }).length === 6, 'six clips, six places');
    check(jars.shelfLayout({ jars: [{}, null, {}] }).length === 3, 'three jars, three places');
  },
  'a stem bends, then creaks, then snaps': () => {
    const { stemState } = modules.line;
    check([0, 0.7, 1].map(stemState).join() === 'bends,creaks,snaps', `got ${[0, 0.7, 1].map(stemState)}`);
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
