// The small line at the top of a friends game: the room's code, who is here, and the link
// to send to a friend.
import { doing } from './seen.js';


export function createPanel({ hosting, code, link, onPause }) {
  const box = document.createElement('div');
  box.id = 'friends';
  // Under the goal strip, where the wall is bare. Only the button takes a touch.
  // Wraps onto a second line on a phone, so no button ends up off the screen.
  box.style.cssText = 'position:fixed;top:64px;left:8px;max-width:calc(100vw - 16px);box-sizing:border-box;z-index:60;display:flex;flex-wrap:wrap;gap:4px 8px;align-items:center;pointer-events:none;'
    + 'padding:3px 10px;border-radius:12px;background:rgba(16,18,21,.85);color:#e8e6e1;font:12px/1.4 system-ui,sans-serif';
  const words = document.createElement('span');
  box.append(words);
  const busy = document.createElement('span');
  busy.style.color = '#c9b98a';
  box.append(busy);
  if (hosting) {
    const copy = document.createElement('button');
    copy.type = 'button';
    copy.textContent = 'Copy invite link';
    copy.style.cssText = 'pointer-events:auto;font:inherit;color:inherit;background:#2b3038;border:0;border-radius:999px;padding:2px 8px;cursor:pointer';
    copy.addEventListener('click', async () => {
      try {
        await navigator.clipboard.writeText(link);
        copy.textContent = 'Copied';
      } catch (error) {
        window.prompt('Copy this link', link);
      }
    });
    box.append(copy);
  }
  const hold = document.createElement('button');
  hold.type = 'button';
  hold.style.cssText = 'pointer-events:auto;font:inherit;color:inherit;background:#2b3038;border:0;border-radius:999px;padding:2px 8px;cursor:pointer';
  hold.hidden = true;
  hold.addEventListener('click', () => onPause?.());
  box.append(hold);
  document.body.append(box);

  let seat = 0;
  let count = 1;
  let state = hosting ? 'host' : 'looking';
  const say = () => {
    const players = `${count} of 4 here`;
    words.textContent = {
      host: `Friends room ${code} · ${players}`,
      looking: `Looking for room ${code}…`,
      waiting: `In room ${code} · waiting for the host to start`,
      playing: `In room ${code} · you are player ${seat} · ${players}`,
      gone: `The host of room ${code} left. Waiting for them…`,
      full: `Room ${code} is full`,
      replaced: 'You joined again in another window. This one has stopped.',
    }[state];
  };
  say();

  const names = new Map(); // seat → name, from the room
  const hear = (msg) => {
    if (msg.t === 'welcome') { seat = msg.seat; if (!hosting) state = 'waiting'; }
    else if (msg.t === 'who') {
      count = msg.here.length;
      names.clear();
      for (const player of msg.here) names.set(player.seat, player.name);
    }
    else if (msg.t === 'snap' && !hosting) state = msg.data.view.phase === 'title' ? 'waiting' : 'playing';
    else if (msg.t === 'hostgone' && !hosting) state = 'gone';
    else if (msg.t === 'full') state = 'full';
    else if (msg.t === 'replaced') state = 'replaced';
    else return;
    say();
  };
  hear.busy = (view, mySeat, paused = 0) => {
    const name = (other) => names.get(other) || `Player ${other}`;
    const who = paused === mySeat ? 'you' : name(paused);
    const text = paused ? `Paused for everyone by ${who}` : doing(view, mySeat, name);
    if (busy.textContent !== text) busy.textContent = text;
    hold.hidden = !(view?.room && view.room.players.length > 1) && !paused;
    const label = paused ? 'Carry on' : 'Pause for everyone';
    if (hold.textContent !== label) hold.textContent = label;
  };
  return hear;
}
