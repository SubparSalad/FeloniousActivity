// A save can hold more than this page reads: sections a newer page added, or the PC game's own
// (the save plan, docs/proposals/save-plan.md, "The one rule"). The page keeps what it doesn't
// read and gives it back in every save, byte for byte, so opening a run here never thins it out.
//
// Played here by the real game core, twice over: one game opens a save as the page wrote it, the
// other opens the same save with seven sections added that this page doesn't read. Both are sent
// the same lines. The second has to play the same game (same view, same state, same session log),
// and each of its saves has to be the first one's with the seven sections beside it, unchanged.
//
// The seven: the PC game's day, phone and regulars (carried/pc-sections.save: the first two from the
// PC game's own kept save PhoneVersion1, the third written by its RegularsSave.cpp), a plant in a
// pot and buds in a tray this page doesn't have, a kind no game knows, and an empty one.
//
// Three things are never carried, and the test ends on them: a newer version of a section the game
// knows, a kind from 1000 to 1999 that it doesn't know, and more than 256 KB of sections it doesn't
// read. Each stops the save opening.
//
// Usage: node carried.test.mjs <built web folder>

import { readFileSync } from 'node:fs';
import { resolve } from 'node:path';
import { open } from './robot.mjs';
import { find, read, write } from './save-sections.mjs';

const folder = resolve(process.argv[2] || 'Saved/Prototype/web');
const check = (true_, what) => { if (!true_) throw new Error(what); };
const same = (got, want, what) => check(JSON.stringify(got) === JSON.stringify(want), `${what}: got ${JSON.stringify(got).slice(0, 300)}, wanted ${JSON.stringify(want).slice(0, 300)}`);
const text = (name) => readFileSync(new URL(name, import.meta.url), 'utf8').trim();

const DAY = 3;
const PHONE = 4;
const PLANT = 10;
const BATCH = 11;
const CLOCK = 2;
const REGULARS = 33;
const VAL = 36; // added after the kept saves were written
const NOBODYS = 777; // the PC game's tests use it as a kind no game knows, and the plan never hands it out
const MUST_KNOW = 1777; // the same, among the kinds an older game must not play past (1000 to 1999)
const RUNS = { GrowersCut: text('./old-saves/2026-12-24-growers-cut.save'), Phone: text('./old-saves/2026-12-24-phone-pace.save') };
const pc = read(text('./carried/pc-sections.save')).sections;
same(pc.map((section) => section.kind), [DAY, PHONE, REGULARS], 'the PC game\'s sections in carried/pc-sections.save');

// What a save of this page gets added: nothing here is read by the page that is tested.
function strangers(save) {
  return [
    ...pc,
    { kind: PLANT, key: 'Pot2', version: 1, bytes: find(save, PLANT, 'Pot1').bytes }, // a second pot, as a page with more pots would save it
    { kind: BATCH, key: 'Jar1', version: 1, bytes: find(save, BATCH, 'Tray1').bytes }, // buds in something this page has no place for
    { kind: NOBODYS, key: 'Somewhere', version: 9, bytes: Buffer.from('from a game that knows more than this page', 'latin1') },
    { kind: NOBODYS, key: '', version: 1, bytes: Buffer.alloc(0) },
  ];
}

const id = (section) => `${section.kind} ${JSON.stringify(section.key)}`;
const plain = (section) => ({ kind: section.kind, key: section.key, version: section.version, bytes: section.bytes.toString('hex') });

// A game as a page that was just opened, and everything it shows.
async function game(file) {
  const call = await open(folder, file, null);
  const view = {};
  const send = (line) => {
    const reply = JSON.parse(call(line));
    if (reply.view) Object.assign(view, reply.view);
    return reply;
  };
  const shown = () => { send('view'); return { view, state: send('state').state, log: send('log').log }; };
  return { send, view, shown, save: () => send('save').save };
}

// Both games were sent the same lines. The one with the strangers shows the same game, and its
// save is the other's with the strangers beside it.
function agree(full, bare, added, when) {
  const [shown, wanted] = [full.shown(), bare.shown()];
  same(shown.view, wanted.view, `${when}: what the page shows`);
  same(shown.state, wanted.state, `${when}: the state a sitting is held against`);
  same(shown.log, wanted.log, `${when}: the session log`);
  for (const section of added.filter((one) => one.bytes.length >= 16 && ![PLANT, BATCH].includes(one.kind))) {
    const hex = section.bytes.toString('hex').slice(0, 64);
    check(!JSON.stringify(shown.state).includes(hex) && !JSON.stringify(shown.log).includes(hex), `${when}: section ${id(section)} is in the state or the log`);
  }
  const [saved, own] = [read(full.save()), read(bare.save())];
  for (const section of added) same(plain(find(saved, section.kind, section.key) ?? {}), plain(section), `${when}: section ${id(section)} in the save`);
  same(full.save(), write({ ...own, sections: [...own.sections, ...added] }), `${when}: the whole save`);
  return saved;
}

function playOn(one) {
  if (one.view.door.caller && one.view.door.caller.status === 'Haggling') check(one.send('middle').ok, 'the haggle ends');
  for (let night = 0; night < 2; night += 1) {
    check(one.send('sleep').ok, 'the day ends');
    if (one.view.phase === 'summary') check(one.send('wake').ok, 'the next day starts');
  }
  check(one.view.phase === 'awake', `two days later the run goes on (${one.view.phase})`);
}

let checked = 0;
for (const file of ['sim.mjs', 'sim-js.mjs']) {
  for (const [rules, kept] of Object.entries(RUNS)) {
    const when = (moment) => `${file}, a ${rules} run, ${moment}`;
    const save = read(kept);
    check(save.layout === 2 && write(save) === kept, when('the kept save reads and writes back as it is'));
    const added = strangers(save);
    for (const section of added) check(!find(save, section.kind, section.key), when(`the save already has a section ${id(section)}`));
    // The clock in the save is another run's: this page writes its own, so that one is not kept.
    const otherClock = find(read(RUNS[rules === 'Phone' ? 'GrowersCut' : 'Phone']), CLOCK).bytes;
    check(!otherClock.equals(find(save, CLOCK).bytes), when('the two kept saves stand at the same minute'));
    const stuffed = write({ ...save, sections: [...save.sections.map((section) => (section.kind === CLOCK ? { ...section, bytes: otherClock } : section)), ...added] });

    const [full, bare] = [await game(file), await game(file)];
    check(full.send(`resume ${stuffed}`).ok && bare.send(`resume ${kept}`).ok, when('both saves open'));
    // An older save, opened and saved again with nothing played, comes out as it went in: a later
    // feature may add a section, or a value that is left out while it holds nothing, but it can't
    // change what an older save holds. (The PC game's frozen saves are held to the same.) A new file
    // layout rewrites the whole save, so this only holds while the page still writes layout 2.
    const resaved = read(bare.save());
    const older = { ...resaved, sections: resaved.sections.filter((one) => one.kind !== VAL || find(save, VAL)) };
    if (resaved.layout === save.layout) same(write(older), kept, when('a save with nothing extra in it is written back exactly as the page before this change wrote it'));
    agree(full, bare, added, when('just opened'));
    playOn(full);
    playOn(bare);
    const later = agree(full, bare, added, when('two days later'));
    check(later.count > save.count, when('the run was saved again'));

    // The save it wrote opens again, here and in a page that never saw the first one.
    const [again, bareAgain] = [await game(file), await game(file)];
    check(again.send(`resume ${full.save()}`).ok && bareAgain.send(`resume ${bare.save()}`).ok, when('the later saves open'));
    agree(again, bareAgain, added, when('opened again'));

    // A new run starts with nothing of the old one's.
    const fresh = `new 5 Tester${rules === 'Phone' ? ' phone' : ''}`;
    for (const one of [full, bare]) {
      check(one.send(fresh).ok && one.send('sleep').ok, when('a new run starts and is saved'));
      if (one.view.phase === 'summary') one.send('wake');
    }
    same(full.save(), bare.save(), when('a new run after it'));
    for (const section of added) check(!find(read(full.save()), section.kind, section.key), when(`a new run still holds section ${id(section)}`));

    // What it knows and can't read is still refused: a newer version of the PC game's day.
    const newer = write({ ...save, sections: [...save.sections, { ...pc[0], version: 99 }] });
    const refused = (await game(file)).send(`resume ${newer}`);
    check(!refused.ok && refused.why === 'NewerSave', when(`a newer version of a section the game knows is refused (${refused.why})`));

    // And so is a section that says "don't play past me": a kind from 1000 to 1999 that no game knows.
    // Just outside those numbers it is carried like any other.
    for (const [kind, opens] of [[999, true], [1000, false], [MUST_KNOW, false], [1999, false], [2000, true]]) {
      const reply = (await game(file)).send(`resume ${write({ ...save, sections: [...save.sections, { kind, key: '', version: 1, bytes: Buffer.from('nobody reads this', 'latin1') }] })}`);
      check(reply.ok === opens && (opens || reply.why === 'NewerSave'), when(`a save with an unknown section ${kind} ${opens ? 'opens' : 'is refused'} (${reply.why})`));
    }

    // The page carries a lot, not anything: a save stuffed with more than 256 KB it doesn't read
    // is refused whole, because kept it would fill the device and the run would stop being saved.
    for (const [kilobytes, opens] of [[200, true], [300, false]]) {
      const big = { kind: NOBODYS, key: 'Big', version: 1, bytes: Buffer.alloc(kilobytes * 1024, 7) };
      const one = await game(file);
      const reply = one.send(`resume ${write({ ...save, sections: [...save.sections, big] })}`);
      check(reply.ok === opens && (opens || reply.why === 'NewerSave'), when(`a save with ${kilobytes} KB this page doesn't read ${opens ? 'opens' : 'is refused'} (${reply.why})`));
      if (opens) check(find(read(one.save()), NOBODYS, 'Big').bytes.equals(big.bytes), when(`the ${kilobytes} KB came back as they went in`));
    }
    const crumbs = Array.from({ length: 20000 }, (_, index) => ({ kind: NOBODYS, key: `Crumb${index}`, version: 1, bytes: Buffer.alloc(0) }));
    const crumbed = (await game(file)).send(`resume ${write({ ...save, sections: [...save.sections, ...crumbs] })}`);
    check(!crumbed.ok && crumbed.why === 'NewerSave', when(`a save with 20,000 empty sections this page doesn't read is refused (${crumbed.why})`));
    checked += 1;
  }
}
console.log(`${checked} runs: the ${strangers(read(RUNS.Phone)).length} sections this page doesn't read came back byte for byte from every save, and stayed out of the view, the state and the session log.`);
