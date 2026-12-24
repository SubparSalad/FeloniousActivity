// The closet door that shuts, the room's light switch and what a dark room looks like. The rules
// are the core's (the lines "closet shut", "switch on" and "switch off"; view.light and
// view.lamp.on say what is lit, and the core refuses what needs light). view.light is missing in a build without them,
// and then nothing here shows.

import { painter } from '../dom.js';

const SWITCH = { x: 310, y: 214, w: 18, h: 28 }; // the plate door.js draws beside the front door
const EDGE = [338, 6, 40, 500]; // the open closet door, standing to the right of the doorway

// How dark a place is: the room's own light, and for the closet the lamp too.
export function shade(view, place) {
  if (!view.light) return 0;
  const lamp = place === 'closet' && view.closet.opened && view.lamp.on !== false;
  if (view.light.lit) return place === 'closet' && view.lamp.on === false ? 0.25 : 0;
  return lamp ? 0 : 0.72;
}

export default function dark(app) {
  if (typeof document !== 'undefined' && document.head) {
    const css = document.createElement('link');
    css.rel = 'stylesheet';
    css.href = new URL('./dark.css', import.meta.url).href;
    document.head.append(css);
  }

  const paint = painter();
  const send = (line, sound) => {
    const reply = app.send(line);
    if (reply.ok) app.sound.play(sound);
    else app.refuse(reply.why);
    app.draw();
    return reply;
  };

  // Every place gets the dark laid over its drawing. What can be touched is named over it still.
  const veiled = (scene, place) => ({
    ...scene,
    build: () => `${scene.build()}<rect class="veil" data-part="veil-${place}" x="-300" y="-600" width="960" height="1400"/>`,
    update(root, ui) {
      scene.update(root, ui);
      const veil = root.querySelector(`[data-part="veil-${place}"]`);
      const how = String(shade(ui.view, place));
      if (veil && veil.style.fillOpacity !== how) veil.style.fillOpacity = how;
    },
  });

  return {
    game: {
      shutCloset() {
        const reply = send('closet shut', 'PutDown');
        if (reply.ok) app.page.shutOnce = true;
      },
      switchLight() {
        // Set, not flipped: with friends in the room two people can reach for it at once.
        send(app.view.light.switchOn ? 'switch off' : 'switch on', 'Tap');
      },
    },
    runStarted() { app.page.shutOnce = false; },
    scenes: {
      door(scene) {
        const made = veiled(scene, 'door');
        return {
          ...made,
          update(root, ui) {
            made.update(root, ui);
            const { light } = ui.view;
            paint(root, 'switch', [Boolean(light), light?.switchOn], () => (light
              ? `<rect x="${SWITCH.x + 4}" y="${SWITCH.y + (light.switchOn ? 5 : 13)}" width="10" height="10" rx="1.5" fill="#f4f1e8" stroke="#5c6470"/>`
              : ''));
          },
          build: () => made.build().replace('<rect class="veil"', '<g data-part="switch"></g><rect class="veil"'),
          things(ui) {
            const list = made.things(ui);
            if (!ui.view.light) return list;
            return [...list, {
              id: 'switch', name: 'Light switch', box: [SWITCH.x - 10, SWITCH.y - 10, SWITCH.w + 20, SWITCH.h + 20], chipAt: [SWITCH.x + 12, SWITCH.y - 14],
              verb: ui.view.light.switchOn ? 'Light off' : 'Light on', mode: 'tap', onTap: () => app.game.switchLight(),
            }];
          },
        };
      },
      closet(scene) {
        const made = veiled(scene, 'closet');
        return {
          ...made,
          things(ui) {
            const list = made.things(ui);
            const { view, page } = ui;
            if (!view.light || !view.closet.opened || page.pouring) return list;
            return [...list, { id: 'closet-shut', name: 'Closet door', box: EDGE, chipAt: [342, 232], verb: 'Shut', mode: 'tap', onTap: () => app.game.shutCloset() }];
          },
        };
      },
      table: (scene) => veiled(scene, 'table'),
      bed(scene) {
        const made = veiled(scene, 'bed');
        return {
          ...made,
          things(ui) {
            const { view } = ui;
            const open = view.closet.opened && view.pot.strain === 'RentParty' && view.dial && !view.dial.alwaysOn;
            return made.things(ui).map((thing) => (open && thing.id === 'mattress' && !thing.warning
              ? { ...thing, warning: 'The closet is still open' } : thing));
          },
        };
      },
    },
  };
}
