// How two copies of a crew's run stand to each other. A run is played in legs, each with a
// name of its own: one starts when the run is opened, and when a new host carries on after
// the last one dropped, who may be playing on too. A copy says which leg it is from, how far
// it got, and which legs came before, each with the minute the next one went on from:
// { leg, minute, day, cents, past: [{ leg, upto }] }.

const PAST_KEPT = 100; // legs
const text = (value) => typeof value === 'string' && value.length > 0 && value.length <= 40;

export const newLeg = () => `${Date.now().toString(36)}${Math.floor(Math.random() * 1e6).toString(36)}`;
export const legOf = (said) => (text(said) ? said : '');

// The legs somebody said came before, or null when that isn't a list of them.
export function pastFrom(said) {
  if (!Array.isArray(said) || !said.every((one) => text(one?.leg) && Number.isFinite(one.upto))) return null;
  return said.slice(-PAST_KEPT).map(({ leg, upto }) => ({ leg, upto }));
}

// What somebody said of their copy, or null when it isn't one.
export function copyOf(said) {
  const past = pastFrom(said?.past);
  if (!past || !text(said.leg) || ![said.minute, said.day, said.cents].every(Number.isFinite)) return null;
  return { leg: said.leg, minute: said.minute, day: said.day, cents: said.cents, past };
}

// The legs behind a new one that goes on from this copy at this minute.
export const pastOf = (copy, minute) => (copy ? [...copy.past, { leg: copy.leg, upto: minute }].slice(-PAST_KEPT) : []);

// How a copy stands to a run that is being played, or to another copy:
//   'held'  all of it is in there, but for `apart` minutes of the game nobody would miss
//   'more'  both go on from the same run, and this one has play the other hasn't got
//   'other' another run altogether
// A run being played may leave out its minute: then it is the room's, further on by the second.
export function relate(copy, live, apart) {
  const ends = ({ leg, minute, past }) => [...past, { leg, upto: minute ?? Infinity }];
  const theirs = ends(live);
  // The last leg they have in common, and how far along it they were together.
  for (const one of ends(copy).reverse()) {
    const other = theirs.find(({ leg }) => leg === one.leg);
    if (other) return copy.minute <= Math.min(one.upto, other.upto) + apart ? 'held' : 'more';
  }
  return 'other';
}

// The copies the players have to choose between: [] when there is nothing to choose.
// held: [{ seat, copy }]. live: the run being played, or null at the title. `host`: the seat
// of the host, whose copy Continue would open.
export function choices(held, live, host, apart) {
  if (live) {
    const others = held.filter(({ seat, copy }) => seat !== host && relate(copy, live, apart) === 'more');
    return others.length ? [{ seat: host, live: true }, ...distinct(others, apart)] : [];
  }
  const own = held.find(({ seat }) => seat === host);
  const left = distinct(held, apart).filter((one) => one !== own);
  // All of it is in the host's: nothing to ask.
  if (own && left.every((one) => within(one, own, apart))) return [];
  return own ? [own, ...left] : left;
}

const within = (a, b, apart) => relate(a.copy, b.copy, apart) === 'held';

// Leaves out every copy that is all in another one, and of those alike all but the furthest.
function distinct(held, apart) {
  const whole = held.filter((one) => !held.some((other) => within(one, other, apart) && !within(other, one, apart)));
  const kept = [];
  for (const one of whole.sort((a, b) => b.copy.minute - a.copy.minute)) {
    if (!kept.some((other) => within(one, other, apart))) kept.push(one);
  }
  return kept.sort((a, b) => a.seat - b.seat);
}
