// The page's side of the core: the one file the screens import.
//
// It loads the compiled simulation, hands it lines of text, keeps the newest view in one
// piece, turns the story table's rows into finished sentences, and keeps the save and the
// session logs in this browser's own storage. Nothing here decides anything about the game,
// and nothing is ever sent anywhere. Tools/prototype/interface.md lists every call.

import { createNumbers } from './numbers.js';

const WEEKDAYS = ['Monday', 'Tuesday', 'Wednesday', 'Thursday', 'Friday', 'Saturday', 'Sunday'];
const MINUTES_PER_DAY = 1440;
const LOUD = 'Pruitt'; // MGMT writes in capitals, and so do the words filled into its texts
const KEY = 'felonious-prototype.';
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

function openStorage() {
  const memory = new Map();
  let real = null;
  try {
    real = globalThis.localStorage;
    real.setItem(`${KEY}try`, '1');
    real.removeItem(`${KEY}try`);
  } catch (error) {
    real = null;
  }
  return {
    lasts: real !== null && !forgetsWhenItQuits(),
    get(name) {
      return real && !memory.has(name) ? real.getItem(KEY + name) : (memory.get(name) ?? null);
    },
    set(name, value) {
      if (real) {
        try {
          real.setItem(KEY + name, value);
          memory.delete(name);
          return;
        } catch (error) {
          // Full: keep it for as long as the page is open.
        }
      }
      memory.set(name, value);
    },
    remove(name) {
      memory.delete(name);
      if (real) real.removeItem(KEY + name);
    },
    clear() {
      memory.clear();
      const names = real ? Array.from({ length: real.length }, (_, index) => real.key(index)) : [];
      for (const name of names) if (name.startsWith(KEY)) real.removeItem(name);
    },
  };
}

// ---- Words. The rules are in docs/translation.md, "Filling in the words".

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
  const sliders = numbers.sliders.map((slider) => ({ ...slider, text: NUMBER_WORDS[slider.format] }));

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

  // Changes the numbers in the page's own copy of the tables, and has the core read them.
  // The game that was going on is over.
  function playBy(changes) {
    for (const [path, text] of numbers.tables(changes)) module.FS.writeFile(`/${path}`, text);
    learn('tables');
    playing = changes;
  }

  let view = ask('view');
  let sitting = null; // { id, tester, started }, and { numbers } where the run changed some
  let writtenSaves = -1;
  let lastWrite = 0;

  // The core sends the parts of the view that changed; the page always gets the whole of it.
  function play(line) {
    const reply = ask(String(line).replace(/[\r\n\0]+/g, ' '));
    reply.changed = Object.keys(reply.view);
    view = { ...view, ...reply.view };
    reply.view = view;
    return reply;
  }

  function send(line) {
    const reply = play(line);
    keep(reply.changed.includes('phase'));
    return reply;
  }

  // ---- Keeping the game on this device

  const logIndex = () => JSON.parse(storage.get('logs') ?? '[]');

  // Writes the game exactly as it stands.
  function write() {
    if (!sitting) return;
    lastWrite = Date.now();
    writtenSaves = view.saves;
    if (view.phase === 'evicted') storage.remove('save'); // that run is over
    else storage.set('save', numbers.join(ask('save').save, playing));
    storage.set(`log.${sitting.id}`, ask('log').log);
    const others = logIndex().filter((entry) => entry.id !== sitting.id);
    const entries = [...others, { ...sitting, day: view.clock.day, realMinutes: Math.round(ask('truth').sittingMs / 6000) / 10 }];
    for (const old of entries.splice(0, Math.max(0, entries.length - LOGS_KEPT))) storage.remove(`log.${old.id}`);
    storage.set('logs', JSON.stringify(entries));
  }

  // While playing, only when the game has something new worth keeping, and not too often.
  function keep(now) {
    if (view.saves !== writtenSaves && (now || Date.now() - lastWrite >= WRITE_EVERY_MS)) write();
  }

  // A phone can close a page without warning, so the game is written on the way out.
  if (globalThis.addEventListener && globalThis.document) {
    globalThis.addEventListener('pagehide', write);
    globalThis.document.addEventListener('visibilitychange', () => { if (globalThis.document.hidden) write(); });
  }

  // Starts a sitting: a new run, or an older one that goes on, by the numbers it changed. Every
  // sitting has a log of its own, so an older one is never written over.
  function sit(line, changes, tester) {
    write();
    let reply = play(line);
    // It opens, so nothing is lost by letting go of the game before it.
    if (reply.ok && JSON.stringify(changes) !== JSON.stringify(playing)) {
      playBy(changes);
      reply = play(line);
    }
    if (reply.ok) {
      const taken = new Set(logIndex().map((entry) => entry.id));
      let id = Date.now().toString(36);
      while (taken.has(id)) id += 'b';
      sitting = { id, tester: tester ?? ask('truth').tester, started: new Date().toISOString() };
      if (Object.keys(playing).length > 0) sitting.numbers = playing;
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

  const numbersText = (changes) => sliders.filter(({ name }) => name in changes)
    .map(({ name, title, text, game }) => `${title}: ${text(changes[name])} (the game: ${text(game)})`).join('\n');

  return {
    engine,
    get rules() { return rules; }, // new ones once a run with other numbers starts
    storageLasts: storage.lasts,
    hasSave: () => storage.get('save') !== null,
    newGame({ seed, tester, numbers: changes } = {}) {
      const label = String(tester ?? '').replace(/[^A-Za-z0-9]/g, '').slice(0, 8) || 'P1';
      const number = Number.isSafeInteger(seed) && seed >= 0 && seed < 1e15 ? seed : Date.now() % 1000000;
      return sit(`new ${number} ${label}`, numbers.clean(changes), label);
    },
    resume() {
      write(); // Continue after quitting to the title goes on from there
      return open(storage.get('save') ?? '');
    },
    tick: (ms) => send(`tick ${Math.max(0, Math.round(ms))}`),
    send,
    view: () => view,
    text: (line) => sentence(line, packages),
    clockText,
    dayText(minute) {
      const day = Math.floor(minute / MINUTES_PER_DAY);
      return `${WEEKDAYS[(rules.startWeekday + day) % 7]} · Day ${day + 1}`;
    },
    moneyText,
    truth: () => ask('truth'),
    log: () => ask('log').log,
    logs() {
      write();
      return logIndex().map((entry) => ({ ...entry, text: storage.get(`log.${entry.id}`) ?? '' }));
    },
    // The same report Tools/replay-session.sh prints on a PC, made by the same program. Runs that
    // changed numbers are reported apart, under what they changed.
    async report(ids) {
      const chosen = this.logs().filter((entry) => (ids ?? [entry.id]).includes(entry.id) && entry.text)
        .map((entry, index) => ({ ...entry, file: `/${entry.tester}-${index + 1}.log` }));
      const alike = new Map();
      for (const entry of chosen) {
        const changes = numbersText(entry.numbers ?? {});
        alike.set(changes, [...(alike.get(changes) ?? []), entry]);
      }
      const parts = [];
      for (const [changes, entries] of alike) {
        const text = await replay([], entries);
        const heading = changes ? `Played by other numbers\n${changes}\n\n` : alike.size > 1 ? "Played by the game's own numbers\n\n" : '';
        parts.push(heading + text);
      }
      return parts.join('\n\n');
    },
    // One sitting's log, as Tools/replay-session.sh takes it on a PC. A log only plays the same by the
    // same tables, so a run that changed numbers has them above it: for the script, then in words.
    exportLog(id) {
      const { text = '', numbers: changes = {} } = this.logs().find((entry) => entry.id === id) ?? {};
      if (!text || Object.keys(changes).length === 0) return text;
      const given = Object.entries(changes).map(([name, value]) => `${name}=${value}`).join(' ');
      return `# numbers ${given}\n${numbersText(changes).replace(/^/gm, '# ')}\n${text}`;
    },
    // The same sitting step by step, for the page that walks through it (Tools/playtest/walk/walk.js).
    async steps(id) {
      const entry = this.logs().find((one) => one.id === id && one.text);
      return entry ? JSON.parse(await replay(['--steps'], [{ ...entry, text: this.exportLog(id), file: '/sitting.log' }])) : null;
    },
    // The game that is on, or before one is, the one Continue opens.
    exportSave() {
      const { save } = ask('save');
      return save ? numbers.join(save, playing) : storage.get('save') ?? '';
    },
    // A message app may have broken a long save into lines. None of it is part of the save.
    importSave: (text) => open(String(text).replace(/\s+/g, '')),

    // ---- Other numbers
    sliders, // { name, title, means, table, row, column, stops, game, text(value) }
    numbers: () => ({ ...playing }), // what this run changed, such as { Rent: 200 }
    savedNumbers: () => numbers.split(storage.get('save') ?? '').changes, // and the run Continue opens
    numbersText, // the same in words, one line each
    // Deletes the save and every log from this device. The game that is on isn't kept any more either.
    forget() {
      storage.clear();
      sitting = null;
    },
  };
}
