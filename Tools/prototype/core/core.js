// The page's side of the core: the one file the screens import.
//
// It loads the compiled simulation, hands it lines of text, keeps the newest view in one
// piece, turns the story table's rows into finished sentences, and keeps the save and the
// session logs in this browser's own storage. Nothing here decides anything about the game,
// and nothing is ever sent anywhere. Tools/prototype/interface.md lists every call.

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
    lasts: real !== null,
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

  const rules = ask('rules');
  if (rules.problems) {
    throw new Error(`The game's tables did not load: ${rules.problems.join('; ')}`);
  }
  const packages = new Map(rules.packages.map((size) => [size.row, size.displayName]));
  const storage = openStorage();

  let view = ask('view');
  let sitting = null; // { id, tester, started }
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
    else storage.set('save', ask('save').save);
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

  // Every sitting has a log of its own, so an older one is never written over.
  function sit(line, tester) {
    write();
    const reply = play(line);
    if (reply.ok) {
      const taken = new Set(logIndex().map((entry) => entry.id));
      let id = Date.now().toString(36);
      while (taken.has(id)) id += 'b';
      sitting = { id, tester: tester ?? ask('truth').tester, started: new Date().toISOString() };
      write();
    }
    return reply;
  }

  return {
    engine,
    rules,
    storageLasts: storage.lasts,
    hasSave: () => storage.get('save') !== null,
    newGame({ seed, tester } = {}) {
      const label = String(tester ?? '').replace(/[^A-Za-z0-9]/g, '').slice(0, 8) || 'P1';
      const number = Number.isSafeInteger(seed) && seed >= 0 && seed < 1e15 ? seed : Date.now() % 1000000;
      return sit(`new ${number} ${label}`, label);
    },
    resume() {
      write(); // Continue after quitting to the title goes on from there
      return sit(`resume ${storage.get('save') ?? ''}`);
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
    // The same report Tools/replay-session.sh prints on a PC, made by the same program.
    async report(ids) {
      const chosen = this.logs().filter((entry) => (ids ?? [entry.id]).includes(entry.id) && entry.text);
      if (chosen.length === 0) return '';
      const lines = [];
      const print = (text) => lines.push(text);
      const { module: replay } = await loadBuild('report', { noInitialRun: true, print, printErr: print }, wanted);
      const files = chosen.map((entry, index) => {
        const name = `/${entry.tester}-${index + 1}.log`;
        replay.FS.writeFile(name, entry.text);
        return name;
      });
      replay.callMain(files);
      return lines.join('\n');
    },
    exportSave: () => ask('save').save,
    importSave: (text) => sit(`resume ${String(text).trim()}`),
    forget() {
      for (const entry of logIndex()) storage.remove(`log.${entry.id}`);
      storage.remove('logs');
      storage.remove('save');
      sitting = null;
    },
  };
}
