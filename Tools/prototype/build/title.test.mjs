// The picture behind the title screen (web/titleart.js and web/title.css): it stays out of the
// game's start, only transform and opacity move, calm mode gets a still picture, and the patrol
// car's lights never flash too fast. No browser needed, so it runs on the source folder as well
// as the built one. What it looks like takes a browser and eyes.
//
// Usage: node title.test.mjs [web folder]

import assert from 'node:assert/strict';
import { existsSync, readdirSync, readFileSync, statSync } from 'node:fs';
import { resolve } from 'node:path';
import test from 'node:test';

const folder = resolve(process.argv[2] || 'Tools/prototype/web');
const read = (name) => readFileSync(`${folder}/${name}`, 'utf8');

// ---- Enough of a stylesheet reader for this one

const bare = (css) => css.replace(/\/\*[\s\S]*?\*\//g, '');

// The blocks of a stylesheet, one level at a time: [what stands before the braces, what's in them].
function blocks(css) {
  const found = [];
  let depth = 0, start = 0, open = 0, quote = '';
  for (let i = 0; i < css.length; i += 1) {
    const c = css[i];
    if (quote) { if (c === quote) quote = ''; continue; }
    if (c === '"' || c === "'") quote = c;
    else if (c === '{') { if (depth === 0) open = i; depth += 1; }
    else if (c === '}') {
      depth -= 1;
      if (depth === 0) { found.push([css.slice(start, open).trim(), css.slice(open + 1, i)]); start = i + 1; }
    }
  }
  return found;
}
const declarations = (body) => [...body.matchAll(/([\w-]+)\s*:\s*((?:"[^"]*"|'[^']*'|[^;"'])+)/g)].map(([, name, value]) => [name, value.trim()]);

function sheet(css) {
  const rules = [], frames = new Map();
  const walk = (text, within) => {
    for (const [head, body] of blocks(bare(text))) {
      if (head.startsWith('@keyframes')) {
        frames.set(head.split(/\s+/)[1], blocks(body).map(([stops, inside]) => ({ stops: stops.split(',').map((s) => s.trim()), set: declarations(inside) })));
      } else if (head.startsWith('@')) walk(body, head);
      else for (const selector of head.split(',')) rules.push({ selector: selector.trim(), within, set: declarations(body) });
    }
  };
  walk(css, '');
  return { rules, frames };
}

const classes = (selector) => [...selector.replace(/\[[^\]]*\]/g, '').matchAll(/\.([a-zA-Z_][\w-]*)/g)].map(([, name]) => name);
const subject = (selector) => classes(selector.split(/[\s>+~]+/).pop());
const seconds = (value) => [...value.matchAll(/(?:^|\s)(-?[\d.]+)(ms|s)(?=\s|$)/g)].map(([, n, unit]) => Number(n) / (unit === 'ms' ? 1000 : 1));

const { rules, frames } = sheet(read('title.css'));
const calm = (rule) => rule.selector.startsWith(':root.calm');
const reduced = (rule) => rule.within.includes('prefers-reduced-motion: reduce');
const moving = rules.filter((rule) => !calm(rule) && !reduced(rule) && rule.set.some(([name, value]) => (name === 'animation' || name === 'animation-name') && value !== 'none'));
const motionOf = (rule) => rule.set.filter(([name]) => name === 'animation' || name === 'animation-name').map(([, value]) => value).join(' ');
const framesOf = (rule) => [...frames.keys()].filter((name) => motionOf(rule).split(/[\s,]+/).includes(name));

// ---- The tests

test('the title picture is no part of the start: only cards.js asks for it, and with import()', () => {
  const names = /titleart\.js|title\.css|title\/[\w-]+\.webp/;
  const parts = readdirSync(`${folder}/parts`).map((name) => `parts/${name}`);
  for (const file of ['main.js', 'index.html', ...parts]) assert.doesNotMatch(read(file), names, `${file} names the title picture`);
  for (const file of readdirSync(folder).filter((name) => /\.(m?js|html|css)$/.test(name) && !['cards.js', 'titleart.js', 'title.css'].includes(name))) {
    assert.doesNotMatch(read(file), names, `${file} names the title picture`);
  }
  const cards = read('cards.js');
  assert.match(cards, /import\('\.\/titleart\.js'\)/);
  assert.doesNotMatch(cards, /^\s*import\s[^(\n]*titleart/m, 'cards.js imports titleart.js at its start');
});

test('every motion changes only opacity and transform', () => {
  assert.ok(frames.size > 0, 'title.css has its motions');
  for (const [name, steps] of frames) {
    for (const step of steps) for (const [property] of step.set) assert.ok(['opacity', 'transform'].includes(property), `@keyframes ${name} changes ${property}`);
  }
});

test('one motion to a box', () => {
  for (const rule of moving) {
    assert.ok(!motionOf(rule).replace(/\([^)]*\)/g, '').includes(','), `${rule.selector} has two animations`);
  }
  // Nor two of them on one box by way of two classes.
  const made = [...read('titleart.js').matchAll(/class="([^"$]+)"/g)].map(([, list]) => list.split(/\s+/));
  assert.ok(made.length > 5, 'titleart.js builds its boxes');
  for (const box of made) {
    const given = new Set(moving.filter((rule) => subject(rule.selector).some((name) => box.includes(name))).flatMap(framesOf));
    assert.ok(given.size <= 1, `the box "${box.join(' ')}" is moved by ${[...given].join(' and ')}`);
  }
});

test('calm mode and reduced motion stop every motion', () => {
  const animated = new Set(moving.flatMap((rule) => subject(rule.selector)));
  assert.ok(animated.size > 0);
  const stopped = (which) => new Set(rules.filter((rule) => which(rule) && rule.set.some(([name, value]) => name === 'animation' && value === 'none'))
    .flatMap((rule) => subject(rule.selector)));
  for (const [mode, which] of [['calm mode', calm], ['reduced motion', reduced]]) {
    const still = stopped(which);
    for (const name of animated) assert.ok(still.has(name), `.${name} still moves in ${mode}`);
  }
});

test('the patrol car never flashes more than 3 times a second', () => {
  const steps = frames.get('title-patrol');
  assert.ok(steps, 'the patrol car has its motion');
  const points = steps.flatMap((step) => step.stops.map((stop) => {
    const opacity = step.set.find(([name]) => name === 'opacity');
    assert.ok(opacity, 'every step of the patrol car says how bright it is');
    return [stop === 'from' ? 0 : stop === 'to' ? 1 : parseFloat(stop) / 100, Number(opacity[1])];
  })).sort((a, b) => a[0] - b[0]);
  assert.ok(points.every(([, opacity]) => opacity <= 0.8), 'no pulse is brighter than 0.8');
  // A flash is one rise and fall: a step brighter than the one before it and the one after it.
  const peaks = points.filter(([, opacity], i) => i > 0 && i < points.length - 1 && opacity > points[i - 1][1] && opacity > points[i + 1][1]).map(([at]) => at);

  // Every box the patrol car lights, with its own start.
  const users = moving.filter((rule) => framesOf(rule).includes('title-patrol'));
  const lights = [...new Set(users.flatMap((rule) => subject(rule.selector)))].map((name) => {
    const own = rules.filter((rule) => !calm(rule) && !reduced(rule) && subject(rule.selector).includes(name));
    const short = own.flatMap((rule) => rule.set).find(([property]) => property === 'animation');
    const [duration, first = 0] = seconds(short[1]);
    const later = own.flatMap((rule) => rule.set).find(([property]) => property === 'animation-delay');
    return { name, duration, delay: later ? seconds(later[1])[0] : first };
  });
  assert.equal(lights.length, 2, 'a red light and a blue one');
  const flashes = lights.flatMap(({ duration, delay }) => [0, 1, 2].flatMap((round) => peaks.map((at) => delay + (round + at) * duration))).sort((a, b) => a - b);
  const most = Math.max(...flashes.map((from) => flashes.filter((at) => at >= from && at < from + 1).length));
  assert.ok(most <= 3, `${most} flashes in one second`);
  // And the two take turns: one comes half a pulse after the other.
  const pulse = (peaks[1] - peaks[0]) * lights[0].duration;
  assert.ok(Math.abs(Math.abs(lights[1].delay - lights[0].delay) - pulse / 2) < 0.01, 'red and blue are half a pulse apart');
});

test('no name of its own is used by another stylesheet', () => {
  // What it may hook onto, always together with a name of its own, so no rule reaches another screen.
  const HOOKS = ['title', 'calm', 'tag', 'btn', 'quiet', 'keep'];
  for (const rule of rules) assert.ok(classes(rule.selector).some((name) => name.startsWith('title-')), `"${rule.selector}" could match something else`);
  const mine = new Set(rules.flatMap((rule) => classes(rule.selector)));
  const others = readdirSync(folder, { recursive: true }).filter((name) => name.endsWith('.css') && name !== 'title.css');
  assert.ok(others.includes('style.css'));
  for (const file of others) {
    const theirs = sheet(read(file));
    const taken = new Set(theirs.rules.flatMap((rule) => classes(rule.selector)));
    for (const name of mine) assert.ok(HOOKS.includes(name) || !taken.has(name), `.${name} is also in ${file}`);
    for (const name of frames.keys()) assert.ok(!theirs.frames.has(name), `@keyframes ${name} is also in ${file}`);
  }
});

test('only the small picture counts in the start: the sharp one and the lights wait for a quiet page', () => {
  const art = read('titleart.js');
  // budget.mjs calls the start over after one quiet second. The wait here is twice that.
  const quiet = Number((/const QUIET_MS = (\d+);/.exec(art) || [])[1]);
  assert.ok(quiet >= 2000, `titleart.js waits ${quiet} ms for a quiet page, and has to wait 2000`);
  // What is asked for at once: the small picture, and nothing else.
  const first = art.slice(art.indexOf('export async function hangTitleArt'), art.indexOf('const sharpen = '));
  assert.match(first, /plate\.src = PLATE;/, 'the small picture is asked for at once');
  assert.doesNotMatch(first, /SHARP|LIGHTS/, 'the sharp picture or the lights are asked for at once');
  // The rest is asked for in sharpen(), which does nothing until whenQuiet() has said so.
  const later = art.slice(art.indexOf('const sharpen = '), art.indexOf('new ResizeObserver'));
  assert.match(later, /if \(asked \|\| !quiet \|\| !art\.clientWidth\) return;/, 'sharpen() waits for the quiet page');
  assert.match(later, /sharp\.src = SHARP;/);
  assert.match(later, /lights\.src = LIGHTS;/);
  assert.match(art, /whenQuiet\(\(\) => \{ quiet = true; sharpen\(\); \}\);/, 'only whenQuiet() says the page is quiet');
  assert.equal(art.match(/quiet = true/g).length, 1, 'only whenQuiet() says the page is quiet');
  // title.css puts the lights' picture in only once titleart.js has it (.title-lit).
  for (const rule of rules) {
    if (rule.set.some(([, value]) => /url\(['"]?title\//.test(value))) assert.match(rule.selector, /\.title-lit\b/, `${rule.selector} asks for a picture before the page is quiet`);
  }
});

test('the small title picture stays small: it counts in the start', (t) => {
  const path = `${folder}/title/room.webp`;
  // A picture kept in Git LFS is a few lines of text until "git lfs pull" fetches it.
  const real = existsSync(path) && !readFileSync(path).subarray(0, 40).toString('latin1').startsWith('version https://git-lfs');
  if (!real) { t.skip('the picture is not here'); return; }
  const bytes = statSync(path).size;
  assert.ok(bytes <= 5 * 1024, `it weighs ${(bytes / 1024).toFixed(1)} KB, and may weigh 5`);
});
