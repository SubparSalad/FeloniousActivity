// The feeding screen, with real touches on upright phones.
//   node Tools/prototype/tryout-loupe-feed/feed.test.mjs [folder for screenshots]
import assert from 'node:assert/strict';
import { cpSync, existsSync, mkdirSync, mkdtempSync, readFileSync, rmSync, writeFileSync } from 'node:fs';
import { tmpdir } from 'node:os';
import path from 'node:path';
import { fileURLToPath, pathToFileURL } from 'node:url';

const HERE = path.dirname(fileURLToPath(import.meta.url));
const SHOTS = process.argv[2] || path.join(tmpdir(), 'feed-shots');
mkdirSync(SHOTS, { recursive: true });

// Test a copy, so a loupe that isn't written yet can be stood in for without
// touching the repository.
const copy = mkdtempSync(path.join(tmpdir(), 'feed-test-'));
process.on('exit', () => rmSync(copy, { recursive: true, force: true }));
for (const folder of ['web', 'tryout-loupe-feed']) cpSync(path.join(HERE, '..', folder), path.join(copy, folder), { recursive: true });
const stub = (file, text) => { if (!existsSync(path.join(copy, file))) writeFileSync(path.join(copy, file), text); };
stub('web/loupe.js', 'export function createLoupe() {}\n');
stub('web/loupe.css', '');
stub('tryout-loupe-feed/loupe-stand.js', "export const VARIANTS = [{ id: 'A', label: 'Stub' }];\nexport function mount() { return { destroy() {} }; }\n");

// The screen never buzzes by itself: it asks the game, which knows an iPhone has no vibration.
assert.doesNotMatch(readFileSync(path.join(copy, 'web/feed.js'), 'utf8'), /\.vibrate\(/);

// ---- The made-up rules, on their own ----

cpSync(path.join(copy, 'tryout-loupe-feed/feed-stand.js'), path.join(copy, 'web/feed-stand.js'));
writeFileSync(path.join(copy, 'web/package.json'), '{"type":"module"}');
const { createSim } = await import(pathToFileURL(path.join(copy, 'web/feed-stand.js')));

// One whole run. seen[n] is the plant as it looks on the morning of day n.
function play(choose) {
  const sim = createSim();
  const seen = [null, sim.pot()];
  const fedOn = [];
  while (!sim.done) {
    const day = sim.day;
    const capfuls = choose(sim.pot(), day);
    if (capfuls) { assert.equal(sim.feed(capfuls).ok, true); fedOn.push(day); }
    sim.nextDay();
    if (!sim.done) seen.push(sim.pot());
  }
  return { seen, fedOn, end: sim.pot(), ...sim.finish() };
}
const PALE_SIGN = 0.05;
const RIPE_DAY = 8;
const never = play(() => 0);
const daily = play(() => 1);
// One dose, the first morning the low leaves look pale.
function atSign(dose) {
  let fed = false;
  return play((pot) => {
    if (fed || pot.yellowing <= PALE_SIGN) return 0;
    fed = true;
    return dose;
  });
}
const bySign = atSign(1);
const firstPale = never.seen.findIndex((pot) => pot && pot.yellowing > PALE_SIGN);
const lost = (run) => (run.best - run.grams) / run.best;
console.log(`never fed: ${never.grams.toFixed(1)} g (pale from day ${firstPale}); one capful at the sign: ${bySign.grams.toFixed(1)} g; every can: ${daily.grams.toFixed(1)} g`);
assert.equal(never.days[0].cost + never.days[1].cost, 0, 'a seedling needs no food');
assert.equal(firstPale, RIPE_DAY - 1, 'never fed: pale about a day before ripe');
assert.ok(lost(never) > 0.17 && lost(never) < 0.23, `never fed: about a fifth lost (${lost(never)})`);
assert.ok(never.end.yellowing > 0.5 && never.end.tipBurn === 0, 'never fed: pale, not burnt');
assert.deepEqual(bySign.fedOn, [firstPale], 'by eye: one capful, at the sign');
assert.ok(bySign.seen.slice(1).every((p) => p.tipBurn === 0) && bySign.end.yellowing === 0 && lost(bySign) < 0.05, 'one capful at the pale sign fixes it');
assert.ok(daily.end.tipBurn > 0.8, 'one with every can still burns');
assert.ok(bySign.grams > never.grams && never.grams > daily.grams, 'by eye beats leaving it, which beats overfeeding');
assert.equal(atSign(1.15).grams, bySign.grams, 'a little over the line is forgiven');
const brimful = atSign(1.5);
assert.ok(brimful.end.tipBurn > 0.05 && brimful.end.tipBurn < 0.2 && brimful.grams < bySign.grams && brimful.grams > never.grams, `a brimful cap shows on the tips and costs a little (${brimful.end.tipBurn}, ${brimful.grams})`);
assert.ok(play((pot, day) => (day === 1 ? 1 : 0)).seen[2].tipBurn > 0.05, 'never a seedling: one capful shows on its tips');
const early = createSim();
early.nextDay();
early.nextDay();
assert.equal(early.finish().grams, never.grams, 'a run stopped early is grown on to ripe');

// ---- The screen ----

const { openPhone, PHONES } = await import(pathToFileURL(path.join(copy, 'tryout-loupe-feed/phone.mjs')));
const ANSWER = /hungry|starv|burnt|burn|feed now|overfe|too much|too little|enough|perfect|capfuls?\b|\d/i;

// Set the plant to whatever the test wants to see.
const show = (page, pot) => page.evaluate((given) => {
  const whole = { stage: 'Vegetative', size: 0.71, budFill: 0, yellowing: 0, tipBurn: 0, seed: 41, ...given };
  window.feedTry.screen.update({ view: { pot: whole }, rules: { tuning: {} } });
}, pot);
const STAGES = {
  seedling: { stage: 'Seedling', size: 0.12 },
  young: { size: 0.37 },
  grown: {},
  flower: { stage: 'Flowering', size: 0.95, budFill: 0.6 },
};

// How much of its panel the plant and pot cover, the better way of width and height.
const fill = (page) => page.evaluate(() => {
  const panel = document.querySelector('[data-at="plant"]').getBoundingClientRect();
  const boxes = [...document.querySelectorAll('[data-at="plant"] path, [data-at="plant"] ellipse')]
    .filter((n) => n.getAttribute('fill') !== 'transparent').map((n) => n.getBoundingClientRect());
  const span = (lo, hi) => Math.max(...boxes.map((b) => b[hi])) - Math.min(...boxes.map((b) => b[lo]));
  return { wide: span('left', 'right') / panel.width, high: span('top', 'bottom') / panel.height };
});

// The signs: subtle at first, then more leaves and more of each; the low leaves pale first.
{
  const phone = await openPhone(PHONES[0], 'feed');
  const { page } = phone;
  const looks = () => page.evaluate(() => {
    const leaves = [...document.querySelectorAll('.feed-leaf')];
    const burnt = [...document.querySelectorAll('.feed-burnt')];
    const pale = [0, 1, 2, 3].map((level) => Math.max(0, ...leaves.filter((l) => l.dataset.pale && l.dataset.leaf === String(level)).map((l) => Number(l.dataset.pale))));
    return {
      leaves: leaves.length,
      withBurn: leaves.filter((l) => l.querySelector('.feed-burnt')).length,
      tips: burnt.length,
      length: burnt.reduce((sum, n) => sum + n.getBBox().width, 0),
      pale,
      lowest: document.querySelector('.feed-leaf[data-leaf="0"] .feed-leaflet path').getAttribute('fill'),
      leaflets: [...new Set(leaves.filter((l) => l.dataset.pale).map((l) => l.querySelectorAll('.feed-leaflet').length))],
    };
  });
  await show(page, {});
  const healthy = await looks();
  assert.equal(healthy.tips, 0, 'healthy: no burnt tips');
  assert.deepEqual(healthy.pale, [0, 0, 0, 0], 'healthy: nothing pale');
  assert.ok(healthy.leaflets.every((n) => n === 5 || n === 7), `5 or 7 leaflets to a leaf (${healthy.leaflets})`);
  let before = healthy;
  for (const tipBurn of [0.15, 0.4, 0.7, 1]) {
    await show(page, { tipBurn });
    const now = await looks();
    assert.ok(now.tips > before.tips || (before.withBurn === before.leaves && now.tips >= before.tips), `tipBurn ${tipBurn}: more tips`);
    assert.ok(now.length > before.length, `tipBurn ${tipBurn}: more of each`);
    assert.ok(now.withBurn >= before.withBurn, `tipBurn ${tipBurn}: not fewer leaves`);
    if (tipBurn === 0.15) assert.ok(now.withBurn >= 2 && now.withBurn <= now.leaves / 2 && now.tips < 20, `first sign is small (${now.withBurn} of ${now.leaves} leaves, ${now.tips} tips)`);
    if (tipBurn === 1) assert.equal(now.withBurn, now.leaves, 'a bad case: every leaf');
    before = now;
  }
  await show(page, { yellowing: 0.125 });
  const first = await looks();
  assert.ok(first.pale[0] > 0.15 && first.pale[0] < 0.4 && first.pale.slice(1).every((p) => p === 0), `first sign: the lowest leaves only, a little (${first.pale})`);
  assert.notEqual(first.lowest, healthy.lowest, 'and their colour shows it');
  await show(page, { yellowing: 0.425 });
  const more = await looks();
  assert.ok(more.pale[0] > more.pale[1] && more.pale[1] > 0 && more.pale[3] === 0, `then the next leaves up (${more.pale})`);
  await show(page, { stage: 'Dead', budFill: 0.5 });
  const green = await page.evaluate(() => [...document.querySelectorAll('.feed-leaf path')]
    .flatMap((n) => [n.getAttribute('fill'), n.getAttribute('stroke')])
    .filter((c) => /^#/.test(c || '') && parseInt(c.slice(3, 5), 16) > parseInt(c.slice(1, 3), 16)));
  assert.deepEqual(green, [], 'a dead plant has nothing green');
  assert.deepEqual(phone.errors, []);
  await phone.close();
  console.log('ok the signs are graded');
}

// The plant fills its space, at every size of phone and of plant.
for (const size of [...PHONES, [320, 460], [430, 932]]) {
  const phone = await openPhone(size, 'feed');
  for (const [name, pot] of Object.entries(STAGES)) {
    await show(phone.page, pot);
    const { wide, high } = await fill(phone.page);
    const most = Math.max(wide, high);
    assert.ok(most > (name === 'seedling' ? 0.6 : 0.85) && wide <= 1.001 && high <= 1.001, `${name} at ${size.join('x')} fills ${wide.toFixed(2)} by ${high.toFixed(2)}`);
  }
  assert.deepEqual(await phone.misfits(), [], size.join('x'));
  // The browser's bars slide in: the picture is drawn again for the new shape.
  const panel = () => phone.page.evaluate(() => document.querySelector('[data-at="plant"]').clientHeight);
  const was = await panel();
  await phone.page.evaluate(() => document.querySelector('[data-at="plant"]').firstElementChild.setAttribute('data-old', ''));
  await phone.page.setViewportSize({ width: size[0], height: size[1] - 90 });
  await phone.wait(200);
  if (was - await panel() >= 8) assert.equal(await phone.page.locator('[data-at="plant"] [data-old]').count(), 0, `${size.join('x')}: redrawn when the space changes`);
  assert.ok(Math.max(...Object.values(await fill(phone.page))) > 0.85, `${size.join('x')}: still fills it, shorter`);
  assert.deepEqual(await phone.misfits(), [], `${size.join('x')}, shorter`);
  assert.deepEqual(phone.errors, []);
  await phone.close();
}
console.log('ok the plant fills its space');

for (const size of PHONES) {
  for (const variant of ['A', 'B']) {
    const phone = await openPhone(size, 'feed');
    const { page, touch, middle, wait } = phone;
    const where = `${variant} at ${size.join('x')}`;
    const state = () => page.evaluate(() => window.feedTry.screen.state);
    const sent = () => page.evaluate(() => [...window.feedTry.sent]);
    const shot = (name) => page.screenshot({ path: path.join(SHOTS, `${name}-${variant}-${size.join('x')}.png`) });
    const fits = async (when) => assert.deepEqual(await phone.misfits(), [], `${where}, ${when}`);
    // Everything the screen says, without the stand-in's own bar.
    const noAnswer = async (when) => {
      const text = await page.evaluate(() => document.querySelector('.screen.feed').innerText + [...document.querySelectorAll('.screen.feed [aria-label]')].map((n) => n.getAttribute('aria-label')).join(' '));
      assert.doesNotMatch(text, ANSWER, `${where}, ${when}`);
    };
    // A point of the bench, in its own drawing units.
    const bench = (x, y) => page.evaluate(([px, py]) => {
      const p = new DOMPoint(px, py).matrixTransform(document.querySelector('[data-at="bench"]').getScreenCTM());
      return [p.x, p.y];
    }, [x, y]);
    // Start to pour and keep pouring. B: `far` pixels towards the cap, 112 is about 84 degrees.
    const startPour = async (far = 112) => {
      const from = await bench(55, 110);
      if (variant === 'A') await touch.down(from);
      else await touch.drag(from, [from[0] + far, from[1] + 6], 200, false);
      return from;
    };
    const pour = async (ms, far) => {
      await startPour(far);
      await wait(ms);
      await touch.up();
      await wait(500);
    };
    const tipIn = async () => {
      const from = await bench(172, 140);
      if (variant === 'A') await touch.drag(from, await bench(300, 110), 300);
      else await touch.drag(from, [from[0] + 100, from[1]], 300);
      await wait(900);
    };
    // Which pointer events the page got, so a check isn't passing for the wrong reason.
    const heard = () => page.evaluate(() => window.heard.splice(0));
    const pourBack = async () => {
      await page.click('[data-act="empty"]');
      assert.equal((await state()).amount, 0, `${where}: poured back`);
    };
    // The food has stopped, and stays stopped. `settle` allows for a last drip.
    const stopped = async (how, settle = 0) => {
      await wait(settle);
      const a = await state();
      await wait(350);
      const b = await state();
      assert.ok(a.amount > 0.05, `${where}: ${how}: something had poured (${a.amount})`);
      assert.equal(b.amount, a.amount, `${where}: ${how}: it stops`);
      assert.equal(b.pouring, false, `${where}: ${how}: nothing in the hand`);
    };

    await page.waitForSelector('#variants button', { timeout: 5000 }).catch(() => assert.fail(`${where}: the page didn't start: ${phone.errors.join(' | ')}`));
    await page.click(`#variants [data-id="${variant}"]`);
    await page.evaluate(() => {
      window.heard = [];
      for (const type of ['pointerdown', 'pointerup', 'pointercancel']) document.addEventListener(type, (e) => window.heard.push(`${type} ${e.isPrimary ? 'first' : 'other'}`), true);
    });
    await fits('at the start');
    await noAnswer('at the start');
    await shot('start');

    await tipIn();
    assert.deepEqual(await sent(), [], `${where}: an empty cap sends nothing`);

    // Every way of letting go.
    await startPour();
    await wait(900);
    await shot('pouring');
    await touch.up();
    await stopped('lifted', 350);
    await pourBack();

    // B: touched again while the bottle is still standing up, and not moved.
    if (variant === 'B') {
      const from = await startPour(170);
      await wait(500);
      await touch.up();
      await wait(40);
      const had = (await state()).amount;
      await touch.down(from);
      await wait(400);
      assert.equal((await state()).amount, had, `${where}: a still finger tips nothing`);
      await touch.up();
      await pourBack();
    }

    await startPour();
    await wait(800);
    await heard();
    await touch.cancel();
    await stopped('cancelled');
    assert.deepEqual(await heard(), ['pointercancel first'], where);
    await pourBack();

    const second = await page.context().newCDPSession(page);
    const fingers = (type, points) => second.send('Input.dispatchTouchEvent', { type, touchPoints: points.map(([x, y], id) => ({ x, y, id })) });
    const one = await bench(55, 110);
    const elsewhere = await middle('[data-at="plant"]');
    const held = variant === 'A' ? one : [one[0] + 112, one[1] + 6];
    await heard();
    await fingers('touchStart', [one]);
    if (variant === 'B') for (let i = 1; i <= 8; i += 1) { await fingers('touchMove', [[one[0] + 14 * i, one[1]]]); await wait(16); }
    await wait(800);
    assert.equal((await state()).pouring, true, `${where}: pouring before the second finger`);
    await fingers('touchStart', [held, elsewhere]);
    await stopped('a second finger');
    assert.deepEqual(await heard(), ['pointerdown first', 'pointerdown other'], `${where}: it was the second finger, the first still down`);
    await fingers('touchEnd', []);
    await pourBack();

    await startPour();
    await wait(800);
    await page.evaluate(() => { Object.defineProperty(document, 'hidden', { configurable: true, get: () => true }); document.dispatchEvent(new Event('visibilitychange')); });
    await stopped('the page hidden');
    await page.evaluate(() => { delete document.hidden; });
    await touch.up();
    await pourBack();

    // No scrolling, selecting or long-press menu comes of holding and dragging.
    assert.deepEqual(await page.evaluate(() => [scrollX, scrollY, String(getSelection())]), [0, 0, ''], where);
    assert.equal(await page.evaluate(() => getComputedStyle(document.querySelector('[data-at="bench"]')).touchAction), 'none', where);
    assert.equal(await page.evaluate(() => !document.querySelector('[data-grab="bottle"]').dispatchEvent(new MouseEvent('contextmenu', { bubbles: true, cancelable: true }))), true, `${where}: no long-press menu`);

    // The line is there to be hit: let go as the food gets to it.
    await startPour();
    for (let i = 0; i < 400 && (await state()).amount < 0.9; i += 1) await wait(8);
    await touch.up();
    await wait(500);
    const landed = (await state()).amount;
    assert.ok(landed >= 0.9 && landed <= 1.15, `${where}: landed at ${landed}`);
    await pourBack();

    // The same pour gives much the same, so it can be learnt.
    await pour(1300);
    const once = (await state()).amount;
    await pourBack();
    await pour(1300);
    const twice = (await state()).amount;
    assert.ok(Math.abs(once - twice) < 0.12, `${where}: same hold, same pour (${once}, ${twice})`);
    await fits('with a filled cap');
    await noAnswer('with a filled cap');
    await shot('filled');

    // Let go of the cap half way, and nothing happens.
    const cap = await bench(172, 140);
    await touch.drag(cap, [cap[0] + 30, cap[1]], 150);
    await wait(100);
    assert.deepEqual(await sent(), [], `${where}: a half-hearted tip sends nothing`);
    await pourBack();

    // Held far too long: the cap brims, and no more.
    await pour(4200, 170);
    assert.equal((await state()).amount, 1.5, `${where}: brim`);
    await shot('brim');
    await tipIn();
    assert.deepEqual(await sent(), ['feed 1.50'], where);
    assert.equal((await state()).amount, 0, `${where}: the cap is empty after`);
    await noAnswer('after feeding');

    // A second go the same day is refused, and the cap keeps what's in it.
    await pour(1000);
    const kept = (await state()).amount;
    await tipIn();
    assert.deepEqual(await sent(), ['feed 1.50', `feed ${kept.toFixed(2)}`], where);
    assert.equal((await state()).amount, kept, `${where}: kept when refused`);

    // A new day takes the next one, exactly as measured. A phone with no vibration minds nothing.
    await page.click('[data-act="next"]');
    await page.evaluate(() => Object.defineProperty(navigator, 'vibrate', { configurable: true, value: undefined }));
    await tipIn();
    assert.equal((await sent()).at(-1), `feed ${kept.toFixed(2)}`, where);
    assert.equal((await state()).amount, 0, where);

    // Look closer at a leaf.
    for (let i = 0; i < 4; i += 1) await page.click('[data-act="next"]');
    const leaf = await page.evaluate(() => {
      // A spot on the screen where a tap really lands on a low leaf.
      for (const part of document.querySelectorAll('.feed-leaf[data-leaf="0"] .feed-leaflet path:first-child')) {
        const box = part.getBoundingClientRect();
        const at = [box.x + box.width / 2, box.y + box.height / 2];
        if (document.elementFromPoint(...at)?.closest('[data-leaf="0"]')) return at;
      }
      return null;
    });
    assert.ok(leaf, `${where}: a low leaf to tap`);
    await shot('later');
    await touch.tap(leaf);
    await wait(450);
    assert.equal((await state()).looking, 0, `${where}: looking closer, and still looking`);
    await fits('looking closer');
    await noAnswer('looking closer');
    await shot('leaf');
    await page.click('[data-act="back"]');
    assert.equal((await state()).looking, null, where);
    await touch.tap(leaf);
    await wait(200);
    await touch.tap(await middle('[data-at="leaf"]'));
    await wait(200);
    assert.equal((await state()).looking, null, `${where}: a tap on the big leaf goes back`);

    // Leaving the food out is just closing it.
    const before = (await sent()).length;
    await touch.tap(await middle('[data-act="close"]'));
    await wait(200);
    assert.equal((await sent()).length, before, `${where}: put down, nothing sent`);
    await fits('put down');
    await page.getByRole('button', { name: 'Pick it up again' }).click();

    // By keyboard: pour, tip, put it down.
    await page.click('[data-act="next"]');
    await page.focus('[data-grab="bottle"]');
    await page.keyboard.down('Space');
    await wait(1100);
    await page.keyboard.up('Space');
    await wait(400);
    const typed = (await state()).amount;
    assert.ok(typed > 0.1 && typed < 1.5, `${where}: poured by keyboard (${typed})`);
    assert.equal((await state()).pouring, false, where);
    await page.keyboard.press('Tab');
    assert.equal(await page.evaluate(() => document.activeElement.dataset.grab), 'cap', `${where}: Tab goes on to the cap`);
    await page.keyboard.press('Enter');
    assert.equal((await sent()).at(-1), `feed ${typed.toFixed(2)}`, `${where}: tipped by keyboard`);
    await wait(900);
    await page.keyboard.press('Escape');
    await page.getByRole('button', { name: 'Pick it up again' }).click();

    // Only now, the answer.
    assert.equal(await page.locator('.feed-result').count(), 0, where);
    await page.click('[data-act="end"]');
    assert.match(await page.locator('.feed-result').innerText(), /How it went[\s\S]* g[\s\S]*Day 1[\s\S]*1\.50 capfuls[\s\S]*Day 8/, where);
    await fits('the answer');
    await shot('result');
    await page.getByRole('button', { name: 'Start over' }).click();
    assert.equal(await page.evaluate(() => window.feedTry.sim.day), 1, where);
    assert.equal((await state()).amount, 0, `${where}: a new plant, an empty cap`);

    assert.deepEqual(phone.errors, [], where);
    await phone.close();
    console.log(`ok ${where}`);
  }
}

// The signs as the owner will meet them, to look at.
for (const size of [PHONES[0], PHONES.at(-1)]) {
  for (const [name, pot] of Object.entries({
    healthy: {}, 'burnt-first': { tipBurn: 0.165 }, 'burnt-more': { tipBurn: 0.5 }, 'burnt-bad': { tipBurn: 1 },
    'pale-first': { yellowing: 0.125 }, 'pale-more': { yellowing: 0.425 }, 'pale-bad': { yellowing: 0.9 },
    seedling: STAGES.seedling, flower: { ...STAGES.flower, yellowing: 0.3, tipBurn: 0.2 },
  })) {
    const phone = await openPhone(size, 'feed');
    await show(phone.page, pot);
    await phone.page.screenshot({ path: path.join(SHOTS, `${name}-${size.join('x')}.png`) });
    assert.deepEqual(phone.errors, []);
    await phone.close();
  }
}
console.log(`feed: all passed. Screenshots in ${SHOTS}`);
