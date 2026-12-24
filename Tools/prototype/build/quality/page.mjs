// Reads and updates the quality page, docs/browser/mobile-quality.md. The page itself is the record of the
// last score: each line's "Today" cell starts with its verdict, and "since last time" means since that.

export const PARTS = ['looks', 'menus', 'week', 'moves', 'saves', 'speed']; // the files in this folder that measure

// Why none of them judges a line. Everything else on the page has a measure.
export const BY_EYE = {
  A1: 'whether the light looks right takes eyes', A2: 'whether a thing stands on something takes eyes', A3: 'depth takes eyes',
  A4: 'whether a screen shows the game\'s world takes eyes', A5: 'whether the plant is true to the books takes eyes', A6: 'whether you\'d know somebody again takes eyes',
  A8: 'whether two rooms share one look takes eyes', M7: 'weight is a feeling: it takes eyes', M8: 'whether you see the day pass takes eyes',
  U6: 'whether a menu belongs to the game\'s world takes eyes', F2: 'whether a new player understands takes a new player', P4: 'whether a moment feels big takes a person',
  L5: 'takes a real old phone', V2: 'takes a real iPhone', X2: 'whether a state still reads in black and white takes eyes', R8: 'takes somebody reading every line',
};

const VERDICTS = ['Pass', 'Fail', 'Not measured'];
const ROW = /^\| ([A-Z]\d) \| (.*?) \| \*\*(Pass|Fail|Not measured)\b(.*) \|$/;

// Every line of the checklist, in the page's order: { id, area, bar, verdict, today }. `bar` is its
// name in the "Passes when" cell.
export function readLines(page) {
  const lines = [];
  let area = '';
  for (const text of page.split('\n')) {
    if (text.startsWith('#')) area = text.replace(/^#+ /, '');
    const row = text.match(ROW);
    if (!row) continue;
    const [, id, bar, verdict, rest] = row;
    if (lines.some((line) => line.id === id)) throw new Error(`Line ${id} is on the page twice.`);
    lines.push({ id, area, bar: bar.match(/\*\*(.+?)\*\*/)?.[1].replace(/[.,:]$/, '') ?? bar, verdict, today: `**${verdict}${rest}` });
  }
  return lines;
}

export const count = (lines) => Object.fromEntries(VERDICTS.map((verdict) => [verdict, lines.filter((line) => line.verdict === verdict).length]));

// What a measure found, as a verdict. Null means it can't tell, and then the page keeps its own.
export const verdictOf = (found) => (found?.pass === true ? 'Pass' : found?.pass === false ? 'Fail' : null);

// The lines whose verdict isn't what the page says: [{ id, bar, from, to, said }].
export function changes(lines, found) {
  return lines.flatMap((line) => {
    const to = verdictOf(found[line.id]);
    return to && to !== line.verdict ? [{ id: line.id, bar: line.bar, from: line.verdict, to, said: found[line.id].said }] : [];
  });
}

// The page with what was found written in: the "Today" cells of the lines that were measured, both
// tables' counts, and the line that says which build it was. A line nobody could measure stays as it is.
// `run` tells that last line: { full } for a run of every line, { again } for one of a few lines after it.
export function writePage(page, found, run) {
  const cell = (text) => String(text).replace(/\s+/g, ' ').replaceAll('|', '/').trim();
  let text = page.split('\n').map((line) => {
    const row = line.match(ROW);
    const verdict = row && verdictOf(found[row[1]]);
    return verdict ? `| ${row[1]} | ${row[2]} | **${verdict}.** ${cell(found[row[1]].said)} |` : line;
  }).join('\n');
  const lines = readLines(text), all = count(lines);
  const swap = (pattern, by, what) => {
    if (!pattern.test(text)) throw new Error(`The quality page has no ${what} any more, so it can't be updated.`);
    text = text.replace(pattern, by);
  };
  const counts = (list) => { const n = count(list); return `${list.length} | ${n.Pass} | ${n.Fail} | ${n['Not measured'] || ''} |`.replace('|  |', '| |'); };
  for (const area of new Set(lines.map((line) => line.area))) {
    const name = area.replace(/[()]/g, '\\$&');
    swap(new RegExp(`^(\\| \\[${name}\\]\\([^)]*\\) \\| )\\d+ \\| \\d* ?\\| \\d* ?\\| \\d* ?\\|`, 'm'), (_, start) => start + counts(lines.filter((line) => line.area === area)), `row for ${area} in its score`);
  }
  swap(/^\| \*\*All\*\* \|.*$/m, `| **All** | **${lines.length}** | **${all.Pass}** | **${all.Fail}** | **${all['Not measured']}** | |`, '"All" row');
  swap(/Today's score: \*\*\d+ pass\*\*/, `Today's score: **${all.Pass} pass**`, 'score at its top');
  swap(/\d+ lines fail, and \d+ were never measured/, `${all.Fail} lines fail, and ${all['Not measured']} were never measured`, 'count of failing lines at its top');
  swap(/^(- \*\*Last measured by the command:\*\* )(.*)$/m, (_, start, was) => start + cell(run.full ?? `${was.split(' Since then: ')[0]} Since then: ${run.again}`), '"Last measured by the command" line');
  return text;
}
