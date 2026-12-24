// Screens with nothing on them say what to do next (quality line R2): the phone before anybody has
// written, the scale with no order to fill and with an empty tray. And somebody on a keyboard who
// picks up the phone always has a button under Enter (web/phone.js, web/station.js).
//
// It opens the built page in Chrome at a small phone's size. It needs Chrome or Chromium (the one
// $CHROME names, or the usual places) and is skipped with a loud note without one, which fails the
// run when $CI is set, as budget.mjs does.
//
// Usage: node emptyscreens.test.mjs <built web folder>

import { spawn } from 'node:child_process';
import { existsSync, mkdtempSync, readFileSync, rmSync, statSync } from 'node:fs';
import { createServer } from 'node:http';
import { tmpdir } from 'node:os';
import { extname, join, resolve, sep } from 'node:path';

const folder = resolve(process.argv[2] || 'Saved/Prototype/web');
const TYPES = { '.html': 'text/html', '.js': 'text/javascript', '.mjs': 'text/javascript', '.css': 'text/css', '.json': 'application/json', '.wasm': 'application/wasm', '.svg': 'image/svg+xml' };
const isFile = (path) => { try { return statSync(path).isFile(); } catch { return false; } };
const wait = (ms) => new Promise((done) => setTimeout(done, ms));
const check = (true_, what) => { if (!true_) throw new Error(what); };
const CHROMES = [process.env.CHROME, '/usr/bin/google-chrome', '/usr/bin/google-chrome-stable', '/usr/bin/chromium', '/usr/bin/chromium-browser', '/opt/pw-browsers/chromium'];

async function inChrome(path, play) {
  const server = createServer((request, response) => {
    const name = decodeURIComponent(request.url.split(/[?#]/)[0]).replace(/\/$/, '/index.html');
    const file = resolve(folder, `.${name}`);
    if (!file.startsWith(folder + sep) || !isFile(file)) { response.writeHead(404).end(); return; }
    response.writeHead(200, { 'Content-Type': TYPES[extname(file)] ?? 'application/octet-stream' });
    response.end(readFileSync(file));
  });
  await new Promise((done) => server.listen(0, '127.0.0.1', done));
  const profile = mkdtempSync(join(tmpdir(), 'empty-chrome-'));
  const args = ['--headless=new', '--remote-debugging-port=0', `--user-data-dir=${profile}`, '--no-first-run', '--disable-gpu', '--disable-dev-shm-usage', '--mute-audio', 'about:blank'];
  if (process.getuid?.() === 0 || process.env.CI) args.unshift('--no-sandbox');
  const chrome = spawn(path, args, { detached: true, stdio: ['ignore', 'ignore', 'pipe'] });
  try {
    const address = await new Promise((done, fail) => {
      let said = '';
      setTimeout(() => fail(new Error(`Chrome wasn't ready: ${said}`)), 30000).unref();
      chrome.on('error', fail);
      chrome.stderr.setEncoding('utf8').on('data', (text) => {
        said += text;
        const found = said.match(/DevTools listening on (ws:\/\/\S+)\s/);
        if (found) done(found[1]);
      });
    });
    await play(address, `http://127.0.0.1:${server.address().port}/index.html`);
  } finally {
    try { process.kill(-chrome.pid, 'SIGKILL'); } catch { /* already gone */ }
    server.closeAllConnections();
    server.close();
    await wait(300);
    rmSync(profile, { recursive: true, force: true, maxRetries: 10, retryDelay: 100 });
  }
}

const KEYS = { Enter: { code: 'Enter', windowsVirtualKeyCode: 13, text: '\r' }, Tab: { code: 'Tab', windowsVirtualKeyCode: 9 } };

async function play(address, url) {
  const socket = new WebSocket(address);
  await new Promise((done, fail) => { socket.onopen = done; socket.onerror = fail; });
  const waiting = new Map();
  const errors = [];
  let count = 0;
  let session;
  socket.onmessage = ({ data }) => {
    const message = JSON.parse(data);
    if (message.method === 'Runtime.exceptionThrown') errors.push(message.params.exceptionDetails.exception?.description ?? message.params.exceptionDetails.text);
    if (!waiting.has(message.id)) return;
    const { done, fail } = waiting.get(message.id);
    waiting.delete(message.id);
    if (message.error) fail(new Error(message.error.message));
    else done(message.result);
  };
  const call = (method, params = {}, sessionId = session) => new Promise((done, fail) => {
    count += 1;
    waiting.set(count, { done, fail });
    socket.send(JSON.stringify({ id: count, method, params, sessionId }));
  });
  const { targetId } = await call('Target.createTarget', { url: 'about:blank' });
  session = (await call('Target.attachToTarget', { targetId, flatten: true })).sessionId;
  await call('Runtime.enable');
  await call('Emulation.setDeviceMetricsOverride', { width: 360, height: 640, deviceScaleFactor: 2, mobile: true });
  await call('Emulation.setTouchEmulationEnabled', { enabled: true, maxTouchPoints: 1 });
  await call('Page.navigate', { url });

  const page = async (code) => {
    const { result, exceptionDetails } = await call('Runtime.evaluate', { expression: code, awaitPromise: true, returnByValue: true });
    if (exceptionDetails) throw new Error(exceptionDetails.exception?.description ?? exceptionDetails.text);
    return result.value;
  };
  const when = async (code, what) => {
    for (let i = 0; i < 100; i += 1) { if (await page(code)) return; await wait(100); }
    throw new Error(`never saw ${what}`);
  };
  const press = async (name) => {
    await call('Input.dispatchKeyEvent', { type: 'keyDown', key: name, ...KEYS[name] });
    await call('Input.dispatchKeyEvent', { type: 'keyUp', key: name, ...KEYS[name] });
    await wait(500);
  };
  const tap = async (selector) => {
    await when(`Boolean(document.querySelector('${selector}')?.getBoundingClientRect().width)`, selector);
    const point = await page(`(() => { const b = document.querySelector('${selector}').getBoundingClientRect(); return { x: b.x + b.width / 2, y: b.y + b.height / 2 }; })()`);
    await call('Input.dispatchTouchEvent', { type: 'touchStart', touchPoints: [point] });
    await call('Input.dispatchTouchEvent', { type: 'touchEnd', touchPoints: [] });
    await wait(500);
  };
  const send = (command) => page(`(() => { const reply = window.fa.game.send(${JSON.stringify(command)}); return reply.ok ? '' : reply.why; })()`);
  const must = async (command) => { const why = await send(command); check(!why, `"${command}" was refused: ${why}`); };
  const words = (selector) => page(`document.querySelector('${selector}')?.innerText.replace(/\\s+/g, ' ').trim() ?? ''`);
  // The button the keyboard is on, by what it does; empty when it is on nothing you can see.
  const focused = () => page(`(() => { const on = document.activeElement; if (!on || on === document.body || !on.getClientRects().length || on.disabled) return ''; return on.dataset.act || on.dataset.thing || on.tagName; })()`);
  const open = () => page('window.fa.open');
  // Picks the phone up with Enter on the thing itself, as a keyboard player does.
  const pickUpByKey = async () => {
    await page(`window.fa.room.goTo('table', true)`);
    await when(`Boolean(document.querySelector('[data-thing="phone"]'))`, 'the phone on the table');
    await page(`document.querySelector('[data-thing="phone"]').focus()`);
    await press('Enter');
    await when(`window.fa.open === 'phone'`, 'the phone in hand');
  };
  const goalLine = () => page(`(async () => { const { nextGoal } = await import('./goals.js'); const { core, page: p, view } = window.fa; return nextGoal({ view, core, rules: core.rules, page: p }).text; })()`);

  await when('Boolean(window.fa)', 'the game');
  await tap('[data-act="new"]');
  await when(`window.fa.view?.phase === 'awake' && !window.fa.open`, 'a new run');
  await wait(1200); // past its fade

  await run('the phone before any text says what to do, and Enter puts it down', async () => {
    check(await page('window.fa.view.phone.threads.length === 0'), 'a fresh run already had a text');
    await pickUpByKey();
    const said = await words('.phone .no-texts');
    check(said.startsWith('No texts yet'), `the phone says "${said}"`);
    check(said.includes(await goalLine()), `"${said}" doesn't name the next step`);
    check(await focused() === 'down', `the keyboard is on "${await focused()}", not on Put the phone down`);
    await press('Enter');
    check(await open() === '', `Enter left "${await open()}" open`);
  });

  await run('the texts page before any text keeps a button under Enter', async () => {
    await pickUpByKey();
    await page(`document.querySelector('.phone .app.texts').focus()`);
    await press('Enter');
    check(await words('.phone .no-texts') !== '', 'the empty list has no words');
    check(await focused() === 'down', `the keyboard is on "${await focused()}"`);
    await press('Enter');
    check(await open() === '', `Enter left "${await open()}" open`);
  });

  await run('by touch, the phone takes no keyboard', async () => {
    await page(`window.fa.room.goTo('table', true)`);
    await tap('[data-thing="phone"] rect');
    await when(`window.fa.open === 'phone'`, 'the phone in hand');
    check(await page(`!document.querySelector('.phone').contains(document.activeElement)`), 'a button took the keyboard');
    await tap('.phone [data-act="down"]');
  });

  await run('a keyboard that has moved off the phone is left where it is', async () => {
    await pickUpByKey();
    await page(`document.querySelector('#spotstrip [data-spot="closet"]').focus()`);
    await wait(600);
    check(await page(`document.activeElement === document.querySelector('#spotstrip [data-spot="closet"]')`), 'the phone took the keyboard back');
    await page(`window.fa.game.close()`);
  });

  await run('the scale says where an order will come from, and an empty tray what is next', async () => {
    await must('closet');
    await must('stash');
    await page(`window.fa.game.open('station')`);
    await when(`window.fa.open === 'station'`, 'the scale');
    let said = await words('.station .orders');
    check(said === 'No orders to fill. Watch your phone for a text', `the scale says "${said}"`);
    for (let i = 0; i < 200 && !(await send('add handful')); i += 1);
    said = await words('.station .tray-tabs');
    check(said === 'Nothing left on the tray. Seal the pan, or take it back', `with buds on the pan, the tray says "${said}"`);
    await must('seal');
    await wait(400);
    said = await words('.station .tray-tabs');
    check(said === `Nothing left on the tray. ${await goalLine()}`, `the emptied tray says "${said}"`);
    await page(`window.fa.game.close()`);
  });

  await run('a text to answer is named at the scale, and Enter answers it and then puts the phone down', async () => {
    for (let i = 0; i < 2000 && !(await page(`window.fa.view.orders.some((o) => o.status === 'Texted')`)); i += 1) {
      await page(`window.fa.take(window.fa.core.tick(2000))`);
    }
    check(await page(`window.fa.view.orders.some((o) => o.status === 'Texted')`), 'nobody texted');
    await page(`window.fa.game.open('station')`);
    await when(`window.fa.open === 'station'`, 'the scale');
    const said = await words('.station .orders');
    check(/^No orders to fill\. Answer .+'s text on your phone$/.test(said), `the scale says "${said}"`);
    await page(`window.fa.game.close()`);
    // The button under the keyboard goes away without anybody pressing it: the order is answered
    // from outside the phone, as one that lapses would be. The run is put back after.
    const save = await page('window.fa.core.exportSave()');
    await pickUpByKey();
    await page(`window.fa.game.send('accept ' + window.fa.view.orders.find((o) => o.status === 'Texted').id)`);
    await wait(600);
    check(['down', 'next'].includes(await focused()), `after the page changed by itself, the keyboard is on "${await focused()}"`);
    await page(`window.fa.game.close()`);
    await page(`window.fa.take(window.fa.core.importSave(${JSON.stringify(save)}))`);
    await pickUpByKey();
    check(await focused() === 'accept', `the keyboard is on "${await focused()}", not on Accept`);
    await wait(500); // past the double-tap guard
    await press('Enter');
    check(await page(`!window.fa.view.orders.some((o) => o.status === 'Texted')`), 'Enter did not answer');
    const now = await focused();
    check(now === 'down' || now === 'next', `after answering, the keyboard is on "${now}"`);
  });

  check(!errors.length, `the page threw: ${errors[0]}`);
  socket.close();
}

let failed = 0;
async function run(name, step) {
  try {
    await step();
    console.log(`  ok  ${name}`);
  } catch (error) {
    failed += 1;
    console.log(`  WRONG  ${name}: ${error.message}`);
  }
}

const chromePath = CHROMES.filter(Boolean).find((path) => existsSync(path));
if (chromePath && typeof WebSocket === 'function') {
  await run('the built page plays it', () => inChrome(chromePath, play));
} else {
  console.log('  !! SKIPPED: no Chrome or Chromium, or a node without WebSocket');
  if (process.env.CI) failed += 1;
}

process.exit(failed ? 1 : 0);
