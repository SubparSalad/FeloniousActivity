// Small made-up noises for the hand games on the line and in the jars: no sound files,
// so a try-out page and the game make the same ones. play(name) after any touch.

// level() is how loud the player wants them, 0 to 1.
export function createHandSounds(level = () => 1) {
  let audio = null;
  let noise = null;

  function ready() {
    const Context = window.AudioContext || window.webkitAudioContext;
    if (!audio && Context) {
      try { audio = new Context(); } catch (error) { return false; }
      noise = audio.createBuffer(1, audio.sampleRate, audio.sampleRate);
      const data = noise.getChannelData(0);
      for (let i = 0; i < data.length; i += 1) data[i] = Math.random() * 2 - 1;
    }
    if (audio && audio.state !== 'running') audio.resume().catch(() => {});
    return !!audio;
  }

  function envelope(at, loud, length) {
    const gain = audio.createGain();
    gain.gain.setValueAtTime(0.0001, at);
    gain.gain.exponentialRampToValueAtTime(Math.max(0.0001, loud * level()), at + 0.005);
    gain.gain.exponentialRampToValueAtTime(0.0001, at + length);
    gain.connect(audio.destination);
    return gain;
  }

  // A burst of hiss through a filter: rustles, crackles, pours.
  function hiss(delay, length, from, to, level, q = 1) {
    const at = audio.currentTime + delay;
    const source = audio.createBufferSource();
    source.buffer = noise;
    const filter = audio.createBiquadFilter();
    filter.type = 'bandpass';
    filter.Q.value = q;
    filter.frequency.setValueAtTime(from, at);
    filter.frequency.exponentialRampToValueAtTime(to, at + length);
    source.connect(filter).connect(envelope(at, level, length));
    source.start(at, Math.random() * 0.5, length + 0.05);
  }

  // A note that slides: knocks, pops, the creak of a stem.
  function tone(delay, length, from, to, level, type = 'sine') {
    const at = audio.currentTime + delay;
    const source = audio.createOscillator();
    source.type = type;
    source.frequency.setValueAtTime(from, at);
    source.frequency.exponentialRampToValueAtTime(to, at + length);
    source.connect(envelope(at, level, length));
    source.start(at);
    source.stop(at + length + 0.05);
  }

  const NOISES = {
    Rustle: () => { hiss(0, 0.16, 2600, 4200, 0.12); hiss(0.08, 0.14, 3400, 2200, 0.07); },
    Clip: () => { hiss(0, 0.03, 3000, 2500, 0.3, 4); tone(0.01, 0.07, 900, 500, 0.12, 'triangle'); },
    Creak: () => { tone(0, 0.11, 170, 240, 0.09, 'sawtooth'); hiss(0.02, 0.07, 900, 1400, 0.06, 6); },
    Snap: () => { hiss(0, 0.045, 4200, 1800, 0.7, 2); tone(0, 0.06, 1400, 200, 0.25, 'square'); },
    Crumble: () => { for (let i = 0; i < 9; i += 1) hiss(i * 0.028 + Math.random() * 0.02, 0.025, 5200, 3000, 0.14, 3); },
    Tick: () => tone(0, 0.03, 2100, 1900, 0.05),
    Settle: () => { tone(0, 0.12, 320, 140, 0.18, 'triangle'); hiss(0, 0.05, 1200, 700, 0.08); },
    Pour: () => { for (let i = 0; i < 3; i += 1) { hiss(i * 0.025, 0.04, 1500 + Math.random() * 1400, 900, 0.09, 2); tone(i * 0.025, 0.04, 260 + Math.random() * 120, 150, 0.06, 'triangle'); } },
    Squish: () => { hiss(0, 0.18, 700, 300, 0.14, 1.5); tone(0, 0.14, 130, 80, 0.07); },
    Crackle: () => { for (let i = 0; i < 6; i += 1) hiss(i * 0.02 + Math.random() * 0.015, 0.018, 4800, 3200, 0.18, 4); },
    Pop: () => { tone(0, 0.09, 420, 110, 0.35); hiss(0.02, 0.25, 800, 2600, 0.06, 0.8); },
    Clink: () => { tone(0, 0.22, 1760, 1720, 0.09); tone(0, 0.16, 2640, 2600, 0.05); },
    Refuse: () => tone(0, 0.18, 170, 130, 0.15, 'square'),
  };

  return {
    wake: ready,
    play(name) { if (NOISES[name] && level() > 0 && ready()) NOISES[name](); },
  };
}
