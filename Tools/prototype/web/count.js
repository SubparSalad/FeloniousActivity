// The visitor counter (docs/research/ads-and-visitor-counts.md). It tells us how far people get:
// six moments, each at most once an opening. It sends no names, nothing typed and nothing from a
// Sandbox run, and it stores nothing on the device.
//
// It is switched off. Until online.js has an address to count to, it notes and sends nothing.

import { dayOf } from './away.js';
import { ONLINE } from './online.js';

const MOMENTS = ['opened', 'played', 'first-harvest', 'first-sale', 'day-ended', 'came-back'];
// A player who has one of these stickers got past that moment before.
const STICKERS = { 'first-harvest': 'FromScratch', 'first-sale': 'OpenForBusiness' };

// The Off switch, for the settings page. There is nothing to switch off until the counter is on.
export const countRow = (switches = ONLINE) => (switches.counter ? [{
  key: 'CountVisits', tab: 'Controls', name: 'Count my visits',
  help: 'Counts how far players get, such as a first sale. It never sends a name or anything you type. Off sends nothing.', fallback: true,
}] : []);

const OPTIONS = { mode: 'no-cors', credentials: 'omit', referrerPolicy: 'no-referrer', cache: 'no-store', keepalive: true };

// Sends one moment to GoatCounter, the counting service.
export const sendTo = (switches) => (moment) => {
  // Only from the game's own site, so that a copy running anywhere else counts nothing.
  if (!switches.site || location.origin !== new URL(switches.site).origin) return;
  const address = new URL(switches.counter);
  // The opening is the visit itself. GoatCounter calls every other moment an event.
  address.searchParams.set('p', moment === 'opened' ? '/' : moment);
  if (moment !== 'opened') address.searchParams.set('e', 'true');
  // With no signal the count is lost. That is nothing to bother the player with.
  fetch(address, OPTIONS).catch(() => {});
};

// `allowed` is whether to count at all. `mayLook` is whether to look at what the game keeps on the
// device to tell a first time from a second. Europe's strictest reading of the law wants a yes for
// that. Without it, coming back, a first harvest and a first sale aren't counted.
export function createCounter({ switches = ONLINE, allowed = () => true, mayLook = () => true, send = sendTo(switches), clock = Date.now } = {}) {
  const noted = []; // everything sent since the page opened, for a test and a debug page
  const done = new Set(); // what not to send again
  let days; // the days dropped in, as of the last opening that counted
  let deletedOn = ''; // the calendar day of "Delete everything", until a later one is here
  // Asked every time, so that the Off switch works at once.
  const on = () => Boolean(switches.counter) && allowed();

  function once(moment) {
    if (!on() || done.has(moment)) return;
    done.add(moment);
    noted.push(moment);
    send(moment);
  }

  return {
    noted,
    // After "Delete everything" the days dropped in start over. Today isn't counted twice.
    forget() {
      if (!days) return;
      days = 1;
      deletedOn = dayOf(clock());
    },
    // Called as the page opens, and again each time the player returns to it.
    opened(visitDays) {
      // The next day is the first day again by the device's count, so only the calendar tells.
      if (deletedOn && dayOf(clock()) > deletedOn) {
        days = 0;
        deletedOn = '';
      }
      const now = mayLook() ? Math.max(visitDays, 1) : 1; // on a first visit the page says 0 until a run starts
      if (!on() || now <= days) return;
      days = now;
      done.clear(); // a new day on a page left open counts like a new opening
      once('opened');
      if (now > 1) once('came-back');
    },
    // `book` is the game's view.book. Its `counts` is false in a Sandbox run.
    note(moment, book) {
      // Thrown even when switched off, or a typing mistake would hide until the switch goes on.
      if (!MOMENTS.includes(moment)) throw new Error(`The counter doesn't know "${moment}"`);
      if (!book?.counts) return;
      if (moment in STICKERS && (!mayLook() || book.earned.includes(STICKERS[moment]))) return;
      once(moment);
    },
  };
}
