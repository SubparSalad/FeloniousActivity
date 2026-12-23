// The loupe, on upright phones with real touches.
//   node Tools/prototype/tryout-loupe-feed/loupe.test.mjs [folder for screenshots]
import assert from 'node:assert/strict';
import { cpSync, existsSync, mkdirSync, mkdtempSync, writeFileSync } from 'node:fs';
import { tmpdir } from 'node:os';
import path from 'node:path';
import { fileURLToPath, pathToFileURL } from 'node:url';

const HERE = path.dirname(fileURLToPath(import.meta.url));
const SHOTS = process.argv[2] || path.join(tmpdir(), 'loupe-shots');
mkdirSync(SHOTS, { recursive: true });

// Work on a copy, so the feeding files can be stood in for while they're missing.
const copy = mkdtempSync(path.join(tmpdir(), 'loupe-test-'));
for (const name of ['web', 'tryout-loupe-feed']) cpSync(path.join(HERE, '..', name), path.join(copy, name), { recursive: true });
for (const [name, body] of [
  ['web/feed.js', 'export function createFeed() {}\n'],
  ['web/feed.css', ''],
  ['tryout-loupe-feed/feed-stand.js', "export const VARIANTS = [{ id: 'A', label: 'Not built' }];\nexport function mount() { return { destroy() {} }; }\n"],
]) if (!existsSync(path.join(copy, name))) writeFileSync(path.join(copy, name), body);
const { openPhone, PHONES } = await import(pathToFileURL(path.join(copy, 'tryout-loupe-feed/phone.mjs')).href);

const ANSWER = /\d|%|clear|cloudy|amber|ripe|peak|early|late|ready|strength|weight|fading|sleep/i;

const state = (phone) => phone.page.evaluate(() => document.querySelector('.screen.loupe').loupe.state);
const picture = (phone) => phone.page.evaluate(() => document.querySelector('.loupe canvas').toDataURL());
const onPage = (s, p) => [s.origin.x + p.x, s.origin.y + p.y];
const budAt = (s, x, y) => onPage(s, { x: s.bud.left + x * s.bud.k, y: s.bud.top + y * s.bud.k });
const tapOn = async (phone, selector) => { await phone.touch.tap(await phone.middle(selector)); await phone.wait(150); };

async function quiet(phone) {
  const words = await phone.page.evaluate(() => {
    const el = document.querySelector('.screen.loupe');
    return [el.innerText, ...[...el.querySelectorAll('[aria-label],[title]')].map((n) => `${n.getAttribute('aria-label') || ''} ${n.title}`)].join(' ');
  });
  assert.doesNotMatch(words, ANSWER, 'the screen gives the answer away');
}

function fingerOffGlass(s, label) {
  const gap = Math.hypot(s.glass.x - s.finger.x, s.glass.y - s.finger.y) - s.r;
  assert.ok(gap >= 21.5, `${label}: the finger is ${gap.toFixed(1)}px from the glass`);
  assert.ok(s.glass.x >= s.r - 0.5 && s.glass.x <= s.width - s.r + 0.5, `${label}: the glass is off the side`);
  assert.ok(s.glass.y >= s.r - 0.5 && s.glass.y <= s.height - s.r + 0.5, `${label}: the glass is off the top or bottom`);
}

// The heads themselves: the same each time, in the shares asked for.
async function heads(phone) {
  const found = await phone.page.evaluate(async () => {
    const { budShape, headsIn } = await import('./loupe.js');
    const shape = budShape(7, 1);
    const look = (clearShare, amberShare) => ({ clearShare, amberShare });
    const tally = (list) => list.reduce((c, h) => ({ ...c, [h.kind]: c[h.kind] + 1 }), { clear: 0, cloudy: 0, amber: 0 });
    const all = (l, seed = 7) => headsIn(shape, seed, l, 150, 190, 200);
    const mixed = all(look(0.2, 0.3));
    const patches = [[120, 110], [180, 110], [120, 200], [180, 200], [150, 290]]
      .map(([x, y]) => tally(headsIn(shape, 7, look(0.5, 0), x, y, 25))).map((c) => c.clear / (c.clear + c.cloudy));
    const rank = { clear: 0, cloudy: 1, amber: 2 };
    const later = all(look(0.05, 0.6));
    return {
      same: JSON.stringify(mixed) === JSON.stringify(all(look(0.2, 0.3))),
      otherSeed: JSON.stringify(mixed) === JSON.stringify(all(look(0.2, 0.3), 8)),
      mixed: tally(mixed), young: tally(all(look(1, 0))), peak: tally(all(look(0, 0))), old: tally(all(look(0, 1))),
      backwards: later.filter((h, i) => rank[h.kind] < rank[mixed[i].kind]).length,
      patches,
    };
  });
  assert.ok(found.same, 'the same seed and spot changed');
  assert.ok(!found.otherSeed, 'another bud looks the same');
  const total = found.mixed.clear + found.mixed.cloudy + found.mixed.amber;
  assert.ok(total > 500, `only ${total} heads`);
  for (const [kind, share] of [['clear', 0.2], ['cloudy', 0.5], ['amber', 0.3]]) assert.ok(Math.abs(found.mixed[kind] / total - share) < 0.07, `${kind} is ${found.mixed[kind] / total}`);
  assert.equal(found.young.cloudy + found.young.amber, 0);
  assert.equal(found.peak.clear + found.peak.amber, 0);
  assert.equal(found.old.clear + found.old.cloudy, 0);
  assert.equal(found.backwards, 0, 'a head went back');
  assert.ok(Math.max(...found.patches) - Math.min(...found.patches) > 0.03, 'no variation over the bud');
}

async function playA(phone, label) {
  let s = await state(phone);
  // Sweep the whole stage, corners and edges too, and on past the bottom.
  const points = [[0.5, 0.98], [0.5, 0.5], [0.04, 0.03], [0.5, 0.03], [0.96, 0.03], [0.96, 0.4], [0.04, 0.4], [0.3, 0.2], [0.7, 0.3], [0.5, 1.08], [0.02, 0.98]]
    .map(([x, y]) => onPage(s, { x: x * s.width, y: y * s.height }));
  await phone.touch.down(budAt(s, 150, 320));
  let from = budAt(s, 150, 320);
  for (const to of points) {
    for (let i = 1; i <= 5; i += 1) {
      await phone.touch.move([from[0] + ((to[0] - from[0]) * i) / 5, from[1] + ((to[1] - from[1]) * i) / 5]);
      await phone.wait(16);
      s = await state(phone);
      fingerOffGlass(s, label);
      assert.equal(s.sharp, 1);
    }
    from = to;
  }
  await phone.touch.up();
  // Every part of the bud can be looked at.
  for (const [x, y] of [[150, 60], [90, 190], [210, 190], [150, 310]]) {
    s = await state(phone);
    const glass = { x: s.bud.left + x * s.bud.k, y: s.bud.top + y * s.bud.k };
    if (glass.y < s.r) continue; // the very top is seen from the edge of the glass
    await phone.touch.drag(onPage(s, { x: s.width / 2, y: s.height / 2 }), onPage(s, { x: glass.x, y: glass.y + s.r + 30 }), 200);
    const after = await state(phone);
    assert.ok(Math.hypot(after.spot.x - x, after.spot.y - y) < 6, `${label}: can't reach ${x},${y}, got ${after.spot.x.toFixed(0)},${after.spot.y.toFixed(0)}`);
  }
  // A look for the screenshot, and the same spot twice is the same picture.
  s = await state(phone);
  const look = onPage(s, { x: s.width * 0.52, y: s.height * 0.78 });
  await phone.touch.drag(onPage(s, { x: 40, y: s.height - 10 }), look, 200);
  const first = await picture(phone);
  await phone.touch.drag(onPage(s, { x: s.width - 40, y: s.height * 0.6 }), onPage(s, { x: s.width * 0.3, y: s.height * 0.7 }), 200);
  assert.notEqual(await picture(phone), first);
  await phone.touch.drag(onPage(s, { x: 40, y: s.height - 10 }), look, 200);
  assert.equal(await picture(phone), first, `${label}: the same spot looks different`);
}

async function playB(phone, label) {
  let s = await state(phone);
  const glass = { ...s.glass };
  const under = async () => {
    s = await state(phone);
    assert.deepEqual(s.glass, glass, `${label}: the glass moved`);
    fingerOffGlass(s, label);
  };
  // Moving: blurred.
  await phone.touch.drag(budAt(s, 90, 330), budAt(s, 200, 200), 300, false);
  await under();
  assert.ok(s.sharp < 0.2, `${label}: sharp while moving (${s.sharp})`);
  // Held still: sharp, and it stays when the finger lifts.
  await phone.wait(1000);
  await under();
  assert.equal(s.sharp, 1, `${label}: never focused`);
  await phone.touch.up();
  assert.equal((await state(phone)).sharp, 1);
  // Slid and let go at once: still blurred, and a quick tap isn't enough.
  await phone.touch.drag(budAt(s, 200, 250), budAt(s, 100, 150), 200);
  assert.ok((await state(phone)).sharp < 0.2);
  await phone.touch.tap(budAt(s, 150, 250));
  assert.ok((await state(phone)).sharp < 0.5);
  // Sliding reaches every side of the bud, with the finger below the glass all the way.
  const slide = async (dx, dy) => {
    s = await state(phone);
    const from = [s.width / 2 - dx / 2, s.height - 70 - dy / 2];
    await phone.touch.drag(onPage(s, { x: from[0], y: from[1] }), onPage(s, { x: from[0] + dx, y: from[1] + dy }), 250, false);
    await under();
    await phone.touch.up();
  };
  const reach = async (dx, dy, times, reached) => {
    for (let i = 0; i < times; i += 1) await slide(dx, dy);
    assert.ok(reached(s.spot), `${label}: stopped at ${s.spot.x.toFixed(0)},${s.spot.y.toFixed(0)}`);
    assert.ok(s.count.clear + s.count.cloudy + s.count.amber > 8, `${label}: the glass is looking off the bud`);
  };
  await reach(0, -120, 3, (p) => p.y < 45);
  await reach(0, 120, 3, (p) => p.y > 330);
  // Back to the widest part, then out to both sides.
  await slide(0, -(140 * s.bud.k) / 1.2);
  await reach(-220, 0, 3, (p) => p.x < 95);
  await reach(220, 0, 3, (p) => p.x > 205);
  // A finger on the glass does nothing.
  const before = s.spot;
  await phone.touch.drag(onPage(s, glass), onPage(s, { x: glass.x + 40, y: glass.y }), 100);
  assert.deepEqual((await state(phone)).spot, before);
  await slide(0, -70);
  await phone.touch.hold(onPage(s, { x: s.width / 2, y: s.height - 40 }), 1100);
}

let headsChecked = false;
for (const size of PHONES) {
  for (const variant of ['A', 'B']) {
    const label = `${variant} at ${size.join('x')}`;
    const phone = await openPhone(size, 'loupe');
    try {
      await tapOn(phone, `#variants [data-id="${variant}"]`);
      if (!headsChecked) { await heads(phone); headsChecked = true; }
      assert.deepEqual(await phone.misfits(), [], label);
      const s = await state(phone);
      assert.equal(s.variant, variant);
      assert.ok(s.width > 250 && s.height > 200, `${label}: the stage is only ${s.width}x${s.height}`);
      await phone.page.screenshot({ path: path.join(SHOTS, `${variant}-${size.join('x')}-open.png`) });
      await quiet(phone);
      await (variant === 'A' ? playA : playB)(phone, label);
      await quiet(phone);
      await phone.page.screenshot({ path: path.join(SHOTS, `${variant}-${size.join('x')}-look.png`) });

      // The clock moves the plant on and the screen still says nothing.
      for (let i = 0; i < 2; i += 1) await tapOn(phone, '[data-wait="morning"]');
      await tapOn(phone, '[data-wait="3"]');
      assert.match(await phone.page.locator('.stand-clock span').innerText(), /Day 3, 11:00/);
      await quiet(phone);
      await phone.page.screenshot({ path: path.join(SHOTS, `${variant}-${size.join('x')}-later.png`) });

      await tapOn(phone, '[data-act="close"]');
      assert.equal(await phone.page.locator('.screen.loupe').count(), 0);
      assert.deepEqual(await phone.misfits(), [], `${label}, put down`);
      await tapOn(phone, '.screen-foot button');

      await tapOn(phone, '[data-act="cut"]');
      const answer = await phone.page.locator('#stage').innerText();
      for (const word of [/Clear/, /Cloudy/, /Amber/, /Strength/, /Weight/, /Best hour it had: Day \d/]) assert.match(answer, word, label);
      assert.deepEqual(await phone.misfits(), [], `${label}, cut`);
      await phone.page.screenshot({ path: path.join(SHOTS, `${variant}-${size.join('x')}-cut.png`) });
      await tapOn(phone, '.screen-foot button');
      assert.equal(await phone.page.locator('.screen.loupe').count(), 1, `${label}: no new plant`);
      await quiet(phone);
      assert.deepEqual(phone.errors, [], label);
      console.log(`ok ${label}`);
    } finally {
      await phone.close();
    }
  }
}
console.log(`All passed. Screenshots in ${SHOTS}`);
