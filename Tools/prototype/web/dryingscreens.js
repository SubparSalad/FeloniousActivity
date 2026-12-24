// The drying line's screen and the jars', put into the game. drying.js fetches this, and with it
// line.js, jars.js, their noises and their looks, at the first tap that opens either.
//
// Both screens read a small view of their own: the game hour, and view.drying's line, tray and jars.

import { createLine } from './line.js';
import { createJars } from './jars.js';
import { createHandSounds } from './handsounds.js';

const BUZZ = { Small: [12], Snap: [35], Creak: [6], Soft: [6], Pop: [18, 30, 8] };

// A stylesheet of theirs, in place before they are measured. A failed one still opens the screen.
const sheet = (href) => new Promise((done) => {
  const link = document.createElement('link');
  link.rel = 'stylesheet';
  link.href = new URL(href, import.meta.url).href;
  link.onload = done;
  link.onerror = done;
  document.head.appendChild(link);
});

// The screens were built for a view that arrives after the command that changed it has returned,
// so an update waits for that, and only the newest is shown.
function fit(screen, sounds) {
  const shown = (ui) => ({ ...ui, view: { clock: { hour: ui.view.clock.hour }, ...ui.view.drying } });
  let next = null;
  screen.el.addEventListener('pointerdown', () => sounds.wake(), true);
  return {
    el: screen.el,
    region: 'full',
    escapes: true, // Escape goes back, as their Back button does
    opened(ui) {
      next = null;
      screen.opened(shown(ui));
    },
    update(ui) {
      if (!ui.view.drying) return;
      if (!next) queueMicrotask(() => { const newest = next; next = null; if (newest) screen.update(shown(newest)); });
      next = ui;
    },
    closed() {
      next = null;
      screen.closed();
    },
    forget: () => screen.forget(),
    get state() { return screen.state; }, // for the test
  };
}

export async function createDryingScreens(game) {
  await Promise.all(['line.css', 'jars.css'].map(sheet));
  const { settings } = game;
  const sounds = createHandSounds(() => (settings.get('Mute') === true ? 0 : (settings.get('MasterVolume') * settings.get('EffectsVolume')) / 10000));
  const hands = {
    send: (command) => game.send(command),
    back: () => game.back(),
    refuse: (why) => game.refuse(why),
    sound: (name) => sounds.play(name),
    buzz(name) {
      if (!settings.get('Vibration') || !navigator.vibrate) return;
      try { navigator.vibrate(BUZZ[name] || BUZZ.Small); } catch (error) { /* a frame may refuse */ }
    },
  };
  return { line: fit(createLine(hands), sounds), jars: fit(createJars(hands), sounds) };
}
