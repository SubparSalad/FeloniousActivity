// Lift the pot: a heavy pot still holds water, a light one needs it. It is the grower's own check,
// and it changes nothing in the game: the page only reads what the pot already tells it.

export const WORDS = {
  light: 'Light. Needs water.',
  heavy: 'Heavy. Still wet.',
  drowned: 'Very heavy. Waterlogged.',
};

const UP_MS = 1400; // how long the pot stays in the hand

/** How one pot feels, or null where there is nothing to lift. */
export function heft(pot) {
  if (!pot || !pot.soil || pot.stage === 'Dead') return null;
  if (pot.rootsSoaked) return 'drowned';
  return pot.soilLook === 'pale' ? 'light' : 'heavy'; // the same line the soil's color is drawn by
}

export default function potlift(app) {
  let until = 0;     // when the pot is set down again
  let section = null;
  const clock = () => (globalThis.performance ? performance.now() : Date.now());

  if (globalThis.document) {
    const sheet = document.createElement('link');
    sheet.rel = 'stylesheet';
    sheet.href = new URL('./potlift.css', import.meta.url).href;
    document.head.appendChild(sheet);
  }

  const setDown = () => {
    if (clock() < until) return;
    section?.classList.remove('potlift-up');
  };

  return {
    game: {
      liftPot() {
        const felt = heft(app.view.pot);
        if (!felt) return;
        until = clock() + UP_MS;
        section?.classList.add('potlift-up');
        setTimeout(setDown, UP_MS);
        app.toast(WORDS[felt]);
      },
    },
    scenes: {
      closet: (scene) => ({
        ...scene,
        update(root, ui) {
          scene.update(root, ui);
          section = root.closest?.('section') || null;
          // Picking something up takes the hand off the pot.
          if (ui.page.held) until = 0;
          setDown();
        },
        things(ui) {
          const { view, page } = ui;
          const things = scene.things(ui) || [];
          if (!view.closet.opened || page.held || page.pouring || !heft(view.pot)) return things;
          const x = 190 + (view.potDx || 0); // under the pot in hand
          return [...things, { id: 'lift', name: 'Pot', box: [x - 24, 526, 48, 36], chipAt: [x, 556], verb: 'Lift', mode: 'tap', onTap: () => app.game.liftPot() }];
        },
      }),
    },
  };
}
