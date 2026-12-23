// The buttons that are held (web/dom.js): Add and Take back at the scale, which keep going
// (wireRepeat), and the seal, which has to fill first (wireHold). Which event comes when is the browser's business, so each press is played here as the
// browser would send it, with a clock that this test turns by hand.
//
// Usage: node repeat.test.mjs <built web folder>

import { pathToFileURL } from 'node:url';
import { resolve } from 'node:path';
import { mock } from 'node:test';

const folder = resolve(process.argv[2] || 'Saved/Prototype/web');
mock.timers.enable({ apis: ['setTimeout'] });
globalThis.window = new EventTarget();
globalThis.document = new EventTarget();
let now = 0; // the page's clock, which runs on while the page is away
Object.defineProperty(globalThis, 'performance', { value: { now: () => now } });
let frames = []; // and its frames, which don't
globalThis.requestAnimationFrame = (step) => { frames.push(step); return step; };
globalThis.cancelAnimationFrame = (step) => { frames = frames.filter((one) => one !== step); };
const { wireHold, wireRepeat } = await import(pathToFileURL(`${folder}/dom.js`));

const DELAY = 300;
const EVERY = 200;
const BUDS = 1000;

let button;
let hold;
let steps = 0;
let left = BUDS; // the tray: a step is refused when it's empty
let refused = 0;

// A millisecond at a time: the mock clock would start a repeat's next wait at the end of a longer jump.
const wait = (ms) => { for (let i = 0; i < ms; i += 1) mock.timers.tick(1); };
// The browser shows an event to the document on its way down to the button.
const fire = (type, more = {}) => {
  for (const target of [document, button]) target.dispatchEvent(Object.assign(new Event(type), { button: 0, pointerId: 1, detail: 1, ...more }));
};
const elsewhere = (target, type) => target.dispatchEvent(Object.assign(new Event(type), { button: 0, pointerId: 2 }));
const press = () => fire('pointerdown');
const lift = () => { fire('pointerup'); fire('click'); };
const key = (name) => { fire('keydown', { key: name }); if (name === 'Enter') fire('click', { detail: 0 }); };
const keyUp = (name) => { fire('keyup', { key: name }); if (name === ' ') fire('click', { detail: 0 }); };

let bad = 0;
let count = 0;
function test(name, play) {
  button = Object.assign(new EventTarget(), { captured: true, hasPointerCapture: () => button.captured, releasePointerCapture: () => { button.captured = false; } });
  steps = 0;
  left = BUDS;
  refused = 0;
  hold = wireRepeat(button, {
    delay: () => DELAY,
    every: () => EVERY,
    onStep: () => {
      if (left <= 0) { refused += 1; return false; }
      left -= 1;
      steps += 1;
      return true;
    },
  });
  count += 1;
  try {
    play();
  } catch (error) {
    bad += 1;
    console.log(`  WRONG  ${name}: ${error.message}`);
  }
  hold.stop();
}
const is = (wanted, what) => { if (steps !== wanted) throw new Error(`${what}: ${steps} grabs, expected ${wanted}`); };

test('a tap is one grab', () => { press(); wait(90); is(0, 'before the finger lifts'); lift(); is(1, 'after'); wait(5000); is(1, 'later'); });
test('five quick taps are five', () => { for (let i = 0; i < 5; i += 1) { press(); wait(60); lift(); wait(60); } is(5, 'after'); });
test('a slow tap is still one', () => { press(); wait(DELAY + EVERY - 1); lift(); wait(5000); is(1, 'after'); });
test('holding keeps adding, and lifting ends it', () => {
  press();
  wait(DELAY + 3 * EVERY);
  is(4, 'held');
  lift();
  is(4, 'the click after a hold adds nothing');
  wait(5000);
  is(4, 'later');
});
test('a tap right after a hold counts', () => { press(); wait(DELAY); lift(); press(); wait(50); lift(); is(2, 'after'); });
test('a tap counts after a hold whose click never came', () => { press(); wait(DELAY); fire('pointerup'); press(); wait(50); lift(); is(2, 'after'); });
test('a finger that slides off lets go, and coming back adds nothing', () => {
  press();
  if (button.captured) throw new Error('the browser still tells the button that the finger is on it');
  wait(DELAY);
  button.dispatchEvent(new Event('pointerleave'));
  wait(5000);
  is(1, 'off the button');
  lift();
  is(1, 'back on it and lifted');
});
test('a touch that turns into a scroll adds nothing', () => { press(); wait(100); fire('pointercancel'); wait(5000); is(0, 'after'); });
for (const [what, stop] of [
  ['the page losing focus', () => elsewhere(window, 'blur')],
  ['leaving the page', () => elsewhere(document, 'visibilitychange')],
  ['a press somewhere else', () => elsewhere(document, 'pointerdown')],
  ['the screen closing', () => hold.stop()],
]) test(`${what} ends a hold`, () => { press(); wait(DELAY + EVERY); is(2, 'held'); stop(); wait(5000); is(2, 'after'); });
test('an empty tray ends it, and says so once', () => {
  left = 2;
  press();
  wait(5000);
  is(2, 'held');
  if (refused !== 1) throw new Error(`refused ${refused} times`);
});
test('Enter held on an empty tray says so once', () => {
  left = 0;
  key('Enter');
  wait(5000);
  if (refused !== 1) throw new Error(`refused ${refused} times`);
});
test('a screen that closes in the middle of a grab stays closed', () => {
  button = Object.assign(new EventTarget(), { hasPointerCapture: () => false });
  const other = wireRepeat(button, { delay: () => DELAY, every: () => EVERY, onStep: () => { steps += 1; other.stop(); return true; } });
  press();
  wait(5000);
  is(1, 'after');
});
test('the other mouse buttons do nothing', () => { fire('pointerdown', { button: 2 }); wait(5000); is(0, 'held'); });
test('Enter is one grab at once, and keeps adding while it is down', () => {
  key('Enter');
  is(1, 'pressed');
  wait(DELAY + EVERY - 1);
  is(1, 'before the hold');
  for (let i = 0; i < 40; i += 1) { fire('keydown', { key: 'Enter', repeat: true }); wait(10); }
  is(3, 'held, with the repeats a keyboard sends');
  keyUp('Enter');
  wait(5000);
  is(3, 'after');
});
test('Space is one grab when it comes up', () => { key(' '); wait(80); is(0, 'down'); keyUp(' '); is(1, 'up'); wait(5000); is(1, 'later'); });
test('Space held keeps adding, and coming up adds nothing', () => { key(' '); wait(DELAY + 2 * EVERY); is(2, 'held'); keyUp(' '); wait(5000); is(2, 'after'); });
test('the keyboard moving on ends it', () => { key('Enter'); wait(DELAY + EVERY); is(2, 'held'); button.dispatchEvent(new Event('blur')); wait(5000); is(2, 'after'); });
test('other keys do nothing', () => { key('a'); wait(5000); is(0, 'held'); });
test('a click from a screen reader or a voice is one grab', () => { fire('click', { detail: 0 }); is(1, 'after'); });

// The seal: it counts once, when the ring is full, and never by itself.
const SEAL = 700;
function sealTest(name, play) {
  let seals = 0;
  button = Object.assign(new EventTarget(), { isConnected: true, closest: () => null, querySelector: () => null, style: { setProperty() {} } });
  wireHold(button, { ms: () => SEAL, settings: { holdMode: () => 'Hold' }, onDone: () => { seals += 1; } });
  frames = [];
  count += 1;
  try {
    play((wanted, what) => { if (seals !== wanted) throw new Error(`${what}: sealed ${seals} times, expected ${wanted}`); });
  } catch (error) {
    bad += 1;
    console.log(`  WRONG  ${name}: ${error.message}`);
  }
}
const look = (ms) => { for (let i = 0; i < ms; i += 20) { now += 20; const due = frames; frames = []; for (const step of due) step(); } };
sealTest('held until it is full, it seals once', (is_) => { press(); look(SEAL - 40); is_(0, 'nearly full'); look(100); is_(1, 'full'); look(3000); is_(1, 'still held'); lift(); is_(1, 'after'); });
sealTest('let go too early, it seals nothing', (is_) => { press(); look(300); lift(); look(3000); is_(0, 'after'); });
sealTest('leaving the page in the middle lets go of it', (is_) => { press(); look(300); elsewhere(document, 'visibilitychange'); now += 60000; look(3000); is_(0, 'back again'); });
sealTest('so does another window in front', (is_) => { press(); look(300); elsewhere(window, 'blur'); look(3000); is_(0, 'after'); });
sealTest('and a card that takes the scale away', (is_) => { press(); look(300); button.isConnected = false; look(3000); is_(0, 'after'); });

if (bad) {
  console.log(`FAILED: ${bad} of ${count} presses.`);
  process.exit(1);
}
console.log(`OK: ${count} ways to press Add and to hold the seal, by finger, mouse and keyboard.`);
