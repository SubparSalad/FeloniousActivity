// A friend's side: no game is played in this window. What the player does goes to the host,
// and the screens draw what comes back. It looks like the ordinary core to them.
import { seen, touched } from './seen.js';

// The commands whose answer the view already knows, under `can`, so the screens can say no
// at once. The host's answer is the one that counts.
const CAN = new Set(['soil', 'seed', 'pour', 'lamp', 'cut', 'clear', 'stash', 'seal', 'accept', 'sleep']);

export function guestCore(real, page) {
  let wire = null;
  let seat = 0;
  let view = { phase: 'title' };
  let rules = null;
  let number = 0;      // of the last thing the room passed on
  let n = 0;           // of this window's last command
  const waiting = new Map(); // n → line, sent and not yet answered
  let entered = false; // has been in the room once: quitting to the title stays there
  let paused = 0;      // the seat that paused the room, or 0
  const listeners = [];

  const mine = () => seen(view, seat); // the shared view as this seat sees it
  const reply = (ok, why = '', changed = [], cues = []) => ({ ok, why, cues, changed: touched(changed), view: mine() });

  // Gives the screens what arrived. Somebody still on the title is let into the room.
  function show(changed, cues) {
    const at = page();
    if (!at || view.phase === 'title') return;
    if (at.view.phase === 'title') {
      if (!entered) at.game.resume();
    } else at.take(reply(true, '', changed, cues));
    if (at.view.phase !== 'title') entered = true;
  }

  // The screens were told yes at once; this is the host saying no after all.
  function refused(verb, why) {
    const at = page();
    if (!at) return;
    if (verb === 'lamp') return; // a drag sends many; the panel already says who has the chain
    at.game.refuse(why);
    if (verb === 'name' && why === 'NameRefused') at.take(reply(true, '', [], [{ cue: 'Say', where: 'thought', line: core.rules.nameRefused }]));
    // The trim screen has already put its scissors down: open it again, fresh.
    if (verb === 'trim' && mine().trim?.open) {
      at.game.close();
      at.take(reply(true, '', ['trim']));
    }
  }

  function onMessage(msg) {
    if (msg.t === 'welcome') { seat = msg.seat; number = 0; waiting.clear(); }
    else if (msg.t === 'snap') {
      number = msg.num;
      paused = msg.data.paused || 0;
      // A host still on its title screen has no game yet: keep what is on this screen.
      if (msg.data.view.phase !== 'title') {
        // A run with other numbers: the screens read the rules only as a run opens.
        const other = entered && rules && JSON.stringify(rules) !== JSON.stringify(msg.data.rules);
        view = msg.data.view;
        rules = msg.data.rules;
        if (other) page()?.game.resume();
        else show(Object.keys(view), []);
      }
    } else if (msg.t === 'did') {
      if (msg.num > number + 1 && number) { wire.send({ t: 'resync' }); return; }
      number = msg.num;
      if (msg.seat === seat) waiting.delete(msg.n);
      if (msg.paused !== undefined) paused = msg.paused;
      if (view.phase === 'title') return;
      view = { ...view, ...msg.patch };
      show(msg.changed, msg.cues.filter((cue) => cue.to === undefined || cue.to === seat));
    } else if (msg.t === 'refused') {
      const line = waiting.get(msg.n) || '';
      waiting.delete(msg.n);
      if (!line.startsWith('saw ')) refused(line.split(' ')[0], msg.why); // the player asked for nothing
    } else if (msg.t === 'hostgone') waiting.clear();
    for (const hear of listeners) hear(msg);
  }

  function send(line) {
    const verb = line.split(' ')[0];
    const no = !line.endsWith(' end') && CAN.has(verb) ? mine().can?.[verb] : '';
    if (no) return reply(false, no);
    // A screen that asks again on every redraw is asked once.
    if ((verb === 'read' || verb === 'letgo' || verb === 'saw') && [...waiting.values()].includes(line)) return reply(true);
    n += 1;
    waiting.set(n, line);
    wire.send({ t: 'cmd', n, line });
    return reply(true);
  }

  // The host's game, seen from here. Nothing of it is kept on this device.
  const core = Object.defineProperties({}, Object.getOwnPropertyDescriptors(real));
  const enter = () => reply(view.phase !== 'title', 'NotStarted', Object.keys(view));
  Object.defineProperties(core, {
    rules: { get: () => rules || real.rules },
    takenOver: { get: () => false },
    storageLasts: { get: () => true },
    storageFull: { get: () => false },
  });
  Object.assign(core, {
    send,
    tick: () => reply(true),
    view: () => mine(),
    hasSave: () => false,
    newGame: enter,
    resume: enter,
    importSave: enter,
    exportSave: () => '',
    savedNumbers: () => ({}),
    numbers: () => ({}),
    numbersText: () => '',
    truth: () => ({}),
    log: () => '',
    logs: () => [],
    forget: () => {},
  });

  return { core, onMessage, seat: () => seat, paused: () => paused, connect(made) { wire = made; }, listen: (fn) => listeners.push(fn) };
}
