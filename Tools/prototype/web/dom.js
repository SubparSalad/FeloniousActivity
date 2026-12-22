// Two small helpers every screen uses.

// Replaces a node's insides only when they changed, so a tap in progress, a
// scroll position or an animation survives the ten updates a second.
export function setHtml(node, html) {
  if (!node || node._html === html) return false;
  node._html = html;
  node.innerHTML = html;
  return true;
}

// The same for drawings: a scene marks its moving parts with data-part, and
// each one is drawn again only when the numbers it is drawn from change.
export function painter() {
  const keys = new Map();
  return (root, id, key, draw) => {
    const wanted = JSON.stringify(key);
    if (keys.get(id) === wanted) return;
    keys.set(id, wanted);
    const node = root.querySelector(`[data-part="${id}"]`);
    if (node) node.innerHTML = draw();
  };
}

// A button that has to be held until it fills, or, with "press on and off",
// pressed twice. Used where a stray touch must not count: seal, sleep, count.
const ARMED_MS = 3000;

export function wireHold(button, { ms, settings, onDone, onStart }) {
  let frame = 0;
  let armedUntil = 0;
  let timer = 0;
  const label = button.querySelector('[data-label]');
  const held = label ? label.textContent : '';
  // Two short presses need other words than one long one.
  const words = () => (settings.holdMode() === 'Toggle' && label.dataset.press) || held;

  const fill = (share) => button.style.setProperty('--fill', String(Math.max(0, Math.min(1, share))));
  const calm = () => {
    armedUntil = 0;
    if (label) label.textContent = words();
    fill(0);
  };

  button.addEventListener('pointerdown', (event) => {
    if (button.disabled || event.button > 0) return;
    if (settings.holdMode() === 'Toggle') return;
    event.preventDefault();
    const start = performance.now();
    const length = Math.max(150, ms());
    if (onStart) onStart();
    const stop = () => {
      cancelAnimationFrame(frame);
      fill(0);
      button.removeEventListener('pointerup', stop);
      button.removeEventListener('pointerleave', stop);
      button.removeEventListener('pointercancel', stop);
    };
    const step = () => {
      const share = (performance.now() - start) / length;
      fill(share);
      if (share >= 1) {
        stop();
        onDone();
        return;
      }
      frame = requestAnimationFrame(step);
    };
    button.addEventListener('pointerup', stop);
    button.addEventListener('pointerleave', stop);
    button.addEventListener('pointercancel', stop);
    frame = requestAnimationFrame(step);
  });

  // The two-press way: for the setting, and for a keyboard or a switch.
  button.addEventListener('click', (event) => {
    if (button.disabled) return;
    if (settings.holdMode() !== 'Toggle' && event.detail !== 0) return;
    if (performance.now() < armedUntil) {
      clearTimeout(timer);
      calm();
      onDone();
      return;
    }
    armedUntil = performance.now() + ARMED_MS;
    if (label) label.textContent = 'Press again';
    fill(1);
    clearTimeout(timer);
    timer = setTimeout(calm, ARMED_MS);
  });

  return { relabel: calm };
}
