// Bedtime and the morning after (docs/browser/mobile-game.md, step 3): what tomorrow holds, and
// what the night did while nobody was looking.
//
// The night is the game's own and passes when you lie down, however long the game stays
// closed after that. Nothing here moves the clock. The page only remembers how the plant
// stood at bedtime, so that the morning can show the difference, and it never says more
// than eyes would: how tall, and whether it leafs or flowers. Whether it's thirsty or
// ready to cut stays the grower's to see.

import { drawnHeightPx } from './plant.js';
import { seedsLeft } from './words.js';

// The stages that get a moment when the plant grows into them. Ripe, overripe and dead are
// the grower's to read.
export const GROWN_INTO = ['Seedling', 'Vegetative', 'Flowering'];

const cm = (pot) => Math.round(pot.heightCm);

// Which morning this is. An evening belongs to one morning of one run.
const morningOf = ({ clock, jar, pot }) => [clock.minute, jar.cents, pot.stage, pot.size, pot.heightCm].join('|');

// Whether a day is just starting. A save made at bedtime opens here, with the end of the day
// already behind it. The very first morning isn't one: nobody slept before it.
export function isMorning({ view, rules }) {
  return Boolean(view.clock) && view.clock.day > 1 && view.clock.minute % 1440 === rules.wakeUpHour * 60;
}

// What to remember of the evening, from the view just before the night and the one after it.
// The browser keeps it beside the save, so it can be missing, old, or another run's.
export function eveningOf(before, after) {
  const { planted, stage, size, heightCm } = before.pot;
  return { key: morningOf(after), pot: { planted, stage, size, heightCm }, line: after.summary ? after.summary.plantLine : null, pollen: after.summary?.pollen || null };
}

// Whether what the browser kept is the evening before this morning.
const belongs = (evening, view) => Boolean(evening && evening.pot && Number.isFinite(evening.pot.heightCm)) && evening.key === morningOf(view);

// What the narrator said about the plant at the end of the day, for whoever has been away since.
export function eveningLine({ view, core }, evening) {
  const line = belongs(evening, view) ? evening.line : null;
  return line && typeof line.line === 'string' && line.values ? core.text(line) : '';
}

// What the card says when pollen reached a plant since the last one, and which plant, where there
// is more than one. `news` is the core's (view.summary.pollen), or what was kept of it.
export function pollenNews({ view, core }, news = view.summary?.pollen) {
  if (!news?.line) return null;
  const pots = news.pots.map((key) => key.slice(3));
  return { line: core.text(news.line), where: view.pots ? `Plant${pots.length > 1 ? 's' : ''} ${pots.join(' and ')}` : '' };
}

// The same for whoever has been away since the card: the game woke up without them.
export const eveningPollen = (ui, evening) => (belongs(evening, ui.view) && evening.pollen ? pollenNews(ui, evening.pollen) : null);

// What the plant did overnight: { from, grewCm, stage }, or null when there is nothing to
// show. `from` is its drawn height last night as a part of this morning's, and `stage` the
// stage it grew into, if it did.
export function overnight(evening, view) {
  const { pot } = view;
  if (!belongs(evening, view) || !evening.pot.planted || !pot.planted || pot.stage === 'Dead') return null;
  const was = evening.pot.stage === 'Seed' ? 0 : drawnHeightPx(evening.pot.heightCm);
  const is = pot.stage === 'Seed' ? 0 : drawnHeightPx(pot.heightCm);
  return {
    from: is > 0 ? Math.min(1, Math.max(0.02, was / is)) : 1,
    grewCm: Math.max(0, cm(pot) - cm(evening.pot)), // of the heights as they are written, so the sum is right
    stage: evening.pot.stage !== pot.stage && GROWN_INTO.includes(pot.stage) ? pot.stage : '',
  };
}

// How the plant stands, as anybody could see it from the closet door.
export function plantStands(pot, seeds = pot.seeds) {
  if (!pot.planted) return seeds === 0 ? 'No seeds left' : 'Nothing planted';
  if (pot.stage === 'Dead') return 'The pot needs clearing out';
  if (pot.stage === 'Seed') return 'A seed in the soil';
  const looks = { Seedling: 'A seedling', Vegetative: 'Growing leaves' }[pot.stage] || 'In flower';
  return `${looks}, ${cm(pot)} cm tall`;
}

// The night in one line.
export function overnightText(night, pot) {
  if (!night || (!night.grewCm && !night.stage)) return plantStands(pot);
  if (night.stage === 'Seedling') return 'It came up overnight';
  const grew = night.grewCm ? `It grew ${night.grewCm} cm` : '';
  if (night.stage === 'Flowering') return grew ? `${grew} and started to flower` : 'It started to flower';
  return grew ? `${grew} overnight` : plantStands(pot);
}

const short = (core, cents) => core.moneyText(cents).replace(/\.00$/, '');
const knocks = ({ core, rules }) => `From ${core.clockText(rules.visitFirstHour * 60)}`;

// The card at bedtime, as [name, words] rows. Nobody can be listed as coming: customers text
// and visit on the same day, so at bedtime the game itself doesn't know yet.
export function tomorrowRows(ui, evening) {
  const { view, core } = ui;
  const pot = belongs(evening, view) && view.pot.stage !== 'Dead' ? evening.pot : view.pot;
  const left = view.rent.cents - view.jar.cents;
  return [
    ['Plant', plantStands(pot, seedsLeft(view))],
    ['Knocks', knocks(ui)],
    ['Rent', left > 0 ? `${short(core, left)} still to make` : 'It is covered'],
  ];
}

function phoneText({ view, rules }) {
  const count = view.phone.unread;
  if (!count) return 'Nothing new';
  const from = view.phone.threads.filter((thread) => thread.unread > 0).map(({ contact }) => {
    const found = rules.contacts.find((c) => c.row === contact);
    return found ? found.contactName || found.displayName : contact;
  });
  const names = from.length > 2 ? `${from[0]} and ${from.length - 1} others` : from.join(' and ');
  return `${count} text${count === 1 ? '' : 's'} from ${names}`;
}

// The card in the morning, the same way.
export function morningRows(ui) {
  const { view, core } = ui;
  const days = view.rent.daysUntil;
  const due = days <= 0 ? 'today' : days === 1 ? 'tomorrow' : `in ${days} days`;
  const visits = ui.page?.visitDays ?? 0;
  return [
    [ui.page?.wasAway ? 'Waiting' : 'Phone', phoneText(ui)], // a longer label would squeeze every row on a small phone
    ['Knocks', knocks(ui)],
    ['Rent', `${short(core, view.rent.cents)} due ${due}`],
    ['In the jar', core.moneyText(view.jar.cents)],
    ...(visits > 1 ? [['Dropped in', `${visits} days`]] : []),
  ];
}
