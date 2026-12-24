// The outlet timer's dial: a ring of 24 hours with the lamp's hours lit, on the closet wall
// once the second packet has brought the timer. The rules are the core's (the lines
// "dial <on> <off>" and "dial off"); view.dial is null until the timer is owned.

import { painter } from '../dom.js';

const TIMER = { x: 106, y: 318, w: 34, h: 46 }; // where it hangs, inside the closet's left wall
const FIRST = { on: 7, off: 19 }; // the first turn away from always-on: the dark half starts at 7 p.m.
const R = 92;

const wrap = (h) => ((h % 24) + 24) % 24;
const at = (hour, r = R) => { const a = (hour / 24) * 2 * Math.PI; return [r * Math.sin(a), -r * Math.cos(a)]; };
const litHours = (dial) => (dial.alwaysOn ? 24 : wrap(dial.offHour - dial.onHour));

// The lit part of the ring, from the hour on to the hour off, clockwise.
function arc(dial) {
  if (dial.alwaysOn) return `M0 ${-R} A${R} ${R} 0 1 1 -0.01 ${-R}`;
  const [x1, y1] = at(dial.onHour);
  const [x2, y2] = at(dial.offHour);
  return `M${x1.toFixed(1)} ${y1.toFixed(1)} A${R} ${R} 0 ${litHours(dial) > 12 ? 1 : 0} 1 ${x2.toFixed(1)} ${y2.toFixed(1)}`;
}

export default function dialPart(app) {
  if (typeof document !== 'undefined' && document.head) {
    const css = document.createElement('link');
    css.rel = 'stylesheet';
    css.href = new URL('./dial.css', import.meta.url).href;
    document.head.append(css);
  }

  const paint = painter();
  const hourText = (h) => app.core.clockText(h * 60);

  // What the dial would read after one of its two ends is put on an hour. Null if that would
  // leave the lamp with no dark hours or none lit, which "always on" is the button for.
  const turned = (dial, end, hour) => {
    const was = dial.alwaysOn ? FIRST : { on: dial.onHour, off: dial.offHour };
    const next = { ...was, [end]: wrap(hour) };
    return next.on === next.off ? null : next;
  };

  const set = (line) => {
    const reply = app.send(line);
    if (reply.ok) app.sound.play('Tap');
    else app.refuse(reply.why);
    app.draw();
  };
  const move = (end, hour) => {
    const dial = app.view.dial;
    const next = turned(dial, end, hour);
    if (!next || (!dial.alwaysOn && next.on === dial.onHour && next.off === dial.offHour)) return;
    set(`dial ${next.on} ${next.off}`);
  };
  const step = (end, by) => {
    const dial = app.view.dial;
    if (dial.alwaysOn) set(`dial ${FIRST.on} ${FIRST.off}`);
    else move(end, (end === 'on' ? dial.onHour : dial.offHour) + by);
  };

  function screen() {
    const root = document.createElement('div');
    root.className = 'screen dial-screen';
    const ticks = Array.from({ length: 24 }, (_, h) => {
      const [x1, y1] = at(h, R - 11);
      const [x2, y2] = at(h, R - (h % 6 ? 15 : 19));
      return `<line x1="${x1.toFixed(1)}" y1="${y1.toFixed(1)}" x2="${x2.toFixed(1)}" y2="${y2.toFixed(1)}"/>`;
    }).join('');
    const names = [[0, 'Midnight'], [6, '6 a.m.'], [12, 'Noon'], [18, '6 p.m.']].map(([h, name]) => {
      const [x, y] = at(h, R - 38);
      return `<text x="${x.toFixed(1)}" y="${(y + 4).toFixed(1)}">${name}</text>`;
    }).join('');
    const tab = (end, sign) => `<g class="tab tab-${end}" data-end="${end}"><circle class="grab" r="24"/><circle class="knob" r="13"/><text y="5">${sign}</text></g>`;
    const row = (end, title) => `<div class="dial-row"><span>${title}</span>
      <button class="btn" data-step="${end}" data-by="-1" aria-label="${title} an hour earlier">−</button>
      <strong data-hour="${end}"></strong>
      <button class="btn" data-step="${end}" data-by="1" aria-label="${title} an hour later">+</button></div>`;
    root.innerHTML = `<div class="screen-head"><h2>Lamp timer</h2></div>
      <div class="screen-body">
        <svg class="dial-ring" viewBox="-120 -120 240 240" aria-hidden="true">
          <circle class="track" r="${R}"/><path class="lit"/><g class="ticks">${ticks}</g><g class="names">${names}</g>
          <line class="now" y2="${-(R - 44)}"/>
          ${tab('on', '☀')}${tab('off', '☾')}
        </svg>
        <p class="dial-says" data-says></p>
        ${row('on', 'Lamp on')}${row('off', 'Lamp off')}
        <button class="btn wide" data-always>Lamp on all day</button>
      </div>
      <div class="screen-foot"><button class="btn primary" data-done>Done</button></div>`;

    const ring = root.querySelector('.dial-ring');
    let dragging = '';
    const hourUnder = (event) => {
      const box = ring.getBoundingClientRect();
      const angle = Math.atan2(event.clientX - (box.left + box.width / 2), -(event.clientY - (box.top + box.height / 2)));
      return Math.round((angle / (2 * Math.PI)) * 24);
    };
    ring.addEventListener('pointerdown', (event) => {
      const tabUnder = event.target.closest('[data-end]');
      if (!tabUnder) return;
      dragging = tabUnder.dataset.end;
      ring.setPointerCapture(event.pointerId);
      event.preventDefault();
    });
    ring.addEventListener('pointermove', (event) => { if (dragging) move(dragging, hourUnder(event)); });
    for (const kind of ['pointerup', 'pointercancel']) ring.addEventListener(kind, () => { dragging = ''; });
    root.addEventListener('click', (event) => {
      const button = event.target.closest('button');
      if (!button) return;
      if (button.dataset.step) step(button.dataset.step, Number(button.dataset.by));
      else if ('always' in button.dataset) set('dial off');
      else if ('done' in button.dataset) app.game.back();
    });

    let shown = '';
    const update = (ui) => {
      const { dial, clock } = ui.view;
      if (!dial) return;
      const key = `${dial.alwaysOn} ${dial.onHour} ${dial.offHour} ${clock.minute}`;
      if (key === shown) return;
      shown = key;
      root.querySelector('.lit').setAttribute('d', arc(dial));
      for (const end of ['on', 'off']) {
        const hour = end === 'on' ? dial.onHour : dial.offHour;
        const [x, y] = at(dial.alwaysOn ? FIRST[end] : hour);
        const node = root.querySelector(`.tab-${end}`);
        node.setAttribute('transform', `translate(${x.toFixed(1)} ${y.toFixed(1)})`);
        node.classList.toggle('idle', dial.alwaysOn);
        root.querySelector(`[data-hour="${end}"]`).textContent = dial.alwaysOn ? '–' : hourText(hour);
      }
      root.querySelector('.now').setAttribute('transform', `rotate(${(clock.minute % 1440) / 4})`);
      const lit = litHours(dial);
      root.querySelector('[data-says]').textContent = dial.alwaysOn ? 'The lamp is on all day and all night'
        : `${lit} hours of light, ${24 - lit} of dark`;
      root.querySelector('[data-always]').disabled = dial.alwaysOn;
    };

    return { el: root, region: 'room', escapes: true, putDown: true, opened(ui) { shown = ''; update(ui); }, update };
  }

  return {
    screens: typeof document === 'undefined' ? {} : { dial: screen() },
    scenes: {
      closet(scene) {
        return {
          ...scene,
          // Under the dark that parts/dark.js lays over the place, so the timer dims with the rest.
          build: () => {
            const made = scene.build();
            const layer = '<g data-part="timer"></g>';
            return made.includes('<rect class="veil"') ? made.replace('<rect class="veil"', `${layer}<rect class="veil"`) : `${made}${layer}`;
          },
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
            return [...list, { id: 'timer', name: 'Lamp timer', box: [TIMER.x - 8, TIMER.y - 4, TIMER.w + 16, TIMER.h + 12], chipAt: [TIMER.x + 20, TIMER.y - 8], verb: 'Set', mode: 'tap', onTap: () => app.game.open('dial') }];
          },
        };
      },
    },
  };
}
