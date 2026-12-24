// Buds cut wet, from the pot to the customer: the drying line, the cure jars and what the page says
// about them (web/drying.js, web/line.js, web/jars.js, core/Drying.cpp).
//
// Two halves. The first plays the real game core and asks the page's own modules what they'd show.
// The second opens the built page in Chrome at a small phone's size and hangs, takes down and jars
// by touch. It needs Chrome or Chromium (the one $CHROME names, or the usual places) and is skipped
// with a loud note without one, which fails the run when $CI is set, as budget.mjs does.
//
// Usage: node drying.test.mjs <built web folder> [engine]

import { spawn } from 'node:child_process';
import { existsSync, mkdtempSync, readFileSync, rmSync, statSync } from 'node:fs';
import { createServer } from 'node:http';
import { tmpdir } from 'node:os';
import { extname, join, resolve, sep } from 'node:path';
import { pathToFileURL } from 'node:url';

const folder = resolve(process.argv[2] || 'Saved/Prototype/web');
const load = (name) => import(pathToFileURL(`${folder}/${name}`));
const { loadCore } = await load('core.js');
const { createDrying, cutWarning, CUT_WORDS } = await load('drying.js');
const { nextGoal, waysToFill, canFill } = await load('goals.js');
const { reasonText } = await load('words.js');
const core = await loadCore({ engine: process.argv[3] });

const check = (true_, what) => { if (!true_) throw new Error(what); };

// ---- The game, by its commands

let view = {};
let cues = [];
const take = (reply) => { view = reply.view || view; cues.push(...(reply.cues || [])); return reply; };
function send(command) {
  const reply = take(core.send(command));
  check(reply.ok, `"${command}" was refused: ${reply.why}`);
}
function refused(command, why) {
  const reply = take(core.send(command));
  check(!reply.ok && reply.why === why, `"${command}" should be refused ${why}, not ${reply.ok ? 'done' : reply.why}`);
  check(reasonText(why), `the page has no words for ${why}`);
}
function newRun(seed) { cues = []; take(core.newGame({ seed, tester: 'P1', numbers: {}, phone: true })); }
function night() {
  send('sleep');
  if (view.phase === 'summary') send('wake');
}
// Cuttable as soon as the game allows, which is before it is ripe; pass `done` to wait longer.
function grow(done = () => view.can.cut === '') {
  for (const line of ['closet', 'soil', 'seed']) send(line);
  for (let days = 0; days < 30 && !done(); days += 1) {
    for (let i = 0; i < 40 && view.pot.soilWater < 0.6; i += 1) { send('pour 250'); take(core.tick(250)); }
    send('pour end');
    send(`lamp ${(view.pot.heightCm + core.rules.lamp.bestGapCm).toFixed(1)}`);
    send('lamp end');
    night();
  }
  check(view.can.cut === '', 'the plant never got ripe');
}
const until = (done, what, ms = 10000) => {
  for (let i = 0; i < 2000 && !done(); i += 1) {
    take(core.tick(ms));
    if (view.phase === 'summary') send('wake');
  }
  check(done(), `waited and waited for ${what}`);
};
function cut() {
  const cuts = core.rules.tuning.TrimCuts;
  send('cut');
  for (let ms = 0; ms <= cuts * core.rules.tuning.TrimMinMsPerCut; ms += 100) take(core.tick(100)); // no quicker than hands can
  send(`trim ${cuts} ${cuts}`);
}
function readAndDecline() {
  if (view.phone.unread > 0) { send('phone'); for (const thread of view.phone.threads) send(`read ${thread.contact}`); }
  for (const order of view.orders.filter((o) => o.status === 'Texted')) send(`decline ${order.id}`);
}
const branches = () => view.drying.line.branches;
const places = () => branches().map((b) => b.place).join();
const jar = (id) => view.drying.jars.find((j) => j.id === id);
// Everything waiting goes on the line with room between, and everything hung comes down.
const own = () => view.trays.find((t) => t.kind === 'harvest' && !t.key.startsWith('Branch')).key; // not the Plumber's
const hang = () => branches().filter((b) => b.place === 'basket').forEach((b, i) => send(`clip ${b.id} line ${80 + i * 200}`));
const takeDown = () => branches().filter((b) => b.place === 'line').forEach((b) => send(`down ${b.id}`));
const goal = () => nextGoal({ view, core, rules: core.rules, page: { held: '', toggles: false, pouring: false, canAt: 'table' } });
const reopen = (save) => { const reply = take(core.importSave(save)); check(reply.ok, `the save didn't load: ${reply.why}`); };
const ownJar = () => view.drying.jars.at(-1).id === 3 ? 2 : view.drying.jars.at(-1).id; // the Plumber's is jar 1, yours is jar 2
// Your own harvest dried and in the tray, the Plumber's still on the line, and half of yours poured.
function pourHalf() {
  reopen(cutSave);
  hang();
  night();
  branches().slice(1).forEach((b) => send(`down ${b.id}`));
  const empty = view.drying.jars.find((v) => !v.grams);
  send(`fill ${empty.id} ${(empty.holds / 2).toFixed(3)}`);
}
function bag(size) {
  send(`tray ${own()}`);
  send(`size ${size}`);
  for (let i = 0; i < 200 && view.scale.reading < view.scale.targetGrams - 0.05; i += 1) send(view.scale.targetGrams - view.scale.reading > 0.7 ? 'add handful' : 'add crumb');
  send('seal');
}

// ---- The room, as main.js builds it, with scenes that have nothing of their own

function room() {
  const scene = (things) => ({ build: () => '', update: () => {}, things: () => things });
  const drying = createDrying({}, { screens: () => ({}), free: () => false, failed: () => {} });
  const table = drying.table(scene([]));
  const bed = drying.bed(scene([{ id: 'mattress', reason: '' }]));
  const closet = drying.closet(scene([{ id: 'pot', hintKey: 'harvest' }]));
  const at = (made) => new Map(made.things({ view }).map((thing) => [thing.id, thing]));
  return { table: at(table), bed: at(bed), closet: at(closet) };
}

// ---- The steps of the first half

let cutSave = '';
let partSave = '';
const steps = {
  'before the cut the pot says the buds come off wet, and when to cut'() {
    newRun(7);
    check(view.drying && branches().length === 0, 'a run that cuts wet shows an empty line');
    check(room().bed.get('line').reason && room().table.get('jars').reason, 'nothing to open yet, and each says why');
    check(cutWarning(9).includes('evening') && cutWarning(19).includes('morning'), `"${cutWarning(9)}" / "${cutWarning(19)}"`);
    check(/evening/i.test(CUT_WORDS) && /line/i.test(CUT_WORDS), 'the hint at the cut says where to and when');
    grow();
    until(() => view.clock.hour === 19, 'the evening');
    check(room().closet.get('pot').warning === cutWarning(19), 'the ripe pot says the buds come off wet');
  },
  'cut buds go in the basket, not on the scale, and the line is the next thing'() {
    check(places() === 'basket', `the Plumber's branch is already waiting: ${places()}`);
    cut();
    check(places() === 'basket,basket,basket,basket,basket', `with four of your own: ${places()}`);
    check(view.trays.filter((t) => t.kind === 'harvest').every((t) => t.where === 'drying'), 'no wet tray on the table');
    readAndDecline();
    check(goal().thing === 'line', `the goal is ${JSON.stringify(goal())}`);
    check(room().bed.get('line').verb === 'Hang your branches' && !room().bed.get('line').reason, 'the line asks for them');
    refused(`down ${branches()[1].id}`, 'NotHung');
    refused('clip 99 line 100', 'NoBranch');
    refused(`clip ${branches()[0].id} shelf 100`, 'NoPlace');
    refused('fill 1 1', 'TrayEmpty');
    refused('fill 7 1', 'NoJar');
    cutSave = core.exportSave();
  },
  'taken down too soon they are too damp to bag, and go back up'() {
    hang();
    check(branches().every((b) => b.place === 'line' && !b.touching.length), 'all hung with room between them');
    refused(`tray ${own()}`, 'StillHanging');
    takeDown();
    check(view.drying.tray.damp > 0 && branches().every((b) => b.place === 'basket'), 'damp ones wait to be hung back');
    send(`tray ${own()}`);
    refused('add pinch', 'Damp');
    refused('seal', 'Damp');
    check(/mold/.test(reasonText('Damp')) && /Hang|lid/.test(reasonText('Damp')), 'the words say why and what to do');
    check(goal().thing === 'line', `damp buds aren't to be bagged: ${goal().text}`);
    hang();
  },
  'an evening cut is dry by morning, weighs less than its tag and comes down to the tray'() {
    send(`weigh ${branches()[1].id}`);
    const { tag, grams } = branches()[1];
    check(tag && tag.grams === grams && tag.hour === view.clock.hour, `the tag is ${JSON.stringify(tag)} at ${view.clock.hour}`);
    night();
    check(branches()[1].grams < tag.grams && view.clock.hour - branches()[1].tag.hour > 0, 'it lost water, and the tag says how long ago');
    const mine = branches().slice(1); // the Plumber's is a thicker branch and takes longer
    check(mine.every((b) => b.stem === 'snaps' || b.stem === 'crumbles'), `cut at 19:00, by morning the stems ${mine.map((b) => b.stem)}`);
    takeDown();
    check(view.drying.tray.grams > 0 && view.drying.tray.damp === 0 && !view.can.seal.includes('Damp'), 'dry ones can go on the scale');
    check(!room().table.get('jars').reason, 'and can be jarred');
  },
  'poured into a jar, aired, bagged and sold'() {
    const empty = () => view.drying.jars.find((j) => j.sign === 'empty' || j.grams === 0);
    const first = empty();
    send(`fill ${first.id} ${(first.holds / 20).toFixed(3)}`);
    check(jar(first.id).grams > 0 && view.drying.tray.grams < first.holds, 'one bud is in');
    send(`fill ${first.id} ${first.holds + 0.2}`);
    check(jar(first.id).grams > first.holds - 0.1, 'the whole harvest is in');
    const next = empty();
    check(next && view.drying.tray.grams > 0, 'the other harvest has an empty jar to go to');
    refused(`fill ${first.id} 1`, 'JarFull');
    send(`fill ${next.id} ${next.holds + 0.2}`);
    check(jar(next.id).grams > 0 && view.drying.tray.grams === 0, 'and in it goes');
    refused('lid 9 off', 'NoJar');
    send(`lid ${next.id} off`);
    check(jar(next.id).lidOff, 'the lid is off');
    night();
    send(`lid ${next.id} on`);
    check(!jar(next.id).lidOff && jar(next.id).smell, 'the lid is back on and there is something to smell');
    let order = null;
    until(() => (order = view.orders.find((o) => o.status === 'Texted')), 'a text');
    send('phone');
    send(`accept ${order.id}`);
    send(`size ${order.package}`);
    send(`tray ${own()}`);
    for (let i = 0; i < 200 && view.scale.reading < view.scale.targetGrams - 0.05; i += 1) send(view.scale.targetGrams - view.scale.reading > 0.7 ? 'add handful' : 'add crumb');
    send('seal');
    check(view.bags.length === 1, 'a bag from the jar');
    until(() => view.door.knocking, 'the knock', 1000);
    send('door open');
    const before = view.jar.cents;
    send(`offer ${view.bags[0].number}`);
    if (view.door.caller?.offerCents) send('middle'); // a haggle is met halfway
    check(view.jar.cents > before, 'sold');
  },
  'a jar says when it is being poured into, and one partly bagged isn’t'() {
    pourHalf();
    const id = view.drying.jars.find((j) => j.pouring)?.id;
    check(id === ownJar(), `the jar being filled says so: ${JSON.stringify(view.drying.jars)}`);
    send(`fill ${id} ${jar(id).holds}`);
    check(view.drying.jars.every((j) => !j.pouring), 'a filled jar is done');
    bag('Eighth');
    check(jar(id).grams < jar(id).holds - 0.5 && !jar(id).pouring, 'bagging out of it doesn’t make it one to pour into');
    partSave = core.exportSave();
  },
  'bags sealed out of a half poured tray leave the jar no more than there is'() {
    pourHalf();
    const id = ownJar();
    send(`fill ${id} ${(jar(id).holds * 0.95 - jar(id).grams).toFixed(3)}`);
    const whole = jar(id).holds;
    bag('Eighth');
    check(jar(id).grams <= whole - 3.4, `${jar(id).grams} g in the jar of ${whole} g, with an eighth in a bag`);
    check(!jar(id).pouring && view.drying.tray.grams === 0, 'nothing is left to pour, so the harvest is in its jar');
    refused(`fill ${id} 1`, 'JarFull');
    takeDown();
    const next = view.drying.jars.find((j) => j.grams === 0);
    send(`fill ${next.id} ${next.holds + 0.2}`);
    check(jar(next.id).grams > 0, 'and the next harvest gets its jar');
  },
  'a save made right after hanging keeps the branches on the line'() {
    reopen(cutSave);
    hang();
    const hours = view.clock.hour;
    reopen(core.exportSave());
    check(view.clock.hour === hours && branches().every((b) => b.place === 'line' && !b.touching.length), `after loading they are ${places()}`);
    night();
    check(branches().slice(1).every((b) => b.dryness > 0.5), 'and they dry');
  },
  'a harvest dries by the share of its branches that are out of the basket'() {
    const after = (count) => {
      reopen(cutSave);
      branches().slice(1, 1 + count).forEach((b, i) => send(`clip ${b.id} line ${80 + i * 200}`));
      const hour = view.clock.hour;
      until(() => view.clock.hour !== hour, 'an hour', 1000);
      until(() => view.clock.hour === (hour + 3) % 24, 'three hours', 1000);
      return branches()[1].dryness;
    };
    const all = after(4);
    const one = after(1);
    const two = after(2);
    check(all > 0 && Math.abs(one - all / 4) < 0.005 && Math.abs(two - all / 2) < 0.005, `after the same hours: ${one} with one, ${two} with two, ${all} with all four`);
  },
  'a damp jar is not offered for bagging'() {
    reopen(cutSave);
    hang();
    takeDown();
    for (const j of [0, 1]) {
      const empty = view.drying.jars.find((v) => !v.grams);
      send(`fill ${empty.id} ${empty.holds + 0.2}`);
    }
    check(view.trays.filter((t) => t.kind === 'harvest').every((t) => t.damp), `the trays say they are damp: ${JSON.stringify(view.trays.map((t) => [t.key, t.damp]))}`);
    const order = { id: 1, customer: core.rules.contacts[0].row, package: 'Eighth', status: 'Accepted', visitMinute: view.clock.minute + 120 };
    const without = { ...view, trays: view.trays.filter((t) => t.kind !== 'stash'), scale: { ...view.scale, tray: '' }, orders: [order] };
    check(!waysToFill(without, core.rules.packages, [order]).has(order.id), 'no way to fill an order out of damp jars');
    check(!canFill({ ...without, orders: [] }, core.rules.packages, order), 'nor to say yes to one');
  },
  'a moldy bag says so, and the strip stops offering it'() {
    reopen(cutSave);
    hang();
    takeDown();
    const first = view.drying.jars.find((v) => !v.grams);
    send(`fill ${first.id} ${first.holds + 0.2}`); // the Plumber's
    const id = ownJar();
    send(`fill ${id} ${jar(id).holds + 0.2}`);     // and your own, far too wet
    for (let i = 0; i < 3; i += 1) night();
    send(`lid ${id} off`);
    for (let i = 0; i < 12 && view.trays.find((t) => t.key === own()).damp; i += 1) night();
    bag('Eighth');
    const made = view.bags.at(-1);
    check(made.moldy, `the bag of it says nothing: ${JSON.stringify(made)}`);
    const order = { id: 1, customer: core.rules.contacts[0].row, package: 'Eighth', status: 'Accepted', visitMinute: view.clock.minute + 120 };
    const only = { ...view, trays: [], bags: [made], orders: [order] };
    check(!waysToFill(only, core.rules.packages, [order]).has(order.id), 'a refused bag fills no order');
    check(!canFill({ ...only, orders: [] }, core.rules.packages, order), 'nor is it one to say yes with');
    const door = { ...only, door: { open: true, knocking: false, caller: { customer: order.customer, order: 1, package: 'Eighth', status: 'AtDoor' } } };
    const said = nextGoal({ view: door, core, rules: core.rules, page: { held: `bag:${made.number}`, heldBag: made.number, canAt: 'table' } });
    check(said.key === 'short', `at the door the strip says ${said.key}: ${said.text}`);
  },
  'the Plumber leaves a branch on day 2, and the page says so'() {
    newRun(11);
    cues = [];
    until(() => cues.some((c) => c.cue === 'Branch'), 'the branch');
    check(view.clock.day === 2 && view.clock.hour >= 18, `it came on day ${view.clock.day} at ${view.clock.hour}:00`);
    check(places() === 'basket', `it is a branch of its own: ${places()}`);
    check(readFileSync(join(folder, 'parts.js'), 'utf8').includes('./parts/drying.js') && readFileSync(join(folder, 'parts', 'drying.js'), 'utf8').includes('Branch()'),
      'the page hears the cue (parts/drying.js)');
  },
  'no line and no jars where buds come off dry'() {
    view = { ...view, drying: undefined };
    const made = room();
    check(!made.bed.has('line') && !made.table.has('jars') && !made.closet.get('pot').warning, 'the room is as it was');
  },
  'a ripe plant cut when the pot first says dry by morning snaps by morning'() {
    newRun(5);
    grow(() => view.pot.loupe ? view.pot.cloudyShare >= 0.99 || view.pot.amberShare > 0 : view.pot.harvest === 'ready'); // truly ripe: the loupe, not the hairs
    let hour = 12;
    while (!cutWarning(hour).includes('morning')) hour += 1;
    until(() => view.clock.hour === hour, `${hour}:00`);
    const before = branches().map((b) => b.id); // the Plumber's branch may be one of them
    cut();
    hang();
    night();
    const stems = branches().filter((b) => !before.includes(b.id)).map((b) => b.stem);
    check(stems.length > 0 && stems.every((stem) => stem === 'snaps'), `cut at ${hour}:00, by ${view.clock.hour}:00 it ${stems}`);
  },
};

let failed = 0;
async function run(name, step) {
  try { await step(); console.log(`  ✓ ${name}`); }
  catch (error) { failed += 1; console.log(`  ✗ ${name}: ${error.message}`); }
}
for (const [name, step] of Object.entries(steps)) await run(name, step);

// ---- The second half: the built page, by touch

const TYPES = { '.html': 'text/html', '.js': 'text/javascript', '.mjs': 'text/javascript', '.css': 'text/css', '.json': 'application/json', '.wasm': 'application/wasm', '.svg': 'image/svg+xml' };
const isFile = (path) => { try { return statSync(path).isFile(); } catch { return false; } };
const wait = (ms) => new Promise((done) => setTimeout(done, ms));
const CHROMES = [process.env.CHROME, '/usr/bin/google-chrome', '/usr/bin/google-chrome-stable', '/usr/bin/chromium', '/usr/bin/chromium-browser', '/opt/pw-browsers/chromium'];

async function byTouch(path) {
  const server = createServer((request, response) => {
    const name = decodeURIComponent(request.url.split(/[?#]/)[0]).replace(/\/$/, '/index.html');
    const file = resolve(folder, `.${name}`);
    if (!file.startsWith(folder + sep) || !isFile(file)) { response.writeHead(404).end(); return; }
    response.writeHead(200, { 'Content-Type': TYPES[extname(file)] ?? 'application/octet-stream' });
    response.end(readFileSync(file));
  });
  await new Promise((done) => server.listen(0, '127.0.0.1', done));
  const profile = mkdtempSync(join(tmpdir(), 'drying-chrome-'));
  const args = ['--headless=new', '--remote-debugging-port=0', `--user-data-dir=${profile}`, '--no-first-run', '--disable-gpu', '--disable-dev-shm-usage', '--mute-audio', 'about:blank'];
  if (process.getuid?.() === 0 || process.env.CI) args.unshift('--no-sandbox');
  const chrome = spawn(path, args, { detached: true, stdio: ['ignore', 'ignore', 'pipe'] });
  try {
    const address = await new Promise((done, fail) => {
      let said = '';
      setTimeout(() => fail(new Error(`Chrome wasn't ready: ${said}`)), 30000).unref();
      chrome.on('error', fail);
      chrome.stderr.setEncoding('utf8').on('data', (text) => {
        said += text;
        const found = said.match(/DevTools listening on (ws:\/\/\S+)\s/);
        if (found) done(found[1]);
      });
    });
    await drive(address, `http://127.0.0.1:${server.address().port}/index.html`);
  } finally {
    try { process.kill(-chrome.pid, 'SIGKILL'); } catch { /* already gone */ }
    server.closeAllConnections();
    server.close();
    await wait(300);
    rmSync(profile, { recursive: true, force: true, maxRetries: 10, retryDelay: 100 });
  }
}

async function drive(address, url) {
  const socket = new WebSocket(address);
  await new Promise((done, fail) => { socket.onopen = done; socket.onerror = fail; });
  const waiting = new Map();
  const errors = [];
  let count = 0;
  let session;
  socket.onmessage = ({ data }) => {
    const message = JSON.parse(data);
    if (message.method === 'Runtime.exceptionThrown') errors.push(message.params.exceptionDetails.exception?.description ?? message.params.exceptionDetails.text);
    if (!waiting.has(message.id)) return;
    const { done, fail } = waiting.get(message.id);
    waiting.delete(message.id);
    if (message.error) fail(new Error(message.error.message));
    else done(message.result);
  };
  const call = (method, params = {}, sessionId = session) => new Promise((done, fail) => {
    count += 1;
    waiting.set(count, { done, fail });
    socket.send(JSON.stringify({ id: count, method, params, sessionId }));
  });
  const { targetId } = await call('Target.createTarget', { url: 'about:blank' });
  session = (await call('Target.attachToTarget', { targetId, flatten: true })).sessionId;
  await call('Runtime.enable');
  await call('Emulation.setDeviceMetricsOverride', { width: 360, height: 640, deviceScaleFactor: 2, mobile: true });
  await call('Emulation.setTouchEmulationEnabled', { enabled: true, maxTouchPoints: 1 });
  await call('Page.navigate', { url });

  const page = async (code) => {
    const { result, exceptionDetails } = await call('Runtime.evaluate', { expression: code, awaitPromise: true, returnByValue: true });
    if (exceptionDetails) throw new Error(exceptionDetails.exception?.description ?? exceptionDetails.text);
    return result.value;
  };
  const when = async (code, what) => {
    for (let i = 0; i < 100; i += 1) { if (await page(code)) return; await wait(100); }
    throw new Error(`never saw ${what}`);
  };
  const touch = (type, point) => call('Input.dispatchTouchEvent', { type, touchPoints: point ? [{ x: point.x, y: point.y }] : [] });
  const tap = async (selector) => {
    await when(`Boolean(document.querySelector('${selector}')?.getBoundingClientRect().width)`, selector);
    const point = await page(`(() => { const b = document.querySelector('${selector}').getBoundingClientRect(); return { x: b.x + b.width / 2, y: b.y + b.height / 2 }; })()`);
    await touch('touchStart', point);
    await touch('touchEnd');
    await wait(500);
  };
  const drag = async (from, to) => {
    await touch('touchStart', from);
    for (let i = 1; i <= 12; i += 1) {
      await touch('touchMove', { x: from.x + ((to.x - from.x) * i) / 12, y: from.y + ((to.y - from.y) * i) / 12 });
      await wait(20);
    }
    await touch('touchEnd');
    await wait(600);
  };
  const state = (name) => page(`window.fa.screens.${name}.state`);
  const onScreen = (name) => page(`window.fa.open === '${name}'`);
  const back = () => tap('#full [data-act="back"]'); // the screen's own Back button

  await when('Boolean(window.fa)', 'the game');
  await tap('[data-act="new"]');
  await when(`window.fa.view?.phase === 'awake' && !window.fa.open`, 'a new run');
  await wait(1200); // past its fade
  await page(`window.fa.take(window.fa.core.importSave(${JSON.stringify(cutSave)}))`);

  await run('by touch: the line opens from the bed and the branches hang on it', async () => {
    await tap('#spotstrip [data-spot="bed"]');
    await tap('[data-thing="line"] rect');
    await when(`window.fa.open === 'line'`, 'the drying line');
    await wait(600);
    const all = (await state('line')).basket.length;
    check(all === 5, `${all} in the basket`);
    for (let hung = 0; hung < all; hung += 1) {
      const s = await state('line');
      check(s.basket.length === all - hung, `${s.basket.length} left in the basket`);
      await drag(s.basket[0], { x: 40 + hung * 70, y: s.rails.line + 10 });
    }
    const s = await state('line');
    check(s.hung.length === all && !s.basket.length, `${s.hung.length} hung, ${s.basket.length} in the basket`);
    await back();
    check(!(await onScreen('line')), 'Back goes back to the room');
  });

  await run('by touch: after a night they come down into the tray', async () => {
    await page(`(() => { const g = window.fa.game; g.send('sleep'); if (window.fa.view.phase === 'summary') g.send('wake'); })()`);
    await tap('[data-thing="line"] rect');
    await when(`window.fa.open === 'line'`, 'the drying line');
    await tap('.dryline [data-mode="down"]');
    for (let down = 0; down < 5; down += 1) {
      const s = await state('line');
      check(s.hung.length === 5 - down, `${s.hung.length} still hung`);
      await drag(s.hung[0], { x: s.hung[0].x, y: s.hung[0].y + 140 });
      await wait(600);
    }
    check(await page('window.fa.view.drying.tray.grams > 0 && window.fa.view.drying.tray.damp === 0'), 'dry buds in the tray');
    await back();
  });

  await run('by touch: the lid comes off, a harvest pours in, and Back returns to the room', async () => {
    await tap('#spotstrip [data-spot="table"]');
    await tap('[data-thing="jars"] rect');
    await when(`window.fa.open === 'jars'`, 'the jars');
    await wait(800);
    let s = await state('jars');
    await drag({ x: s.points.lid.x - 60, y: s.points.lid.y }, { x: s.points.lid.x + 100, y: s.points.lid.y });
    s = await state('jars');
    await touch('touchStart', s.points.tray);
    for (let i = 1; i <= 10; i += 1) { await touch('touchMove', { x: s.points.tray.x, y: s.points.tray.y - 15 * i }); await wait(30); }
    await when('window.fa.view.drying.jars.some((j) => j.grams > 0 && j.grams >= j.holds - 0.1)', 'a harvest to be in its jar');
    await touch('touchEnd');
    await wait(800);
    await back();
    check(await page(`window.fa.open !== 'jars' && window.fa.view.phase === 'awake'`), 'Back goes back to the room');
  });

  await run('by touch: a jar that was bagged from is no jar to pour into', async () => {
    await page(`window.fa.take(window.fa.core.importSave(${JSON.stringify(partSave)}))`);
    await page(`(() => { const g = window.fa.game; for (const b of window.fa.view.drying.line.branches.filter((b) => b.place === 'line')) g.send('down ' + b.id); })()`);
    await page(`window.fa.game.send('lid 2 off')`);
    const open = async () => {
      await tap('#spotstrip [data-spot="table"]');
      await tap('[data-thing="jars"] rect');
      await when(`window.fa.open === 'jars'`, 'the jars');
      await wait(800);
    };
    await open();
    await tap('.jars-shelf [data-jar="2"]'); // the one bagged from
    await back();
    await open();
    const empty = await page('window.fa.view.drying.jars.find((j) => !j.grams).id');
    check((await state('jars')).picked === empty, `jar ${(await state('jars')).picked} is picked, and the empty one is ${empty}`);
    await tap('.jars-shelf [data-jar="2"]');
    await wait(800);
    const s = await state('jars');
    const pours = (log) => log.filter((entry) => entry === 'Pour').length;
    await touch('touchStart', s.points.tray);
    for (let i = 1; i <= 10; i += 1) { await touch('touchMove', { x: s.points.tray.x, y: s.points.tray.y - 15 * i }); await wait(30); }
    await wait(900);
    const poured = await state('jars');
    await touch('touchEnd');
    check(!poured.flying && pours(poured.log) === pours(s.log), 'nothing pours into it');
    await back();
  });

  // The line was left on "Take down", which shows no basket.
  await run('by touch: a new harvest is in the basket when the line is next opened', async () => {
    await page(`window.fa.take(window.fa.core.importSave(${JSON.stringify(cutSave)}))`);
    await tap('#spotstrip [data-spot="bed"]');
    await tap('[data-thing="line"] rect');
    await when(`window.fa.open === 'line'`, 'the drying line');
    await wait(600);
    const s = await state('line');
    check(s.basket.length === 5, `it opened on "${s.mode}", with ${s.basket.length} branches to see`);
    await back();
  });

  await run('by touch: a branch that goes while it is on the scale breaks nothing', async () => {
    await page(`window.fa.take(window.fa.core.importSave(${JSON.stringify(cutSave)}))`);
    await page(`(() => { const g = window.fa.game; window.fa.view.drying.line.branches.forEach((b, i) => g.send('clip ' + b.id + ' line ' + (80 + i * 200))); })()`);
    await tap('#spotstrip [data-spot="bed"]');
    await tap('[data-thing="line"] rect');
    await when(`window.fa.open === 'line'`, 'the drying line');
    await tap('.dryline [data-mode="weigh"]');
    await wait(600);
    let s = await state('line');
    await drag(s.hung[1], s.pan);
    await when('window.fa.screens.line.state.pan.settled', 'the scale to settle');
    s = await state('line');
    const before = errors.length;
    // As when a friend jars it: it is gone from what the screen reads.
    await page(`(() => { const list = window.fa.view.drying.line.branches; list.splice(list.findIndex((b) => b.id === ${s.pan.on}), 1); })()`);
    await wait(600);
    await state('line');
    check(errors.length === before, `the page threw: ${errors[before]}`);
    await back();
  });

  await run('by touch: what a wet jar says stays clear of the arrow on its lid', async () => {
    await page(`window.fa.take(window.fa.core.importSave(${JSON.stringify(cutSave)}))`);
    const id = await page(`(() => { const g = window.fa.game; const drying = () => window.fa.view.drying;
      drying().line.branches.forEach((b, i) => g.send('clip ' + b.id + ' line ' + (80 + i * 200)));
      for (const b of drying().line.branches.filter((b) => b.place === 'line')) g.send('down ' + b.id);
      const jar = drying().jars.find((j) => !j.grams);
      g.send('fill ' + jar.id + ' ' + (jar.holds + 0.2));
      g.send('lid ' + jar.id + ' off');
      return jar.id; })()`);
    await tap('#spotstrip [data-spot="table"]');
    await tap('[data-thing="jars"] rect');
    await when(`window.fa.open === 'jars'`, 'the jars');
    await wait(800);
    await tap(`.jars-shelf [data-jar="${id}"]`);
    await wait(800);
    let s = await state('jars');
    await drag(s.points.lid, { x: s.points.mouth.x, y: s.points.mouth.y - 8 });
    s = await state('jars');
    await drag({ x: s.points.lid.x + 60, y: s.points.lid.y }, { x: s.points.lid.x - 100, y: s.points.lid.y });
    await when('window.fa.screens.jars.state.words.feel.startsWith(\'Still sweating\')', 'the jar to say it is sweating');
    s = await state('jars');
    const bottom = await page(`document.querySelector('.jars-feel').getBoundingClientRect().bottom`);
    // The arrow reaches 37 pixels above the point the lid is touched at.
    check(bottom <= s.points.lid.y - 37, `the words end ${Math.round(bottom - (s.points.lid.y - 37))} pixels below the arrow's top`);
    await back();
  });

  check(!errors.length, `the page threw: ${errors[0]}`);
  socket.close();
}

const chromePath = CHROMES.filter(Boolean).find((path) => existsSync(path));
if (chromePath && typeof WebSocket === 'function') {
  await run('the built page plays it by touch', () => byTouch(chromePath));
} else {
  console.log('  !! SKIPPED the touch half: no Chrome or Chromium, or a node without WebSocket');
  if (process.env.CI) failed += 1;
}

process.exit(failed ? 1 : 0);
