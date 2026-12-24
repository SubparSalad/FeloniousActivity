// Takes the comments out of the built page's scripts and styles, so a phone downloads less before the game
// starts. Nothing is renamed and no line moves, so an error on somebody's phone still names the line of the
// source. A script whose words would read differently afterwards stops the build.
//
//   node Tools/prototype/build/lean.mjs <built folder>     (Tools/build-prototype.sh runs it)
import { readdirSync, readFileSync, writeFileSync } from 'node:fs';
import { createRequire } from 'node:module';
import { homedir } from 'node:os';
import { join, resolve } from 'node:path';
import { pathToFileURL } from 'node:url';

// The parser that comes with the compiler, so the build needs nothing more installed.
const emsdk = process.env.EMSDK_ROOT || process.env.EMSDK || join(homedir(), 'emsdk');
const acorn = createRequire(join(emsdk, 'upstream/emscripten/package.json'))('acorn');

// Emscripten writes these small already, without comments worth taking out.
export const EMSCRIPTEN_MADE = ['sim.mjs', 'sim-js.mjs', 'report.mjs', 'report-js.mjs'];
const KEEP = /@license|@preserve|copyright/i; // what a licence asks to travel with the code
const breaks = (text) => '\n'.repeat(text.split('\n').length - 1);

/** Every word of a script, with whether a new line came before it: the two things that decide what it does. */
function words(code, comments) {
  const out = [];
  let end = 0;
  acorn.parse(code, {
    ecmaVersion: 'latest',
    sourceType: 'module',
    onComment: (block, text, from, to) => comments?.push({ from, to, text }),
    onToken: (token) => {
      out.push(`${code.slice(end, token.start).includes('\n') ? '\n' : ''}${token.type.label} ${token.value?.pattern ?? token.value} ${token.value?.flags ?? ''}`);
      end = token.end;
    },
  });
  return out;
}

export function leanScript(code) {
  const comments = [];
  const before = words(code, comments);
  let out = '';
  let at = 0;
  for (const { from, to, text } of comments) {
    if (KEEP.test(text)) continue;
    let head = code.slice(at, from);
    const next = code[to] ?? '\n';
    let gap = breaks(code.slice(from, to));
    if (gap || next === '\n') head = head.replace(/[ \t]+$/, '');
    else if (!/\s$/.test(head || '\n') && !/\s/.test(next)) gap = ' ';
    out += head + gap;
    at = to;
  }
  out += code.slice(at);
  const after = words(out);
  const differs = before.findIndex((word, index) => word !== after[index]);
  if (differs >= 0 || after.length !== before.length) throw new Error(`Without its comments the script reads differently, near word ${differs}: ${before[differs]}`);
  return out;
}

export function leanStyle(css) {
  return css.replace(/("(?:\\.|[^"\\\n])*"|'(?:\\.|[^'\\\n])*')|\/\*[\s\S]*?\*\//g, (found, string, at) => {
    if (string || KEEP.test(found)) return found;
    if (found.includes('\n')) return breaks(found);
    // A comment with no space on either side holds two things apart, or together. Left as it is.
    return /\s/.test(css[at - 1] ?? '\n') || /\s/.test(css[at + found.length] ?? '\n') ? '' : found;
  }).replace(/[ \t]+$/gm, '');
}

export function leanPage(html) {
  return html.replace(/<!--[\s\S]*?-->/g, (found) => (KEEP.test(found) ? found : breaks(found)));
}

function leanerFor(name) {
  if (EMSCRIPTEN_MADE.includes(name)) return null;
  if (/\.m?js$/.test(name)) return leanScript;
  if (name.endsWith('.css')) return leanStyle;
  if (name.endsWith('.html')) return leanPage;
  return null;
}

/** True when a file of the built page still has comments that the build takes out. */
export function commentsIn(name, text) {
  const lean = leanerFor(name);
  return Boolean(lean) && lean(text) !== text;
}

if (process.argv[1] && import.meta.url === pathToFileURL(resolve(process.argv[1])).href) {
  const folder = resolve(process.argv[2]);
  let files = 0;
  let saved = 0;
  for (const name of readdirSync(folder, { recursive: true }).map(String)) {
    const lean = leanerFor(name);
    if (!lean) continue;
    const path = join(folder, name);
    const text = readFileSync(path, 'utf8');
    let out;
    try {
      out = lean(text);
    } catch (error) {
      console.error(`${name}: ${error.message}`);
      process.exit(1);
    }
    if (out === text) continue;
    writeFileSync(path, out);
    files++;
    saved += Buffer.byteLength(text) - Buffer.byteLength(out);
  }
  console.log(`Took the comments out of ${files} files of the page: ${Math.round(saved / 1024)} KB less before zipping.`);
}
