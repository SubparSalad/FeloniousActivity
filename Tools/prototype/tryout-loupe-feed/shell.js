// The try-out page's frame: a tab for each hand game, a button for each way of doing it,
// and the few things both games borrow from the page (a note, a sound, a buzz).

import * as loupe from './loupe-stand.js';
import * as feed from './feed-stand.js';

const GAMES = { loupe: { label: 'Loupe', stand: loupe }, feed: { label: 'Feeding', stand: feed } };
const TONES = { Snip: [900, 0.05], PotDrips: [320, 0.09], Paper: [520, 0.06], PickUp: [440, 0.06], Nick: [160, 0.12] };

const $ = (id) => document.getElementById(id);
const picked = Object.fromEntries(Object.entries(GAMES).map(([key, { stand }]) => [key, (stand.VARIANTS.find((v) => v.pick) || stand.VARIANTS[0]).id]));
let game = location.hash === '#feed' ? 'feed' : 'loupe';
let mounted = null;
let noteTimer = 0;
let audio = null;

const tools = {
  toast(text) {
    const note = $('note');
    note.textContent = text;
    note.hidden = false;
    clearTimeout(noteTimer);
    noteTimer = setTimeout(() => { note.hidden = true; }, 2600);
  },
  sound(name) {
    const tone = TONES[name];
    if (!tone) return;
    try {
      audio = audio || new AudioContext();
      const [pitch, seconds] = tone;
      const osc = audio.createOscillator();
      const gain = audio.createGain();
      osc.frequency.value = pitch;
      gain.gain.setValueAtTime(0.06, audio.currentTime);
      gain.gain.exponentialRampToValueAtTime(0.001, audio.currentTime + seconds);
      osc.connect(gain).connect(audio.destination);
      osc.start();
      osc.stop(audio.currentTime + seconds);
    } catch { /* a phone with sound off still plays */ }
  },
  buzz() { if (navigator.vibrate) navigator.vibrate(12); },
};

function chips(node, list, chosen, onPick) {
  node.replaceChildren(...list.map(({ id, label }) => {
    const button = document.createElement('button');
    button.type = 'button';
    button.dataset.id = id;
    button.textContent = label;
    button.setAttribute('aria-pressed', String(id === chosen));
    button.addEventListener('click', () => onPick(id));
    return button;
  }));
}

function show() {
  if (mounted) mounted.destroy();
  $('stage').replaceChildren();
  $('note').hidden = true;
  const { stand } = GAMES[game];
  chips($('tabs'), Object.entries(GAMES).map(([id, { label }]) => ({ id, label })), game, (id) => { game = id; location.hash = id; show(); });
  chips($('variants'), stand.VARIANTS.map((v) => ({ id: v.id, label: `${v.id}: ${v.label}${v.pick ? ' ★' : ''}` })), picked[game], (id) => { picked[game] = id; show(); });
  mounted = stand.mount($('stage'), picked[game], tools);
}

show();
