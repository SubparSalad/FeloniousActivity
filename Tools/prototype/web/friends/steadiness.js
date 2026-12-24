// How even a player's link to the room is. The game sends a few small messages a second, so
// speed hardly matters. What everybody feels is a link that goes quiet and comes back.
//
// The room asks each player "still there?" and times the answers. One that takes GapMs or
// longer, or never comes, is late. Late answers in a row are one gap.

export function createLink({ window, gapMs }) {
  const trips = []; // ms, oldest first
  let sums = null;  // worked out once per answer, however often they are asked for
  const add = (ms) => {
    trips.push(Math.min(ms, gapMs()));
    while (trips.length > window()) trips.shift();
    sums = null;
  };
  const work = () => {
    const sorted = Float64Array.from(trips).sort();
    const at = (share) => (sorted.length ? sorted[Math.ceil(sorted.length * share) - 1] : 0);
    const late = trips.map((ms) => ms >= gapMs());
    return {
      gaps: late.filter((is, i) => is && !late[i - 1]).length,
      slow: at(0.95), // only one answer in twenty takes longer
      middle: at(0.5),
    };
  };
  return {
    add,
    get asked() { return trips.length; },
    get gaps() { return (sums ??= work()).gaps; },
    get slow() { return (sums ??= work()).slow; },
    get middle() { return (sums ??= work()).middle; },
  };
}

// Sorts players the best host first. Each is { willing, fits, known, gaps, slow, middle, seat }.
// fits: at a computer with the game in view. known: asked often enough to tell.
export function bySteadiness(a, b) {
  if (a.willing !== b.willing) return b.willing - a.willing;
  if (a.fits !== b.fits) return b.fits - a.fits;
  if (a.known !== b.known) return b.known - a.known;
  if (!a.known) return a.seat - b.seat;
  return a.gaps - b.gaps || a.slow - b.slow || a.middle - b.middle || a.seat - b.seat;
}

// Whether it is worth moving the hosting while everybody is connected. A few milliseconds
// aren't: a move is something the players see.
export function clearlySteadier(one, host, { fewerGaps, slowerMs }) {
  if (one.willing !== host.willing) return one.willing;
  if (one.fits !== host.fits) return one.fits;
  if (!one.known || !host.known || one.gaps > host.gaps) return false;
  return (host.gaps - one.gaps >= fewerGaps && host.gaps >= 2 * one.gaps) || (host.slow - one.slow >= slowerMs && host.slow >= 2 * one.slow);
}
