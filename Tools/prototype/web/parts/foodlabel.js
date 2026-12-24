// The plant food's label, read up close: the bottle big, and what its label says. It opens from
// "Read label" on the bottle's card (parts/feed.js). Backlot is the game's own brand (DT_Brands),
// and what the label says is what the plant does: a hungry one pales from the bottom, an overfed
// one burns its leaf tips, and fresh soil feeds a seedling already.

export const LABEL = {
  brand: 'Backlot',
  product: 'Plant food',
  slogan: 'For the garden you haven\'t got.',
  lines: [
    ['Use', 'One capful in the can, then water as usual.'],
    ['When', 'The lower leaves turn pale: the plant is hungry.'],
    ['Never', 'On a seedling. Its fresh soil feeds it already.'],
    ['Too much', 'The leaf tips curl, turn brown and go crisp, and you grow less. Give plain water for a while.'],
  ],
};

const card = () => `<div class="foodlabel-card"><p class="foodlabel-brand">${LABEL.brand}</p><h3>${LABEL.product}</h3>
  <dl>${LABEL.lines.map(([name, words]) => `<div><dt>${name}</dt><dd>${words}</dd></div>`).join('')}</dl>
  <p class="foodlabel-slogan">${LABEL.slogan}</p></div>`;

export default function foodlabel(app) {
  const sheet = document.createElement('link');
  sheet.rel = 'stylesheet';
  sheet.href = new URL('./foodlabel.css', import.meta.url).href;
  document.head.appendChild(sheet);

  const root = document.createElement('div');
  root.className = 'screen foodlabel';
  root.innerHTML = `<div class="screen-head"><h2>Read the label</h2></div>
    <div class="screen-body"><div class="foodlabel-bottle" aria-hidden="true"></div>${card()}</div>
    <div class="screen-foot"><button class="btn primary" data-act="back">Done</button></div>`;
  root.addEventListener('click', (event) => {
    if (!event.target.closest('[data-act="back"]')) return;
    app.sound.play('Tap');
    app.game.back();
  });

  // The drawing is fetched at the first read; the words are there either way.
  let drawn = false;
  async function draw() {
    if (drawn) return;
    try {
      const { foodCloseUp, FOOD_VIEW } = await import('../closeups/things.js');
      root.querySelector('.foodlabel-bottle').innerHTML = `<svg viewBox="0 0 ${FOOD_VIEW[0]} ${FOOD_VIEW[1]}">${foodCloseUp({ left: 'full', cap: 'on' })}</svg>`;
      drawn = true;
    } catch {
      // Tried again the next time the label is read.
    }
  }

  return {
    screens: { foodlabel: { el: root, region: 'full', pauses: true, escapes: true, opened: draw, update() {} } },
    acts: {
      foodlabel() {
        app.sound.play('Paper');
        app.game.open('foodlabel');
      },
    },
  };
}
