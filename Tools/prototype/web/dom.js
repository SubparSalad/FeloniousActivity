// Small helpers more than one screen uses.

// Replaces a node's insides only when they changed, so a tap in progress, a
// scroll position or an animation survives the ten updates a second.
export function setHtml(node, html) {
  if (!node || node._html === html) return false;
  node._html = html;
  const focused = document.activeElement;
  const act = focused && node.contains(focused) ? JSON.stringify(focused.dataset) : '{}';
  node.innerHTML = html;
  // Somebody on a keyboard stays on the button they were on, if it is still there.
  if (act !== '{}') {
    const same = [...node.querySelectorAll('button, input')].find((one) => JSON.stringify(one.dataset) === act);
    if (same) same.focus({ preventScroll: true });
  }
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

// A slider thick enough for a thumb. words is what a screen reader says for its
// number, and the caller's own "input" listener moves everything around it.
export function slider({ key, label, min, max, step, value, words }) {
  return `<input type="range" data-key="${key}" aria-label="${label}" aria-valuetext="${words}" min="${min}" max="${max}" step="${step}" value="${value}" style="--share:${(value - min) / (max - min)}">`;
}

export function moveSlider(input, words) {
  input.style.setProperty('--share', (input.value - input.min) / (input.max - input.min));
  input.setAttribute('aria-valuetext', words);
}

// A thumb on its way up or down the page can land on a slider. The browser moves the slider,
// then sees that this is a scroll and cancels the touch: the slider goes back to where it was.
export function forgiveScrolls() {
  let touched = null;
  document.addEventListener('pointerdown', ({ target }) => { touched = target.type === 'range' ? { input: target, value: target.value } : null; }, true);
  document.addEventListener('pointercancel', () => {
    if (touched && touched.input.value !== touched.value) {
      touched.input.value = touched.value;
      touched.input.dispatchEvent(new Event('input', { bubbles: true }));
    }
    touched = null;
  }, true);
}

// A question has just come up: show all of it, with the safe answer in focus.
export function showQuestion(root) {
  const question = root.querySelector('.ask');
  question.scrollIntoView({ block: 'nearest' });
  question.querySelector('.primary').focus({ preventScroll: true });
}

// Copies text, and says on the button whether it worked. Where the browser has no
// clipboard, the text goes into the spare box, selected, to be copied by hand.
export async function copyText(text, button, spare) {
  const words = button.textContent;
  let ok = false;
  try {
    await navigator.clipboard.writeText(text);
    ok = true;
  } catch (error) {
    spare.textContent = text;
    spare.hidden = false;
    spare.scrollIntoView({ block: 'nearest' });
    const range = document.createRange();
    range.selectNodeContents(spare);
    window.getSelection().removeAllRanges();
    window.getSelection().addRange(range);
  }
  button.textContent = ok ? 'Copied' : 'Selected. Copy it by hand';
  setTimeout(() => { button.textContent = words; }, 2200);
}

// A button that has to be held until it fills, or, with "press on and off",
// pressed twice. Used where a stray touch must not count: sealing a bag. A hold belongs to
// what you were looking at: leaving the page, or a card coming up, lets go of it.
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
    // The clock runs on while the page is away, so a hold left alone would come back full.
    const ends = [[button, 'pointerup'], [button, 'pointerleave'], [button, 'pointercancel'], [window, 'blur'], [document, 'visibilitychange']];
    const stop = () => {
      cancelAnimationFrame(frame);
      fill(0);
      for (const [target, type] of ends) target.removeEventListener(type, stop);
    };
    const step = () => {
      // Something came up over the button, or took its whole screen away.
      if (!button.isConnected || button.closest('[inert]')) { stop(); return; }
      const share = (performance.now() - start) / length;
      fill(share);
      if (share >= 1) {
        stop();
        onDone();
        return;
      }
      frame = requestAnimationFrame(step);
    };
    for (const [target, type] of ends) target.addEventListener(type, stop);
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

// A button that does its thing once for a tap, and again and again while it's held down.
// The tap is the browser's own click. Whatever ends the press ends the repeating: lifting,
// sliding off, scrolling, pressing something else, leaving the page. onStep says whether it
// worked, and the first "no" is the last one.
export function wireRepeat(button, { delay, every, onStep }) {
  let timer = 0;
  let repeated = false; // this press did its work already, so the click at its end is not one more

  // What ends each kind of press. The document hears about it before any other button does. The
  // window is only asked about itself: a "blur" passing through it may be another button's.
  const always = [[window, 'blur', false], [document, 'visibilitychange', true], [document, 'pointerdown', true]];
  const finger = [...always, [document, 'pointerup', true], [document, 'pointercancel', true], [button, 'pointerleave', false]];
  const key = [...always, [document, 'keyup', true], [button, 'blur', false]];
  let ends = [];

  const stop = () => {
    clearTimeout(timer);
    for (const [target, type, capture] of ends) target.removeEventListener(type, stop, { capture });
    ends = [];
  };
  const start = (press, wait) => {
    stop();
    repeated = false;
    const step = () => {
      repeated = true;
      timer = setTimeout(step, every()); // first, so that a step which closes the screen can stop it
      if (!onStep()) stop();
    };
    timer = setTimeout(step, wait);
    ends = press;
    for (const [target, type, capture] of ends) target.addEventListener(type, stop, { capture });
  };

  button.addEventListener('pointerdown', (event) => {
    if (event.button > 0) return;
    // A finger belongs to the button it came down on, wherever it slides. Let go of it, to see it leave.
    if (button.hasPointerCapture(event.pointerId)) button.releasePointerCapture(event.pointerId);
    start(finger, delay());
  });
  // Enter clicks as it goes down, so its next one waits a beat longer. Space clicks as it comes up.
  button.addEventListener('keydown', (event) => {
    if (!event.repeat && (event.key === 'Enter' || event.key === ' ')) start(key, delay() + every());
  });
  button.addEventListener('click', () => {
    if (!repeated && !onStep()) stop();
    repeated = false;
  });

  return { stop };
}
