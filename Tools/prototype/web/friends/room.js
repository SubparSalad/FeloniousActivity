// The room: the meeting point everybody in a friends game connects to. It runs no rules.
// It hands out seats, says who hosts, numbers what the host says happened, and keeps that
// whole list from the run's start, so anybody can play it and be where the host is. When
// the host drops it names another, who has been playing the same list all along.
//
// It knows nothing about where it runs: each player is just a `send` function, and time is
// whatever `now` says. The same code sits in a shared worker here (worker.js), and can sit
// in a small program on a PC or in a cloud worker. The messages are listed in
// docs/multiplayer.md, "Friends in the demo".

export const MAX_PLAYERS = 4;
export const MAX_LINE = 200; // no command is near it, and the rules fall over on a huge one

// The rows of tuning.csv the room goes by. A player brings them in its hello.
const TIMES = { GoneMs: 5000, HostSilentMs: 4000, ReadyMs: 3000, GatherMs: 3000 };

export function createRoom({ maxPlayers = MAX_PLAYERS, now = () => Date.now(), times = {} } = {}) {
  const time = { ...TIMES, ...times };
  const players = new Map(); // id → { seat, name, key, send, heard, holds }
  const seats = new Map();   // member key → seat, so somebody who reloads sits down again
  let host = '';             // the id that plays the rules
  let pending = null;        // { id, since, asked }: named host, not yet ready
  let gathering = 0;         // when a room that starts again stops waiting for copies
  let term = 0;              // goes up each time another is named host
  let number = 0;            // of the last thing the host said happened; never starts again
  let run = '';              // the name of the run the list is of
  let log = [];              // every `did` since the run was opened
  const failed = new Set();  // who couldn't take over this time
  let build = '';            // which version of the game the players in the room have

  const here = () => [...players.values()].map(({ seat, name }) => ({ seat, name })).sort((a, b) => a.seat - b.seat);
  const hostSeat = () => players.get(host)?.seat ?? 0;
  const tell = (msg) => { for (const p of players.values()) p.send(msg); };
  const who = () => tell({ t: 'who', here: here(), host: hostSeat(), term });
  const history = () => ({ t: 'history', term, num: number, run, entries: log });

  // `had`: the seat somebody says they had, for a room that has started again.
  function freeSeat(key, had) {
    const kept = seats.get(key) || (Number.isInteger(had) && had >= 1 && had <= maxPlayers ? had : 0);
    const taken = new Set([...players.values()].filter((p) => p.key !== key).map((p) => p.seat));
    if (kept && !taken.has(kept)) return kept;
    for (let seat = 1; seat <= maxPlayers; seat += 1) if (!taken.has(seat)) return seat;
    return 0;
  }

  // Names the next host: the lowest seat heard from lately. (Picking the steadiest link is
  // a later step.) Until they answer there is no host, and no command is taken.
  function elect(but = '', asked = '') {
    host = '';
    pending = null;
    const fit = [...players].filter(([id, p]) => id !== but && !failed.has(id) && now() - p.heard <= time.HostSilentMs);
    fit.sort(([a, one], [b, other]) => (b === asked) - (a === asked) || one.seat - other.seat);
    term += 1;
    tell({ t: 'hosting', term, seat: fit[0]?.[1].seat ?? 0 });
    if (!fit.length) return;
    pending = { id: fit[0][0], since: now() };
    fit[0][1].send({ t: 'host', term, num: number });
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
    has: (id) => players.has(id),

    // A player arrives: { name, key, holds, times, build }. Gives back their seat, or 0 when
    // the room is full or they have another version of the game: theirs would drift.
    join(id, hello, send) {
      const others = [...players].filter(([, p]) => p.key !== hello.key).length;
      if (others && build && hello.build && hello.build !== build) { send({ t: 'oldbuild' }); return 0; }
      build = hello.build || build;
      Object.assign(time, hello.times);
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
      const name = String(hello.name || `Player ${seat}`).slice(0, 20);
      const player = { seat, name, key: hello.key, send, heard: now(), holds: hello.holds || null };
      players.set(id, player);
      seats.set(hello.key, seat);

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
        if (log.length) send(history());
        if (!host && !pending && !gathering) elect();
      }
      who();
      return seat;
    },

    leave(id) {
      const player = players.get(id);
      if (!player) return;
      players.delete(id);
      failed.delete(id);
      if (id === host || id === pending?.id) { if (gathering) { host = ''; pending = null; } else elect(); }
      who();
    },

    receive(id, msg) {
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
        if (msg.fresh) { log = []; run = msg.run; }
        number += 1;
        const did = { ...msg, num: number };
        log.push(did);
        for (const [otherId, p] of players) if (otherId !== host) p.send(did);
      } else if (msg.t === 'refused') {
        if (!hosting) return;
        for (const p of players.values()) if (p.seat === msg.seat) p.send({ t: 'refused', n: msg.n, why: msg.why });
      } else if (msg.t === 'ready') {
        if (id !== pending?.id || msg.term !== term) return;
        host = id;
        pending = null;
        failed.clear();
        who();
      } else if (msg.t === 'failed') {
        if (id !== pending?.id || msg.term !== term) return;
        failed.add(id);
        elect();
      } else if (msg.t === 'takeover') {
        if (host && id !== host) players.get(host).send({ t: 'ask', term, to: id });
      } else if (msg.t === 'yield') {
        if (hosting) elect(id, msg.to);
      } else if (msg.t === 'history') { // the copy a restarted room asked for
        if (log.length || host) return;
        log = msg.entries;
        run = msg.run;
        number = msg.num;
        for (const [otherId, p] of players) if (otherId !== id) p.send(history());
        elect('', id);
      } else if (msg.t === 'resync') {
        player.send(history());
      }
    },

    // Called a few times a second: who has gone quiet, and who has to take over.
    beat() {
      for (const [id, p] of players) if (now() - p.heard > time.GoneMs) this.leave(id);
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
      tell({ t: 'alive' });
    },
  };
}
