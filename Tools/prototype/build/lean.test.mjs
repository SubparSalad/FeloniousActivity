// The build takes the comments out of the page's scripts and styles (lean.mjs), so a phone downloads less.
// This checks that nothing but comments goes, and that the built page given as the first argument has none left.
import { readdirSync, readFileSync } from 'node:fs';
import { resolve } from 'node:path';
import { EMSCRIPTEN_MADE, commentsIn, leanPage, leanScript, leanStyle } from './lean.mjs';

const folder = resolve(process.argv[2] || 'Saved/Prototype/web');
const check = (true_, what) => { if (!true_) throw new Error(what); };
const same = (got, wanted) => check(got === wanted, `\n      wanted ${JSON.stringify(wanted)}\n      got    ${JSON.stringify(got)}`);

const tests = {
  'comments go and every line stays where it was': () => {
    same(leanScript('// The top\nconst a = 1; // one\n/* two\n   lines */\nexport const b = a;\n'), '\nconst a = 1;\n\n\nexport const b = a;\n');
  },
  'what only looks like a comment stays': () => {
    const code = "const url = 'https://x.test/*y*/'; const t = `// ${url} /* no */`; const r = /\\/\\*.*\\/\\//g;\n";
    same(leanScript(code), code);
  },
  'a comment between two words leaves a space between them': () => {
    same(leanScript('function f(x) { return/* why */x; }\n'), 'function f(x) { return x; }\n');
  },
  'a comment inside a piece of text put together goes': () => {
    same(leanScript('const s = `a ${b /* the second */} c`;\n'), 'const s = `a ${b } c`;\n');
  },
  'a licence stays': () => {
    const code = '/* @license Copyright Somebody, MIT */\nexport const a = 1;\n';
    same(leanScript(code), code);
  },
  'a style loses its comments and keeps its strings and lines': () => {
    same(leanStyle('/* a note\n  on two lines */\n.a::after { content: "/* kept */"; } /* one */\n'), '\n\n.a::after { content: "/* kept */"; }\n');
  },
  'a style comment holding two selectors together stays': () => {
    same(leanStyle('.a/**/.b { color: red }\n'), '.a/**/.b { color: red }\n');
  },
  'a page loses its comments and keeps its lines': () => {
    same(leanPage('<!-- what this\n  is -->\n<p>a</p> <!-- b -->\n'), '\n\n<p>a</p> \n');
  },
  'the built page carries no comments': () => {
    const files = readdirSync(folder, { recursive: true }).map(String)
      .filter((name) => /\.(js|mjs|css|html)$/.test(name) && !EMSCRIPTEN_MADE.includes(name));
    check(files.includes('main.js') && files.includes('style.css') && files.includes('index.html'), `The page's files were not found in ${folder}.`);
    const left = files.filter((name) => commentsIn(name, readFileSync(`${folder}/${name}`, 'utf8')));
    check(!left.length, `Comments are still in: ${left.slice(0, 8).join(', ')}. Tools/build-prototype.sh runs build/lean.mjs to take them out.`);
  },
};

let failed = 0;
for (const [name, play] of Object.entries(tests)) {
  try { play(); console.log(`  ✓ ${name}`); } catch (error) { failed++; console.log(`  ✗ ${name}\n      ${error.message}`); }
}
process.exit(failed ? 1 : 0);
