// The outlet timer on the closet wall, once the second packet has brought it. The rules are the
// core's (the lines "dial <on> <off>" and "dial off"); view.dial is null until the timer is owned.
// Its dial is a screen of its own (dialscreen.js).

import { painter } from '../dom.js';

const TIMER = { x: 106, y: 318, w: 34, h: 46 }; // where it hangs, inside the closet's left wall

export default function dialPart(app) {
  const paint = painter();

  return {
    scenes: {
      closet(scene) {
        return {
          ...scene,
          update(root, ui) {
            scene.update(root, ui);
            const { dial, closet, lamp } = ui.view;
            const there = Boolean(dial) && closet.opened;
            paint(root, 'timer', [there, lamp.on], () => (there
              ? `<path d="M${TIMER.x + TIMER.w / 2} ${TIMER.y + TIMER.h} C${TIMER.x} 430 ${TIMER.x + 10} 470 ${TIMER.x - 20} 480" fill="none" stroke="#16181b" stroke-width="3"/>
                <rect x="${TIMER.x}" y="${TIMER.y}" width="${TIMER.w}" height="${TIMER.h}" rx="5" fill="#d8d3c4" stroke="#8d877a"/>
                <circle cx="${TIMER.x + 17}" cy="${TIMER.y + 18}" r="11" fill="#3b3f46" stroke="#8d877a"/>
                <path d="M${TIMER.x + 17} ${TIMER.y + 18} V${TIMER.y + 10}" stroke="#f0ead8" stroke-width="2" stroke-linecap="round"/>
                <circle cx="${TIMER.x + 17}" cy="${TIMER.y + 37}" r="3" fill="${lamp.on ? '#8fd17c' : '#6b6455'}"/>`
              : ''));
          },
          things(ui) {
            const list = scene.things(ui);
            if (!ui.view.dial || !ui.view.closet.opened) return list;
            return [...list, { id: 'timer', name: 'Lamp timer', box: [TIMER.x - 8, TIMER.y - 4, TIMER.w + 16, TIMER.h + 12], chipAt: [TIMER.x + 20, TIMER.y - 8], verb: 'Set', mode: 'tap', onTap: () => { app.page.sawTimerFor = ui.view.pot?.strain; app.game.open('dial'); } }];
          },
        };
      },
    },
  };
}
