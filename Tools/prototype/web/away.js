// Texts while you were out, and the days you've dropped in (docs/mobile-game.md, step 5).
//
// The game decides what was waiting (core/Away.cpp). The page only reads the phone's clock,
// which anybody can set to anything, so nothing here is worth anything: the text was coming
// anyway, there is at most one a game day, and the count of days is a number on a card.

export const SEEN = 'fa.seen';     // when a run was last in front of you, in milliseconds
export const VISITS = 'fa.visits'; // { days, last }: the days you've dropped in, and the newest one

const DAY_MS = 86400000;
const pad = (number) => String(number).padStart(2, '0');

// The day by the phone's own calendar, as 2026-12-23.
export function dayOf(now) {
  const date = new Date(now);
  return `${date.getFullYear()}-${pad(date.getMonth() + 1)}-${pad(date.getDate())}`;
}

// Whether the run has been left for this long. A clock that was set back reads as no time at all.
export const wasAway = (seen, now, hours) => Number.isFinite(seen) && now - seen >= hours * 3600000;

// The count only goes up, so a missed day costs nothing. A day counts once, and an earlier day
// never does. A newest day far ahead of the clock came from a wrong clock, and is let go of.
export function countVisit(visits, now) {
  const days = Number.isSafeInteger(visits?.days) && visits.days > 0 ? visits.days : 0;
  const last = typeof visits?.last === 'string' ? visits.last : '';
  const today = dayOf(now);
  if (today > last) return { days: days + 1, last: today };
  return { days, last: last > dayOf(now + 2 * DAY_MS) ? today : last };
}

// A run is in front of you now.
export const noteSeen = (store, now = Date.now()) => store.write(SEEN, now);

// Opening a run, or coming back to it: counts today, and says whether it had been left for `hours`.
export function arrive(store, hours, now = Date.now()) {
  const away = wasAway(store.read(SEEN), now, hours);
  const visits = countVisit(store.read(VISITS), now);
  store.write(VISITS, visits);
  noteSeen(store, now);
  return { away, days: visits.days };
}
