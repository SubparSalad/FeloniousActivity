// The stage: where a scene's rendered pictures stand, under its drawing.
//
// A scene (closet.js) still owns an SVG, but only for what you tap and the words on it. What you
// look at is here: a box of 360 by 580 scene units that room.js stretches to the screen in one
// piece. One unit is one CSS pixel inside it, so a picture is placed by the same numbers as the
// drawing was. Everything that moves in it moves by `transform` or `opacity` alone: the phone's
// compositor can do those without running any script, which is what keeps a resting room cheap.
// The styles every stage shares are in stage.css; each scene has a stylesheet of its own.
//
// None of this is fetched before the first touch (closet.js says why): the title screen needs no
// pictures, and the game has to start fast on a slow phone.

// Fetches a stylesheet of the stages, and resolves when the page has it (or can't get it).
export function styles(file) {
  return new Promise((resolve) => {
    const link = document.createElement('link');
    link.rel = 'stylesheet';
    link.href = new URL(`./${file}`, import.meta.url).href;
    link.onload = link.onerror = () => resolve();
    document.head.appendChild(link);
  });
}
export const sharedStyles = styles('stage.css');

// Where the pictures are: the folder beside this file.
export const PICTURES = new URL('./pictures/', import.meta.url).href;

export function make(kind, className, parent) {
  const node = document.createElement(kind);
  if (className) node.className = className;
  if (parent) parent.appendChild(node);
  return node;
}

// A sheet is one picture with many things on it and the list pack.py wrote of them.
export function loadSheet(sheet) {
  return new Promise((resolve, reject) => {
    const image = new Image();
    image.decoding = 'async';
    image.onload = () => resolve({ ...sheet, image, url: image.src });
    image.onerror = () => reject(new Error(`The picture ${sheet.file} didn't load`));
    image.src = PICTURES + sheet.file;
  });
}

// One thing off a sheet, as a box that shows just that part of the picture. It stands where it
// stood when it was rendered, less `from`: give the point the box should count as its own corner.
export function sprite(sheet, name, parent, from = [0, 0]) {
  const part = sheet.parts[name];
  const node = make('div', 'sprite', parent);
  const per = part.per;
  node.style.cssText = `left:${(part.stands[0] - from[0]).toFixed(2)}px;top:${(part.stands[1] - from[1]).toFixed(2)}px;`
    + `width:${(part.size[0] / per).toFixed(2)}px;height:${(part.size[1] / per).toFixed(2)}px;`
    + `background-image:url("${sheet.url}");background-size:${(sheet.size[0] / per).toFixed(2)}px ${(sheet.size[1] / per).toFixed(2)}px;`
    + `background-position:${(-part.at[0] / per).toFixed(2)}px ${(-part.at[1] / per).toFixed(2)}px;`;
  return node;
}

// A canvas sized and placed in scene units. `box` is [left, top, wide, high] in units, `per` its pixels to a unit.
export function wall(parent, className, box, per) {
  const node = make('canvas', className, parent);
  node.width = Math.round(box[2] * per);
  node.height = Math.round(box[3] * per);
  node.style.cssText = `left:${box[0]}px;top:${box[1]}px;width:${box[2]}px;height:${box[3]}px;`;
  return node;
}

// A still picture, cut out of a canvas now and then and shown the cheapest way the phone has.
// A canvas you draw on has to be handed to the screen afresh for every frame the page makes, and
// that was measured at a quarter of a slow phone's time for one wall. A picture that is handed
// over once costs nothing after that. take(from, x, y, wide, high) cuts the piece; it must be the
// size of the box in pixels.
export function still(parent, className, box, per) {
  const node = wall(parent, className, box, per);
  const handed = typeof createImageBitmap === 'function' && typeof ImageBitmapRenderingContext === 'function';
  const pen = node.getContext(handed ? 'bitmaprenderer' : '2d');
  let turn = 0;
  return {
    node,
    take(from, x, y, wide, high) {
      if (!handed) {
        pen.clearRect(0, 0, node.width, node.height);
        pen.drawImage(from, x, y, wide, high, 0, 0, node.width, node.height);
        return;
      }
      turn += 1;
      const mine = turn;
      // The cut is made at once; the picture arrives a moment later. A newer cut wins over an older one.
      createImageBitmap(from, x, y, wide, high).then((bitmap) => { if (mine === turn) pen.transferFromImageBitmap(bitmap); else bitmap.close(); }, () => {});
    },
  };
}

// A stage that isn't on the screen stops its loops: the three rooms you aren't looking at cost nothing.
const watcher = typeof IntersectionObserver === 'function'
  ? new IntersectionObserver((seen) => { for (const one of seen) one.target.classList.toggle('away', !one.isIntersecting); }, { threshold: 0.01 })
  : null;

// Takes a scene's stage in hand. The scene made the box itself (closet.js), empty and hidden, long
// before any of this was fetched; now it can be shown.
export function openStage(node) {
  node.hidden = false;
  if (watcher) watcher.observe(node);
}

// Runs `step(share)` once a frame while `share` goes from 0 to 1 over `ms`, and returns a way to stop it.
// For the few things that can't be left to CSS: the light in a room while a door swings open.
export function over(ms, step, done) {
  const start = performance.now();
  let frame = 0;
  const tick = (now) => {
    const share = ms > 0 ? Math.min(1, (now - start) / ms) : 1;
    step(share);
    if (share < 1) frame = requestAnimationFrame(tick);
    else if (done) done();
  };
  frame = requestAnimationFrame(tick);
  return () => cancelAnimationFrame(frame);
}

export const calm = () => document.documentElement.classList.contains('calm')
  || (typeof matchMedia === 'function' && matchMedia('(prefers-reduced-motion: reduce)').matches);
