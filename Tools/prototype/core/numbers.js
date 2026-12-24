// The numbers a run can change: which ones, how far each may go, and what the game's tables
// look like with them changed.
//
// The list is the balance sweep's own, Tools/balance/levers.csv: the rows with "yes" under
// Slider. A number tried on the page and a number measured by the sweep are therefore the same
// cell of the same table. A change to a game rule also goes into the Phone row, the same rules at
// a phone's pace. No file in the project changes here: core.js puts the changed text into the copy
// of the tables that the page carries.

const LEVERS = 'Tools/balance/levers.csv';
const GAME_RULES = 'Data/Core/DT_GameRules.csv';

// The new runs' rules at a phone's pace (docs/browser/mobile-game.md, step 6). A lever names the rows at the
// PC game's pace; a game rule's number in this row can differ, such as the shorter day.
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

  // A slider's rows are the same number in each preset that has one, so it moves them together.
  function find(lines, { name, table, column }, row) {
    const at = cells(lines[0]).findIndex((cell) => cell.text === column);
    const line = lines.findIndex((text) => cells(text)[0].text === row);
    if (at < 0 || line < 0) throw new Error(`${LEVERS}, ${name}: ${table} has no ${column} for ${row}`);
    return { line, ...cells(lines[line])[at] };
  }

  const levers = readRows(read(LEVERS)).filter((lever) => lever.Slider === 'yes').map((lever) => {
    const place = { name: lever.Lever, table: lever.Table, rows: lever.Rows.split(';'), column: lever.Columns };
    if (lever.Change !== 'set' || /[;*]/.test(place.column) || place.rows.includes('*')) {
      throw new Error(`${LEVERS}, ${place.name}: a slider sets one column of one table, in rows it names`);
    }
    if (!tables.has(place.table)) tables.set(place.table, read(place.table));
    const lines = tables.get(place.table).split('\n');
    const [game, ...others] = place.rows.map((row) => Number(find(lines, place, row).text));
    if (others.some((other) => other !== game)) throw new Error(`${LEVERS}, ${place.name}: its rows don't hold the same number`);
    // A change to a game rule goes into the Phone row too, whose own number may differ.
    const rules = place.table === GAME_RULES;
    const phoneGame = rules ? Number(find(lines, place, PHONE_ROW).text) : game;
    const rows = rules ? [...place.rows, PHONE_ROW] : place.rows;
    const stops = [...new Set([...lever.Values.split(';').map(Number), game, phoneGame])].sort((a, b) => a - b);
    return { ...place, rows, title: lever.Name, means: lever.Means, format: lever.Format, stops, game, phoneGame };
  });

  // The sliders as a run at a phone's pace (true) or the PC game's (false) has them: "the game's" is its number.
  const slidersFor = (phone) => levers.map(({ game, phoneGame, ...lever }) => ({ ...lever, game: phone ? phoneGame : game }));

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

  // And of those, only where they differ from the game's at the run's pace.
  function clean(changes, phone = false) {
    const own = new Map(slidersFor(phone).map(({ name, game }) => [name, game]));
    return Object.fromEntries(Object.entries(bound(changes)).filter(([name, value]) => value !== own.get(name)));
  }

  return {
    sliders: slidersFor(false),
    slidersFor,
    clean,

    // Every table a slider reaches, as [path, text], with these changes in it and the game's own
    // numbers everywhere else.
    tables(changes) {
      return [...tables].map(([path, text]) => {
        const lines = text.split('\n');
        for (const slider of levers) {
          if (slider.table !== path || !(slider.name in changes)) continue;
          for (const row of slider.rows) {
            const { line, start, end } = find(lines, slider, row);
            lines[line] = lines[line].slice(0, start) + changes[slider.name] + lines[line].slice(end);
          }
        }
        return [path, lines.join('\n')];
      });
    },

    // A save has its run's changes behind it, after a dot: <save>.Rent=200,DayLength=20
    join(save, changes) {
      const pairs = Object.entries(changes).map(([name, value]) => `${name}=${value}`);
      return save && pairs.length ? `${save}.${pairs.join(',')}` : save;
    },
    // Which row the run plays by is in the save, and only the core can read it, so a change only
    // goes here if it is the game's own number at both paces.
    split(text) {
      const dot = text.indexOf('.');
      if (dot < 0) return { save: text, changes: {} };
      const pairs = text.slice(dot + 1).split(',').map((pair) => pair.match(/^(\w+)=(\d+(?:\.\d+)?)$/));
      // Something else behind the dot: leave it on, and the core refuses the whole of it.
      if (pairs.includes(null)) return { save: text, changes: {} };
      const changes = bound(Object.fromEntries(pairs.map(([, name, value]) => [name, Number(value)])));
      return { save: text.slice(0, dot), changes: { ...clean(changes), ...clean(changes, true) } };
    },
  };
}
