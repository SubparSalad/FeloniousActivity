// The game's recordings: fetches them, makes them ready to play and picks a take.
//
// One file holds every take of one sound (sound-takes.js says how many and how far apart). They are made
// ready before the first touch where the browser allows it, so even the first press has its real sound,
// and they are kept when you leave the page and come back. A file that hasn't arrived is simply not
// heard: nothing in the game is told by sound alone.

const AT_ONCE = 4;       // how many files are on their way at a time, so pictures get through too
const HEARD = 0.012;     // where a take really begins: some players put a moment of silence before it
const LONGEST_LEAD = 0.1; // and never look further than this for it

export function createSamples(takes, order) {
  const ready = new Map();   // name -> { buffer, starts, every }
  const coming = new Map();  // name -> promise, while it is on its way
  const last = new Map();    // name -> the take that played last
  let decoder = null;
  let started = false;

  // Sounds can be made ready without a touch, as long as nothing plays.
  function decode(data) {
    if (!decoder) {
      const Offline = window.OfflineAudioContext || window.webkitOfflineAudioContext;
      decoder = new Offline(1, 1, 44100);
    }
    // Older Safari only calls back, and gives no promise.
    return new Promise((done, failed) => {
      const promise = decoder.decodeAudioData(data, done, failed);
      if (promise) promise.catch(failed);
    });
  }

  // The first moment of each take that can be heard, in seconds.
  function startsOf(buffer, { takes: count, every }) {
    const data = buffer.getChannelData(0);
    const rate = buffer.sampleRate;
    return Array.from({ length: count }, (_, take) => {
      const from = Math.floor(take * every * rate);
      const to = Math.min(data.length, from + Math.floor(LONGEST_LEAD * rate));
      for (let i = from; i < to; i += 1) if (Math.abs(data[i]) > HEARD) return Math.max(0, i / rate - 0.002);
      return from / rate;
    });
  }

  function get(name) {
    if (ready.has(name) || !takes[name]) return Promise.resolve();
    if (!coming.has(name)) {
      coming.set(name, Promise.resolve().then(() => fetch(new URL(`./sounds/${takes[name].file}`, import.meta.url)))
        .then((answer) => (answer.ok ? answer.arrayBuffer() : Promise.reject(new Error(String(answer.status)))))
        .then(decode)
        .then((buffer) => { ready.set(name, { buffer, starts: startsOf(buffer, takes[name]), every: takes[name].every }); })
        .catch(() => {}) // no connection for a moment, or a browser that can't read it: asked again when it is wanted
        .finally(() => coming.delete(name)));
    }
    return coming.get(name);
  }

  return {
    // Everything, in the order of the list. The later calls do nothing.
    fetchAll() {
      if (started) return;
      started = true;
      const left = [...order];
      const next = () => { const name = left.shift(); if (name) get(name).then(next); };
      for (let i = 0; i < AT_ONCE; i += 1) next();
    },
    get,
    has: (name) => ready.has(name),
    loop: (name) => (ready.has(name) ? { buffer: ready.get(name).buffer, long: takes[name].loop } : null),
    // A take, never the one that played last: { buffer, from, long } in seconds, or null.
    take(name) {
      const sound = ready.get(name);
      if (!sound) { get(name); return null; }
      const { buffer, starts, every } = sound;
      const before = last.has(name) ? last.get(name) : -1;
      const others = starts.map((_, index) => index).filter((index) => index !== before || starts.length === 1);
      const pick = others[Math.floor(Math.random() * others.length)];
      last.set(name, pick);
      const end = Math.min(buffer.duration, (pick + 1) * every);
      return { buffer, from: starts[pick], long: Math.max(0.01, end - starts[pick]) };
    },
  };
}
