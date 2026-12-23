// The wire between a room and its players, for two windows of one browser: the room lives
// in the host's window and the others talk to it over a BroadcastChannel. A room on a PC or
// in the cloud gets its own wire with the same two calls, and nothing else changes.

import { createRoom } from './room.js';

const channelName = (code) => `fa-friends-${code}`;
const BEAT_MS = 1000;
const GONE_MS = 5000;

// The host's window: makes the room, and is its first player.
export function serve(code, me, onMessage) {
  const room = createRoom();
  const channel = new BroadcastChannel(channelName(code));
  const seen = new Map(); // a far player's id → when we last heard from them
  channel.onmessage = ({ data }) => {
    if (!data || data.to !== 'room') return;
    seen.set(data.from, Date.now());
    if (data.msg.t === 'hello') room.join(data.from, data.msg, (msg) => channel.postMessage({ to: data.from, msg }));
    else if (data.msg.t === 'bye') { seen.delete(data.from); room.leave(data.from); }
    else if (!room.has(data.from)) channel.postMessage({ to: data.from, msg: { t: 'hostgone' } });
    else room.receive(data.from, data.msg);
  };
  room.join(me.id, me, (msg) => queueMicrotask(() => onMessage(msg)));
  const beat = setInterval(() => {
    channel.postMessage({ to: 'all', msg: { t: 'alive' } });
    for (const [id, when] of seen) if (Date.now() - when > GONE_MS) { seen.delete(id); room.leave(id); }
  }, BEAT_MS);
  addEventListener('pagehide', () => channel.postMessage({ to: 'all', msg: { t: 'hostgone' } }));
  return {
    room,
    send: (msg) => room.receive(me.id, msg),
    close() { clearInterval(beat); channel.close(); },
  };
}

// Everybody else: says hello and keeps saying it is there.
export function join(code, me, onMessage) {
  const channel = new BroadcastChannel(channelName(code));
  let heard = Date.now();
  let welcomed = false;
  const send = (msg) => channel.postMessage({ to: 'room', from: me.id, msg });
  channel.onmessage = ({ data }) => {
    if (!data || (data.to !== me.id && data.to !== 'all')) return;
    heard = Date.now();
    if (data.msg.t === 'welcome') welcomed = true;
    if (data.msg.t === 'hostgone') welcomed = false;
    // Another window took this seat: stop, or the two would take it from each other for ever.
    if (data.msg.t === 'replaced') clearInterval(beat);
    if (data.msg.t !== 'alive') onMessage(data.msg);
  };
  const hello = () => send({ t: 'hello', name: me.name, key: me.key });
  hello();
  const beat = setInterval(() => {
    if (!welcomed) hello();
    else send({ t: 'here' });
    if (welcomed && Date.now() - heard > GONE_MS) { welcomed = false; onMessage({ t: 'hostgone' }); }
  }, BEAT_MS);
  addEventListener('pagehide', () => send({ t: 'bye' }));
  return { send, close() { clearInterval(beat); channel.close(); } };
}
