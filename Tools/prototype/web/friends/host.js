// The host's side: this window plays the rules, for itself and for the friends in the room.
// It looks like the ordinary core to the screens, so none of them know about friends.

// The only lines a friend's window may send. Anything else (new, resume, tick, save, truth…)
// is the host's alone, so a friend can't start a run over or speed the clock up.
export const PLAYER_VERBS = new Set(['closet', 'look', 'soil', 'seed', 'pour', 'lamp', 'cut', 'trim', 'clear', 'stash',
  'phone', 'read', 'accept', 'decline', 'price', 'tray', 'size', 'add', 'take', 'seal', 'name', 'suggest', 'door',
  'offer', 'hold', 'middle', 'count', 'sleep', 'wake']);

// What only the player who did it should hear or see.
export const personal = (cue) => cue.cue === 'NameSuggested' || cue.cue === 'JarCount' || (cue.cue === 'Say' && cue.where === 'thought');

const SNAP_EVERY_MS = 10000; // the longest a picture of the game waits
const CLOCK_MS = 100;
const STEP_MS = 1000;       // no tick claims more than this, like the rules' own limit
const CATCH_UP_MS = 60000;  // a window that slept longer than this carries on from here

export function hostCore(real, page, clock = { now: () => performance.now(), every: (fn, ms) => setInterval(fn, ms) }) {
  let wire = null;
  let term = 0;
  let seat = 1;
  let friends = 0;
  let last = clock.now();
  let unsnapped = false;
  let lastSnap = last;
  const listeners = [];

  const nothing = () => ({ ok: true, why: '', cues: [], changed: [], view: real.view() });

  function publish(lines, reply, by, n = 0) {
    const changed = reply.changed || [];
    const cues = reply.cues || [];
    if (!wire || (!changed.length && !cues.length && !n)) return;
    const patch = {};
    for (const part of changed) patch[part] = reply.view[part];
    wire.send({ t: 'did', term, lines, seat: by, n, changed, patch, cues: cues.map((cue) => (personal(cue) ? { ...cue, to: by } : cue)) });
    unsnapped = true;
    if (changed.includes('phase')) snap();
  }

  function snap() {
    if (!wire) return;
    wire.send({ t: 'snap', term, data: { view: real.view(), rules: real.rules } });
    unsnapped = false;
    lastSnap = clock.now();
  }

  function apply({ seat: by, n, line }) {
    // Another window has taken the run over: this one plays no more of it.
    const reply = PLAYER_VERBS.has(line.split(' ')[0]) && !real.takenOver ? real.send(line) : { ok: false, why: 'Unknown' };
    if (!reply.ok) {
      if (reply.changed?.length) publish([], reply, by);
      wire.send({ t: 'refused', term, seat: by, n, why: reply.why });
      return;
    }
    publish([line], reply, by, n);
    page()?.take({ ...reply, cues: (reply.cues || []).filter((cue) => !personal(cue)) });
  }

  // With a friend in the room the clock is the room's, not the screen's: a menu or a hidden
  // window on the host's side stops nothing for anybody else.
  function beat() {
    const now = clock.now();
    let ms = Math.min(now - last, CATCH_UP_MS);
    last = now;
    if (friends && !real.takenOver) {
      while (ms > 0 && real.view().phase === 'awake') {
        const step = Math.min(ms, STEP_MS);
        ms -= step;
        const reply = real.tick(step);
        publish([`tick ${Math.round(step)}`], reply, seat);
        page()?.take(reply);
      }
    }
    if (unsnapped && now - lastSnap >= SNAP_EVERY_MS) snap();
  }

  function onMessage(msg) {
    if (msg.t === 'welcome') { seat = msg.seat; term = msg.term; snap(); }
    else if (msg.t === 'who') { friends = msg.here.length - 1; }
    else if (msg.t === 'joined') snap();
    else if (msg.t === 'cmd') apply(msg);
    for (const hear of listeners) hear(msg);
  }

  // The real core, with everything that changes the game passed on to the room.
  const core = Object.defineProperties({}, Object.getOwnPropertyDescriptors(real));
  const started = (reply) => { if (reply.ok) snap(); return reply; };
  core.send = (line) => {
    const reply = real.send(line);
    if (reply.ok) publish([line], reply, seat);
    return reply;
  };
  core.tick = (ms) => {
    if (friends) return nothing();
    const reply = real.tick(ms);
    publish([`tick ${Math.round(ms)}`], reply, seat);
    return reply;
  };
  core.newGame = (options) => started(real.newGame(options));
  core.resume = () => started(real.resume());
  core.importSave = (text) => started(real.importSave(text));

  return {
    core,
    onMessage,
    connect(made) { wire = made; clock.every(beat, CLOCK_MS); },
    listen: (fn) => listeners.push(fn),
    beat, // for tests
  };
}
