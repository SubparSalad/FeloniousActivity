// Drives the built try-out page on an upright phone with real touch events.
//   const phone = await openPhone([360, 640], 'loupe');   // or 'feed'
//   await phone.touch.drag([x1, y1], [x2, y2], 400);
//   const problems = await phone.misfits();               // [] when everything fits
//   await phone.close();
import { execFileSync } from 'node:child_process';
import { mkdtempSync } from 'node:fs';
import { readFile } from 'node:fs/promises';
import { createServer } from 'node:http';
import { createRequire } from 'node:module';
import { tmpdir } from 'node:os';
import path from 'node:path';
import { fileURLToPath } from 'node:url';

const { chromium } = createRequire(import.meta.url)('playwright');
const HERE = path.dirname(fileURLToPath(import.meta.url));
const TYPES = { '.html': 'text/html', '.js': 'text/javascript', '.css': 'text/css' };

export const PHONES = [[320, 568], [360, 640], [375, 667], [390, 844]];

let built = '';
function build() {
  if (!built) {
    built = mkdtempSync(path.join(tmpdir(), 'tryout-'));
    execFileSync('bash', [path.join(HERE, 'build.sh'), built], { stdio: 'ignore' });
  }
  return built;
}

export async function openPhone([width, height], tab = 'loupe') {
  const folder = build();
  const server = createServer(async (request, response) => {
    const name = path.basename(new URL(request.url, 'http://x').pathname) || 'index.html';
    try {
      const body = await readFile(path.join(folder, name));
      response.writeHead(200, { 'content-type': TYPES[path.extname(name)] || 'application/octet-stream' });
      response.end(body);
    } catch {
      response.writeHead(name === 'favicon.ico' ? 204 : 404);
      response.end();
    }
  });
  await new Promise((done) => server.listen(0, '127.0.0.1', done));
  const browser = await chromium.launch();
  const context = await browser.newContext({ viewport: { width, height }, isMobile: true, hasTouch: true, deviceScaleFactor: 2 });
  const page = await context.newPage();
  const errors = [];
  page.on('pageerror', (error) => errors.push(String(error)));
  page.on('console', (message) => { if (message.type() === 'error') errors.push(message.text()); });
  await page.goto(`http://127.0.0.1:${server.address().port}/index.html#${tab}`);
  const cdp = await context.newCDPSession(page);
  const send = (type, at) => cdp.send('Input.dispatchTouchEvent', { type, touchPoints: at ? [{ x: at[0], y: at[1] }] : [] });
  const wait = (ms) => page.waitForTimeout(ms);
  const touch = {
    down: (at) => send('touchStart', at),
    move: (at) => send('touchMove', at),
    up: () => send('touchEnd'),
    cancel: () => send('touchCancel'),
    async tap(at) { await touch.down(at); await wait(40); await touch.up(); },
    async hold(at, ms) { await touch.down(at); await wait(ms); await touch.up(); },
    async drag(from, to, ms = 300, lift = true) {
      await touch.down(from);
      const steps = Math.max(2, Math.round(ms / 16));
      for (let i = 1; i <= steps; i += 1) {
        await touch.move([from[0] + ((to[0] - from[0]) * i) / steps, from[1] + ((to[1] - from[1]) * i) / steps]);
        await wait(16);
      }
      if (lift) await touch.up();
    },
  };
  // The middle of the first element a selector finds.
  const middle = async (selector) => {
    const box = await page.locator(selector).first().boundingBox();
    if (!box) throw new Error(`nothing on screen for ${selector}`);
    return [box.x + box.width / 2, box.y + box.height / 2];
  };
  // What doesn't fit: a sideways scroll, a button off the phone, under another thing or too small to hit.
  const misfits = () => page.evaluate(() => {
    const found = [];
    if (document.documentElement.scrollWidth > innerWidth) found.push(`page is ${document.documentElement.scrollWidth}px wide`);
    for (const button of document.querySelectorAll('button')) {
      const box = button.getBoundingClientRect();
      if (!box.width || !box.height || getComputedStyle(button).visibility === 'hidden') continue;
      const name = button.textContent.trim() || button.getAttribute('aria-label') || button.className;
      if (box.left < -0.5 || box.right > innerWidth + 0.5 || box.top < -0.5 || box.bottom > innerHeight + 0.5) found.push(`"${name}" is off the screen`);
      else {
        const top = document.elementFromPoint(box.left + box.width / 2, box.top + box.height / 2);
        if (top && top !== button && !button.contains(top)) found.push(`"${name}" is covered by ${top.className || top.tagName}`);
      }
      if (box.height < 39.5 || box.width < 39.5) found.push(`"${name}" is only ${Math.round(box.width)}x${Math.round(box.height)}`);
    }
    return found;
  });
  return {
    page, errors, touch, middle, misfits, wait,
    async close() { await browser.close(); server.close(); },
  };
}
