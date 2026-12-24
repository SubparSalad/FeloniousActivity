// The picture behind the title screen. cards.js fetches this with import() after the title has
// drawn itself, so the title never waits for it, and title.css has how it looks and moves. It goes
// behind the screen, not in it: the screen draws its inside again at every change. If a file
// doesn't arrive, the title stays as it was.
//
// It comes in two steps, because the game's start may weigh 450 KB and has to stay quick. This file,
// title.css and one small, soft picture are asked for right after the title, so they count in the
// start (budget.mjs counts what the page asks for until it has been quiet for a second): keep them
// small. The sharp picture and the lights are asked for once the start is over, and fade in.
// The pictures are in title/, not in pictures/: that folder is for the rendered places, which
// wait for the first touch (build/first-touch.mjs), and a title can't wait for a touch.

// The picture's shape: the frame keeps it and covers the screen, like object-fit: cover.
const WIDE = 400;
const HIGH = 868;

const PLATE = new URL('./title/room.webp', import.meta.url).href;              // small and soft: in the start
const SHARP = new URL('./title/room-sharp.webp', import.meta.url).href;        // after the start
const LIGHTS = new URL('./title/lights.webp', import.meta.url).href;           // after the start
// The start is over when the page has fetched nothing for this long. budget.mjs calls it over
// after 1000: title.test.mjs keeps this at twice that, so that a slow phone can't mix the two up.
const QUIET_MS = 2000;
const LATEST_MS = 12000;
const SHEET = new URL('./title.css', import.meta.url).href;

// Dust in the lamp's light, left of the gap it comes through. Each: where (percent of the picture,
// across and down), how big (px), how far it drifts (px, across and down), and in seconds how long
// the drift takes, how long one twinkle takes, and how far into both it starts.
const MOTES = [
  [74, 30, 2, -26, 30, 13, 2.6, 1], [66, 35, 3, 20, 40, 16, 3.4, 7], [77, 40, 2, -38, -18, 11, 2.2, 3],
  [70, 45, 2, -16, 32, 9, 3.8, 5], [59, 49, 3, 34, 24, 15, 2.9, 11], [75, 52, 2, -32, -26, 12, 2.0, 2],
  [64, 55, 2, 40, 20, 14, 3.1, 8], [84, 47, 3, -24, 38, 10, 4.0, 4], [69, 60, 2, 28, -32, 16, 2.4, 13],
  [56, 63, 2, 44, -24, 13, 3.6, 6],
];

const mote = ([x, y, size, dx, dy, drift, blink, wait]) => `<i class="title-mote" style="left:${x}%;top:${y}%;--dx:${dx}px;--dy:${dy}px;--drift:${drift}s;--blink:${blink}s;--wait:-${wait}s"><b class="title-speck" style="width:${size}px;height:${size}px"></b></i>`;

function build() {
  const art = document.createElement('div');
  art.className = 'title-art';
  art.setAttribute('aria-hidden', 'true');
  art.innerHTML = `<div class="title-frame"><img class="title-plate" alt=""><img class="title-plate title-sharp" alt="">
    <div class="title-light title-lamp"></div><div class="title-bloom"></div>
    <div class="title-light title-red"></div><div class="title-light title-blue"></div>
    <div class="title-motes">${MOTES.map(mote).join('')}</div></div>
    <div class="title-grain"></div><div class="title-shade"></div>`;
  return art;
}

function stylesheet() {
  return new Promise((done, fail) => {
    const link = document.createElement('link');
    link.rel = 'stylesheet';
    link.href = SHEET;
    link.onload = done;
    link.onerror = () => { link.remove(); fail(new Error(`no ${SHEET}`)); };
    document.head.appendChild(link);
  });
}

// Makes the frame cover the art's box, centered. A hidden box measures nothing and is left alone.
function cover(art, frame) {
  const { clientWidth: width, clientHeight: height } = art;
  if (!width || !height) return;
  const scale = Math.max(width / WIDE, height / HIGH);
  Object.assign(frame.style, {
    width: `${WIDE * scale}px`, height: `${HIGH * scale}px`,
    left: `${(width - WIDE * scale) / 2}px`, top: `${(height - HIGH * scale) / 2}px`,
  });
}

// Runs `then` once the page has fetched nothing for QUIET_MS: every file that arrives starts the
// wait again. Where the browser can't say what arrives, it is a plain wait. A page that never
// stops fetching gets it after LATEST_MS all the same.
function whenQuiet(then) {
  let watch = null;
  let over = false;
  let timer = 0;
  const done = () => {
    if (over) return;
    over = true;
    if (watch) watch.disconnect();
    clearTimeout(timer);
    then();
  };
  const again = () => { clearTimeout(timer); timer = setTimeout(done, QUIET_MS); };
  again();
  setTimeout(done, LATEST_MS);
  try {
    watch = new PerformanceObserver(again);
    watch.observe({ type: 'resource' });
  } catch { watch = null; }
}

// `screen` is the title screen's own element. Asked for once: the art stays in the page, and
// title.css shows it only while the title is up.
export async function hangTitleArt(screen) {
  const art = build();
  const [plate, sharp] = art.querySelectorAll('.title-plate');
  plate.src = PLATE;
  await Promise.all([stylesheet(), plate.decode()]);

  const full = document.getElementById('full');
  full.insertBefore(art, full.firstChild);
  const frame = art.querySelector('.title-frame');
  cover(art, frame);
  // The second step: the sharp picture over the soft one, and the lights. Not while another screen
  // is up (its own files come first): then it waits for the title to show again.
  let quiet = false;
  let asked = false;
  const sharpen = () => {
    if (asked || !quiet || !art.clientWidth) return;
    asked = true;
    sharp.src = SHARP;
    sharp.decode().then(() => art.classList.add('title-crisp'), () => {});
    const lights = new Image();
    lights.src = LIGHTS;
    lights.decode().then(() => art.classList.add('title-lit'), () => {});
  };
  new ResizeObserver(() => { cover(art, frame); sharpen(); }).observe(art);
  screen.classList.add('title-over');
  // Two frames, so the page has seen it at nothing before it fades in.
  requestAnimationFrame(() => requestAnimationFrame(() => art.classList.add('title-in')));
  whenQuiet(() => { quiet = true; sharpen(); });
}
