// Texts while you were out, and the days you've dropped in (docs/browser/mobile-game.md, step 5).
//
// The game decides what was waiting (core/Away.cpp). The page only reads the phone's clock,
// which anybody can set to anything, so nothing here is worth anything: the text was coming
// anyway, there is at most one a game day, and the count of days is a number on a card.

export const WROTE = 'fa.wrote';   // when a regular last wrote because you'd been away, in milliseconds
export const VISITS = 'fa.visits'; // { days, last }: the days you've dropped in, and the newest one

const DAY_MS = 86400000;
const pad = (number) => String(number).padStart(2, '0');

// The day by the phone's own calendar, as 2026-12-23.
export function dayOf(now) {
  const date = new Date(now);
  return `${date.getFullYear()}-${pad(date.getMonth() + 1)}-${pad(date.getDate())}`;
}

// The count only goes up, so a missed day costs nothing. A day counts once, and an earlier day
// never does. A newest day far ahead of the clock came from a wrong clock, and is let go of.
export function countVisit(visits, now) {
  const days = Number.isSafeInteger(visits?.days) && visits.days > 0 ? visits.days : 0;
  const last = typeof visits?.last === 'string' ? visits.last : '';
  const today = dayOf(now);
  if (today > last) return { days: days + 1, last: today };
  return { days, last: last > dayOf(now + 2 * DAY_MS) ? today : last };
}

// Whether a regular may write again: `hours` have passed since the last time one did, however
// often you looked in between. With nothing to count from, or a time ahead of the clock (it
// was set wrong), the wait starts now.
export function textDue(store, hours, now = Date.now()) {
  const wrote = store.read(WROTE);
  if (!Number.isFinite(wrote) || wrote > now) {
    store.write(WROTE, now);
    return false;
  }
  return now - wrote >= hours * 3600000;
}

export const noteWrote = (store, now = Date.now()) => store.write(WROTE, now);

// The page was opened or came back: counts today. Says how many days you've dropped in.
export function dropIn(store, now = Date.now()) {
  const visits = countVisit(store.read(VISITS), now);
  store.write(VISITS, visits);
  return visits.days;
}
