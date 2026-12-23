// The room: the meeting point everybody in a friends game connects to. It runs no rules.
// It hands out seats, says who hosts, numbers what the host says happened, and keeps the
// newest snapshot and everything after it, so a late joiner can catch up.
//
// It knows nothing about where it runs: each player is just a `send` function. The same
// code can sit in one browser tab, in a small program on a PC, or in a cloud worker.
// The messages are listed in docs/multiplayer.md, "Friends in the demo".

export const MAX_PLAYERS = 4;
export const MAX_LINE = 200; // no command is near it, and the rules fall over on a huge one

export function createRoom({ maxPlayers = MAX_PLAYERS } = {}) {
  const players = new Map(); // id → { seat, name, key, send }
  const seats = new Map();   // member key → seat, so somebody who reloads sits down again
  let host = '';             // the id that plays the rules
  let term = 0;              // goes up each time the host changes
  let number = 0;            // of the last thing the host said happened; never starts again
  let snap = null;           // { num, data }: the newest full picture
  let tail = [];             // every `did` after that picture

  const here = () => [...players.values()].map(({ seat, name }) => ({ seat, name })).sort((a, b) => a.seat - b.seat);
  const hostSeat = () => players.get(host)?.seat ?? 0;
  const tell = (msg) => { for (const p of players.values()) p.send(msg); };
  const who = () => tell({ t: 'who', here: here(), host: hostSeat(), term });

  function freeSeat(key) {
    const kept = seats.get(key);
    const taken = new Set([...players.values()].filter((p) => p.key !== key).map((p) => p.seat));
    if (kept && !taken.has(kept)) return kept;
    for (let seat = 1; seat <= maxPlayers; seat += 1) if (!taken.has(seat)) return seat;
    return 0;
  }

  // Everything a newcomer needs: the newest picture and what happened after it.
  function catchUp(player) {
    if (snap) player.send({ t: 'snap', term, num: snap.num, data: snap.data });
    for (const did of tail) player.send(did);
  }

  return {
    get host() { return host; },
    has: (id) => players.has(id),
    get term() { return term; },
    get players() { return here(); },

    // A player arrives: { name, key }. Gives back their seat, or 0 when the room is full.
    join(id, hello, send) {
      // The same member in a second tab: the newer one plays.
      for (const [otherId, p] of players) {
        if (p.key === hello.key && otherId !== id) {
          p.send({ t: 'replaced' });
          this.leave(otherId);
        }
      }
      const seat = freeSeat(hello.key);
      if (!seat) { send({ t: 'full' }); return 0; }
      const name = String(hello.name || `Player ${seat}`).slice(0, 20);
      const player = { seat, name, key: hello.key, send };
      players.set(id, player);
      seats.set(hello.key, seat);
      if (!host) { host = id; term += 1; }
      send({ t: 'welcome', seat, host: hostSeat(), term, here: here() });
      if (id !== host) {
        players.get(host)?.send({ t: 'joined', seat });
        catchUp(player);
      }
      who();
      return seat;
    },

    leave(id) {
      const player = players.get(id);
      if (!player) return;
      players.delete(id);
      if (id === host) {
        host = '';
        tell({ t: 'hostgone' });
      } else {
        players.get(host)?.send({ t: 'left', seat: player.seat });
      }
      who();
    },

    receive(id, msg) {
      const player = players.get(id);
      if (!player || !msg) return;
      if (msg.t === 'cmd') {
        // The seat comes from the connection, never from the message.
        players.get(host)?.send({ t: 'cmd', seat: player.seat, n: msg.n, line: String(msg.line).slice(0, MAX_LINE) });
      } else if (msg.t === 'did' || msg.t === 'snap') {
        // Only the host, only for this term: that is what keeps two hosts from both counting.
        if (id !== host || msg.term !== term) return;
        if (msg.t === 'did') {
          number += 1;
          const did = { ...msg, num: number };
          tail.push(did);
          for (const [otherId, p] of players) if (otherId !== host) p.send(did);
        } else {
          snap = { num: number, data: msg.data };
          tail = [];
          for (const [otherId, p] of players) if (otherId !== host) p.send({ t: 'snap', term, num: number, data: msg.data });
        }
      } else if (msg.t === 'refused') {
        if (id !== host) return;
        for (const p of players.values()) if (p.seat === msg.seat) p.send({ t: 'refused', n: msg.n, why: msg.why });
      } else if (msg.t === 'resync') {
        catchUp(player);
      }
    },
  };
}
