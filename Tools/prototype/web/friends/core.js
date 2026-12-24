// Stands in for core.js on the friends page (friends.html), where the screens ask for the
// core. Every window in the room plays the game; the host's goes first and the others play
// what it did. The rest of the page is the same as the solo game.

import { potsOf } from '../pots.js';
import { loadCore as loadGame } from '../core.js';
import { deletedElsewhere } from '../settings.js';
import { cleanName } from './door.js';
import { createMember, fingerprint } from './member.js';
import { createPanel } from './panel.js';
import { ROOM_ROWS } from './room.js';
import { walkedOff } from './seen.js';
import { canConnect, connect } from './wire.js';

const LETTERS = 'ABCDEFGHJKMNPQRSTUVWXYZ'; // no look-alikes
// This device's copy of the room's list. A room joined by link keeps its own, so that playing
// at a friend's never writes over your crew's run.
const JOINED = new URLSearchParams(location.search).has('join');
const HISTORY = JOINED ? 'crew/friends.guest.history' : 'crew/friends.history';
const NAME = 'crew/friends.name';
const DROP_MS = 10000;
const ASIDE_KEPT = 3; // saves
const READ_MS = 2200; // "Everything is deleted" is on screen this long

const pick = (count) => Array.from(crypto.getRandomValues(new Uint8Array(count)), (byte) => LETTERS[byte % LETTERS.length]).join('');

// Kept for this window, so that reloading it keeps the room and the seat.
function kept(name, make) {
  const key = `friends.${name}`;
  let value = sessionStorage.getItem(key);
  if (!value) sessionStorage.setItem(key, value = make());
  return value;
}

// Kept for this device: tomorrow's window is the same member.
function lasting(name, make) {
  const key = `crew/friends.${name}`;
  let value = localStorage.getItem(key);
  if (!value) localStorage.setItem(key, value = make());
  return value;
}

// The copy is of one room's run: another room's is left alone. It is only good while the run
// is warm, and for the version of the game that made it: the same lines would play
// differently on other numbers, so a later day goes on from the save instead. A device
// that keeps nothing, or has no room left, goes without.
const copyOf = (code, build, heard, lasts, erased) => ({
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
  // What the save on this device is a copy of. Another room's isn't one of this run.
  saved() {
    try {
      const saved = JSON.parse(localStorage.getItem(`${HISTORY}.saved`));
      return saved?.code === code ? saved : null;
    } catch (error) {
      return null;
    }
  },
  save(copy) {
    try {
      localStorage.setItem(`${HISTORY}.saved`, JSON.stringify({ code, ...copy }));
    } catch (error) {
      // Full. No word at all is better than an old one about a newer save.
      localStorage.removeItem(`${HISTORY}.saved`);
    }
  },
  // The saves the players didn't pick, the newest first. False when there is no room.
  setAside(copy, save) {
    try {
      const others = JSON.parse(localStorage.getItem(`${HISTORY}.saves`)) || [];
      localStorage.setItem(`${HISTORY}.saves`, JSON.stringify([{ code, at: Date.now(), copy, save }, ...others].slice(0, ASIDE_KEPT)));
      return true;
    } catch (error) {
      return false;
    }
  },
  erase() {
    for (const key of ['crew/friends.history', 'crew/friends.guest.history']) {
      for (const part of ['', '.aside', '.saved', '.saves']) localStorage.removeItem(key + part);
    }
    erased();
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

// "I can host", as this device last had it.
const WILLING = 'crew/friends.willing';
function isWilling() {
  try {
    return localStorage.getItem(WILLING) !== 'no';
  } catch (error) {
    return true;
  }
}
function keepWilling(willing) {
  try {
    localStorage.setItem(WILLING, willing ? 'yes' : 'no');
  } catch (error) { /* it lasts until the page closes */ }
}

// A phone puts a page to sleep as soon as it is put away, so it hosts only when nobody else
// can. (An iPad says it is a Mac, but a Mac has no touch screen.)
const isPhone = () => /Android|iPhone|iPad|iPod|Mobile/.test(navigator.userAgent) || (/Mac/.test(navigator.userAgent) && navigator.maxTouchPoints > 1);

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
  const code = asked || (home ? lasting('code', () => pick(5)) : kept('code', () => pick(5)));
  // What this device is known by in this room. Another room gets another key, so nobody can use
  // it there. In one browser's own room every window is a player of its own.
  const newKey = () => pick(20);
  const key = home ? lasting(`${JOINED ? 'guest.' : ''}member.${code}`, newKey) : kept('member', newKey);
  let name = '';
  try {
    name = localStorage.getItem(NAME) || '';
  } catch (error) { /* they're asked */ }
  // The host opens the page as "localhost", which means nothing on another PC.
  const local = ['localhost', '127.0.0.1', '[::1]'].includes(location.hostname);
  const link = `${(local && home?.[0]) || location.origin}${location.pathname}?join=${code}`;
  const build = await stamp(real.rules);
  const lasts = real.rules.tuning.CopyCountsMinutes * 60000;
  let heard = 0; // when the room last spoke, by the clock on the wall
  // After "Delete everything" this window forgets which room it was in, and the link that asked
  // to join one. Opened again, it is a first visit, so no room hands the run back.
  const forgetRoom = () => {
    sessionStorage.removeItem('friends.code');
    sessionStorage.removeItem('friends.member');
    history.replaceState(history.state, '', location.pathname); // the Back button's count stays (parts/back.js)
  };
  // Deleted from this window: it leaves the room at once, and opens again once that was read.
  const erased = () => {
    forgetRoom();
    setTimeout(() => location.reload(), READ_MS);
  };
  const keep = copyOf(code, build, () => heard, lasts, erased);
  const member = createMember(real, () => window.fa, { hosting: !asked, keep, returning: () => returning });
  let wire = null;
  const panel = createPanel({
    clockText: real.clockText,
    code,
    link,
    onPause: () => member.core.send(member.paused() ? 'unpause' : 'pause'),
    onTakeover: () => {
      keepWilling(true);
      member.say({ willing: true });
      member.takeover();
    },
    onWilling: (willing) => {
      keepWilling(willing);
      member.say({ willing, ...(willing ? {} : { keep: false }) });
    },
    onKeep: (keep) => {
      if (keep) keepWilling(true);
      member.say({ keep, ...(keep ? { willing: true } : {}) });
    },
    named: name,
    onName: (typed) => {
      name = cleanName(typed);
      try {
        localStorage.setItem(NAME, name);
      } catch (error) { /* full: it lasts until the page closes */ }
      if (!member.rename(name)) wire.knock();
    },
    onAgain: () => wire.knock(),
    onAnswer: (who, ok) => wire.send({ t: 'letin', who, ok }),
    onPick: (seat) => member.pick(seat),
    onRemove: (seat) => wire.send({ t: 'remove', seat }),
    onDrop: () => wire.drop(DROP_MS),
  });
  member.say({ hidden: document.hidden, phone: isPhone(), willing: isWilling() });
  document.addEventListener('visibilitychange', () => member.say({ hidden: document.hidden }));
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
      return { name, key, seat: member.seat(), build, holds: member.holds(), copy: member.copy(), status: member.status(), times: Object.fromEntries(ROOM_ROWS.map((row) => [row, real.rules.tuning[row]])) };
    },
    onMessage: member.onMessage,
    leaving: () => member.keep(),
  });
  member.connect(wire);
  // "Delete everything" in another tab: leave the room too. cover.js then starts this page over.
  window.addEventListener('storage', (event) => {
    if (!deletedElsewhere(event)) return;
    member.leave();
    forgetRoom();
  });
  let planted = []; // the pots that had a plant in them
  setInterval(() => {
    const view = member.core.view();
    const at = window.fa; // the screens, once they are up
    panel.update(view, {
      seat: member.seat(),
      host: member.hostSeat(),
      hosting: member.hosting(),
      paused: member.paused(),
      status: member.status(),
      lost: wire.quiet() > real.rules.tuning.HostSilentMs,
    });
    if (!at) return;
    // The screens don't say when somebody steps away, so it is said for them.
    for (const line of walkedOff(view, member.seat(), at.open, at.room.spot)) at.take(member.core.send(line));
    // Cuts made on a plant somebody else then finished don't belong to the next one.
    const growing = view.pot ? potsOf(view).filter((one) => one.pot.planted).map((one) => one.key) : [];
    if (view.pot) for (const key of planted) if (!growing.includes(key)) at.screens.trim.forget(key);
    planted = growing;
  }, 300);
  return member.core;
}
