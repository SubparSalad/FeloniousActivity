// The movements that belong to one thing (web/moments.js): how the day's money counts, what is new
// in a row of pictures, and whether what moments.js looks for in the game's drawings is still there.
// How it all looks takes a phone and eyes.
//
// Usage: node moments.test.mjs <built web folder>

import { deepStrictEqual } from 'node:assert';
import { readFileSync } from 'node:fs';
import { pathToFileURL } from 'node:url';
import { resolve } from 'node:path';

const folder = resolve(process.argv[2] || 'Saved/Prototype/web');

// stage.js fetches a stylesheet as it loads. Nothing else in here needs a page.
globalThis.document = { createElement: () => ({}), head: { appendChild(link) { link.onload?.(); } }, documentElement: { classList: { contains: () => false } } };
const load = (name) => import(pathToFileURL(`${folder}/${name}`));
const { centsIn, moneyAt, MONEY_MS, changed, rentTaken, inFront } = await load('moments.js');
const { scale, cashJar } = await load('art.js');

const text = (name) => readFileSync(`${folder}/${name}`, 'utf8');
const code = (name) => text(name).replace(/\/\*[\s\S]*?\*\/|(?<![:'"`\\])\/\/.*$/gm, '');
const check = (true_, what) => { if (!true_) throw new Error(what); };
const moments = code('moments.js');

const tests = {
  // ---- What can be worked out without a page

  'a sum is read the way the card writes it, and nothing else is taken for one'() {
    deepStrictEqual(centsIn('+$24.00'), { sign: '+', cents: 2400 });
    deepStrictEqual(centsIn('−$160.00'), { sign: '−', cents: 16000 });
    deepStrictEqual(centsIn('$0.00'), { sign: '', cents: 0 });
    deepStrictEqual(centsIn('$1,234.05'), { sign: '', cents: 123405 });
    for (const other of ['', '3', '3 · 10.5 g', '$12', '-$4.00', '$1234.00', '$1,23.00', '24.00', '$4.00 left']) check(centsIn(other) === null, `"${other}" was taken for a sum`);
  },

  "the day's money ends on what the card says, never goes below nothing, and never turns back"() {
    for (const day of [{ in: 2400, out: 0, jar: 6400 }, { in: 9000, out: 16000, jar: 1200 }, { in: 0, out: 16000, jar: 0 }, { in: 123456, out: 5, jar: 123451 }, { in: 100, out: 500, jar: 50 }]) {
      const name = JSON.stringify(day);
      deepStrictEqual(moneyAt(day, MONEY_MS), day, `${name}: the end`);
      deepStrictEqual(moneyAt(day, 9999), day, `${name}: long after`);
      let last = { in: 0, out: 0 };
      for (let ms = 0; ms <= MONEY_MS; ms += 5) {
        const now = moneyAt(day, ms);
        check(now.in >= last.in && now.out >= last.out, `${name}: a sum went back at ${ms} ms`);
        check(now.in <= day.in && now.out <= day.out && now.jar >= 0, `${name}: too far at ${ms} ms`);
        for (const cents of Object.values(now)) check(Number.isInteger(cents), `${name}: part of a cent at ${ms} ms`);
        last = now;
      }
    }
    deepStrictEqual(moneyAt({ in: 2400, out: 0, jar: 6400 }, 0), { in: 0, out: 0, jar: 4000 }, 'the jar starts from what was in it that morning');
  },

  'of two rows of pictures it says what came and what went'() {
    deepStrictEqual(changed(['a', 'b'], ['a', 'b', 'c']), { gone: [], came: ['c'] });
    deepStrictEqual(changed(['a', 'b', 'c'], ['a', 'c']), { gone: ['b'], came: [] });
    deepStrictEqual(changed(['a', 'a'], ['a']), { gone: ['a'], came: [] });
    deepStrictEqual(changed([], ['a', 'a']), { gone: [], came: ['a', 'a'] });
    deepStrictEqual(changed(['a'], ['b']), { gone: ['a'], came: ['b'] });
    deepStrictEqual(changed(['a'], ['a']), { gone: [], came: [] });
  },

  'the stamp comes on the evening the rent went out, and on no other'() {
    const line = 'Rent, $160.00, is due in 7 days, on Sunday';
    check(rentTaken(true, '−$160.00', line), 'the rent alone went out');
    check(rentTaken(true, '−$1,185.50', line), 'the rent and more went out');
    check(!rentTaken(true, '−$25.00', line), 'only something small went out');
    check(!rentTaken(true, '$0.00', line), 'nothing went out');
    check(!rentTaken(null, '−$160.00', line), "it isn't the rent's day");
    check(!rentTaken(true, '−$160.00', 'No rent here') && !rentTaken(true, undefined, line), 'a card without a rent or a sum');
  },

  "the screen in front is found past the title's picture and past one that is fading out"() {
    const screen = (...names) => ({ names, classList: { contains: (name) => names.includes(name) } });
    const [art, card, gone] = [screen('title-art', 'title-in'), screen('screen', 'summary'), screen('leaving')];
    check(inFront([art, card]) === card, 'the title picture stands in for the card');
    check(inFront([art, card, gone]) === card, 'the one that is leaving stands in for the card');
    check(inFront([art]) === null && inFront([art, gone]) === null && inFront([]) === null, 'there is no screen');
    check(code('titleart.js').includes("className = 'title-art'"), 'the title picture is no longer called "title-art"');
  },

  // ---- What it looks for in the game's drawings

  'the front door is drawn open as leaf, panels, chain, knob and bolt, and shut as one group'() {
    const [, open, shut] = code('door.js').match(/paint\(root, 'slab'[\s\S]*?\?\s*`([\s\S]*?)`\s*:\s*`([\s\S]*?)<\/g>/) || [];
    check(open && shut, "door.js no longer paints 'slab' as open ? … : …");
    deepStrictEqual([...open.matchAll(/<(\w+) /g)].map(([, tag]) => tag), ['path', 'path', 'path', 'circle', 'rect'], 'the open door');
    check(/stroke-dasharray/.test(open.split('<path')[3]), "the third shape of the open door isn't the chain");
    check(shut.startsWith('<g '), "the shut door isn't one group");
    // It turns on the edge it is drawn from.
    check(open.includes('M80 ') && shut.includes('x="80"') && /\[data-part="slab"\] > \* \{\s*transform-origin: 80px/.test(text('motion.css')), "the hinge isn't at the left edge of the door");
  },

  'the pan holds its buds in a group of their own, two shapes each, and the first text is the weight'() {
    const [, drawn] = code('station.js').match(/paint\(root, 'scale'[\s\S]*?return `([\s\S]*?)`;/) || [];
    check(drawn, "station.js no longer paints 'scale'");
    check(/^<g [^>]*>[\s\S]*?<g [^>]*>\$\{art\.buds\(/.test(drawn), 'the buds have no group of their own in the scale');
    check(drawn.split('<g ').length === 3, 'the scale has more groups than itself and its buds');
    check(/<text[^>]*>\$\{scale\.reading/.test(drawn) && drawn.indexOf('<text') === drawn.search(/<text[^>]*>\$\{scale\.reading/), 'the first text on the scale is not its reading');
    check(/<ellipse[^`]*`\s*\+\s*`<path/.test(code('art.js').match(/export function buds[\s\S]*?\n\}/)[0]), 'a bud is no longer an ellipse and a path');
    check(typeof scale(1, false) === 'string', 'art.js draws no scale');
  },

  'the leaf is still the third shape of what is cut, and the trim has its parts'() {
    const trim = code('trim.js');
    for (const name of ['leaf', 'bud', 'blades', 'word']) {
      check(moments.includes(`at('${name}')`) || moments.includes(`data-at="${name}"`), `moments.js no longer looks for "${name}": take it off this list`);
      check(trim.includes(`data-at="${name}"`), `trim.js has no data-at="${name}"`);
    }
    const [, leaf] = trim.match(/return (`<path d="M\$\{ax\}[\s\S]*?`);/) || [];
    check(leaf && /^`<path[^>]*\/>\s*<path[^>]*\/>\$\{blade\}/.test(leaf), 'the leaf is no longer drawn as stalk, line, blade');
    check(/'nick'/.test(trim) && /trim-word \$\{result\}/.test(trim), 'the word no longer says it was a nick');
    check(trim.includes('class="trim-count"'), 'trim.js has no trim-count');
  },

  'the notes in the jar are the turned rects, and the jar and the bed are still what is held'() {
    check((cashJar(9000).match(/<rect[^>]*transform="rotate/g) || []).length > 1, 'cashJar draws no turned notes');
    check(/id: 'jar'[^\n]*mode: 'hold'/.test(code('door.js')), 'the jar is no longer held');
    check(/id: 'mattress'[^\n]*mode: 'hold'/.test(code('bed.js')), 'the mattress is no longer held');
    // The ring says how long the hold goes on.
    check(code('room.js').includes("'data-ring': thing.id") && /ring\.setAttribute\('stroke-dasharray', `\$\{\(length \* /.test(code('room.js')), 'the ring over what is held is no longer filled by its stroke-dasharray');
  },

  'the end-of-day card and the eviction still have what is staged'() {
    const cards = code('cards.js');
    check(/`Rent, \$\{core\.moneyText\(s\.rentCents\)\}, is due in/.test(cards), "the rent's line no longer says how much it is");
    check(/\$\{rent \? 'rent' : ''\} \$\{i === today \? 'today' : ''\}/.test(cards), "the week's dots no longer mark the rent's day and today");
    const summary = cards.slice(cards.indexOf('function createSummary'), cards.indexOf('function createMorning'));
    const rows = [...summary.matchAll(/\$\{row\('([^']+)'/g)].map(([, name]) => name);
    deepStrictEqual(rows.slice(0, 3), ['In', 'Out', 'In the jar'], 'the first three rows of the money');
    check(/class="card"><h3>Money[\s\S]*?class="rent-line"/.test(summary), 'the rent is not on the card with the money');
    for (const name of ['summary', 'morning', 'eviction']) check(cards.includes(`'screen ${name}`) && moments.includes(`'${name}'`), `no screen called "${name}"`);
    check(/<div class="screen-body"><h1>/.test(cards.slice(cards.indexOf('function createEviction'))), 'the eviction no longer begins with its one word');
  },

  'it moves by translate, scale, turning and opacity alone, and never follows a moving finger'() {
    check(!/\btransform:/.test(moments.replace(/rect\[transform\]/g, '')), 'moments.js moves something by "transform"');
    check(!/pointermove|touchmove|mousemove|setInterval/.test(moments), 'moments.js does something all the time');
  },
};

let failed = 0;
for (const [name, run] of Object.entries(tests)) {
  try {
    run();
    console.log(`  ✓ ${name}`);
  } catch (error) {
    failed += 1;
    console.log(`  ✗ ${name}\n      ${error.message}`);
  }
}
if (failed) {
  console.log(`FAILED: ${failed} of ${Object.keys(tests).length} tests of the movements of single things.`);
  process.exit(1);
}
console.log(`The movements of single things: ${Object.keys(tests).length} tests passed.`);
