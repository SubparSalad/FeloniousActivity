// Scores the browser game against its quality page (docs/browser/mobile-quality.md) with one command:
//
//   node Tools/prototype/build/quality.mjs                   builds the game, measures it, prints the score
//   node Tools/prototype/build/quality.mjs --write           and writes the results into the page
//   node Tools/prototype/build/quality.mjs --only T2,L4,U    only these lines (U is every line that starts with U)
//   node Tools/prototype/build/quality.mjs --no-build        measures Saved/Prototype/web as it lies
//   node Tools/prototype/build/quality.mjs --folder <web>    measures another built folder
//
// It takes about 12 minutes, because what is timed has to run by itself. It prints how many of the
// page's lines pass, fail and weren't measured, and which lines changed since the page was last updated.
// A line that needs a person's eyes or a real phone is never guessed: it says so, and the page keeps what
// the last person wrote. Everything is also written to Saved/Quality/score.json.
//
// The measuring itself is in quality/: each file there has the lines of a few areas. It needs node 22,
// Chrome ($CHROME, or the usual names) and the sounds and pictures from "git lfs pull". It answers 1 only
// when a measure broke: a low score isn't an error.

import { execFileSync, spawn, spawnSync } from 'node:child_process';
import { existsSync, mkdirSync, mkdtempSync, readFileSync, readdirSync, rmSync, writeFileSync } from 'node:fs';
import { tmpdir } from 'node:os';
import { dirname, join, resolve } from 'node:path';
import { fileURLToPath } from 'node:url';
import { BY_EYE, PARTS, changes, count, readLines, verdictOf, writePage } from './quality/page.mjs';
import { startLab } from './quality/phone.mjs';

const HERE = fileURLToPath(import.meta.url);
const REPO = resolve(dirname(HERE), '../../..');
const PAGE = join(REPO, 'docs/browser/mobile-quality.md');
const OUT = join(REPO, 'Saved/Quality/score.json');
const AT_ONCE = 3; // parts side by side, where that doesn't spoil a time
const GIVE_UP_MS = 15 * 60000; // for one part

const say = (text) => process.stderr.write(`${text}\n`);

// ---- One part, in a process of its own: a part that breaks or hangs doesn't take the others with it

async function runPart(name, ids, folder, out) {
  const { measures } = await import(`./quality/${name}.mjs`);
  const found = {};
  const lab = await startLab(folder);
  for (const [id, measure] of Object.entries(measures)) {
    if (!ids.includes(id)) continue;
    const from = Date.now();
    try { found[id] = await measure({ lab, folder, repo: REPO }); } catch (error) { found[id] = { pass: null, broke: true, said: `The measure broke: ${error.message.split('\n')[0]}` }; }
    found[id].seconds = Math.round((Date.now() - from) / 1000);
    writeFileSync(out, JSON.stringify(found));
    say(`  ${{ Pass: 'pass', Fail: 'FAIL' }[verdictOf(found[id])] ?? '?   '}  ${id}  ${found[id].said}`);
  }
  await lab.stop();
}

function startPart(name, ids, folder, scratch) {
  const out = join(scratch, `${name}.json`);
  return new Promise((done) => {
    const child = spawn(process.execPath, [HERE, '--part', name, '--only', ids.join(','), '--folder', folder, '--out', out], { stdio: ['ignore', 'ignore', 'inherit'] });
    const timer = setTimeout(() => child.kill('SIGTERM'), GIVE_UP_MS);
    child.on('exit', (code) => {
      clearTimeout(timer);
      const found = existsSync(out) ? JSON.parse(readFileSync(out, 'utf8')) : {};
      for (const id of ids) found[id] ??= { pass: null, broke: true, said: `The measure never came to an end (${name}.mjs stopped with ${code ?? 'a signal'}).` };
      done(found);
    });
  });
}

// ---- The game that is measured

const git = (...words) => { try { return execFileSync('git', ['-C', REPO, ...words], { encoding: 'utf8', stdio: ['ignore', 'pipe', 'ignore'] }).trim(); } catch { return ''; } };

// Sounds and pictures that "git lfs pull" hasn't fetched are a few lines of text, and a game without them scores wrong.
function pointers(folder) {
  return readdirSync(folder, { recursive: true }).map(String).filter((name) => /\.(mp3|ogg|wav|webp|png|jpg|avif|woff2)$/.test(name))
    .filter((name) => readFileSync(join(folder, name)).subarray(0, 40).toString('latin1').startsWith('version https://git-lfs'));
}

// ---- The command

function options(words) {
  const chosen = { only: null, write: false, build: true, folder: null, part: null, out: null };
  for (let i = 0; i < words.length; i += 1) {
    if (words[i] === '--write') chosen.write = true;
    else if (words[i] === '--no-build') chosen.build = false;
    else if (['--only', '--folder', '--part', '--out'].includes(words[i]) && words[i + 1]) { chosen[words[i].slice(2)] = words[i + 1]; i += 1; } else {
      say(`Unknown option: ${words[i]}\nUsage: node quality.mjs [--only T2,L4,U] [--write] [--no-build] [--folder <built web folder>]`);
      process.exit(2);
    }
  }
  return chosen;
}

async function main() {
  const chosen = options(process.argv.slice(2));
  const folder = resolve(chosen.folder ?? join(REPO, 'Saved/Prototype/web'));
  if (chosen.part) { await runPart(chosen.part, chosen.only.split(','), folder, chosen.out); return; }

  const page = readFileSync(PAGE, 'utf8'), lines = readLines(page);
  const wanted = chosen.only?.split(',').map((word) => word.trim().toUpperCase());
  const asked = lines.filter((line) => !wanted || wanted.some((word) => line.id === word || line.id[0] === word));
  if (!asked.length) { say(`No line on the page is called ${chosen.only}.`); process.exit(2); }

  if (chosen.build && !chosen.folder) {
    say('Building the game...');
    const built = spawnSync('bash', [join(REPO, 'Tools/build-prototype.sh')], { encoding: 'utf8' });
    if (built.status !== 0) { say(`${built.stdout}${built.stderr}\nThe game didn't build, so there is nothing to score.`); process.exit(2); }
  }
  if (!existsSync(join(folder, 'index.html'))) { say(`No built game in ${folder}.`); process.exit(2); }
  const missing = pointers(folder);
  if (missing.length) { say(`${missing.length} sounds or pictures haven't been fetched, such as ${missing[0]}. Run "git lfs pull" and build again.`); process.exit(2); }

  // Which part has which line.
  const owners = new Map(), alone = new Set();
  for (const name of PARTS) {
    const part = await import(`./quality/${name}.mjs`);
    if (part.alone) alone.add(name);
    for (const id of Object.keys(part.measures)) owners.set(id, name);
  }
  const lost = asked.filter((line) => !owners.has(line.id) && !BY_EYE[line.id]);
  if (lost.length) { say(`Nothing measures ${lost.map((line) => line.id).join(', ')}, and quality.mjs doesn't say why. Add a measure, or a reason to BY_EYE in quality/page.mjs.`); process.exit(2); }

  const started = Date.now(), scratch = mkdtempSync(join(tmpdir(), 'quality-'));
  const jobs = PARTS.map((name) => ({ name, ids: asked.filter((line) => owners.get(line.id) === name).map((line) => line.id) })).filter((job) => job.ids.length);
  say(`Measuring ${jobs.reduce((sum, job) => sum + job.ids.length, 0)} of ${asked.length} lines...`);
  const found = {};
  const queue = jobs.filter((job) => !alone.has(job.name));
  const next = async () => { for (let job = queue.shift(); job; job = queue.shift()) Object.assign(found, await startPart(job.name, job.ids, folder, scratch)); };
  await Promise.all(Array.from({ length: AT_ONCE }, next));
  for (const job of jobs.filter((one) => alone.has(one.name))) Object.assign(found, await startPart(job.name, job.ids, folder, scratch));
  rmSync(scratch, { recursive: true, force: true });

  // ---- What came out
  const commit = git('rev-parse', '--short', 'HEAD') || 'no commit';
  const edited = git('status', '--porcelain', '--', 'Tools/prototype/core', 'Tools/prototype/web', 'Plugins', 'Data') ? ' with changes that aren\'t committed' : '';
  const minutes = Math.max(1, Math.round((Date.now() - started) / 60000));
  const measured = asked.filter((line) => verdictOf(found[line.id]));
  const pass = measured.filter((line) => found[line.id].pass), fail = measured.filter((line) => !found[line.id].pass);
  const open = asked.filter((line) => !verdictOf(found[line.id])), broke = open.filter((line) => found[line.id]?.broke);
  const changed = changes(asked, found);
  const after = lines.map((line) => ({ ...line, verdict: verdictOf(found[line.id]) ?? line.verdict }));
  const total = count(after), before = count(lines);
  const list = (title, some, text) => { if (some.length) console.log(`\n${title}\n${some.map((line) => `  ${line.id}  ${text(line)}`).join('\n')}`); };

  console.log(`The browser game's quality score, commit ${commit}${edited}, ${minutes} minutes`);
  console.log(`\n  Measured just now:  ${pass.length} pass, ${fail.length} fail, ${open.length} not measured (of ${asked.length} lines)`);
  console.log(`  The whole page:     ${total.Pass} of ${lines.length} pass, ${total.Fail} fail, ${total['Not measured']} never measured (it said ${before.Pass} pass before)`);
  if (open.length) console.log('  The whole page counts a line that wasn\'t measured just now as the page last had it.');
  if (changed.length) list('Changed since the page was last updated:', changed, (line) => `${line.from} -> ${line.to}. ${line.bar}. ${line.said}`);
  else console.log('\nNo line changed since the page was last updated.');
  list('Pass:', pass, (line) => `${line.bar}. ${found[line.id].said}`);
  list('Fail:', fail, (line) => `${line.bar}. ${found[line.id].said}`);
  list('Not measured (a person or a real phone has to say; the page\'s last word is in brackets):', open.filter((line) => !broke.includes(line)),
    (line) => `[${line.verdict}] ${line.bar}. ${found[line.id]?.said ?? `Not tried: ${BY_EYE[line.id]}.`}`);
  list('BROKEN MEASURES, which say nothing about the game:', broke, (line) => found[line.id].said);

  mkdirSync(dirname(OUT), { recursive: true });
  writeFileSync(OUT, `${JSON.stringify({ commit: commit + edited, at: new Date().toISOString(), measured: { pass: pass.length, fail: fail.length, notMeasured: open.length }, page: total, changed, lines: found }, null, 2)}\n`);
  if (chosen.write) {
    const day = new Date().toLocaleDateString('en-GB', { day: 'numeric', month: 'long', year: 'numeric', timeZone: 'UTC' });
    const time = new Date().toISOString().slice(11, 16);
    const when = `at ${time} UTC on ${day}, on commit \`${commit}\`${edited}`;
    // A look at a few lines is told after the last full run, and doesn't take its place.
    const run = wanted ? { again: `${measured.map((line) => line.id).join(', ')} ${when}.` } : { full: `${measured.length} lines ${when}. ${pass.length} passed and ${fail.length} failed.` };
    writeFileSync(PAGE, writePage(page, found, run));
    console.log('\nWritten into docs/browser/mobile-quality.md.');
  }
  process.exitCode = broke.length ? 1 : 0;
}

await main();
process.exit(); // a part's leftovers must not keep the command open
