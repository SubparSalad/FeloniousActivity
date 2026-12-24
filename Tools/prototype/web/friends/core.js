// Stands in for core.js on the friends page (friends.html), where the screens ask for the
// core. Every window in the room plays the game; the host's goes first and the others play
// what it did. The rest of the page is the same as the solo game.

import { loadCore as loadGame } from '../core.js';
import { createMember, fingerprint } from './member.js';
import { createPanel } from './panel.js';
import { walkedOff } from './seen.js';
import { canConnect, connect } from './wire.js';

const LETTERS = 'ABCDEFGHJKMNPQRSTUVWXYZ'; // no look-alikes
// This device's copy of the room's list. A room joined by link keeps its own, so that playing
// at a friend's never writes over your crew's run.
const JOINED = new URLSearchParams(location.search).has('join');
const HISTORY = JOINED ? 'crew/friends.guest.history' : 'crew/friends.history';
const DROP_MS = 10000;

const pick = (count) => Array.from(crypto.getRandomValues(new Uint8Array(count)), (byte) => LETTERS[byte % LETTERS.length]).join('');

// Kept for this window, so that reloading it keeps the room and the seat.
function kept(name, make) {
  const key = `friends.${name}`;
  let value = sessionStorage.getItem(key);
  if (!value) sessionStorage.setItem(key, value = make());
  return value;
}

function crewCode() {
  let code = localStorage.getItem('crew/friends.code');
  if (!code) localStorage.setItem('crew/friends.code', code = pick(5));
  return code;
}

// The copy is of one room's run: another room's is left alone. It is only good while the run
// is warm, and for the version of the game that made it: the same lines would play
// differently on other numbers, so a later day goes on from the save instead. A device
// that keeps nothing, or has no room left, goes without.
const copyOf = (code, build, heard, lasts) => ({
  read() {
    try {
      const saved = JSON.parse(localStorage.getItem(HISTORY));
      const good = saved?.code === code && saved.build === build && Date.now() - saved.at < lasts;
      return good ? saved : null;
    } catch (error) {
      return null;
    }
  },
  write(copy) {
    try {
      localStorage.setItem(HISTORY, JSON.stringify({ code, build, at: heard(), ...copy }));
    } catch (error) { /* full */ }
  },
  aside(copy) {
    try {
      localStorage.setItem(`${HISTORY}.aside`, JSON.stringify(copy));
    } catch (error) { /* full */ }
  },
  erase() {
    for (const key of ['crew/friends.history', 'crew/friends.guest.history']) {
      localStorage.removeItem(key);
      localStorage.removeItem(`${key}.aside`);
    }
  },
});

// Which version of the game this page has: the rules' code and their tables. Both engines of
// one build give the same answers, so it is the same stamp on every device.
// A page that can't read its own code again (the link just went) joins without one.
async function stamp(rules) {
  try {
    const answer = await fetch(new URL('../sim.mjs', import.meta.url));
    return answer.ok ? String(fingerprint({ code: await answer.text(), rules })) : '';
  } catch (error) {
    return '';
  }
}

// Whether the page is being come back to just now. This listener is added before the
// screens' own, which may then send a line by itself.
let returning = false;
document.addEventListener('visibilitychange', () => {
  if (document.visibilityState !== 'visible') return;
  returning = true;
  setTimeout(() => { returning = false; });
});

// Where the room is. The room program on a home network says so, with the links other PCs
// can open; a page from anywhere else has its room in this browser.
async function program() {
  try {
    const answer = await fetch(new URL('./room-here', import.meta.url));
    const links = answer.ok ? (await answer.json()).links : null;
    return Array.isArray(links) ? links : null;
  } catch (error) {
    return null;
  }
}

export async function loadCore(options) {
  const real = await loadGame(options);
  const home = await program();
  if (!home && !canConnect()) {
    createPanel({ missing: true });
    return real;
  }
  const asked = (new URLSearchParams(location.search).get('join') || '').toUpperCase().replace(/[^A-Z]/g, '').slice(0, 5);
  // In the room program the crew's code stays, so yesterday's link and run still work.
  const code = asked || (home ? crewCode() : kept('code', () => pick(5)));
  const key = kept('member', () => pick(20));
  // The host opens the page as "localhost", which means nothing on another PC.
  const local = ['localhost', '127.0.0.1', '[::1]'].includes(location.hostname);
  const link = `${(local && home?.[0]) || location.origin}${location.pathname}?join=${code}`;
  const build = await stamp(real.rules);
  const lasts = real.rules.tuning.CopyCountsMinutes * 60000;
  let heard = 0; // when the room last spoke, by the clock on the wall
  const keep = copyOf(code, build, () => heard, lasts);
  const member = createMember(real, () => window.fa, { hosting: !asked, keep, returning: () => returning });
  let wire = null;
  const panel = createPanel({
    code,
    link,
    onPause: () => member.core.send(member.paused() ? 'unpause' : 'pause'),
    onTakeover: () => member.takeover(),
    onDrop: () => wire.drop(DROP_MS),
  });
  member.listen(panel);
  // Back after a long sleep: what this window holds is old, and would be played over what
  // the others have. It starts fresh, as a new window does.
  member.listen(() => {
    if (heard && Date.now() - heard > lasts) location.reload();
    heard = Date.now();
  });
  // A hidden window's timers slow to a crawl, but the room's messages still arrive: the
  // host's clock goes by those too.
  member.listen((msg) => { if (msg.t === 'alive') member.beat(); });
  wire = connect(code, {
    program: Boolean(home),
    hello: () => {
      const { GoneMs, HostSilentMs, ReadyMs, GatherMs } = real.rules.tuning;
      return { name: '', key, seat: member.seat(), build, holds: member.holds(), times: { GoneMs, HostSilentMs, ReadyMs, GatherMs } };
    },
    onMessage: member.onMessage,
    leaving: () => member.keep(),
  });
  member.connect(wire);
  let planted = false;
  setInterval(() => {
    const view = member.core.view();
    const at = window.fa; // the screens, once they are up
    panel.update(view, {
      seat: member.seat(),
      host: member.hostSeat(),
      hosting: member.hosting(),
      paused: member.paused(),
      lost: wire.quiet() > real.rules.tuning.HostSilentMs,
    });
    if (!at) return;
    // The screens don't say when somebody steps away, so it is said for them.
    for (const line of walkedOff(view, member.seat(), at.open, at.room.spot)) at.take(member.core.send(line));
    // Cuts made on a plant somebody else then finished don't belong to the next one.
    if (planted && view.pot && !view.pot.planted) at.screens.trim.forget();
    planted = Boolean(view.pot?.planted);
  }, 300);
  return member.core;
}
