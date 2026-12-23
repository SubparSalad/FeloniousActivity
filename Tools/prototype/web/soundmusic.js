// The music: now and then a piece plays for a while, then the room is quiet again. Which piece goes with
// the moment is pieceFor. When it plays is decided each time the page draws, by the clock: no timers.
//
// Only the piece that is needed is fetched, when it is about to play, and only one is kept ready.

const ROUNDS = 2;       // how many times round a piece goes before it fades
const FADE_OUT = 4;     // at the end of a spell, and when another piece takes over
const HUSH = 0.6;       // for a pause card, the night or the title
const FADE_IN = 2;      // music comes in softly
const GAP = 2;          // the quiet between one piece and another that takes over
const FIRST = [15, 30]; // seconds before the first spell
const REST = [60, 150]; // seconds of quiet between spells
const RETRY = 30;       // after a file that didn't arrive

// The piece for a moment of the game, or '' for none.
export function pieceFor(now) {
  if (!now || now.phase !== 'awake' || now.still) return '';
  if (now.rentDay) return 'rent';
  if (now.hour >= 22 || now.hour < 7) return 'night';
  if (now.hour >= 18) return 'neighbor';
  return 'day';
}

export function createMusic({ takes, loud = {}, random = Math.random, clock = () => performance.now() / 1000 }) {
  let piece = null;    // { name, buffer }: the only one that is kept
  let loading = false;
  let retryAt = 0;
  let decoder = null;
  let due = null;      // when the next spell may start
  let spell = null;    // { name, played }: the one under way, also while it is held
  let voice = null;    // what is sounding: { audio, source, gain, from }
  let tail = null;     // a piece that is still fading away

  const between = ([low, high]) => low + random() * (high - low);

  function decode(data) {
    if (!decoder) {
      const Offline = window.OfflineAudioContext || window.webkitOfflineAudioContext;
      try { decoder = new Offline(1, 1, 32000); } catch (error) { decoder = new Offline(1, 1, 44100); }
    }
    // Older Safari only calls back, and gives no promise.
    return new Promise((done, failed) => {
      const promise = decoder.decodeAudioData(data, done, failed);
      if (promise) promise.catch(failed);
    });
  }

  function load(name) {
    loading = true;
    piece = null; // let the old one go before the new one takes its room
    Promise.resolve()
      .then(() => fetch(new URL(`./music/${takes[name].file}`, import.meta.url)))
      .then((answer) => (answer.ok ? answer.arrayBuffer() : Promise.reject(new Error(String(answer.status)))))
      .then(decode)
      .then((buffer) => { piece = { name, buffer }; })
      .catch(() => { retryAt = clock() + RETRY; }) // silence for now
      .finally(() => { loading = false; });
  }

  // Takes a sounding piece down to nothing over some seconds, and ends it.
  function fade(sounding, seconds) {
    const { audio, source, gain } = sounding;
    const now = audio.currentTime;
    const value = gain.gain.value;
    gain.gain.cancelScheduledValues(now);
    gain.gain.setValueAtTime(value, now);
    gain.gain.linearRampToValueAtTime(0, now + seconds);
    try { source.stop(now + seconds + 0.05); } catch (error) { /* an older browser takes only the first stop */ }
  }

  // Starts the spell, or goes on with it where it was held. The end is set now, on the sound's own clock,
  // so it fades on time even if the page stops drawing.
  function sound(audio, out, at) {
    const { loop } = takes[spell.name];
    const left = ROUNDS * loop - spell.played;
    const source = audio.createBufferSource();
    source.buffer = piece.buffer;
    source.loop = true;
    // The file repeats its beginning after its end, so the turn is smooth.
    source.loopStart = 0.1;
    source.loopEnd = 0.1 + loop;
    const gain = audio.createGain();
    const now = audio.currentTime;
    const top = loud[spell.name] ?? 1;
    const up = Math.min(FADE_IN, left);
    gain.gain.value = 0;
    gain.gain.setValueAtTime(0, now);
    gain.gain.linearRampToValueAtTime(top, now + up);
    gain.gain.setValueAtTime(top, now + left);
    gain.gain.linearRampToValueAtTime(0, now + left + FADE_OUT);
    source.connect(gain).connect(out);
    source.start(now, 0.1 + (spell.played % loop));
    source.stop(now + left + FADE_OUT + 0.05);
    voice = { audio, source, gain, from: at };
  }

  // How far the spell has come, in seconds.
  const played = (at) => spell.played + (voice ? at - voice.from : 0);

  // Stops sounding but keeps the place, unless it was already on its way out.
  function hold(at, seconds) {
    if (tail) { fade(tail, seconds); tail = null; }
    if (!voice) return;
    const so = played(at);
    fade(voice, seconds);
    voice = null;
    if (so < ROUNDS * takes[spell.name].loop) spell.played = so;
    else { spell = null; due = at + between(REST); }
  }

  return {
    // Called every time the page draws, with the moment, a running AudioContext and where to play.
    follow(now, audio, out) {
      if (navigator.connection?.saveData === true) return;
      const at = clock();
      if (due === null) due = at + between(FIRST);
      if (voice && voice.audio !== audio) hold(at, 0);

      // A spell that has run its course, fade and all.
      if (voice) {
        const over = ROUNDS * takes[spell.name].loop + FADE_OUT - played(at);
        if (over <= 0) {
          voice = null;
          spell = null;
          due = at + over + between(REST);
        }
      }

      const want = pieceFor(now);
      if (!want) { hold(at, HUSH); return; }
      if (!takes[want]) return;

      if (spell && spell.name !== want) {
        const over = played(at) >= ROUNDS * takes[spell.name].loop;
        if (over) return; // it is fading out already: let it
        if (voice) { fade(voice, FADE_OUT); tail = voice; due = at + FADE_OUT + GAP; }
        else due = at + GAP;
        voice = null;
        spell = null;
      }

      if (voice || (!spell && at < due)) return;
      if (!piece || piece.name !== want) {
        if (!loading && at >= retryAt) load(want);
        return;
      }
      if (!spell) spell = { name: want, played: 0 };
      tail = null;
      sound(audio, out, at);
    },

    // The page is left and the AudioContext gets closed. The piece that is ready and the place are kept.
    stop() {
      if (due !== null) hold(clock(), 0.15);
    },
  };
}
