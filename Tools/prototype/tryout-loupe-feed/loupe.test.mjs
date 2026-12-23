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
  ['tryout-loupe-feed/feed.js', 'export function createFeed() {}\n'],
  ['tryout-loupe-feed/feed.css', ''],
  ['tryout-loupe-feed/feed-stand.js', "export const VARIANTS = [{ id: 'A', label: 'Not built' }];\nexport function mount() { return { destroy() {} }; }\n"],
]) if (!existsSync(path.join(copy, name))) writeFileSync(path.join(copy, name), body);
const { openPhone, PHONES } = await import(pathToFileURL(path.join(copy, 'tryout-loupe-feed/phone.mjs')).href);

const ANSWER = /\d|%|clear|cloudy|amber|ripe|peak|early|late|ready|strength|weight|fading|sleep/i;

const state = (phone) => phone.page.evaluate(() => document.querySelector('.screen.loupe').loupe.state);
const picture = (phone) => phone.page.evaluate(() => document.querySelector('.loupe canvas').toDataURL());
const onPage = (s, p) => [s.origin.x + p.x, s.origin.y + p.y];
const budAt = (s, x, y) => onPage(s, { x: s.bud.left + x * s.bud.k, y: s.bud.top + y * s.bud.k });
const tapOn = async (phone, selector) => { await phone.touch.tap(await phone.middle(selector)); await phone.wait(150); };
const pick = async (phone, variant) => tapOn(phone, `#variants [data-id="${variant}"]`);
const shot = (phone, name) => phone.page.screenshot({ path: path.join(SHOTS, `${name}.png`) });
const focused = (phone) => phone.page.evaluate(() => (document.activeElement.tagName === 'CANVAS' ? 'canvas' : document.activeElement.textContent.trim()));

async function quiet(phone) {
  const words = await phone.page.evaluate(() => {
    const el = document.querySelector('.screen.loupe');
    return [el.innerText, ...[...el.querySelectorAll('[aria-label],[title]')].map((n) => `${n.getAttribute('aria-label') || ''} ${n.title}`)].join(' ');
  });
  assert.doesNotMatch(words, ANSWER, 'the screen gives the answer away');
}

// The finger never touches the glass, and the glass stays whole on the screen.
function fingerOffGlass(s, label) {
  const gap = Math.hypot(s.glass.x - s.finger.x, s.glass.y - s.finger.y) - s.r;
  assert.ok(gap >= 21.5, `${label}: the finger is ${gap.toFixed(1)}px from the glass`);
  assert.ok(s.glass.x >= s.r - 0.5 && s.glass.x <= s.width - s.r + 0.5, `${label}: the glass is off the side`);
  assert.ok(s.glass.y >= s.r - 0.5 && s.glass.y <= s.height - s.r + 0.5, `${label}: the glass is off the top or bottom`);
}

// Drags through the points, checking the glass after every step.
async function sweep(phone, from, points, label, each = () => {}) {
  await phone.touch.down(from);
  let last = from;
  for (const to of points) {
    for (let i = 1; i <= 6; i += 1) {
      await phone.touch.move([last[0] + ((to[0] - last[0]) * i) / 6, last[1] + ((to[1] - last[1]) * i) / 6]);
      await phone.wait(8);
      const s = await state(phone);
      fingerOffGlass(s, label);
      each(s);
    }
    last = to;
  }
  await phone.touch.up();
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

// The hour of the cut matters, as "Ripeness worth reading" says, over 100 seeds of the stand-in.
async function ripening(phone) {
  const plants = await phone.page.evaluate(async () => {
    const { plantFor, ripeness, bestHour, START } = await import('./loupe-stand.js');
    return Array.from({ length: 100 }, (_, i) => {
      const plant = plantFor(i + 1);
      const at = (hour) => ripeness(plant, hour);
      const first = (is) => { let h = START - 72; while (!is(at(h))) h += 1; return h; };
      const hours = Array.from({ length: 150 }, (_, h) => START + h);
      const most = (of) => hours.reduce((a, b) => (of(at(b)) > of(at(a)) ? b : a));
      const strongest = most((l) => l.strength);
      const best = most((l) => l.worth);
      // The evening it first looks mostly cloudy: cut tonight at 23:00, or sleep and cut at 08:00?
      let evening = 23;
      while (at(evening).clearShare > 0.2) evening += 24;
      return {
        hairsFirst: first((l) => l.hairShare >= 0.5) < first((l) => l.cloudyShare >= 0.5),
        lostOnHairs: 1 - at(first((l) => l.hairShare >= 0.8)).grams / at(best).grams,
        cloudiest: most((l) => l.cloudyShare), strongest,
        slides: hours.every((h) => h <= strongest || at(h).strength <= at(h - 1).strength + 1e-9),
        creeps: hours.every((h) => at(h).grams >= at(h - 1).grams),
        tonight: at(evening).worth, morning: at(evening + 9).worth,
        best, found: bestHour(plant),
        adds: hours.every((h) => Math.abs(at(h).clearShare + at(h).cloudyShare + at(h).amberShare - 1) < 1e-9),
      };
    });
  });
  const tonight = plants.filter((p) => p.tonight > p.morning).length;
  const lost = plants.map((p) => p.lostOnHairs);
  const mean = lost.reduce((a, b) => a + b, 0) / lost.length;
  const gap = plants.map((p) => Math.abs(p.tonight - p.morning) / Math.max(p.tonight, p.morning)).sort((a, b) => a - b)[50];
  const percent = (x) => `${Math.round(x * 100)}%`;
  console.log(`100 seeds: a cut on the hairs loses ${percent(mean)} of the weight (${percent(Math.min(...lost))} to ${percent(Math.max(...lost))}); `
    + `tonight wins ${tonight}, the morning ${100 - tonight} (middle difference ${percent(gap)}); `
    + `best hours from ${Math.min(...plants.map((p) => p.best))} to ${Math.max(...plants.map((p) => p.best))}`);
  assert.ok(plants.every((p) => p.adds), 'the three kinds of head do not add up to all of them');
  assert.ok(plants.every((p) => p.hairsFirst), 'the resin turns before the hairs on some seed');
  assert.ok(mean > 0.28 && mean < 0.4, `cutting on the hairs loses ${percent(mean)}, not about a third`);
  assert.ok(Math.min(...lost) > 0.2, 'some seed loses little by a cut on the hairs');
  assert.ok(plants.every((p) => Math.abs(p.strongest - p.cloudiest) <= 1), 'strength does not peak with the most cloudy');
  assert.ok(plants.every((p) => p.slides), 'strength does not slide as amber spreads');
  assert.ok(plants.every((p) => p.creeps), 'the weight goes down');
  assert.ok(tonight >= 25 && tonight <= 75, `tonight wins ${tonight} of 100: one answer is nearly always right`);
  assert.ok(gap > 0.03, 'tonight and the morning are worth about the same');
  assert.ok(new Set(plants.map((p) => p.best)).size >= 8, 'every seed ripens on much the same hour');
  assert.ok(plants.every((p) => Math.abs(p.found - p.best) <= 2), 'the answer after the cut names the wrong hour');
}

// Judging by eye: a few looks tell "mostly cloudy, a little amber" from "half amber". One look
// can mislead, since one side of a bud can be ahead, so the player looks around.
async function judging(phone) {
  const seen = await phone.page.evaluate(async () => {
    const { budShape, headsIn, VIEW } = await import('./loupe.js');
    const looks = { little: [], half: [] };
    for (let seed = 1; seed <= 60; seed += 1) {
      const shape = budShape(seed, 1);
      const spots = [];
      for (let y = 70; y <= 310; y += 10) for (let x = 110; x <= 190; x += 10) if (headsIn(shape, seed, { clearShare: 0, amberShare: 0 }, x, y, VIEW).length >= 12) spots.push([x, y]);
      // Three looks well apart, many ways round the bud.
      for (let go = 0; go < 40; go += 1) {
        const three = [0, 1, 2].map((i) => spots[(go * 7 + i * Math.floor(spots.length / 3)) % spots.length]);
        for (const [name, amberShare] of [['little', 0.15], ['half', 0.5]]) {
          const kinds = three.flatMap(([x, y]) => headsIn(shape, seed, { clearShare: 0, amberShare }, x, y, VIEW));
          looks[name].push(kinds.filter((h) => h.kind === 'amber').length / kinds.length);
        }
      }
    }
    const at = (list, share) => [...list].sort((a, b) => a - b)[Math.floor(share * (list.length - 1))];
    return { little: at(looks.little, 0.99), half: at(looks.half, 0.01), count: looks.half.length };
  });
  console.log(`Three looks, ${seen.count} times: "a little amber" shows under ${Math.round(seen.little * 100)}% amber 99 times in 100, "half amber" over ${Math.round(seen.half * 100)}%`);
  assert.ok(seen.half > seen.little, 'three looks can mistake a little amber for half');
}

async function playA(phone, label) {
  let s = await state(phone);
  // A head is big enough to read: cloudy ones are this many pixels across.
  assert.ok((s.r / 16.5) * 5.6 * 0.8 * 0.85 >= 14, `${label}: heads are tiny`);
  // Sweep the whole stage, corners and edges too, and on past the bottom.
  const points = [[0.5, 0.98], [0.5, 0.5], [0.04, 0.03], [0.5, 0.03], [0.96, 0.03], [0.96, 0.4], [0.04, 0.4], [0.3, 0.2], [0.7, 0.3], [0.5, 0.3], [0.5, -0.1], [0.5, 1.08], [0.02, 0.98]]
    .map(([x, y]) => onPage(s, { x: x * s.width, y: y * s.height }));
  await sweep(phone, budAt(s, 150, 320), points, label, (now) => assert.equal(now.sharp, 1));
  // Every part of the bud can be looked at.
  for (const [x, y] of [[150, 60], [90, 190], [210, 190], [150, 310]]) {
    s = await state(phone);
    const glass = { x: s.bud.left + x * s.bud.k, y: s.bud.top + y * s.bud.k };
    await phone.touch.drag(onPage(s, { x: s.width / 2, y: s.height / 2 }), onPage(s, { x: glass.x, y: glass.y + s.r + 30 }), 200);
    const after = await state(phone);
    assert.ok(Math.hypot(after.spot.x - x, after.spot.y - y) < 6, `${label}: can't reach ${x},${y}, got ${after.spot.x.toFixed(0)},${after.spot.y.toFixed(0)}`);
    assert.ok(after.count.clear + after.count.cloudy + after.count.amber > 8, `${label}: nothing to see at ${x},${y}`);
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
  const home = { ...s.glass };
  const rest = s.rest;
  const atHome = async (when) => {
    s = await state(phone);
    assert.deepEqual([s.glass, s.r], [home, rest], `${label}: the glass isn't back at the top ${when}`);
  };
  const under = async () => {
    s = await state(phone);
    fingerOffGlass(s, label);
  };
  // The bud slides under the ring, so B's touches are placed on the stage, not the bud.
  const at = (x, y) => onPage(s, { x: x * s.width, y: y * s.height });
  // Moving: blurred.
  await phone.touch.drag(at(0.25, 0.92), at(0.65, 0.6), 300, false);
  await under();
  assert.ok(s.sharp < 0.2, `${label}: sharp while moving (${s.sharp})`);
  // Held still: sharp, and it stays when the finger lifts.
  await phone.wait(1000);
  await under();
  assert.equal(s.sharp, 1, `${label}: never focused`);
  await shot(phone, `B-${label.split(' at ')[1]}-focused`);
  await phone.touch.up();
  await atHome('after a lift');
  assert.equal(s.sharp, 1);
  // A resting finger trembles: the glass stays on its spot and sharp.
  await phone.touch.down(onPage(s, { x: s.width * 0.3, y: s.height - 40 }));
  await phone.wait(1000);
  const resting = (await state(phone)).spot;
  for (const [dx, dy] of [[2, 1], [-2, 2], [1, -2], [-1, -1], [3, 0], [0, 3]]) {
    await phone.touch.move(onPage(s, { x: s.width * 0.3 + dx, y: s.height - 40 + dy }));
    await phone.wait(30);
  }
  const trembled = await state(phone);
  assert.deepEqual(trembled.spot, resting, `${label}: a trembling finger moves the glass`);
  assert.equal(trembled.sharp, 1, `${label}: a trembling finger blurs the glass`);
  // A thumb often slips a little as it lifts: the picture it was holding stays.
  await phone.touch.move(onPage(s, { x: s.width * 0.3 + 9, y: s.height - 46 }));
  await phone.touch.up();
  const slipped = await state(phone);
  assert.deepEqual([slipped.spot, slipped.sharp], [resting, 1], `${label}: lifting the finger lost the picture`);
  // Moved and then rested, it was meant.
  await phone.touch.down(onPage(s, { x: s.width * 0.3, y: s.height - 40 }));
  await phone.wait(100);
  await phone.touch.move(onPage(s, { x: s.width * 0.3 + 9, y: s.height - 46 }));
  await phone.wait(200);
  await phone.touch.up();
  const meant = await state(phone);
  assert.ok(meant.sharp < 1 && meant.spot.x !== resting.x, `${label}: a small, meant move was undone`);
  // Slid and let go at once: still blurred, and a quick tap isn't enough.
  await phone.touch.drag(at(0.7, 0.92), at(0.35, 0.65), 200);
  assert.ok((await state(phone)).sharp < 0.2, `${label}: sharp after a slide`);
  await phone.touch.tap(at(0.5, 0.9));
  assert.ok((await state(phone)).sharp < 0.5, `${label}: a tap focuses`);
  // Sliding reaches every side of the bud, with the finger low on the screen.
  const slide = async (dx, dy) => {
    s = await state(phone);
    const from = [s.width / 2 - dx / 2, Math.min(s.height - 8, s.height - 70 - dy / 2)];
    await phone.touch.drag(onPage(s, { x: from[0], y: from[1] }), onPage(s, { x: from[0] + dx, y: from[1] + dy }), 250, false);
    await under();
    await phone.touch.up();
    s = await state(phone);
  };
  const reach = async (dx, dy, times, reached) => {
    for (let i = 0; i < times; i += 1) await slide(dx, dy);
    assert.ok(reached(s.spot), `${label}: stopped at ${s.spot.x.toFixed(0)},${s.spot.y.toFixed(0)}`);
    assert.ok(s.count.clear + s.count.cloudy + s.count.amber > 8, `${label}: the glass is looking off the bud`);
    const ring = { x: s.bud.left + s.spot.x * s.bud.k, y: s.bud.top + s.spot.y * s.bud.k };
    assert.ok(ring.y > 2 * s.rest + 12 && ring.y < s.height, `${label}: the ring is hidden (${ring.y.toFixed(0)})`);
  };
  await reach(0, -120, 3, (p) => p.y < 60);
  await reach(0, 120, 3, (p) => p.y > 325);
  // Back to the widest part, then out to both sides.
  await slide(0, -(140 * s.bud.k) / 1.2);
  await reach(-220, 0, 3, (p) => p.x < 95);
  await reach(220, 0, 3, (p) => p.x > 205);

  // Long slides up, from the bottom to off the top, up the middle and up both sides: the
  // finger is never on the glass, which steps aside, and comes back when the finger lifts.
  s = await state(phone);
  const up = (x) => [onPage(s, { x: x * s.width, y: s.height - 5 }), [onPage(s, { x: x * s.width, y: -90 })]];
  for (const x of [0.5, 0.3, 0.7, 0.05, 0.95]) {
    let aside = false;
    const [from, points] = up(x);
    await sweep(phone, from, points, `${label}, up at ${x}`, (now) => { if (Math.hypot(now.glass.x - home.x, now.glass.y - home.y) > 1) aside = true; });
    if (x > 0.2 && x < 0.8) assert.ok(aside, `${label}: the glass never stepped aside`);
    await atHome(`after a long slide up at ${x}`);
  }
  // All round the screen, and across the glass's own place.
  const round = [[0.5, 0.98], [0.5, 0.3], [0.9, 0.3], [0.1, 0.3], [0.1, 0.05], [0.9, 0.05], [0.5, 0.05], [0.5, 0.5], [0.2, 0.6], [0.8, 0.1], [0.5, -0.1], [0.5, 0.45], [1.0, 0.0], [0.0, 0.0], [0.5, 1.1]]
    .map(([x, y]) => onPage(s, { x: x * s.width, y: y * s.height }));
  await sweep(phone, onPage(s, { x: s.width / 2, y: s.height - 40 }), round, `${label}, round`);
  await atHome('after going round');
  // A finger put straight on the glass: it gets out from under it at once.
  await phone.touch.down(onPage(s, home));
  await under();
  await shot(phone, `B-${label.split(' at ')[1]}-aside`);
  await phone.touch.up();
  await atHome('after a touch on it');

  await slide(0, -70);
  await phone.touch.hold(onPage(s, { x: s.width / 2, y: s.height - 40 }), 1100);
}

// Gestures a phone would otherwise take for itself, a finger that's taken away, a second one.
async function pitfalls(phone, variant, label) {
  await pick(phone, variant);
  await phone.page.evaluate(() => {
    window.taken = [];
    for (const type of ['touchstart', 'touchmove']) document.addEventListener(type, (e) => { if (e.target.tagName === 'CANVAS') window.taken.push(e.defaultPrevented); }, { passive: true });
  });
  let s = await state(phone);
  const at = (x, y) => onPage(s, { x: x * s.width, y: y * s.height });
  // A long drag down from the top of the stage (which would pull a page to refresh), and a long press.
  await phone.touch.drag(at(0.5, 0.02), at(0.5, 0.98), 300);
  await phone.touch.hold(at(0.5, 0.75), 900);
  const after = await phone.page.evaluate(() => {
    const canvas = document.querySelector('.loupe canvas');
    const menu = new MouseEvent('contextmenu', { bubbles: true, cancelable: true });
    canvas.dispatchEvent(menu);
    return {
      taken: window.taken, scrolled: window.scrollY + document.documentElement.scrollTop + visualViewport.offsetTop, selected: String(getSelection()),
      action: getComputedStyle(canvas).touchAction, select: getComputedStyle(document.querySelector('.screen.loupe')).userSelect, menu: menu.defaultPrevented,
    };
  });
  assert.ok(after.taken.length > 10 && after.taken.every(Boolean), `${label}: the phone could scroll or zoom under the finger`);
  assert.deepEqual([after.scrolled, after.selected, after.action, after.select, after.menu], [0, '', 'none', 'none', true], label);

  // The phone takes the finger away (a call, a system swipe): the loupe lets go, and the next touch works.
  await phone.touch.down(at(0.3, 0.85));
  await phone.touch.move(at(0.4, 0.8));
  await phone.touch.cancel();
  assert.equal((await state(phone)).down, false, `${label}: still held after a cancel`);
  const before = (await state(phone)).spot;
  await phone.touch.drag(at(0.7, 0.7), at(0.3, 0.9), 200);
  assert.notDeepEqual((await state(phone)).spot, before, `${label}: dead after a cancel`);

  // A second finger does nothing, on the bud or on a button.
  const cdp = await phone.page.context().newCDPSession(phone.page);
  const send = (type, fingers) => cdp.send('Input.dispatchTouchEvent', { type, touchPoints: fingers.map(([x, y], id) => ({ x, y, id: id + 1 })).filter((p) => !Number.isNaN(p.x)) });
  const first = at(0.3, 0.8);
  const gone = [Number.NaN, Number.NaN];
  await send('touchStart', [first]);
  await send('touchMove', [at(0.35, 0.8)]);
  s = await state(phone);
  await send('touchStart', [at(0.35, 0.8), at(0.8, 0.6)]);
  await send('touchMove', [at(0.35, 0.8), at(0.6, 0.9)]);
  await phone.wait(50);
  const both = await state(phone);
  assert.deepEqual([both.spot, both.finger], [s.spot, s.finger], `${label}: the second finger moved the glass`);
  await send('touchMove', [at(0.35, 0.8)]);
  await send('touchStart', [at(0.35, 0.8), gone, await phone.middle('[data-act="cut"]')]);
  await send('touchMove', [at(0.35, 0.8)]);
  await phone.wait(100);
  assert.equal(await phone.page.locator('.screen.loupe').count(), 1, `${label}: a second finger cut the plant`);
  // Even if a phone clicks the button for it.
  await phone.page.evaluate(() => document.querySelector('[data-act="cut"]').click());
  assert.equal(await phone.page.locator('.screen.loupe').count(), 1, `${label}: cut while dragging`);
  await send('touchEnd', []);
  await cdp.detach();
  assert.equal((await state(phone)).down, false, label);

  // The screen changes size under a resting finger (the phone is turned, a bar slides away),
  // just as the finger slips and lifts.
  const viewport = phone.page.viewportSize();
  await phone.touch.down(at(0.4, 0.85));
  await phone.wait(1100);
  await phone.page.evaluate(() => { const now = performance.now(); performance.now = () => now; });
  await phone.touch.move(at(0.4, 0.8));
  await phone.page.setViewportSize({ width: viewport.width, height: viewport.height - 60 });
  await phone.wait(150);
  await phone.touch.up();
  await phone.page.evaluate(() => { delete performance.now; });
  assert.deepEqual([phone.errors, (await state(phone)).down], [[], false], `${label}: a resize mid-drag`);
  await phone.page.setViewportSize(viewport);
  await phone.wait(150);

  // An iPhone has no vibrate: nothing may depend on it.
  await phone.page.evaluate(() => Object.defineProperty(Navigator.prototype, 'vibrate', { value: undefined, configurable: true }));
  await phone.touch.drag(at(0.3, 0.9), at(0.7, 0.7), 200, false);
  await phone.wait(1000);
  assert.equal((await state(phone)).sharp, 1, label);
  await phone.touch.up();
  assert.deepEqual(phone.errors, [], label);

  // Safe areas: the buttons keep clear of the home bar.
  const safe = await phone.page.context().newCDPSession(phone.page);
  await safe.send('Emulation.setSafeAreaInsetsOverride', { insets: { top: 47, topMax: 47, bottom: 34, bottomMax: 34 } });
  await phone.wait(250);
  assert.deepEqual(await phone.misfits(), [], `${label}, safe areas`);
  const bottom = await phone.page.evaluate(() => innerHeight - Math.max(...[...document.querySelectorAll('.loupe .screen-foot .btn')].map((b) => b.getBoundingClientRect().bottom)));
  assert.ok(bottom >= 34, `${label}: a button is ${bottom}px from the bottom edge, under the home bar`);
  await safe.send('Emulation.setSafeAreaInsetsOverride', { insets: { top: 0, topMax: 0, bottom: 0, bottomMax: 0 } });
  await safe.detach();
}

async function keyboard(phone, variant, label) {
  await pick(phone, variant);
  const key = async (name, times = 1) => { for (let i = 0; i < times; i += 1) await phone.page.keyboard.press(name); await phone.wait(50); };
  await phone.page.evaluate(() => document.querySelector('.loupe canvas').focus());
  let s = await state(phone);
  const from = s.spot;
  await key('ArrowRight');
  s = await state(phone);
  assert.ok(s.spot.x > from.x && s.spot.y === from.y, `${label}: the right arrow`);
  const small = s.spot.x - from.x;
  await key('Shift+ArrowLeft');
  assert.ok(s.spot.x - (await state(phone)).spot.x > small * 2, `${label}: Shift doesn't go further`);
  await key('ArrowDown', 3);
  const down = (await state(phone)).spot;
  await key('ArrowUp');
  assert.ok((await state(phone)).spot.y < down.y, `${label}: the up arrow`);
  // Held on to the edge, the glass stays on the screen and on the bud.
  for (const name of ['ArrowUp', 'ArrowDown', 'ArrowLeft', 'ArrowRight']) {
    await key(`Shift+${name}`, 14);
    s = await state(phone);
    assert.ok(s.glass.x >= s.r - 0.5 && s.glass.x <= s.width - s.r + 0.5 && s.glass.y >= s.r - 0.5 && s.glass.y <= s.height - s.r + 0.5, `${label}: the glass left the screen`);
    assert.ok(s.count.clear + s.count.cloudy + s.count.amber > 8, `${label}: ${name} to the edge looks off the bud`);
  }
  if (variant === 'B') {
    assert.ok((await state(phone)).sharp < 1, `${label}: sharp at once`);
    await phone.wait(1100);
    assert.equal((await state(phone)).sharp, 1, `${label}: the keys never focus`);
  }
  // Both buttons are a Tab away, and Escape puts it down.
  await key('Tab');
  assert.equal(await focused(phone), 'Put it down', label);
  await key('Tab');
  assert.equal(await focused(phone), 'Cut now', label);
  await key('Shift+Tab');
  await key('Enter');
  assert.equal(await phone.page.locator('.screen.loupe').count(), 0, `${label}: Enter on Put it down`);
  assert.equal(await focused(phone), 'Pick up the loupe', label);
  await key('Enter');
  assert.equal(await focused(phone), 'canvas', `${label}: the keyboard is lost on picking it up`);
  await key('Escape');
  assert.equal(await phone.page.locator('.screen.loupe').count(), 0, `${label}: Escape`);
  await key('Enter');
  await key('Tab', 2);
  await key('Enter');
  assert.match(await phone.page.locator('#stage').innerText(), /Best hour it had/, `${label}: Enter on Cut now`);
  assert.equal(await focused(phone), 'New plant', label);
  await key('Enter');
  assert.equal(await focused(phone), 'canvas', label);
}

// With the browser's bars showing, or the text at its largest, everything still fits.
async function cramped() {
  for (const [size, scale] of [[[320, 460], 1], [[320, 568], 1.6]]) {
    for (const variant of ['A', 'B']) {
      const label = `${variant} at ${size.join('x')}${scale > 1 ? ' with large text' : ''}`;
      const phone = await openPhone(size, 'loupe');
      try {
        await phone.page.evaluate((ts) => { document.documentElement.style.setProperty('--ts', ts); if (ts > 1) document.documentElement.classList.add('ts-largest'); }, scale);
        await pick(phone, variant);
        await phone.wait(100);
        assert.deepEqual(await phone.misfits(), [], label);
        let s = await state(phone);
        assert.ok(s.height > 180 && s.r >= 44 && s.bud.k >= 0.3, `${label}: the stage is ${s.height.toFixed(0)}px, the glass ${s.r}px`);
        const from = onPage(s, { x: s.width * 0.3, y: s.height - 8 });
        await sweep(phone, from, [onPage(s, { x: s.width * 0.6, y: 0 }), onPage(s, { x: s.width * 0.9, y: s.height / 2 }), from], label);
        await shot(phone, `${variant}-${size.join('x')}${scale > 1 ? '-large' : ''}`);
        assert.deepEqual(phone.errors, [], label);
        console.log(`ok ${label}`);
      } finally {
        await phone.close();
      }
    }
  }
}

let once = false;
for (const size of PHONES) {
  for (const variant of ['A', 'B']) {
    const label = `${variant} at ${size.join('x')}`;
    const phone = await openPhone(size, 'loupe');
    try {
      await pick(phone, variant);
      if (!once) { await heads(phone); await ripening(phone); await judging(phone); once = true; }
      assert.deepEqual(await phone.misfits(), [], label);
      const s = await state(phone);
      assert.equal(s.variant, variant);
      assert.ok(s.width > 250 && s.height > 320, `${label}: the stage is only ${s.width}x${s.height}`);
      await shot(phone, `${variant}-${size.join('x')}-open`);
      await quiet(phone);
      await (variant === 'A' ? playA : playB)(phone, label);
      await quiet(phone);
      await shot(phone, `${variant}-${size.join('x')}-look`);

      // The clock moves the plant on and the screen still says nothing.
      for (let i = 0; i < 2; i += 1) await tapOn(phone, '[data-wait="morning"]');
      await tapOn(phone, '[data-wait="3"]');
      assert.match(await phone.page.locator('.stand-clock span').innerText(), /Day 3, 11:00/);
      await quiet(phone);
      await shot(phone, `${variant}-${size.join('x')}-later`);

      await tapOn(phone, '[data-act="close"]');
      assert.equal(await phone.page.locator('.screen.loupe').count(), 0);
      assert.deepEqual(await phone.misfits(), [], `${label}, put down`);
      await tapOn(phone, '.screen-foot button');

      await tapOn(phone, '[data-act="cut"]');
      const answer = await phone.page.locator('#stage').innerText();
      for (const word of [/Clear/, /Cloudy/, /Amber/, /Strength/, /Weight/, /Worth/, /Best hour it had: Day \d/]) assert.match(answer, word, label);
      assert.deepEqual(await phone.misfits(), [], `${label}, cut`);
      await shot(phone, `${variant}-${size.join('x')}-cut`);
      await tapOn(phone, '.screen-foot button');
      assert.equal(await phone.page.locator('.screen.loupe').count(), 1, `${label}: no new plant`);
      await quiet(phone);
      if (size === PHONES[0] || size === PHONES[PHONES.length - 1]) {
        await pitfalls(phone, variant, `${label}, pitfalls`);
        await keyboard(phone, variant, `${label}, keyboard`);
      }
      assert.deepEqual(phone.errors, [], label);
      console.log(`ok ${label}`);
    } finally {
      await phone.close();
    }
  }
}
await cramped();
console.log(`All passed. Screenshots in ${SHOTS}`);
