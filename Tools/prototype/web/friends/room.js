// The room: the meeting point everybody in a friends game connects to. It runs no rules.
// It hands out seats, says who hosts, numbers what the host says happened, and keeps that
// whole list from the run's start, so anybody can play it and be where the host is. When
// the host drops it names another, who has been playing the same list all along.
//
// It knows nothing about where it runs: each player is just a `send` function, and time is
// whatever `now` says. The same code sits in a shared worker here (worker.js), and can sit
// in a small program on a PC or in a cloud worker. The messages are listed in
// docs/multiplayer.md, "Friends in the demo".

import { choices, copyOf, legOf, pastFrom, relate } from './copies.js';
import { cleanName, createDoor } from './door.js';
import { bySteadiness, clearlySteadier, createLink } from './steadiness.js';

export const MAX_PLAYERS = 4;
export const MAX_LINE = 200; // no command is near it, and the rules fall over on a huge one

// The rows of tuning.csv the room goes by. The first player brings them in its hello.
const TIMES = {
  GoneMs: 5000, HostSilentMs: 4000, ReadyMs: 3000, GatherMs: 3000,
  PingEveryMs: 1000, PingWindow: 900, GapMs: 2000, PingsToJudge: 60,
  SteadierForSeconds: 60, MoveAgainMinutes: 15, ClearlyFewerGaps: 2, ClearlySlowerMs: 150,
  KnocksAllowed: 3, SeatKeptMinutes: 10, CopiesApartMinutes: 60,
};
export const ROOM_ROWS = Object.keys(TIMES);

// What a player says about hosting: the tab is hidden, it is a phone, they don't mind
// hosting, and, for the one who hosts, that it should stay so.
const statusOf = (said) => ({ hidden: said?.hidden === true, phone: said?.phone === true, willing: said?.willing !== false, keep: said?.keep === true });

const MAX_KEY = 64; // letters in a member key
// Which run somebody's copy is of and how far it goes, or null when they hold none.
const holdsOf = (said) => (Number.isFinite(said?.num) && Number.isFinite(said?.term) ? said : null);

// members, save: who was let in before, and where to keep that (see door.js). anyone: no
// door at all, for tests of the rest.
export function createRoom({ maxPlayers = MAX_PLAYERS, now = () => Date.now(), times = {}, members = [], save, anyone = false } = {}) {
  const time = { ...TIMES, ...times };
  const door = createDoor({ members, save, allowed: () => time.KnocksAllowed });
  const players = new Map(); // id → { seat, name, key, founder, send, heard, holds, copy, status, link, asked }
  const links = new Map();   // member key → how steady they have been, over reloads and dropouts too
  const seats = new Map();   // member key → { seat, until }: somebody who reloads sits down again, and
                             // until then nobody else gets the seat of somebody who dropped
  let host = '';             // the id that plays the rules
  let pending = null;        // { id, since, asked }: named host, not yet ready
  let gathering = 0;         // when a room that starts again stops waiting for copies
  let term = 0;              // goes up each time another is named host
  let number = 0;            // of the last thing the host said happened; never starts again
  let run = '';              // the name of the run the list is of
  let leg = '';              // the leg of it being played, and the ones before: see copies.js
  let past = [];
  let log = [];              // every `did` since the run was opened
  let opening = '';          // whose copy the players picked: they host, and open it
  let picked = '';           // and the next run opened, if it goes on from this leg, is that one
  let settled = '';          // the run the players picked over the other copies
  const failed = new Set();  // who couldn't take over this time
  let build = '';            // which version of the game the players in the room have
  let pinged = -Infinity;    // when everybody was last asked "still there?"
  let ping = 0;              // the number of that question
  let beaten = 0;            // since when somebody else has been clearly steadier than the host
  let asked = -Infinity;     // when the host was last asked to hand over
  let askedFor = '';         // and for whom
  let lastBeat = now();
  let moved = -Infinity;     // when one last did for the sake of a steadier link

  const here = () => [...players.values()].map(({ seat, name, founder }) => ({ seat, name, founder })).sort((a, b) => a.seat - b.seat);
  const hostSeat = () => players.get(host)?.seat ?? 0;
  const tell = (msg) => { for (const p of players.values()) p.send(msg); };
  // The copies to choose between. Nobody has to while there is no host to open one.
  const copies = () => {
    if (!hostSeat()) return [];
    const held = [...players.values()].filter((p) => p.copy).map(({ seat, name, copy }) => ({ seat, name, copy }));
    return choices(held, log.length ? { leg, past } : null, hostSeat(), time.CopiesApartMinutes)
      .map(({ seat, name, copy, live = false }) => ({ seat, name: name ?? '', day: copy?.day, minute: copy?.minute, cents: copy?.cents, live }));
  };
  // Whether they hold a copy the players may still pick. Hosting would put it aside.
  const holdsOther = (p) => Boolean(log.length && p.copy) && relate(p.copy, { leg, past }, time.CopiesApartMinutes) !== 'held';
  const settle = () => { for (const p of players.values()) p.copy = null; };
  const who = () => {
    tell({ t: 'who', here: here(), host: hostSeat(), term, leg, past, knocks: door.knocks(), copies: copies() });
    // All that somebody at the door is told: whether anybody is in to ask.
    for (const { name, send } of door.waiting.values()) send({ t: 'knocking', named: Boolean(name), home: players.size > 0 });
  };
  const linkOf = (key) => {
    if (!links.has(key)) links.set(key, createLink({ window: () => time.PingWindow, gapMs: () => time.GapMs }));
    return links.get(key);
  };
  // What the choice of a host goes by.
  const steady = ({ seat, link, status }) => ({
    seat, willing: status.willing, fits: !status.hidden && !status.phone, known: link.asked >= time.PingsToJudge, gaps: link.gaps, slow: link.slow, middle: link.middle,
  });
  // The same for the players to see.
  const shown = () => [...players.values()].map((p) => {
    const { seat, known, gaps, middle } = steady(p);
    const { willing, phone, hidden, keep } = p.status;
    return { seat, known, gaps, ms: Math.round(middle), keep, why: !willing ? 'unwilling' : phone ? 'phone' : hidden ? 'hidden' : '' };
  });
  // Somebody who came after the players picked, with a copy of their own, hasn't been asked yet.
  const history = (p) => ({ t: 'history', term, num: number, run, leg, past, settled: settled === run && !p.copy, entries: log });

  // `had`: the seat somebody says they had, for a room that has started again.
  function freeSeat(key, had) {
    const kept = seats.get(key)?.seat || (Number.isInteger(had) && had >= 1 && had <= maxPlayers ? had : 0);
    const taken = new Set([...players.values()].filter((p) => p.key !== key).map((p) => p.seat));
    for (const [other, { seat, until }] of seats) if (other !== key && until > now()) taken.add(seat);
    if (kept && !taken.has(kept)) return kept;
    for (let seat = 1; seat <= maxPlayers; seat += 1) if (!taken.has(seat)) return seat;
    return 0;
  }

  // Names the next host: the steadiest of those heard from lately, or the one asked for.
  // Until they answer there is no host, and no command is taken.
  // `fork`: the last host dropped, and may be playing on by itself.
  function elect(but = '', wanted = '', fork = true) {
    host = '';
    pending = null;
    beaten = 0;
    askedFor = '';
    const fit = [...players].filter(([id, p]) => id !== but && !failed.has(id) && now() - p.heard <= time.HostSilentMs);
    fit.sort(([a, one], [b, other]) => (b === wanted) - (a === wanted) || holdsOther(one) - holdsOther(other) || bySteadiness(steady(one), steady(other)));
    term += 1;
    tell({ t: 'hosting', term, seat: fit[0]?.[1].seat ?? 0 });
    if (!fit.length) return;
    pending = { id: fit[0][0], since: now(), fork };
    const open = pending.id === opening;
    opening = '';
    picked = open ? fit[0][1].copy.leg : '';
    fit[0][1].send({ t: 'host', term, num: number, open, fork });
  }

  // Asks everybody "still there?", and counts the answers that didn't come.
  function ask() {
    for (const p of players.values()) {
      while (p.asked.length && now() - p.asked[0].at >= time.GapMs) {
        p.asked.shift();
        p.link.add(time.GapMs);
      }
    }
    if (now() - pinged < time.PingEveryMs) { tell({ t: 'alive' }); return; }
    pinged = now();
    ping += 1;
    for (const p of players.values()) p.asked.push({ ping, at: pinged });
    tell({ t: 'alive', ping, links: shown() });
  }

  // Moves the hosting while everybody is connected: to somebody who has been clearly
  // steadier for a while, or at once from a host who would rather not. The host is asked,
  // and picks a calm moment.
  function judge() {
    const current = players.get(host);
    // Before a run is open, whoever made the room is still at the title, about to open one.
    if (!current || !log.length || current.status.keep) { beaten = 0; return; }
    const is = steady(current);
    const by = { fewerGaps: time.ClearlyFewerGaps, slowerMs: time.ClearlySlowerMs };
    // Two links as bad as each other would take turns at being the better one.
    const resting = now() - moved < time.MoveAgainMinutes * 60000;
    const better = [...players].filter(([id, p]) => {
      if (id === host || holdsOther(p) || now() - p.heard > time.GapMs) return false;
      const other = steady(p);
      return clearlySteadier(other, is, by) && !(resting && other.willing === is.willing && other.fits === is.fits);
    })
      .sort(([, a], [, b]) => bySteadiness(steady(a), steady(b)));
    if (!better.length) { beaten = 0; return; }
    beaten ||= now();
    const wait = time.SteadierForSeconds * 1000;
    if ((current.status.willing && now() - beaten < wait) || now() - asked < wait) return;
    asked = now();
    askHost(better[0][0]);
  }

  // Asks the host to hand over to somebody, or with '' to nobody after all.
  // `pick`: the players chose, so what the host ticked doesn't count.
  function askHost(to, pick = false) {
    askedFor = to;
    if (!pick) opening = '';
    players.get(host).send({ t: 'ask', term, to, pick });
  }

  // Without a list yet, a copy has to come first.
  function again() {
    if (!log.length && [...players].some(([id, p]) => p.holds && !failed.has(id))) { host = ''; gathered(); } else elect();
  }

  // A room that starts again takes the copy that got furthest.
  function gathered() {
    gathering = 0;
    const holders = [...players].filter(([id, p]) => p.holds && !failed.has(id)).sort(([, a], [, b]) => b.holds.term - a.holds.term || b.holds.num - a.holds.num);
    if (!holders.length) { elect(); return; }
    const [, best] = holders[0];
    term = Math.max(term, ...holders.map(([, p]) => p.holds.term));
    pending = { id: holders[0][0], since: now() }; // no copy in time and another is asked
    best.send({ t: 'give' });
  }

  return {
    get host() { return host; },
    get term() { return term; },
    get players() { return here(); },
    get log() { return log; },
    has: (id) => players.has(id) || door.waiting.has(id),

    // A player arrives: { name, key, holds, times, build }. Gives back their seat, or 0 when
    // they have to be let in first, the room is full, or they have another version of the
    // game: theirs would drift.
    join(id, hello, send) {
      if (typeof hello.key !== 'string' || !hello.key || hello.key.length > MAX_KEY) return 0;
      const others = [...players].filter(([, p]) => p.key !== hello.key).length;
      if (others && build && hello.build && hello.build !== build) { send({ t: 'oldbuild' }); return 0; }
      if (!anyone && !door.knows(hello.key)) {
        if (players.size >= maxPlayers) send({ t: 'full' });
        else if (door.knock(id, hello, send, now())) who();
        return 0;
      }
      door.waiting.delete(id);
      build = hello.build || build;
      if (!players.size) for (const row of ROOM_ROWS) if (Number.isFinite(hello.times?.[row]) && hello.times[row] > 0) time[row] = hello.times[row];
      // The same member in a second tab: the newer one plays.
      for (const [otherId, p] of players) {
        if (p.key === hello.key && otherId !== id) {
          p.send({ t: 'replaced' });
          this.leave(otherId);
        }
      }
      const known = players.get(id);
      const seat = known?.seat ?? freeSeat(hello.key, hello.seat);
      if (!seat) { send({ t: 'full' }); return 0; }
      door.add(hello.key, cleanName(hello.name));
      const name = door.nameOf(hello.key) || `Player ${seat}`;
      const player = { seat, name, key: hello.key, founder: door.founder(hello.key), send, heard: now(), holds: holdsOf(hello.holds), copy: copyOf(hello.copy), status: statusOf(hello.status), link: linkOf(hello.key), asked: [] };
      players.set(id, player);
      seats.set(hello.key, { seat, until: 0 });

      // Nothing has happened here yet, and somebody arrives with a copy of a run: this room
      // has started again. Wait a moment for the others' copies.
      if (!log.length && player.holds && !gathering && !pending) {
        host = '';
        pending = null;
        gathering = now() + time.GatherMs;
      }
      const first = !host && !pending && !gathering && !log.length && players.size === 1;
      if (first) { host = id; term += 1; }
      send({ t: 'welcome', seat, host: hostSeat(), term, here: here() });
      if (id !== host) {
        if (log.length) send(history(player));
        if (!host && !pending && !gathering) elect();
      }
      who();
      return seat;
    },

    // bye: they closed the page, rather than dropped.
    leave(id, bye = false) {
      if (door.waiting.delete(id)) who();
      const player = players.get(id);
      if (!player) return;
      if (now() - player.heard >= time.GapMs) player.link.add(time.GapMs); // they dropped
      if (!bye) seats.set(player.key, { seat: player.seat, until: now() + time.SeatKeptMinutes * 60000 });
      players.delete(id);
      failed.delete(id);
      if (id === host || id === pending?.id) { if (gathering) { host = ''; pending = null; } else elect(); }
      else if (id === askedFor && host) askHost(''); // a host still busy would give it to nobody
      who();
    },

    receive(id, msg) {
      const outside = door.waiting.get(id);
      if (outside) { outside.heard = now(); return; } // nothing they say counts
      const player = players.get(id);
      if (!player || !msg) return;
      player.heard = now();
      const hosting = id === host && msg.term === term;
      if (msg.t === 'cmd') {
        // The seat comes from the connection, never from the message.
        if (host) players.get(host).send({ t: 'cmd', seat: player.seat, n: msg.n, line: String(msg.line).slice(0, MAX_LINE) });
        else player.send({ t: 'refused', n: msg.n, why: 'NoHost' });
      } else if (msg.t === 'did') {
        // Only the host, only for this term: that is what keeps two hosts from both counting.
        if (!hosting) return;
        if (msg.fresh) {
          log = [];
          run = msg.run;
          leg = legOf(msg.leg);
          past = pastFrom(msg.past) || [];
          if (picked && past.at(-1)?.leg === picked) {
            settled = run;
            settle();
          }
          picked = '';
        }
        number += 1;
        const did = { ...msg, num: number, ...(msg.fresh ? { settled: settled === run } : {}) };
        log.push(did);
        for (const [otherId, p] of players) if (otherId !== host) p.send(did);
        if (msg.fresh) who(); // the copies stand differently to this run
      } else if (msg.t === 'refused') {
        if (!hosting) return;
        for (const p of players.values()) if (p.seat === msg.seat) p.send({ t: 'refused', n: msg.n, why: msg.why });
      } else if (msg.t === 'ready') {
        if (id !== pending?.id || msg.term !== term) return;
        host = id;
        pending = null;
        if (legOf(msg.leg)) {
          leg = msg.leg;
          past = pastFrom(msg.past) || [];
        }
        // Their save is of the run being played from here on.
        if (!picked) player.copy = null;
        failed.clear();
        who();
      } else if (msg.t === 'failed') {
        if (id !== pending?.id || msg.term !== term) return;
        failed.add(id);
        elect();
      } else if (msg.t === 'takeover') {
        if (host && id !== host && !players.get(host).status.keep && !opening && !holdsOther(player)) askHost(id);
      } else if (msg.t === 'pick') {
        const one = host && copies().find(({ seat }) => seat === msg.seat);
        if (!one) return;
        if (one.seat !== hostSeat()) {
          [opening] = [...players].find(([, p]) => p.seat === one.seat);
          askHost(opening, true);
        } else if (log.length) {
          if (opening) askHost(''); // somebody picked another before, and the host was busy
          settled = run;
          settle();
          tell({ t: 'settled', run });
          who();
        } else {
          if (opening) askHost('');
          picked = players.get(host).copy?.leg || '';
          players.get(host).send({ t: 'open' });
        }
      } else if (msg.t === 'yield') {
        if (!hosting) return;
        if (msg.to) moved = now();
        elect(id, opening || msg.to, false);
      } else if (msg.t === 'history') { // the copy a restarted room asked for
        if (log.length || host) return;
        log = msg.entries;
        run = msg.run;
        leg = legOf(msg.leg);
        past = pastFrom(msg.past) || [];
        number = msg.num;
        for (const [otherId, p] of players) if (otherId !== id) p.send(history(p));
        elect('', id);
      } else if (msg.t === 'here') {
        const at = player.asked.findIndex((one) => one.ping === msg.ping);
        if (at >= 0) player.link.add(now() - player.asked.splice(at, 1)[0].at);
      } else if (msg.t === 'status') {
        player.status = statusOf(msg);
      } else if (msg.t === 'name') {
        door.add(player.key, cleanName(msg.name));
        player.name = door.nameOf(player.key) || player.name;
        who();
      } else if (msg.t === 'letin') {
        const newcomer = door.answer(msg.who, msg.ok === true);
        if (newcomer) {
          door.add(newcomer.hello.key, newcomer.name);
          this.join(msg.who, newcomer.hello, newcomer.send);
        }
        who();
      } else if (msg.t === 'remove') {
        const [other, member] = [...players].find(([, p]) => p.seat === msg.seat) || [];
        if (!player.founder || !member || member === player) return;
        door.remove(member.key);
        member.send({ t: 'removed' });
        this.leave(other, true);
        seats.delete(member.key);
      } else if (msg.t === 'resync') {
        player.send(history(player));
      }
    },

    // Called a few times a second: who has gone quiet, and who has to take over.
    beat() {
      // The room itself slept (a closed laptop): nobody was silent, it just didn't hear them.
      const slept = now() - lastBeat;
      lastBeat = now();
      if (slept > time.GapMs) {
        for (const one of door.waiting.values()) one.heard += slept;
        for (const p of players.values()) {
          p.heard += slept;
          p.asked = [];
        }
      }
      for (const [id, p] of players) if (now() - p.heard > time.GoneMs) this.leave(id);
      for (const [id, one] of door.waiting) if (now() - one.heard > time.GoneMs) this.leave(id); else one.send({ t: 'alive' });
      if (gathering && now() >= gathering) gathered();
      const current = players.get(host);
      // Silent for too long, and somebody else heard since: so it is the host's link that is
      // down, not the room's own.
      if (current && now() - current.heard > time.HostSilentMs && [...players.values()].some((p) => p.heard > current.heard)) elect(host);
      if (pending && now() - pending.since > time.ReadyMs) {
        failed.add(pending.id);
        again();
      }
      // Nobody could: try everybody again.
      if (!host && !pending && !gathering && players.size) {
        failed.clear();
        again();
      }
      judge();
      ask();
    },
  };
}
