// The toast, the short message near the bottom ("Nothing left on the tray"), keeps off the buttons
// (quality line R5, docs/browser/mobile-quality.md). Where its usual spot would lie on a button or
// on a hint in the room, it goes to the nearest spot that is clear.

const GAP = 6;          // px between the toast and what it keeps off
const EDGE = 8;         // and from the top and bottom of the screen
const SETTLED_MS = 350; // a screen that is still sliding in has stopped by then

// How far up from the bottom the toast goes. `usual` is its own spot, `toast` its box ({ left,
// width, height }), `blockers` what it keeps off ({ left, top, right, bottom }) in a screen
// `height` px high. Where nowhere is clear, its usual spot.
export function toastBottom(usual, toast, blockers, height) {
  const clear = (bottom) => {
    const top = height - bottom - toast.height;
    return top >= EDGE && bottom >= EDGE && blockers.every((b) => b.right <= toast.left || b.left >= toast.left + toast.width
      || b.bottom <= top - GAP || b.top >= top + toast.height + GAP);
  };
  const spots = [usual, ...blockers.flatMap((b) => [height - b.top + GAP, height - b.bottom - GAP - toast.height])];
  const free = spots.filter(clear).sort((a, b) => Math.abs(a - usual) - Math.abs(b - usual));
  return free.length ? free[0] : usual;
}

export default function toast(app, { doc = globalThis.document } = {}) {
  const box = doc?.getElementById?.('toast');
  if (!box || !globalThis.MutationObserver) return {};

  // A button or a hint that the player can see: not one that lies under a card or a panel.
  const seen = (element) => {
    const r = element.getBoundingClientRect();
    if (!r.width || !r.height || element.closest('[inert]')) return null;
    const hit = doc.elementFromPoint(r.left + r.width / 2, r.top + r.height / 2);
    return hit && (element === hit || element.contains(hit) || (element.closest('.chips') && hit.closest('#spots'))) ? r : null;
  };

  const place = () => {
    if (box.hidden || !box.offsetParent) return;
    box.style.bottom = '';
    const screen = box.offsetParent.getBoundingClientRect();
    const usual = parseFloat(getComputedStyle(box).bottom);
    const own = { left: (screen.width - box.offsetWidth) / 2, width: box.offsetWidth, height: box.offsetHeight };
    const blockers = [...doc.querySelectorAll('button, .chips .chip')].map(seen).filter(Boolean)
      .map((r) => ({ left: r.left - screen.left, right: r.right - screen.left, top: r.top - screen.top, bottom: r.bottom - screen.top }));
    const bottom = toastBottom(usual, own, blockers, screen.height);
    if (bottom !== usual) box.style.bottom = `${bottom}px`;
  };

  let later = 0;
  new MutationObserver(() => {
    place();
    clearTimeout(later);
    later = setTimeout(place, SETTLED_MS);
  }).observe(box, { childList: true, attributes: true, attributeFilter: ['hidden'] });
  return {};
}
