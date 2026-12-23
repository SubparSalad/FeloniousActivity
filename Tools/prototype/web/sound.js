// Placeholder sounds, made on the spot from tones and noise, so the page needs
// no sound files. They follow the recipes in Tools/make-placeholder-sounds.py
// loosely: each regular's knock keeps its own rhythm, because the rhythm is
// how you know who is outside.
//
// Browsers stay silent until you touch the page, so wakeOn() listens for that.

import { createSamples } from './samples.js';
import { PICKS } from './sound-picks.js';

const KNOCKS = {
  Knock_Lenny: [0, 0.17, 0.6],
  Knock_Kai: [0, 0.145, 0.285],
  Knock_Nadia: [0, 0.26, 0.52],
  Knock_Generic: [0, 0.2, 0.4],
};

export function createSound(settings, picks = PICKS) {
  const samples = createSamples(picks); // recordings that replace some of the tones
  let audio = null;
  let master = null;
  let groups = {};
  let noiseBuffer = null;
  let hum = null;
  let pour = null;

  function wake() {
    if (!audio) begin();
    // "suspended" in most browsers, and "interrupted" on an iPhone after a call.
    if (audio && audio.state !== 'running') audio.resume().catch(() => {}); // too early: the next touch tries again
  }

  function begin() {
    const Context = window.AudioContext || window.webkitAudioContext;
    if (!Context) return;
    try {
      audio = new Context();
    } catch (error) {
      audio = null;
      return;
    }
    master = audio.createGain();
    master.connect(audio.destination);
    for (const name of ['Cues', 'Effects', 'Background']) {
      groups[name] = audio.createGain();
      groups[name].connect(master);
    }
    noiseBuffer = audio.createBuffer(1, audio.sampleRate, audio.sampleRate);
    const data = noiseBuffer.getChannelData(0);
    for (let i = 0; i < data.length; i += 1) data[i] = Math.random() * 2 - 1;
    volumes();
    samples.load(audio);
  }

  function volumes() {
    if (!audio) return;
    master.gain.value = settings.get('MasterVolume') / 100;
    groups.Cues.gain.value = settings.get('CuesVolume') / 100;
    groups.Effects.gain.value = settings.get('EffectsVolume') / 100;
    groups.Background.gain.value = settings.get('BackgroundVolume') / 100;
  }

  // One tone that fades out.
  function tone(group, { at = 0, from, to = from, long = 0.1, loud = 0.2, shape = 'sine' }) {
    const start = audio.currentTime + at;
    const wave = audio.createOscillator();
    const level = audio.createGain();
    wave.type = shape;
    wave.frequency.setValueAtTime(from, start);
    wave.frequency.exponentialRampToValueAtTime(Math.max(20, to), start + long);
    level.gain.setValueAtTime(0.0001, start);
    level.gain.exponentialRampToValueAtTime(loud, start + Math.min(0.008, long / 4));
    level.gain.exponentialRampToValueAtTime(0.0001, start + long);
    wave.connect(level).connect(groups[group]);
    wave.start(start);
    wave.stop(start + long + 0.02);
  }

  // A puff of filtered noise: soil, scissors, plastic, paper.
  function puff(group, { at = 0, long = 0.12, loud = 0.2, pitch = 1200, width = 1, kind = 'bandpass' }) {
    const start = audio.currentTime + at;
    const source = audio.createBufferSource();
    source.buffer = noiseBuffer;
    source.loop = true;
    const filter = audio.createBiquadFilter();
    filter.type = kind;
    filter.frequency.value = pitch;
    filter.Q.value = width;
    const level = audio.createGain();
    level.gain.setValueAtTime(0.0001, start);
    level.gain.exponentialRampToValueAtTime(loud, start + Math.min(0.02, long / 4));
    level.gain.exponentialRampToValueAtTime(0.0001, start + long);
    source.connect(filter).connect(level).connect(groups[group]);
    source.start(start, Math.random() * 0.5);
    source.stop(start + long + 0.02);
  }

  function knock(at, loud) {
    if (samples.start('KnockOne', groups, at, loud)) return;
    tone('Cues', { at, from: 190, to: 95, long: 0.09, loud: 0.5 * loud, shape: 'triangle' });
    puff('Cues', { at, long: 0.05, loud: 0.3 * loud, pitch: 420, width: 0.8 });
  }

  const SOUNDS = {
    PhoneBuzz: () => {
      for (const at of [0, 0.42]) {
        tone('Cues', { at, from: 182, long: 0.3, loud: 0.16, shape: 'sawtooth' });
        tone('Cues', { at, from: 91, long: 0.3, loud: 0.12, shape: 'square' });
      }
    },
    Knock: (name) => (KNOCKS[name] || KNOCKS.Knock_Generic).forEach((at, i) => knock(at, i === 2 ? 1 : 0.85)),
    ScaleBeep: () => tone('Effects', { from: 2900, long: 0.11, loud: 0.12 }),
    PotDrips: () => [0, 0.22, 0.5].forEach((at) => tone('Effects', { at, from: 900, to: 1500, long: 0.07, loud: 0.16 })),
    Sprout: () => { puff('Effects', { long: 0.05, loud: 0.3, pitch: 3200, width: 3 }); tone('Effects', { at: 0.05, from: 520, to: 880, long: 0.22, loud: 0.09 }); },
    Yawn: () => { tone('Effects', { from: 240, to: 330, long: 0.5, loud: 0.05, shape: 'triangle' }); tone('Effects', { at: 0.45, from: 330, to: 130, long: 0.9, loud: 0.06, shape: 'triangle' }); puff('Effects', { long: 1.3, loud: 0.05, pitch: 700 }); },
    Chain: () => [0, 0.05, 0.09, 0.16].forEach((at) => tone('Effects', { at, from: 2100 + at * 6000, long: 0.09, loud: 0.09, shape: 'square' })),
    Creak: () => tone('Effects', { from: 210, to: 320, long: 0.5, loud: 0.05, shape: 'sawtooth' }),
    DoorClose: () => { tone('Effects', { from: 130, to: 60, long: 0.18, loud: 0.5 }); puff('Effects', { long: 0.08, loud: 0.25, pitch: 300 }); },
    Cash: () => [0, 0.08, 0.16, 0.25].forEach((at) => puff('Effects', { at, long: 0.07, loud: 0.22, pitch: 3800, width: 1.4 })),
    Soil: () => [0, 0.14, 0.3, 0.44].forEach((at) => puff('Effects', { at, long: 0.2, loud: 0.22, pitch: 620, width: 0.6 })),
    Pat: () => [0, 0.16].forEach((at) => puff('Effects', { at, long: 0.08, loud: 0.3, pitch: 260, width: 0.7 })),
    PickUp: () => puff('Effects', { long: 0.06, loud: 0.14, pitch: 1500 }),
    PutDown: () => tone('Effects', { from: 170, to: 90, long: 0.08, loud: 0.25 }),
    Paper: () => puff('Effects', { long: 0.16, loud: 0.14, pitch: 4200, width: 0.8 }),
    Buds: () => [0, 0.03].forEach((at) => puff('Effects', { at, long: 0.04, loud: 0.16, pitch: 1900, width: 2 })),
    Seal: () => { puff('Effects', { long: 0.28, loud: 0.2, pitch: 5200, width: 1.5 }); tone('Effects', { at: 0.27, from: 760, to: 420, long: 0.05, loud: 0.15 }); },
    Snip: () => { puff('Effects', { long: 0.03, loud: 0.35, pitch: 5200, width: 2 }); puff('Effects', { at: 0.055, long: 0.03, loud: 0.3, pitch: 3600, width: 2 }); },
    Nick: () => { puff('Effects', { long: 0.05, loud: 0.3, pitch: 900, width: 1 }); tone('Effects', { from: 160, to: 110, long: 0.12, loud: 0.12, shape: 'triangle' }); },
    Tap: () => tone('Effects', { from: 660, long: 0.035, loud: 0.05 }),
    Refuse: () => tone('Effects', { from: 150, to: 130, long: 0.07, loud: 0.12, shape: 'triangle' }),
    // The rewards: the sum counting up, a step ticked off, the plant in a new stage.
    Tally: () => [0, 0.09, 0.18, 0.27].forEach((at, i) => tone('Effects', { at, from: 880 + i * 147, long: 0.05, loud: 0.05 })),
    StepDone: () => { tone('Effects', { from: 660, long: 0.05, loud: 0.06 }); tone('Effects', { at: 0.07, from: 990, long: 0.09, loud: 0.06 }); },
    Grow: () => [0, 0.12, 0.24].forEach((at, i) => tone('Effects', { at, from: [523, 659, 784][i], long: 0.2, loud: 0.06, shape: 'triangle' })),
    ChainTick: () => tone('Effects', { from: 1500, long: 0.025, loud: 0.05, shape: 'square' }),
  };

  return {
    // Only a touch may start the sound. A mouse or a key counts as it goes down, a finger as it
    // lifts, and a screen reader may send nothing but the click.
    wakeOn(target) {
      for (const type of ['pointerdown', 'pointerup', 'touchend', 'keydown', 'click']) target.addEventListener(type, wake, true);
    },
    volumes,
    play(name, detail) {
      if (!audio || audio.state !== 'running' || !SOUNDS[name]) return;
      if (!samples.start(name, groups)) SOUNDS[name](detail);
    },
    // Water running for as long as the can is tipped.
    pouring(on) {
      if (!audio) return;
      if (on && !pour) {
        const source = audio.createBufferSource();
        source.buffer = noiseBuffer;
        source.loop = true;
        const filter = audio.createBiquadFilter();
        filter.type = 'bandpass';
        filter.frequency.value = 1700;
        filter.Q.value = 0.7;
        const level = audio.createGain();
        level.gain.value = 0.0001;
        level.gain.exponentialRampToValueAtTime(0.12, audio.currentTime + 0.12);
        source.connect(filter).connect(level).connect(groups.Effects);
        source.start();
        pour = { source, level };
      } else if (!on && pour) {
        pour.level.gain.setTargetAtTime(0.0001, audio.currentTime, 0.05);
        pour.source.stop(audio.currentTime + 0.3);
        pour = null;
      }
    },
    // The lamp hums, louder when you stand at the open closet.
    room(level) {
      if (!audio) return;
      if (!hum) {
        const wave = audio.createOscillator();
        wave.type = 'triangle';
        wave.frequency.value = 120;
        const gain = audio.createGain();
        gain.gain.value = 0;
        wave.connect(gain).connect(groups.Background);
        wave.start();
        hum = gain;
      }
      hum.gain.setTargetAtTime(level, audio.currentTime, 0.25);
    },
    // Ends everything when you leave the page. An iPhone takes the sound away then, and often never
    // gives the same one back (WebKit bugs 276016 and 291892), so the next touch makes a new one.
    stop() {
      if (!audio) return;
      audio.close().catch(() => {});
      audio = null;
      hum = null;
      pour = null;
    },
  };
}

// The phone in the player's hand can buzz too, on the browsers that allow it.
const BUZZES = {
  PhoneBuzz: [120, 80, 120],
  Knock_Lenny: [40, 110, 40, 330, 60],
  Knock_Kai: [40, 80, 40, 80, 40],
  Knock_Nadia: [40, 190, 40, 190, 40],
  Knock_Generic: [40, 130, 40, 130, 40],
  Small: [12],
  Seal: [10, 40, 24],
  Payday: [14, 50, 14, 50, 26],
};

export function vibrate(settings, name) {
  if (!settings.get('Vibration') || !navigator.vibrate) return;
  try {
    navigator.vibrate(BUZZES[name] || BUZZES.Small);
  } catch (error) {
    // Some browsers refuse inside a frame. The screen and the sound still say it.
  }
}
