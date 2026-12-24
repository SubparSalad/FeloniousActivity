// The outlet timer on the closet wall, once the second packet has brought it. The rules are the
// core's (the lines "dial <on> <off>" and "dial off"); view.dial is null until the timer is owned.
// Its dial is a screen of its own (dialscreen.js).

import { painter } from '../dom.js';

const TIMER = { x: 106, y: 318, w: 34, h: 46 }; // where it hangs, inside the closet's left wall
// A pair of lamps take the closet's whole width, so the timer is on the wall outside, clear of them and the stake.
const BY_PAIR = { ...TIMER, x: 40, y: 298 };
const timerAt = (view) => (view.lamps?.length > 1 ? BY_PAIR : TIMER);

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
            const at = timerAt(ui.view);
            paint(root, 'timer', [there, lamp.on, at.x], () => (there
              ? `<path d="M${at.x + at.w / 2} ${at.y + at.h} C${at.x} 430 ${at.x + 10} 470 ${at.x - 20} 480" fill="none" stroke="#16181b" stroke-width="3"/>
                <rect x="${at.x}" y="${at.y}" width="${at.w}" height="${at.h}" rx="5" fill="#d8d3c4" stroke="#8d877a"/>
                <circle cx="${at.x + 17}" cy="${at.y + 18}" r="11" fill="#3b3f46" stroke="#8d877a"/>
                <path d="M${at.x + 17} ${at.y + 18} V${at.y + 10}" stroke="#f0ead8" stroke-width="2" stroke-linecap="round"/>
                <circle cx="${at.x + 17}" cy="${at.y + 37}" r="3" fill="${lamp.on ? '#8fd17c' : '#6b6455'}"/>`
              : ''));
          },
          things(ui) {
            const list = scene.things(ui);
            if (!ui.view.dial || !ui.view.closet.opened) return list;
            const at = timerAt(ui.view);
            return [...list, { id: 'timer', name: 'Lamp timer', box: [at.x - 8, at.y - 4, at.w + 16, at.h + 12], chipAt: [at.x + 20, at.y - 8], verb: 'Set', mode: 'tap', onTap: () => { app.page.sawTimerFor = ui.view.pot?.strain; app.game.open('dial'); } }];
          },
        };
      },
    },
  };
}
