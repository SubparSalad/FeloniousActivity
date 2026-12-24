// The wire between one window and its room, which lives in a shared worker (worker.js).
// A room on a PC or in the cloud gets its own wire with the same calls, and nothing else
// changes.

const KNOCK_MS = 1000; // knocks again no sooner than this
const FULL_MS = 3000;  // how long before trying a full room again

export const canConnect = () => typeof SharedWorker === 'function';

// hello(): { name, key, holds, times, build }, asked at each knock. onMessage hears the room.
// leaving() is called as the window closes.
export function connect(code, { hello, onMessage, leaving }) {
  const worker = new SharedWorker(new URL('./worker.js', import.meta.url), { type: 'module', name: `fa-friends-${code}` });
  const { port } = worker;
  let heard = performance.now();
  let knocked = -KNOCK_MS;
  let replaced = false;
  let held = null; // while dropped: { out: [], in: [] }
  let over = 0;    // the timer that ends a drop

  const post = (msg) => {
    if (replaced) return;
    if (held) held.out.push(msg);
    else port.postMessage(msg);
  };
  function knock() {
    if (performance.now() - knocked < KNOCK_MS) return;
    knocked = performance.now();
    post({ t: 'hello', ...hello() });
  }
  function deliver(msg) {
    heard = performance.now();
    if (msg.t === 'unknown') { knock(); return; }
    // Another window took this seat: stop, or the two would take it from each other for ever.
    if (msg.t === 'replaced') replaced = true;
    if (msg.t === 'full' || msg.t === 'oldbuild') setTimeout(knock, FULL_MS);
    onMessage(msg);
  }
  port.onmessage = ({ data }) => {
    if (held) held.in.push(data);
    else deliver(data);
  };

  addEventListener('pagehide', () => {
    leaving?.();
    port.postMessage({ t: 'bye' });
  });
  // A page brought back from the browser's memory has said goodbye: knock again.
  addEventListener('pageshow', (event) => { if (event.persisted) knock(); });
  knock();

  return {
    send: post,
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
