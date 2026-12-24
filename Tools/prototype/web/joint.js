// The close look at a stem joint of a flowering plant: two pale hairs or little balls, and a male
// is pulled from here. Fetched at the first tap on the joints (parts/joint.js), with its drawing.
// The rules are the core's: "joint" says somebody has looked, "pull" takes a male out of the pot.

import { JOINT_VIEW, jointCloseUp } from './closeups/males.js';

// What is said under the drawing. It is only ever shown together with the drawing.
export const said = ({ male, open, seeded }) => {
  if (!male && seeded) return seeded === 'dark' ? 'A dark, striped seed in the pod. It is ripe.' : "A pale seed in the pod. It wouldn't sprout.";
  if (!male) return 'Two pale hairs in a V. A female.';
  return open ? 'Balls, split open. A male, and his pollen is out.' : 'Little balls on stalks. A male.';
};

export default function jointScreen(app, root) {
  const css = document.createElement('link');
  css.rel = 'stylesheet';
  css.href = new URL('./joint.css', import.meta.url).href;
  document.head.append(css);

  root.classList.add('joint-screen');
  root.innerHTML = `<div class="screen-head"><h2>The joints</h2></div>
    <div class="screen-body"><svg class="joint-look" viewBox="0 0 ${JOINT_VIEW.join(' ')}"></svg><p class="joint-said" data-said></p></div>
    <div class="screen-foot"><button class="btn primary" data-pull hidden>Pull him</button><button class="btn" data-leave>Close</button></div>`;
  const pull = root.querySelector('[data-pull]');
  const leave = root.querySelector('[data-leave]');
  let shown = '';
  let pulling = false; // the answer to "pull" draws the page before the screen is gone

  const update = (ui) => {
    if (pulling) return;
    const found = ui.view.pot.joint;
    // Cut, pulled by a friend or finished flowering while this was up.
    if (!found) { app.game.back(); return; }
    const { seeded } = ui.view.pot;
    const key = `${found.male} ${found.open} ${seeded}`;
    if (key === shown) return;
    shown = key;
    root.querySelector('.joint-look').innerHTML = jointCloseUp({ sex: found.male ? 'male' : 'female', open: found.open, seeded, seed: (ui.view.harvests || 0) + 3 });
    root.querySelector('[data-said]').textContent = said({ ...found, seeded });
    pull.hidden = !found.male;
    leave.textContent = found.male ? 'Leave him' : 'Close';
    leave.className = found.male ? 'btn' : 'btn primary';
  };

  pull.addEventListener('click', () => {
    pulling = true;
    const reply = app.send('pull');
    if (reply.ok) app.sound.play('Soil'); else app.refuse(reply.why);
    app.game.back();
    app.draw();
  });
  leave.addEventListener('click', () => app.game.back());

  return {
    opened(ui) {
      // Closed again before this file had arrived: nobody has seen anything.
      if (root.isConnected === false) return;
      shown = '';
      pulling = false;
      update(ui);
      if (!ui.view.pot.joint) return;
      const reply = app.send('joint');
      if (!reply.ok) app.refuse(reply.why);
    },
    update,
  };
}
