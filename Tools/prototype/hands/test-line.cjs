// Drives the drying line with real touches at three upright phone sizes: every
// action, both ways of doing each, and once more with reduced motion.
//
//   node Tools/prototype/hands/test-line.cjs [port] [screenshot folder]
//
// It builds its own copy of the try-out in a temporary folder and serves it, so
// nothing else has to be running. Needs Node and Playwright with Chromium.
'use strict';

const { execFileSync, execSync } = require('node:child_process');
const fs = require('node:fs');
const http = require('node:http');
const os = require('node:os');
const path = require('node:path');

let chromium;
try {
  ({ chromium } = require('playwright'));
} catch (error) { // installed for the whole machine
  ({ chromium } = require(path.join(execSync('npm root -g').toString().trim(), 'playwright')));
}

const PORT = Number(process.argv[2]) || 8101;
const work = fs.mkdtempSync(path.join(os.tmpdir(), 'hands-line-'));
const site = path.join(work, 'site');
const shots = path.resolve(process.argv[3] || path.join(work, 'shots'));
const SIZES = [[320, 568], [360, 640], [390, 844]];
const failures = [];
let checks = 0;

function build() {
  execFileSync('bash', [path.join(__dirname, 'build.sh'), site], { stdio: 'pipe' });
  // Only the line is under test: the jars stand aside, whatever state they are in.
  fs.writeFileSync(path.join(site, 'jars.js'), `export const VARIANTS = {};
export function createJars() { const el = document.createElement('div'); return { el, region: 'full', opened() {}, update() {}, forget() {}, closed() {}, use() {} }; }
`);
  fs.writeFileSync(path.join(site, 'jars.css'), '');
}

function serve() {
  const types = { '.html': 'text/html; charset=utf-8', '.js': 'text/javascript', '.css': 'text/css' };
  const server = http.createServer((request, response) => {
    const name = path.basename(new URL(request.url, 'http://local').pathname) || 'index.html';
    if (name === 'favicon.ico') { response.writeHead(204); response.end(); return; }
    fs.readFile(path.join(site, name), (error, data) => {
      response.writeHead(error ? 404 : 200, { 'content-type': types[path.extname(name)] || 'application/octet-stream' });
      response.end(error ? '' : data);
    });
  });
  return new Promise((resolve, reject) => {
    server.once('error', reject);
    server.listen(PORT, '127.0.0.1', () => resolve(server));
  });
}

async function phone(browser, [width, height], reducedMotion = 'no-preference') {
  const context = await browser.newContext({ viewport: { width, height }, hasTouch: true, isMobile: true, deviceScaleFactor: 2, reducedMotion });
  const page = await context.newPage();
  const label = `${width}x${height}${reducedMotion === 'reduce' ? '-calm' : ''}`;
  page.on('pageerror', (error) => failures.push(`${label}: page error: ${error.message}`));
  page.on('console', (message) => { if (message.type() === 'error') failures.push(`${label}: console: ${message.text()}`); });
  await page.goto(`http://127.0.0.1:${PORT}/`);
  await page.waitForFunction(() => window.hands?.screens.line.state.hung?.length === 3);
  const cdp = await context.newCDPSession(page);

  const t = {
    page,
    context,
    label,
    wait: (ms) => page.waitForTimeout(ms),
    state: () => page.evaluate(() => window.hands.screens.line.state),
    view: () => page.evaluate(() => window.hands.core.view),
    branch: async (id) => (await t.view()).line.branches.find((b) => b.id === id),
    check(ok, what) {
      checks += 1;
      if (!ok) { failures.push(`${label}: ${what}`); console.log(`  FAIL ${label}: ${what}`); }
    },
    touch: (type, p) => cdp.send('Input.dispatchTouchEvent', { type, touchPoints: p ? [{ x: p.x, y: p.y, id: 1 }] : [] }),
    // A finger from one point to another. end: false leaves it down.
    async drag(from, to, { steps = 10, end = true } = {}) {
      await t.touch('touchStart', from);
      await t.wait(30);
      for (let i = 1; i <= steps; i += 1) {
        await t.touch('touchMove', { x: from.x + ((to.x - from.x) * i) / steps, y: from.y + ((to.y - from.y) * i) / steps });
        await t.wait(16);
      }
      if (end) await t.lift();
    },
    async lift() { await t.touch('touchEnd'); await t.wait(60); },
    async tap(p) { await t.touch('touchStart', p); await t.wait(40); await t.lift(); },
    async tapOn(selector) {
      // A finger takes a moment to get to a button, and the driven browser can swallow
      // a tap that lands the instant a quick drag ends.
      await t.wait(250);
      await page.locator(selector).scrollIntoViewIfNeeded(); // the Ways menu scrolls
      const box = await page.locator(selector).boundingBox();
      await t.tap({ x: box.x + box.width / 2, y: box.y + box.height / 2 });
    },
    mode: (name) => t.tapOn(`[data-mode="${name}"]`),
    again: () => t.tapOn('[data-act="again"]'),
    skip: () => t.tapOn('[data-act="skip"]'),
    async pick(action, key) {
      await t.tapOn('[data-act="ways"]');
      await t.tapOn(`[data-way="${action}"][data-key="${key}"]`);
      await t.tapOn('[data-act="ways"]');
      t.check((await t.state()).ways[action] === key, `picking ${action} ${key} in the Ways menu`);
    },
    // The named branch's grab point, from the screen's own report.
    async at(id, list = 'hung') { return (await t.state())[list].find((b) => b.id === id); },
    // What was heard and felt while doing this.
    async during(action) {
      const before = (await t.state()).heard;
      await action();
      const after = await t.state();
      return after.heard > before ? after.events.slice(before - after.heard) : [];
    },
    shot: (name) => page.screenshot({ path: path.join(shots, `${label}-${name}.png`) }),
    word: () => page.locator('.line-word').textContent(),
    // Where to put the finger so a carried branch's clip lands on this rail.
    async rail(rail, spot) {
      const { rails, lift } = await t.state();
      return { x: rails.left + ((rails.right - rails.left) * spot) / 1000, y: rails[rail] + lift };
    },
  };
  return t;
}

async function fits(t, what) {
  const fit = await t.page.evaluate(() => {
    const screen = document.querySelector('.screen.dryline');
    const help = screen.querySelector('.line-help');
    const stage = screen.querySelector('.line-stage');
    const small = [...screen.querySelectorAll('button')].filter((b) => b.offsetParent).map((b) => [b.textContent.trim().slice(0, 14), b.getBoundingClientRect()])
      .filter(([, r]) => r.width < 44 || r.height < 44 || r.right > innerWidth + 0.5 || r.bottom > innerHeight + 0.5).map(([name, r]) => `${name} ${r.width | 0}x${r.height | 0}`);
    return {
      scroll: screen.scrollHeight - screen.clientHeight,
      page: Math.max(document.scrollingElement.scrollHeight - innerHeight, document.scrollingElement.scrollWidth - innerWidth),
      help: help.scrollWidth - help.clientWidth,
      stage: stage.clientHeight,
      action: getComputedStyle(stage).touchAction,
      small,
    };
  });
  t.check(fit.scroll <= 0 && fit.page <= 0, `${what}: nothing scrolls (${fit.scroll}, ${fit.page})`);
  t.check(fit.help <= 0, `${what}: the help line fits (${fit.help}px over)`);
  t.check(!fit.small.length, `${what}: every button is at least 44px and on screen: ${fit.small.join(', ')}`);
  t.check(fit.stage > 300 && fit.action === 'none', `${what}: the stage has room and takes no scrolling (${fit.stage}, ${fit.action})`);
}

async function hangCarry(t) {
  await fits(t, 'hang');
  await t.shot('hang-start');

  let target = await t.rail('line', 325);
  const sounds = await t.during(async () => {
    await t.drag(await t.at(4, 'basket'), target, { end: false });
    t.check((await t.state()).held === 4, 'the basket branch follows the finger');
    await t.shot('hang-carry-held');
    await t.lift();
    await t.wait(200);
  });
  let b = await t.branch(4);
  t.check(b.place === 'line' && Math.abs(b.at - 325) <= 12 && !b.touching.length, `carried 4 onto the line with room (${b.place} ${b.at})`);
  t.check(sounds.includes('Clip') && sounds.includes('buzz:Small'), `clipping is heard and felt: ${sounds}`);
  await t.wait(900);
  t.check((await t.word()) === 'Clipped, with room', `says it has room: ${await t.word()}`);
  await t.shot('hang-carry-clipped');

  await t.drag(await t.at(5, 'basket'), await t.rail('lamp', 500));
  b = await t.branch(5);
  t.check(b.place === 'lamp' && Math.abs(b.at - 500) <= 12, `carried 5 to the rail by the lamp (${b.place} ${b.at})`);
  await t.wait(500);

  // A hung one can be moved. Put it between two others: it warns, then tangles.
  target = await t.rail('line', 238);
  await t.drag(await t.at(5), target, { end: false });
  t.check((await t.state()).preview.length >= 2, 'the ones it would touch darken before you let go');
  await t.shot('hang-carry-nearly-touching');
  await t.lift();
  b = await t.branch(5);
  t.check(b.place === 'line' && b.touching.includes(1) && b.touching.includes(4), `5 touches 1 and 4 (${b.touching})`);
  await t.wait(1200);
  await t.shot('hang-carry-tangled');

  // The phone takes the touch away half way: nothing moves.
  const two = await t.branch(2);
  const from = await t.at(2);
  await t.drag(from, { x: from.x - 90, y: from.y - 40 }, { end: false });
  t.check((await t.state()).held === 2, '2 is in the hand before the cancel');
  await t.touch('touchCancel');
  await t.wait(100);
  t.check((await t.state()).held === null, 'a cancelled touch lets go');
  const after = await t.branch(2);
  t.check(after.place === two.place && after.at === two.at, 'and the branch stays where it was');

  // Let go of a basket branch in mid-air: back into the basket.
  await t.again();
  const { rails } = await t.state();
  await t.drag(await t.at(4, 'basket'), { x: rails.left + 40, y: (await t.state()).bench + 40 });
  t.check((await t.branch(4)).place === 'basket', 'dropped short of a rail, it goes back to the basket');

  const poke = await t.during(async () => t.tap(await t.at(3)));
  t.check(poke.includes('Crackle'), `a tap on a dry branch crackles: ${poke}`);
  const soft = await t.during(async () => t.tap(await t.at(1)));
  t.check(soft.includes('Rustle'), `a tap on a fresh one rustles: ${soft}`);
}

async function hangPeg(t) {
  await t.again();
  await t.pick('hang', 'peg');
  await fits(t, 'hang peg');
  const { rails } = await t.state();
  const on = (rail, spot) => ({ x: rails.left + ((rails.right - rails.left) * spot) / 1000, y: rails[rail] });

  await t.tap(on('lamp', 700));
  t.check((await t.view()).line.branches.filter((b) => b.place === 'basket').length === 2, 'a quick tap is not enough to open the peg');

  const sounds = await t.during(async () => {
    await t.touch('touchStart', on('line', 325));
    await t.wait(110);
    await t.shot('hang-peg-squeezing');
    await t.wait(450);
    await t.shot('hang-peg-open');
    await t.lift();
  });
  let b = await t.branch(4);
  t.check(b.place === 'line' && Math.abs(b.at - 325) <= 8, `the peg snapped shut on 4 (${b.place} ${b.at})`);
  t.check(sounds.includes('Clip') && sounds.includes('buzz:Small'), `the peg is heard and felt: ${sounds}`);

  // Hold, slide along the other rail, let go.
  await t.touch('touchStart', on('lamp', 700));
  await t.wait(450);
  for (let spot = 680; spot >= 300; spot -= 38) { await t.touch('touchMove', on('lamp', spot)); await t.wait(16); }
  await t.shot('hang-peg-slid');
  await t.lift();
  b = await t.branch(5);
  t.check(b.place === 'lamp' && Math.abs(b.at - 300) <= 20, `slid along and clipped by the lamp (${b.place} ${b.at})`);

  // Move one that's already up.
  await t.wait(700);
  const one = await t.at(1);
  await t.touch('touchStart', one);
  await t.wait(420);
  const moved = { x: one.x - (rails.right - rails.left) * 0.1, y: one.y };
  for (let i = 1; i <= 6; i += 1) { await t.touch('touchMove', { x: one.x + ((moved.x - one.x) * i) / 6, y: one.y }); await t.wait(16); }
  await t.lift();
  b = await t.branch(1);
  t.check(b.place === 'line' && Math.abs(b.at - 50) <= 20, `re-pegged 1 further along (${b.place} ${b.at})`);

  // Cancel while squeezing: nothing happens.
  const before = JSON.stringify((await t.view()).line.branches.map((x) => [x.place, x.at]));
  await t.touch('touchStart', on('lamp', 800));
  await t.wait(420);
  await t.touch('touchCancel');
  await t.wait(80);
  t.check(before === JSON.stringify((await t.view()).line.branches.map((x) => [x.place, x.at])), 'a cancelled peg clips nothing');
  await t.pick('hang', 'carry');
}

async function bend(t, variant) {
  await t.again();
  await t.pick('bend', variant);
  await t.mode('bend');
  await fits(t, `bend ${variant}`);
  const pull = 125;
  const choose = async (id) => { await t.tapOn(`[data-branch="${id}"]`); await t.wait(600); };
  const bendIt = async (name, far = pull) => {
    const { grab } = (await t.state()).bend;
    let during;
    const sounds = await t.during(async () => {
      await t.drag(grab, { x: grab.x, y: grab.y + far }, { steps: 16, end: false });
      await t.wait(90);
      during = (await t.state()).bend;
      await t.shot(`bend-${variant}-${name}`);
      await t.lift();
    });
    return { sounds, during };
  };

  await choose(1);
  t.check((await t.state()).bend.stem === 'bends', 'branch 1 is fresh');
  let r = await bendIt('fresh');
  t.check(!r.during.broken && !r.during.crumbled && r.during.bent > 40, `fresh bends a long way (${r.during.bent})`);
  t.check(!r.sounds.some((s) => ['Snap', 'Creak', 'Crumble', 'buzz:Snap', 'buzz:Creak'].includes(s)), `and quietly: ${r.sounds}`);
  await t.wait(1500);
  t.check(Math.abs((await t.state()).bend.bent) < 4, 'and springs back');

  await choose(2);
  r = await bendIt('near-dry');
  t.check((await t.state()).bend.stem === 'creaks' && !r.during.broken && r.during.creaks >= 2, `near-dry creaks and holds (${r.during.creaks})`);
  t.check(r.sounds.includes('Creak') && r.sounds.includes('buzz:Creak') && !r.sounds.includes('Snap'), `creaks are heard and felt: ${r.sounds}`);
  t.check((await t.word()) === 'It creaked', `says it creaked: ${await t.word()}`);

  await choose(3);
  r = await bendIt('dry');
  t.check(r.during.broken, 'dry snaps');
  t.check(r.sounds.includes('Snap') && r.sounds.includes('buzz:Snap'), `the snap is heard and felt: ${r.sounds}`);
  await t.wait(500);
  await t.shot(`bend-${variant}-dry-after`);
  await t.tap((await t.state()).bend.grab);
  t.check(!(await t.state()).bend.broken, 'touching again brings a fresh twig');
  // A small bend of a dry one only resists.
  await t.wait(500);
  r = await bendIt('dry-gently', 30);
  t.check(!r.during.broken && r.during.bent > 4, `dry is stiff before it breaks (${r.during.bent})`);

  for (let i = 0; i < 3; i += 1) await t.skip();
  await t.wait(400);
  await choose(3);
  t.check((await t.state()).bend.stem === 'crumbles', 'nine hours on, branch 3 is over-dry');
  r = await bendIt('over-dry', 50);
  t.check(r.during.crumbled && r.sounds.includes('Crumble'), `over-dry crumbles: ${r.sounds}`);
  await t.wait(800);
  await t.shot(`bend-${variant}-over-dry-after`);

  // Stems are never taken off the line by testing them.
  t.check((await t.branch(3)).place === 'line', 'bending moves nothing in the game');
}

async function weighPan(t) {
  await t.again();
  await t.pick('weigh', 'pan');
  await t.mode('weigh');
  await fits(t, 'weigh pan');
  const onto = async (id) => t.drag(await t.at(id), (await t.state()).pan, { steps: 12 });

  await onto(1);
  const wet = (await t.branch(1)).grams;
  await t.wait(2200);
  let s = await t.state();
  let b = await t.branch(1);
  t.check(s.pan.on === 1 && s.pan.settled && s.pan.reading === b.grams, `1 is on the scale and it settles (${s.pan.reading} of ${b.grams})`);
  t.check(b.tag && b.tag.grams === wet, 'the first weighing goes on the tag');
  t.check((await t.word()) === 'Written on its tag', `says so: ${await t.word()}`);
  await t.shot('weigh-pan-first');

  const { pan } = await t.state();
  await t.tap(pan);
  await t.wait(500);
  t.check((await t.state()).pan.on === null && (await t.at(1)), 'a tap on the pan hangs it back up');

  await t.skip();
  await t.wait(300);
  await onto(1);
  await t.wait(2200);
  b = await t.branch(1);
  t.check(b.tag.grams === wet && b.grams < wet, `the tag keeps the earlier weight (${b.tag.grams}, now ${b.grams})`);
  t.check((await t.word()) === 'Lighter than its tag', `says it's lighter: ${await t.word()}`);
  await t.shot('weigh-pan-later');

  // A second branch takes the first one's place.
  await onto(2);
  await t.wait(900);
  t.check((await t.state()).pan.on === 2 && (await t.at(1)), 'the next one takes the pan');

  // Drag it off and let go in the air: back to its peg.
  const off = (await t.state()).pan;
  await t.drag(off, { x: off.x + 60, y: off.y - 180 });
  await t.wait(500);
  t.check((await t.state()).pan.on === null && (await t.at(2)), 'dragged off, it goes home');

  // The empty pan gives under a finger.
  await t.touch('touchStart', off);
  await t.touch('touchMove', { x: off.x, y: off.y + 30 });
  await t.wait(500);
  t.check((await t.state()).pan.reading > 2, 'pushing the pan moves the reading');
  await t.lift();
  await t.wait(1200);
  t.check((await t.state()).pan.reading < 0.3, 'and it springs back to nothing');
}

async function weighBeam(t) {
  await t.again();
  await t.pick('weigh', 'beam');
  await t.mode('weigh');
  await fits(t, 'weigh beam');
  await t.drag(await t.at(2), (await t.state()).beam.hook, { steps: 12 });
  await t.wait(900);
  let s = await t.state();
  t.check(s.beam.on === 2 && !s.beam.level, '2 hangs on the hook, out of balance');
  t.check(!(await t.branch(2)).tag, 'nothing is weighed until it balances');
  await t.shot('weigh-beam-tipped');

  const b = await t.branch(2);
  const x = (grams) => s.beam.r0 + ((s.beam.r1 - s.beam.r0) * grams) / s.beam.most;
  const sounds = await t.during(async () => {
    await t.drag({ x: x(0), y: s.beam.y }, { x: x(b.grams), y: s.beam.y }, { steps: 24, end: false });
    await t.lift();
  });
  await t.wait(1200);
  s = await t.state();
  t.check(s.beam.level && s.beam.value === b.grams, `the weight clicks into balance (${s.beam.value} of ${b.grams})`);
  t.check(sounds.includes('Tick') && sounds.includes('Clink') && sounds.includes('buzz:Small'), `notches and balance are heard and felt: ${sounds}`);
  t.check((await t.branch(2)).tag?.grams === b.grams, 'balancing writes the tag');
  await t.shot('weigh-beam-level');

  await t.skip();
  await t.wait(900);
  s = await t.state();
  t.check((await t.branch(2)).grams < b.grams && !s.beam.level && s.beam.value === b.grams, 'later it is lighter, so the beam tips and the weight stays put');
  await t.shot('weigh-beam-later');
  const now = await t.branch(2);
  await t.drag({ x: x(s.beam.value), y: s.beam.y }, { x: x(15), y: s.beam.y });
  t.check(!(await t.state()).beam.level, 'slid past, it tips again');
  await t.drag({ x: x(15), y: s.beam.y }, { x: x(now.grams), y: s.beam.y }, { steps: 20 });
  t.check((await t.state()).beam.level && (await t.branch(2)).tag.grams === b.grams, 'balanced again, the tag still has the first weight');

  await t.tap((await t.state()).beam.hook);
  await t.wait(400);
  t.check((await t.state()).beam.on === null && (await t.at(2)), 'a tap takes it off the hook');
}

async function downTug(t) {
  await t.again();
  await t.pick('down', 'tug');
  await t.mode('down');
  await fits(t, 'down tug');
  await t.shot('down-tug-start');
  const three = await t.branch(3);
  let p = await t.at(3);

  await t.drag(p, { x: p.x, y: p.y + 45 }, { end: false });
  await t.shot('down-tug-stretched');
  await t.lift();
  t.check((await t.branch(3)).place === 'line', 'a short pull springs back');

  await t.drag(p, { x: p.x, y: p.y + 120 }, { end: false });
  await t.touch('touchCancel');
  await t.wait(500);
  // The peg had already let go by then; a cancel before that changes nothing.
  t.check((await t.branch(3)).place === 'tray', 'a long pull takes it down');

  await t.again();
  await t.mode('down');
  p = await t.at(3);
  await t.drag(p, { x: p.x, y: p.y + 45 }, { end: false });
  await t.touch('touchCancel');
  await t.wait(200);
  t.check((await t.branch(3)).place === 'line', 'a cancelled short pull changes nothing');

  const sounds = await t.during(async () => {
    await t.drag(p, { x: p.x, y: p.y + 110 }, { steps: 12 });
    await t.shot('down-tug-falling');
    await t.wait(900);
  });
  t.check((await t.branch(3)).place === 'tray', 'tugged into the tray');
  const { tray } = await t.view();
  t.check(Math.abs(tray.grams - (12 + three.grams)) < 0.11, `the tray got its ${three.grams} g (${tray.grams})`);
  t.check(['Clip', 'Crackle', 'buzz:Creak', 'buzz:Small'].every((s) => sounds.includes(s)), `the peg gives and the branch lands: ${sounds}`);
  t.check((await t.state()).falling === 0 && (await t.word()) === 'In the tray, crisp', `it has landed and says how: ${await t.word()}`);
  await t.shot('down-tug-done');
}

async function downLift(t) {
  await t.again();
  await t.pick('down', 'lift');
  await t.mode('down');
  await fits(t, 'down lift');
  const one = await t.branch(1);
  let p = await t.at(1);
  await t.drag(p, { x: p.x + 70, y: p.y + 30 });
  const after = await t.branch(1);
  t.check(after.place === 'line' && after.at === one.at, 'let go away from the tray, it goes back on its peg');
  await t.wait(400);

  p = await t.at(2);
  const two = await t.branch(2);
  const { tray } = await t.state();
  await t.drag(p, { x: tray.x, y: tray.y }, { steps: 14, end: false });
  await t.shot('down-lift-held');
  await t.lift();
  await t.wait(700);
  t.check((await t.branch(2)).place === 'tray', 'laid in the tray');
  t.check(Math.abs((await t.view()).tray.grams - (12 + two.grams)) < 0.11, 'and its grams went in');
  await t.shot('down-lift-done');
}

async function ways(t) {
  await t.again();
  await t.tapOn('[data-act="ways"]');
  const menu = await t.page.evaluate(() => [...document.querySelectorAll('#ways [data-way]')].map((b) => [b.dataset.way, b.textContent, b.getBoundingClientRect().height]));
  for (const action of ['hang', 'bend', 'weigh', 'down']) {
    const mine = menu.filter(([way]) => way === action);
    t.check(mine.length === 2 && mine.filter(([, name]) => name.startsWith('★')).length === 1, `${action} has two ways and one pick`);
  }
  t.check(menu.every(([, , tall]) => tall >= 44), 'the ways are big enough to tap');
  await t.shot('ways');
  await t.tapOn('[data-act="ways"]');
}

async function reducedMotion(browser) {
  const t = await phone(browser, [360, 640], 'reduce');
  await t.drag(await t.at(4, 'basket'), await t.rail('line', 325));
  t.check((await t.branch(4)).place === 'line', 'calm: clipped');
  const still = await t.at(4);
  await t.wait(250);
  const later = await t.at(4);
  t.check(still.x === later.x && still.y === later.y, 'calm: nothing bounces after');
  await t.mode('bend');
  await t.tapOn('[data-branch="3"]');
  const { grab } = (await t.state()).bend;
  const sounds = await t.during(async () => t.drag(grab, { x: grab.x, y: grab.y + 125 }, { steps: 12 }));
  t.check(sounds.includes('Snap') && sounds.includes('buzz:Snap'), 'calm: the snap is still heard and felt');
  await t.shot('bend-dry');
  await t.mode('weigh');
  await t.drag(await t.at(1), (await t.state()).pan);
  await t.wait(120);
  t.check((await t.state()).pan.settled, 'calm: the scale reads at once');
  await t.mode('down');
  const p = await t.at(2);
  await t.drag(p, { x: p.x, y: p.y + 110 });
  await t.wait(120);
  t.check((await t.branch(2)).place === 'tray' && (await t.state()).falling === 0, 'calm: it is in the tray at once');
  await t.context.close();
}

(async () => {
  let server;
  let browser;
  try {
    build();
    fs.mkdirSync(shots, { recursive: true });
    server = await serve();
    browser = await chromium.launch();
    for (const size of SIZES) {
      const t = await phone(browser, size);
      console.log(t.label);
      for (const [name, job] of [['hang carry', hangCarry], ['hang peg', hangPeg], ['bend middle', (x) => bend(x, 'middle')], ['bend tip', (x) => bend(x, 'tip')],
        ['weigh pan', weighPan], ['weigh beam', weighBeam], ['down tug', downTug], ['down lift', downLift], ['ways', ways]]) {
        const before = failures.length;
        try {
          await job(t);
        } catch (error) {
          failures.push(`${t.label}: ${name} stopped: ${error.message.split('\n')[0]}`);
          await t.touch('touchCancel').catch(() => {});
        }
        console.log(`  ${failures.length === before ? 'ok  ' : 'FAIL'} ${name}`);
      }
      await t.context.close();
    }
    await reducedMotion(browser);
  } finally {
    await browser?.close();
    server?.close();
  }
  console.log(`${checks} checks, ${failures.length} failed. Screenshots: ${shots}`);
  for (const failure of failures) console.log(`  ${failure}`);
  process.exitCode = failures.length ? 1 : 0;
})().catch((error) => { console.error(error); process.exit(1); });
