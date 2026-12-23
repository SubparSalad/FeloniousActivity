// The card at the end of a run (web/resultcard.js): what it says for a good run, a bad one
// and one with nearly nothing to say, and that its one button calls the right thing. It needs
// no game core, so it runs on the source folder too, with a stand-in for the browser's page.
//
// Usage: node resultcard.test.mjs [web folder]

import { pathToFileURL, fileURLToPath } from 'node:url';
import { resolve } from 'node:path';

const folder = resolve(process.argv[2] || fileURLToPath(new URL('../web', import.meta.url)));

// Just enough of a page: a tree, attributes, listeners and focus. It has no innerHTML
// on purpose, so a card that wrote markup would show nothing and fail below.
class Node {
  constructor(tag) { Object.assign(this, { tag, children: [], attributes: {}, listeners: {}, className: '', id: '', own: '' }); }
  set textContent(text) { this.own = String(text); this.children = []; }
  get textContent() { return this.own + this.children.map((c) => c.textContent).join(' '); }
  append(...nodes) { this.children.push(...nodes); }
  appendChild(node) { this.children.push(node); return node; }
  replaceChildren(...nodes) { this.children = nodes; this.own = ''; }
  setAttribute(name, value) { this.attributes[name] = String(value); if (name === 'class') this.className = String(value); }
  addEventListener(type, run) { this.listeners[type] = run; }
  focus() { document.activeElement = this; }
  all(test) { return [...(test(this) ? [this] : []), ...this.children.flatMap((c) => c.all(test))]; }
}
const head = new Node('head');
globalThis.document = {
  head,
  activeElement: null,
  createElement: (tag) => new Node(tag),
  createElementNS: (space, tag) => new Node(tag),
  getElementById: (id) => head.all((n) => n.id === id)[0] || null,
};

const { createResultCard, resultModel } = await import(pathToFileURL(`${folder}/resultcard.js`));
const check = (true_, what) => { if (!true_) throw new Error(what); };

// The two measured runs. Both have a best bud graded Good under today's cuts, but only
// the careful one's is good enough for the star.
const careful = {
  ending: 'Finished', day: 14, stars: 3, keptRoom: true, goodBud: true, earnedEnough: true, rentsPaid: 2, rentsDue: 2, lateNights: 0,
  earnedUSD: 475, targetUSD: 400, cashUSD: 215, harvests: 3, bestGrade: 'Good', bags: 9, grams: 48.7, customersLost: 0, leftGrams: 28.5,
};
const careless = { ...careful, stars: 1, goodBud: false, earnedEnough: false, earnedUSD: 274, cashUSD: 14, bags: 6, grams: 27.1, leftGrams: 11.6 };
// Made up: the last rent is paid two nights late, and a rent missed early on.
const late = { ...careful, day: 16, stars: 2, keptRoom: false, lateNights: 2 };
const evicted = {
  ending: 'Evicted', day: 10, stars: 0, keptRoom: false, goodBud: false, earnedEnough: false, rentsPaid: 0, rentsDue: 1, lateNights: 3,
  earnedUSD: 62, targetUSD: 400, cashUSD: 41, harvests: 1, bestGrade: 'Mids', bags: 3, grams: 9, customersLost: 2, leftGrams: 4.2,
};
const goalText = (run) => resultModel(run).goals.map((g) => `${g.name} / ${g.detail} / ${g.word}`);
const same = (a, b) => check(JSON.stringify(a) === JSON.stringify(b), `${JSON.stringify(a)} is not ${JSON.stringify(b)}`);

const find = (card, className) => card.el.all((n) => n.className.split(' ').includes(className));
const buttons = (card) => card.el.all((n) => n.tag === 'button');

const steps = {
  'a careful run and a careless one read differently'() {
    const [good, weak] = [resultModel(careful), resultModel(careless)];
    check(good.headline !== weak.headline && good.tone !== weak.tone && good.stars === 3 && weak.stars === 1, 'they look alike');
    same(goalText(careful), ['Rent on time / Rent paid 2 of 2 / Met', 'Quality bud / Your best: Good / Met', 'Earned enough / $475 earned, goal $400 / Met']);
    same(goalText(careless), ['Rent on time / Rent paid 2 of 2 / Met', 'Quality bud / Your best: Good, not quite there / Missed', 'Earned enough / $274 earned, goal $400 / Missed']);
  },
  'a late last rent finishes after day 14 and says why the star is gone'() {
    const model = resultModel(late);
    check(model.kicker === 'Day 16 · Run finished' && model.button === 'Keep playing', model.kicker);
    check(model.goals[0].detail === 'Rent paid 2 of 2, but late' && model.goals[0].state === 'missed', model.goals[0].detail);
    const nights = model.stats.find((s) => s.label === 'Nights rent was late');
    check(nights && nights.value === '2' && nights.bad, 'the late nights');
  },
  'an early eviction has no stars, and says so if a goal was met'() {
    const model = resultModel(evicted);
    check(model.headline === 'Evicted' && model.tone === 'evicted' && model.button === 'Start over', 'not an eviction');
    check(model.kicker === 'Day 10 · The room is gone' && model.stars === 0 && model.starsNote === '', model.kicker);
    same(goalText(evicted)[0], 'Rent on time / Rent paid 0 of 1 / Missed');
    for (const stars of [undefined, 2]) {
      const half = resultModel({ ...evicted, stars, earnedEnough: true });
      check(half.stars === 0 && half.starsNote === 'No stars after an eviction.', `${half.stars} stars, "${half.starsNote}"`);
    }
    const card = createResultCard();
    card.show({ ...evicted, earnedEnough: true });
    check(card.el.textContent.includes('No stars after an eviction.'), 'not on the card');
  },
  'stars are drawn, counted in words and kept from 0 to 3'() {
    const card = createResultCard();
    for (const [run, won] of [[careful, 3], [careless, 1], [late, 2], [evicted, 0]]) {
      card.show(run);
      check(find(card, 'result-star').length === 3 && find(card, 'won').length === won, `${won} stars`);
      check(find(card, 'result-stars')[0].attributes['aria-label'] === `${won} of 3 stars`, 'the label');
    }
    check(resultModel({ stars: 9 }).stars === 3 && resultModel({ stars: -1 }).stars === 0, 'out of range');
    check(resultModel({ keptRoom: true, goodBud: false, earnedEnough: true }).stars === 2, 'counted from the goals when not given');
  },
  'the stars and the headline follow the goals on the card'() {
    const none = resultModel({ ...careful, keptRoom: false, goodBud: false, earnedEnough: false }); // handed 3 stars
    check(none.stars === 0 && none.headline === 'Still standing' && none.tone === 'stars-0', `"${none.headline}" over three misses`);
    const all = resultModel({ ...careless, goodBud: true, earnedEnough: true }); // handed 1 star
    check(all.stars === 3 && all.headline === 'Clean sweep', `"${all.headline}" over three met goals`);
    const unjudged = resultModel({ ending: 'Finished', stars: 2 });
    check(unjudged.stars === 2 && unjudged.headline === 'Solid run', 'with no goal judged, the number counts');
  },
  "grades are only the game's five words, and no score or percentage is ever shown"() {
    for (const bestGrade of ['Shake', 'Mids', 'Good', 'Loud', 'Exotic']) {
      check(resultModel({ bestGrade }).goals[1].detail === `Your best: ${bestGrade}`, bestGrade);
    }
    for (const bestGrade of ['Prime', 'Rough', '87%', 65.6, 2]) check(resultModel({ bestGrade }).goals[1].detail === '', `${bestGrade} got through`);
    const lines = [{ label: 'Bud score', value: 87 }, { label: 'Best scores', value: 87 }, { label: 'Smoothness', value: '87%' }, { label: 'Smoothness', value: '87 percent' }, { label: 'They said', value: 'Smooth' }];
    const model = resultModel({ ...careful, score: 87, bestScore: 87, lines });
    const said = JSON.stringify(model);
    check(!said.includes('87') && !said.includes('%'), said);
    check(model.stats.some((s) => s.value === 'Smooth'), 'the other line stays');
  },
  'missing and broken fields only leave their rows out'() {
    const card = createResultCard();
    const broken = { ending: 'Finished', day: NaN, stars: NaN, rentsPaid: NaN, rentsDue: NaN, earnedUSD: NaN, targetUSD: NaN, cashUSD: Infinity, harvests: NaN, bags: NaN, grams: -3, leftGrams: NaN, customersLost: NaN, lateNights: NaN, bestGrade: NaN, note: NaN, lines: NaN };
    for (const run of [undefined, {}, { ending: 'Finished' }, broken, { ending: 'Evicted', lines: 'x', day: NaN, cashUSD: '5', bestGrade: '' }, { ending: 'Finished', lines: [null, 0, {}, { label: 'a' }] }]) {
      card.show(run);
      const said = card.el.textContent;
      check(!/undefined|NaN|null|Infinity|\[object/.test(said), `${JSON.stringify(run)} says "${said}"`);
      check(find(card, 'unknown').length === 3, 'a goal nobody judged is not a miss');
      check(find(card, 'rows').length === 0, `no empty list of numbers: "${said}"`);
    }
    check(resultModel({ harvests: 0, bestGrade: 'Shake' }).goals[1].detail === 'Nothing harvested', 'no harvest');
    check(resultModel({ rentsPaid: 0, rentsDue: 0 }).goals[0].detail === 'No rent came due', 'no rent');
    check(resultModel({ earnedUSD: 0, harvests: 0, customersLost: 0 }).stats.length === 2, 'a zero is a number, not a gap');
  },
  'text stays text'() {
    const card = createResultCard();
    card.show({ ...careful, note: '<img src=x onerror=alert(1)>', lines: [{ label: '<b>', value: '</dl>' }] });
    check(card.el.textContent.includes('<img src=x onerror=alert(1)>') && card.el.textContent.includes('</dl>'), 'not written as given');
    check(card.el.all((n) => n.tag === 'img' || n.tag === 'b').length === 0, 'markup became elements');
  },
  'one button, which calls the right thing once each time the card comes up'() {
    const calls = [];
    const card = createResultCard({ onKeepPlaying: () => calls.push('keep'), onStartOver: () => calls.push('over'), tapGuardMs: 0 });
    const press = () => buttons(card)[0].listeners.click();
    card.show(careful);
    check(buttons(card).length === 1 && buttons(card)[0].textContent === 'Keep playing', 'finished');
    press(); press();
    card.opened({ view: {} }); // up again without new numbers: the button still has to work
    press(); press();
    card.show(evicted);
    check(buttons(card).length === 1 && buttons(card)[0].textContent === 'Start over', 'evicted');
    press();
    check(calls.join() === 'keep,keep,over', calls.join());
    createResultCard().show(careful); // no callbacks is allowed
  },
  'a tap that lands as the card comes up does nothing'() {
    let now = 5000;
    performance.now = () => now; // a clock that moves only when told to
    try {
      let calls = 0;
      const card = createResultCard({ onKeepPlaying: () => { calls += 1; } });
      const press = () => buttons(card)[0].listeners.click();
      card.show(careful);
      press(); now += 399; press();
      check(calls === 0, 'pressed before it could be read');
      now += 1; press();
      check(calls === 1, 'the ignored taps used up the button');
      now += 60000;
      card.opened();
      press();
      check(calls === 1, 'pressed as it came up again');
      now += 400; press();
      check(calls === 2, 'dead after coming up again');
    } finally {
      delete performance.now;
    }
  },
  'a dialog that takes focus and keeps Tab inside'() {
    const card = createResultCard();
    card.opened(careful);
    const { el } = card;
    check(el.attributes.role === 'dialog' && el.attributes['aria-modal'] === 'true', 'not a dialog');
    check(el.all((n) => n.id === el.attributes['aria-labelledby'])[0].textContent === 'Clean sweep', 'not named by its headline');
    check(document.activeElement === el, 'focus did not move in');
    const tab = (shiftKey = false) => {
      el.listeners.keydown({ key: 'Tab', shiftKey, preventDefault() {} });
      return document.activeElement === buttons(card)[0] ? 'button' : document.activeElement.className;
    };
    same([tab(), tab(), tab(), tab(true), tab(true)], ['screen-body', 'button', 'screen-body', 'button', 'screen-body']);
    el.focus();
    check(tab(true) === 'button', 'Shift+Tab from the card goes to the last stop');
    card.opened({ view: {}, core: {} }); // what the page's screen list hands over is not a result
    check(el.textContent.includes('Clean sweep'), 'the card was drawn over');
    check(head.all((n) => n.id === 'resultcard-css').length === 1, 'the style went in once');
  },
  'the spoken description has the stars and how each goal went'() {
    const card = createResultCard();
    card.show(careless);
    // As a browser builds it: a named element gives its name, and nothing of what's inside it.
    const said = card.el.attributes['aria-describedby'].split(' ').flatMap((id) => card.el.all((n) => n.id === id))
      .map((n) => n.attributes['aria-label'] || n.textContent).join(' ');
    check(/1 of 3 stars.*Rent on time.*Met.*Quality bud.*Missed.*Earned enough.*Missed/.test(said), `it says "${said}"`);
  },
  'there is a cue while something is below the fold'() {
    const card = createResultCard();
    const [body] = find(card, 'screen-body');
    Object.assign(body, { scrollHeight: 600, clientHeight: 240, scrollTop: 0 });
    card.show(careful);
    const [cue] = find(card, 'result-more');
    check(cue && cue.hidden === false, 'nothing says there is more');
    body.scrollTop = 360;
    body.listeners.scroll();
    check(cue.hidden === true, 'still there at the end');
    body.scrollHeight = 256; // only the padding under the last row doesn't fit
    card.opened();
    check(cue.hidden === true, 'a cue for empty padding');
  },
  // Node can't lay a page out, so this only holds on to what lets long words wrap.
  'labels, values and goals have somewhere to wrap to'() {
    const card = createResultCard();
    card.show({ ...careful, lines: [{ label: 'Favourite customer', value: 'Nadia from the corner shop on Fifth Street' }] });
    const [list] = find(card, 'rows');
    check(list.children.length === 7 && list.children.every((row) => row.className === 'result-row' && row.children.map((n) => n.tag).join() === 'dt,dd'), 'not one row for each pair');
    const css = document.getElementById('resultcard-css').textContent;
    for (const rule of ['.result-row', '.result-goal']) check(new RegExp(`\n\\${rule} \\{[^}]*flex-wrap: wrap`).test(css), `${rule} doesn't wrap`);
  },
};

let failed = 0;
for (const [name, play] of Object.entries(steps)) {
  try {
    play();
    console.log(`  ✓ ${name}`);
  } catch (error) {
    failed += 1;
    console.log(`  ✗ ${name}\n      ${error.message}`);
  }
}
process.exit(failed ? 1 : 0);
