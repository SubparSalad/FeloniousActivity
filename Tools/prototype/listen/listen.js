// The listening page: each moment in the game, its old made-up tone and the recordings on offer.
// Published beside the game's own sound.js, samples.js, sound-picks.js and sounds/.

import { createSound } from './sound.js';
import { PICKS } from './sound-picks.js';
import { MOMENTS } from './moments.js';

const tones = createSound({ get: () => 100 }, {}); // {} means no recordings: the old tones
tones.wakeOn(document);

const KEY = 'felonious-sound-choices';
let saved = {};
try { saved = JSON.parse(localStorage.getItem(KEY)) || {}; } catch { /* a first visit */ }

let audio = null;
const decoded = new Map(); // file -> promise of the sound

function load(file) {
  if (!decoded.has(file)) {
    const got = fetch(`sounds/${file}`)
      .then((answer) => (answer.ok ? answer.arrayBuffer() : Promise.reject(new Error(answer.status))))
      .then((data) => new Promise((done, failed) => {
        const old = audio.decodeAudioData(data, done, failed);
        if (old) old.catch(() => {});
      }));
    got.catch(() => decoded.delete(file)); // try again on the next tap
    decoded.set(file, got);
  }
  return decoded.get(file);
}

// Plays one recording at the loudness the game would use, in the moment's rhythm.
async function playClip(moment, clip) {
  // Made and woken inside the tap, or an iPhone keeps it silent.
  audio ||= new (window.AudioContext || window.webkitAudioContext)();
  audio.resume().catch(() => {});
  const file = clip.takes[clip.next % clip.takes.length];
  clip.next += 1;
  const sound = await load(file);
  const loud = PICKS[moment.slot]?.loud ?? 1;
  (moment.beats || [0]).forEach((at, i) => {
    const source = audio.createBufferSource();
    source.buffer = sound;
    const level = audio.createGain();
    level.gain.value = loud * (moment.beats && i < 2 ? 0.85 : 1); // the last knock is the hardest
    source.connect(level).connect(audio.destination);
    source.start(audio.currentTime + at);
  });
}

function el(tag, attributes = {}, ...children) {
  const node = document.createElement(tag);
  Object.assign(node, attributes);
  node.append(...children);
  return node;
}

function flash(button) {
  button.classList.add('playing');
  setTimeout(() => button.classList.remove('playing'), 500);
}

const status = document.getElementById('status');

function choice(moment, value, label) {
  const input = el('input', { type: 'radio', name: moment.slot, value, checked: (saved[moment.slot] ?? moment.mine) === value });
  input.addEventListener('change', () => {
    saved[moment.slot] = value;
    try { localStorage.setItem(KEY, JSON.stringify(saved)); } catch { /* kept for this visit only */ }
    status.textContent = '';
  });
  input.setAttribute('aria-label', `Choose ${label} for ${moment.name}`);
  return el('label', {}, input, 'choose');
}

for (const moment of MOMENTS) {
  const section = el('section', {}, el('h2', { textContent: moment.name }));
  if (moment.note) section.append(el('p', { className: 'quiet', textContent: moment.note }));

  const tone = el('button', { type: 'button' }, moment.tone ? 'Old made-up tone' : 'Nothing');
  if (moment.tone) tone.addEventListener('click', () => { flash(tone); tones.play(...moment.tone); });
  else tone.append(el('small', { textContent: 'The game has no sound here yet' }));
  tone.disabled = !moment.tone;
  section.append(el('div', { className: 'row' }, tone, choice(moment, 'tone', moment.tone ? 'the old tone' : 'nothing')));

  for (const clip of moment.clips) {
    clip.next = 0;
    const button = el('button', { type: 'button' }, clip.name);
    const small = el('small', {}, `by ${clip.by}${clip.takes.length > 1 ? `, ${clip.takes.length} takes: tap again for the next` : ''}`);
    button.append(small);
    if (moment.mine === clip.id) button.append(el('small', { className: 'mine', textContent: PICKS[moment.slot]?.takes.includes(clip.takes[0]) ? 'My pick, and in the game now' : 'My pick' }));
    button.addEventListener('click', () => {
      flash(button);
      playClip(moment, clip).catch(() => { status.textContent = `${clip.name} didn't load. Tap it again.`; });
    });
    section.append(el('div', { className: 'row' }, button, choice(moment, clip.id, clip.name)));
  }
  document.getElementById('list').append(section);
}

document.getElementById('copy').addEventListener('click', async () => {
  const lines = MOMENTS.map((moment) => {
    const value = saved[moment.slot] ?? moment.mine;
    const clip = moment.clips.find((one) => one.id === value);
    const name = clip ? `${clip.name} [${clip.id}]` : moment.tone ? 'the old tone' : 'nothing';
    return `${moment.name}: ${name}${value === moment.mine ? '' : ' (changed)'}`;
  });
  const text = ['Sound choices:', ...lines].join('\n');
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
