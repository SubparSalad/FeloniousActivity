// Stands in for core.js on the friends page (friends.html), where the screens ask for the
// core. The host's window plays the game; a window opened by an invite link only watches
// and asks. The rest of the page is the same as the solo game.

import { loadCore as loadGame } from '../core.js';
import { guestCore } from './guest.js';
import { hostCore } from './host.js';
import { createPanel } from './panel.js';
import { walkedOff } from './seen.js';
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
  let side;
  const onPause = () => side.core.send(side.paused() ? 'unpause' : 'pause');
  const panel = createPanel({ hosting: !asked, code, link, onPause });
  side = (asked ? guestCore : hostCore)(real, () => window.fa);
  side.listen(panel);
  side.connect((asked ? join : serve)(code, me, side.onMessage));
  let planted = false;
  setInterval(() => {
    const view = side.core.view();
    const at = window.fa; // the screens, once they are up
    panel.busy(view, side.seat(), side.paused()); // who is doing what
    if (!at) return;
    // The screens don't say when somebody steps away, so it is said for them.
    for (const line of walkedOff(view, side.seat(), at.open, at.room.spot)) at.take(side.core.send(line));
    // Cuts made on a plant somebody else then finished don't belong to the next one.
    if (planted && view.pot && !view.pot.planted) at.screens.trim.forget();
    planted = Boolean(view.pot?.planted);
  }, 300);
  return side.core;
}
