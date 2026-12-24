// The host's side: this window plays the rules, for itself and for the friends in the room.
// It looks like the ordinary core to the screens, so none of them know about friends.
import { seen, touched } from './seen.js';


// The only lines a friend's window may send. Anything else (new, resume, tick, save, truth…)
// is the host's alone, so a friend can't start a run over or speed the clock up.
export const PLAYER_VERBS = new Set(['closet', 'look', 'soil', 'seed', 'pour', 'lamp', 'cut', 'trim', 'clear', 'stash',
  'phone', 'read', 'accept', 'decline', 'price', 'tray', 'size', 'add', 'take', 'seal', 'name', 'suggest', 'door',
  'offer', 'hold', 'middle', 'count', 'sleep', 'wake', 'letgo', 'saw', 'clip', 'weigh', 'down', 'fill', 'lid']);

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
  let shared = false;           // has had a friend: from then on the rules are told who is who
  let here = new Set([1]);      // the seats in the room
  let told = new Set([1]);      // the seats the rules were last told are here
  const jug = new Map();        // seat → { ms, at }: how much pouring a friend may still claim
  let paused = 0;               // the seat that paused the room, or 0
  let last = clock.now();
  let unsnapped = false;
  let lastSnap = last;
  const listeners = [];

  // What this window's own screens draw: the shared view as this seat sees it.
  const mine = (reply) => ({ ...reply, view: seen(reply.view, seat), changed: touched(reply.changed) });
  const nothing = () => mine({ ok: true, why: '', cues: [], changed: [], view: real.view() });
  // A line of this player's own says whose it is, once there is anybody to tell it from.
  const own = (line) => (shared && PLAYER_VERBS.has(line.split(' ')[0]) ? `as ${seat} ${line}` : line);

  // The rules keep who is here, so they can tell who holds what and when everybody sleeps.
  // After a run is opened they are told all of it again: opening one can start them afresh.
  function seatThem(all = false) {
    if (!shared || real.takenOver) return;
    for (let s = 1; s <= 4; s += 1) {
      if (!all && here.has(s) === told.has(s)) continue;
      const line = here.has(s) ? `join ${s}` : `leave ${s}`;
      const reply = real.send(line);
      publish([line], reply, seat);
      page()?.take(mine(reply));
    }
    told = new Set(here);
  }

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
    wire.send({ t: 'snap', term, data: { view: real.view(), rules: real.rules, paused } });
    unsnapped = false;
    lastSnap = clock.now();
  }

  // Each command's share of a pour is capped by the rules; this caps how fast they come.
  // Some slack, so lines the network bunched together still all count.
  function poured(by, line) {
    const asked = /^pour (\d+)$/.exec(line);
    if (!asked) return line;
    const perSecond = real.rules.tuning.PourMsPerSecondMax;
    const now = clock.now();
    const had = jug.get(by) ?? { ms: 2 * perSecond, at: now };
    const ms = Math.min(2 * perSecond, had.ms + ((now - had.at) / 1000) * perSecond);
    const claim = Math.min(Number(asked[1]), Math.floor(ms));
    jug.set(by, { ms: ms - claim, at: now });
    return claim > 0 ? `pour ${claim}` : 'pour 1';
  }

  // "Pause for everyone" is the room's, not the game's: it only stops the clock.
  function pause(by, n = 0) {
    paused = by;
    wire?.send({ t: 'did', term, lines: [], seat: by, n, changed: [], patch: {}, cues: [], paused });
    snap();
  }

  function apply({ seat: by, n, line }) {
    if (line === 'pause' || line === 'unpause') { pause(line === 'pause' ? by : 0, n); return; }
    // Another window has taken the run over: this one plays no more of it.
    const said = `as ${by} ${poured(by, line)}`;
    const reply = PLAYER_VERBS.has(line.split(' ')[0]) && !real.takenOver ? real.send(said) : { ok: false, why: 'Unknown' };
    if (!reply.ok) {
      // A refusal can still have ended a pour or freed something: everybody sees that.
      if (reply.changed?.length) {
        publish([], reply, by);
        page()?.take(mine({ ...reply, cues: [] }));
      }
      wire.send({ t: 'refused', term, seat: by, n, why: reply.why });
      return;
    }
    publish([said], reply, by, n);
    page()?.take(mine({ ...reply, cues: (reply.cues || []).filter((cue) => !personal(cue)) }));
  }

  // With a friend in the room the clock is the room's, not the screen's: a menu or a hidden
  // window on the host's side stops nothing for anybody else.
  function beat() {
    const now = clock.now();
    let ms = Math.min(now - last, CATCH_UP_MS);
    last = now;
    if (friends && !paused && !real.takenOver) {
      while (ms > 0 && real.view().phase === 'awake') {
        const step = Math.min(ms, STEP_MS);
        ms -= step;
        const reply = real.tick(step);
        publish([`tick ${Math.round(step)}`], reply, seat);
        page()?.take(mine(reply));
      }
    }
    if (unsnapped && now - lastSnap >= SNAP_EVERY_MS) snap();
  }

  function onMessage(msg) {
    if (msg.t === 'welcome') { seat = msg.seat; term = msg.term; snap(); }
    else if (msg.t === 'who') {
      friends = msg.here.length - 1;
      here = new Set(msg.here.map((player) => player.seat));
      shared ||= friends > 0;
      seatThem();
      if (paused && !friends) pause(0); // alone again, the screen's own pause is enough
    }
    else if (msg.t === 'joined') snap();
    else if (msg.t === 'cmd') apply(msg);
    for (const hear of listeners) hear(msg);
  }

  // The real core, with everything that changes the game passed on to the room.
  const core = Object.defineProperties({}, Object.getOwnPropertyDescriptors(real));
  const started = (reply) => {
    if (reply.ok) { seatThem(true); snap(); }
    return mine({ ...reply, view: real.view() });
  };
  core.view = () => seen(real.view(), seat);
  core.send = (line) => {
    if (line === 'pause' || line === 'unpause') { pause(line === 'pause' ? seat : 0); return nothing(); }
    const said = own(line);
    const reply = real.send(said);
    // A refusal can still have let something go.
    if (reply.ok || reply.changed?.length) publish(reply.ok ? [said] : [], reply, seat);
    return mine(reply);
  };
  core.tick = (ms) => {
    if (friends) return nothing();
    const reply = real.tick(ms);
    publish([`tick ${Math.round(ms)}`], reply, seat);
    return mine(reply);
  };
  core.newGame = (options) => started(real.newGame(options));
  // With friends in the room the run never stopped, so Continue only walks back in: loading
  // the save would take what everybody is doing out of their hands.
  core.resume = () => (friends && ['awake', 'summary'].includes(real.view().phase)
    ? mine({ ok: true, why: '', cues: [], changed: Object.keys(real.view()), view: real.view() })
    : started(real.resume()));
  core.importSave = (text) => started(real.importSave(text));

  return {
    core,
    onMessage,
    seat: () => seat,
    paused: () => paused,
    connect(made) { wire = made; clock.every(beat, CLOCK_MS); },
    listen: (fn) => listeners.push(fn),
    beat, // for tests
  };
}
