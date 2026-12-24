// The back of a seed packet: a Read chip by the packet on the closet shelf opens a card with the
// strain, its parents, when it flowers, the shop's line about it and how many seeds are left.
// The words are the core's (rules.seeds, from DT_Seeds.csv). What people report feeling is in
// there too and is left out on purpose: the game never sells a drug by what it does to you.

import { moved } from '../pots.js';
import { escapeHtml } from '../words.js';

// The Read chip stands just above the packet, in the closet's own units, and is its own tap target.
// It comes once the pot has soil: until then the soil bag's chip needs that spot on a narrow phone.
const BOX = [316, 248, 34, 22];
const CHIP = [340, 277];

// The packets the run has had. Before there is a second one, the view counts only the starter's
// seeds, on the pot. A kind with no words in the tables has nothing printed on it.
export function packetsHeld(view, rules) {
  const kinds = view.packets ? view.packets.kinds : [{ seed: rules.seeds?.[0]?.seed, left: view.pot.seeds }];
  return kinds.map(({ seed, left }) => ({ words: rules.seeds?.find((s) => s.seed === seed), left }))
    .filter((packet) => packet.words);
}

const flowers = (words) => (words.flowersBy === 'light' ? 'When the nights get long' : 'By age, on its own');

export function packetBack({ words, left }) {
  const row = (name, value) => `<div><dt>${name}</dt><dd>${escapeHtml(value)}</dd></div>`;
  return `<article class="packet-back">
    <h2>${escapeHtml(words.displayName)}</h2>
    <dl>${row('Parents', words.lineage.replaceAll(' x ', ' × '))}${row('Flowers', flowers(words))}</dl>
    <p>${escapeHtml(words.blurb)}</p>
    <p class="packet-left">${left === 1 ? '1 seed left' : `${left > 0 ? left : 'No'} seeds left`}</p>
  </article>`;
}

function packetScreen(app) {
  const root = document.createElement('div');
  root.className = 'packet-view';
  root.innerHTML = '<div class="packet-backs"></div><button class="btn">Put it back</button>';
  root.querySelector('button').addEventListener('click', () => app.game.close());
  let shown = '';
  const draw = (ui) => {
    const html = packetsHeld(ui.view, ui.rules).map(packetBack).join('');
    if (html === shown) return;
    shown = html;
    root.querySelector('.packet-backs').innerHTML = html;
  };
  return {
    el: root,
    region: 'room',
    escapes: true,
    putDown: true,
    opening: () => app.sound.play('Paper'),
    opened(ui) {
      draw(ui);
      root.querySelector('.packet-backs').scrollTop = 0;
    },
    update: draw,
  };
}

export default function packetback(app) {
  const css = document.createElement('link');
  css.rel = 'stylesheet';
  css.href = new URL('./packetback.css', import.meta.url).href;
  document.head.append(css);

  return {
    screens: { packetback: packetScreen(app) },
    scenes: {
      closet: (scene) => ({
        ...scene,
        things(ui) {
          const list = scene.things(ui);
          const { view, page } = ui;
          // Not while the packet is in your hand: it isn't on the shelf to turn over. Not while there
          // are male flowers to pick off either: their chip needs the spot and can't wait.
          if (!view.closet.opened || !view.pot.soil || view.pot.maleFlowers || page.held === 'seeds' || page.pouring || !packetsHeld(view, app.rules).length) return list;
          const [dx, dy] = moved(view, 'seeds');
          const read = { id: 'packet-back', name: 'Back of the seed packet', box: [BOX[0] + dx, BOX[1] + dy, BOX[2], BOX[3]], chipAt: [CHIP[0] + dx, CHIP[1] + dy], dotAt: [BOX[0] + dx + 17, BOX[1] + dy + 11], verb: 'Read', mode: 'tap', onTap: () => app.game.open('packetback') };
          // Last, so it wins where its target meets the tall one for shutting the closet.
          return [...list, read];
        },
      }),
    },
  };
}
