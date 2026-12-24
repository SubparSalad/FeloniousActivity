// Small rewards the page adds on top of what happened: cash that flies up to the
// goal strip, and the number that counts up to meet it (docs/browser/mobile-game.md, step 2).
//
// Nothing here is a rule and nothing here waits for a touch. Every effect is drawn
// over the room, lets every tap through, and steps aside for the next one: a player
// in a hurry loses no time to it. With camera movement on Reduced nothing flies.

// Where a count from one sum to another stands, with part running from 0 to 1.
// It starts fast and settles, never runs backwards and ends on the exact sum.
// Big sums step in whole dollars, so the last digits don't flicker.
export function countAt(from, to, part) {
  if (part >= 1 || from === to) return to;
  if (part <= 0) return from;
  const eased = 1 - (1 - part) ** 3;
  const raw = from + (to - from) * eased;
  const step = Math.abs(to - from) >= 300 ? 100 : 1;
  const stepped = Math.round(raw / step) * step;
  return to > from ? Math.min(to, Math.max(from, stepped)) : Math.max(to, Math.min(from, stepped));
}

// When the notes leave the jar, how long each is in the air, and how far apart they go.
export const CASH = { leaveMs: 300, flyMs: 420, apartMs: 70, notes: 4, countMs: 500 };
// The first note lands here, and the count starts.
export const CASH_LANDS_MS = CASH.leaveMs + CASH.flyMs;

const middle = (box) => ({ x: box.left + box.width / 2, y: box.top + box.height / 2 });
const onScreen = (box) => box.width > 0 && box.height > 0 && box.right > 0 && box.bottom > 0
  && box.left < window.innerWidth && box.top < window.innerHeight;

// What answers every touch (motion.js) is fetched at the first one: the title screen can do without.
function fetchMotion() {
  const touches = ['pointerdown', 'keydown'];
  const fetchIt = () => {
    for (const kind of touches) removeEventListener(kind, fetchIt, true);
    // If it can't be had (no signal), the game works as ever and only answers less.
    import('./motion.js').then((made) => made.startMotion()).catch(() => {});
  };
  for (const kind of touches) addEventListener(kind, fetchIt, true);
}

export function createJuice() {
  let layer = null;
  let timer = 0;
  fetchMotion();

  function clear() {
    clearTimeout(timer);
    if (layer) layer.replaceChildren();
  }

  return {
    // Notes rise from one thing on the page to another. Returns whether they flew:
    // they don't when either end is out of sight or the browser can't animate.
    flyCash(from, to) {
      clear();
      if (!from || !to || !document.body.animate) return false;
      const a = from.getBoundingClientRect();
      const b = to.getBoundingClientRect();
      if (!onScreen(a) || !onScreen(b)) return false;
      if (!layer) {
        layer = document.createElement('div');
        layer.id = 'juice';
        layer.setAttribute('aria-hidden', 'true');
        document.getElementById('app').appendChild(layer);
      }
      const start = middle(a);
      const end = middle(b);
      const lift = Math.min(60, Math.abs(end.y - start.y) / 3);
      for (let i = 0; i < CASH.notes; i += 1) {
        const note = document.createElement('i');
        note.className = 'juice-note';
        layer.appendChild(note);
        // Each note takes its own bend, so they read as a handful and not as one.
        const bend = (i - (CASH.notes - 1) / 2) * 26;
        const at = (x, y, turn, scale) => `translate(${x}px, ${y}px) translate(-50%, -50%) rotate(${turn}deg) scale(${scale})`;
        const flight = note.animate([
          { transform: at(start.x, start.y, 0, 0.6), opacity: 0 },
          { opacity: 1, offset: 0.15 },
          { transform: at((start.x + end.x) / 2 + bend, (start.y + end.y) / 2 - lift, 40 + i * 25, 1), opacity: 1, offset: 0.55 },
          { transform: at(end.x, end.y, 90 + i * 25, 0.5), opacity: 0.2 },
        ], { duration: CASH.flyMs, delay: CASH.leaveMs + i * CASH.apartMs, easing: 'ease-in', fill: 'both' });
        flight.onfinish = () => note.remove();
        flight.oncancel = () => note.remove();
      }
      // Whatever happens to the animations, nothing is left lying over the room.
      timer = setTimeout(clear, CASH.leaveMs + CASH.flyMs + CASH.notes * CASH.apartMs + 400);
      return true;
    },
    clear,
  };
}
