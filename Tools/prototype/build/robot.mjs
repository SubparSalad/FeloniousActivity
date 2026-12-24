// Plays the browser prototype without a screen, and compares its builds.
//
//   node robot.mjs play <built folder> <out folder>       plays every week in WEEKS on the
//       WebAssembly build. For each it writes the lines it sent (.lines), the answers (.wasm),
//       and for each sitting the session log and the save sections it ended with (.log, .state).
//       A week that plays by other numbers has them beside all of these (.numbers).
//   node robot.mjs answer <built folder> <out folder>     sends the same lines to the plain
//       JavaScript build, and writes its answers (.js).
//   node robot.mjs report <built folder> <out folder>     has the playtest report's build play the
//       simulated players' weeks (.log), and report on those and on the robot's (.log.report).
//       It also takes each apart into the steps the page walks through (.log.steps).
//
// Tools/test-prototype.sh runs it. The robot sees what a player sees, except where its style
// says otherwise, and rolls its own dice, so the same week always sends the same lines.

import { existsSync, readFileSync, readdirSync, realpathSync, writeFileSync } from 'node:fs';
import { join, resolve } from 'node:path';
import { fileURLToPath, pathToFileURL } from 'node:url';

// How each kind of player behaves. Shares are from 0 to 1.
//
// Where buds come off wet, `hang` is the rail they go on, how far apart (under 150 they touch), the
// stem at which they come down, and whether the harvest goes in a jar.
const STYLES = {
  // Looks after everything, and is quick to the door.
  Careful: { waterBelow: 0.35, waterTo: 0.7, lampOff: 0, harvestEarly: false, price: 1000, yes: 1, middle: 1, offBy: 0, answers: 1, step: 625, bedtime: 22,
    hang: { rail: 'line', apart: 200, downAt: 'snaps', jar: false } },
  // Forgets things, haggles sometimes, and leaves the odd knock.
  Casual: { waterBelow: 0.28, waterTo: 0.85, lampOff: 12, harvestEarly: false, price: 1200, yes: 0.9, middle: 0.6, offBy: 0.1, answers: 0.9, step: 1000, bedtime: 23,
    hang: { rail: 'line', apart: 140, downAt: 'snaps', jar: false } },
  // Overwaters, cuts early, sells light bags dear and holds the price.
  Greedy: { waterBelow: 0.45, waterTo: 0.9, lampOff: -10, harvestEarly: true, price: 1150, yes: 1, middle: 0.2, offBy: -0.2, answers: 1, step: 1000, bedtime: 25,
    // Takes them down early the first time, finds them damp, and has to hang them again.
    hang: { rail: 'lamp', apart: 180, downAt: 'creaks', jar: false } },
  // Does nothing at all, and never goes to bed.
  Idle: { idle: true, step: 1000, bedtime: 99 },
  // Presses everything at any time, with numbers that make no sense.
  Clumsy: { clumsy: true, waterBelow: 0.4, waterTo: 0.8, lampOff: 5, harvestEarly: false, price: 1000, yes: 0.8, middle: 0.5, offBy: 0.2, answers: 0.7, step: 437, bedtime: 23,
    hang: { rail: 'line', apart: 90, downAt: 'snaps', jar: true } },
};
// Each week: who plays, the game's seed, how many days, and the mornings that start from the
// save instead of going on, as a page that was closed and opened again.
//
// `back` is the days the player comes back after a real day away, as the page says with the
// command 'back': 'morning' on getting up, when a text of that day comes before its time, or
// 'evening', when the day's texts are all in and a regular only says hello. `closes` are the
// mornings on which the page is closed and opened again right after that, and says 'back' once more.
//
// `packet` is a player who takes the second packet in and plants from it whenever the pot is free. With
// `dial` they put the lamp on 12 and 12 for it, and never shut the closet, so its nights are broken.
//
// `bred` is a saved run with two crosses of the player's own drying in the trays, carried on for
// `days` more days, so names get typed. The session log can't replay breeding, so such a week keeps
// no log: the three builds still have to answer its lines alike.
const EVENING_HOUR = 20;
const WEEKS = [
  { style: 'Careful', seed: 1, days: 14, reopen: [3, 9], back: { 2: 'morning', 4: 'evening', 6: 'morning', 9: 'morning' }, closes: [6] },
  { style: 'Casual', seed: 2, days: 10, reopen: [], back: { 3: 'morning', 5: 'evening' }, closes: [3] },
  { style: 'Greedy', seed: 3, days: 10, reopen: [2] },
  { style: 'Idle', seed: 4, days: 8, reopen: [], back: { 3: 'morning', 4: 'evening' } },
  { style: 'Clumsy', seed: 5, days: 9, reopen: [4] }, // it sends 'back' among everything else
  // Every slider of the page at its one end, then at its other.
  // `jar`: this week's player also puts each harvest in a jar and airs it.
  { style: 'Careful', seed: 6, days: 9, reopen: [3], slidersAt: 0, jar: true },
  { style: 'Casual', seed: 7, days: 9, reopen: [4], slidersAt: -1, back: { 2: 'morning' } },
  // The second packet, with its door handle and its seeds closed and opened again. Its plants only grow
  // taller here: nothing turns the lamp's timer yet, so they never flower.
  { style: 'Careful', seed: 9, days: 14, reopen: [4, 6], packet: true },
  { style: 'Careful', seed: 10, days: 14, reopen: [6, 9], packet: true, dial: true },
  // The browser game's pace, the Phone row of DT_GameRules (docs/browser/mobile-game.md, step 6). A Casual
  // week leaves a knock, so somebody waits that row's time at the door. Each time it is opened again
  // the game's own row is loaded first, as on a fresh page, and the save has to bring its own back.
  { style: 'Casual', seed: 8, days: 9, reopen: [2, 5], pace: 'Phone' },
  // Offers a smaller bag whenever it's short, so the three builds and the replay of the log agree on that too.
  { style: 'Careful', seed: 11, days: 10, reopen: [3, 6], less: true },
  { style: 'Casual', seed: 12, days: 9, reopen: [4], pace: 'Phone', less: true },
  { style: 'Careful', seed: 13, days: 8, reopen: [], bred: '2026-12-24-crosses-unnamed.save' },
];
const NONSENSE = ['', ' ', 'tick -5', 'tick 99999999999999999999', 'tick x', 'pour -1', 'pour 250.5', 'lamp nan', 'lamp 1e9', 'price -100',
  'price 99999999', 'trim 9 8', 'trim 1 1', 'accept 0', 'decline 999', 'offer -1', 'offer', 'tray', 'tray Tray99', 'size Ton', 'add fistful', 'take all',
  'name', 'name    ', 'name <b>"Héllo" \\ {Amount}</b>', `name ${'x'.repeat(500)}`, 'read Nobody', 'resume', 'resume zzzz', 'door', 'door ajar', 'wake', 'NEW 1 P1', 'seed seed', 'dial 24 -1', 'switch sideways',
  'clip', 'clip 99 line 5', 'clip 5 roof 5', 'clip 5 line nan', 'clip 5 lamp -7', 'weigh 0', 'down x', 'fill', 'fill 9 1', 'fill 2 x', 'fill 2 -1', 'lid 2 ajar', 'lid 99 on', 'less', 'less 1', 'less x Gram', 'less 1 Ton'];
const ACTIONS = ['closet', 'look', 'soil', 'seed', 'packet', 'seed RentParty', 'closet shut', 'switch', 'dial 8 20', 'dial off', 'pick', 'pour 250', 'pour end', 'feed', 'lamp 25', 'lamp 140', 'lamp end', 'cut', 'trim 3 8', 'trim cancel', 'clear', 'stash', 'phone',
  'read Lenny', 'read Kai', 'price 1100', 'tray Tray1', 'tray Tray2', 'size Eighth', 'size Gram', 'add handful', 'add pinch', 'add crumb', 'take crumb', 'take handful',
  'seal', 'suggest', 'door open', 'door close', 'offer 1', 'offer 2', 'hold', 'middle', 'theirs', 'count', 'accept 1', 'accept 2', 'decline 3', 'back',
  'clip 1 line 100', 'clip 5 lamp 500', 'clip 6 line 520', 'weigh 5', 'down 5', 'down 1', 'fill 1 100', 'fill 2 1', 'lid 1 off', 'lid 2 off', 'lid 2 on', 'less 1 Gram', 'less 2 Eighth'];
const LONGEST_WEEK = 60000; // lines; a week that needs more is stuck

function dice(seed) {
  let state = seed >>> 0;
  return () => {
    state = (state + 0x6d2b79f5) >>> 0;
    let t = Math.imul(state ^ (state >>> 15), state | 1);
    t ^= t + Math.imul(t ^ (t >>> 7), t | 61);
    return ((t ^ (t >>> 14)) >>> 0) / 4294967296;
  };
}

const load = async (folder, file) => import(pathToFileURL(join(resolve(folder), file)));

// Changes numbers in a build's own copy of the tables, the way core.js does.
async function changeTables(folder, { FS }, changes) {
  const { createNumbers } = await load(folder, 'numbers.js');
  const numbers = createNumbers((path) => FS.readFile(`/${path}`, { encoding: 'utf8' }));
  for (const [path, text] of numbers.tables(changes)) FS.writeFile(`/${path}`, text);
}

// Every seed given the same, ordinary hour to ripen at, for a test whose numbers aren't about that luck.
export function ordinaryHour(FS) {
  const path = '/Data/Growing/DT_PlantRules.csv';
  const [head, ...rows] = FS.readFile(path, { encoding: 'utf8' }).split('\n');
  const at = head.split(',').indexOf('RipeningSpreadGameHours');
  if (at < 0) throw new Error('the plant rules have no ripening spread');
  FS.writeFile(path, [head, ...rows.map((row) => row.split(',').map((value, i) => (i === at && value ? '0' : value)).join(','))].join('\n'));
}

// A fresh copy of the game, as a page that was just opened. changes is null, or a run's own numbers;
// edit may rewrite the copy's own tables first.
export async function open(folder, file, changes = null, edit = null) {
  const { default: create } = await load(folder, file);
  const module = await create();
  const call = (line) => module.ccall('proto_call', 'string', ['string'], [line]);
  if (changes || edit) {
    call('rules'); // it has read the game's own numbers by the time a run changes some
    if (changes) await changeTables(folder, module, changes);
    if (edit) edit(module.FS);
    call('tables');
  }
  return call;
}

export class Robot {
  constructor(call, week) {
    this.call = call;
    this.week = week;
    const style = STYLES[week.style];
    this.style = week.jar && style.hang ? { ...style, hang: { ...style.hang, jar: true } } : style;
    this.roll = dice(week.seed * 7919);
    this.lines = [];
    this.answers = [];
    this.sittings = [];
    this.view = {};
    this.count = { sales: 0, harvests: 0, refused: 0, early: 0, hello: 0, quiet: 0, named: 0 };
    this.lastDay = week.days;
    this.ignored = new Set(); // knocks this player decided not to answer
    this.pulled = new Set(); // branches this player has had off the rail once
  }

  ask(line) {
    if (this.lines.length >= LONGEST_WEEK) throw new Error(`stuck on day ${this.view.clock?.day}: the last line was ${this.lines.at(-1)}`);
    const answer = this.call(line);
    this.lines.push(line);
    this.answers.push(answer);
    return JSON.parse(answer);
  }

  send(line) {
    const reply = this.ask(line);
    if (!reply.view) return reply;
    Object.assign(this.view, reply.view);
    this.cues = reply.cues;
    if (!reply.ok) this.count.refused += 1;
    for (const cue of reply.cues) if (cue.cue === 'CallerLeft' && cue.how === 'Sold') this.count.sales += 1;
    return reply;
  }

  // The session log so far, and what the game holds at the same moment.
  endSitting() {
    this.sittings.push({ state: this.ask('state').state, log: this.ask('log').log });
  }

  play() {
    this.ask('rules');
    if (this.style.clumsy) this.mash(); // before the game has started
    if (this.week.bred) this.send(`resume ${readFileSync(new URL(`./old-saves/${this.week.bred}`, import.meta.url), 'utf8').trim()}`);
    else this.send(`new ${this.week.seed} ${this.week.style}${this.week.pace ? ' phone' : ''}`);
    if (this.week.pace) this.ask('rules'); // the Phone row's, which is what rules() keeps
    this.ask('view');
    if (this.week.bred) this.lastDay = this.view.clock.day + this.week.days - 1;
    while (this.view.phase !== 'evicted' && this.view.clock.day <= this.lastDay) {
      this.day();
    }
    this.ask('truth');
    if (this.view.phase === 'evicted') {
      if (this.week.back) this.sendQuietBack(); // nothing to say to somebody who lost the flat
      if (!this.week.bred) this.endSitting();
    }
  }

  // One 'back', and what came of it: 'early' (a text before its time), 'hello' or 'quiet'.
  sendBack() {
    const rows = () => this.view.phone.threads.flatMap((thread) => thread.entries.map(({ line }) => line.row));
    const had = rows();
    const reply = this.send('back');
    const fresh = rows();
    for (const row of had) fresh.splice(fresh.indexOf(row), 1);
    if (fresh.length > 0) return fresh[0].includes('_WhileOut_') ? 'hello' : 'early';
    if (reply.cues.length > 0 || Object.keys(reply.view).length > 0) throw new Error(`"back" changed something but brought no text: ${this.answers.at(-1).slice(0, 200)}`);
    return 'quiet';
  }

  sendQuietBack() {
    const brought = this.sendBack();
    if (brought !== 'quiet') throw new Error(`day ${this.view.clock.day}: "back" brought a text ("${brought}") when it had to be quiet`);
  }

  // Back after a real day away. The page may say so as often as it likes: the second time in a
  // sitting has to be quiet.
  comeBack() {
    this.count[this.sendBack()] += 1;
    this.sendQuietBack();
  }

  day() {
    const day = this.view.clock.day;
    this.looked = -Infinity;
    const back = this.week.back?.[day];
    if (back === 'morning') {
      this.comeBack();
      if (this.week.closes?.includes(day)) {
        // The page is closed and opened again the same morning. Whether a second text may come then
        // is for the save to say (away.test.mjs checks it). Here the builds only have to agree.
        this.endSitting();
        this.send(`resume ${this.ask('save').save}`);
        this.count[this.sendBack()] += 1;
      }
    }
    if (!this.style.idle) this.morning();
    let evening = back === 'evening';
    while (this.view.phase === 'awake') {
      this.send(`tick ${this.style.step}`);
      if (this.view.phase !== 'awake') break;
      if (evening && this.view.clock.minute >= (day - 1) * 1440 + EVENING_HOUR * 60) {
        evening = false;
        this.comeBack();
      }
      if (this.style.clumsy) this.fumble();
      if (this.style.idle || this.view.phase !== 'awake') continue;
      this.minute();
      const { minute } = this.view.clock;
      if (this.view.phase === 'awake' && minute >= (day - 1) * 1440 + this.style.bedtime * 60) this.send('sleep');
    }
    if (this.view.phase !== 'summary') return;
    if (this.style.clumsy) this.mash(); // while asleep
    if (back) this.sendQuietBack(); // and there is nothing to say over the end of the day
    this.send('wake');
    // The log can be compared with the game right after a wake, where its last line is the game's last minute.
    const next = this.view.clock.day;
    if (this.week.reopen.includes(next)) {
      this.endSitting();
      const { save } = this.ask('save');
      if (this.week.pace) this.ask('tables'); // the save was taken first: this ends the game that was on, as on a fresh page
      this.send(`resume ${save}`);
      if (this.week.pace && this.ask('rules').gameRules !== this.week.pace) throw new Error(`opened again, the week isn't on ${this.week.pace} any more`);
    } else if (next > this.lastDay && !this.week.bred) {
      this.endSitting();
    }
  }

  morning() {
    if (!this.view.closet.opened) this.send('closet');
    if (this.view.phone.priceCents !== this.style.price) this.send(`price ${this.style.price}`);
    if (this.view.can.stash === '') this.send('stash');
    this.garden();
    this.dry();
  }

  minute() {
    const { minute } = this.view.clock;
    this.door();
    this.phone();
    if (minute - this.looked >= 45) {
      this.looked = minute;
      this.garden();
      this.dry();
      this.table();
    }
  }

  garden() {
    const { style } = this;
    if (this.view.can.clear === '') this.send('clear');
    if (this.view.can.soil === '') this.send('soil');
    if (this.week.packet && this.view.packets.atDoor) this.send('packet');
    const second = this.week.packet && this.view.packets.kinds.find((kind) => kind.can === '' && kind.seed !== this.view.packets.kinds[0].seed);
    if (second) this.send(`seed ${second.seed}`);
    if (this.week.dial && this.view.dial?.alwaysOn) this.send('dial 8 20');
    if (this.view.can.seed === '') this.send('seed');
    if (!this.view.pot.planted) return;
    this.send('look');
    // Ripe is what the loupe shows, not the hairs: cloudy, with the first few heads going amber.
    const { pot } = this.view;
    // `style.amber` waits for that much of the head to go amber: more weight, a little less strength.
    const turned = style.amber ? pot.amberShare >= style.amber : pot.cloudyShare >= 0.99 || pot.amberShare > 0;
    const ripe = pot.loupe ? turned : pot.harvest !== 'early';
    if (this.view.can.cut === '' && (ripe || (style.harvestEarly && pot.budFill > 0.5))) {
      this.send('cut');
      for (let ms = 0; ms < 3000; ms += 500) this.send('tick 500');
      if (this.view.trim.open) this.send(`trim ${Math.floor(this.roll() * 9)} 8`);
      this.count.harvests += 1;
      return this.garden();
    }
    const { bestGapCm } = this.rules().lamp;
    const wanted = Math.round(this.view.lamp.heightCm - this.view.lamp.gapCm + bestGapCm + style.lampOff);
    if (Math.abs(wanted - this.view.lamp.heightCm) >= 4) {
      this.send(`lamp ${wanted}`);
      this.send('lamp end');
    }
    if (this.view.can.pick === '') this.send('pick');
    // The first plant of the packet is left to dry out, so a dead one is cleared away too.
    if (this.week.packet && !this.week.dial && this.view.pot.strain === 'RentParty' && this.view.packets.kinds.at(-1).left === 1) return;
    if (this.view.pot.soilWater < style.waterBelow) {
      // A capful once the lower leaves pale, and never to a seedling.
      if (this.view.can.feed === '' && this.view.pot.yellowing > 0.1 && !['Seed', 'Seedling'].includes(this.view.pot.stage)) this.send('feed');
      for (let slices = 0; this.view.pot.soilWater < style.waterTo && slices < 40; slices += 1) {
        this.send('pour 100');
        this.send('tick 100');
      }
      this.send('pour end');
    }
  }

  // Wet buds: hang what's in the basket, weigh it, take it down when the stem says so, and jar it.
  dry() {
    if (!this.view.drying) return;
    const { hang } = this.style;
    const branches = () => this.view.drying.line.branches;
    for (const { id, stem, place } of [...branches()]) {
      if (place !== 'line' && place !== 'lamp') continue;
      const wanted = this.pulled.has(id) ? 'snaps' : hang.downAt;
      const stems = ['bends', 'creaks', 'snaps', 'crumbles'];
      if (stems.indexOf(stem) < stems.indexOf(wanted)) continue;
      this.pulled.add(id);
      this.send(`down ${id}`);
    }
    // After the taking down, so one that came off damp is back up at once.
    for (const { id } of branches().filter((branch) => branch.place === 'basket')) {
      const hung = branches().filter((branch) => branch.place === 'line' || branch.place === 'lamp').length;
      if (!branches().find((branch) => branch.id === id)?.tag) this.send(`weigh ${id}`);
      this.send(`clip ${id} ${hang.rail} ${hung * hang.apart}`);
    }
    if (!hang.jar) return;
    const { tray, jars } = this.view.drying;
    const empty = jars.find((jar) => jar.sign === 'empty');
    if (empty && tray.grams > 0 && tray.damp === 0) {
      this.send(`fill ${empty.id} ${empty.holds / 2}`);
      this.send(`fill ${empty.id} ${empty.holds}`);
    }
    // A cured jar is aired in the morning and shut again after noon.
    for (const jar of [...this.view.drying.jars]) {
      if (jar.sign === 'empty') continue;
      const morning = this.view.clock.hour < 12;
      if (morning !== jar.lidOff) this.send(`lid ${jar.id} ${morning ? 'off' : 'on'}`);
    }
  }

  rules() {
    this.known ??= JSON.parse(this.answers[0]);
    return this.known;
  }

  phone() {
    // A text that couldn't be taken for want of dry bud gets its answer once there is some.
    const again = Boolean(this.view.drying) && this.view.can.accept === '' && this.view.orders.some((entry) => entry.status === 'Texted');
    if (this.view.phone.unread === 0 && !again) return;
    this.send('phone');
    for (const thread of this.view.phone.threads) if (thread.unread > 0) this.send(`read ${thread.contact}`);
    for (const texted of this.view.orders.filter((entry) => entry.status === 'Texted')) {
      // Short of what they asked for: this week's player offers the smallest bag instead. The card
      // is looked up again, as an offer just made speaks for bud.
      const order = this.view.orders.find((entry) => entry.id === texted.id) ?? texted;
      if (this.week.less && order.less) this.send(`less ${order.id} ${order.less.at(-1).size}`);
      else this.send(`${this.roll() < this.style.yes ? 'accept' : 'decline'} ${order.id}`);
    }
  }

  // Makes a bag for every accepted order that has none yet.
  table() {
    const spare = this.view.bags.map((bag) => bag.size);
    for (const order of this.view.orders.filter((entry) => entry.status === 'Accepted')) {
      const at = spare.indexOf(order.package);
      if (at >= 0) spare.splice(at, 1);
      else if (!this.bag(order.package)) return;
    }
  }

  bag(size) {
    if (this.view.scale.size !== size) this.send(`size ${size}`);
    const tray = this.view.trays.filter((entry) => entry.where === 'table').sort((a, b) => b.grams - a.grams)[0];
    if (!tray || tray.grams < this.view.scale.targetGrams) return false;
    if (this.view.scale.tray !== tray.key) this.send(`tray ${tray.key}`);
    for (let grabs = 0; grabs < 60; grabs += 1) {
      const short = this.view.scale.targetGrams + this.style.offBy - this.view.scale.reading;
      if (Math.abs(short) < 0.05) break;
      this.send(short > 1 ? 'add handful' : short > 0.25 ? 'add pinch' : short > 0 ? 'add crumb' : short < -0.4 ? 'take pinch' : 'take crumb');
    }
    this.send('seal');
    if (this.view.naming.open) {
      this.send('suggest');
      const offered = this.cues.find((cue) => cue.cue === 'NameSuggested');
      if (this.send(`name ${offered ? offered.text : 'House Blend'}`).ok) this.count.named += 1;
    }
    return true;
  }

  door() {
    const { door } = this.view;
    if (door.knocking && !door.open) {
      const knock = `${this.view.clock.day} ${door.knock}`;
      if (this.ignored.has(knock)) return;
      if (this.roll() >= this.style.answers) {
        this.ignored.add(knock);
        return;
      }
      this.send('door open');
    }
    for (let turns = 0; turns < 10 && this.view.door.open; turns += 1) {
      const { caller } = this.view.door;
      if (!caller) {
        this.send('door close');
      } else if (caller.status === 'Haggling') {
        const gives = this.roll() < this.style.middle;
        // Somebody who gives way lets them have it now and then, where that is an answer.
        this.send(!gives ? 'hold' : caller.push && this.roll() < (this.style.gives ?? 0.3) ? 'theirs' : 'middle');
      } else {
        const bag = this.view.bags.find((entry) => entry.size === caller.package);
        if (!bag && !this.bag(caller.package)) this.send('door close');
        else if (!this.send(`offer ${(bag ?? this.view.bags.at(-1))?.number ?? 0}`).ok) this.send('door close');
      }
    }
  }

  mash() {
    for (const line of [...NONSENSE.filter((entry) => entry !== 'wake' && !/^NEW/.test(entry)), ...ACTIONS]) this.send(line);
  }

  fumble() {
    if (this.roll() < 0.1) this.send(NONSENSE[Math.floor(this.roll() * NONSENSE.length)]);
    if (this.roll() < 0.08) this.send(ACTIONS[Math.floor(this.roll() * ACTIONS.length)]);
    if (this.view.phase !== 'awake') return;
    if (this.view.trim.open && this.roll() < 0.2) this.send('trim cancel');
    if (this.view.naming.open && this.roll() < 0.2) {
      for (const line of NONSENSE) this.send(line);
      if (this.view.naming.open) this.send('name Fat Thumbs');
    }
  }
}

// The numbers a week or a sitting was played by, from the file beside it.
const words = (changes) => Object.entries(changes).map(([name, value]) => `${name}=${value}`).join(' ');
function numbersOf(name) {
  if (!existsSync(`${name}.numbers`)) return null;
  const pairs = readFileSync(`${name}.numbers`, 'utf8').trim().split(' ').map((pair) => pair.split('='));
  return Object.fromEntries(pairs.map(([slider, value]) => [slider, Number(value)]));
}

const [mode, built, out] = process.argv.slice(2);
const started = existsSync(process.argv[1] ?? '') ? realpathSync(process.argv[1]) : ''; // the folder may be a link
if (started !== realpathSync(fileURLToPath(import.meta.url))) {
  // Another script wants the robot for a scene of its own.
} else if (mode === 'play') {
  const summary = [];
  const cameBack = { early: 0, hello: 0 };
  const { createNumbers } = await load(built, 'numbers.js');
  const { sliders } = createNumbers((path) => readFileSync(new URL(`../../../${path}`, import.meta.url), 'utf8'));
  for (const week of WEEKS) {
    const changes = 'slidersAt' in week ? Object.fromEntries(sliders.map(({ name, stops }) => [name, stops.at(week.slidersAt)])) : null;
    const robot = new Robot(await open(built, 'sim.mjs', changes), week);
    robot.play();
    if (week.bred && robot.count.named === 0) throw new Error('the bred week never named a cross');
    const name = join(out, [week.style, week.seed, week.pace].filter(Boolean).join('-'));
    writeFileSync(`${name}.lines`, `${robot.lines.join('\n')}\n`);
    writeFileSync(`${name}.wasm`, `${robot.answers.join('\n')}\n`);
    if (changes) writeFileSync(`${name}.numbers`, `${words(changes)}\n`);
    robot.sittings.forEach(({ state, log }, index) => {
      writeFileSync(`${name}-sitting${index + 1}.log`, log);
      writeFileSync(`${name}-sitting${index + 1}.state`, Object.entries(state).map(([part, hex]) => `${part} ${hex}\n`).join(''));
      if (changes) writeFileSync(`${name}-sitting${index + 1}.numbers`, `${words(changes)}\n`);
    });
    const { count, view } = robot;
    for (const kind of Object.keys(cameBack)) cameBack[kind] += count[kind];
    summary.push(`  ${week.style}${week.pace ? ` on ${week.pace}` : ''}: ${robot.lines.length} lines, to day ${view.clock.day}${view.phase === 'evicted' ? ' (evicted)' : ''}, `
      + `${count.harvests} harvests, ${count.sales} sales${week.bred ? `, ${count.named} crosses named` : ''}, $${(view.jar.cents / 100).toFixed(2)} left, ${count.refused} lines refused${week.back ? `, back: ${count.early} early, ${count.hello} hello, ${count.quiet} quiet` : ''}${changes ? `, with ${words(changes)}` : ''}`);
  }
  console.log(summary.join('\n'));
  // The builds are only compared on what happens, so both kinds of text have to have happened.
  if (!cameBack.early || !cameBack.hello) throw new Error(`"back" never brought ${cameBack.early ? 'a hello' : 'a text before its time'} in these weeks`);
} else if (mode === 'answer') {
  for (const file of readdirSync(out).filter((name) => name.endsWith('.lines'))) {
    const call = await open(built, 'sim-js.mjs', numbersOf(join(out, file.replace(/\.lines$/, ''))));
    const answers = readFileSync(join(out, file), 'utf8').split('\n').slice(0, -1).map(call);
    writeFileSync(join(out, file.replace(/\.lines$/, '.js')), `${answers.join('\n')}\n`);
  }
} else if (mode === 'report') {
  // Each run gets a fresh copy, as core.js gives it.
  const replay = async (args, files, changes = null) => {
    const lines = [];
    const print = (text) => lines.push(text);
    const { default: create } = await load(built, 'report.mjs');
    const module = await create({ noInitialRun: true, print, printErr: print });
    if (changes) await changeTables(built, module, changes);
    for (const [name, text] of files) module.FS.writeFile(name, text);
    module.callMain(args);
    return { text: `${lines.join('\n')}\n`, read: (name) => module.FS.readFile(name, { encoding: 'utf8' }) };
  };
  for (const player of ['careful', 'casual', 'careless', 'impatient', 'pushy']) {
    writeFileSync(join(out, `${player}.log`), (await replay(['--example', player, 'week.log'], [])).read('week.log'));
  }
  for (const file of readdirSync(out).filter((name) => name.endsWith('.log'))) {
    const files = [[file, readFileSync(join(out, file), 'utf8')]];
    const changes = numbersOf(join(out, file.replace(/\.log$/, '')));
    writeFileSync(join(out, `${file}.report`), (await replay([file], files, changes)).text);
    writeFileSync(join(out, `${file}.steps`), (await replay(['--steps', file], files, changes)).text);
  }
} else {
  console.error('Usage: node robot.mjs play|answer|report <built folder> <out folder>');
  process.exit(2);
}
