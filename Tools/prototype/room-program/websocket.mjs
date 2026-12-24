// The server's side of a WebSocket (RFC 6455), with nothing but Node: text messages in and
// out, over the socket an HTTP server hands over when a browser asks to upgrade.

import { createHash } from 'node:crypto';

export const MAX_MESSAGE = 16 * 1024 * 1024; // a long run's whole list still fits
const MAX_PARTS = 4096;                      // pieces one message may come in
const MAX_WAITING = 64 * 1024 * 1024;        // unsent bytes before the other end is given up
const CLOSE_MS = 2000;                       // how long a goodbye may take
const MAGIC = '258EAFA5-E914-47DA-95CA-C5AB0DC85B11';
const [MORE, TEXT, BINARY, CLOSE, PING, PONG] = [0, 1, 2, 8, 9, 10];

export function refuse(socket, status = '403 Forbidden') {
  socket.on('error', () => {});
  socket.end(`HTTP/1.1 ${status}\r\nConnection: close\r\nContent-Length: 0\r\n\r\n`);
  setTimeout(() => socket.destroy(), CLOSE_MS).unref();
}

function frame(opcode, body) {
  const extra = body.length < 126 ? 0 : body.length < 65536 ? 2 : 8;
  const head = Buffer.alloc(2 + extra);
  head[0] = 0x80 | opcode;
  if (extra === 0) head[1] = body.length;
  else if (extra === 2) { head[1] = 126; head.writeUInt16BE(body.length, 2); }
  else { head[1] = 127; head.writeBigUInt64BE(BigInt(body.length), 2); }
  return Buffer.concat([head, body]);
}

// Answers the upgrade and gives back { send(text), ping(), close(code), heard }, or null
// when the request isn't a WebSocket's. onMessage(text) hears each message whole, and
// onClose() is called once, however the connection ends.
export function accept(request, socket, head, { onMessage, onClose, maxBytes = MAX_MESSAGE }) {
  const key = request.headers['sec-websocket-key'];
  if (request.method !== 'GET' || String(request.headers.upgrade).toLowerCase() !== 'websocket'
    || request.headers['sec-websocket-version'] !== '13' || !/^[A-Za-z0-9+/]{22}==$/.test(key ?? '')) {
    refuse(socket, '400 Bad Request');
    return null;
  }
  let chunks = [];    // what has arrived and isn't read yet
  let waiting = 0;    // bytes in chunks
  let needed = 2;     // bytes to wait for before looking again
  let parts = [];     // of the message being put together
  let size = 0;
  let inMessage = false;
  let closing = false;
  let closed = false;

  function ended() {
    if (closed) return;
    closed = true;
    closing = true;
    chunks = [];
    parts = [];
    onClose();
  }

  const write = (opcode, body) => {
    if (closing || socket.destroyed) return;
    if (socket.writableLength > MAX_WAITING) { socket.destroy(); return; }
    socket.write(frame(opcode, body));
  };

  function close(code = 1000) {
    if (closing) return;
    const body = Buffer.alloc(2);
    body.writeUInt16BE(code);
    write(CLOSE, body);
    closing = true;
    socket.end();
    setTimeout(() => socket.destroy(), CLOSE_MS).unref();
    ended();
  }

  // Reads one whole frame off the front, if it is there.
  function next() {
    if (waiting < needed) return false;
    if (chunks.length > 1) chunks = [Buffer.concat(chunks)];
    const data = chunks[0];
    const fin = (data[0] & 0x80) !== 0;
    const opcode = data[0] & 0x0f;
    let length = data[1] & 0x7f;
    let at = 2;
    // A browser always masks, and no extension was agreed to.
    if (data[0] & 0x70 || !(data[1] & 0x80)) { close(1002); return false; }
    if (length === 126) {
      if (data.length < 4) { needed = 4; return false; }
      length = data.readUInt16BE(2);
      at = 4;
    } else if (length === 127) {
      if (data.length < 10) { needed = 10; return false; }
      length = Number(data.readBigUInt64BE(2));
      at = 10;
    }
    const control = opcode >= 8;
    if (control && (!fin || length > 125)) { close(1002); return false; }
    // Judged by the length it claims, before any of it is kept.
    if (!control && size + length > maxBytes) { close(1009); return false; }
    const end = at + 4 + length;
    if (data.length < end) { needed = end; return false; }
    const mask = data.subarray(at, at + 4);
    const body = Buffer.from(data.subarray(at + 4, end));
    for (let i = 0; i < body.length; i += 1) body[i] ^= mask[i & 3];
    chunks = [data.subarray(end)];
    waiting = data.length - end;
    needed = 2;

    if (opcode === PING) write(PONG, body);
    else if (opcode === CLOSE) close(1000);
    else if (opcode === BINARY) close(1003);
    else if (opcode === TEXT || opcode === MORE) {
      if ((opcode === MORE) !== inMessage) { close(1002); return false; }
      inMessage = !fin;
      parts.push(body);
      size += length;
      if (parts.length > MAX_PARTS) { close(1009); return false; }
      if (fin) {
        const whole = Buffer.concat(parts);
        parts = [];
        size = 0;
        let text;
        try {
          text = new TextDecoder('utf-8', { fatal: true }).decode(whole);
        } catch {
          close(1007);
          return false;
        }
        onMessage(text);
      }
    } else if (opcode !== PONG) { close(1002); return false; }
    return !closing;
  }

  const link = {
    heard: Date.now(), // when anything last arrived
    send: (text) => write(TEXT, Buffer.from(text)),
    ping: () => write(PING, Buffer.alloc(0)),
    close,
    destroy: () => { socket.destroy(); ended(); },
  };

  function read(data) {
    if (closing) return;
    link.heard = Date.now();
    chunks.push(data);
    waiting += data.length;
    while (next());
  }

  socket.on('error', () => socket.destroy());
  socket.on('close', ended);
  socket.on('end', () => { socket.end(); ended(); });
  socket.setNoDelay(true);
  const answer = createHash('sha1').update(key + MAGIC).digest('base64');
  socket.write(`HTTP/1.1 101 Switching Protocols\r\nUpgrade: websocket\r\nConnection: Upgrade\r\nSec-WebSocket-Accept: ${answer}\r\n\r\n`);
  socket.on('data', read);
  // Whatever came along with the request is read once the caller has the link.
  if (head?.length) queueMicrotask(() => read(head));
  return link;
}
