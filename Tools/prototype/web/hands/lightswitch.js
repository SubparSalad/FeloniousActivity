// The room's wall switch. 'flick': a lever that resists, then snaps over.
// 'buttons': two old push buttons, one in and one out.

export const VARIANTS = [
  { id: 'flick', label: 'Flick lever', pick: true },
  { id: 'buttons', label: 'Push buttons' },
];

const THROW = 90;   // how far the thumb travels from one end to the other, in px
const SNAP = 0.45;  // the share of that at which the spring takes over
const SLOP = 10;    // px a thumb may wander, in any direction, and still be a tap

export function createLightSwitch(game, { variant } = {}) {
  const buttons = variant === 'buttons';
  const root = document.createElement('div');
  root.className = `screen hand lightswitch ${buttons ? 'buttons' : 'flick'}`;
  root.innerHTML = `
    <div class="hand-head"><h2>Light switch</h2><button type="button" class="btn quiet hand-done" data-act="done">Done</button><p data-at="help" aria-live="polite"></p></div>
    <div class="switch-wall">
      <div class="switch-bulb" aria-hidden="true"></div>
      <div class="switch-plate">
        ${buttons
    ? `<button type="button" class="switch-push" data-set="on">ON</button>
           <button type="button" class="switch-push" data-set="off">OFF</button>`
    : `<button type="button" class="switch-slot" role="switch" aria-label="Room light">
             <span class="switch-mark">ON</span><span class="switch-lever"></span><span class="switch-mark">OFF</span>
           </button>`}
      </div>
      <p class="switch-state" data-at="state"></p>
    </div>`;
  const at = (name) => root.querySelector(`[data-at="${name}"]`);
  const lever = root.querySelector('.switch-lever');

  let on = true;
  let view = null;
  let drag = null;
  let byPointer = false;

  function draw() {
    root.classList.toggle('on', on);
    at('state').textContent = on ? 'Light is on' : 'Light is off';
    let help = buttons ? `Press ${on ? 'OFF' : 'ON'}.` : `Flick it ${on ? 'down' : 'up'}.`;
    if (on && view && view.closet.open && view.plant?.byLight) help = 'The closet is open: this light reaches the plant.';
    at('help').textContent = help;
    if (lever) {
      root.querySelector('.switch-slot').setAttribute('aria-checked', String(on));
      if (!drag) lever.style.setProperty('--at', on ? 0 : 1);
    } else {
      for (const b of root.querySelectorAll('[data-set]')) {
        const inside = (b.dataset.set === 'on') === on;
        b.classList.toggle('in', inside);
        b.setAttribute('aria-pressed', String(inside));
      }
    }
  }

  function set(next) {
    if (next === on) {
      game.sound('Tap');
      return;
    }
    on = next;
    game.sound('PutDown');
    game.sound('Tap');
    game.buzz();
    const reply = game.send(`light ${on ? 'on' : 'off'}`);
    if (!reply.ok) { on = !on; game.refuse(reply.why); }
    draw();
  }

  if (!buttons) {
    const slot = root.querySelector('.switch-slot');
    const wandered = (event) => Math.hypot(event.clientX - drag.x, event.clientY - drag.y) > SLOP;
    slot.addEventListener('pointerdown', (event) => {
      if (drag) return;
      event.preventDefault();
      byPointer = true;
      drag = { id: event.pointerId, x: event.clientX, y: event.clientY, from: on, moved: false, flipped: false };
      slot.setPointerCapture(event.pointerId);
      lever.classList.add('grip');
    });
    slot.addEventListener('pointermove', (event) => {
      if (!drag || event.pointerId !== drag.id) return;
      const dx = event.clientX - drag.x;
      const dy = event.clientY - drag.y;
      if (wandered(event)) drag.moved = true;
      if (drag.flipped) return; // it's gone over: lift and flick again to bring it back
      // A flick goes up or down. A swipe that's mostly sideways doesn't throw the lever.
      const sideways = Math.abs(dx) > 2 * Math.abs(dy);
      const share = sideways ? 0 : Math.max(0, (drag.from ? dy : -dy) / THROW);
      if (share >= SNAP) {
        drag.flipped = true;
        lever.classList.remove('grip');
        set(!drag.from);
        lever.style.setProperty('--at', on ? 0 : 1);
        return;
      }
      // Stiff at first: the lever gives much less than the thumb does.
      lever.style.setProperty('--at', drag.from ? share * 0.45 : 1 - share * 0.45);
    });
    const release = (event) => {
      if (!drag || event.pointerId !== drag.id) return;
      const tap = event.type === 'pointerup' && !drag.moved && !wandered(event);
      drag = null;
      lever.classList.remove('grip');
      if (tap) set(!on);
      draw();
    };
    slot.addEventListener('pointerup', release);
    slot.addEventListener('pointercancel', release);
    slot.addEventListener('keydown', () => { byPointer = false; }); // a swipe leaves no click behind
    slot.addEventListener('click', (event) => {
      if (event.detail === 0 && !byPointer) set(!on); // keyboard
      byPointer = false;
    });
  } else {
    for (const b of root.querySelectorAll('[data-set]')) {
      // It clicks as it goes down, like the real thing.
      b.addEventListener('pointerdown', (event) => {
        event.preventDefault();
        byPointer = true;
        set(b.dataset.set === 'on');
      });
      b.addEventListener('keydown', () => { byPointer = false; });
      b.addEventListener('click', (event) => {
        if (event.detail === 0 && !byPointer) set(b.dataset.set === 'on');
        byPointer = false;
      });
    }
  }

  function read(ui) {
    view = ui.view;
    on = view.room.light;
    draw();
  }

  // Lets go of the lever without moving it.
  function drop() {
    drag = null;
    if (lever) lever.classList.remove('grip');
  }

  root.querySelector('[data-act="done"]').addEventListener('click', () => game.close());

  return {
    el: root,
    region: 'full',
    opened(ui) {
      // Every visit starts clean: no thumb left on the lever.
      drop();
      byPointer = false;
      root.scrollTop = 0;
      read(ui);
    },
    update: read,
    closed: drop,
    get state() { return { on }; },
  };
}
