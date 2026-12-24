// The page's side of the core: the one file the screens import.
//
// It loads the compiled simulation, hands it lines of text, keeps the newest view in one
// piece, turns the story table's rows into finished sentences, and keeps the save and the
// session logs in this browser's own storage. Nothing here decides anything about the game,
// and nothing is ever sent anywhere. Tools/prototype/interface.md lists every call.

import { createNumbers, PHONE_ROW } from './numbers.js';

const WEEKDAYS = ['Monday', 'Tuesday', 'Wednesday', 'Thursday', 'Friday', 'Saturday', 'Sunday'];
const MINUTES_PER_DAY = 1440;
const LOUD = 'Pruitt'; // MGMT writes in capitals, and so do the words filled into its texts
const KEY = 'felonious-prototype.';
// The sticker book's key. A later format takes a new one and merges this one in: older tabs keep writing `book`.
const BOOK = 'book';
const UNREAD = 'book.unread'; // an unreadable one, put aside
const LOGS_KEPT = 20;
const WRITE_EVERY_MS = 1000;

// ---- The compiled core

// WebAssembly first. Where a page isn't allowed to run it, the same C++ compiled to
// JavaScript gives the same answers, more slowly.
async function loadBuild(name, options, engine) {
  if (engine !== 'js') {
    try {
      const { default: create } = await import(`./${name}.mjs`);
      return { module: await create(options), engine: 'wasm' };
    } catch (error) {
      if (engine === 'wasm') throw error;
      console.warn('WebAssembly did not start, using the JavaScript build instead.', error);
    }
  }
  const { default: create } = await import(`./${name}-js.mjs`);
  return { module: await create(options), engine: 'js' };
}

// ---- This device's storage, or the page's own memory where there is none

// Safari, and every browser on an iPhone, forgets what a page inside another site's page has stored
// as soon as it quits: https://webkit.org/tracking-prevention, "Partitioned Third-Party Storage".
function forgetsWhenItQuits() {
  const { navigator, location } = globalThis;
  return /^Apple/.test(navigator?.vendor) && Array.from(location?.ancestorOrigins ?? []).some((origin) => origin !== location.origin);
}

// A browser's word for "no room left", as far as browsers agree on one.
const isFull = (error) => error?.name === 'QuotaExceededError' || error?.name === 'NS_ERROR_DOM_QUOTA_REACHED';

function openStorage() {
  const memory = new Map();
  let real = null;
  try {
    real = globalThis.localStorage;
    real.setItem(`${KEY}try`, '1');
    real.removeItem(`${KEY}try`);
  } catch (error) {
    if (!isFull(error)) real = null; // a full device still holds what it held, and can be read
  }
  const forgets = real === null || forgetsWhenItQuits();
  // Which tab's game this device is keeping. A tab says so when it starts or continues a run, and
  // one that finds another's word there stops writing, so an old copy never lands on a newer one.
  const holder = () => { try { return real?.getItem(`${KEY}owner`) ?? null; } catch (error) { return null; } };
  let mine = holder();
  const ours = () => holder() === mine;
  return {
    holder,
    ours,
    claim() {
      // What this page held back while another tab had the run is out of date by now.
      if (!ours()) { memory.delete('save'); memory.delete('logs'); }
      try {
        // Out of the way first, and always as long, so that on a full device the new word takes the old one's room.
        real?.removeItem(`${KEY}owner`);
        real?.setItem(`${KEY}owner`, `${Date.now()}${String(Math.floor(Math.random() * 1e9)).padStart(9, '0')}`);
      } catch (error) { /* a full device that never had one */ }
      mine = holder();
    },
    // Whether what is kept under this name outlasts the page. Not in a browser that forgets, and not
    // while it is only in the page's memory because the device's storage filled up.
    lasts: (name) => !forgets && !memory.has(name),
    // Whether the newest under this name is only in the page's memory, because the device refused it.
    waits: (name) => memory.has(name),
    // Whether that is for want of room, rather than a browser that keeps nothing at all.
    full: (name) => !forgets && memory.has(name),
    // What the device itself holds, which may be another tab's.
    held: (name) => (real ? real.getItem(KEY + name) : memory.get(name)) ?? null,
    get(name) {
      // What only this page holds is out of date once another tab has the run.
      return real && (!memory.has(name) || !ours()) ? real.getItem(KEY + name) : (memory.get(name) ?? null);
    },
    // False when the device is full: making room there is worth a try. Whatever else goes wrong,
    // room wouldn't help.
    set(name, value) {
      let full = false;
      if (real) {
        try {
          real.setItem(KEY + name, value);
          memory.delete(name);
          return true;
        } catch (error) {
          full = isFull(error); // either way, it is kept for as long as the page is open
        }
      }
      memory.set(name, value);
      return !full;
    },
    remove(name) {
      memory.delete(name);
      if (real) real.removeItem(KEY + name);
    },
    clear() {
      memory.clear();
      const names = real ? Array.from({ length: real.length }, (_, index) => real.key(index)) : [];
      for (const name of names) if (name.startsWith(KEY) || name.startsWith('crew/')) real.removeItem(name); // crew/: all the friends page keeps
    },
  };
}

// ---- Words. The rules are in docs/translation/README.md, "Filling in the words".

const money = new Intl.NumberFormat('en-US', { style: 'currency', currency: 'USD' });
const moneyText = (cents) => money.format(cents / 100);

function clockText(minute) {
  const ofDay = ((minute % MINUTES_PER_DAY) + MINUTES_PER_DAY) % MINUTES_PER_DAY;
  const hour = Math.floor(ofDay / 60);
  return `${hour % 12 || 12}:${String(ofDay % 60).padStart(2, '0')} ${hour < 12 ? 'AM' : 'PM'}`;
}

// A slider's number, by the Format its row in Tools/balance/levers.csv has.
const NUMBER_WORDS = {
  money: (value) => moneyText(Math.round(value * 100)).replace(/\.00$/, ''),
  hour: (value) => clockText(value * 60),
  minutes: (value) => `${value} minutes`,
  grams: (value) => `${value} g`,
  day: (value) => `day ${value}`,
  number: (value) => String(value),
};

function valueText(value, packages) {
  if ('cents' in value) return moneyText(value.cents);
  if ('minute' in value) return clockText(value.minute);
  if ('weekday' in value) return WEEKDAYS[value.weekday];
  if ('package' in value) return packages.get(value.package) ?? value.package;
  if ('grams' in value) return `${value.grams.toFixed(1)} g`;
  if ('number' in value) return String(value.number);
  return value.text;
}

// A filled-in value that starts a sentence gets a capital, unless some sentence in the line
// starts with a small letter, or the line's own words have no capitals at all (Kai's texts).
function takesCapital(line) {
  const ownWords = line.replace(/\{\w+\}/g, '');
  return !/(?:^|[.!?]\s+)[a-z]/.test(line) && ownWords !== ownWords.toLowerCase();
}

function sentence(line, packages) {
  const capital = takesCapital(line.line);
  const text = line.line.replace(/([.!?]\s+)?\{(\w+)\}/g, (whole, before, token, at) => {
    const value = line.values[token];
    if (value === undefined) return whole;
    const words = valueText(value, packages);
    const starts = capital && 'package' in value && (at === 0 || before !== undefined);
    return (before ?? '') + (starts ? words.charAt(0).toUpperCase() + words.slice(1) : words);
  });
  return line.speaker === LOUD ? text.toUpperCase() : text;
}

// ---- The core itself

export async function loadCore({ engine: wanted = '' } = {}) {
  const { module, engine } = await loadBuild('sim', {}, wanted);
  const ask = (line) => JSON.parse(module.ccall('proto_call', 'string', ['string'], [line]));

  const storage = openStorage();
  const numbers = createNumbers((path) => module.FS.readFile(`/${path}`, { encoding: 'utf8' }));
  // The sliders of each pace, with their words. A run at a phone's pace plays by the Phone row of
  // the game rules, whose day is shorter (docs/browser/mobile-game.md, step 6).
  const withWords = (phone) => numbers.slidersFor(phone).map((slider) => ({ ...slider, text: NUMBER_WORDS[slider.format] }));
  const sliders = [withWords(false), withWords(true)];
  const slidersFor = (phone) => sliders[phone ? 1 : 0];

  let rules = null;
  let packages = null;
  let playing = {}; // the numbers this run has changed, by their slider's name

  // What the core says the tables hold, asked for with "rules" or "tables".
  function learn(line) {
    const answer = ask(line);
    if (answer.problems) throw new Error(`The game's tables did not load: ${answer.problems.join('; ')}`);
    rules = answer;
    packages = new Map(rules.packages.map((size) => [size.row, size.displayName]));
  }
  learn('rules');

  let record = null; // friends: told every line the game is given, so another game can play them too

  // Changes the numbers in the page's own copy of the tables, and has the core read them.
  // The game that was going on is over.
  function playBy(changes) {
    record?.({ restart: changes });
    for (const [path, text] of numbers.tables(changes)) module.FS.writeFile(`/${path}`, text);
    learn('tables');
    view = ask('view'); // nothing of the old game's view stays
    playing = changes;
  }

  let view = ask('view');
  let sitting = null; // { id, tester, started }, and { numbers } where the run changed some
  let writtenSaves = -1;
  let lastWrite = -Infinity; // by performance.now(): the phone's clock can be set back mid-game
  let bookSeen; // the device's sticker book as this run last took it in, if it has
  let ownBook = ''; // this page's own at its last write, even if the device refused it

  // What just happened, numbered, the newest last: for a scene that shows it a little later than it was
  // said, such as the people at the door.
  const HEARD_KEPT = 40;
  const heard = [];

  // The core sends the parts of the view that changed; the page always gets the whole of it.
  function play(line) {
    const said = String(line).replace(/[\r\n\0]+/g, ' ');
    record?.(said);
    const reply = ask(said);
    reply.changed = Object.keys(reply.view ?? {});
    view = { ...view, ...reply.view };
    reply.view = view;
    for (const cue of reply.cues ?? []) heard.push({ ...cue, n: (heard.at(-1)?.n ?? 0) + 1 });
    heard.splice(0, heard.length - HEARD_KEPT);
    return reply;
  }

  function send(line) {
    const reply = play(line);
    keep(reply.changed.includes('phase'));
    return reply;
  }

  // ---- Keeping the game on this device

  // The list of sittings, as far as it can be read. A value that isn't one (another version's, a
  // tab left open, anything else that wrote there) is an empty list, never a page that won't open.
  function logIndex() {
    try {
      const list = JSON.parse(storage.get('logs') ?? '[]');
      return Array.isArray(list) ? list.filter((entry) => entry !== null && typeof entry === 'object' && typeof entry.id === 'string') : [];
    } catch (error) {
      return [];
    }
  }

  // Puts the device's sticker book into the run, unless it has had it already: a new run has none
  // of it, and another tab may have added to it. False if that book has to stay: a newer page's, or
  // an unreadable one there is no room to put aside.
  function keepBook(replies = [], verb = 'book', opened = '') {
    const stored = storage.held(BOOK);
    if (stored === bookSeen) return true;
    const add = (text) => {
      if (!text?.trim()) return 'None';
      const reply = play(`${verb} ${text}`);
      replies.push(reply);
      if (reply.ok) verb = 'book'; // only the first one's streak goes on
      return reply.why ?? 'BadSave'; // none if the core took it for a question
    };
    if (ownBook !== stored) add(ownBook);
    const why = add(stored);
    if (why) {
      // The device's save has a book too. With no other there, it may be from before the book: its
      // sales count then, but not a Sandbox run's. The run just opened from it holds its own already, and
      // gets its stickers at bedtime.
      const { save, changes } = numbers.split(storage.held('save') ?? '');
      if (save !== opened && (why !== 'None' || Object.keys(changes).length === 0)) add(ask(`book of ${save}`).book);
    }
    if (why === 'NewerSave') return false;
    if (why === 'BadSave') {
      storage.set(UNREAD, stored);
      if (storage.held(UNREAD) !== stored) return false;
    }
    bookSeen = stored;
    return true;
  }

  // Writes the game exactly as it stands.
  function write() {
    if (!sitting || !storage.ours()) return;
    lastWrite = performance.now();
    writtenSaves = view.saves;
    const others = logIndex().filter((entry) => entry.id !== sitting.id);
    for (const old of others.splice(0, Math.max(0, others.length + 1 - LOGS_KEPT))) storage.remove(`log.${old.id}`);
    // Where the device's storage is full, the run comes before the logs of older sittings: those
    // the device holds go, oldest first, until it fits.
    const put = (name, text) => {
      while (!storage.set(name, text())) {
        const oldest = others.findIndex((entry) => !storage.waits(`log.${entry.id}`));
        if (oldest < 0) break;
        storage.remove(`log.${others.splice(oldest, 1)[0].id}`);
      }
    };
    const bookIsOurs = keepBook(); // before the save is asked for, so it has the book too
    const save = view.phase === 'evicted' ? null : numbers.join(ask('save').save, playing);
    ownBook = ask('book').book; // the sticker book outlasts the run
    const log = ask('log').log;
    const mine = { ...sitting, day: view.clock.day, realMinutes: Math.round(ask('truth').sittingMs / 6000) / 10 };
    if (save === null) storage.remove('save'); // that run is over
    else put('save', () => save);
    put(`log.${sitting.id}`, () => log);
    put('logs', () => JSON.stringify([...others, mine])); // without the sittings whose logs just went
    // Last, so that on a full device it takes no room the run or the list needs. The save holds it too.
    if (bookIsOurs && ownBook) {
      put(BOOK, () => ownBook);
      if (storage.held(BOOK) === ownBook) bookSeen = ownBook;
    }
  }

  // While playing, only when the game has something new worth keeping, and not too often.
  function keep(now) {
    if (view.saves !== writtenSaves && (now || performance.now() - lastWrite >= WRITE_EVERY_MS)) write();
  }

  // A phone can close a page without warning, so the game is written on the way out.
  if (globalThis.addEventListener && globalThis.document) {
    globalThis.addEventListener('pagehide', write);
    globalThis.document.addEventListener('visibilitychange', () => { if (globalThis.document.hidden) write(); });
  }

  // Starts a sitting: a new run, or an older one that goes on, by the numbers it changed. Every
  // sitting has a log of its own, so an older one is never written over.
  function sit(line, changes, tester, breeding = false, pots = 1, lamps = 1) {
    write();
    let reply = play(line);
    // It opens, so nothing is lost by letting go of the game before it.
    // With friends following, every run starts from a fresh game, so theirs can start the same.
    if (reply.ok && (record || JSON.stringify(changes) !== JSON.stringify(playing))) {
      playBy(changes);
      reply = play(line);
    }
    if (reply.ok) {
      learn('rules'); // a save goes on by the rules it was started with, a new run by the newest
      // A Sandbox run earns no stickers. Every run gets the device's book, and a new one its streak.
      const extra = [];
      if (Object.keys(changes).length > 0 || breeding || pots > 1 || lamps > 1) extra.push(play('sandbox'));
      if (breeding) extra.push(play('breeding')); // loose seeds, to try breeding out (the Sandbox's)
      if (pots > 1) extra.push(play(`own Pot_11L ${pots - 1}`)); // until the shop sells them (the Sandbox's)
      if (lamps > 1) extra.push(play(`own Lamp_GC75 ${lamps - 1}`));
      bookSeen = undefined; // this run hasn't had it yet
      keepBook(extra, line.startsWith('new') ? 'book new' : 'book', line.slice('resume '.length));
      reply = { ...reply, view, changed: [...new Set([reply, ...extra].flatMap((one) => one.changed))] };
      const taken = new Set(logIndex().map((entry) => entry.id));
      let id = Date.now().toString(36);
      while (taken.has(id)) id += 'b';
      sitting = { id, tester: tester ?? ask('truth').tester, started: new Date().toISOString() };
      if (Object.keys(playing).length > 0) sitting.numbers = playing;
      if (rules.gameRules === PHONE_ROW) sitting.phone = true;
      storage.claim();
      write();
    }
    return reply;
  }

  function open(text) {
    const { save, changes } = numbers.split(text);
    return sit(`resume ${save}`, changes);
  }

  // ---- What the logs have to say

  // Runs the PC's replay program on the logs of these sittings, by the tables their run was
  // played by, and gives back what it printed. They have to share their numbers.
  async function replay(options, entries) {
    const lines = [];
    const print = (text) => lines.push(text);
    const { module: program } = await loadBuild('report', { noInitialRun: true, print, printErr: print }, wanted);
    for (const [path, text] of numbers.tables(entries[0].numbers ?? {})) program.FS.writeFile(`/${path}`, text);
    for (const { file, text } of entries) program.FS.writeFile(file, text);
    program.callMain([...options, ...entries.map(({ file }) => file)]);
    return lines.join('\n');
  }

  // phone: whether the run these numbers are for plays at a phone's pace. Left out, the run that is on.
  const numbersText = (changes, phone = rules.gameRules === PHONE_ROW) => slidersFor(phone).filter(({ name }) => name in changes)
    .map(({ name, title, text, game }) => `${title}: ${text(changes[name])} (the game: ${text(game)})`).join('\n');

  // For a friends game (web/friends). A window that only follows the host plays the host's
  // lines and writes nothing by itself; if it becomes the host, it starts keeping the run from there.
  const follow = {
    record: (listener) => { record = listener; },
    restart: (changes) => { sitting = null; writtenSaves = -1; playBy(changes); },
    line(text) {
      const reply = play(text);
      if (reply.ok && /^(new|resume) /.test(text)) learn('rules');
      return reply;
    },
    takeOver() {
      if (view.phase === 'title') return;
      sitting = { id: Date.now().toString(36), tester: ask('truth').tester, started: new Date().toISOString() };
      if (Object.keys(playing).length > 0) sitting.numbers = playing;
      storage.claim();
      write();
    },
    stopKeeping: () => { sitting = null; },
    savedText: () => storage.get('save') ?? '',
    // Keeps the run's save up to date on a device that follows. Only the save: the sticker book
    // and the logs are the host's to write, and asking for a save changes nothing in the game.
    keepSave() {
      if (sitting || view.phase === 'title' || !storage.ours() || view.saves === writtenSaves) return;
      writtenSaves = view.saves;
      if (view.phase === 'evicted') storage.remove('save');
      else storage.set('save', numbers.join(ask('save').save, playing));
    },
  };

  return {
    follow,
    engine,
    get rules() { return rules; }, // new ones once a run with other numbers starts
    get storageLasts() { return storage.lasts('save'); }, // false too once storage is too full for the run
    get storageFull() { return storage.full('save'); }, // the device keeps an older state than the page has
    get takenOver() { return Boolean(sitting) && !storage.ours(); }, // another tab has the run now
    get owner() { return storage.holder(); }, // whose word is on the device
    hasSave: () => storage.get('save') !== null,
    // phone: play at a phone's pace (Settings, Phone pace), by the Phone row of the game rules.
    newGame({ seed, tester, numbers: changes, phone = false, breeding = false, pots = 1, lamps = 1 } = {}) {
      const label = String(tester ?? '').replace(/[^A-Za-z0-9]/g, '').slice(0, 8) || 'P1';
      const number = Number.isSafeInteger(seed) && seed >= 0 && seed < 1e15 ? seed : Date.now() % 1000000;
      return sit(`new ${number} ${label}${phone ? ' phone' : ''}`, numbers.clean(changes, phone), label, breeding, pots, lamps);
    },
    resume() {
      write(); // Continue after quitting to the title goes on from there
      return open(storage.get('save') ?? '');
    },
    tick: (ms) => send(`tick ${Math.max(0, Math.round(ms))}`),
    send,
    view: () => view,
    heard,
    text: (line) => sentence(line, packages),
    clockText,
    dayText(minute) {
      const day = Math.floor(minute / MINUTES_PER_DAY);
      return `${WEEKDAYS[(rules.startWeekday + day) % 7]} · Day ${day + 1}`;
    },
    moneyText,
    truth: () => ask('truth'),
    log: () => ask('log').log,
    // The sittings there is a log of. One whose log never reached the device, because it was full, is left out.
    logs() {
      write();
      return logIndex().map((entry) => ({ ...entry, text: storage.get(`log.${entry.id}`) ?? '' })).filter((entry) => entry.text);
    },
    // The same report Tools/replay-session.sh prints on a PC, made by the same program. Runs that
    // changed numbers are reported apart, under what they changed.
    async report(ids) {
      const chosen = this.logs().filter((entry) => (ids ?? [entry.id]).includes(entry.id) && entry.text)
        .map((entry, index) => ({ ...entry, file: `/${entry.tester}-${index + 1}.log` }));
      const alike = new Map(); // what is said above each group of runs, and the runs
      for (const entry of chosen) {
        const words = numbersText(entry.numbers ?? {}, Boolean(entry.phone));
        const above = words ? `Played in the Sandbox${entry.phone ? ', at phone pace' : ''}\n${words}` : entry.phone ? 'Played at phone pace' : '';
        alike.set(above, [...(alike.get(above) ?? []), entry]);
      }
      const parts = [];
      for (const [above, entries] of alike) {
        const text = await replay([], entries);
        const heading = above || (alike.size > 1 ? "Played by the game's own numbers" : '');
        parts.push(heading ? `${heading}\n\n${text}` : text);
      }
      return parts.join('\n\n');
    },
    // One sitting's log, as Tools/replay-session.sh takes it on a PC. A log only plays the same by the
    // same tables, so a run that changed numbers has them above it: for the script, then in words.
    exportLog(id) {
      const { text = '', numbers: changes = {}, phone = false } = this.logs().find((entry) => entry.id === id) ?? {};
      if (!text || Object.keys(changes).length === 0) return text;
      const given = Object.entries(changes).map(([name, value]) => `${name}=${value}`).join(' ');
      const words = `${phone ? 'At phone pace\n' : ''}${numbersText(changes, phone)}`;
      return `# numbers ${given}\n${words.replace(/^/gm, '# ')}\n${text}`;
    },
    // The same sitting step by step, for the page that walks through it (Tools/playtest/walk/walk.js).
    async steps(id) {
      const entry = this.logs().find((one) => one.id === id && one.text);
      return entry ? JSON.parse(await replay(['--steps'], [{ ...entry, text: this.exportLog(id), file: '/sitting.log' }])) : null;
    },
    // The game that is on, or before one is, the one Continue opens.
    exportSave() {
      if (sitting && !storage.ours()) return storage.get('save') ?? ''; // another tab has the newer one
      const { save } = ask('save');
      return save ? numbers.join(save, playing) : storage.get('save') ?? '';
    },
    // A message app may have broken a long save into lines. None of it is part of the save.
    importSave: (text) => open(String(text).replace(/\s+/g, '')),

    // ---- Other numbers
    sliders: slidersFor(false), // { name, title, means, table, rows, column, stops, game, text(value) }, at the PC game's pace
    slidersFor, // the same for a run at a phone's pace (true) or the PC game's (false)
    phonePace: () => rules.gameRules === PHONE_ROW, // whether the run that is on plays at a phone's pace
    phoneRow: PHONE_ROW,
    numbers: () => ({ ...playing }), // what this run changed, such as { Rent: 200 }
    savedNumbers: () => numbers.split(storage.get('save') ?? '').changes, // and the run Continue opens
    numbersText, // the same in words, one line each
    // Deletes the save and every log from this device. The game that is on isn't kept any more either.
    forget() {
      storage.clear();
      sitting = null;
      ownBook = '';
    },
  };
}
