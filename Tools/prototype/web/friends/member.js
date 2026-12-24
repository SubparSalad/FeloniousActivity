// One player's side of a friends game. It looks like the ordinary core to the screens, so
// none of them know about friends.
//
// Every player's window has its own copy of the game. The host's window plays first: it
// runs what everybody asks, in the order it arrives, and tells the room each line it gave
// its game. Everybody else plays the same lines and so has the same game. When the host
// drops, the room names one of them, who carries straight on: nothing has to be sent over
// or loaded.

import { copyOf, newLeg, pastOf, relate } from './copies.js';
import { seen, touched } from './seen.js';

// The only lines a friend's window may send. Anything else (new, resume, tick, save, truth…)
// is the host's alone, so a friend can't start a run over or speed the clock up.
export const PLAYER_VERBS = new Set(['closet', 'look', 'soil', 'packet', 'seed', 'feed', 'pour', 'lamp', 'cut', 'trim', 'clear', 'stash',
  'phone', 'read', 'accept', 'decline', 'less', 'price', 'tray', 'size', 'add', 'take', 'seal', 'name', 'suggest', 'door',
  'offer', 'hold', 'middle', 'theirs', 'reply', 'count', 'sleep', 'wake', 'letgo', 'saw', 'switch', 'dial', 'pick', 'clip', 'weigh', 'down', 'fill', 'lid', 'joint', 'pull', 'tip', 'sow', 'val']);

// The commands whose answer the view already knows, under `can`, so a friend's screens can
// say no at once. The host's answer is the one that counts.
const CAN = new Set(['soil', 'seed', 'feed', 'pour', 'lamp', 'cut', 'clear', 'pick', 'stash', 'seal', 'accept', 'sleep']);

// Why a line can't work now, as this player's view knows it. Each kind of seed has an answer of its own.
export function whyNot(view, line) {
  const words = line.split(' ');
  // Where there are several pots, the line names one, and that pot's own answer counts.
  const one = /^Pot\d$/.test(words.at(-1)) ? view.pots?.find((pot) => pot.key === words.pop()) : null;
  const [verb, which] = words;
  if (verb === 'seed' && which) return (one ? one.kinds : view.packets?.kinds)?.find((kind) => kind.seed === which)?.can ?? '';
  return words.at(-1) !== 'end' && CAN.has(verb) ? one?.can[verb] ?? view.can?.[verb] : '';
}

// What only the player who did it should hear or see.
export const personal = (cue) => cue.cue === 'NameSuggested' || cue.cue === 'JarCount' || cue.cue === 'Seeds' || (cue.cue === 'Say' && cue.where === 'thought');

const STEP_MS = 100;         // the clock moves in steps of this, so the list of them stays short
const HOLD_STEPS = 10;       // steps that changed nothing are sent this many at a time
const CHECK_EVERY_MS = 10000; // how often the host says what its game looks like, to compare
const CATCH_UP_MS = 60000;   // a window that slept longer than this carries on from here
const KEEP_EVERY_MS = 5000;  // how often this device's copy of the list is written

const STEP = new RegExp(`^ticks ${STEP_MS} (\\d+)$`);

// Puts a line on a list, with clock steps that follow each other counted together.
function add(lines, line) {
  const more = typeof line === 'string' && STEP.exec(line);
  const last = more && typeof lines.at(-1) === 'string' && STEP.exec(lines.at(-1));
  if (last) lines[lines.length - 1] = `ticks ${STEP_MS} ${Number(last[1]) + Number(more[1])}`;
  else lines.push(line);
}

// A short fingerprint of a game as its view shows it, the same whatever order the parts
// arrived in.
export function fingerprint(view) {
  const text = JSON.stringify(Object.keys(view).sort().map((part) => [part, view[part]]));
  let hash = 0x811c9dc5;
  for (let i = 0; i < text.length; i += 1) hash = Math.imul(hash ^ text.charCodeAt(i), 0x01000193) >>> 0;
  return hash;
}

export function createMember(real, page, {
  hosting: first = false,
  clock = { now: () => performance.now(), every: (fn, ms) => setInterval(fn, ms) },
  keep = null, // { read(), write(copy), aside(copy), erase(), saved(), save(copy), setAside(copy, save) }: this device's
               // copy of the list, and what its save is a copy of (copies.js)
  returning = () => false, // the page is being come back to just now
} = {}) {
  let wire = null;
  let seat = first ? 1 : 0;
  let term = 0;
  let hosting = false;
  let gone = false;          // another window took this seat: this one does no more
  let left = false;          // everything was deleted: see leave()
  let inRoom = false;        // the room answers to this window
  let seated = false;        // and what this device keeps of the run is this window's to write
  let hostSeat = 0;
  let paused = 0;            // the seat that paused the room, or 0
  let shared = false;        // has had company: from then on the rules are told who is who
  let here = new Set([1]);   // the seats in the room
  const listeners = [];
  const events = [];         // what a bug report would want to know: hand-overs and mismatches

  // The list: every line since the run was opened, as the room numbered it.
  let entries = [];          // [{ lines }]
  let num = 0;               // of the last one
  let run = '';
  let leg = '';              // the leg of it being played, and the ones before (copies.js)
  let past = [];
  let keeping = true;        // as host, this device's save is of this run
  let settled = '';          // the run the players picked over other copies
  let listTerm = 0;          // the term it was last added to in

  // As host.
  let pending = [];          // lines the game has been given and the room not yet told
  let fresh = false;         // they start a run over
  let last = clock.now();
  let owed = 0;              // real time not yet a whole clock step
  let lastCheck = -CHECK_EVERY_MS;
  const status = { hidden: false, phone: false, willing: true, keep: false }; // what the room picks a host by
  let picking = false;       // and because the players picked another copy, whatever is ticked here
  let yieldTo = '';          // the room asked for the hosting back: give it at a calm moment
  const jug = new Map();     // seat → { ms, at }: how much pouring a friend may still claim

  // As a follower.
  let catching = false;      // asked the room for the whole list, and waiting
  let entered = false;       // has been in the room once: quitting to the title stays there
  let n = 0;                 // of this window's last command
  const waiting = new Map(); // n → line, sent and not yet answered
  let kept = clock.now();

  const mine = () => seen(real.view(), seat); // the shared view as this seat sees it
  const answer = (ok, why = '', changed = [], cues = []) => ({ ok, why, cues, changed: touched(changed), view: mine() });
  const shown = (reply) => ({ ...reply, view: mine(), changed: touched(reply.changed) });
  const friends = () => here.size - 1;

  // A website asks its age question before the title (age.js). Until it is answered, and the
  // page has walked in, the screens are told nothing of the run.
  const asking = () => page()?.open === 'age';
  const tellPage = (reply) => {
    const at = page();
    if (at && !asking() && (entered || at.view.phase !== 'title')) at.take(shown(reply));
  };

  // Going on with it is only walking back in. (Otherwise Continue loads this device's save.)
  const running = () => !real.takenOver && ['awake', 'summary'].includes(real.view().phase);

  // A page that has never been in the run walks into it from the title.
  function walkIn(at) {
    if (at.view.phase === 'title' && !entered && !asking() && (!hosting || (running() && !stalled()))) at.game.resume();
    if (at.view.phase !== 'title') entered = true;
  }

  // Another window of this browser has taken the run over: this one plays no more of it.
  const stopped = () => hosting && real.takenOver;

  function store() {
    kept = clock.now();
    if (!entries.length || !seated) return;
    keepSave();
    // A copy that got further than the room's (it started again from somebody behind) is
    // set aside, not written over.
    const had = keep?.read();
    if (had && had.run === run && had.num > num) keep.aside?.(had);
    keep?.write({ run, leg, past, num, term: listTerm, entries });
  }

  // The host's game writes the run's save on its own device. A device that had the hosting
  // goes on keeping that save when it moves on, or the player who opened the run would be left
  // with an old one. A save that isn't an earlier part of this run is never written over: it
  // is left alone, or set aside once the players have picked this one.
  function keepSave() {
    if (!keep || !leg || catching || real.view().phase === 'title') return;
    if (hosting) {
      if (!keeping || real.takenOver) return;
    } else {
      // (A save this device can't say anything about was never offered, so nobody picked over it.)
      if (!heldHere() && !(settled === run && savedCopy() && setAside())) return;
      real.follow.keepSave();
    }
    if (real.hasSave()) keep.save(copyNow());
  }

  const copyNow = () => {
    const { clock: { minute, day }, jar } = real.view();
    return { leg, past, minute, day, cents: jar.cents };
  };
  // What this device's save is a copy of, if it has one.
  const savedCopy = () => (real.hasSave() ? copyOf(keep?.saved()) : null);
  // Whether all of this device's save is in the run being played.
  function heldHere() {
    if (!real.hasSave()) return true;
    const had = savedCopy();
    return Boolean(had) && relate(had, { leg, past, minute: real.view().clock.minute }, real.rules.tuning.CopiesApartMinutes) === 'held';
  }
  // False when the device has no room for it: then it has to stay where it is.
  const setAside = () => Boolean(keep?.setAside(savedCopy(), real.follow.savedText()));

  // ---- The list

  function note(lines) {
    const copy = { lines, paused };
    entries.push(copy);
    listTerm = term;
  }

  // Gives this window's game one line of the list. What it changed and what it said.
  function playLine(line) {
    if (typeof line !== 'string') {
      real.follow.restart(line.restart);
      return { changed: [], cues: [] };
    }
    return real.follow.line(line);
  }

  // The whole list from the start, on a fresh game.
  function replay(list) {
    const lines = [];
    for (const entry of list) for (const line of entry.lines) add(lines, line);
    for (const line of lines) playLine(line);
  }

  // Gives the screens what arrived. Somebody still on the title is let into the room.
  function show(changed, cues) {
    const at = page();
    if (!at || real.view().phase === 'title') return;
    if (at.view.phase !== 'title') at.take(answer(true, '', changed, cues));
    walkIn(at);
  }

  // ---- Hosting

  function record(entry) {
    if (typeof entry !== 'string') {
      pending = [entry];
      fresh = true;
      run = newLeg();
      leg = run;
      keeping = true;
    } else add(pending, entry === `tick ${STEP_MS}` ? `ticks ${STEP_MS} 1` : entry);
  }

  // Tells the room what this game was given since the last time. `by` and `answers` say
  // whose request it answers.
  function flush(by = seat, answers = 0) {
    if (!hosting || !term || !wire || (!pending.length && !answers)) return;
    const did = { t: 'did', term, lines: pending, seat: by, n: answers, paused };
    if (fresh) Object.assign(did, { fresh, run, leg, past });
    if (clock.now() - lastCheck >= CHECK_EVERY_MS) {
      did.check = fingerprint(real.view());
      lastCheck = clock.now();
    }
    if (fresh) entries = [];
    note(pending);
    num += 1;
    pending = [];
    fresh = false;
    wire.send(did);
  }

  // Sends now if there is anything to see, and saves up clock steps that changed nothing.
  function tell(reply) {
    const steps = pending.length === 1 && typeof pending[0] === 'string' && STEP.exec(pending[0]);
    if (reply.changed?.length || reply.cues?.length || !steps || Number(steps[1]) >= HOLD_STEPS) flush();
  }

  // Runs the clock for this much real time.
  function advance(ms) {
    const changed = new Set();
    const cues = [];
    owed += ms;
    while (owed >= STEP_MS && real.view().phase === 'awake') {
      owed -= STEP_MS;
      const reply = real.tick(STEP_MS);
      tell(reply);
      for (const part of reply.changed) changed.add(part);
      cues.push(...reply.cues);
    }
    if (real.view().phase !== 'awake') owed = 0;
    return { ok: true, why: '', changed: [...changed], cues };
  }

  // The rules keep who is here, so they can tell who holds what and when everybody sleeps.
  // `again`: a run has just been opened, so say everybody who is here, whatever the game
  // seems to remember. A run at another pace starts with an empty room.
  function seatThem(again = false) {
    if (!hosting || !shared || stopped() || real.view().phase === 'title') return;
    const told = new Set(real.view().room?.players ?? [1]);
    for (let s = 1; s <= 4; s += 1) {
      if (here.has(s) ? !again && told.has(s) : !told.has(s)) continue;
      const reply = real.send(here.has(s) ? `join ${s}` : `leave ${s}`);
      tell(reply);
      tellPage(reply);
    }
  }

  // Each command's share of a pour is capped by the rules; this caps how fast they come.
  // Some slack, so lines the network bunched together still all count.
  function poured(by, line) {
    const asked = /^pour (\d+)( Pot\d)?$/.exec(line);
    if (!asked) return line;
    const perSecond = real.rules.tuning.PourMsPerSecondMax;
    const now = clock.now();
    const had = jug.get(by) ?? { ms: 2 * perSecond, at: now };
    const ms = Math.min(2 * perSecond, had.ms + ((now - had.at) / 1000) * perSecond);
    const claim = Math.min(Number(asked[1]), Math.floor(ms));
    jug.set(by, { ms: ms - claim, at: now });
    return `pour ${claim > 0 ? claim : 1}${asked[2] || ''}`;
  }

  // "Pause for everyone" is the room's, not the game's: it only stops the clock.
  function pause(by, answerSeat = seat, answers = 0) {
    paused = by;
    flush(answerSeat, answers);
    if (hosting && !answers && term) {
      note([]);
      num += 1;
      wire?.send({ t: 'did', term, lines: [], seat: answerSeat, n: 0, paused });
    }
  }

  // A friend's command.
  function run_({ seat: by, n: answers, line }) {
    if (line === 'pause' || line === 'unpause') { pause(line === 'pause' ? by : 0, by, answers); return; }
    if (!PLAYER_VERBS.has(line.split(' ')[0]) || /^\s*val\s+now(\s|$)/.test(line) || stopped()) { // `val now` is the tester's line
      wire.send({ t: 'refused', term, seat: by, n: answers, why: 'Unknown' });
      return;
    }
    const reply = real.send(`as ${by} ${poured(by, line)}`);
    if (!reply.ok) wire.send({ t: 'refused', term, seat: by, n: answers, why: reply.why });
    // Refused or not, the line was played: a refusal can still have ended a pour.
    flush(by, answers);
    tellPage({ ...reply, ok: true, why: '', cues: reply.ok ? (reply.cues || []).filter((cue) => !personal(cue)) : [] });
  }

  // Nothing is held and nobody is at the door.
  function calm() {
    const view = real.view();
    const room = view.room;
    return !view.door?.open && (!room || !(room.can || room.lamp || room.trim || room.scale || room.door));
  }

  // The room's clock. With a friend in the room it is the room's, not the screen's: a menu
  // or a hidden window on the host's side stops nothing for anybody else. A host that
  // can't hear the room waits.
  function beat() {
    if (left) return;
    const now = clock.now();
    const ms = Math.min(now - last, CATCH_UP_MS);
    last = now;
    if (now - kept >= KEEP_EVERY_MS) store();
    // Answering the age question leads to the title with nothing new from the room, so the
    // room's clock lets them in. (A friend who was left to host meanwhile, too.)
    const at = page();
    if (at && inRoom && !catching && real.view().phase !== 'title') walkIn(at);
    if (!hosting || stalled()) return;
    if (friends() && !paused && !stopped()) {
      const reply = advance(ms);
      if (reply.changed.length || reply.cues.length) tellPage(reply);
    }
    // Asked to hand over, or another window of this browser has taken the run: give it on.
    if ((yieldTo && calm()) || (friends() && stopped())) {
      flush();
      wire.send({ t: 'yield', term, to: yieldTo });
      follow(true);
    }
  }

  // Continue, from this device's save.
  function reopen() {
    const from = savedCopy();
    const reply = real.resume();
    if (reply.ok) past = pastOf(from, real.view().clock.minute);
    return reply;
  }

  const stalled = () => friends() > 0 && (wire?.quiet?.() ?? 0) > real.rules.tuning.HostPauseMs;

  function takeOver(msg) {
    if (msg.open) { openCopy(msg); return; }
    if (msg.num !== num || catching) {
      wire.send({ t: 'failed', term: msg.term });
      if (msg.num !== num) follow(true);
      return;
    }
    lead(msg);
    const playing = real.view().phase !== 'title';
    // The host's game writes its save over what is here.
    keeping = !keep || !playing || heldHere() || setAside();
    if (keeping) real.follow.takeOver();
    if (msg.fork && playing) {
      past = pastOf({ leg, past }, real.view().clock.minute);
      leg = newLeg();
    }
    wire.send({ t: 'ready', term, leg, past });
  }

  function lead(msg) {
    hosting = true;
    term = msg.term;
    hostSeat = seat;
    pending = [];
    fresh = false;
    owed = 0;
    last = clock.now();
    lastCheck = -CHECK_EVERY_MS;
    shared = true;
    waiting.clear();
    real.follow.record(record);
    events.push({ what: 'hosting', term, num });
  }

  // The players picked this device's copy: host, and open it for everybody.
  function openCopy(msg) {
    lead(msg);
    const reply = reopen();
    if (!reply.ok) {
      wire.send({ t: 'failed', term });
      follow(true);
      return;
    }
    num = msg.num;
    catching = false;
    paused = 0;
    wire.send({ t: 'ready', term });
    const all = started({ ...reply, changed: Object.keys(real.view()) });
    const at = page();
    if (asking()) return; // the room's clock lets them in once it is answered
    if (at?.view.phase === 'title') at.game.resume();
    else at?.take(all);
  }

  // Tells the room what has changed about this window: see statusOf in room.js.
  function say(part) {
    Object.assign(status, part);
    if ((status.keep || part.willing) && !picking) yieldTo = '';
    if (inRoom) wire.send({ t: 'status', ...status });
  }

  // ---- Following

  // Stops being the host. `rebuild`: this game may have played lines the room never
  // numbered, so it is played again from the room's list.
  function follow(rebuild) {
    if (status.keep) say({ keep: false }); // it was for as long as this window hosted
    if (hosting && seated) keepSave();     // the save here is of this run
    hosting = false;
    yieldTo = '';
    picking = false;
    pending = [];
    fresh = false;
    real.follow.record(null);
    real.follow.stopKeeping();
    if (rebuild) ask();
  }

  function ask() {
    if (catching) return;
    catching = true;
    wire.send({ t: 'resync' });
  }

  function did(msg) {
    if (msg.num <= num && !msg.fresh) return;
    if (catching) return;
    if (msg.num !== num + 1 && !msg.fresh) { ask(); return; }
    const changed = new Set();
    const cues = [];
    if (msg.fresh) opened(msg);
    for (const line of msg.lines) {
      const reply = playLine(line);
      const by = /^as (\d) /.exec(line)?.[1];
      for (const part of reply.changed) changed.add(part);
      cues.push(...(reply.cues || []).filter((cue) => !personal(cue) || Number(by ?? msg.seat) === seat));
    }
    paused = msg.paused ?? paused;
    note(msg.lines);
    num = msg.num;
    if (msg.seat === seat) waiting.delete(msg.n);
    if (msg.check !== undefined && msg.check !== fingerprint(real.view())) {
      events.push({ what: 'mismatch', num });
      console.warn(`friends: this game differs from the host's at ${num}; playing the list again`);
      num = 0;
      ask();
      return;
    }
    show([...changed], cues);
  }

  // Another run, or another copy of it, is being played from here on.
  function opened(msg) {
    entries = [];
    run = msg.run;
    leg = msg.leg;
    past = msg.past ?? [];
    if (msg.settled) settled = run;
  }

  // The room's whole list: play it from the start.
  function take(msg) {
    catching = false;
    if (!msg.entries.length) return;
    opened(msg);
    entries = msg.entries.map(({ lines, paused: at }) => ({ lines, paused: at }));
    num = msg.num;
    listTerm = msg.term;
    paused = msg.entries.at(-1)?.paused ?? 0;
    if (!entries.length) return;
    replay(entries);
    show(Object.keys(real.view()), []);
  }

  // The screens were told yes at once; this is the host saying no after all.
  function refused(line, why) {
    const at = page();
    const verb = line.split(' ')[0];
    if (!at || verb === 'lamp') return; // a drag sends many; the panel already says who has the chain
    at.game.refuse(why);
    if (verb === 'name' && why === 'NameRefused') at.take(answer(true, '', [], [{ cue: 'Say', where: 'thought', line: real.rules.nameRefused }]));
    // The trim screen has already put its scissors down: open it again, fresh.
    if (verb === 'trim' && mine().trim?.open) {
      at.game.close();
      at.take(answer(true, '', ['trim']));
    }
  }

  function onMessage(msg) {
    if (left) return;
    if (msg.t === 'welcome') {
      inRoom = true;
      seated = true;
      wire.send({ t: 'status', ...status }); // it may have changed since the hello
      seat = msg.seat;
      waiting.clear();
      catching = false;
      if (msg.host === seat) {
        term = msg.term;
        hosting = true;
        real.follow.record(record);
        flush();
      } else {
        term = msg.term;
        // The room sends its list by itself. A room with none yet asks for this copy.
        if (hosting) follow(false);
      }
      hostSeat = msg.host;
    } else if (msg.t === 'who') {
      here = new Set(msg.here.map((player) => player.seat));
      shared ||= friends() > 0;
      hostSeat = msg.host;
      if (hosting && msg.term > term && msg.host !== seat) follow(true);
      if (!hosting && msg.leg) ({ leg, past } = msg);
      term = Math.max(term, msg.term);
      seatThem();
      if (hosting && paused && !friends()) pause(0); // alone again, the screen's own pause is enough
    } else if (msg.t === 'hosting') {
      // The room has named somebody else: this game stops counting.
      if (hosting && msg.term > term && msg.seat !== seat) follow(true);
      term = Math.max(term, msg.term);
      hostSeat = 0;
      waiting.clear(); // what wasn't answered didn't happen
    } else if (msg.t === 'host') takeOver(msg);
    else if (msg.t === 'ask') { if (hosting && msg.term === term && (!status.keep || msg.pick)) { yieldTo = msg.to; picking = Boolean(msg.pick); } }
    else if (msg.t === 'open') { if (hosting && real.view().phase === 'title' && !asking()) page()?.game.resume(); }
    else if (msg.t === 'settled') settled = msg.run;
    else if (msg.t === 'give') {
      // A room that started again wants this copy. Play it afresh, so this game is it.
      follow(false);
      replay(entries);
      wire.send({ t: 'history', entries, num, run, leg, past });
      show(Object.keys(real.view()), []);
    } else if (msg.t === 'history') { if (!hosting) take(msg); }
    else if (msg.t === 'cmd') { if (hosting) run_(msg); }
    else if (msg.t === 'did') { if (!hosting) did(msg); }
    else if (msg.t === 'refused') {
      const line = waiting.get(msg.n) || '';
      waiting.delete(msg.n);
      if (!line.startsWith('saw ')) refused(line, msg.why); // the player asked for nothing
    } else if (msg.t === 'knocking' || msg.t === 'notin' || msg.t === 'removed') { // outside: not this window's run
      inRoom = false;
      seated = false;
      if (hosting) follow(false);
    } else if (msg.t === 'replaced') { gone = true; inRoom = false; seated = false; follow(false); } // another window has this seat
    else if (msg.t === 'full' || msg.t === 'oldbuild') {
      inRoom = false;
      seated = false;
      if (hosting) follow(false);
    }
    else if (msg.t === 'alive') wire.send({ t: 'here', ping: msg.ping }); // a hidden window still answers
    for (const hear of listeners) hear(msg);
  }

  // ---- What the screens call

  function send(line) {
    if (gone) return answer(false, 'NoHost');
    if (hosting) {
      if (stalled()) return answer(false, 'NoHost');
      if (line === 'pause' || line === 'unpause') { pause(line === 'pause' ? seat : 0); return answer(true); }
      // A line of this player's own says whose it is, once there is anybody to tell it from.
      if (line === 'wake' && friends() && returning()) return answer(true);
      const reply = real.send(shared && PLAYER_VERBS.has(line.split(' ')[0]) ? `as ${seat} ${line}` : line);
      tell(reply);
      return shown(reply);
    }
    const verb = line.split(' ')[0];
    // What the page says by itself on being come back to is the host's to say: a friend
    // stepping back must not end everybody's night.
    if (verb === 'back' || (line === 'wake' && returning())) return answer(true);
    const no = whyNot(mine(), line);
    if (no) return answer(false, no);
    // A screen that asks again on every redraw is asked once.
    if ((verb === 'read' || verb === 'letgo' || verb === 'saw') && [...waiting.values()].includes(line)) return answer(true);
    n += 1;
    waiting.set(n, line);
    wire.send({ t: 'cmd', n, line });
    return answer(true);
  }

  function tick(ms) {
    if (!hosting || friends() || stalled()) return answer(true);
    return shown(advance(ms));
  }

  // A follower who opens a run walks into the room's.
  const enter = () => answer(real.view().phase !== 'title', 'NotStarted', Object.keys(real.view()));

  function started(reply) {
    if (reply.ok) {
      seatThem(true);
      flush();
      keepSave();
    }
    return shown({ ...reply, view: real.view() });
  }

  // Out of the room for good, after "Delete everything". The room gives its run to whoever is in
  // it and may name this window its host, so from here nothing it says is heard, and nothing of
  // the run is written on this device.
  function leave() {
    left = true;
    seated = false;
    entries = [];
  }

  const core = Object.defineProperties({}, Object.getOwnPropertyDescriptors(real));
  // Asked of the host's own device; a follower's has nothing of the run to give.
  const own = (name, otherwise) => (...args) => (hosting ? real[name](...args) : otherwise);
  Object.defineProperties(core, {
    // With company the room settles who hosts, so no window offers to "play here instead".
    takenOver: { get: () => hosting && !friends() && real.takenOver },
    storageLasts: { get: () => !hosting || real.storageLasts },
    storageFull: { get: () => hosting && real.storageFull },
    rules: { get: () => real.rules },
  });
  Object.assign(core, {
    send,
    tick,
    view: mine,
    hasSave: own('hasSave', false),
    newGame: (options) => {
      if (!hosting) return enter();
      if (stalled()) return answer(false, 'NoHost');
      const reply = real.newGame(options);
      if (reply.ok) past = [];
      return started(reply);
    },
    // With friends in the room the run never stopped, so Continue only walks back in: loading
    // the save would take what everybody is doing out of their hands.
    resume: () => {
      if (!hosting) return enter();
      if (stalled()) return answer(false, 'NoHost');
      if (running()) return answer(true, '', Object.keys(real.view()));
      return started(reopen());
    },
    importSave: (text) => {
      if (!hosting) return enter();
      if (stalled()) return answer(false, 'NoHost');
      const reply = real.importSave(text);
      if (reply.ok) past = [];
      return started(reply);
    },
    exportSave: own('exportSave', ''),
    savedNumbers: own('savedNumbers', {}),
    numbers: own('numbers', {}),
    numbersText: own('numbersText', ''),
    truth: own('truth', {}),
    log: own('log', ''),
    logs: own('logs', []),
    // Deletes what this device keeps, the list too. Nothing more is written to it.
    forget: () => {
      leave();
      keep?.erase?.();
      real.forget();
    },
  });

  // The copy this device kept, for a room that has started again.
  const saved = keep?.read();
  if (saved) ({ entries, num, run, leg = '', past = [], term: listTerm } = saved);
  if (first) { hosting = true; real.follow.record(record); }

  return {
    core,
    onMessage,
    beat,
    events,
    connect(made) { wire = made; clock.every(beat, STEP_MS); },
    listen: (fn) => listeners.push(fn),
    // What this window says when it knocks: what it holds of the run.
    holds: () => (entries.length ? { run, num, term: listTerm } : null),
    // And what the save on this device is a copy of, for the players to choose between.
    copy: savedCopy,
    pick: (which) => wire.send({ t: 'pick', seat: which }),
    keep: store,
    leave,
    status: () => ({ ...status }),
    say,
    takeover: () => wire.send({ t: 'takeover' }),
    // False when this window is still outside, and says its name as it knocks.
    rename: (name) => {
      if (inRoom) wire.send({ t: 'name', name });
      return inRoom;
    },
    seat: () => seat,
    paused: () => paused,
    hosting: () => hosting,
    hostSeat: () => hostSeat,
    log: () => ({ run, num, entries }),
  };
}
