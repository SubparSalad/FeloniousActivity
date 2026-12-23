// The try-out page: the two hand games on a pretend core (standin.js). What a slice needs
// from the page is the same little `game` object the real one hands its screens.

import { createLine, VARIANTS as LINE } from './line.js';
import { createJars, VARIANTS as JARS } from './jars.js';
import { createHandSounds } from './handsounds.js';
import { createStandin } from './standin.js';

const core = createStandin();
const sounds = createHandSounds();
const $ = (selector) => document.querySelector(selector);
const WHY = { TrayEmpty: 'Nothing left in the tray', JarFull: 'That jar is full', NotHung: 'It isn’t hanging' };
const BUZZ = { Small: [12], Snap: [35], Creak: [6], Soft: [6], Pop: [18, 30, 8] };
let dampTray = false;
let tab = 'line';
let quiet = 0;

function say(words) {
  const at = $('#say');
  at.textContent = words;
  at.hidden = false;
  clearTimeout(quiet);
  quiet = setTimeout(() => { at.hidden = true; }, 1600);
}

const game = {
  send(command) {
    const reply = core.send(command);
    if (reply.ok) queueMicrotask(draw);
    return reply;
  },
  sound: (name) => sounds.play(name),
  buzz(name = 'Small') { if (navigator.vibrate) { try { navigator.vibrate(BUZZ[name] || BUZZ.Small); } catch (error) { /* a frame may refuse */ } } },
  refuse(why) { sounds.play('Refuse'); say(WHY[why] || why); },
};

const screens = { line: createLine(game), jars: createJars(game) };
const variants = { line: LINE, jars: JARS };
const chosen = {};
const ui = () => ({ view: core.view, rules: { tuning: {} } });

function draw() {
  screens[tab].update(ui());
  $('[data-act="skip"]').title = `Hour ${core.view.clock.hour}`;
}

function show(next) {
  if (screens[tab].el.isConnected) screens[tab].closed();
  tab = next;
  $('#stage').replaceChildren(screens[tab].el);
  for (const button of document.querySelectorAll('[data-tab]')) button.setAttribute('aria-pressed', String(button.dataset.tab === tab));
  screens[tab].opened(ui());
}

function drawWays() {
  const list = Object.entries(variants[tab]).map(([action, ways]) => `<h3>${ways.title}</h3><div class="choices">${ways.options.map((way) => {
    const picked = (chosen[`${tab}.${action}`] || ways.options.find((o) => o.pick).key) === way.key;
    return `<button class="btn" data-way="${action}" data-key="${way.key}" aria-pressed="${picked}">${way.pick ? '★ ' : ''}${way.name}</button>`;
  }).join('')}</div>`).join('');
  const trayChoice = tab === 'jars' ? `<h3>The tray (starts over)</h3><div class="choices"><button class="btn" data-tray="" aria-pressed="${!dampTray}">Buds taken down at the snap</button><button class="btn" data-tray="damp" aria-pressed="${dampTray}">Buds taken down too early</button></div>` : '';
  $('#ways').innerHTML = `<p class="dim">★ is my pick. Try each, then tell me which felt best.</p>${list}${trayChoice}`;
}

function ways(open) {
  if (open) drawWays();
  $('#ways').hidden = !open;
  $('[data-act="ways"]').setAttribute('aria-expanded', String(open));
}

function again() {
  screens[tab].closed();
  core.send(`reset ${dampTray ? 'damp' : ''}`);
  for (const screen of Object.values(screens)) screen.forget();
  screens[tab].opened(ui());
}

// A finger lifting is what lets a phone browser start sound, so both ends of a touch try.
for (const type of ['pointerdown', 'pointerup']) document.addEventListener(type, () => sounds.wake(), { capture: true });
document.addEventListener('click', (event) => {
  const button = event.target.closest('button');
  if (!button) return;
  const { tab: to, act, way, key, tray } = button.dataset;
  if (to) { ways(false); show(to); }
  else if (act === 'ways') ways($('#ways').hidden);
  else if (act === 'skip') { game.send('skip 3'); say(`Three hours later (hour ${core.view.clock.hour})`); }
  else if (act === 'again') { ways(false); again(); }
  else if (way) { chosen[`${tab}.${way}`] = key; screens[tab].use(way, key); drawWays(); }
  else if (tray !== undefined) { dampTray = tray === 'damp'; again(); drawWays(); }
});

window.hands = { core, screens, show }; // for the test
show('line');
