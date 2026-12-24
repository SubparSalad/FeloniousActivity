// The quality page's lines about saving, coming back and not being broken: V1, V3 to V7, R7,
// P1, P6 and P7. Each one does to the pretend phone what a phone does to a real page (closes it,
// kills it, takes the signal away, fills the storage) and compares the game before and after.

import { readFileSync, readdirSync } from 'node:fs';
import { createServer } from 'node:http';
import { extname, join, resolve } from 'node:path';
import { isFile, sleep } from './phone.mjs';
import { goTo, newRun, playUntil } from './stages.mjs';

const WATER_SLACK = 0.02;  // of the pot: less than this can't be seen
const LAMP_SLACK = 2;      // cm
const CLOCK_SLACK = 2;     // game minutes (about a second) that pass between looking and leaving
const BACK_SLACK = 20;     // game minutes (about ten seconds) a killed page may go back before it counts
const DAY = 1440;          // real minutes in a real day
const MONTH = 30 * DAY;
const NAME = 'Blue Do';

// ---- Looking and leaving

// What a player could notice, read in the page.
const NOW = () => {
  const v = fa.view, p = v.pot || {};
  return {
    phase: v.phase, open: fa.open, spot: fa.room.spot, minute: v.clock?.minute, day: v.clock?.day,
    cents: v.jar?.cents, water: p.soilWater, stage: p.stage, planted: p.planted, height: p.heightCm,
    lamp: v.lamp?.heightCm, bags: v.bags?.map((b) => `${b.size} ${b.product}`), trays: v.trays?.map((t) => Math.round(t.grams * 10) / 10),
    pan: v.scale?.reading, caller: v.door?.caller ? `${v.door.caller.customer} ${v.door.caller.status} ${v.door.caller.askCents}` : '',
    rent: v.rent ? `${v.rent.cents} in ${v.rent.daysUntil}` : '', orders: v.orders?.map((o) => `${o.id} ${o.status}`),
    texts: (v.phone?.threads ?? []).flatMap((t) => t.entries.map((e) => `${t.contact}: ${fa.core.text(e.line)}`)),
    visits: fa.page.visitDays, naming: Boolean(v.naming?.open), trim: Boolean(v.trim?.open), cuts: fa.screens.trim.state.cuts,
    box: document.querySelector('.name-box')?.value ?? '',
  };
};
const now = (phone) => phone.run(NOW);

// A few phones at a time, so the whole file takes about a minute. Gives the answers in order.
async function pool(jobs, width = 3) {
  const answers = [];
  let next = 0;
  await Promise.all(Array.from({ length: width }, async () => {
    while (next < jobs.length) { const i = next; next += 1; answers[i] = await jobs[i](); }
  }));
  return answers;
}

// Stops the day without telling the page it was hidden, so what's read next is what came back.
const freeze = (phone, on = true) => phone.run((on) => { __phone.hidden = on; }, on);

async function carryOn(phone) {
  await freeze(phone);
  if (!await phone.find('[data-act="continue"]')) return false;
  await phone.tap('[data-act="continue"]');
  await phone.until(() => fa.view.phase !== 'title');
  await phone.wait(700);
  return true;
}

// Off the morning card, which lies over whatever comes back under it.
async function getUp(phone) {
  if ((await now(phone)).open === 'morning') { await press(phone, 'up'); await phone.wait(700); }
}

// Leaves the page one of three ways and comes back through Continue. 'kill' gives no warning at all.
// Returns the phone that is now showing the game, and whether there was a run to continue.
async function leave(lab, phone, how) {
  let next = phone;
  // A real page is hidden while it closes. Without this the game reads the closing as "you're back".
  if (how !== 'kill') await freeze(phone);
  if (how === 'reload') {
    await phone.reload();
    await phone.touch('touchEnd').catch(() => {}); // a finger that was still down
  } else {
    if (how === 'kill') phone.send('Page.crash').catch(() => {}); // it never answers
    else await phone.send('Page.close');
    await sleep(600);
    next = await lab.phone({ context: phone.context });
  }
  return { phone: next, kept: await carryOn(next) };
}

async function withRun(lab, act) {
  const phone = await lab.phone();
  try {
    await newRun(phone);
    return await act(phone);
  } finally {
    await phone.close();
  }
}

const plant = (phone) => phone.run(() => { fa.game.openCloset(); fa.game.send('soil'); fa.game.send('seed'); });

// ---- V1: the five moments the line's "whenever" is tried at

const MOMENTS = {
  'mid-pour': {
    async reach(phone) {
      await plant(phone);
      await phone.run(() => fa.game.pickUp('can'));
      // The game writes at most once a second. A player's pour comes well after the last write, so this one does too.
      await phone.wait(2500);
      await phone.touch('touchStart', [await phone.find('[data-thing="pot"]')]);
      // Long enough to be well past the moment, early in a pour, when the game writes.
      await phone.wait(2500);
    },
    staged: (a) => a.water > 0.6, // the new pot starts at 0.4
    lost: (a, b) => (b.water < a.water - WATER_SLACK ? 'the water just poured' : ''),
  },
  'mid-trim': {
    async reach(phone) {
      await playUntil(phone, 'trim');
      await phone.wait(1200);
      for (let i = 0; i < 3; i += 1) {
        await phone.until(() => fa.screens.trim.state.ready);
        await phone.tap({ x: 195, y: 420 });
        await phone.wait(100);
      }
    },
    staged: (a) => a.cuts === 3,
    // The scissors come back with the harvest button, if the screen didn't.
    async again(phone) { if (!(await now(phone)).trim) { await phone.run(() => fa.game.send('cut')); await phone.wait(700); } },
    lost: (a, b) => (b.cuts < a.cuts ? `${a.cuts - b.cuts} of ${a.cuts} trim cuts` : ''),
  },
  'a half-typed name': {
    async reach(phone) {
      await phone.run(() => fa.game.send('cross')); // the tests' way to a cross of your own: breeding isn't built
      await playUntil(phone, 'naming');
      await phone.wait(1200);
      await phone.tap('.name-box');
      await phone.send('Input.insertText', { text: NAME });
    },
    staged: (a) => a.box === NAME,
    // 'cross' only lasts a sitting, so it's said again, and the bag sealed again.
    async again(phone) { if (!(await now(phone)).naming) { await phone.run(() => { fa.game.send('cross'); fa.game.send('seal'); }); await phone.wait(700); } },
    lost: (a, b) => (b.box !== a.box ? 'the half-typed name' : ''),
  },
  'a lamp drag': {
    async reach(phone) {
      await plant(phone);
      await phone.wait(1500);
      await phone.drag('[data-thing="lamp"]', 0, 90, 500, true);
    },
    staged: (a) => a.lamp < 70,
    lost: (a, b) => (Math.abs(b.lamp - a.lamp) > LAMP_SLACK ? 'the new lamp height' : ''),
  },
  'a haggle': {
    async reach(phone) { await playUntil(phone, 'haggle'); await goTo(phone, 'door'); await phone.wait(1200); },
    staged: (a) => a.caller.includes('Haggling'),
    lost: (a, b) => (b.caller !== a.caller ? 'the buyer at the door' : ''),
  },
  'a sale': {
    async reach(phone) {
      await MOMENTS['a haggle'].reach(phone);
      await phone.tap('#handbar [data-act="middle"]');
      await phone.wait(150);
    },
    staged: (a) => a.bags.length === 0 && !a.caller.includes('Haggling'),
    lost: (a, b) => (b.cents !== a.cents || b.bags.length !== a.bags.length ? 'the sale' : ''),
  },
};

async function nothingLost(lab, how, moment) {
  const first = await lab.phone();
  let second = first;
  try {
    await newRun(first);
    await moment.reach(first);
    const before = await now(first);
    if (!moment.staged(before)) throw new Error('the moment never happened');
    const back = await leave(lab, first, how);
    second = back.phone;
    if (!back.kept) return 'the whole run';
    if (moment.again) { await getUp(second); await moment.again(second); }
    const after = await now(second);
    const lost = moment.lost(before, after);
    if (lost) return lost;
    if (before.cents !== after.cents) return 'money';
    return before.minute - after.minute > BACK_SLACK ? 'part of the day' : '';
  } finally {
    if (second !== first) await second.close();
    await first.close();
  }
}

async function V1({ lab }) {
  const lost = { reload: [], close: [], kill: [] }, unstaged = [];
  // A reload and a close tell the page the same thing, so the moments take turns between them.
  const ways = (i) => [i % 2 ? 'close' : 'reload', 'kill'];
  const cases = Object.entries(MOMENTS).flatMap(([name, moment], i) => ways(i).map((how) => ({ name, moment, how })));
  const found = await pool(cases.map(({ name, moment, how }) => () => nothingLost(lab, how, moment)
    .catch((error) => { unstaged.push(`${name}: ${error.message.slice(0, 60)}`); return ''; })));
  found.forEach((what, i) => { if (what) lost[cases[i].how].push(`${what} (${cases[i].name})`); });
  const tried = Object.keys(MOMENTS).length;
  const gone = [...new Set([...lost.reload, ...lost.close])];
  // The line is about a page that closes or reloads. A browser that dies on the spot tells the page
  // nothing, so what that loses is said, and doesn't fail the line.
  const crash = lost.kill.length ? ` Only a browser that crashes on the spot loses ${lost.kill.join(', ')}.` : ' Nor does a browser that crashes.';
  if (gone.length) return { pass: false, said: `${tried} moments tried. Closing or reloading lost ${gone.join(', ')}.` };
  if (unstaged.length) return { pass: null, said: `Nothing lost where it could be tried. Couldn't stage ${unstaged[0]}` };
  return { pass: true, said: `${tried} moments (a pour, a trim, a half-typed name, a lamp drag, a haggle, a sale): closing or reloading loses nothing.${crash}` };
}

// ---- V3: phones that won't keep the run

const WARNS = /forgets|(won.t|isn.t|not|can.t|cannot)( be)? (kept|saved|keep|save)\b|out of storage|private/i;
const estimate = (quota, persisted) => `navigator.storage.estimate = async () => ({ quota: ${quota}, usage: 0 }); navigator.storage.persisted = async () => ${persisted};`;
const PHONES = {
  'blocked storage': "Object.defineProperty(window, 'localStorage', { get() { throw new DOMException('blocked', 'SecurityError'); } });",
  'full storage': "Storage.prototype.setItem = function () { throw new DOMException('full', 'QuotaExceededError'); };",
  // Every pretend phone here already is a private one to Chrome. This adds the small allowance a page could read.
  'a private tab': estimate(120e6, false),
};

async function titleWarns(lab, init) {
  const phone = await lab.phone({ init });
  try {
    await phone.wait(800);
    return await phone.run((source) => fa.open === 'title' && new RegExp(source, 'i').test(document.getElementById('full').innerText), WARNS.source);
  } finally {
    await phone.close();
  }
}

async function V3({ lab }) {
  const quiet = [];
  for (const [name, init] of Object.entries(PHONES)) if (!await titleWarns(lab, init)) quiet.push(name);
  if (await titleWarns(lab, estimate(1e11, true))) return { pass: false, said: 'The title warns that the run is not kept even on a phone with room, where it is kept.' };
  if (quiet.length) return { pass: false, said: `On a first visit the title gives no warning with ${quiet.join(' or ')}. ${3 - quiet.length} of 3 such phones are warned before playing.` };
  return { pass: true, said: 'On a first visit the title warns with blocked storage, full storage and a private tab, and not on an ordinary phone.' };
}

// ---- V4: no signal

const TYPES = { '.html': 'text/html', '.js': 'text/javascript', '.mjs': 'text/javascript', '.css': 'text/css', '.json': 'application/json', '.webmanifest': 'application/manifest+json', '.wasm': 'application/wasm', '.svg': 'image/svg+xml', '.png': 'image/png', '.webp': 'image/webp', '.avif': 'image/avif' };

// A server of this line's own, so it can be switched off for real: a service worker gets nothing either.
async function ownServer(folder) {
  const server = createServer((request, response) => {
    let path = resolve(folder, `.${request.url.split(/[?#]/)[0]}`);
    if (request.url.split(/[?#]/)[0].endsWith('/')) path = join(path, 'index.html');
    if (!path.startsWith(folder) || !isFile(path)) { response.writeHead(404).end(); return; }
    response.writeHead(200, { 'Content-Type': TYPES[extname(path)] ?? 'application/octet-stream', 'Cache-Control': 'no-store' });
    response.end(readFileSync(path));
  });
  await new Promise((done) => server.listen(0, '127.0.0.1', done));
  return { origin: `http://127.0.0.1:${server.address().port}`, off: () => { server.closeAllConnections(); server.close(); } };
}

async function V4({ lab }) {
  const server = await ownServer(lab.folder);
  const phone = await lab.phone({ open: false });
  // True once the game is up, false as soon as the browser shows its error page instead.
  const started = () => phone.until(() => (location.protocol === 'chrome-error:' ? 'error' : Boolean(window.fa) && !document.getElementById('boot')), 20000)
    .then((got) => got === true, () => false);
  try {
    await phone.send('Page.navigate', { url: `${server.origin}/index.html` });
    if (!await started()) throw new Error('The game did not load.');
    // Time for whatever keeps a copy of the page to finish.
    await phone.run(async () => { if (await navigator.serviceWorker?.getRegistration()) await navigator.serviceWorker.ready; });
    await newRun(phone);
    server.off();
    await phone.send('Network.emulateNetworkConditions', { offline: true, latency: 0, downloadThroughput: -1, uploadThroughput: -1 });
    await plant(phone);
    for (const place of ['door', 'table', 'bed', 'closet']) await goTo(phone, place);
    await phone.run(() => { for (let i = 0; i < 4; i += 1) fa.game.send('pour 250'); fa.game.send('pour end'); fa.game.send('sleep'); fa.game.send('wake'); });
    await phone.wait(1500);
    const before = await now(phone);
    if (phone.errors.length || before.day < 2) return { pass: false, said: `With the signal gone, play broke: ${(phone.errors[0] ?? 'the night never passed').slice(0, 150)}` };
    await phone.send('Page.reload');
    await sleep(500);
    if (!await started() || !await carryOn(phone)) return { pass: false, said: 'Play goes on without a signal, but a reload brings up no game: the browser shows its own error page.' };
    const after = await now(phone);
    await freeze(phone, false);
    const acts = await phone.run(() => fa.game.send('look').ok);
    const same = after.day === before.day && after.cents === before.cents && after.planted;
    return { pass: same && acts && !phone.errors.length, said: same && acts ? 'With the server off: a plant, a night and a reload all worked, and the run came back.' : 'Without a signal the game reloads, but the run does not come back as it was.' };
  } finally {
    server.off();
    await phone.close();
  }
}

// ---- V5: the home screen

async function V5({ lab }) {
  const phone = await lab.phone();
  try {
    const link = await phone.run(() => document.querySelector('link[rel="manifest"]')?.href ?? '');
    if (!link) return { pass: false, said: 'No manifest: the page gives a phone no icon, no name and no full screen for the home screen.' };
    const { data, errors } = await phone.send('Page.getAppManifest');
    let manifest = null;
    try { manifest = JSON.parse(data); } catch { /* said below */ }
    if (!manifest || errors.some((e) => e.critical)) return { pass: false, said: 'The page names a manifest that a phone cannot read.' };
    const icons = (manifest.icons ?? []).map((icon) => new URL(icon.src, link).href);
    const drawn = await phone.run((urls) => Promise.all(urls.map((url) => new Promise((done) => {
      const image = new Image();
      image.onload = () => done(image.naturalWidth > 0);
      image.onerror = () => done(false);
      image.src = url;
    }))), icons);
    const missing = [
      !(manifest.name || manifest.short_name) && 'a name',
      !drawn.includes(true) && 'an icon that loads',
      !['fullscreen', 'standalone'].includes(manifest.display) && 'full screen',
    ].filter(Boolean);
    return { pass: !missing.length, said: missing.length ? `The manifest is missing ${missing.join(', ')}.` : `The manifest has a name, an icon that loads and display "${manifest.display}".` };
  } finally {
    await phone.close();
  }
}

// ---- V6: a copy out and back in, by the game's own buttons

async function press(phone, act) {
  await phone.until((act) => { const b = document.querySelector(`[data-act="${act}"]`); return b && !b.disabled; }, 10000, act);
  await phone.tap(`[data-act="${act}"]`);
  await phone.wait(250);
}

async function V6({ lab }) {
  const from = await lab.phone(), to = await lab.phone();
  try {
    await newRun(from);
    await playUntil(from, 'sale');
    await from.tap('#pause-button');
    await press(from, 'settings');
    await from.tap('.settings-screen [data-act="tab"][data-value="About"]');
    await press(from, 'testers');
    await from.run(() => { navigator.clipboard.writeText = async (text) => { window.__copied = text; }; });
    await press(from, 'save');
    const save = await from.run(() => window.__copied ?? '');
    if (!save) return { pass: false, said: 'Copy the save puts nothing on the clipboard.' };
    const before = await now(from);
    await freeze(to);
    await press(to, 'paste');
    await to.tap('.paste');
    await to.send('Input.insertText', { text: save });
    await press(to, 'load');
    await to.wait(900);
    const after = await now(to);
    if (after.phase === 'title') return { pass: false, said: 'The game refuses the save that it copied out itself.' };
    // Where you stand, what's on screen and the count of days visited belong to the phone, not the run.
    const differs = Object.keys(before).filter((key) => !['open', 'spot', 'visits', 'box', 'cuts'].includes(key) && JSON.stringify(before[key]) !== JSON.stringify(after[key]));
    if (differs.length) return { pass: false, said: `Copied out and pasted into a new phone, the run changed: ${differs.join(', ')}.` };
    return { pass: true, said: `Copied out and pasted into a new phone by the game's own buttons: day ${after.day}, money, plant, bags, orders and texts all match.` };
  } finally {
    await from.close();
    await to.close();
  }
}

// ---- V7: saves kept from earlier versions

async function opens(lab, text) {
  const phone = await lab.phone();
  try {
    await phone.run((text) => localStorage.setItem('felonious-prototype.save', text), text);
    await phone.reload(); // as the update would: the new page finds the old save and offers Continue
    if (!await phone.find('[data-act="continue"]')) return 'no Continue';
    await phone.tap('[data-act="continue"]');
    if (!await phone.until(() => fa.view.phase !== 'title', 8000).catch(() => false)) return 'refused';
    await phone.wait(700);
    const start = await now(phone);
    await playUntil(phone, 'never', { days: start.day + 1 });
    const end = await now(phone);
    if (phone.errors.length) return phone.errors[0].slice(0, 60);
    return end.day >= start.day + 2 && end.phase !== 'evicted' ? '' : `stuck on day ${end.day}, ${end.phase}`;
  } finally {
    await phone.close();
  }
}

async function V7({ lab, repo }) {
  const folder = join(repo, 'Tools/prototype/build/old-saves');
  const names = readdirSync(folder).filter((name) => name.endsWith('.save'));
  const bad = (await Promise.all(names.map(async (name) => [name, await opens(lab, readFileSync(join(folder, name), 'utf8').trim())]))).filter(([, why]) => why);
  if (bad.length) return { pass: false, said: `${bad.length} of ${names.length} old saves fail: ${bad[0][0]} (${bad[0][1]}).` };
  return { pass: names.length ? true : null, said: `All ${names.length} saves kept from earlier versions open with Continue and play two more days.` };
}

// ---- R7: a call, a locked phone, a second tab, the Back button

// Put away in the middle of a pour: the day and the can must stand still, then go on.
const interrupted = (lab, seconds, minutes) => withRun(lab, async (phone) => {
  await MOMENTS['mid-pour'].reach(phone);
  await phone.hide();
  const before = await now(phone);
  if (!MOMENTS['mid-pour'].staged(before)) throw new Error('The pour never happened.');
  await phone.wait(seconds * 1000);
  await phone.show(minutes);
  await phone.touch('touchEnd');
  await phone.wait(700);
  const after = await now(phone);
  if (after.minute - before.minute > CLOCK_SLACK || Math.abs(after.water - before.water) > WATER_SLACK) return false;
  if (after.open === 'pause') await press(phone, 'resume');
  await phone.wait(1500);
  return (await now(phone)).minute > after.minute && !phone.errors.length;
});

const secondTab = (lab) => withRun(lab, async (first) => {
  await plant(first);
  await first.wait(1200);
  const second = await lab.phone({ context: first.context });
  try {
    await second.tap('[data-act="continue"]');
    await second.wait(1500);
    const said = await first.run(() => { const cover = document.getElementById('cover'); return cover.hidden ? '' : cover.innerText; });
    const a = await now(first);
    await first.wait(1500);
    return /another tab/i.test(said) && (await now(first)).minute === a.minute && (await now(second)).planted;
  } finally {
    await second.close();
  }
});

async function backKeeps(lab) {
  const phone = await lab.phone({ open: false });
  try {
    await phone.send('Page.navigate', { url: `${phone.origin}/style.css` }); // somewhere for Back to go
    await phone.wait(400);
    await phone.open();
    await phone.tap('[data-act="new"]');
    await phone.until(() => fa.view.phase === 'awake');
    await phone.wait(900);
    if (await phone.run(() => { window.__same = true; return history.length; }) < 2) throw new Error('Nothing for Back to go to.');
    // Once from the room and once from the pause card.
    for (const open of [false, true]) {
      if (open) { await phone.tap('#pause-button'); await phone.wait(300); }
      await phone.run(() => history.back());
      await phone.wait(1200);
      if (!await phone.run(() => window.__same === true && window.fa?.view.phase === 'awake')) return false;
    }
    return true;
  } finally {
    await phone.close();
  }
}

async function R7({ lab }) {
  const checks = {
    'a call': () => interrupted(lab, 3, 1),
    'a locked phone': () => interrupted(lab, 3, 90),
    'a second tab': () => secondTab(lab),
    'the Back button': () => backKeeps(lab),
  };
  const held = await pool(Object.values(checks));
  const bad = Object.keys(checks).filter((name, i) => !held[i]);
  if (bad.length) return { pass: false, said: `Broken by ${bad.join(', ')}. ${4 - bad.length} of 4 are handled (call, locked phone, second tab, Back).` };
  return { pass: true, said: 'In a pretend phone the day stands still through a call or a lock and goes on, a second tab is told, and Back keeps the game open.' };
}

// ---- P1: leave at any moment

const LEAVING = {
  'with the phone open': {
    async reach(phone) { await playUntil(phone, 'text'); await goTo(phone, 'table'); await phone.run(() => fa.game.open('phone')); },
    staged: (a) => a.open === 'phone',
  },
  'at the door': {
    async reach(phone) { await playUntil(phone, 'caller'); await goTo(phone, 'door'); },
    staged: (a) => a.spot === 'door' && Boolean(a.caller),
  },
  'at the scale': {
    async reach(phone) {
      await phone.run(() => { fa.game.openCloset(); fa.game.send('stash'); });
      await goTo(phone, 'table');
      await phone.run(() => { fa.game.send('size Gram'); fa.game.send('add pinch'); fa.game.open('station'); });
    },
    staged: (a) => a.open === 'station' && a.pan > 0,
  },
  asleep: {
    async reach(phone) { await plant(phone); await phone.run(() => fa.game.send('sleep')); },
    staged: (a) => a.phase === 'summary',
  },
};

// Leaves for five real minutes: put away and brought back, or closed and opened again.
const leftAndBack = (lab, { reach, staged }, closed) => withRun(lab, async (phone) => {
  await reach(phone);
  await phone.wait(1200);
  const before = await now(phone);
  if (!staged(before)) throw new Error('The moment to leave at never happened.');
  if (closed) {
    await freeze(phone);
    await phone.reload();
    if (!await carryOn(phone)) return { before, after: null };
  } else {
    await phone.hide();
    await phone.wait(800);
    await phone.show(5);
    await freeze(phone);
    await phone.wait(500);
    if ((await now(phone)).open === 'pause') await press(phone, 'resume');
  }
  return { before, after: await now(phone) };
});

async function P1({ lab }) {
  const moved = [];
  const cases = Object.entries(LEAVING).flatMap(([name, moment]) => [false, true].map((closed) => ({ name, moment, closed })));
  const left = await pool(cases.map(({ moment, closed }) => () => leftAndBack(lab, moment, closed)));
  cases.forEach(({ name, closed }, i) => {
    const { before, after } = left[i];
    const how = `${name}${closed ? ', closed' : ', put away'}`;
    if (!after) { moved.push(`${how}: run gone`); return; }
    // Asleep, the night was already over: the morning after is where you were, and no later.
    const clock = name === 'asleep' ? after.day - before.day > 1 || after.minute - before.minute > DAY : Math.abs(after.minute - before.minute) > CLOCK_SLACK;
    const place = name === 'asleep' ? !['summary', 'awake'].includes(after.phase) : after.spot !== before.spot;
    if (clock) moved.push(`${how}: clock moved`);
    else if (place) moved.push(`${how}: you're at the ${after.spot}, not the ${before.spot}`);
  });
  if (moved.length) return { pass: false, said: `${moved.length} of 8 leavings come back wrong. ${moved.slice(0, 2).join('. ')}.` };
  return { pass: true, said: 'Phone open, at the door, at the scale and asleep, put away or closed: you come back to the same place and the clock has not moved.' };
}

// ---- P6 and P7: away for a day, and for a month

const AWAY = {
  'in the first minute': async () => {},
  'a few days in': async (phone) => { await playUntil(phone, 'sale'); },
  'at bedtime': async (phone) => { await playUntil(phone, 'summary'); },
};

// Reaches a moment, then lets so many real minutes pass with the page kept or closed.
const away = (lab, reach, minutes, closed) => withRun(lab, async (phone) => {
  await reach(phone);
  await phone.wait(1200);
  const before = await now(phone);
  if (closed) {
    await freeze(phone);
    // Only the next page sees the later time: the one closing must not.
    await phone.run((ms) => sessionStorage.setItem('__ahead', __phone.ahead + ms), minutes * 60000);
    await phone.reload();
    if (!await phone.find('[data-act="continue"]')) return { before, after: null };
    await phone.tap('[data-act="continue"]');
    await phone.until(() => fa.view.phase !== 'title');
  } else {
    await phone.hide();
    await phone.show(minutes);
  }
  await phone.wait(900);
  await freeze(phone);
  return { before, after: await now(phone), visits: await phone.run(() => JSON.parse(localStorage.getItem('fa.visits'))?.days) };
});

async function P6({ lab }) {
  const nothing = [], came = [];
  const cases = Object.entries(AWAY).flatMap(([name, reach]) => [false, true].map((closed) => ({ name, reach, closed })));
  const gone = await pool(cases.map(({ reach, closed }) => () => away(lab, reach, DAY + 1, closed)));
  cases.forEach(({ name, closed }, i) => {
    const { before, after } = gone[i];
    const had = [...before.texts];
    const fresh = (after?.texts ?? []).filter((text) => { const i = had.indexOf(text); if (i < 0) return true; had.splice(i, 1); return false; });
    if (fresh.length) came.push(fresh[fresh.length - 1]);
    else nothing.push(`${name}${closed ? ' (closed)' : ''}`);
  });
  if (nothing.length) return { pass: false, said: `Back after a real day, no new text was waiting in ${nothing.length} of 6 tries: ${nothing.slice(0, 3).join(', ')}.` };
  return { pass: null, said: `A new text waited in all 6 tries, such as "${came[0].slice(0, 70).replace(/\|/g, '/').replace(/\u2014/g, ',')}". A person judges whether it belongs to the story.` };
}

async function P7({ lab }) {
  const costs = [];
  const moments = { ...AWAY, 'with an order taken': async (phone) => { await plant(phone); await playUntil(phone, 'accepted'); }, 'with a buyer at the door': async (phone) => { await playUntil(phone, 'caller'); } };
  const cases = Object.entries(moments).flatMap(([name, reach]) => [false, true].map((closed) => ({ name, reach, closed })));
  const gone = await pool(cases.map(({ reach, closed }) => () => away(lab, reach, MONTH, closed)));
  cases.forEach(({ name, closed }, i) => {
    const { before, after, visits } = gone[i];
    const how = `${name}${closed ? ' (closed)' : ''}`;
    if (!after) { costs.push(`${how}: the whole run`); return; }
    const hurt = ['cents', 'planted', 'stage', 'rent', 'bags', 'trays', 'caller'].filter((key) => JSON.stringify(before[key]) !== JSON.stringify(after[key]));
    if (before.water - after.water > WATER_SLACK) hurt.push('water');
    if (before.orders.some((order) => !after.orders.includes(order))) hurt.push('orders');
    if (after.day - before.day > (before.phase === 'summary' ? 1 : 0)) hurt.push('the day');
    if (!(visits >= before.visits)) hurt.push('days visited');
    if (hurt.length) costs.push(`${how}: ${hurt.join(', ')}`);
  });
  if (costs.length) return { pass: false, said: `Thirty real days away cost the player: ${costs.slice(0, 3).join('. ')}.` };
  return { pass: true, said: 'Thirty real days away, tried 10 ways: money, plant, rent day, bags and orders are untouched, and no count of days is reset.' };
}

export const measures = { V1, V3, V4, V5, V6, V7, R7, P1, P6, P7 };
// Its phones tell a held finger, a closed page and a clock apart by timing, so a busy computer could spoil a verdict.
export const alone = true;
