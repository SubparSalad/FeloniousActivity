// The bed as you see it: the wall, the window and the mattress as one rendered picture for each time
// of day, and the little that moves across the street and in the room. bed.js still decides what can
// be tapped and what a tap does; this only shows it. Until a picture has arrived, and on a phone
// that can't show one, bed.js goes on drawing the bed the old way, so the game never waits for this.
//
// Each hour is a layer of its own, and a new hour's layer fades in over the old one, as on the table.
// Over the layers lie two things that move, and bed.css moves them: a television's blue light in a
// window across the street, at dusk and at night, and a passing car's headlights on the wall, at
// night. What is where comes from pictures/bed-room.js.

import room from './pictures/bed-room.js';
import { PICTURES, calm, make, openStage, sharedStyles } from './stage.js';

export const ROOM = room;
const HOURS = { day: 'day', orange: 'dusk', dark: 'night' }; // the view's word for the window, and the pictures'
export const hourOf = (window) => HOURS[window] || 'night';

const DUSK_MS = 2600;  // how long one time of day takes to become the next (bed.css has the same number)
const RETRY_MS = 5000; // a picture that didn't come is asked for again after this, then after longer

const SWEEP = [48, 110]; // how wide and high the headlights' patch is

// Where the things that move stand, as [left, top, wide, high] in scene units. The television fills
// its window. The headlights come onto the wall right of our own window and climb it as the car
// passes: that wall is in view on every screen, and the goal strip doesn't cover it.
export function lifeAt({ glass, tv }) {
  const [left, top, wide] = glass;
  return { tv, sweep: [left + wide + 12, top + 24, ...SWEEP] };
}

// ---- Fetching

async function roomPicture(hour) {
  const image = new Image();
  image.src = PICTURES + room.hours[hour];
  await image.decode();
  return image;
}

// Without bed.css the things that move would lie on the wall as nothing, and the old hour's picture
// would never fade, so this waits for it.
const ownStyles = () => new Promise((resolve, reject) => {
  const link = document.createElement('link');
  link.rel = 'stylesheet';
  link.href = new URL('./bed.css', import.meta.url).href;
  link.onload = () => resolve();
  link.onerror = () => { link.remove(); reject(new Error("bed.css didn't load")); };
  document.head.appendChild(link);
});

// `stage` is the bed's own record of its pictures, which bed.js made with nothing in it:
// { node, ready, update(ui), whenReady() }. This fills it in. `ready` turns true when what it was
// told to show is on the screen, and whenReady() is called for that.
export async function createBedStage(stage) {
  const { node } = stage;
  try {
    await Promise.all([sharedStyles, ownStyles()]);
    const built = build(node);
    const loaded = new Map(); // hour -> its picture, on its way or here
    const picture = (hour) => {
      if (!loaded.has(hour)) {
        const one = roomPicture(hour);
        loaded.set(hour, one);
        one.catch(() => loaded.delete(hour)); // try again the next time it is wanted
      }
      return loaded.get(hour);
    };
    // The other hours come after the one on the screen, one at a time, so that dusk finds its picture there.
    const rest = async (first) => {
      for (const hour of Object.keys(room.hours)) if (hour !== first) await picture(hour).catch(() => {});
    };
    let wanted = '';
    let wait = RETRY_MS;
    const want = (hour) => {
      wanted = hour;
      picture(hour).then((got) => {
        // The first picture to come goes up even if the hour has moved on: the hour wanted now follows it.
        if (wanted !== hour && built.hung()) return;
        wait = RETRY_MS;
        const first = !built.hung();
        built.hang(got, hour, !first && !calm() && !node.classList.contains('away'));
        if (!first) return;
        openStage(node);
        requestAnimationFrame(() => requestAnimationFrame(() => { stage.ready = true; stage.whenReady(); }));
        rest(hour);
      }).catch(() => {
        // A dropped line: what is up stays (the drawing, or the last hour's picture), and this hour
        // is asked for again in a while, the next time the bed is drawn after that.
        if (wanted !== hour) return;
        setTimeout(() => { if (wanted === hour) wanted = ''; }, wait);
        wait = Math.min(wait * 2, RETRY_MS * 12);
      });
    };
    stage.update = (ui) => {
      const hour = hourOf(ui.view.clock.window);
      if (hour !== wanted) want(hour);
    };
    stage.whenReady();
  } catch (error) {
    node.remove(); // a phone too old for this: the drawing stays
  }
}

// ---- The stage

const place = (node, [left, top, wide, high]) => {
  node.style.cssText = `left:${left}px;top:${top}px;width:${wide}px;height:${high}px;`;
  return node;
};

function build(node) {
  // Over every hour's layer: the television across the street, and the headlights on our wall. The
  // box around each says how bright the hour lets it be; what is inside it moves.
  const at = lifeAt(room);
  const tv = place(make('div', 'bd-tv', node), at.tv);
  make('i', 'bd-flicker', tv);
  const sweep = make('i', 'bd-sweep', place(make('div', 'bd-road', node), at.sweep));
  make('i', 'bd-pane', sweep);
  make('i', 'bd-pane', sweep);
  const layers = [];

  return {
    hung: () => layers.length > 0,

    // A new hour, over the one that is up: at once, or slowly.
    hang(picture, hour, slowly) {
      const layer = make('div', 'bd-layer');
      const back = picture.cloneNode();
      back.alt = '';
      back.decoding = 'sync';
      back.className = 'bd-room';
      place(back, room.view);
      layer.appendChild(back);
      node.insertBefore(layer, tv);
      node.dataset.hour = hour;
      layers.push(layer);
      // When it has covered the layers under it, they go.
      const clear = () => { for (const old of layers.splice(0, Math.max(0, layers.indexOf(layer)))) old.remove(); };
      if (slowly && layer.animate) layer.animate([{ opacity: 0 }, { opacity: 1 }], { duration: DUSK_MS, easing: 'linear' }).onfinish = clear;
      else clear();
    },
  };
}
