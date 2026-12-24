// The phone's Back button, or the browser's, closes what is open in the game instead of
// leaving the page and dropping you out of it (quality line R7, docs/browser/mobile-quality.md).
//
// A browser only tells a page about Back when there is a step of the page's own to go back to.
// So each touch lays a few spare history entries under the game, and each Back uses one up.
// Chrome skips entries that were made without a touch, so Back can't lay a new one itself:
// that is why there are several.

export const SPARES = 3; // the phone goes three deep: a thread, the list, its home page

// The button an open screen already has for leaving it, the most careful one first. Back presses
// that one, so it does what the screen itself does. A name's Done saves the name, so it isn't here.
const WAYS_OUT = ['[data-act="back"]', '.hand-done', '[data-done]', '[data-act="stop"]'];

export default function back(app, { win = globalThis.window } = {}) {
  if (!win?.history) return {};
  const { history, document } = win;
  const depth = () => history.state?.faBack || 0;
  let at = depth(); // a reload keeps the spares it had
  let leaving = false;

  function arm(event) {
    if (!event.isTrusted) return; // the game pressing its own button is not a touch
    leaving = false;
    for (; at < SPARES; at += 1) history.pushState({ faBack: at + 1 }, '');
  }

  // Hidden, inside something hidden, or switched off: not a way out just now.
  const usable = (button) => !button.disabled && button.getClientRects().length > 0;
  const wayOut = (el) => {
    for (const selector of WAYS_OUT) {
      const button = [...el.querySelectorAll(selector)].find(usable);
      if (button) return button;
    }
    return null;
  };

  // True when this Back has been used up inside the game. False lets it leave the page.
  function use() {
    const running = Boolean(app.view.phase) && app.view.phase !== 'title';
    if (document.getElementById('cover')?.hidden === false) {
      // Another tab has the game: let it leave. The card for a phone held sideways stays.
      return running && !app.core.takenOver;
    }
    if (document.getElementById('fade')?.classList.contains('dark')) return true; // a night going by
    const name = app.open;
    const screen = app.screens?.[name];
    if (!screen) {
      // In the room with nothing open, Back pauses, as Escape does.
      if (app.view.phase !== 'awake') return false;
      app.game.open('pause');
      return true;
    }
    if (name === 'title') return false;
    const button = wayOut(screen.el);
    if (button) button.click();
    else if (screen.escapes) app.game.back();
    else if (screen.region === 'room') app.game.close();
    // A card that waits for an answer (a name, the end of the day, the morning) stays put.
    else return running;
    return true;
  }

  win.addEventListener('popstate', (event) => {
    const was = at;
    at = event.state?.faBack || 0;
    if (at > was) return; // Forward
    if (leaving) {
      leaving = false;
      // In a sandboxed frame, such as a private play page, the browser refuses this one step, and
      // it takes a second press to leave.
      if (at === 0) history.back();
      return;
    }
    if (use()) return;
    if (at === 0) { history.back(); return; }
    // Spares are still under this page: get past them all, then go.
    leaving = true;
    history.go(-at);
  });
  // A page brought back from the browser's memory may sit on another entry than it left.
  win.addEventListener('pageshow', () => { at = depth(); leaving = false; });
  // Not keydown: Chrome doesn't count Escape or Alt as a touch, and spares laid on one are skipped.
  // Enter and Space on a button come as a click.
  for (const kind of ['pointerup', 'click']) win.addEventListener(kind, arm, true);

  return {};
}
