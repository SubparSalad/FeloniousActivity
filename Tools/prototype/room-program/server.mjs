// The room program: a friends game on a home network. One PC runs this; it hands the game's
// page to everybody's browser and holds the rooms they meet in (web/friends/room.js). It
// answers only addresses of a home network, never the internet.
//
// Who was let into a room is kept in Saved/Friends/rooms.json, so nobody has to be let in again
// tomorrow. The keys in it are scrambled.
//
// Usage: node server.mjs [built web folder, default Saved/Prototype/web] [--port 8787] [--keep file]

import { createReadStream, existsSync, mkdirSync, readFileSync, realpathSync, renameSync, writeFileSync } from 'node:fs';
import { realpath, stat } from 'node:fs/promises';
import { createServer } from 'node:http';
import { isIP } from 'node:net';
import { networkInterfaces } from 'node:os';
import { dirname, extname, isAbsolute, join, relative, resolve, sep } from 'node:path';
import { fileURLToPath, pathToFileURL } from 'node:url';
import { accept, refuse } from './websocket.mjs';

const PORT = 8787;
const BEAT_MS = 500;
const PING_MS = 5000;
const SILENT_MS = 30000; // a connection that says nothing this long is dead
const MAX_LINKS = 64;
const MAX_KEPT = 200;    // rooms whose members are remembered
const KEPT = fileURLToPath(new URL('../../../Saved/Friends/rooms.json', import.meta.url));

const TYPES = {
  '.html': 'text/html; charset=utf-8', '.css': 'text/css; charset=utf-8', '.js': 'text/javascript; charset=utf-8',
  '.mjs': 'text/javascript; charset=utf-8', '.json': 'application/json; charset=utf-8', '.wasm': 'application/wasm',
  '.csv': 'text/csv; charset=utf-8', '.txt': 'text/plain; charset=utf-8', '.md': 'text/plain; charset=utf-8',
  '.svg': 'image/svg+xml', '.png': 'image/png', '.jpg': 'image/jpeg', '.jpeg': 'image/jpeg', '.webp': 'image/webp',
  '.gif': 'image/gif', '.ico': 'image/x-icon', '.mp3': 'audio/mpeg', '.ogg': 'audio/ogg', '.wav': 'audio/wav',
  '.m4a': 'audio/mp4', '.webm': 'video/webm', '.mp4': 'video/mp4', '.woff': 'font/woff', '.woff2': 'font/woff2',
  '.webmanifest': 'application/manifest+json',
};

// An address of this PC or of a home network.
export function isPrivate(address) {
  const text = String(address ?? '').toLowerCase().replace(/%.*$/, '').replace(/^::ffff:(?=\d+\.)/, '');
  if (isIP(text) === 4) {
    const [a, b] = text.split('.').map(Number);
    return a === 10 || a === 127 || (a === 172 && b >= 16 && b <= 31) || (a === 192 && b === 168) || (a === 169 && b === 254);
  }
  return isIP(text) === 6 && (text === '::1' || /^f[cd][0-9a-f]{2}:/.test(text) || /^fe[89ab][0-9a-f]:/.test(text));
}

// The name the browser asked for. Anything but localhost or a home address could be a
// website that has pointed its own name at this PC.
export function goodHost(host) {
  const match = /^(?:\[([0-9a-f:.]+)\]|([^\s:/@[\]]+))(?::\d{1,5})?$/i.exec(host ?? '');
  if (!match) return false;
  const [, six, name] = match;
  return six ? isIP(six) === 6 && isPrivate(six) : name.toLowerCase() === 'localhost' || (isIP(name) === 4 && isPrivate(name));
}

const allowed = (request) => isPrivate(request.socket.remoteAddress) && goodHost(request.headers.host);

function lanAddresses() {
  return Object.values(networkInterfaces()).flat()
    .filter((net) => net && !net.internal && net.family === 'IPv4' && isPrivate(net.address) && !net.address.startsWith('169.254.'))
    .map((net) => net.address);
}

const inside = (root, file) => {
  const path = relative(root, file);
  return path !== '..' && !path.startsWith(`..${sep}`) && !isAbsolute(path);
};

// The file a request's path means, or '' when it isn't one of the folder's.
async function find(root, url) {
  let path;
  try {
    path = decodeURIComponent(url.split(/[?#]/)[0]);
  } catch {
    return '';
  }
  // (A colon or a backslash means something else to Windows.)
  if (!path.startsWith('/') || /[\0\\:]/.test(path) || path.split('/').includes('..')) return '';
  try {
    let file = resolve(root, `.${path}`);
    if ((await stat(file)).isDirectory()) file = join(file, 'index.html');
    // Asked again of the real file, so a link inside the folder can't lead out of it.
    const real = await realpath(file);
    return inside(root, real) && (await stat(real)).isFile() ? real : '';
  } catch {
    return '';
  }
}

// Who may come into which room: { code: members }. Without a file, for as long as it runs.
function openMembers(file) {
  const text = (value) => typeof value === 'string';
  const right = (members) => Array.isArray(members) && members.every((one) => text(one?.key) && text(one?.name));
  function read() {
    if (!file) return {};
    try {
      const kept = JSON.parse(readFileSync(file, 'utf8'));
      if (!kept || typeof kept !== 'object' || Array.isArray(kept) || !Object.values(kept).every(right)) throw new Error('it is damaged');
      return kept;
    } catch (error) {
      if (error.code === 'ENOENT') return {};
      // It must not open everybody's rooms to whoever comes first.
      throw new Error(`The list of who may come in can't be read: ${file} (${error.message}). Move it away to start a new one.`);
    }
  }
  let rooms = new Map(Object.entries(read()));
  return {
    of: (code) => rooms.get(code) ?? [],
    // A room that couldn't be remembered would belong to whoever came first tomorrow.
    takes: (code) => rooms.has(code) || rooms.size < MAX_KEPT,
    save(code, members) {
      rooms.set(code, members);
      if (!file) return;
      // Another room program on this PC may have added rooms of its own.
      rooms = new Map([...rooms, ...Object.entries(read()), [code, members]]);
      // Written beside it and then swapped in, so stopping halfway leaves the old one whole.
      mkdirSync(dirname(file), { recursive: true });
      writeFileSync(`${file}.new`, JSON.stringify(Object.fromEntries(rooms), null, 1), { mode: 0o600 });
      renameSync(`${file}.new`, file);
    },
  };
}

// keep: the file of who may come into which room.
export async function startRoomProgram({ folder = 'Saved/Prototype/web', port = PORT, keep = '' } = {}) {
  const members = openMembers(keep);
  const root = await realpath(resolve(folder));
  const built = join(root, 'friends', 'room.js');
  const source = existsSync(built) ? built : fileURLToPath(new URL('../web/friends/room.js', import.meta.url));
  const { createRoom } = await import(pathToFileURL(source).href);

  const rooms = new Map(); // code → { room, links }
  const links = new Set();
  let windows = 0;
  let listening = port;

  const reply = (response, status, type, body) => {
    response.writeHead(status, { 'Content-Type': type, 'Content-Length': Buffer.byteLength(body), 'Cache-Control': 'no-cache', 'X-Content-Type-Options': 'nosniff' });
    response.end(response.req.method === 'HEAD' ? undefined : body);
  };

  async function serve(request, response) {
    const plain = 'text/plain; charset=utf-8';
    if (!allowed(request)) return reply(response, 403, plain, 'Only for this home network.');
    if (request.method !== 'GET' && request.method !== 'HEAD') return reply(response, 405, plain, 'Not allowed.');
    if (request.url.split('?')[0] === '/friends/room-here') {
      const here = lanAddresses().map((address) => `http://${address}:${listening}`);
      return reply(response, 200, TYPES['.json'], JSON.stringify({ links: here }));
    }
    const file = await find(root, request.url);
    if (!file) return reply(response, 404, plain, 'Not found.');
    const { size } = await stat(file);
    response.writeHead(200, { 'Content-Type': TYPES[extname(file).toLowerCase()] ?? 'application/octet-stream', 'Content-Length': size, 'Cache-Control': 'no-cache', 'X-Content-Type-Options': 'nosniff' });
    if (request.method === 'HEAD') return response.end();
    const stream = createReadStream(file);
    stream.on('error', () => response.destroy());
    response.on('close', () => stream.destroy());
    stream.pipe(response);
  }

  // One window in a room: what web/friends/worker.js does for a shared worker's ports.
  function seat(code, request, socket, head) {
    let entry = rooms.get(code);
    const id = `w${(windows += 1)}`;
    const link = accept(request, socket, head, {
      onMessage(text) {
        // Whatever a message holds, it must not take the program down.
        try {
          const data = JSON.parse(text);
          if (!data || typeof data !== 'object') return;
          const { room } = entry;
          if (data.t === 'hello') room.join(id, data, send);
          else if (data.t === 'bye') room.leave(id, true);
          // The room gave this window up for gone: it has to knock again.
          else if (!room.has(id)) send({ t: 'unknown' });
          // A list that isn't one would leave the room unable to go on.
          else if (data.t !== 'history' || Array.isArray(data.entries)) room.receive(id, data);
        } catch (error) {
          console.error(`Room ${code}: a message was dropped (${error.message}).`);
        }
      },
      onClose() {
        links.delete(link);
        entry.links -= 1;
        try {
          entry.room.leave(id);
        } catch (error) {
          console.error(`Room ${code}: ${error.message}`);
        }
        if (!entry.links) rooms.delete(code);
      },
    });
    if (!link) return;
    const send = (msg) => link.send(JSON.stringify(msg));
    const save = (now) => {
      try {
        members.save(code, now);
      } catch (error) {
        console.error(`Room ${code}: who may come in was not saved (${error.message}).`);
      }
    };
    if (!entry) rooms.set(code, (entry = { room: createRoom({ members: members.of(code), save }), links: 0 }));
    entry.links += 1;
    links.add(link);
  }

  const server = createServer((request, response) => {
    serve(request, response).catch(() => response.destroy());
  });
  server.on('upgrade', (request, socket, head) => {
    const { host, origin } = request.headers;
    // A browser says which page is asking: only this program's own page may.
    if (!allowed(request) || String(origin).toLowerCase() !== `http://${host}`.toLowerCase()) return refuse(socket);
    const code = /^\/room\?code=([A-Z]{5})$/.exec(request.url)?.[1];
    if (!code) return refuse(socket, '404 Not Found');
    if (links.size >= MAX_LINKS || !members.takes(code)) return refuse(socket, '503 Service Unavailable');
    seat(code, request, socket, head);
  });

  await new Promise((done, failed) => {
    server.once('error', failed);
    server.listen(port, () => { server.off('error', failed); done(); });
  });
  server.on('error', (error) => console.error(error.message));
  listening = server.address().port;

  const beat = setInterval(() => {
    for (const [code, { room }] of rooms) {
      try {
        room.beat();
      } catch (error) {
        console.error(`Room ${code}: ${error.message}`);
      }
    }
  }, BEAT_MS);
  const ping = setInterval(() => {
    for (const link of links) {
      if (Date.now() - link.heard > SILENT_MS) link.destroy();
      else link.ping();
    }
  }, PING_MS);

  return {
    port: listening,
    folder: root,
    lan: lanAddresses().map((address) => `http://${address}:${listening}`),
    rooms: () => rooms.size,
    close() {
      clearInterval(beat);
      clearInterval(ping);
      for (const link of links) link.destroy();
      server.closeAllConnections();
      return new Promise((done) => server.close(done));
    },
  };
}

async function main(args) {
  let folder;
  let port = PORT;
  let keep = KEPT;
  for (let i = 0; i < args.length; i += 1) {
    if (args[i] === '--port') port = Number(args[(i += 1)] || NaN);
    else if (args[i] === '--keep') keep = args[(i += 1)];
    else folder = args[i];
  }
  if (!Number.isInteger(port) || port < 0 || port > 65535) throw new Error('--port needs a number from 1 to 65535.');
  let program;
  try {
    program = await startRoomProgram({ folder, port, keep });
  } catch (error) {
    if (error.code === 'EADDRINUSE') throw new Error(`Port ${port} is taken. Is the room program already running? Or pick another: --port ${port + 1}`);
    if (error.code === 'ENOENT') throw new Error(`There is no built page at ${resolve(folder ?? 'Saved/Prototype/web')}. Build it first: bash Tools/build-prototype.sh`);
    throw error;
  }
  console.log('The room program is running. Close this window or press Ctrl+C to stop it.');
  console.log(`On this PC:      http://localhost:${program.port}/friends.html`);
  if (!program.lan.length) console.log('For the others:  no home network was found on this PC.');
  for (const link of program.lan) console.log(`For the others:  ${link}/friends.html`);
}

if (process.argv[1] && pathToFileURL(realpathSync(process.argv[1])).href === import.meta.url) {
  main(process.argv.slice(2)).catch((error) => {
    console.error(error.message);
    process.exit(1);
  });
}
