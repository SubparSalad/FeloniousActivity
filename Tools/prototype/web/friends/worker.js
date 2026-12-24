// The room of one friends game, in a shared worker: every window of the game talks to it,
// and it stays while any one of them is open, so it outlives the host's window.

import { createRoom } from './room.js';

const BEAT_MS = 500;
const room = createRoom();
let windows = 0;

self.onconnect = ({ ports: [port] }) => {
  windows += 1;
  const id = `w${windows}`;
  const send = (msg) => port.postMessage(msg);
  port.onmessage = ({ data }) => {
    if (data.t === 'hello') room.join(id, data, send);
    else if (data.t === 'bye') room.leave(id, true);
    // The room gave this window up for gone: it has to knock again.
    else if (!room.has(id)) send({ t: 'unknown' });
    else room.receive(id, data);
  };
};

setInterval(() => room.beat(), BEAT_MS);
