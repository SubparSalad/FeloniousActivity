// The tag by the grow lamp (web/parts/lamptag.js): the gap it shows is the game's own, it follows the
// lamp as it is moved, and it stays clear of the goal strip and of what stands on the shelf.
//
// Usage: node lamptag.test.mjs <built web folder> [wasm or js]

import assert from 'node:assert';
import { resolve } from 'node:path';
import { open } from './robot.mjs';
import { createCloset } from '../web/closet.js';
import lamptagPart, { lampTag, TAG } from '../web/parts/lamptag.js';

const folder = resolve(process.argv[2] || 'Saved/Prototype/web');
const call = await open(folder, process.argv[3] === 'js' ? 'sim-js.mjs' : 'sim.mjs');
const rules = JSON.parse(call('rules'));
const view = {};
const send = (line) => {
  const reply = JSON.parse(call(line));
  Object.assign(view, reply.view);
  return reply;
};
send('new 1 careful');
assert.equal(lampTag(view, rules), null, 'no tag on a shut door');
send('closet');

// Every height the lamp can be dragged to, over bare soil: the tag says it, and keeps out of the way.
const { LampMinCm: low, LampMaxCm: high, LampStepCm: step } = rules.tuning;
for (let cm = high; cm >= low; cm -= step) {
  send(`lamp ${cm}`);
  send('lamp end');
  const tag = lampTag(view, rules);
  assert.equal(tag.gap, `${cm} cm above soil`);
  assert.equal(tag.burning, false, 'bare soil does not burn');
  assert.ok(tag.y >= 102, `clear of the goal strip at ${cm} cm (${tag.y})`);
  // The shelf's soil bag begins at x 250, y 264 (closet.js): the tag passes it on the left or above.
  assert.ok(tag.x + TAG.wide <= 250 || tag.y + TAG.high <= 264, `clear of the shelf at ${cm} cm`);
  assert.ok(tag.x >= 96 && tag.x + TAG.wide <= 342, 'inside the closet');
}

// A plant, and the lamp pulled right down on it: the gap is to its top, and it says it burns.
send('soil');
send('seed');
for (let second = 0; view.pot.heightCm < 3; second += 1) {
  assert.ok(second < 3000, 'the plant never grew');
  if (view.pot.soilWater < 0.3) {
    for (let slices = 0; view.pot.soilWater < 0.6 && slices < 60; slices += 1) { send('pour 100'); send('tick 100'); }
    send('pour end');
  }
  send('tick 1000');
}
send(`lamp ${high}`);
send('lamp end');
const far = lampTag(view, rules);
assert.equal(far.gap, `${Math.floor(high - view.pot.heightCm)} cm above plant`);
assert.equal(far.burning, false);
send(`lamp ${low}`);
send('lamp end');
const near = lampTag(view, rules);
assert.ok(near.y > far.y, 'the tag comes down with the lamp');
assert.equal(view.lamp.harsh, true);
assert.equal(near.burning, true);
assert.equal(near.burn, `burning! under ${rules.lamp.burnGapCm}`);
// A tall plant holds the pictured lamp higher than the game's height: the tag stays over that one.
assert.ok(lampTag(view, rules, 214).y + TAG.high <= 214 - 28, 'over the lamp as it is pictured');

// Where the run has a timer, its "Set" chip is on the wall down from y 282 on the smallest phone: a low lamp's tag stops over it.
const timed = lampTag({ ...view, dial: {} }, rules);
assert.ok(timed.y + TAG.high <= 282 && timed.y < near.y, `over the timer's chip (${timed.y})`);

// With the lamp off nothing burns, and the tag is dimmed by the closet's own filter, the way the timer is.
const drawing = createCloset({}).build(); // before the pretend page: with one, the closet asks for its pictures
globalThis.document = { createElement: () => ({}), head: { appendChild() {} } };
const node = { attributes: {}, innerHTML: '',
  getAttribute(name) { return this.attributes[name] ?? null; }, setAttribute(name, value) { this.attributes[name] = value; } };
const root = { querySelector: () => node };
const scene = lamptagPart({}).scenes.closet({ build: () => drawing, update() {} });
assert.ok(scene.build().includes('data-part="lamptag"') && drawing.includes('id="closet-unlit"'));
scene.update(root, { view, rules });
assert.equal(node.getAttribute('filter'), 'none');
const off = { ...view, lamp: { ...view.lamp, on: false } };
scene.update(root, { view: off, rules });
assert.equal(node.getAttribute('filter'), 'url(#closet-unlit)');
assert.equal(lampTag(off, rules).burning, false);

console.log(`Lamp tag: follows the lamp from ${high} to ${low} cm, warns "${near.burn}" and dims with the lamp off.`);
