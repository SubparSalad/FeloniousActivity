// Footsteps on the stairs before an agreed visit (web/parts/footsteps.js): played by the game
// itself, they come once, before the knock, with their caption.
//
// Usage: node footsteps.test.mjs <built web folder>

import { resolve } from 'node:path';
import { pathToFileURL } from 'node:url';
import { open } from './robot.mjs';

const folder = resolve(process.argv[2] || 'Saved/Prototype/web');
const check = (true_, what) => { if (!true_) throw new Error(what); };
const { default: footsteps, LEAD_MINUTES, WORDS } = await import(pathToFileURL(`${folder}/parts/footsteps.js`));

let heard = [];
const part = footsteps({ sound: { play: (name) => heard.push(name) }, captions: { sound: (words) => heard.push(words) } });

// The part by itself.
const at = (minute, more = {}) => ({ phase: 'awake', clock: { minute }, door: { knocking: false, caller: null }, mattress: { coming: { customer: 'Lenny', visitMinute: 100 } }, ...more });
const hears = (view) => { heard = []; part.view(view, view); return heard.length > 0; };
check(!hears(at(99 - LEAD_MINUTES)), 'too early');
check(!hears(at(100)), 'at the knock itself');
check(!hears(at(95, { phase: 'summary' })), 'asleep');
check(!hears(at(95, { door: { knocking: true, caller: null } })), 'somebody else is knocking');
check(!hears(at(95, { mattress: { coming: null } })), 'nobody is coming');
check(hears(at(95)) && heard.join() === `HallSteps,${WORDS}`, `steps and caption, got ${heard}`);
check(!hears(at(96)), 'once a visit');
part.runStarted();
check(hears(at(96)), 'a new run forgets');

// In a real game: take the first order, then let the clock run a minute at a time.
const call = await open(folder, 'sim.mjs', null);
const view = {};
const log = [];
part.runStarted();
const send = (line) => {
  const reply = JSON.parse(call(line));
  if (!reply.view) return reply;
  const before = { ...view };
  Object.assign(view, reply.view);
  heard = [];
  part.view(before, view);
  if (heard.length) log.push('Steps');
  for (const cue of reply.cues) if (cue.cue === 'Knock' && !cue.again) log.push('Knock');
  return reply;
};
send('new 7 T1');
for (let i = 0; i < 20000 && view.phase === 'awake' && !log.includes('Knock'); i += 1) {
  if (view.phone.unread > 0) {
    send('phone');
    for (const thread of view.phone.threads) if (thread.unread > 0) send(`read ${thread.contact}`);
    for (const order of view.orders.filter((entry) => entry.status === 'Texted')) send(`accept ${order.id}`);
    send('back');
  }
  send('tick 250');
}
check(log.join() === 'Steps,Knock', `footsteps once, then the knock; got "${log}" at minute ${view.clock?.minute}, orders ${JSON.stringify(view.orders)}`);
console.log('  ✓ footsteps come once, before the knock');
