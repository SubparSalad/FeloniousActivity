// The browser half of Tools/draw-screens.py: opens the page it made, and measures every screen on it.
//   node Tools/draw-screens.js page.html [folder for pictures] [start of their names]
const { chromium } = require('playwright');
const { pathToFileURL } = require('url');

// Unreal draws 1080 lines at any size (docs/guides/demo-screens/README.md), so a Steam Deck's 1280 x 800 is 1728 wide.
const SHAPES = { '1080p': 1920, 'Deck': 1728 };

// Runs inside the page. Gives [what is wrong, with which piece, by how many pixels, its words].
function measure(name) {
  const screen = document.getElementById('screen');
  screen.innerHTML = SCREENS[name];
  const wrong = [];
  const words = element => {
    const range = document.createRange();
    range.selectNodeContents(element);
    return range.getBoundingClientRect();
  };
  const texts = [...screen.querySelectorAll('.t')].map(element => ({ element, box: words(element) })).filter(text => text.box.width);
  const say = (problem, element, by) => wrong.push([problem, element.dataset.n, Math.round(by), element.textContent.slice(0, 80)]);

  // Words against every box around them. Words in a scroll box may go below its edge, but not past its side.
  for (const { element, box } of texts) {
    let scrolls = false, worst = 0, problem = '';
    for (let around = element.parentElement; around; around = around === screen ? null : around.parentElement) {
      const isScroll = around.classList.contains('scroll');
      if (!isScroll && around !== screen && !around.matches('.box, .btn')) continue;
      const edge = around.getBoundingClientRect();
      const inner = Math.min(parseFloat(getComputedStyle(around).paddingRight) || 0, 4);
      const wide = Math.max(box.right - edge.right + inner, edge.left - box.left);
      const tall = isScroll || scrolls ? 0 : Math.max(box.bottom - edge.bottom, edge.top - box.top);
      const where = around === screen ? 'the screen' : around.dataset.n;
      if (wide > 1.5 && wide > worst) { worst = wide; problem = `wider than ${where}`; }
      if (tall > 6 && tall > worst) { worst = tall; problem = `taller than ${where}`; }
      scrolls = scrolls || isScroll;
    }
    if (worst) say(problem, element, worst);
  }

  const asks = screen.querySelector('[data-n$="/Confirm"], [data-n$="/KeepSettings"]');   // a question covers what's under it
  const overlap = (a, b) => [Math.min(a.right, b.right) - Math.max(a.left, b.left), Math.min(a.bottom, b.bottom) - Math.max(a.top, b.top)];
  const seen = text => {      // the part of the words that a scroll box doesn't cut off
    const scroll = text.element.closest('.scroll');
    if (!scroll) return text.box;
    const edge = scroll.getBoundingClientRect();
    return { left: text.box.left, right: text.box.right, top: Math.max(text.box.top, edge.top), bottom: Math.min(text.box.bottom, edge.bottom) };
  };
  if (!asks) {
    // Words on words.
    texts.forEach((one, i) => texts.slice(i + 1).forEach(other => {
      const [wide, tall] = overlap(seen(one), seen(other));
      if (wide > 4 && tall > 8) say(`on top of ${other.element.dataset.n}`, one.element, wide);
    }));
    // Panels on panels, and panels off the screen: everything placed straight on a canvas, but not what fills it.
    const whole = screen.getBoundingClientRect();
    const panels = [...screen.querySelectorAll('.canvas > *')].filter(panel => panel.querySelector('.t'))
      .map(element => ({ element, box: element.getBoundingClientRect() })).filter(({ box }) => box.width && box.height < whole.height - 1);
    panels.forEach((one, i) => {
      const off = Math.max(one.box.right - whole.right, whole.left - one.box.left, one.box.bottom - whole.bottom, whole.top - one.box.top);
      if (off > 1.5) say('runs off the screen', one.element, off);
      panels.slice(i + 1).forEach(other => {
        const [wide, tall] = overlap(one.box, other.box);
        if (wide > 1.5 && tall > 1.5) say(`covers ${other.element.dataset.n}`, one.element, tall);
      });
    });
  }
  return wrong;
}

(async () => {
  const [page, folder, start] = process.argv.slice(2);
  const browser = await chromium.launch();
  const found = new Map();
  let count = 0;
  for (const [shape, width] of Object.entries(SHAPES)) {
    const tab = await browser.newPage({ viewport: { width, height: 1080 } });
    await tab.goto(pathToFileURL(page).href);
    await tab.evaluate(async () => { await Promise.all([...document.fonts].map(font => font.load())); });
    for (const name of await tab.evaluate(() => Object.keys(SCREENS))) {
      count++;
      for (const [problem, piece, by, text] of await tab.evaluate(measure, name)) {
        const key = `${name}: ${piece} is ${problem}`.replace(' is runs', ' runs').replace(' is covers', ' covers');
        if (!found.has(key)) found.set(key, { text, by: [] });
        found.get(key).by.push(`${by} pixels on ${shape}`);
      }
      if (folder) await tab.screenshot({ path: `${folder}/${start}-${name}-${shape}.jpg`, type: 'jpeg', quality: 80 });
    }
  }
  await browser.close();
  for (const [key, { text, by }] of found) console.log(`  ✗ ${key}, by ${by.join(' and ')}: "${text}"`);
  if (found.size) console.log(`\n${found.size} thing(s) don't fit.`);
  else console.log(`  ✓ Screens: everything fits, in ${count} drawings.`);
  process.exitCode = found.size ? 1 : 0;
})();
