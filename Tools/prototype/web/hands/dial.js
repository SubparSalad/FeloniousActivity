// The plug-in outlet timer: a 24 hour dial that says when the lamp is on. The
// goal stands over it, with a bar for each dark hour the plant needs, and the
// inner band is your sleep.
//
// 'pegs': drag the two pegs, lamp on and lamp off. A click for every hour, and
// one peg stops an hour short of the other, so they never cross.
// 'pins': sweep your thumb round the ring to push down the hours it's on.


export const VARIANTS = [
  { id: 'pegs', label: 'Two pegs', pick: true },
  { id: 'pins', label: 'Push the pins' },
];

const C = 180;        // the middle of the drawing
const RING = 132;
const SWEEP = 0.6;    // hours a thumb has to turn on the pins: less is a tap that wobbled
const HELP = { pegs: 'Drag the pegs: sun is lamp on, moon is lamp off.', pins: 'Sweep round the ring over the hours the lamp should be on.' };

const wrap = (h) => ((h % 24) + 24) % 24;
const span = (from, to) => wrap(to - from);
const turn = (from, to) => wrap(to - from + 12) - 12; // the short way round, -12 to 12
const clamp = (value, low, high) => Math.max(low, Math.min(high, value));
const clock = (h) => `${String(wrap(h)).padStart(2, '0')}:00`;
// Midnight at the top, clockwise.
const spot = (hour, r) => [C + r * Math.sin((hour / 24) * 2 * Math.PI), C - r * Math.cos((hour / 24) * 2 * Math.PI)];
function arc(from, to, r) {
  const hours = span(from, to);
  if (!hours) return '';
  const [ax, ay] = spot(from, r);
  const [bx, by] = spot(from + hours, r);
  return `M${ax} ${ay}A${r} ${r} 0 ${hours > 12 ? 1 : 0} 1 ${bx} ${by}`;
}

export function createDial(game, { variant } = {}) {
  const pins = variant === 'pins';
  const way = pins ? 'pins' : 'pegs';
  const root = document.createElement('div');
  root.className = `screen hand dial ${way}`;
  const numbers = Array.from({ length: 12 }, (_, i) => {
    const [x, y] = spot(i * 2, 85);
    return `<text x="${x}" y="${y + 4}" text-anchor="middle" class="dial-num">${i * 2}</text>`;
  }).join('');
  const ticks = Array.from({ length: 24 }, (_, h) => {
    const [ax, ay] = spot(h, 98);
    const [bx, by] = spot(h, 104);
    return `<path d="M${ax} ${ay}L${bx} ${by}" class="dial-tick"/>`;
  }).join('');
  const peg = (name, label, icon) => `<g class="dial-peg ${name}" data-peg="${name}" tabindex="0" role="slider" aria-label="${label}" aria-valuemin="0" aria-valuemax="23">
    <circle r="28"/><text text-anchor="middle" y="9">${icon}</text></g>`;
  root.innerHTML = `
    <div class="hand-head"><h2>Outlet timer</h2><button type="button" class="btn quiet hand-done" data-act="done">Done</button><p class="dial-goal" data-at="goal"></p>
      <div class="dial-meter" data-at="meter" aria-hidden="true"></div></div>
    <svg viewBox="0 0 360 360" preserveAspectRatio="xMidYMid meet">
      <circle cx="${C}" cy="${C}" r="170" class="dial-body"/>
      <circle cx="${C}" cy="${C}" r="${RING}" class="dial-track"/>
      <path data-at="lamp" class="dial-lamp"/>
      <g data-at="pins"></g>
      ${ticks}${numbers}
      <path data-at="sleep" class="dial-sleep"/><path data-at="clash" class="dial-clash"/>
      <path data-at="now" class="dial-now"/>
      <text x="${C}" y="${C - 22}" text-anchor="middle" class="dial-small">Dark</text>
      <text x="${C}" y="${C + 16}" text-anchor="middle" class="dial-big" data-at="hours"></text>
      <text x="${C}" y="${C + 40}" text-anchor="middle" class="dial-word" data-at="word"></text>
      ${pins ? '' : peg('on', 'Lamp on hour', '☀') + peg('off', 'Lamp off hour', '☾')}
    </svg>
    <div class="dial-read" aria-live="polite">
      <p class="dial-how" data-at="help"></p>
      <p data-at="times"></p>
      <p data-at="sleeptext"></p>
    </div>`;
  const at = (name) => root.querySelector(`[data-at="${name}"]`);
  const svg = root.querySelector('svg');

  let tuning = null;
  let time = { on: 6, off: 18 };
  let sent = '';
  let hour = 0;
  let bed = 22;
  let up = 7;
  let drag = null;
  let flowers = true;

  const night = () => span(time.off, time.on); // the plant's dark hours
  const enough = () => night() >= tuning.NightHoursNeeded;

  function draw() {
    const { on, off } = time;
    const need = tuning.NightHoursNeeded;
    const dark = night();
    const ok = enough();
    at('lamp').setAttribute('d', pins ? '' : arc(on, off, RING));
    if (pins) {
      at('pins').innerHTML = Array.from({ length: 24 }, (_, h) => {
        const down = span(on, h) < span(on, off);
        const [x, y] = spot(h + 0.5, down ? RING - 7 : RING + 12);
        return `<g transform="translate(${x} ${y}) rotate(${(h + 0.5) * 15})"><rect x="-11" y="-17" width="22" height="34" rx="5" class="dial-pin${down ? ' down' : ''}"/></g>`;
      }).join('');
    } else {
      for (const name of ['on', 'off']) {
        const g = root.querySelector(`[data-peg="${name}"]`);
        const [x, y] = spot(time[name], RING);
        g.setAttribute('transform', `translate(${x} ${y})`);
        g.setAttribute('aria-valuenow', time[name]);
        g.setAttribute('aria-valuetext', clock(time[name]));
      }
    }
    // The hours of your sleep with the lamp on.
    const clash = Array.from({ length: 24 }, (_, h) => h).filter((h) => span(bed, h) < span(bed, up) && span(on, h) < span(on, off));
    at('sleep').setAttribute('d', arc(bed, up, 63));
    at('clash').setAttribute('d', clash.map((h) => arc(h, h + 1, 63)).join(''));
    at('now').setAttribute('d', `M${spot(hour, 100).join(' ')}L${spot(hour, 113).join(' ')}`);
    at('hours').textContent = `${dark} h`;
    at('word').textContent = ok ? '✓ enough' : `${need - dark} more`;
    at('goal').textContent = flowers ? `Give the plant ${need} dark hours` : 'This plant keeps its own clock';
    const meter = at('meter');
    if (meter.childElementCount !== need) meter.replaceChildren(...Array.from({ length: need }, () => document.createElement('i')));
    [...meter.children].forEach((bar, i) => bar.classList.toggle('full', i < dark));
    root.classList.toggle('short', flowers && !ok);
    if (!ok) root.classList.remove('won');
    at('times').textContent = `Lamp ${clock(on)} to ${clock(off)}. ${ok || !flowers ? '' : 'This breaks nights.'}`;
    at('sleeptext').textContent = `Inner band: your sleep, ${span(bed, up)} h. ${clash.length ? `Lamp on for ${clash.length} h of it.` : 'Lamp off all through it.'}`;
  }

  // Moves one setting by whole hours, with a click for each.
  function set(on, off) {
    on = wrap(on);
    off = wrap(off);
    if (on === off || (on === time.on && off === time.off)) return;
    const was = enough();
    time = { on, off };
    game.sound('ChainTick');
    game.buzz();
    draw();
    if (!pins && !was && enough()) cheer();
  }

  // The click of success: the night has just become long enough.
  function cheer() {
    // A beat after the hour's own tick, so it's heard and felt on its own.
    setTimeout(() => { game.sound('StepDone'); game.buzz(); }, 90);
    root.classList.remove('won');
    void root.offsetWidth; // lets the flash play again
    root.classList.add('won');
  }

  function commit(quiet) {
    const command = `timer ${time.on} ${time.off}`;
    if (command === sent) return;
    sent = command;
    if (!quiet) game.sound('PutDown');
    game.send(command);
  }

  // Lets go of whatever the thumb had, without sending anything.
  function drop() {
    drag = null;
    for (const held of root.querySelectorAll('.grip')) held.classList.remove('grip');
  }

  function point(event) {
    const p = new DOMPoint(event.clientX, event.clientY).matrixTransform(svg.getScreenCTM().inverse());
    return { r: Math.hypot(p.x - C, p.y - C), h: wrap((Math.atan2(p.x - C, C - p.y) / (2 * Math.PI)) * 24), x: p.x, y: p.y };
  }

  svg.addEventListener('pointerdown', (event) => {
    if (drag) return;
    const p = point(event);
    const start = { id: event.pointerId, before: { ...time }, last: p.h };
    if (pins) {
      if (p.r < RING - 36 || p.r > RING + 40) return;
      drag = { ...start, first: Math.floor(p.h), turned: 0, offset: p.h - Math.floor(p.h) };
    } else {
      // The nearer peg, if the thumb is close enough to have meant it.
      const near = ['on', 'off'].map((name) => {
        const [x, y] = spot(time[name], RING);
        return { name, d: Math.hypot(p.x - x, p.y - y) };
      }).sort((a, b) => a.d - b.d)[0];
      if (near.d > 46) return;
      drag = { ...start, peg: near.name, lit: span(time.on, time.off) };
      root.querySelector(`[data-peg="${near.name}"]`).classList.add('grip');
      game.sound('PickUp');
    }
    event.preventDefault();
    svg.setPointerCapture(event.pointerId);
  });

  svg.addEventListener('pointermove', (event) => {
    if (!drag || event.pointerId !== drag.id) return;
    const p = point(event);
    if (p.r < 30) return; // too near the middle to tell which way you mean
    const step = turn(drag.last, p.h);
    drag.last = p.h;
    if (drag.peg) {
      // The peg turns as far as your thumb does, from where it stood, so a touch
      // alone moves nothing. It stops an hour short of the other peg.
      const sun = drag.peg === 'on';
      drag.lit = clamp(drag.lit + (sun ? -step : step), -11, 35); // half a turn of give past either stop
      const lit = clamp(Math.round(drag.lit), 1, 23);
      if (sun) set(time.off - lit, time.off);
      else set(time.on, time.on + lit);
      return;
    }
    drag.turned = clamp(drag.turned + step, -22.9, 22.9);
    if (!drag.swept && Math.abs(drag.turned) < SWEEP) return; // a plain tap changes nothing
    const reached = Math.floor(drag.offset + drag.turned);
    if (reached === 0 && !drag.swept) return;
    drag.swept = true;
    if (reached >= 0) set(drag.first, drag.first + reached + 1);
    else set(drag.first + reached, drag.first + 1);
  });

  function release(event) {
    if (!drag || event.pointerId !== drag.id) return;
    const { before, swept } = drag;
    drop();
    // The phone took the touch for something of its own: nothing was meant by it.
    if (event.type === 'pointercancel') {
      time = before;
      draw();
      return;
    }
    if (pins && !swept) at('help').textContent = 'Keep your thumb down and sweep round.';
    // The pins cheer as you lift: a sweep starts short, which reads as a long night.
    const won = pins && span(before.off, before.on) < tuning.NightHoursNeeded && enough();
    if (won) cheer();
    commit(won);
  }
  svg.addEventListener('pointerup', release);
  svg.addEventListener('pointercancel', release);

  svg.addEventListener('keydown', (event) => {
    const g = event.target.closest('[data-peg]');
    const by = { ArrowRight: 1, ArrowUp: 1, ArrowLeft: -1, ArrowDown: -1 }[event.key];
    if (!g || !by) return;
    event.preventDefault();
    if (g.dataset.peg === 'on') set(time.on + by, time.off);
    else set(time.on, time.off + by);
    commit();
  });

  function read(ui) {
    tuning = ui.rules.tuning;
    hour = ui.view.clock?.hour ?? 0;
      flowers = ui.view.plant?.byLight ?? true; // an autoflower keeps its own clock
    bed = ui.rules.nightStartHour ?? 22;
    up = ui.rules.wakeUpHour ?? 7;
    if (!drag) {
      time = { ...ui.view.timer };
      sent = `timer ${time.on} ${time.off}`;
    }
    draw();
  }

  root.querySelector('[data-act="done"]').addEventListener('click', () => game.close());

  return {
    el: root,
    region: 'full',
    opened(ui) {
      // Every visit starts clean: nothing held, no old message, no flash.
      drop();
      at('help').textContent = HELP[way];
      root.classList.remove('won');
      root.scrollTop = 0;
      read(ui);
    },
    update: read,
    closed: drop,
    get state() { return { ...time, dark: night() }; },
  };
}
