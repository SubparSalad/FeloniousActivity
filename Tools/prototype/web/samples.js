// Recordings that stand in for some of the tones in sound.js. sound-picks.js says which files
// play for which sound. A file that hasn't arrived, or that the browser can't read, leaves the tone
// playing, so a missing file never makes the game silent.

export function createSamples(picks) {
  const files = new Map(); // file name -> promise of its bytes, or null
  let context = null;
  let ready = new Map(); // file name -> decoded sound

  return {
    // Called for each new audio context: an iPhone needs a new one after you leave the page.
    load(audio) {
      // Fetched at the first touch, not with the page, so the title screen never waits for a sound.
      for (const { takes } of Object.values(picks)) {
        for (const file of takes) if (!files.has(file)) files.set(file, fetchBytes(file));
      }
      context = audio;
      ready = new Map();
      for (const [file, bytes] of files) {
        bytes.then((data) => {
          if (!data || context !== audio) return;
          const keep = (sound) => { if (context === audio) ready.set(file, sound); };
          // Decoding empties what it is given, so it gets a copy. Older Safari only calls back.
          const decoding = audio.decodeAudioData(data.slice(0), keep, () => {});
          if (decoding) decoding.catch(() => {});
        }).catch(() => {});
      }
    },
    // True if a recording was started, false if sound.js should make its tone.
    start(name, groups, at = 0, loud = 1) {
      const pick = picks[name];
      if (!pick) return false;
      const takes = pick.takes.filter((file) => ready.has(file));
      if (!takes.length) return false;
      const source = context.createBufferSource();
      source.buffer = ready.get(takes[Math.floor(Math.random() * takes.length)]);
      const level = context.createGain();
      level.gain.value = pick.loud * loud;
      source.connect(level).connect(groups[pick.group]);
      source.start(context.currentTime + at);
      return true;
    },
  };
}

async function fetchBytes(file) {
  try {
    const answer = await fetch(new URL(`./sounds/${file}`, import.meta.url));
    return answer.ok ? await answer.arrayBuffer() : null;
  } catch {
    return null;
  }
}
