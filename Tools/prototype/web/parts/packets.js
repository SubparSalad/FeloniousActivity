// The second seed packet: it hangs on the front door's handle, and once it is in there are two
// kinds to choose between before one goes in the pot. The rules are the core's (the lines
// "packet" and "seed <kind>"), and what each packet says is in rules.seeds.

import { painter } from '../dom.js';
import { escapeHtml } from '../words.js';

// The front door's handle as door.js draws it, shut and swung open.
const HANDLE = { shut: { x: 266, y: 300 }, open: { x: 171, y: 300 } };

// Flowers by age, or waits for long nights.
const flowers = (packet) => (packet.flowersBy === 'light' ? 'Waits for long nights to flower' : 'Flowers by age');

// Not before the rules have the timer (view.dial is missing without it): a Maui Wowie planted
// with no way to give it long nights would never flower, and the pot would be lost.
export const hanging = (view) => Boolean(view.packets?.atDoor) && view.dial !== undefined;

export default function packets(app) {
  const css = document.createElement('link');
  css.rel = 'stylesheet';
  css.href = new URL('./packets.css', import.meta.url).href;
  document.head.append(css);

  let chosen = ''; // the kind held, while the hand is on the packets
  const paint = painter();
  const kinds = (view) => (view.packets?.kinds || []).filter((k) => k.left > 0);
  const pick = (view) => kinds(view).find((k) => k.seed === chosen) || kinds(view)[0];
  const words = (seed) => app.rules.seeds?.find((s) => s.seed === seed);

  const plant = () => {
    const kind = pick(app.view);
    const reply = app.send(`seed ${kind.seed}`);
    if (app.game.done(reply, 'Pat')) {
      app.page.held = '';
      app.screens.trim.forget();
    }
    app.draw();
  };

  return {
    game: {
      takePacket() {
        const reply = app.send('packet');
        if (reply.ok) app.sound.play('Paper');
        else app.refuse(reply.why);
        app.draw();
      },
    },
    acts: {
      kind(button) {
        chosen = button.dataset.kind;
        app.draw();
      },
    },
    cues: {
      Packet({ seed }) {
        const packet = words(seed);
        if (packet) app.toast(`${packet.displayName} seeds are on the closet shelf`, 3200);
      },
    },
    scenes: {
      door: (scene) => ({
        ...scene,
        build: () => {
          const made = scene.build();
          const layer = '<g data-part="packet"></g>';
          return made.includes('<rect class="veil"') ? made.replace('<rect class="veil"', `${layer}<rect class="veil"`) : `${made}${layer}`;
        },
        update(root, ui) {
          scene.update(root, ui);
          const there = hanging(ui.view);
          const at = HANDLE[ui.view.door.open ? 'open' : 'shut'];
          paint(root, 'packet', [there, ui.view.door.open], () => (there
            ? `<g class="packet-hang" transform="translate(${at.x} ${at.y + 8}) rotate(8)"><path d="M0 -6 V10" stroke="#c9c0aa" stroke-width="1.5"/>
              <rect x="-15" y="8" width="30" height="38" rx="2" fill="#e6dfcd" stroke="#b9b19c"/><rect x="-15" y="8" width="30" height="9" fill="#d98a5b"/>
              <path d="M0 36 C-9 31 -7 24 0 20 C7 24 9 31 0 36 Z" fill="#6c9a58"/></g>` : ''));
        },
        things(ui) {
          const list = scene.things(ui);
          if (!hanging(ui.view)) return list;
          const at = HANDLE[ui.view.door.open ? 'open' : 'shut'];
          return [...list, { id: 'packet', name: 'Packet on the handle', box: [at.x - 24, at.y - 4, 50, 62], chipAt: [at.x - 30, at.y + 68], verb: 'Take it in', mode: 'tap', onTap: () => app.game.takePacket() }];
        },
      }),
      closet: (scene) => ({
        ...scene,
        things(ui) {
          const list = scene.things(ui);
          if (!ui.view.packets) return list;
          const any = kinds(ui.view).length > 0 && !ui.view.pot.planted;
          return list.map((thing) => {
            if (thing.id === 'seeds' && any) return { ...thing, reason: '', showReason: false };
            if (thing.id === 'pot' && ui.page.held === 'seeds' && !ui.view.pot.planted && ui.view.pot.soil) {
              const kind = pick(ui.view);
              return { ...thing, reason: kind ? '' : thing.reason, onTap: kind ? plant : thing.onTap };
            }
            return thing;
          });
        },
      }),
    },
    // With more than one kind, the bar under the room says which one is in your hand.
    hand() {
      const { view, page } = app;
      if (page.held !== 'seeds' || (view.packets?.kinds.length || 0) < 2) return null;
      const now = pick(view);
      if (!now) return null; // the last seed is on its way into the pot
      const buttons = kinds(view).map((k) => {
        const packet = words(k.seed);
        return `<button class="btn kind${k.seed === now.seed ? ' on' : ''}" data-act="kind" data-kind="${escapeHtml(k.seed)}" aria-pressed="${k.seed === now.seed}">${escapeHtml(packet.displayName)}<small>${escapeHtml(flowers(packet))} · ${k.left} left</small></button>`;
      }).join('');
      const packet = words(now.seed);
      return {
        html: `<div class="kinds"><div class="pair">${buttons}</div><p>${escapeHtml(packet.blurb)}</p><button class="btn small" data-act="down">Put down</button></div>`,
      };
    },
  };
}
