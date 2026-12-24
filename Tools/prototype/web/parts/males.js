// Picking the male flowers: a close look at the top of the plant, where each bunch of little
// balls has to be found among the leaves and pinched off. The rules are the core's (the line
// "pick", which takes them all, so it is sent when the last one is found). view.pot.maleFlowers
// is missing in a build without them, and then nothing here shows.

// Where a bunch can sit in the close look, and how many of them there are.
const SPOTS = [[106, 66], [70, 86], [176, 92], [56, 142], [188, 128], [88, 152], [156, 148], [96, 204], [164, 200], [130, 124]];
const BUNCHES = 6;
const LEAVES = [[120, 78, -8], [84, 92, -62], [160, 86, 58], [70, 140, -84], [176, 134, 80], [96, 148, -40], [146, 144, 46], [104, 206, -70], [150, 204, 66], [120, 130, 4]];

// Which spots hold one tonight: the same for a day, another set on another night.
export const hidden = (day) => SPOTS.map((spot, i) => ({ spot, i, order: (i * 7 + day * 3) % SPOTS.length }))
  .sort((a, b) => a.order - b.order).slice(0, BUNCHES);

const leaf = ([x, y, turn]) => `<path transform="translate(${x} ${y}) rotate(${turn})" d="M0 26 C-20 10 -15 -18 0 -30 C15 -18 20 10 0 26 Z" fill="#3f7a3f" stroke="#2c5a2e"/><path transform="translate(${x} ${y}) rotate(${turn})" d="M0 24 V-24" stroke="#2c5a2e" fill="none"/>`;
const bunch = ({ spot: [x, y], i }, open) => `<g class="male" data-bunch="${i}" transform="translate(${x} ${y})"><circle r="17" class="grab"/>
  ${[[-4, 2], [4, 3], [0, -4]].map(([dx, dy]) => `<circle cx="${dx}" cy="${dy}" r="3.8" fill="#a9c25c" stroke="#6f8530"/>`).join('')}
  ${open ? '<path d="M-6 6 l-3 4 M0 7 l0 5 M6 6 l3 4" stroke="#f2e48a" stroke-width="1.6" stroke-linecap="round"/>' : ''}</g>`;

export default function males(app) {
  if (typeof document !== 'undefined' && document.head) {
    const css = document.createElement('link');
    css.rel = 'stylesheet';
    css.href = new URL('./males.css', import.meta.url).href;
    document.head.append(css);
  }

  const gone = new Set(); // bunches already pinched off, kept if the look is closed half way

  const pinch = (i, day) => {
    gone.add(i);
    app.sound.play('Snip');
    if (hidden(day).some((b) => !gone.has(b.i))) return false;
    const reply = app.send('pick');
    if (!reply.ok) app.refuse(reply.why);
    gone.clear();
    return true;
  };

  function screen() {
    const root = document.createElement('div');
    root.className = 'screen males-screen';
    root.innerHTML = `<div class="screen-head"><h2>Male flowers</h2></div>
      <div class="screen-body"><svg class="males-look" viewBox="30 20 180 220"></svg><p class="males-left" data-left></p></div>
      <div class="screen-foot"><button class="btn primary" data-done>Close</button></div>`;
    const look = root.querySelector('.males-look');
    let day = 1;
    let shown = '';
    const update = (ui) => {
      day = ui.view.clock.day;
      const left = hidden(day).filter((b) => !gone.has(b.i));
      const open = ui.view.pot.malesOpen >= 1;
      const key = `${day} ${left.length} ${open}`;
      if (key === shown) return;
      shown = key;
      look.innerHTML = `<path d="M120 250 C116 180 124 120 120 56" stroke="#4d8a45" stroke-width="6" fill="none"/>
        ${LEAVES.map(leaf).join('')}${left.map((b) => bunch(b, open)).join('')}`;
      root.querySelector('[data-left]').textContent = left.length === 1 ? 'One bunch left to find' : `${left.length} bunches to find`;
    };
    look.addEventListener('click', (event) => {
      const node = event.target.closest('[data-bunch]');
      if (!node) return;
      const all = pinch(Number(node.dataset.bunch), day);
      if (all) { app.game.back(); app.draw(); } else app.draw();
    });
    root.querySelector('[data-done]').addEventListener('click', () => app.game.back());
    return { el: root, region: 'room', escapes: true, opened(ui) { shown = ''; update(ui); }, update };
  }

  return {
    screens: typeof document === 'undefined' ? {} : { males: screen() },
    view(before, after) {
      if (!after.pot?.maleFlowers) gone.clear();
    },
    scenes: {
      closet(scene) {
        return {
          ...scene,
          things(ui) {
            const list = scene.things(ui);
            if (!ui.view.pot.maleFlowers || !ui.view.closet.opened) return list;
            return [...list, { id: 'males', name: 'Male flowers', box: [176, 272, 68, 68], chipAt: [256, 290], dotAt: [236, 284], verb: 'Pick them off', mode: 'tap', onTap: () => app.game.open('males') }];
          },
        };
      },
    },
  };
}
