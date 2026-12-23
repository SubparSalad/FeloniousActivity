// Drives the curing jars with real touch events, every action done both ways, at
// three phone sizes. From the project's folder:
//
//   node Tools/prototype/hands/test-jars.cjs [port] [folder for screenshots]
//
// It builds the page into a temporary folder, serves it itself and needs only
// Playwright with Chromium. The line game has a test of its own, so its screen
// is replaced by an empty one here.

const { chromium } = require('playwright');
const { execFileSync } = require('node:child_process');
const assert = require('node:assert/strict');
const fs = require('node:fs');
const http = require('node:http');
const os = require('node:os');
const path = require('node:path');

const PORT = Number(process.argv[2] || process.env.PORT || 8102);
const SHOTS = path.resolve(process.argv[3] || path.join(os.tmpdir(), 'hands-jars-shots'));
const SIZES = (process.env.SIZES || '320x568,360x640,390x844').split(',').map((s) => s.split('x').map(Number));
const TYPES = { '.html': 'text/html', '.js': 'text/javascript', '.css': 'text/css' };

function build() {
  const out = fs.mkdtempSync(path.join(os.tmpdir(), 'hands-jars-'));
  execFileSync('bash', [path.join(__dirname, 'build.sh'), out], { stdio: 'pipe' });
  fs.writeFileSync(path.join(out, 'line.js'), `export const VARIANTS = {};
export function createLine() { const el = document.createElement('div'); el.className = 'screen'; return { el, region: 'full', opened() {}, update() {}, forget() {}, closed() {}, use() {} }; }
`);
  return out;
}

function serve(root) {
  const server = http.createServer((request, response) => {
    const name = path.basename(new URL(request.url, 'http://x').pathname) || 'index.html';
    fs.readFile(path.join(root, name), (error, body) => {
      if (error) { response.writeHead(name === 'favicon.ico' ? 204 : 404); response.end(); return; }
      response.writeHead(200, { 'content-type': TYPES[path.extname(name)] || 'application/octet-stream', 'cache-control': 'no-store' });
      response.end(body);
    });
  });
  return new Promise((resolve, reject) => {
    server.once('error', reject);
    server.listen(PORT, '127.0.0.1', () => resolve(server));
  });
}

// ---------- One phone ----------

async function phone(browser, [width, height]) {
  const context = await browser.newContext({ viewport: { width, height }, hasTouch: true, isMobile: true, deviceScaleFactor: 2 });
  const page = await context.newPage();
  const errors = [];
  page.on('pageerror', (error) => errors.push(error.message));
  page.on('console', (message) => { if (message.type() === 'error') errors.push(message.text()); });
  await page.addInitScript(() => { window.buzzed = []; navigator.vibrate = (pattern) => { window.buzzed.push(pattern); return true; }; });
  await page.goto(`http://127.0.0.1:${PORT}/index.html`);
  const cdp = await context.newCDPSession(page);
  const size = `${width}x${height}`;

  const touch = (type, points = []) => cdp.send('Input.dispatchTouchEvent', { type, touchPoints: points.map((p, id) => ({ x: p.x, y: p.y, id })) });
  const wait = (ms) => page.waitForTimeout(ms);
  const state = () => page.evaluate(() => window.hands.screens.jars.state);
  const view = () => page.evaluate(() => window.hands.core.view);
  const jarOf = async (id) => (await view()).jars[id - 1];
  const clearLog = () => page.evaluate(() => window.hands.screens.jars.clearLog());
  const shot = (name) => page.screenshot({ path: path.join(SHOTS, `${size}-${name}.png`) });
  const until = async (what, check, ms = 5000) => {
    const end = Date.now() + ms;
    for (;;) {
      if (await check()) return;
      if (Date.now() > end) assert.fail(`${size}: never happened: ${what} ${JSON.stringify({ ...(await state()), log: undefined })}`);
      await wait(60);
    }
  };

  async function tap(selector) {
    await page.locator(selector).scrollIntoViewIfNeeded(); // the Ways list is longer than a small phone
    const box = await page.locator(selector).boundingBox();
    assert.ok(box, `${selector} isn't on screen`);
    await page.touchscreen.tap(box.x + box.width / 2, box.y + box.height / 2);
    await wait(120);
  }

  // Moves one finger, or two, from their starts to their ends.
  async function slide(from, to, ms) {
    const steps = Math.max(3, Math.round(ms / 20));
    for (let i = 1; i <= steps; i += 1) {
      await touch('touchMove', from.map((p, k) => ({ x: p.x + (to[k].x - p.x) * (i / steps), y: p.y + (to[k].y - p.y) * (i / steps) })));
      await wait(16);
    }
  }

  async function drag(from, to, ms = 300) {
    await touch('touchStart', [from]);
    await slide([from], [to], ms);
    await touch('touchEnd');
  }

  const move = (p, dx, dy) => ({ x: p.x + dx, y: p.y + dy });

  async function choose(action, key) {
    await tap('[data-act="ways"]');
    await tap(`[data-way="${action}"][data-key="${key}"]`);
    await tap('[data-act="ways"]');
    assert.equal((await state()).ways[action], key);
  }

  async function pick(id) {
    await wait(250); // no thumb gets from a drag to the shelf any faster
    await tap(`[data-jar="${id}"]`);
    assert.equal((await state()).picked, id);
    await wait(500);
  }

  async function startOver() {
    await tap('[data-act="again"]');
    await wait(400);
  }

  // ----- The lid -----

  async function openLid(label = '') {
    const s = await state();
    const { lid } = s.points;
    if (s.ways.lid === 'twist') {
      const from = move(lid, -70, 0);
      await touch('touchStart', [from]);
      await slide([from], [move(from, 66, 0)], 200);
      if (label) await shot(`${label}-mid`);
      await slide([move(from, 66, 0)], [move(from, 165, 0)], 260);
      await touch('touchEnd');
    } else {
      await touch('touchStart', [lid]);
      await slide([lid], [move(lid, 0, -40)], 160);
      if (label) await shot(`${label}-mid`);
      await slide([move(lid, 0, -40)], [move(lid, 0, -100)], 200);
      await touch('touchEnd');
    }
    await until('the lid comes off', async () => (await jarOf(s.picked)).lidOff);
  }

  async function closeLid(label = '') {
    await wait(500);
    const s = await state();
    const { lid, mouth } = s.points;
    await drag(lid, move(mouth, 0, -4), 420);
    if (s.ways.lid === 'twist') {
      await until('the lid sits on the mouth', async () => (await state()).lid.where === 'seated');
      assert.ok((await jarOf(s.picked)).lidOff, 'a lid only set down is still off');
      await wait(200);
      if (label) await shot(`${label}-seated`);
      const from = move((await state()).points.lid, -55, 0);
      await drag(from, move(from, 125, 0), 360);
    }
    await until('the lid goes on', async () => !(await jarOf(s.picked)).lidOff);
    assert.equal((await state()).lid.where, 'on');
  }

  // ----- Filling -----

  async function tipFor(ms, label = '') {
    const { tray } = (await state()).points;
    await touch('touchStart', [tray]);
    await slide([tray], [move(tray, 0, -150)], 300);
    await wait(ms);
    if (label) await shot(label);
    await touch('touchEnd');
    await wait(900);
  }

  async function flick(dx = 0, ms = 90) {
    const { tray } = (await state()).points;
    await drag(move(tray, dx, 0), move(tray, dx * 0.7, -110), ms);
  }

  // ----- Squeezing -----

  async function squeeze(label) {
    const s = await state();
    const { jar, bud } = s.points;
    const r = s.size.bud;
    if (s.ways.squeeze === 'pinch') {
      const start = [move(bud, -r - 22, 6), move(bud, r + 22, -6)];
      await touch('touchStart', start);
      await wait(250);
      await slide(start, [move(bud, -16, 2), move(bud, 16, -2)], 520);
    } else {
      await touch('touchStart', [jar]);
      await wait(1150);
    }
    await wait(200);
    const down = (await state()).hand;
    await shot(`${label}-squeezing`);
    await touch('touchEnd');
    await wait(130);
    const soon = (await state()).hand;
    await wait(1500);
    const later = (await state()).hand;
    await shot(`${label}-released`);
    return { down, soon, later };
  }

  async function putBack() {
    await until('the bud goes back in the jar', async () => !(await state()).hand, 6000);
  }

  // ----- The run -----

  async function layout() {
    const report = await page.evaluate(() => {
      const screen = document.querySelector('.screen.jars');
      const help = screen.querySelector('.jars-help');
      return {
        page: [document.documentElement.scrollWidth - innerWidth, document.documentElement.scrollHeight - innerHeight],
        screen: [screen.scrollWidth - screen.clientWidth, screen.scrollHeight - screen.clientHeight],
        help: help.scrollWidth - help.clientWidth,
        // The page's own top bar belongs to hands.css, so only this screen's buttons.
        small: [...document.querySelectorAll('.jars button:not([hidden])')].map((b) => b.getBoundingClientRect()).filter((b) => b.width < 44 || b.height < 44).length,
        action: getComputedStyle(screen.querySelector('canvas')).touchAction,
        bench: screen.querySelector('canvas').getBoundingClientRect().toJSON(),
      };
    });
    assert.ok(report.page.every((n) => n <= 0), `the page scrolls ${report.page}`);
    assert.ok(report.screen.every((n) => n <= 0), `the screen scrolls ${report.screen}`);
    assert.ok(report.help <= 0, `the help line is cut off: ${(await state()).words.help}`);
    assert.equal(report.small, 0, 'a button is under 44px');
    assert.equal(report.action, 'none');
    const s = await state();
    for (const [name, p] of Object.entries(s.points)) {
      assert.ok(p.x >= 0 && p.x <= width && p.y >= report.bench.top && p.y <= height, `${name} is off the screen: ${JSON.stringify(p)}`);
    }
  }

  await tap('[data-tab="jars"]');
  await wait(400);
  await layout();
  await shot('start');

  for (const way of ['twist', 'pull']) {
    await startOver();
    await choose('lid', way);
    await pick(3);
    let s = await state();
    assert.equal((await jarOf(3)).sign, 'fog');
    assert.ok(s.fog > 0.5, 'the damp jar is fogged');
    await shot(`lid-${way}-fogged`);
    await layout();

    // With the lid on there's no getting at the bud.
    await page.touchscreen.tap(s.points.jar.x, s.points.jar.y);
    await wait(150);
    assert.match((await state()).words.feel, /lid’s on/i);
    assert.equal((await state()).hand, null);

    // Half a try: the lid stays on.
    const { lid } = s.points;
    if (way === 'twist') await drag(move(lid, -20, 0), move(lid, 8, 0), 160);
    else await drag(lid, move(lid, 0, -28), 160);
    await wait(250);
    assert.equal((await jarOf(3)).lidOff, false);
    s = await state();
    assert.equal(s.lid.turn, 1);

    await clearLog();
    await openLid(`lid-${way}-opening`);
    await wait(450);
    s = await state();
    assert.equal(s.words.smell, 'Sharp, like cut grass');
    await shot(`lid-${way}-smell`);
    assert.ok(s.log.includes('Pop') && s.log.includes('buzz:Pop'), `no pop: ${s.log}`);
    if (way === 'twist') assert.ok(s.log.filter((n) => n === 'Tick').length >= 3, 'the thread clicks');
    else assert.ok(s.log.includes('Creak'), 'the seal creaks');
    await until('the fog clears', async () => (await state()).fog < 0.05);
    await wait(3000);
    assert.equal((await state()).lid.where, 'off');
    await shot(`lid-${way}-off`);

    // Dropped half way back, it goes to where it was.
    const rest = (await state()).points.lid;
    await drag(rest, move(rest, -40, 8), 200);
    await wait(600);
    assert.equal((await state()).lid.where, 'off');

    await clearLog();
    await closeLid(`lid-${way}`);
    await until('the fog comes back', async () => (await state()).fog > 0.5);
    s = await state();
    assert.ok(s.log.includes('buzz:Pop'), 'it lands shut with a knock');
    await shot(`lid-${way}-on-again`);
    console.log(`  ${size} lid ${way}: opens, smells, clears, closes, fogs`);
  }
  await choose('lid', 'twist');

  // Filling: an empty jar, both ways.
  for (const way of ['tip', 'flick']) {
    await startOver();
    await choose('fill', way);
    await pick(1);

    // Against a closed lid nothing moves.
    let s = await state();
    await drag(s.points.tray, move(s.points.tray, 0, -120), 200);
    await wait(200);
    assert.equal((await jarOf(1)).grams, 0);
    assert.match((await state()).words.feel, /lid/i);

    await openLid();
    await wait(600);
    await layout();
    await clearLog();
    if (way === 'tip') {
      // Barely lifted, nothing rolls off.
      s = await state();
      await drag(s.points.tray, move(s.points.tray, 0, -40), 200);
      await wait(400);
      assert.equal((await jarOf(1)).grams, 0);
      await tipFor(500, 'fill-tip-pouring');
    } else {
      // A slow lift and let go puts the pinch back.
      s = await state();
      await drag(s.points.tray, move(s.points.tray, 0, -30), 500);
      await wait(500);
      assert.equal((await jarOf(1)).grams, 0);
      const { tray } = (await state()).points;
      await touch('touchStart', [tray]);
      await slide([tray], [move(tray, 0, -60)], 260);
      assert.equal((await state()).held, 2);
      await shot('fill-flick-held');
      await slide([move(tray, 0, -60)], [move(tray, 0, -130)], 60);
      await touch('touchEnd');
      await wait(120);
      await shot('fill-flick-flying');
      await wait(900);
    }
    let now = await view();
    const some = now.jars[0].grams;
    assert.ok(some > 0 && some < 8, `${way}: a first go adds a little, not ${some}`);
    assert.ok(Math.abs(now.tray.grams + some - 12) < 0.15, 'what left the tray is in the jar');
    s = await state();
    assert.ok(s.log.includes('Settle') && s.log.includes('buzz:Small'), `no landing: ${s.log}`);
    await shot(`fill-${way}-some`);

    let goes = 0;
    while ((await jarOf(1)).grams < 7.95 && goes < 30) {
      goes += 1;
      if (way === 'tip') await tipFor(900);
      else { await flick((goes % 3 - 1) * 34, 60 + (goes % 3) * 30); await wait(750); }
    }
    now = await view();
    assert.ok(Math.abs(now.jars[0].grams - 8) < 0.05, `${way}: it fills right up, not ${now.jars[0].grams} after ${goes} goes`);
    assert.ok(goes <= (way === 'tip' ? 6 : 12), `${way}: every go counts, but it took ${goes} more`);
    assert.ok(Math.abs(now.tray.grams - 4) < 0.15);
    assert.equal(now.jars[0].sign, 'crisp');
    await until('the buds settle', async () => (await state()).settled);
    s = await state();
    assert.equal(s.flying, 0);
    assert.ok(s.buds >= 20 && s.buds <= 22, `a full jar holds ${s.buds} buds`);
    assert.ok(s.log.includes('Clip'), 'full is heard');
    assert.ok(s.over < 0.6, `the buds stay in the jar: one is ${s.over} of a bud above the mouth`);
    await shot(`fill-${way}-full`);

    // A full jar takes no more, and says so at once.
    const full = (await state()).points.tray;
    await touch('touchStart', [full]);
    await wait(80);
    assert.match((await state()).words.feel, /Full/);
    await slide([full], [move(full, 0, -150)], 240);
    await wait(300);
    assert.equal((await state()).flying, 0);
    await touch('touchEnd');
    assert.ok(Math.abs((await view()).tray.grams - 4) < 0.15);
    console.log(`  ${size} fill ${way}: full after ${goes + 1} goes`);
  }
  await choose('fill', 'tip');

  // Squeezing: each of the three signs, both ways.
  for (const way of ['pinch', 'hold']) {
    await startOver();
    await choose('squeeze', way);
    await pick(1);
    await openLid();
    await wait(400);
    await tipFor(700);
    assert.equal((await jarOf(1)).sign, 'crisp');

    for (const [id, sign] of [[1, 'crisp'], [2, 'soft'], [3, 'fog']]) {
      if (id !== 1) {
        await pick(id);
        await openLid();
        await wait(600);
        assert.equal((await state()).words.smell, (await jarOf(id)).smell, 'the smell drifts out');
      }
      const label = `squeeze-${way}-${sign === 'fog' ? 'damp' : sign}`;
      await clearLog();
      const { down, soon, later } = await squeeze(label);
      const s = await state();
      assert.equal(down.sign, sign);
      assert.equal(s.words.feel, { crisp: 'Crackles, and sheds crumbs.', soft: 'Gives, then slowly springs back.', fog: 'Squelches, and stays squashed.' }[sign]);
      if (sign === 'crisp') {
        assert.ok(down.q > 0.18 && down.q < 0.4, `a crisp bud is stiff: ${down.q}`);
        assert.ok(down.gone > 0 && s.crumbs > 0, 'it sheds');
        assert.ok(s.log.includes('Crackle') && s.log.includes('Crumble') && s.log.includes('buzz:Pop'), `no crackle: ${s.log}`);
        assert.ok(Math.abs(soon.q) < 0.2 && Math.abs(later.q) < 0.02, `it snaps back: ${soon.q} ${later.q}`);
      } else if (sign === 'soft') {
        assert.ok(down.q > 0.45, `a soft bud gives: ${down.q}`);
        assert.ok(soon.q > 0.32, `and comes back slowly: ${soon.q}`);
        assert.ok(later.q < 0.14, `and comes all the way back: ${later.q}`);
        assert.ok(s.log.includes('Rustle') && s.log.includes('buzz:Soft'));
        assert.equal(down.gone, 0);
      } else {
        assert.ok(down.q > 0.6, `a damp bud squashes: ${down.q}`);
        assert.ok(later.q > 0.45, `and stays squashed: ${later.q}`);
        assert.ok(s.log.includes('Squish') && s.log.includes('buzz:Soft'));
        assert.equal(down.gone, 0);
      }
      await putBack();
    }

    if (way === 'pinch') {
      // One finger dragging says what's missing.
      const { jar } = (await state()).points;
      await drag(jar, move(jar, 50, 0), 200);
      assert.match((await state()).words.feel, /two fingers/);
      // A touch beside the bud puts it back.
      const { mouth } = (await state()).points;
      await page.touchscreen.tap(12, mouth.y);
      await putBack();
      assert.equal((await state()).buds > 0, true);
    }
    console.log(`  ${size} squeeze ${way}: crisp, soft and damp each answer their own way`);
  }
  await choose('squeeze', 'pinch');

  // A finger the phone takes away (a call, a system swipe) leaves nothing stuck.
  await startOver();
  await pick(1);
  let s = await state();
  await touch('touchStart', [move(s.points.lid, -50, 0)]);
  await slide([move(s.points.lid, -50, 0)], [move(s.points.lid, -10, 0)], 120);
  await touch('touchCancel');
  await wait(200);
  assert.equal((await jarOf(1)).lidOff, false);
  assert.equal((await state()).lid.turn, 1);
  await openLid();
  await wait(500);
  s = await state();
  await touch('touchStart', [s.points.tray]);
  await slide([s.points.tray], [move(s.points.tray, 0, -150)], 300);
  await wait(300);
  await touch('touchCancel');
  await wait(1200);
  s = await state();
  assert.ok(Math.abs(s.tip) < 0.02, `the tray drops back: ${s.tip}`);
  const after = (await jarOf(1)).grams;
  await wait(500);
  assert.equal((await jarOf(1)).grams, after, 'no more pouring');
  await choose('fill', 'flick');
  s = await state();
  await touch('touchStart', [s.points.tray]);
  await slide([s.points.tray], [move(s.points.tray, 0, -80)], 120);
  await touch('touchCancel');
  await wait(400);
  assert.equal((await state()).held, 0);
  assert.equal((await jarOf(1)).grams, after);
  await pick(2);
  await openLid();
  await wait(500);
  s = await state();
  await touch('touchStart', [s.points.jar]);
  await wait(200);
  await touch('touchCancel');
  await putBack();

  // The lid off for hours, and the page's other buttons.
  await tap('[data-act="skip"]');
  await tap('[data-act="skip"]');
  await until('an aired jar turns crisp', async () => (await jarOf(2)).sign === 'crisp');
  await tap('[data-tab="line"]');
  await tap('[data-tab="jars"]');
  await wait(300);
  assert.equal((await state()).picked, 2);
  assert.equal((await state()).lid.where, 'off');
  await layout();

  // Buds taken down too early: the jar they go in fogs over once it's shut.
  await choose('fill', 'tip');
  await tap('[data-act="ways"]');
  await tap('[data-tray="damp"]');
  await tap('[data-act="ways"]');
  await wait(300);
  await pick(1);
  await openLid();
  await wait(400);
  await tipFor(800);
  assert.equal((await jarOf(1)).sign, 'fog');
  await closeLid();
  await until('the new jar fogs', async () => (await state()).fog > 0.15);
  await wait(800);
  await shot('damp-tray-jarred');

  // Reduced motion: the same things work, without the bouncing and drifting.
  await page.emulateMedia({ reducedMotion: 'reduce' });
  await startOver();
  await pick(3);
  assert.equal((await state()).still, true);
  await openLid();
  await wait(300);
  assert.equal(await page.evaluate(() => getComputedStyle(document.querySelector('.jars-smell')).animationName), 'jars-fade');
  const first = await state();
  await wait(200);
  assert.equal((await state()).points.lid.x, first.points.lid.x, 'the lid is just there');
  await closeLid();
  await pick(1);
  await openLid();
  await tipFor(600);
  assert.ok((await jarOf(1)).grams > 0);
  await shot('reduced-motion');

  assert.ok((await page.evaluate(() => window.buzzed.length)) > 0, 'the phone buzzed');
  assert.deepEqual(errors, [], `page errors at ${size}`);
  console.log(`  ${size} cancels, hours, tabs, damp tray, reduced motion: fine`);
  await context.close();
}

(async () => {
  fs.mkdirSync(SHOTS, { recursive: true });
  const root = build();
  const server = await serve(root);
  const browser = await chromium.launch();
  try {
    for (const size of SIZES) await phone(browser, size);
    console.log(`All jar checks passed. Screenshots are in ${SHOTS}`);
  } finally {
    await browser.close();
    server.close();
    fs.rmSync(root, { recursive: true, force: true });
  }
})().catch((error) => {
  console.error(error);
  process.exit(1);
});
