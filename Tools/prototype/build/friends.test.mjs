// Friends in one room (web/friends): every window plays its own copy of the game from the
// lines the host's window played. Here the room is wired straight to them, with no browser
// in between. The hosting changing hands on a bad network is handover.test.mjs's.
//
// Usage: node friends.test.mjs <built web folder>

import { pathToFileURL } from 'node:url';
import { resolve } from 'node:path';
import assert from 'node:assert/strict';

const folder = resolve(process.argv[2] || 'Saved/Prototype/web');
const web = (name) => import(pathToFileURL(`${folder}/${name}`));
const { loadCore } = await web('core.js');
const { createRoom } = await web('friends/room.js');
const { createMember, whyNot } = await web('friends/member.js');
globalThis.addEventListener ??= () => {}; // the wire says goodbye when a window closes
const { connect } = await web('friends/wire.js');

// A shared worker for Node: one room, and a port for each window that knocks.
globalThis.self = {};
await web('friends/worker.js');
globalThis.SharedWorker = class {
  constructor() {
    const { port1, port2 } = new MessageChannel();
    self.onconnect({ ports: [port2] });
    this.port = port1;
  }
};

let failed = 0;
async function check(what, test) {
  try {
    await test();
    console.log(`  ✓ ${what}`);
  } catch (error) {
    failed += 1;
    console.log(`  ✗ ${what}\n      ${String(error.message).split('\n').slice(0, 12).join('\n      ')}`);
  }
}

// The screens' side of one window, as far as the friends code touches it.
function screen(core) {
  const page = {
    view: { phase: 'title' },
    cues: [],
    refused: [],
    open: '', // the screen that is up: 'age' is a website asking its question
    walkedIn: 0, // how often the title was left the way Continue leaves it
    tried: 0, // and how often that was asked for
    quiet: 0, // how long this window hasn't heard the room
    take(reply) { this.view = reply.view; this.cues.push(...reply.cues); },
    game: {
      resume() { page.tried += 1; const reply = core().resume(); if (reply.ok) { page.walkedIn += 1; page.open = ''; page.take(reply); } },
      refuse(why) { page.refused.push(why); },
    },
  };
  return page;
}

let time = 0;
const clock = { now: () => time, every: () => {} };
const load = () => loadCore();

async function friendsRoom() {
  const room = createRoom({ anyone: true, now: () => time });
  let host;
  const hostPage = screen(() => host.core);
  host = createMember(await load(), () => hostPage, { hosting: true, clock });
  host.connect({ send: (msg) => room.receive('h', msg) });
  room.join('h', { name: 'Host', key: 'kh' }, host.onMessage);
  const guest = async (id, open = '') => {
    let side;
    const page = screen(() => side.core);
    page.open = open;
    side = createMember(await load(), () => page, { clock });
    side.connect({ send: (msg) => room.receive(id, msg), quiet: () => page.quiet });
    const seat = room.join(id, { name: id, key: `k${id}` }, side.onMessage);
    return { id, seat, side, page, core: side.core };
  };
  // Time passes in every window, as their own clocks would have it.
  const beats = (...players) => { for (let i = 0; i < 20; i += 1) { time += 100; host.beat(); for (const player of players) player.side.beat(); } };
  // What a screen does with a command it sends itself.
  const play = (player, line) => {
    const reply = player.core.send(line);
    player.page.take(reply);
    return reply;
  };
  const tick = (ms) => { time += ms; host.beat(); };
  return { room, host, hostPlayer: { core: host.core, page: hostPage }, guest, play, tick, beats };
}

const same = (a, b, what) => assert.deepEqual(a, b, what);
const start = (player) => player.page.take(player.core.newGame({ seed: 7, tester: 'P1' }));

console.log('Friends in one room:');

await check('a friend who joins sees the host\'s game, and each sees what the other does', async () => {
  const { hostPlayer, guest, play } = await friendsRoom();
  start(hostPlayer);
  const two = await guest('two');
  assert.equal(two.seat, 2);
  same(two.page.view, hostPlayer.core.view());
  play(two, 'closet');
  play(two, 'soil');
  assert.equal(hostPlayer.page.view.pot.soil, true);
  play(hostPlayer, 'seed');
  assert.equal(two.page.view.pot.planted, true);
  same(two.page.view, hostPlayer.core.view());
});

await check('a friend is taught the strip\'s lessons too, and what their screen has shown is never refused', async () => {
  const { hostPlayer, guest, play, tick } = await friendsRoom();
  start(hostPlayer);
  const two = await guest('two');
  const view = () => hostPlayer.core.view();
  for (const line of ['closet', 'stash']) play(two, line);
  for (let i = 0; i < 3000 && !view().phone.threads.some((t) => t.entries.some((e) => e.about)); i += 1) {
    for (const order of view().orders.filter((o) => o.status === 'Texted')) play(hostPlayer, `accept ${order.id}`);
    if (view().door.knocking) {
      play(hostPlayer, 'door open');
      play(hostPlayer, `size ${view().door.caller.package}`);
      play(hostPlayer, 'tray Tray1');
      for (let n = 0; n < 80 && !view().scale.exact; n += 1) {
        const off = view().scale.reading - view().scale.targetGrams;
        play(hostPlayer, `${off < 0 ? 'add' : 'take'} ${Math.abs(off) > 1.5 ? 'handful' : Math.abs(off) > 0.25 ? 'pinch' : 'crumb'}`);
      }
      play(hostPlayer, 'seal');
      play(hostPlayer, `offer ${view().bags.at(-1).number}`);
      if (view().door.caller?.status === 'Haggling') play(hostPlayer, 'middle');
    }
    tick(1000);
  }
  for (const thread of view().phone.threads) play(two, `read ${thread.contact}`);
  same(two.page.view.lessons.up.map((l) => l.name), ['Look']);
  two.page.refused.length = 0;
  for (const line of ['saw line Look', 'saw bud own', 'saw prices', 'saw bud stash']) play(two, line);
  same(two.page.refused, []);
  same(two.page.view.lessons, { up: [], done: ['Look'] });
  same(two.page.view, view());
});

await check('a friend who joins before the run starts is let in when it does', async () => {
  const { hostPlayer, guest } = await friendsRoom();
  const early = await guest('early');
  assert.equal(early.page.view.phase, 'title');
  start(hostPlayer);
  assert.equal(early.page.view.phase, 'awake');
  same(early.page.view, hostPlayer.core.view());
});

// A website asks every newcomer's age before the title (age.js). Yes leads to the title, and
// nothing new need come from the room after that.
const answerAge = (player) => { player.page.open = 'title'; };

for (const [when, before] of [['the game is paused', 'pause'], ['the day has ended', 'sleep']]) {
  await check(`a friend who answers the age question while ${when} is let in`, async () => {
    const { hostPlayer, guest, play, beats } = await friendsRoom();
    start(hostPlayer);
    play(hostPlayer, before);
    const late = await guest('late', 'age');
    beats(late);
    assert.equal(late.page.view.phase, 'title', 'nothing is shown under the question');
    answerAge(late);
    beats(late);
    same(late.page.view, late.core.view());
    assert.equal(late.page.view.phase, before === 'sleep' ? 'summary' : 'awake');
    assert.equal(late.page.walkedIn, 1, 'walked in once');
  });
}

await check('the game goes on behind the age question without reaching the screens, and quitting after stays out', async () => {
  const { hostPlayer, guest, play, beats } = await friendsRoom();
  start(hostPlayer);
  const late = await guest('late', 'age');
  play(hostPlayer, 'closet');
  beats(late);
  same(late.page.view, { phase: 'title' });
  same(late.page.cues, []);
  answerAge(late);
  beats(late);
  same(late.page.view, hostPlayer.core.view());
  late.page.view = { phase: 'title' }; // quit
  late.page.open = 'title';
  beats(late);
  assert.equal(late.page.view.phase, 'title');
});

await check('a friend left to host while still on the age question walks in the same way after it', async () => {
  const { room, hostPlayer, guest, play, beats } = await friendsRoom();
  start(hostPlayer);
  const late = await guest('late', 'age');
  room.leave('h');
  for (let i = 0; i < 20; i += 1) { time += 100; room.beat(); late.side.beat(); }
  assert.ok(late.side.hosting(), 'the friend hosts now');
  const other = await guest('other');
  play(other, 'closet'); // what another friend asks is played by this window now
  beats(late);
  assert.equal(late.page.view.phase, 'title', 'nothing is shown under the question');
  answerAge(late);
  play(other, 'soil'); // and may arrive before the room's clock looks again
  beats(late);
  assert.equal(late.page.walkedIn, 1, 'walked in by way of the title, where the morning card is');
  assert.equal(late.page.view.phase, 'awake');
});

await check('a friend hosting on the age question waits for the room before walking in', async () => {
  const { room, hostPlayer, guest, beats } = await friendsRoom();
  start(hostPlayer);
  const late = await guest('late', 'age');
  await guest('other');
  room.leave('h');
  for (let i = 0; i < 20; i += 1) { time += 100; room.beat(); late.side.beat(); }
  late.page.quiet = 60000; // the room has gone silent
  answerAge(late);
  beats(late);
  assert.equal(late.page.tried, 0, 'no fading in and out while nothing can happen');
  late.page.quiet = 0;
  beats(late);
  assert.equal(late.page.walkedIn, 1);
});

await check('the clock runs for everybody, and the host\'s own screen stops nothing', async () => {
  const { hostPlayer, guest, tick } = await friendsRoom();
  start(hostPlayer);
  const two = await guest('two');
  const before = two.page.view.clock.minute;
  hostPlayer.core.tick(5000); // the host's page asking for time adds none: the room's clock does
  assert.equal(two.page.view.clock.minute, before);
  for (let i = 0; i < 100; i += 1) tick(100);
  assert.equal(two.page.view.clock.minute, before + 16);
  tick(30000); // a window that slept catches up in steps
  assert.equal(two.page.view.clock.minute, before + 64);
});

await check('a friend can\'t speed the clock up or start over', async () => {
  const { hostPlayer, guest, play } = await friendsRoom();
  start(hostPlayer);
  const two = await guest('two');
  const before = JSON.stringify(hostPlayer.core.view());
  for (const line of ['tick 600000', 'new 1 P2', 'resume abc', 'save', 'truth', 'book x']) two.core.send(line);
  assert.equal(JSON.stringify(hostPlayer.core.view()), before);
  assert.equal(two.page.refused.length, 6);
  play(two, 'closet');
  assert.equal(two.page.refused.length, 6);
});

await check('what is meant for one player reaches only that one', async () => {
  const { hostPlayer, guest, play } = await friendsRoom();
  start(hostPlayer);
  const two = await guest('two');
  const three = await guest('three');
  play(two, 'count');
  assert.ok(two.page.cues.some((cue) => cue.cue === 'JarCount'));
  assert.ok(![...three.page.cues, ...hostPlayer.page.cues].some((cue) => cue.cue === 'JarCount'));
});

await check('the view already says no to what can\'t be done, without asking the host', async () => {
  const { hostPlayer, guest } = await friendsRoom();
  start(hostPlayer);
  const two = await guest('two');
  const reply = two.core.send('seed');
  assert.equal(reply.ok, false);
  assert.equal(reply.why, 'NeedsSoil');
});

await check('a friend can take the second packet in and plant from it, whatever is left of the other kind', async () => {
  const { hostPlayer, guest, play, tick } = await friendsRoom();
  start(hostPlayer);
  const two = await guest('two');
  for (let night = 0; night < 2; night += 1) {
    for (const player of [hostPlayer, two]) play(player, 'sleep');
    play(hostPlayer, 'wake');
    tick(900);
  }
  while (two.core.view().clock.minute < 2 * 1440 + 12 * 60) tick(900);
  assert.equal(two.core.view().packets.atDoor?.seed, 'RentParty');
  play(two, 'soil');
  play(two, 'packet');
  assert.ok(two.page.cues.some((cue) => cue.cue === 'Packet') && hostPlayer.page.cues.some((cue) => cue.cue === 'Packet'), 'both hear it');
  play(two, 'seed RentParty');
  assert.deepEqual(two.page.refused, []);
  assert.equal(hostPlayer.core.view().pot.strain, 'RentParty');
  same(two.page.view, hostPlayer.core.view());
  // With the last starter seed gone, the other kind can still be planted, and the other way round.
  const view = { can: { seed: 'NoSeeds' }, packets: { kinds: [{ seed: 'ShortNotice', can: 'NoSeeds' }, { seed: 'RentParty', can: '' }] } };
  assert.deepEqual(['seed', 'seed ShortNotice', 'seed RentParty'].map((line) => whyNot(view, line)), ['NoSeeds', 'NoSeeds', '']);
});

await check('a fifth player finds the room full, and only the host\'s word counts', async () => {
  const { room, hostPlayer, guest, play } = await friendsRoom();
  start(hostPlayer);
  const two = await guest('two');
  const three = await guest('three');
  await guest('four');
  const five = await guest('five');
  assert.equal(five.seat, 0);
  room.receive('two', { t: 'did', term: room.term, changed: ['jar'], patch: { jar: { cents: 999999 } }, cues: [] });
  room.receive('two', { t: 'snap', term: room.term, data: { view: { phase: 'awake', jar: { cents: 999999 } } } });
  play(two, 'closet');
  assert.notEqual(three.page.view.jar.cents, 999999);
  room.leave('two');
  const back = await guest('two');
  assert.equal(back.seat, 2);
});

await check('the whole first day stays the same in every window, and a late friend catches up', async () => {
  const { hostPlayer, guest, play, tick } = await friendsRoom();
  start(hostPlayer);
  const two = await guest('two');
  const players = [hostPlayer, two];
  const lines = ['closet', 'soil', 'seed', 'look', 'pour 250', 'pour 250', 'pour end', 'lamp 60.0', 'lamp end', 'phone', 'read Lenny', 'stash', 'count', 'door open', 'door close', 'size Gram', 'tray Tray1', 'add handful', 'add pinch', 'take crumb', 'seal', 'sleep', 'wake'];
  let turn = 0;
  for (let round = 0; round < 6; round += 1) {
    for (const line of lines) {
      // The night waits for both of them to lie down.
      for (const player of line === 'sleep' ? players : [players[turn % players.length]]) play(player, line);
      turn += 1;
      for (let i = 0; i < 7; i += 1) tick(900);
    }
  }
  assert.ok(hostPlayer.core.view().pot.planted && hostPlayer.core.view().clock.day > 2, 'the lines should have played a real day');
  same(two.page.view, hostPlayer.core.view());
  const late = await guest('late');
  same(late.page.view, hostPlayer.core.view());
});

await check('a friend can answer Val, sell to her and be paid into the shared jar, but not call her', async () => {
  const { hostPlayer, guest, play, tick } = await friendsRoom();
  start(hostPlayer);
  const two = await guest('two');
  const view = () => hostPlayer.core.view();
  for (const line of ['val now', 'val  now x']) play(two, line);
  same(two.page.refused.splice(0), ['Unknown', 'Unknown']);
  play(hostPlayer, 'val now');
  play(two, 'val yes');
  assert.equal(view().val.coming, true);
  for (let i = 0; i < 5000 && !view().val.here; i += 1) tick(1000);
  play(two, 'door open');
  const jar = view().val.jars.find((j) => j.kind === 'stash');
  const cash = view().jar.cents;
  play(two, `val put ${jar.key} 3`);
  play(two, 'val close');
  assert.ok(view().jar.cents > cash, 'she did not pay');
  same(two.page.refused, []);
  same(two.page.view, view());
});

await check('saying hello twice keeps the seat, and a huge line does no harm', async () => {
  const { room, hostPlayer, guest, play } = await friendsRoom();
  start(hostPlayer);
  const two = await guest('two');
  assert.equal(room.join('two', { name: 'two', key: 'ktwo' }, two.side.onMessage), 2);
  room.receive('two', { t: 'cmd', n: 99, line: `name ${'x'.repeat(9_000_000)}` });
  play(two, 'closet');
  assert.equal(hostPlayer.core.view().closet.opened, true);
});

await check('a friend\'s pause screen has its words, and quitting to the title stays there', async () => {
  const { hostPlayer, guest, tick } = await friendsRoom();
  start(hostPlayer);
  const two = await guest('two');
  assert.equal(typeof two.core.numbersText(two.core.numbers()), 'string');
  two.page.view = { phase: 'title' };
  for (let i = 0; i < 20; i += 1) tick(100);
  assert.equal(two.page.view.phase, 'title');
});

await check('the host pressing Continue takes nothing out of a friend\'s hands', async () => {
  const { hostPlayer, guest, play } = await friendsRoom();
  start(hostPlayer);
  const two = await guest('two');
  play(two, 'closet');
  play(two, 'soil');
  play(two, 'seed');
  play(two, 'pour 250');
  play(hostPlayer, 'sleep');
  play(hostPlayer, 'closet'); // up again
  play(hostPlayer, 'count');
  assert.equal(hostPlayer.core.view().room.can, 2, 'before Continue');
  hostPlayer.page.take(hostPlayer.core.resume());
  assert.equal(hostPlayer.core.view().room.can, 2);
});

await check('a friend who sends pours in a flood waters no faster than the can does', async () => {
  const { hostPlayer, guest, play } = await friendsRoom();
  start(hostPlayer);
  const two = await guest('two');
  play(two, 'closet');
  play(two, 'soil');
  play(two, 'seed');
  const before = hostPlayer.core.view().pot.soilWater;
  for (let i = 0; i < 40; i += 1) play(two, 'pour 250');
  const flooded = hostPlayer.core.view().pot.soilWater - before;
  play(two, 'pour end');
  assert.ok(flooded > 0, 'nothing was poured at all');
  const { PourMsPerSecondMax, PourPotSharePerSecond } = hostPlayer.core.rules.tuning;
  assert.ok(flooded <= (2 * PourMsPerSecondMax * PourPotSharePerSecond) / 1000 + 0.02, `40 pours at once added ${flooded}`);
});

await check('stepping away from the scale or the door is said for you', async () => {
  const { walkedOff } = await web('friends/seen.js');
  const view = { phase: 'awake', room: { scale: 2, door: 2 }, door: { caller: null } };
  assert.deepEqual(walkedOff(view, 2, '', 'closet'), ['letgo scale', 'letgo door']);
  assert.deepEqual(walkedOff(view, 2, 'station', 'door'), []);
  assert.deepEqual(walkedOff(view, 1, '', 'closet'), []);
  assert.deepEqual(walkedOff({ ...view, door: { caller: { status: 'Haggling' } } }, 2, 'naming', 'table'), []);
});

await check('anybody can pause the room for everyone, and anybody can carry on', async () => {
  const { hostPlayer, guest, play, tick } = await friendsRoom();
  start(hostPlayer);
  const two = await guest('two');
  play(two, 'pause');
  assert.equal(two.side.paused(), 2);
  const minute = hostPlayer.core.view().clock.minute;
  tick(5000);
  assert.equal(hostPlayer.core.view().clock.minute, minute, 'the clock ran while paused');
  assert.equal((await guest('late')).side.paused(), 2, 'a late friend did not hear of the pause');
  play(hostPlayer, 'unpause');
  assert.equal(two.side.paused(), 0);
  tick(5000);
  assert.ok(hostPlayer.core.view().clock.minute > minute);
});

await check('a window that reloads, or that the room gave up on, gets its seat back', async () => {
  const open = (key, heard) => connect('TESTX', { hello: () => ({ name: key, key, holds: null }), onMessage: (msg) => heard.push(msg) });
  const until = async (heard, what) => {
    for (let i = 0; i < 100; i += 1) {
      const found = heard.find(what);
      if (found) return found;
      await new Promise((done) => setTimeout(done, 100));
    }
    assert.fail(`never heard it: ${heard.map((msg) => msg.t).join(' ')}`);
  };
  const welcome = (msg) => msg.t === 'welcome';
  const first = [];
  const host = open('h', first);
  await until(first, welcome);
  const old = [];
  const friend = open('f', old);
  const { knocks } = await until(first, (msg) => msg.t === 'who' && msg.knocks.length);
  assert.ok(!old.some((msg) => msg.t === 'welcome' || msg.t === 'who'), 'the friend was told something before being let in');
  host.send({ t: 'letin', who: knocks[0].who, ok: true });
  assert.equal((await until(old, welcome)).seat, 2);
  old.length = 0;
  await new Promise((done) => setTimeout(done, 1100)); // no window knocks twice in a second
  friend.send({ t: 'bye' }); // as after a long silence: the room has forgotten this window
  friend.send({ t: 'here' });
  assert.equal((await until(old, welcome)).seat, 2);
  const again = []; // the same window, reloaded
  open('f', again);
  assert.equal((await until(again, welcome)).seat, 2);
  await until(old, (msg) => msg.t === 'replaced');
});

await check('a name or a trim the host turns down is said so, and the scissors come out again', async () => {
  const closed = [];
  let side;
  const page = screen(() => side.core);
  page.game.close = () => closed.push(true);
  // A game that is in the middle of a trim.
  const real = await load();
  const trimming = Object.defineProperties({}, Object.getOwnPropertyDescriptors(real));
  Object.defineProperty(trimming, 'view', { value: () => ({ phase: 'awake', trim: { open: true }, can: {} }) });
  side = createMember(trimming, () => page, { clock });
  side.connect({ send: () => {} });
  side.onMessage({ t: 'welcome', seat: 2, host: 1, term: 1 });
  side.core.send('name Bob');
  side.onMessage({ t: 'refused', n: 1, why: 'NameRefused' });
  assert.ok(page.cues.some((cue) => cue.cue === 'Say' && cue.line === real.rules.nameRefused));
  side.core.send('trim 3 8');
  side.onMessage({ t: 'refused', n: 2, why: 'TooFast' });
  assert.deepEqual(page.refused, ['NameRefused', 'TooFast']);
  assert.equal(closed.length, 1);
});

console.log(failed ? `${failed} of the friends checks failed.` : 'Friends in one room: all good.');
process.exit(failed ? 1 : 0);
