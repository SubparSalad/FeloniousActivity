// The numbers a run can change: which ones, how far each may go, and what the game's tables
// look like with them changed.
//
// The list is the balance sweep's own, Tools/balance/levers.csv: the rows with "yes" under
// Slider. A number tried on the page and a number measured by the sweep are therefore the same
// cell of the same table (at phone pace, the same column of the Phone row). No file in the project
// changes here: core.js puts the changed text into the copy of the tables that the page carries.

const LEVERS = 'Tools/balance/levers.csv';
const GAME_RULES = 'Data/Core/DT_GameRules.csv';

// The two rows of the game rules this page plays by: the PC game's, and the same week at a
// phone's pace (docs/mobile-game.md, step 6). A lever names the PC game's row. A run at a phone's
// pace has the number changed in its own row instead.
export const PC_ROW = 'VersionOne';
export const PHONE_ROW = 'Phone';

// The cells of one line and where each stands in it, read the way the simulation reads them:
// commas between cells, and quotes around a cell with commas of its own.
function cells(line) {
  const found = [];
  let start = 0;
  let quoted = false;
  for (let at = 0; at <= line.length; at += 1) {
    if (line[at] === '"') quoted = !quoted;
    if (at < line.length && (line[at] !== ',' || quoted)) continue;
    const text = line.slice(start, at).trim().replace(/^"(.*)"$/, '$1').replace(/""/g, '"');
    found.push({ start, end: at, text });
    start = at + 1;
  }
  return found;
}

// A table's rows, each with its cells by their column's name.
function readRows(text) {
  const [header, ...lines] = text.split('\n').filter((line) => line.trim() !== '').map(cells);
  return lines.map((line) => Object.fromEntries(header.map(({ text: name }, index) => [name, line[index]?.text ?? ''])));
}

// read gives a table's text by its path in the project.
export function createNumbers(read) {
  const tables = new Map(); // the text of each table a slider reaches, as the game has it

  function find(lines, { name, table, row, column }) {
    const at = cells(lines[0]).findIndex((cell) => cell.text === column);
    const line = lines.findIndex((text) => cells(text)[0].text === row);
    if (at < 0 || line < 0) throw new Error(`${LEVERS}, ${name}: ${table} has no ${column} for ${row}`);
    return { line, ...cells(lines[line])[at] };
  }

  // The row a lever's number is in for a run that plays by this row of the game rules.
  const rowFor = ({ table, row }, run) => (table === GAME_RULES && row === PC_ROW ? run : row);

  const levers = readRows(read(LEVERS)).filter((lever) => lever.Slider === 'yes').map((lever) => {
    const place = { name: lever.Lever, table: lever.Table, row: lever.Rows, column: lever.Columns };
    if (lever.Change !== 'set' || /[;*]/.test(place.row + place.column)) {
      throw new Error(`${LEVERS}, ${place.name}: a slider sets one cell of one table`);
    }
    if (!tables.has(place.table)) tables.set(place.table, read(place.table));
    const lines = tables.get(place.table).split('\n');
    // The game's own number in each of the rows. The stops are the same for both.
    const games = new Map([PC_ROW, PHONE_ROW].map((run) => [run, Number(find(lines, { ...place, row: rowFor(place, run) }).text)]));
    const stops = [...new Set([...lever.Values.split(';').map(Number), ...games.values()])].sort((a, b) => a - b);
    return { ...place, title: lever.Name, means: lever.Means, format: lever.Format, stops, games };
  });

  // The sliders as a run by this row has them: "the game's" is that row's number.
  const slidersFor = (run) => levers.map(({ games, ...lever }) => ({ ...lever, row: rowFor(lever, run), game: games.get(run) }));

  // Only numbers that have a slider, inside its ends.
  function bound(changes = {}) {
    const kept = {};
    for (const { name, format, stops } of levers) {
      if (!Number.isFinite(changes[name])) continue;
      const inside = Math.min(stops.at(-1), Math.max(stops[0], changes[name]));
      kept[name] = format === 'hour' ? Math.round(inside) : inside; // that column holds whole hours
    }
    return kept;
  }

  // And of those, only where they differ from the game's in the row the run plays by.
  function clean(changes, run = PC_ROW) {
    const own = new Map(slidersFor(run).map(({ name, game }) => [name, game]));
    return Object.fromEntries(Object.entries(bound(changes)).filter(([name, value]) => value !== own.get(name)));
  }

  return {
    sliders: slidersFor(PC_ROW),
    slidersFor,
    clean,

    // Every table a slider reaches, as [path, text], with these changes in it and the game's own
    // numbers everywhere else. A change to the game rules goes into each row named: the run's.
    tables(changes, ...runs) {
      const places = (runs.length ? runs : [PC_ROW]).flatMap(slidersFor);
      return [...tables].map(([path, text]) => {
        const lines = text.split('\n');
        for (const slider of places) {
          if (slider.table !== path || !(slider.name in changes)) continue;
          const { line, start, end } = find(lines, slider);
          lines[line] = lines[line].slice(0, start) + changes[slider.name] + lines[line].slice(end);
        }
        return [path, lines.join('\n')];
      });
    },

    // A save has its run's changes behind it, after a dot: <save>.Rent=200,DayLength=20
    join(save, changes) {
      const pairs = Object.entries(changes).map(([name, value]) => `${name}=${value}`);
      return save && pairs.length ? `${save}.${pairs.join(',')}` : save;
    },
    // The changes aren't compared with the game's own here: which row those are in is in the
    // save, and only the core can read it.
    split(text) {
      const dot = text.indexOf('.');
      if (dot < 0) return { save: text, changes: {} };
      const pairs = text.slice(dot + 1).split(',').map((pair) => pair.match(/^(\w+)=(\d+(?:\.\d+)?)$/));
      // Something else behind the dot: leave it on, and the core refuses the whole of it.
      if (pairs.includes(null)) return { save: text, changes: {} };
      return { save: text.slice(0, dot), changes: bound(Object.fromEntries(pairs.map(([, name, value]) => [name, Number(value)]))) };
    },
  };
}
