// The quality lines about menus, help, calm mode, one-finger play, screen readers and rough edges:
// U7, U8, F1, F5, P5, X3, X5, X6, X7, R1 and R2 (docs/browser/mobile-quality.md).
//
// U7, U8, X6, R1 and R2 share one tour of every screen a player can reach. The others have their own phone.

import { newRun, playUntil, goTo, atTheDoor } from './stages.mjs';

const PLACES = ['door', 'table', 'closet', 'bed'];
const NOTCH = { top: 59, bottom: 34 };  // the pretended safe edges, as on a recent iPhone
const WEEK = 7;                         // P5: how many days the goal strip is watched
const WHILE_WORKING = ['phone', 'station']; // cards used while the clock runs
const LASTS_MS = 20;                    // X3: anything over about one frame has "a lasting time"
const REACH_PX = 44;                    // U7: this much of a control under the middle is within a thumb's reach
// U7: what a day of play presses over and over, so it has to be under the middle of the screen
const OFTEN = ['#spotstrip button', '#handbar button', '.hot[data-thing="pot"]', '.hot[data-thing="phone"]', '.hot[data-thing="scale"]', '.hot[data-thing="door"]',
  '.hot[data-thing="gap"]', '.hot[data-thing="mattress"]', '[data-act="wake"]', '[data-act="down"]', '.station-foot [data-act]', '[data-act="snip"]'];
const CLOSING = '^(done|back$|stop|resume|close|put (the|it)|step away|get up|wake up|keep|cancel|quit|save and quit|start over|play here)'; // words of a button that may close a card
const LAST_TRY = /quit|start over/i;   // pressed only if nothing gentler closes it: these throw the screen's run away
const TESTER = [/gr[ae]y ?box\w*/i, /prototype/i, /[\w/-]+\.(log|md|csv|mjs|json)\b/i, /simulated player/i, /playtest report/i]; // R1
const ONLY_EMPTY = /^(no|nothing)\b[^.!?]*[.!?]?$/i; // R2: one sentence that only says it is empty

const short = (list, n = 3) => list.slice(0, n).join(', ') + (list.length > n ? ` and ${list.length - n} more` : '');
const unique = (list) => [...new Set(list)];
const clip = (text) => (text.length <= 260 ? text : `${text.slice(0, 257)}...`).replaceAll('|', '/').replaceAll('\n', ' ');
const answer = (pass, said) => ({ pass, said: clip(said) });

// ---- In the page

// The words a player can read on the page now, scrolled-to ones too.
const WORDS = () => {
  const out = [];
  const walk = document.createTreeWalker(document.body, NodeFilter.SHOW_TEXT);
  for (let node = walk.nextNode(); node; node = walk.nextNode()) {
    const e = node.parentElement;
    if (!node.textContent.trim() || e.closest('script, style, [hidden]') || !e.getClientRects().length || getComputedStyle(e).visibility === 'hidden') continue;
    out.push(node.textContent.trim().replace(/\s+/g, ' '));
  }
  return out;
};

// Words and controls that are painted inside the top or bottom safe edge: at rest, and scrolled to the end.
const UNDER = ({ top, bottom }) => {
  const style = document.head.appendChild(Object.assign(document.createElement('style'), { textContent: '* { pointer-events: auto !important } #fade { display: none !important }' }));
  const scrollers = [...document.querySelectorAll('*')].filter((e) => e.scrollHeight > e.clientHeight + 4 && /auto|scroll/.test(getComputedStyle(e).overflowY));
  const found = new Set();
  const shows = (e, x, y) => {
    for (const hit of document.elementsFromPoint(x, y)) {
      if (e.contains(hit)) return true;
      const paint = getComputedStyle(hit).backgroundColor.match(/[\d.]+/g);
      if (hit instanceof SVGGeometryElement || (paint && (paint.length < 4 || Number(paint[3]) > 0.5))) return false; // covered
    }
    return false;
  };
  const check = (e, r, name, atRest) => {
    for (const [from, to, edge] of [[0, top, 'top'], [innerHeight - bottom, innerHeight, 'bottom']]) {
      const y0 = Math.max(r.top, from), y1 = Math.min(r.bottom, to);
      if (y1 - y0 <= 2 || r.width < 2) continue;
      // What can still be scrolled clear of the home bar isn't stuck under it.
      if (atRest && edge === 'bottom' && scrollers.some((s) => s.contains(e) && s.scrollTop + s.clientHeight < s.scrollHeight - 4)) continue;
      let seen = 1;
      for (let at = e; at; at = at.parentElement) seen *= Number(getComputedStyle(at).opacity);
      if (seen > 0.05 && shows(e, Math.min(innerWidth - 1, Math.max(0, r.left + r.width / 2)), (y0 + y1) / 2)) found.add(`${edge}: ${name}`);
    }
  };
  for (const atRest of [true, false]) {
    for (const s of scrollers) s.scrollTop = atRest ? 0 : s.scrollHeight;
    const walk = document.createTreeWalker(document.body, NodeFilter.SHOW_TEXT);
    for (let node = walk.nextNode(); node; node = walk.nextNode()) {
      const text = node.textContent.trim();
      if (!text || node.parentElement.closest('[hidden], style, script')) continue;
      const range = document.createRange();
      range.selectNodeContents(node);
      for (const r of range.getClientRects()) check(node.parentElement, r, text.slice(0, 24), atRest);
    }
    for (const e of document.querySelectorAll('button, input, select, textarea')) {
      if (!e.closest('[hidden], [inert]')) check(e, e.getBoundingClientRect(), (e.getAttribute('aria-label') || e.textContent.trim() || e.tagName).slice(0, 24), atRest);
    }
  }
  for (const s of scrollers) s.scrollTop = 0;
  style.remove();
  return [...found];
};

// Buttons that can be pressed now in the lower half and are worded like a way out.
const WAYS_OUT = (words) => [...document.querySelectorAll('button')].map((b) => {
  const r = b.getBoundingClientRect(), x = r.x + r.width / 2, y = r.y + r.height / 2;
  const name = (b.getAttribute('aria-label') || b.textContent).trim();
  return !b.disabled && new RegExp(words, 'i').test(name) && y > innerHeight / 2 && y < innerHeight && b.contains(document.elementFromPoint(x, y)) ? { x, y, name } : null;
}).filter(Boolean);

// The controls of a day that a thumb can't reach: not even a fingertip of them is in the lower half.
const HIGH = (selectors, reach) => selectors.flatMap((s) => [...document.querySelectorAll(s)].filter((e) => {
  if (e.closest('[hidden], [inert]')) return false;
  const r = (e.querySelector('rect.hit') || e).getBoundingClientRect(), x = r.x + r.width / 2;
  return r.width && x > 0 && x < innerWidth && r.bottom - Math.max(r.top, innerHeight / 2) < Math.min(reach, r.height / 2);
}).map((e) => e.getAttribute('aria-label') || e.textContent.trim()));

// ---- One tour of every screen

// Controls with no name in Chrome's accessibility tree, and room things that aren't in it.
async function reachable(phone) {
  const { nodes } = await phone.send('Accessibility.getFullAXTree', {});
  const kinds = ['button', 'link', 'textbox', 'slider', 'checkbox', 'switch', 'combobox'];
  const controls = nodes.filter((n) => !n.ignored && kinds.includes(n.role?.value));
  const nameless = controls.filter((n) => !String(n.name?.value ?? '').trim()).map((n) => `a ${n.role.value}`);
  const names = new Set(controls.map((n) => n.name?.value));
  const things = await phone.run(() => [...document.querySelectorAll('#spots [data-thing].hot')].filter((e) => !e.closest('[inert]')).map((e) => e.getAttribute('aria-label')));
  return { nameless, lost: things.filter((label) => !names.has(label)), controls: controls.length, things };
}

const tours = new WeakMap();
const tourOf = (lab) => tours.get(lab) ?? tours.set(lab, tour(lab)).get(lab);

// A phone and the ways to look round with it.
async function walker(lab) {
  const phone = await lab.phone();
  const seen = [], missed = [];
  const pressable = (selector) => phone.tap(selector).then(() => phone.wait(350));
  const game = (what, ...args) => phone.run((what, args) => { fa.game[what](...args); }, what, args).then(() => phone.wait(350));

  // Looks at the screen that is up. `back` lists what fa.open may be once it has closed (null: it can't be closed),
  // and `gone` is what must have left the page.
  async function look(name, back = null, gone = '') {
    const lists = await phone.run(() => ({ texts: document.querySelector('.phone-page')?.innerText.trim(), orders: document.querySelector('.orders')?.innerText.trim() }));
    const got = { name, ...lists, words: await phone.run(WORDS), high: await phone.run(HIGH, OFTEN, REACH_PX), ax: await reachable(phone), under: null, closes: null };
    try {
      await phone.send('Emulation.setSafeAreaInsetsOverride', { insets: { ...NOTCH, topMax: NOTCH.top, bottomMax: NOTCH.bottom } });
      await phone.wait(100);
      got.under = await phone.run(UNDER, NOTCH);
      await phone.send('Emulation.setSafeAreaInsetsOverride', { insets: { top: 0, bottom: 0, topMax: 0, bottomMax: 0 } });
      await phone.wait(100);
    } catch (error) {
      if (!/Chrome refused/.test(error.message)) throw error;
    }
    seen.push(got);
    if (!back) return got;
    got.closes = false;
    const ways = (await phone.run(WAYS_OUT, CLOSING)).sort((a, b) => LAST_TRY.test(a.name) - LAST_TRY.test(b.name));
    for (const way of ways) {
      await phone.tap(way);
      await phone.wait(450);
      if (await phone.run((back, gone) => back.includes(fa.open) && !(gone && document.querySelector(gone)), back, gone)) { got.closes = true; break; }
    }
    return got;
  }
  // A step that can't be reached is written down, and the rest of the tour goes on.
  const visit = async (name, act) => { try { await act(); } catch (error) { missed.push(`${name} (${error.message.split('\n')[0].slice(0, 60)})`); } };
  const card = (name, open, back, gone) => visit(name, async () => { await open(); await look(name, back, gone); });
  const fromRoom = (name, open, back = ['']) => card(name, async () => { await game('close'); await open(); }, back);
  const tabs = async (from) => {
    for (const tab of ['Controls', 'Sound', 'Captions', 'About']) {
      await card(`${from} ${tab}`, async () => {
        await game('close');
        if (from === 'pause') await game('open', 'pause');
        await game('open', 'settings');
        await pressable(`[data-act="tab"][data-value="${tab}"]`);
      }, [from === 'pause' ? 'pause' : 'title']);
    }
  };
  // The testers' report is looked at only where a button leads to it: a player can't reach it otherwise.
  const offered = () => phone.run(() => Boolean(document.querySelector('#full [data-act="playtest"]')));
  return { phone, seen, missed, pressable, game, look, visit, card, fromRoom, tabs, offered };
}

// The title and the menus, before there is a run and after.
async function menusWalk(lab) {
  const w = await walker(lab);
  const { phone, pressable, game, look, visit, card, fromRoom, tabs, offered } = w;
  await card('title', async () => {}, null);
  await card('sandbox', () => pressable('[data-act="sliders"]'), ['title']);
  await tabs('settings');
  await card('delete question', async () => { await game('open', 'settings'); await pressable('[data-act="tab"][data-value="About"]'); await pressable('[data-act="ask"]'); }, ['settings'], '.ask');
  await visit('new run', async () => { await game('quit'); await newRun(phone); });
  await fromRoom('pause', () => game('open', 'pause'));
  await fromRoom('pause book', async () => { await game('open', 'pause'); await game('open', 'book'); }, ['pause']);
  await visit('pause playtest', async () => {
    await game('close');
    await game('open', 'pause');
    if (await offered()) await card('pause playtest', async () => { await pressable('#full [data-act="playtest"]'); await phone.wait(800); }, ['pause']);
  });
  await tabs('pause');
  await visit('title with a run', async () => {
    await game('close');
    await game('quit');
    await look('title with a run');
    await card('start-over question', () => pressable('[data-act="new"]'), ['title'], '.ask');
    if (await offered()) {
      const report = () => phone.until(() => !document.querySelector('[data-at="report"]').textContent.startsWith('Working'), 20000);
      await card('playtest report', async () => { await pressable('#full [data-act="playtest"]'); await report(); }, ['title']);
      await card('step through', async () => { await game('open', 'playtest'); await report(); await pressable('[data-act="walk"]'); await phone.until(() => Boolean(document.querySelector('.walk-head')), 20000); }, ['playtest'], '.walk-head');
      await game('close');
      await game('quit');
    }
    await card('sandbox question', async () => { await game('open', 'sliders'); await pressable('[data-act="start"]'); }, ['sliders'], '.ask');
  });
  await phone.close();
  return w;
}

// The room and what comes up over it, through the days of a run.
async function runWalk(lab) {
  const w = await walker(lab);
  const { phone, pressable, game, visit, card, fromRoom } = w;
  await visit('rooms', async () => {
    await newRun(phone);
    await phone.run(() => fa.game.openCloset());
    for (const place of PLACES) await card(`${place} room`, () => goTo(phone, place), null);
  });
  await fromRoom('note', () => game('open', 'note'));
  await fromRoom('phone home', () => game('open', 'phone'));
  await fromRoom('phone texts', async () => { await game('open', 'phone'); await pressable('[data-act="texts"]'); });
  await fromRoom('phone price', async () => { await game('open', 'phone'); await pressable('[data-act="price"]'); });
  await fromRoom('sticker book', () => game('open', 'book'));
  await visit('a text', async () => {
    await playUntil(phone, 'text');
    await card('table with a text', () => goTo(phone, 'table'), null);
    await fromRoom('text thread', () => game('open', 'phone'));
  });
  await visit('the scale', async () => {
    await playUntil(phone, 'accepted');
    await fromRoom('scale', () => game('open', 'station'));
  });
  await visit('a knock', async () => {
    await playUntil(phone, 'knock');
    await card('knock at the door', () => goTo(phone, 'door'), null);
    await playUntil(phone, 'caller');
    await card('caller', () => goTo(phone, 'door'), null);
  });
  await visit('trimming', async () => {
    await playUntil(phone, 'trim');
    await card('trim', async () => {}, ['']);
  });
  // The naming card isn't here: only a bred strain asks for a name, and the game has no breeding yet.
  await visit('look closely', async () => {
    // Finish the trim as the robot does, so there is a harvest with a story to look at.
    await phone.run(() => { for (let i = 0; i < 12; i += 1) fa.take(fa.core.tick(250)); fa.game.send('trim 8 8'); });
    await fromRoom('look closely', () => phone.run(() => fa.game.openBud(fa.view.trays.find((t) => t.story).key)).then(() => phone.wait(800)));
  });
  await visit('end of day', async () => {
    await game('close');
    await playUntil(phone, 'summary');
    await card('end of day', async () => {}, ['', 'title']);
    await phone.until(() => fa.view.phase === 'awake');
    await playUntil(phone, 'summary', { days: 30 });
    await phone.hide();
    await phone.show(120);
    await phone.wait(900);
    await card('good morning', async () => { await phone.until(() => fa.open === 'morning'); }, ['']);
  });
  await visit('another tab', async () => {
    await game('close');
    const second = await lab.phone({ context: phone.context });
    await second.tap('[data-act="continue"]');
    await second.wait(900);
    await second.close();
    await phone.wait(400);
    await card('other-tab card', async () => { await phone.until(() => !document.getElementById('cover').hidden); }, ['', 'pause', 'morning', 'title'], '#cover:not([hidden])');
  });
  await phone.close();
  return w;
}

// The scale with nothing left in its tray, and rent day with an empty jar.
async function endsWalk(lab) {
  const w = await walker(lab);
  const { phone, game, visit, card } = w;
  await visit('empty tray', async () => {
    await newRun(phone);
    await phone.run(() => { for (const line of ['closet', 'stash']) fa.game.send(line); });
    await goTo(phone, 'table');
    await game('open', 'station');
    const full = await phone.run(WORDS);
    // Bag all of it, the biggest sizes first, so the tray ends up empty.
    const left = await phone.run(() => {
      const table = () => fa.view.trays.reduce((sum, t) => sum + (t.where === 'table' ? t.grams : 0), 0) + fa.view.scale.reading;
      for (const size of [...fa.core.rules.packages].sort((a, b) => b.grams - a.grams)) {
        while (table() > size.grams - 0.05) {
          fa.game.send(`size ${size.row}`);
          for (let i = 0; i < 100 && fa.view.scale.reading < size.grams - 0.05; i += 1) {
            const need = size.grams - fa.view.scale.reading;
            if (!fa.game.send(`add ${need > 1.6 ? 'handful' : need > 0.3 ? 'pinch' : 'crumb'}`).ok) break;
          }
          if (!fa.game.send('seal').ok) break;
        }
      }
      for (let i = 0; i < 50 && fa.game.send('add crumb').ok; i += 1); // the last bits, too few for a bag
      return fa.view.trays.reduce((sum, t) => sum + (t.where === 'table' ? t.grams : 0), 0);
    });
    await phone.wait(2600); // any passing toast is gone
    const got = await w.look('scale, tray empty');
    // A bag's label is a word or three; words that say what to do are a sentence.
    Object.assign(got, { left, news: got.words.filter((w) => !full.includes(w) && w.split(' ').length >= 4) });
  });
  // A fresh run on the same phone.
  await game('close');
  await game('quit');
  await visit('eviction', async () => {
    await newRun(phone, { numbers: { Rent: 220, StartingCash: 0 } });
    await phone.run(() => {
      for (let i = 0; i < 100000 && fa.view.phase !== 'evicted'; i += 1) {
        if (fa.view.phase === 'summary') fa.game.send('wake');
        else if (fa.view.mattress.lit) fa.game.send('sleep');
        else fa.take(fa.core.tick(1000));
      }
    });
    await phone.wait(900);
    await card('eviction', async () => { await phone.until(() => fa.open === 'eviction'); }, ['', 'title']);
  });
  await phone.close();
  return w;
}

// All three at once, each on its own phone. What they saw is put together in the same order every time.
async function tour(lab) {
  const walks = await Promise.all([menusWalk(lab), runWalk(lab), endsWalk(lab)]);
  return { seen: walks.flatMap((w) => w.seen), missed: walks.flatMap((w) => w.missed) };
}

const unreached = (missed) => (missed.length ? ` Not reached: ${short(missed.map((m) => m.split(' (')[0]))}.` : '');

// ---- U7: closes from the bottom

async function U7({ lab }) {
  const { seen, missed } = await tourOf(lab);
  // A card counts once, whichever tab it shows and wherever it was opened from.
  const kind = (s) => s.name.replace(/^(settings|pause) (Controls|Sound|Captions|About)$/, 'settings').replace('pause playtest', 'playtest report').replace('pause book', 'sticker book');
  const cards = seen.filter((s) => s.closes !== null);
  const all = unique(cards.map(kind));
  const top = unique(cards.filter((s) => !s.closes).map(kind));
  const high = unique(seen.flatMap((s) => s.high));
  if (top.length || high.length) {
    return answer(false, `${top.length} of ${all.length} screens and cards have no way out in the lower half: ${short(top, 6)}.${high.length ? ` Often used but high up: ${short(high, 2)}.` : ''}`);
  }
  if (missed.length) return answer(null, `All ${all.length} screens and cards reached close from the lower half.${unreached(missed)}`);
  return answer(true, `All ${all.length} screens and cards close from the lower half, and what a day presses most is in the lower half too.`);
}

// ---- U8: clear of the notch and the home bar

async function U8({ lab }) {
  const { seen, missed } = await tourOf(lab);
  if (seen.some((s) => !s.under)) return answer(null, 'This Chrome can\'t pretend a notch, so it needs a phone that has one.');
  const phone = await lab.phone();
  const covers = await phone.run(() => /viewport-fit\s*=\s*cover/.test(document.querySelector('meta[name=viewport]')?.content ?? ''));
  await phone.close();
  const bad = seen.filter((s) => s.under.length);
  const all = bad.flatMap((s) => s.under);
  const times = (u) => all.filter((o) => o === u).length;
  const worst = unique(all).sort((a, b) => times(b) - times(a));
  const top = bad.filter((s) => s.under.some((u) => u.startsWith('top'))).length;
  if (!covers) {
    const would = bad.length ? `if it did, ${bad.length} of ${seen.length} screens would put words or buttons there (${short(worst.map((u) => u.replace(/^\w+: /, '')), 2)})` : `with one pretended, ${seen.length} screens stay clear`;
    return answer(null, `The page doesn't ask to draw under the notch (no viewport-fit=cover), so phones should keep it clear themselves. Not tried on one; ${would}.`);
  }
  if (bad.length) return answer(false, `With a pretended notch, ${bad.length} of ${seen.length} screens put words or buttons under an edge (${top} at the top): ${short(unique(worst.map((u) => u.replace(/^\w+: /, ''))), 3)}.`);
  if (missed.length) return answer(null, `${seen.length} screens stay clear of a pretended notch.${unreached(missed)}`);
  return answer(true, `Nothing lies under a pretended notch or home bar (${NOTCH.top} and ${NOTCH.bottom} px) on ${seen.length} screens. Not tried on a real phone.`);
}

// ---- F1: playing in one tap

async function F1({ lab }) {
  const phone = await lab.phone();
  try {
    const first = await phone.run(() => ({ open: fa.open, main: [...document.querySelectorAll('#full .btn.primary')].map((b) => b.textContent.trim()) }));
    if (first.open !== 'title') return answer(false, `A first visit opens on "${first.open}", not the title, so something comes before playing.`);
    if (first.main.length !== 1) return answer(false, `The title has ${first.main.length} highlighted buttons, so there is something to choose first.`);
    await phone.tap('#full .btn.primary');
    await phone.wait(1200);
    const then = await phone.run(() => ({ phase: fa.view.phase, open: fa.open }));
    if (then.phase !== 'awake' || then.open) return answer(false, `One tap on "${first.main[0]}" leaves "${then.open || then.phase}" in front of the room.`);
    const state = () => phone.run(() => JSON.stringify([fa.open, fa.view.closet, fa.view.pot.soil, fa.view.door.open, fa.page.held, fa.view.phase]));
    const thing = await phone.run(() => document.querySelector(`.spot[data-spot="${fa.room.spot}"] [data-thing][aria-disabled="false"]`)?.getAttribute('aria-label'));
    if (!thing) return answer(false, 'After one tap, nothing in the room in front of you can be used.');
    const before = await state();
    await phone.tap(`.spot [data-thing][aria-label="${thing}"]`);
    await phone.wait(700);
    if (await state() === before) return answer(false, `After one tap on "${first.main[0]}", the next tap on "${thing}" does nothing.`);
    return answer(true, `1 tap on "${first.main[0]}" starts the game with no card in the way, and the next tap (${thing}) works.`);
  } finally {
    await phone.close();
  }
}

// ---- F5: help is never gone

const goalNow = (phone) => phone.run(async () => {
  const { nextGoal } = await import('./goals.js');
  return nextGoal({ view: fa.view, rules: fa.core.rules, core: fa.core, page: fa.page }).text;
});

async function F5({ lab }) {
  const phone = await lab.phone();
  const faults = [];
  try {
    await newRun(phone);
    let onCard = false;
    for (const place of PLACES) {
      await goTo(phone, place);
      await phone.tap('#pause-button');
      await phone.wait(300);
      const card = (await phone.run(WORDS)).join(' ');
      if (await phone.run(() => fa.open) !== 'pause') { faults.push(`no pause card from the ${place}`); continue; }
      if (!['controls', 'tap', 'hold', 'drag', 'swipe'].every((w) => card.toLowerCase().includes(w))) faults.push('the pause card lacks the list of controls');
      onCard ||= card.includes(await goalNow(phone));
      await phone.tap('[data-act="resume"]');
      await phone.wait(300);
      const strip = await phone.run(() => (document.getElementById('goalstrip').hidden ? '' : document.querySelector('.goal-text').textContent));
      if (!strip && !onCard) faults.push(`no goal in the ${place}`);
    }
    // The player can switch the strip off in Settings, and back on. That's their choice, so it isn't tried here.
    if (faults.length) return answer(false, `The controls are 1 tap away on the pause card, but: ${short(unique(faults), 2)}.`);
    return answer(true, `From all 4 places the controls are 1 tap away on the pause card, and the goal can be read ${onCard ? 'there too' : 'on the strip'}.`);
  } finally {
    await phone.close();
  }
}

// ---- P5: the next goal is always in sight

const STRIP = () => {
  const strip = document.getElementById('goalstrip'), text = strip.querySelector('.goal-text');
  if (strip.hidden || !text.textContent.trim()) return 'missing';
  const r = text.getBoundingClientRect();
  if (!strip.contains(document.elementFromPoint(r.x + r.width / 2, r.y + r.height / 2))) return 'covered';
  return text.scrollWidth > text.clientWidth + 1 && getComputedStyle(text).overflow === 'hidden' ? 'cut off' : '';
};

async function P5({ lab }) {
  const phone = await lab.phone();
  const faults = [], hidden = [];
  let looks = 0, days = 0;
  const rooms = async (day) => {
    for (const place of PLACES) {
      await phone.run((place) => { fa.game.close(); fa.room.goTo(place, true); }, place);
      await phone.wait(80);
      const wrong = await phone.run(STRIP);
      looks += 1;
      if (wrong) faults.push(`${wrong} at the ${place} on day ${day}`);
    }
  };
  try {
    await newRun(phone);
    for (let day = 1; day <= WEEK; day += 1) {
      await rooms(day);
      // A while later, with a text or a caller perhaps come in.
      await phone.run(() => { for (let i = 0; i < 240 && fa.view.phase === 'awake'; i += 1) fa.take(fa.core.tick(250)); });
      await phone.wait(100);
      if (await phone.run(() => fa.view.phase) === 'awake') await rooms(day);
      days = day;
      if (day === 2) {
        for (const name of WHILE_WORKING) {
          await phone.run((name) => { fa.game.close(); fa.game.open(name); }, name);
          await phone.wait(400);
          if (await phone.run(STRIP)) hidden.push(name === 'station' ? 'scale' : name);
        }
        await phone.run(() => fa.game.close());
      }
      if (day === WEEK) break;
      await playUntil(phone, 'summary', { days: day + 2 });
      await phone.run(() => fa.game.wake());
      await phone.until(() => fa.view.phase === 'awake' && !fa.open, 8000);
      await phone.wait(150);
    }
    if (faults.length) return answer(false, `The goal strip was not readable in ${faults.length} of ${looks} looks at the 4 places over ${days} days: ${short(unique(faults), 2)}.`);
    if (hidden.length) return answer(null, `The strip showed words in all 4 places, ${looks} of ${looks} looks over ${days} days. It goes away while the ${hidden.join(' or ')} is up: a person has to say if that card keeps the goal in sight.`);
    return answer(true, `The strip showed words in all 4 places (${looks} looks over ${days} days), and stays up over the phone and the scale.`);
  } finally {
    await phone.close();
  }
}

// ---- X3: calm mode

// Writes down every movement: animations and transitions that shift or turn something,
// things a script slides frame by frame, and scrolls that glide.
const WATCH = `(() => {
  const moves = window.__moves = new Map();
  const note = (what) => moves.set(what, (moves.get(what) || 0) + 1);
  const nameOf = (e) => e.closest?.('.screen')?.classList[1] === 'trim' ? 'the trim blades' : (e.dataset?.part || e.id || e.classList?.[0] || e.parentElement?.classList[0] || e.tagName).toString();
  // Where a transform puts a thing, leaving out how big it makes it.
  const where = (v) => String(v ?? '').replace(/scale[XY]?\\([^)]*\\)/g, '').replace(/matrix\\(([^)]*)\\)/g, (all, n) => { const m = n.split(',').map(Number); return [m[1], m[2], m[4], m[5]].some(Boolean) ? [m[1], m[2], m[4], m[5]].join() : ''; }).replace(/none|\\s/g, '');
  const frame = () => {
    for (const a of document.getAnimations()) {
      const effect = a.effect, e = effect?.target;
      if (!e || a.playState !== 'running' || !(effect.getComputedTiming().activeDuration > ${LASTS_MS})) continue;
      const keys = effect.getKeyframes();
      const shifts = ['transform', 'translate', 'rotate', 'left', 'top', 'right', 'bottom', 'marginLeft', 'marginTop', 'backgroundPosition']
        .some((p) => new Set(keys.map((k) => where(k[p]))).size > 1);
      if (shifts) note('the "' + (a.animationName || a.transitionProperty || 'flight') + '" animation (' + nameOf(e) + ')');
    }
    requestAnimationFrame(frame);
  };
  requestAnimationFrame(frame);
  const last = new WeakMap();
  new MutationObserver((changes) => {
    for (const { target: e, attributeName } of changes) {
      const now = attributeName === 'style' ? [e.style.transform, e.style.translate, e.style.left, e.style.top].join() : e.getAttribute(attributeName);
      const was = last.get(e) || { value: null, times: [] };
      if (was.value === now) continue;
      const t = performance.now(), times = [...was.times.filter((at) => t - at < 400), t];
      last.set(e, { value: now, times });
      if (times.length >= 6 && e.isConnected) note('a script sliding ' + nameOf(e));
    }
  }).observe(document, { subtree: true, attributes: true, attributeFilter: ['style', 'transform'] });
  for (const method of ['scrollTo', 'scrollBy', 'scrollIntoView']) {
    const real = Element.prototype[method];
    Element.prototype[method] = function (...args) { if (args[0]?.behavior === 'smooth') note('smooth scroll of ' + nameOf(this)); return real.apply(this, args); };
  }
})();`;

async function X3({ lab }) {
  const phone = await lab.phone({ calm: true, init: WATCH });
  const missed = [];
  const step = async (name, act, ms = 450) => { try { await act(); await phone.wait(ms); } catch (error) { missed.push(name); } };
  const use = (thing) => phone.tap(`[data-thing="${thing}"]`);
  try {
    await step('start', () => phone.tap('[data-act="new"]'));
    await step('closet', () => use('closet-door'), 1000);
    await step('soil', async () => { await use('soil'); await phone.wait(300); await use('pot'); }, 1000);
    await step('seed', async () => { await use('seeds'); await phone.wait(300); await use('pot'); }, 1000);
    await step('pour', async () => { await goTo(phone, 'table'); await use('can'); await goTo(phone, 'closet'); await phone.tap('[data-thing="pot"]', 1000); });
    for (const place of PLACES) await step(place, () => phone.tap(`#spotstrip [data-spot="${place}"]`), 700);
    // The same day on a run with fixed dice.
    await step('new run', () => newRun(phone));
    await step('text', async () => { await playUntil(phone, 'text'); await goTo(phone, 'table'); }, 1000);
    await step('phone', () => phone.run(() => fa.game.open('phone')));
    await step('knock', async () => { await phone.run(() => fa.game.close()); await playUntil(phone, 'knock'); await goTo(phone, 'door'); }, 1000);
    await step('caller', () => use('door'), 1000);
    // The robot is faster than any player: without this, callers would come and go before their pictures do,
    // and the flat stand-in would be watched instead of them.
    await step('callers', async () => { const { names, stand, leave } = await atTheDoor(phone); for (const name of names) { await stand(name); await phone.wait(1500); } await leave(); }, 1000);
    await step('sale', () => playUntil(phone, 'sale'), 1000);
    await step('trim', () => playUntil(phone, 'trim'), 1800);
    await step('harvest', () => phone.run(() => { for (let i = 0; i < 12; i += 1) fa.take(fa.core.tick(250)); fa.game.send('trim 8 8'); }), 1000);
    await step('pause', () => phone.run(() => fa.game.open('pause')));
    await step('sticker book', () => phone.run(() => fa.game.open('book')));
    await step('end of day', async () => { await phone.run(() => fa.game.close()); await playUntil(phone, 'summary'); }, 1200);
    await step('morning after', () => phone.tap('[data-act="wake"]'), 2200);
    await step('closet again', () => goTo(phone, 'closet'), 1200);
    const moves = (await phone.run(() => [...window.__moves.keys()])).map((m) => m.replace('the "leave" animation (caller-off)', 'a caller sliding away from the door'));
    const blades = moves.filter((m) => m.includes('trim blades'));
    const others = moves.filter((m) => !blades.includes(m));
    if (others.length) return answer(false, `Set to reduce motion, the game still moves things: ${short(others)}.${blades.length ? ' The trim blades slide too, which is the trimming game itself.' : ''}`);
    if (missed.length) return answer(null, `Nothing swayed, slid or shook in the part of the day reached. Not reached: ${short(missed)}.`);
    if (blades.length) return answer(null, 'A day set to reduce motion had no sway, slide or shake, except the trim blades, which still slide. They are the trimming game itself, so a person has to decide if that counts.');
    return answer(true, 'On a phone set to reduce motion, a day of play had no sway, slide or shake that lasted more than a frame, without opening Settings.');
  } finally {
    await phone.close();
  }
}

// ---- X5: no holding or dragging without another way

async function X5({ lab }) {
  const phone = await lab.phone();
  const faults = [];
  const tap = async (selector, ms = 300) => { await phone.tap(selector); await phone.wait(ms); };
  const twice = async (selector) => { await tap(selector); await tap(selector); };
  const check = async (name, act) => { try { if (!await act()) faults.push(name); } catch (error) { faults.push(`${name} (${error.message.split('\n')[0].slice(0, 50)})`); } };
  try {
    await newRun(phone);
    await check('the "Press on and off" setting', async () => {
      await tap('#pause-button');
      await tap('#full [data-act="settings"]');
      await tap('[data-key="HoldToUse"][data-value="Toggle"]');
      await tap('#full [data-act="back"]');
      await tap('[data-act="resume"]');
      return phone.run(() => fa.game.settings.holdMode() === 'Toggle' && !fa.open);
    });
    await phone.run(() => { for (const line of ['closet', 'soil', 'seed']) fa.game.send(line); });
    await phone.wait(900);
    await check('moving the lamp (drag only)', async () => {
      const height = () => phone.run(() => fa.view.lamp.heightCm);
      const heights = [await height()];
      // Taps high and low on the lamp, then on any button that says it moves it.
      for (const share of [0.15, 0.85, 0.15, 0.85]) {
        const { box, x } = await phone.find('[data-thing="lamp"]');
        await tap({ x, y: box.y + box.height * share });
        heights.push(await height());
      }
      const buttons = await phone.run(() => [...document.querySelectorAll('button, [role="button"]:not([data-thing="lamp"])')].map((b) => b.getAttribute('aria-label') || b.textContent.trim()).filter((t) => /lamp|raise|lower/i.test(t) && !/^next/i.test(t)));
      for (const label of buttons) { await tap(`[aria-label="${label}"]`); heights.push(await height()); }
      const steps = heights.slice(1).map((h, i) => h - heights[i]);
      return steps.some((s) => s > 0) && steps.some((s) => s < 0);
    });
    await check('pouring water', async () => {
      await goTo(phone, 'table');
      await tap('[data-thing="can"]');
      await goTo(phone, 'closet');
      const before = await phone.run(() => fa.view.pot.soilWater);
      await twice('[data-thing="pot"]');
      return phone.run((before) => fa.view.pot.soilWater > before && !fa.page.pouring, before);
    });
    await check('counting the jar', async () => {
      await goTo(phone, 'door');
      await twice('[data-thing="jar"]');
      return phone.run(() => document.getElementById('captions').textContent.includes('You count it'));
    });
    await check('sealing a bag', async () => {
      await phone.run(() => { fa.game.send('stash'); fa.room.goTo('table', true); fa.game.open('station'); });
      await phone.wait(600);
      await tap('.station-foot [data-act="add"]');
      const before = await phone.run(() => fa.view.bags.length);
      await twice('[data-at="seal"]');
      return phone.run((before) => fa.view.bags.length > before, before);
    });
    await check('setting the price (drag only)', async () => {
      await phone.run(() => { fa.game.close(); fa.game.open('phone'); });
      await phone.wait(500);
      await tap('[data-act="price"]');
      const price = () => phone.run(() => document.querySelector('.price-big').textContent);
      const before = await price();
      await tap('[data-act="more"]');
      return await price() !== before;
    });
    await check('the volume sliders (drag only)', async () => {
      await phone.run(() => { fa.game.close(); fa.game.open('pause'); fa.game.open('settings'); });
      await tap('[data-act="tab"][data-value="Sound"]');
      const { box } = await phone.find('input[type="range"]');
      await tap({ x: box.x + box.width * 0.3, y: box.y + box.height / 2 });
      return phone.run(() => fa.game.settings.get('MasterVolume') < 100);
    });
    await check('turning to another place (swipe only)', async () => {
      await phone.run(() => fa.game.close());
      await tap('#spotstrip [data-spot="bed"]', 700);
      return phone.run(() => fa.room.spot === 'bed');
    });
    await check('sleeping', async () => {
      await twice('[data-thing="mattress"]');
      await phone.wait(600);
      return phone.run(() => fa.view.phase === 'summary');
    });
    if (faults.length) return answer(false, `No other way by touch for: ${short(faults)}.`);
    return answer(true, 'With "Press on and off", pouring, sealing, counting and sleeping work by taps. The lamp, price, sliders and turning work without dragging.');
  } finally {
    await phone.close();
  }
}

// ---- X6: a screen reader can play

async function X6({ lab }) {
  const { seen, missed } = await tourOf(lab);
  const nameless = seen.flatMap((s) => s.ax.nameless.map((n) => `${n} on ${s.name}`));
  const lost = unique(seen.flatMap((s) => s.ax.lost));
  const things = unique(seen.flatMap((s) => s.ax.things)).length;
  // Some screen readers press a thing by sending a bare click, with no finger down and up.
  const phone = await lab.phone();
  await newRun(phone);
  const clicks = await phone.run(() => {
    document.querySelector('[data-thing="closet-door"]').dispatchEvent(new MouseEvent('click', { bubbles: true }));
    return fa.view.closet.opened;
  });
  await phone.close();
  const wrong = [nameless.length && `${nameless.length} controls have no name`, lost.length && `${lost.length} room things are missing from Chrome's screen reader tree`].filter(Boolean);
  if (wrong.length) return answer(false, `${wrong.join(' and ')}: ${short([...nameless, ...lost])}.`);
  return answer(null, `All controls on ${seen.length} screens have names, and ${things} labels of room things are in Chrome's reader tree.${clicks ? '' : ' A bare click on a room thing does nothing, though.'} A person has to play it with TalkBack and VoiceOver.${unreached(missed)}`);
}

// ---- X7: one hand, upright

async function X7({ lab }) {
  const turn = async ([width, height, where]) => {
    const faults = [];
    const phone = await lab.phone({ width, height });
    try {
      await newRun(phone);
      if (where !== 'room') await phone.run((name) => { for (const line of ['closet', 'stash']) fa.game.send(line); fa.room.goTo('table', true); fa.game.open(name); }, where);
      await phone.run(() => { const real = fa.core.tick.bind(fa.core); window.__ticks = 0; fa.core.tick = (ms) => { window.__ticks += 1; return real(ms); }; });
      const count = async () => {
        await phone.run(() => { window.__ticks = 0; });
        const from = await phone.run(() => fa.view.clock.minute);
        await phone.wait(1000);
        return { ticks: await phone.run(() => window.__ticks), minutes: await phone.run(() => fa.view.clock.minute) - from };
      };
      const name = `${width}x${height} ${where === 'station' ? 'scale' : where}`;
      if (!(await count()).ticks) faults.push(`the clock doesn't run upright (${name})`);
      await phone.size(height, width);
      await phone.wait(500);
      const card = await phone.run(() => (document.getElementById('cover').hidden ? '' : document.getElementById('cover').textContent));
      if (!/upright/i.test(card)) faults.push(`no card asking to turn back (${name})`);
      const sideways = await count();
      if (sideways.ticks || sideways.minutes) faults.push(`the day runs on sideways (${name}, ${sideways.minutes} game minutes in 1 s)`);
      await phone.size(width, height);
      await phone.wait(500);
      if (!await phone.run(() => document.getElementById('cover').hidden)) faults.push(`the card stays after turning back (${name})`);
      else if (!(await count()).ticks) faults.push(`the day doesn't go on after turning back (${name})`);
    } finally {
      await phone.close();
    }
    return faults;
  };
  const tries = [[390, 844, 'room'], [390, 844, 'phone'], [390, 844, 'station'], [320, 568, 'room'], [430, 932, 'room']];
  const faults = (await Promise.all(tries.map(turn))).flat();
  if (faults.length) return answer(false, `Turned sideways: ${short(faults, 2)}.`);
  return answer(true, `Turned sideways on 3 phone sizes, and with the phone or scale up, it asks you to turn upright and the clock stands still until you do.`);
}

// ---- R1: nothing unfinished in reach

async function R1({ lab }) {
  const { seen, missed } = await tourOf(lab);
  const phone = await lab.phone();
  const title = await phone.run(() => document.title);
  await phone.close();
  const found = new Map(); // the offending words -> the screens that show them
  for (const s of [{ name: 'the tab title', words: [title] }, ...seen]) {
    for (const line of s.words) {
      for (const pattern of TESTER) {
        const hit = line.match(pattern)?.[0];
        if (hit) found.set(hit.toLowerCase(), (found.get(hit.toLowerCase()) ?? new Set()).add(s.name));
      }
    }
  }
  if (found.size) {
    const rank = ['playtest report', 'gray box', 'simulated player'];
    const list = [...found].sort((a, b) => (rank.indexOf(a[0]) + 1 || 9) - (rank.indexOf(b[0]) + 1 || 9)).map(([word, on]) => `"${word}" (${[...on][0]}${on.size > 1 ? ` +${on.size - 1}` : ''})`);
    return answer(false, `Testers' words or tools in reach: ${short(list, 4)}.`);
  }
  return answer(null, `No "gray box", "prototype", file names or Playtest report on ${seen.length} screens. A person has to judge what else looks unfinished.${unreached(missed)}`);
}

// ---- R2: every empty list says what to do next

async function R2({ lab }) {
  const { seen, missed } = await tourOf(lab);
  const at = (name) => seen.find((s) => s.name === name);
  const faults = [];
  // What the phone's list of texts and the scale's list of orders say while empty.
  const bare = (name, words) => { if (words !== undefined && (!words || ONLY_EMPTY.test(words))) faults.push(words ? `${name}: "${words}"` : `${name}: no words`); };
  bare('texts', at('phone texts')?.texts);
  const scale = at('scale, tray empty');
  if (scale) {
    bare('scale orders', scale.orders);
    if (scale.left <= 0 && !scale.news.some((w) => !ONLY_EMPTY.test(w))) faults.push('an emptied tray at the scale: no words');
  }
  if (faults.length) return answer(false, `Empty lists that don't say what to do next (${faults.length}): ${short(faults)}.`);
  return answer(null, `The empty texts, orders and tray each have more than a bare "nothing here". A person has to judge if the words, and the sticker book, say what to do next.${unreached(missed)}`);
}

export const measures = { U7, U8, F1, F5, P5, X3, X5, X6, X7, R1, R2 };
