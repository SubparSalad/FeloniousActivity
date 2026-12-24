// The quality score's bookkeeping (quality/page.mjs), without a browser: it reads the page right, says
// what changed, and writes only what was measured. Whether the measures themselves tell the truth takes
// Chrome and about 12 minutes: quality.mjs.
//
// Usage: node quality.test.mjs

import { readFileSync } from 'node:fs';
import { BY_EYE, PARTS, changes, count, readLines, writePage } from './quality/page.mjs';

let failed = 0;
async function test(what, body) {
  try { await body(); console.log(`  ok    ${what}`); } catch (error) { failed += 1; console.log(`  FAIL  ${what}\n        ${error.message}`); }
}
const same = (got, want, what) => { if (JSON.stringify(got) !== JSON.stringify(want)) throw new Error(`${what}: got ${JSON.stringify(got)}, wanted ${JSON.stringify(want)}`); };

// A small page with the same shape as the real one.
const PAGE = `# The bar

| **What exists** | The checklist: 4 lines in 2 areas. Today's score: **1 pass**. The plan |
| **What doesn't** | 2 lines fail, and 1 were never measured |

- **Last measured by the command:** never.

| Area | Lines | Pass | Fail | Not measured | In a sentence |
| --- | --- | --- | --- | --- | --- |
| [Touch](#touch) | 2 | 1 | 1 | | Fast |
| [The rest](#the-rest) | 2 | 0 | 1 | 1 | Dull |
| **All** | **4** | **1** | **2** | **1** | |

### Touch

| | Passes when | Today |
| --- | --- | --- |
| T1 | **Everything looks pressed.** Each thing | **Fail.** 13 of 40 |
| T2 | **A press shows at once.** Half | **Pass,** in Chromium. 31 and 70 |

### The rest

| | Passes when | Today |
| --- | --- | --- |
| R1 | **Nothing unfinished.** No note | **Fail** in this build. A note |
| R2 | **By eye** (*ours*) | **Not measured** |
`;
const FOUND = {
  T1: { pass: true, said: '40 of 40 | all\nof them.' },
  T2: { pass: true, said: 'Middle 30 ms.' },
  R1: { pass: null, said: 'No fault found, but it takes eyes.' },
};

console.log('The quality page\'s bookkeeping:');
await test('it reads every line, its area and its verdict', () => {
  same(readLines(PAGE).map((line) => [line.id, line.area, line.bar, line.verdict]), [
    ['T1', 'Touch', 'Everything looks pressed', 'Fail'], ['T2', 'Touch', 'A press shows at once', 'Pass'],
    ['R1', 'The rest', 'Nothing unfinished', 'Fail'], ['R2', 'The rest', 'By eye', 'Not measured'],
  ], 'the lines');
  same(count(readLines(PAGE)), { Pass: 1, Fail: 2, 'Not measured': 1 }, 'the count');
});
await test('a change is a verdict that differs, and "can\'t tell" is never one', () => {
  same(changes(readLines(PAGE), FOUND).map((c) => [c.id, c.from, c.to]), [['T1', 'Fail', 'Pass']], 'the changes');
});
await test('it writes what was measured, and leaves the other lines alone', () => {
  const after = writePage(PAGE, FOUND, { full: 'just now.' });
  for (const row of [
    '| T1 | **Everything looks pressed.** Each thing | **Pass.** 40 of 40 / all of them. |',
    '| R1 | **Nothing unfinished.** No note | **Fail** in this build. A note |',
    '| R2 | **By eye** (*ours*) | **Not measured** |',
    '| [Touch](#touch) | 2 | 2 | 0 | | Fast |',
    '| [The rest](#the-rest) | 2 | 0 | 1 | 1 | Dull |',
    '| **All** | **4** | **2** | **1** | **1** | |',
    '| **What exists** | The checklist: 4 lines in 2 areas. Today\'s score: **2 pass**. The plan |',
    '| **What doesn\'t** | 1 lines fail, and 1 were never measured |',
    '- **Last measured by the command:** just now.',
  ]) if (!after.split('\n').includes(row)) throw new Error(`The page lacks: ${row}\n${after}`);
  same(writePage(after, FOUND, { full: 'just now.' }), after, 'writing the same score twice');
  const twice = writePage(writePage(after, {}, { again: 'T1 at ten.' }), {}, { again: 'R1 at noon.' });
  if (!twice.includes('command:** just now. Since then: R1 at noon.\n')) throw new Error('a run of a few lines must stand beside the last full run, not in its place');
});
await test('a page that lost a part it needs is refused, not half written', () => {
  let said = '';
  try { writePage(PAGE.replace('Last measured', 'Once measured'), FOUND, { full: 'just now.' }); } catch (error) { said = error.message; }
  if (!said.includes('Last measured by the command')) throw new Error(`it said "${said}"`);
});
await test('every line of the real page has a measure, or a reason why a machine can\'t judge it', async () => {
  const page = readFileSync(new URL('../../../docs/browser/mobile-quality.md', import.meta.url), 'utf8');
  const ids = readLines(page).map((line) => line.id), owners = {};
  for (const part of PARTS) for (const id of Object.keys((await import(`./quality/${part}.mjs`)).measures)) (owners[id] ??= []).push(part);
  const help = 'Add a measure in Tools/prototype/build/quality/, or a reason to BY_EYE in quality/page.mjs';
  same(ids.filter((id) => !owners[id] && !BY_EYE[id]), [], `lines nothing measures. ${help}`);
  same(Object.keys(owners).filter((id) => owners[id].length > 1 || BY_EYE[id]), [], 'lines with two judges');
  same([...Object.keys(owners), ...Object.keys(BY_EYE)].filter((id) => !ids.includes(id)), [], 'measures for lines that aren\'t on the page');
  writePage(page, { T2: { pass: true, said: 'A try.' } }, 'a try.'); // refuses if the page lost a part it needs
});

console.log(failed ? `\n${failed} failed.` : '\nAll of it holds.');
process.exit(failed ? 1 : 0);
