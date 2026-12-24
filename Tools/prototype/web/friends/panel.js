// The small line at the top of a friends game: the room's code, who is here and who hosts,
// and the link to send to a friend.
import { doing } from './seen.js';

const BUTTON = 'pointer-events:auto;font:inherit;color:inherit;background:#2b3038;border:0;border-radius:999px;padding:2px 8px;cursor:pointer';

export function createPanel({ missing = false, code, link, onPause, onTakeover, onDrop }) {
  const box = document.createElement('div');
  box.id = 'friends';
  // Under the goal strip, where the wall is bare. Only the buttons take a touch.
  // Wraps onto a second line on a phone, so no button ends up off the screen.
  box.style.cssText = 'position:fixed;top:64px;left:8px;max-width:calc(100vw - 16px);box-sizing:border-box;z-index:60;display:flex;flex-wrap:wrap;gap:4px 8px;align-items:center;pointer-events:none;'
    + 'padding:3px 10px;border-radius:12px;background:rgba(16,18,21,.85);color:#e8e6e1;font:12px/1.4 system-ui,sans-serif';
  const words = document.createElement('span');
  const hosted = document.createElement('span');
  const busy = document.createElement('span');
  busy.style.color = '#c9b98a';
  const buttons = document.createElement('span');
  buttons.style.display = 'contents'; // they wrap along with the words
  box.append(words, hosted, busy, buttons);
  document.body.append(box);
  if (missing) {
    words.textContent = "This browser can't play with friends: it has no shared workers. Try another browser. You're playing alone.";
    setTimeout(() => box.remove(), 15000); // said once: it mustn't stay over the game
    return null;
  }

  const button = (label, press) => {
    const made = document.createElement('button');
    made.type = 'button';
    made.textContent = label;
    made.style.cssText = BUTTON;
    made.addEventListener('click', press);
    buttons.append(made);
    return made;
  };
  const copy = button('Copy invite link', async () => {
    try {
      await navigator.clipboard.writeText(link);
      copy.textContent = 'Copied';
    } catch (error) {
      window.prompt('Copy this link', link);
    }
  });
  const hold = button('', () => onPause());
  const take = button('Make me host', () => onTakeover());
  button('Drop me for 10 s', () => onDrop());
  hold.hidden = true;
  take.hidden = true;

  // Only what changed is written, so a button under a finger is left alone.
  const write = (element, text) => { if (element.textContent !== text) element.textContent = text; };

  let count = 1;
  let shut = ''; // full, or replaced: the room has no place for this window
  write(words, `Looking for room ${code}…`);
  const names = new Map(); // seat → name, from the room
  const hear = (msg) => {
    if (msg.t === 'welcome') shut = '';
    else if (msg.t === 'who') {
      count = msg.here.length;
      names.clear();
      for (const player of msg.here) names.set(player.seat, player.name);
    } else if (msg.t === 'full') shut = `Room ${code} is full`;
    else if (msg.t === 'oldbuild') shut = 'Your game is another version. Everybody reload the page.';
    else if (msg.t === 'replaced') shut = 'You joined again in another window. This one has stopped.';
  };
  hear.update = (view, { seat, host, hosting, paused, lost }) => {
    // Over the title, a menu or anything else opened, only the words, at the very top, and
    // what is opened starts below them: nothing of it is hidden.
    const screens = ['full', 'overlay'].map((id) => document.getElementById(id)).filter(Boolean);
    const covered = screens.some((screen) => !screen.hidden);
    box.style.top = covered ? '4px' : '64px';
    buttons.style.display = covered ? 'none' : 'contents';
    const name = (other) => names.get(other) || `Player ${other}`;
    if (shut) write(words, shut);
    else if (seat && names.size) write(words, `Room ${code} · you are player ${seat} · ${count} of 4 here`);
    write(hosted, shut || !names.size ? '' : lost ? 'No word from the room…' : host ? `Player ${host} is hosting` : 'Changing host');
    write(busy, paused ? `Paused for everyone by ${paused === seat ? 'you' : name(paused)}` : doing(view, seat, name));
    hold.hidden = Boolean(shut) || (!(view?.room && view.room.players.length > 1) && !paused);
    write(hold, paused ? 'Carry on' : 'Pause for everyone');
    take.hidden = Boolean(shut) || hosting || !host || lost;
    const below = covered ? `${box.offsetHeight + 8}px` : '';
    for (const screen of screens) if (screen.style.paddingTop !== below) screen.style.paddingTop = below;
  };
  return hear;
}
