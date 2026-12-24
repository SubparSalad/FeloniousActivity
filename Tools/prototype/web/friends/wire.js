// The wire between one window and its room. The room lives in a shared worker (worker.js),
// or in the room program on a PC of the home network (Tools/prototype/room-program), reached
// by a WebSocket. A room in the cloud gets the same calls, and nothing else changes.

const KNOCK_MS = 1000; // knocks again no sooner than this
const FULL_MS = 3000;  // how long before trying a full room again
const RETRY_MS = 1000; // how long before ringing the room program again
const DEAD_MS = 10000; // a socket silent this long is dead, whatever it says: the room speaks twice a second

// The room program that served this page, and nobody else: the address is made from the
// page's own. build/online.test.mjs holds the page to that.
function ownRoom(code) {
  const url = new URL(`../room?code=${code}`, import.meta.url);
  url.protocol = url.protocol === 'https:' ? 'wss:' : 'ws:';
  return url;
}

export const canConnect = () => typeof SharedWorker === 'function';

// The two kinds of line to a room. post() sends now or not at all.
function toWorker(code, receive) {
  const { port } = new SharedWorker(new URL('./worker.js', import.meta.url), { type: 'module', name: `fa-friends-${code}` });
  port.onmessage = ({ data }) => receive(data);
  return { post: (msg) => port.postMessage(msg), stop: () => {} };
}

// Rings again for as long as the page is open: opened() is called each time it gets through.
function toProgram(code, receive, opened) {
  let socket;
  let stopped = false;
  let spoke = performance.now();
  const dial = () => {
    const mine = new WebSocket(ownRoom(code));
    socket = mine;
    spoke = performance.now();
    mine.onopen = opened;
    mine.onmessage = ({ data }) => {
      if (socket !== mine) return;
      spoke = performance.now();
      receive(JSON.parse(data));
    };
    mine.onclose = () => { if (socket === mine && !stopped) setTimeout(dial, RETRY_MS); };
  };
  dial();
  // Wi-Fi that drops, or a PC that stops dead, never says goodbye: the old socket is
  // left to itself and another is rung.
  setInterval(() => {
    if (stopped || performance.now() - spoke < DEAD_MS) return;
    const old = socket;
    dial();
    old.close();
  }, RETRY_MS);
  return {
    post: (msg) => { if (socket.readyState === WebSocket.OPEN) socket.send(JSON.stringify(msg)); },
    stop: () => { stopped = true; },
  };
}

// hello(): { name, key, holds, times, build }, asked at each knock. onMessage hears the room.
// leaving() is called as the window closes. program: the room is the room program's.
export function connect(code, { program, hello, onMessage, leaving }) {
  let line = null;
  let heard = performance.now();
  let knocked = -KNOCK_MS;
  let replaced = false;
  let turned = false; // told no, or taken out: knocks again only when asked to
  let held = null; // while dropped: { out: [], in: [] }
  let over = 0;    // the timer that ends a drop

  const post = (msg) => {
    if (replaced) return;
    if (held) held.out.push(msg);
    else line.post(msg);
  };
  function knock() {
    if (turned || performance.now() - knocked < KNOCK_MS) return;
    knocked = performance.now();
    post({ t: 'hello', ...hello() });
  }
  function deliver(msg) {
    heard = performance.now();
    if (msg.t === 'unknown') { knock(); return; }
    // Another window took this seat: stop, or the two would take it from each other for ever.
    if (msg.t === 'replaced') { replaced = true; line.stop(); }
    if (msg.t === 'notin' || msg.t === 'removed') turned = true;
    if (msg.t === 'full' || msg.t === 'oldbuild') setTimeout(knock, FULL_MS);
    onMessage(msg);
  }
  const receive = (msg) => {
    if (held) held.in.push(msg);
    else deliver(msg);
  };
  // A line that got through again knocks at once.
  const opened = () => { knocked = -KNOCK_MS; knock(); };
  line = program ? toProgram(code, receive, opened) : toWorker(code, receive);

  addEventListener('pagehide', () => {
    leaving?.();
    line.post({ t: 'bye' });
  });
  // A page brought back from the browser's memory has said goodbye: knock again.
  addEventListener('pageshow', (event) => { if (event.persisted) knock(); });
  knock();

  return {
    send: post,
    knock() { turned = false; opened(); },
    quiet: () => performance.now() - heard, // ms since the room was last heard
    // For testing only: a bad link for this long. Everything both ways arrives late, in
    // order, and none of it is lost.
    drop(ms) {
      held ??= { out: [], in: [] };
      clearTimeout(over);
      over = setTimeout(() => {
        const late = held;
        held = null;
        for (const msg of late.out) post(msg);
        for (const msg of late.in) deliver(msg);
      }, ms);
    },
  };
}
