// Stands in for core.js on the friends page (friends.html), where the screens ask for the
// core. The host's window plays the game; a window opened by an invite link only watches
// and asks. The rest of the page is the same as the solo game.

import { loadCore as loadGame } from '../core.js';
import { guestCore } from './guest.js';
import { hostCore } from './host.js';
import { createPanel } from './panel.js';
import { join, serve } from './wire.js';

const LETTERS = 'ABCDEFGHJKMNPQRSTUVWXYZ'; // no look-alikes

const pick = (count) => Array.from(crypto.getRandomValues(new Uint8Array(count)), (byte) => LETTERS[byte % LETTERS.length]).join('');

// Kept for this window, so that reloading it keeps the room and the seat.
function kept(name, make) {
  const key = `friends.${name}`;
  let value = sessionStorage.getItem(key);
  if (!value) sessionStorage.setItem(key, value = make());
  return value;
}

export async function loadCore(options) {
  const real = await loadGame(options);
  const asked = (new URLSearchParams(location.search).get('join') || '').toUpperCase().replace(/[^A-Z]/g, '').slice(0, 5);
  const code = asked || kept('code', () => pick(5));
  const me = { id: pick(12), key: kept('member', () => pick(20)), name: '' };
  const link = `${location.origin}${location.pathname}?join=${code}`;
  const panel = createPanel({ hosting: !asked, code, link });
  const side = (asked ? guestCore : hostCore)(real, () => window.fa);
  side.listen(panel);
  side.connect((asked ? join : serve)(code, me, side.onMessage));
  setInterval(() => panel.busy(side.core.view(), side.seat()), 300); // who is doing what
  return side.core;
}
