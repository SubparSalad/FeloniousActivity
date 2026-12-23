// The listening page: every sound in the game, through the game's own mix, so it is as loud and as
// varied here as it is there. Published beside the game's sound files (see Tools/prototype/README.md).

import { createSound } from './sound.js';
import { TAKES } from './sound-takes.js';
import { MUSIC } from './music-takes.js';
import { GROUPS, SPOTS, HOURS, PIECES } from './moments.js';

const sound = createSound({ get: (key) => (key === 'Mute' ? false : 100) });
sound.wakeOn(document);

const KEY = 'felonious-sound-notes';
let marked = {};
try { marked = JSON.parse(localStorage.getItem(KEY)) || {}; } catch { /* a first visit */ }

// The page has no game behind it, so it says where you stand and what hour it is.
let spot = '';
let hour = HOURS[1];
function stand() {
  const [, minute, window] = hour;
  // The open front door is the front door with somebody there, haggling.
  const doorway = spot === 'doorway';
  const caller = doorway ? { status: 'Haggling', customer: 'x', offerCents: 1 } : null;
  const view = { phase: spot ? 'awake' : 'title', closet: { opened: true }, clock: { minute, window }, pot: { planted: true }, door: { caller } };
  sound.scene({ view, spot: (doorway ? 'door' : spot) || 'closet', open: '', still: !spot });
}
stand();

function el(tag, attributes = {}, ...children) {
  const node = document.createElement(tag);
  Object.assign(node, attributes);
  node.append(...children);
  return node;
}

function section(title, ...rows) {
  document.getElementById('list').append(el('section', {}, el('h2', { textContent: title }), ...rows));
}

const status = document.getElementById('status');

// The box you tick beside a sound you don't like.
function change(key, what) {
  const box = el('input', { type: 'checkbox', checked: Boolean(marked[key]) });
  box.setAttribute('aria-label', `Change: ${what}`);
  box.addEventListener('change', () => {
    if (box.checked) marked[key] = true; else delete marked[key];
    try { localStorage.setItem(KEY, JSON.stringify(marked)); } catch { /* kept for this visit only */ }
    status.textContent = '';
  });
  return el('label', {}, box, 'change');
}

for (const [title, sounds] of GROUPS) {
  section(title, ...sounds.map(([key, what]) => {
    const [name, detail] = key.split(':');
    const count = TAKES[name].takes;
    const button = el('button', { type: 'button' }, what, el('small', { textContent: count > 1 ? `${count} versions: tap again for another` : 'One version' }));
    button.addEventListener('click', () => {
      button.classList.add('playing');
      setTimeout(() => button.classList.remove('playing'), 500);
      sound.play(name, detail);
    });
    return el('div', { className: 'row' }, button, change(key, what));
  }));
}

const places = SPOTS.map(([id, what]) => {
  const button = el('button', { type: 'button', textContent: what });
  button.addEventListener('click', () => {
    spot = spot === id ? '' : id;
    places.forEach((other) => other.classList.toggle('playing', other === button && Boolean(spot)));
    stand();
  });
  return button;
});
const hours = HOURS.map((choice) => {
  const button = el('button', { type: 'button', textContent: choice[0] });
  button.setAttribute('aria-pressed', String(choice === hour));
  button.addEventListener('click', () => {
    hour = choice;
    hours.forEach((other) => other.setAttribute('aria-pressed', String(other === button)));
    stand();
  });
  return button;
});
const hourRow = el('div', { className: 'hours' }, ...hours);
hourRow.setAttribute('role', 'group');
hourRow.setAttribute('aria-label', 'Hour');
section('Standing somewhere', el('p', { className: 'quiet', textContent: 'Tap a place to stand there, and again to leave. These run on until you do.' }), hourRow, ...places.map((button) => el('div', { className: 'row' }, button)));

// The music plays by itself here, not through the game's mix, so it is louder than in the game.
section('The music', el('p', { className: 'quiet', textContent: 'Much quieter in the game, where a piece comes now and then and the room is quiet in between.' }), ...PIECES.map(([name, what]) => {
  const player = el('audio', { controls: true, preload: 'none', src: `music/${MUSIC[name].file}` });
  player.setAttribute('aria-label', what);
  return el('div', { className: 'row' }, el('div', { className: 'piece' }, what, player), change(`Music:${name}`, what));
}));

document.getElementById('copy').addEventListener('click', async () => {
  const wrong = [...GROUPS.flatMap(([, sounds]) => sounds), ...PIECES.map(([name, what]) => [`Music:${name}`, what])].filter(([key]) => marked[key]).map(([key, what]) => `${what} [${key}]`);
  const text = wrong.length ? ['Sounds to change:', ...wrong].join('\n') : 'The sounds are fine as they are.';
  const box = document.getElementById('text');
  box.value = text;
  try {
    await navigator.clipboard.writeText(text);
    status.textContent = 'Copied. Paste it to Claude.';
  } catch {
    box.hidden = false;
    box.select();
    status.textContent = 'Copying was refused. Press and hold the text below to copy it.';
  }
});
