// Who may come into a room. The code alone never opens the door: the first time, somebody
// already in the room says yes. From then on the newcomer's device holds a key of its own,
// and the room knows it again. The room keeps the keys scrambled, so nobody can read them
// back out of what it keeps.

const NAME = 20;    // letters
const WAITING = 3;  // this many newcomers at the door at once, so it can't be flooded

// Spaces and marks that would break a line or hide are left out.
export const cleanName = (name) => (typeof name === 'string' ? name : '').replace(/[\p{C}\p{Z}\s]+/gu, ' ').trim().slice(0, NAME).trim();

// SHA-256. The browser's own is missing from pages opened by a plain home address.
const primes = [];
for (let n = 2; primes.length < 64; n += 1) if (primes.every((p) => n % p)) primes.push(n);
const fraction = (x) => ((x - Math.floor(x)) * 2 ** 32) >>> 0;
const K = primes.map((p) => fraction(Math.cbrt(p)));
const START = primes.slice(0, 8).map((p) => fraction(Math.sqrt(p)));
const turn = (x, by) => (x >>> by) | (x << (32 - by));

export function scramble(text) {
  const bytes = new TextEncoder().encode(text);
  const data = new DataView(new ArrayBuffer(Math.ceil((bytes.length + 9) / 64) * 64));
  bytes.forEach((byte, i) => data.setUint8(i, byte));
  data.setUint8(bytes.length, 0x80);
  data.setUint32(data.byteLength - 4, bytes.length * 8);
  const sums = [...START];
  const w = new Uint32Array(64);
  for (let block = 0; block < data.byteLength; block += 64) {
    for (let i = 0; i < 16; i += 1) w[i] = data.getUint32(block + i * 4);
    for (let i = 16; i < 64; i += 1) {
      const [a, b] = [w[i - 15], w[i - 2]];
      w[i] = w[i - 16] + (turn(a, 7) ^ turn(a, 18) ^ (a >>> 3)) + w[i - 7] + (turn(b, 17) ^ turn(b, 19) ^ (b >>> 10));
    }
    let [a, b, c, d, e, f, g, h] = sums;
    for (let i = 0; i < 64; i += 1) {
      const one = (h + (turn(e, 6) ^ turn(e, 11) ^ turn(e, 25)) + ((e & f) ^ (~e & g)) + K[i] + w[i]) >>> 0;
      const two = ((turn(a, 2) ^ turn(a, 13) ^ turn(a, 22)) + ((a & b) ^ (a & c) ^ (b & c))) >>> 0;
      [a, b, c, d, e, f, g, h] = [(one + two) >>> 0, a, b, c, (d + one) >>> 0, e, f, g];
    }
    [a, b, c, d, e, f, g, h].forEach((x, i) => { sums[i] = (sums[i] + x) >>> 0; });
  }
  return sums.map((x) => x.toString(16).padStart(8, '0')).join('');
}

// members: [{ key (scrambled), name }], the one who opened the room first. save(members) is
// called when they change. allowed(): how many times a newcomer may be told no.
export function createDoor({ members = [], save = () => {}, allowed }) {
  let known = members.map(({ key, name }) => ({ key, name: cleanName(name) }));
  const refusals = new Map(); // scrambled key → how often they were told no
  const waiting = new Map();  // id → { key, name, hello, send, heard }
  const find = (key) => known.find((member) => member.key === key);
  const changed = () => save(known.map((member) => ({ ...member })));

  return {
    waiting,
    // Those the players can answer: with a name.
    knocks: () => [...waiting].filter(([, one]) => one.name).map(([who, { name }]) => ({ who, name })),
    // A room nobody has opened yet is the first comer's.
    knows: (key) => !known.length || Boolean(find(scramble(key))),
    founder: (key) => known[0]?.key === scramble(key),
    nameOf: (key) => find(scramble(key))?.name || '',
    add(key, name) {
      const hidden = scramble(key);
      const member = find(hidden);
      if (member && (!name || member.name === name)) return;
      if (member) member.name = name;
      else known.push({ key: hidden, name });
      changed();
    },
    remove(key) {
      const hidden = scramble(key);
      known = known.filter((member) => member.key !== hidden);
      changed();
    },
    // Somebody the room doesn't know. False when nobody is to be asked about them.
    knock(id, hello, send, now) {
      const key = scramble(hello.key);
      const left = allowed() - (refusals.get(key) || 0);
      if (left <= 0) { send({ t: 'notin', left: 0 }); return false; }
      // The same newcomer in a second tab, or on a new connection: the newer one asks.
      for (const [other, one] of waiting) {
        if (one.key !== key || other === id) continue;
        waiting.delete(other);
        one.send({ t: 'replaced' });
      }
      const name = cleanName(hello.name);
      waiting.delete(id);
      // (Somebody still typing a name keeps nobody else out.)
      if (name && [...waiting.values()].filter((one) => one.name).length >= WAITING) { send({ t: 'full' }); return false; }
      waiting.set(id, { key, name, hello, send, heard: now });
      return true;
    },
    // A player's answer. Gives back who it was about, once.
    answer(who, yes) {
      const one = waiting.get(who);
      if (!one?.name) return null;
      waiting.delete(who);
      if (yes) return one;
      const told = (refusals.get(one.key) || 0) + 1;
      refusals.set(one.key, told);
      one.send({ t: 'notin', left: Math.max(0, allowed() - told) });
      return null;
    },
  };
}
