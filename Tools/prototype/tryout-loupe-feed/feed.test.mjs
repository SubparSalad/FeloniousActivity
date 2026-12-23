// The feeding screen, with real touches on upright phones.
//   node Tools/prototype/tryout-loupe-feed/feed.test.mjs [folder for screenshots]
import assert from 'node:assert/strict';
import { cpSync, existsSync, mkdirSync, mkdtempSync, rmSync, writeFileSync } from 'node:fs';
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

// The made-up rules, on their own.
cpSync(path.join(copy, 'tryout-loupe-feed/feed-stand.js'), path.join(copy, 'web/feed-stand.js'));
writeFileSync(path.join(copy, 'web/package.json'), '{"type":"module"}');
const { createSim } = await import(pathToFileURL(path.join(copy, 'web/feed-stand.js')));
function play(choose) {
  const sim = createSim();
  const seen = [];
  while (!sim.done) {
    const capfuls = choose(sim.pot(), sim);
    if (capfuls) assert.equal(sim.feed(capfuls).ok, true);
    sim.nextDay();
    seen.push(sim.pot());
  }
  return { seen, ...sim.finish() };
}
const never = play(() => 0);
const daily = play(() => 1);
const byEye = play((pot) => (pot.yellowing > 0.05 ? 1 : 0));
assert.equal(never.days[0].cost + never.days[1].cost, 0, 'a seedling needs no food');
assert.ok(never.seen.at(-1).yellowing > 0.5 && never.seen.at(-1).tipBurn === 0, 'no food: pale, not burnt');
assert.ok(daily.seen.at(-1).tipBurn > 0.5, 'a capful every day burns');
assert.ok(byEye.seen.every((p) => p.tipBurn === 0) && byEye.seen.at(-1).yellowing < 0.2, 'one capful at the pale sign fixes it');
assert.ok(byEye.grams > never.grams && never.grams > daily.grams, 'by eye beats leaving it, which beats overfeeding');

const { openPhone, PHONES } = await import(pathToFileURL(path.join(copy, 'tryout-loupe-feed/phone.mjs')));
const ANSWER = /hungry|starv|burnt|burn|feed now|overfe|too much|too little|enough|perfect|capfuls?\b|\d/i;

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
    const pour = async (ms, deep = 90) => {
      const from = await bench(50, 100);
      if (variant === 'A') await touch.hold(from, ms);
      else {
        await touch.drag(from, [from[0] + 10, from[1] + deep], 200, false); // 90 is about 75 degrees
        await wait(ms);
        if (deep === 90) await shot('pouring');
        await touch.up();
      }
      await wait(500);
    };
    const tipIn = async () => {
      const from = await bench(172, 140);
      if (variant === 'A') await touch.drag(from, await bench(300, 110), 300);
      else await touch.drag(from, [from[0] + 100, from[1]], 300);
      await wait(900);
    };

    await page.waitForSelector('#variants button', { timeout: 5000 }).catch(() => assert.fail(`${where}: the page didn't start: ${phone.errors.join(' | ')}`));
    await page.click(`#variants [data-id="${variant}"]`);
    await fits('at the start');
    await noAnswer('at the start');
    await shot('start');

    await tipIn();
    assert.deepEqual(await sent(), [], `${where}: an empty cap sends nothing`);

    await pour(900);
    const first = (await state()).amount;
    assert.ok(first > 0.1 && first < 1.5, `${where}: some poured (${first})`);
    await wait(300);
    assert.equal((await state()).amount, first, `${where}: it stops when let go`);
    await fits('with a filled cap');
    await noAnswer('with a filled cap');
    await shot('filled');

    // Let go of the cap half way, and nothing happens.
    const cap = await bench(172, 140);
    await touch.drag(cap, [cap[0] + 30, cap[1]], 150);
    await wait(100);
    assert.deepEqual(await sent(), [], `${where}: a half-hearted tip sends nothing`);

    await page.click('[data-act="empty"]');
    assert.equal((await state()).amount, 0, `${where}: poured back`);

    // Held far too long: the cap brims, and no more.
    await pour(4200, 160);
    assert.equal((await state()).amount, 1.5, `${where}: brim`);
    await shot('brim');
    await tipIn();
    assert.deepEqual(await sent(), ['feed 1.50'], where);
    assert.equal((await state()).amount, 0, `${where}: the cap is empty after`);
    await noAnswer('after feeding');

    // A second go the same day is refused, and the cap keeps what's in it.
    await pour(700);
    const kept = (await state()).amount;
    await tipIn();
    assert.deepEqual(await sent(), ['feed 1.50', `feed ${kept.toFixed(2)}`], where);
    assert.equal((await state()).amount, kept, `${where}: kept when refused`);

    // A new day takes the next one, exactly as measured.
    await page.click('[data-act="next"]');
    await tipIn();
    assert.equal((await sent()).at(-1), `feed ${kept.toFixed(2)}`, where);
    assert.equal((await state()).amount, 0, where);

    // Look closer at a leaf.
    for (let i = 0; i < 4; i += 1) await page.click('[data-act="next"]');
    const leaf = await page.evaluate(() => {
      // A spot on the screen where a tap really lands on a low leaf.
      for (const path of document.querySelectorAll('[data-leaf="0"] path')) {
        const box = path.getBoundingClientRect();
        const at = [box.x + box.width / 2, box.y + box.height / 2];
        if (document.elementFromPoint(...at)?.closest('[data-leaf="0"]')) return at;
      }
      return null;
    });
    assert.ok(leaf, `${where}: a low leaf to tap`);
    await shot('later');
    await touch.tap(leaf);
    await wait(200);
    assert.equal((await state()).looking, 0, `${where}: looking closer`);
    await fits('looking closer');
    await noAnswer('looking closer');
    await shot('leaf');
    await page.click('[data-act="back"]');
    assert.equal((await state()).looking, null, where);

    // Leaving the food out is just closing it.
    const before = (await sent()).length;
    await touch.tap(await middle('[data-act="close"]'));
    await wait(200);
    assert.equal((await sent()).length, before, `${where}: put down, nothing sent`);
    await fits('put down');
    await page.getByRole('button', { name: 'Pick it up again' }).click();

    // Only now, the answer.
    assert.equal(await page.locator('.feed-result').count(), 0, where);
    await page.click('[data-act="end"]');
    assert.match(await page.locator('.feed-result').innerText(), /How it went[\s\S]* g[\s\S]*Day 1[\s\S]*1\.50 capfuls/, where);
    await fits('the answer');
    await shot('result');
    await page.getByRole('button', { name: 'Start over' }).click();
    assert.equal(await page.evaluate(() => window.feedTry.sim.day), 1, where);

    assert.deepEqual(phone.errors, [], where);
    await phone.close();
    console.log(`ok ${where}`);
  }
}

// A badly burnt plant and a badly pale one, to look at.
for (const size of [PHONES[0], PHONES.at(-1)]) {
  for (const [name, feedEvery] of [['burnt', true], ['pale', false]]) {
    const phone = await openPhone(size, 'feed');
    for (let day = 0; day < 6; day += 1) {
      await phone.page.evaluate((give) => { if (give) window.feedTry.sim.feed(1); }, feedEvery);
      await phone.page.click('[data-act="next"]');
    }
    await phone.page.screenshot({ path: path.join(SHOTS, `${name}-${size.join('x')}.png`) });
    assert.deepEqual(phone.errors, []);
    await phone.close();
  }
}
console.log(`feed: all passed. Screenshots in ${SHOTS}`);
