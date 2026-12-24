// The game's own three fonts (web/fonts/ and the rules for them in web/kit.css): that every file is the
// one Tools/prototype/build/make-fonts.py made, that the page asks for each by the name its rule gives
// it, that the two the title shows are fetched at once, and that Ash's handwriting is on a bag and on
// the jar's label. No browser needed. On GitHub a font is only its place in Git LFS, a few lines that
// say which file belongs there, and those lines are checked instead.
//
// Usage: node fonts.test.mjs [web folder]

import { createHash } from 'node:crypto';
import { existsSync, readdirSync, readFileSync } from 'node:fs';
import { pathToFileURL } from 'node:url';
import { resolve } from 'node:path';

const folder = resolve(process.argv[2] || 'Tools/prototype/web');
const read = (name) => readFileSync(`${folder}/${name}`, 'utf8');
const check = (true_, what) => { if (!true_) throw new Error(what); };
const same = (got, wanted, what) => check(JSON.stringify(got) === JSON.stringify(wanted), `${what}\n      wanted ${JSON.stringify(wanted)}\n      got    ${JSON.stringify(got)}`);
const AGAIN = 'Run: python3 Tools/prototype/build/make-fonts.py';

const listed = JSON.parse(read('fonts/fonts.json'));
const fonts = Object.entries(listed.fonts);
const withTheTitle = fonts.filter(([, font]) => font.with_the_title).map(([name]) => name).sort();

// A file's size and fingerprint. For a Git LFS pointer, the ones it states.
function measure(name) {
  const data = readFileSync(`${folder}/${name}`);
  const pointer = data.length < 1024 && data.toString('latin1').match(/^version https:\/\/git-lfs\S*\noid sha256:([0-9a-f]{64})\nsize (\d+)\n/);
  return pointer ? { bytes: Number(pointer[2]), sha256: pointer[1], pointer: true } : { bytes: data.length, sha256: createHash('sha256').update(data).digest('hex'), start: data.subarray(0, 4).toString('latin1') };
}

// kit.css's @font-face rules, each as what it says.
function rules() {
  // A rule inside a comment is no rule.
  const css = read('kit.css').replace(/\/\*[^]*?\*\//g, '');
  return [...css.matchAll(/@font-face\s*\{([^}]*)\}/g)].map((rule) => Object.fromEntries([...rule[1].matchAll(/([a-z-]+)\s*:\s*([^;]+);/g)].map((part) => [part[1], part[2].trim()])));
}

// The first font a CSS variable names, and everything after it.
function stack(css, name) {
  const found = css.match(new RegExp(`${name}\\s*:\\s*([^;]+);`));
  check(found, `Nothing sets ${name}.`);
  const [first, ...rest] = found[1].split(',').map((part) => part.trim());
  return { first: first.replace(/^["']|["']$/g, ''), rest: rest.join(', ') };
}

const tags = (html, name) => [...html.matchAll(new RegExp(`<${name}\\b[^>]*>`, 'g'))].map((tag) => ({ at: tag.index, text: tag[0], ...Object.fromEntries([...tag[0].matchAll(/([\w-]+)(?:="([^"]*)")?/g)].slice(1).map((part) => [part[1], part[2] ?? true])) }));

const tests = {
  'every font and licence in the folder is the one the list describes': () => {
    const described = { ...listed.fonts, ...listed.licences };
    same(readdirSync(`${folder}/fonts`).sort(), [...Object.keys(described), 'fonts.json'].sort(), `web/fonts holds other files than fonts.json describes. ${AGAIN}`);
    for (const [name, entry] of Object.entries(described)) {
      const got = measure(`fonts/${name}`);
      check(got.bytes === entry.bytes && got.sha256 === entry.sha256, `fonts/${name} isn't the file fonts.json describes. ${AGAIN}`);
      if (name.endsWith('.woff2') && !got.pointer) check(got.start === 'wOF2', `fonts/${name} isn't a WOFF2 font.`);
    }
  },

  'kit.css has one rule for each font, which says what the list says': () => {
    const wanted = fonts.map(([name, font]) => ({
      'font-family': `"${font.family}"`, 'font-style': font.style, 'font-weight': font.weight, 'font-display': font.display,
      src: `url("fonts/${name}") format("woff2")`, 'unicode-range': font.letters,
    }));
    const by = (a, b) => (a.src < b.src ? -1 : 1);
    same(rules().sort(by), wanted.sort(by), `kit.css's rules and fonts.json disagree. ${AGAIN}`);
  },

  'two files of one font never hold the same letter': () => {
    // Or a browser would have to fetch both to draw it.
    const seen = new Map();
    for (const [name, font] of fonts) {
      for (const range of font.letters.split(', ')) {
        const [from, to = from] = range.slice(2).split('-').map((hex) => parseInt(hex, 16));
        for (let code = from; code <= to; code += 1) {
          const key = `${font.family}/${font.style}/${font.weight}/${code}`;
          check(!seen.has(key), `U+${code.toString(16).toUpperCase()} is in ${seen.get(key)} and in ${name}.`);
          seen.set(key, name);
        }
      }
    }
  },

  'the page asks for each font by the name its rule has': () => {
    const families = new Set(fonts.map(([, font]) => font.family));
    const style = read('style.css');
    const kit = read('kit.css');
    const asked = { '--ui': stack(style, '--ui'), '--mono': stack(style, '--mono'), '--hand': stack(kit, '--hand') };
    same([asked['--ui'].first, asked['--mono'].first, asked['--hand'].first], ['Inter', 'JetBrains Mono', 'Caveat Brush'], 'The three voices of the style guide (docs/look/visual-style.md, Fonts) are not what the page asks for first.');
    for (const [name, { first }] of Object.entries(asked)) check(families.has(first), `${name} asks for "${first}", and no rule in kit.css is called that.`);
    for (const family of families) check(Object.values(asked).some(({ first }) => first === family), `kit.css brings "${family}", and nothing asks for it.`);
    // "For any letter a font is missing, use Inter."
    check(asked['--hand'].rest === 'var(--ui)', `After the handwriting, --hand has to go on with var(--ui), and it goes on with: ${asked['--hand'].rest}`);
  },

  'index.html brings kit.css, and fetches the fonts the title shows at once': () => {
    const html = read('index.html');
    const links = tags(html, 'link');
    const sheets = links.filter((link) => link.rel === 'stylesheet');
    check(sheets.some((link) => link.href === 'kit.css'), 'index.html has no <link rel="stylesheet" href="kit.css">.');
    const early = links.filter((link) => link.rel === 'preload' && link.as === 'font');
    same(early.map((link) => link.href).sort(), withTheTitle.map((name) => `fonts/${name}`), 'index.html has to fetch at once the fonts that fonts.json says come with the title, and no others.');
    for (const link of early) {
      check(link.type === 'font/woff2', `${link.text} has to say type="font/woff2".`);
      // Without it a browser fetches the font a second time when the page uses it.
      check(link.crossorigin !== undefined, `${link.text} has to say crossorigin, or the font is fetched twice.`);
      check(link.at < Math.min(...sheets.map((sheet) => sheet.at)), `${link.text} has to stand before the stylesheets, so that it is asked for first.`);
    }
  },

  'the fonts that come with the title stay small': () => {
    const bytes = fonts.filter(([, font]) => font.with_the_title).reduce((sum, [, font]) => sum + font.bytes, 0);
    check(bytes <= 32 * 1024, `The fonts that come with the title weigh ${(bytes / 1024).toFixed(1)} KB, and 32 KB is the most. Every player waits for them before the title: put a new letter in a "more" file.`);
  },

  'the name on a bag is in Ash\'s hand, and its size and grade are not': async () => {
    const { bag } = await import(pathToFileURL(`${folder}/art.js`));
    for (const name of ['Maui Wowie', 'Northern Lights by the pound']) {
      const texts = [...bag(name, 'eighth', 1, 'A').matchAll(/<text\b([^>]*)>([^<]*)<\/text>/g)].map((text) => ({ attributes: text[1], words: text[2] }));
      const hand = texts.filter((text) => /font-family:\s*var\(--hand\)/.test(text.attributes));
      same(hand.map((text) => text.words).join(' '), name, 'The lines of a bag\'s label in handwriting should be the product\'s name.');
      // The handwriting has one weight. Asked for bold, a browser would smear it.
      for (const text of hand) check(!/font-weight/.test(text.attributes), `The handwritten line "${text.words}" asks for a weight.`);
      check(texts.length === hand.length + 2, 'The size and the grade should be the two lines that are not handwritten.');
    }
  },

  'the label off the jar is in Ash\'s hand': () => {
    const rule = read('bud.css').match(/\.jar-label\s*\{([^}]*)\}/);
    check(rule, 'bud.css has no .jar-label rule.');
    check(/font-family:\s*var\(--hand\);/.test(rule[1]), '.jar-label has to ask for var(--hand).');
    check(/font-weight:\s*400;/.test(rule[1]), '.jar-label has to ask for weight 400: the handwriting has no other.');
  },

  'nothing on the jar\'s label asks the handwriting for a bold or a slant it doesn\'t have': () => {
    // A browser draws these tags bolder or slanted by itself, and fakes it where the font has one weight: smeared.
    const BOLDER = ['b', 'strong'];
    const SLANTED = ['em', 'i', 'cite'];
    const written = read('bud.js').match(/export function labelTape\([^]*?\n\}/);
    check(written, 'bud.js has no labelTape() any more: where is the label off a jar written?');
    const used = [...new Set([...written[0].matchAll(/<([a-z][a-z0-9]*)\b/g)].map((tag) => tag[1]))];
    check(used.includes('b'), `labelTape() writes ${used.join(', ')}: this test expects the name in <b>, so look at it again.`);
    const css = read('bud.css').replace(/\/\*[^]*?\*\//g, '');
    const said = (tag) => css.match(new RegExp(`\\.jar-label ${tag}\\s*\\{([^}]*)\\}`))?.[1] ?? '';
    for (const tag of used.filter((one) => BOLDER.includes(one))) check(/font-weight:\s*400;/.test(said(tag)), `labelTape() writes <${tag}> on the label, and bud.css has no ".jar-label ${tag}" rule that sets font-weight back to 400. The name would be drawn in a faked bold.`);
    for (const tag of used.filter((one) => SLANTED.includes(one))) check(/font-style:\s*normal;/.test(said(tag)), `labelTape() writes <${tag}> on the label, and bud.css has no ".jar-label ${tag}" rule that sets font-style back to normal.`);
  },

  'no screen names a font of its own': () => {
    // A font named anywhere else is one the phone has to have, so every word goes through the kit's three names.
    // friends.html is a page of its own, without the kit; preview.html is the drawings' test page, left out of the game.
    const files = readdirSync(folder, { recursive: true }).map(String)
      .filter((name) => /\.(js|css|html)$/.test(name) && !/^(fonts|friends)\/|^friends\.html$|preview\.html$/.test(name));
    check(files.includes('caller.css') && files.includes('closeups/jars.js'), `The page's files were not found in ${folder}.`);
    const own = [];
    for (const name of files) {
      const text = read(name).replace(/\/\*[\s\S]*?\*\//g, '').replace(/@font-face\s*\{[^}]*\}/g, '');
      for (const [said, asked] of text.matchAll(/(?<![-\w])font(?:-family)?\s*[:=](?!=)\s*([^;}<>\n]*)/g)) {
        if (!/var\(--(ui|mono|hand)\b|^inherit\b/.test(asked)) own.push(`${name}: ${said.slice(0, 80)}`);
      }
    }
    same(own, [], 'Write these with var(--ui), var(--mono) or var(--hand), the names of the three fonts the game brings.');
  },
  'each licence sits beside its font, and About names the three': () => {
    for (const name of Object.keys(listed.licences)) {
      const words = read(`fonts/${name}`);
      check(/SIL OPEN FONT LICENSE Version 1\.1/.test(words) && /^Copyright /m.test(words), `fonts/${name} isn't the SIL Open Font License with its copyright line.`);
      check(fonts.some(([font]) => font.startsWith(name.replace('-license.txt', ''))), `fonts/${name} has no font beside it.`);
    }
    for (const [font] of fonts) check(Object.keys(listed.licences).some((name) => font.startsWith(name.replace('-license.txt', ''))), `fonts/${font} has no licence beside it.`);
    const about = read('about.js');
    for (const said of ['Inter', 'JetBrains Mono', 'Caveat Brush', 'SIL Open Font License']) check(about.includes(said), `About's credits don't say "${said}".`);
    check(existsSync(`${folder}/fonts/fonts.json`), 'fonts.json is missing.');
  },
};

let failed = 0;
for (const [name, play] of Object.entries(tests)) {
  try {
    await play();
    console.log(`  ✓ ${name}`);
  } catch (error) {
    failed += 1;
    console.log(`  ✗ ${name}\n      ${error.message}`);
  }
}
process.exit(failed ? 1 : 0);
