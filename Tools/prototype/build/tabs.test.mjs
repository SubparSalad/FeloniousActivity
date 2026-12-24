// The row of places (web/room.js): which tab is lit after a press, and after a finger has slid the room.
// The room waits a moment after its last movement and then lights the tab of the place it stands at. A
// newer press must call that wait off, or the lit tab jumps back to the place before. It's played on a
// small stand-in page, with a clock that this test turns by hand.
//
// Usage: node tabs.test.mjs <built web folder>

import { deepStrictEqual } from 'node:assert';
import { pathToFileURL } from 'node:url';
import { resolve } from 'node:path';
import { mock } from 'node:test';

const folder = resolve(process.argv[2] || 'Saved/Prototype/web');
mock.timers.enable({ apis: ['setTimeout'] });

// ---- The stand-in page: only what building the room and turning in it ask of a page

function el() {
  const attributes = {}, listeners = {};
  return {
    children: [], dataset: {}, listeners, attributes, style: { setProperty() {} },
    appendChild(child) { this.children.push(child); return child; },
    setAttribute(name, value) { attributes[name] = String(value); },
    removeAttribute(name) { delete attributes[name]; },
    addEventListener(type, run) { listeners[type] = run; },
  };
}
globalThis.document = { createElement: el, createElementNS: el, documentElement: { classList: { contains: () => false } } };
globalThis.ResizeObserver = class { observe() {} };
globalThis.window = { ResizeObserver };

const { createRoom } = await import(pathToFileURL(resolve(folder, 'room.js')));
const WIDE = 390;
const host = Object.assign(el(), { parentElement: el(), clientWidth: WIDE, scrollLeft: 0, scrollTo() {} });
const strip = el();
const scenes = ['door', 'table', 'closet'].map((id) => ({ id, name: id, icon: '', build: () => '' }));
const told = [];
const room = createRoom({ host, strip, scenes, settings: {}, onSpot: (id) => told.push(id) });
scenes.forEach((scene, index) => { host.children[index].offsetLeft = index * WIDE; });

const lit = () => strip.children.filter((tab) => tab.attributes['aria-current']).map((tab) => tab.dataset.spot);
// The room has slid to here, as the browser would say it.
const slid = (left) => { host.scrollLeft = left; host.listeners.scroll(); };

room.goTo('table');
slid(WIDE); // the slide to the table is over, and the wait after it has begun
mock.timers.tick(60);
room.goTo('closet'); // pressed before the wait is up: the closet's slide hasn't moved yet
mock.timers.tick(200);
deepStrictEqual(lit(), ['closet'], 'the wait left over from the slide before lit the old tab again');
deepStrictEqual(told, ['table', 'closet'], 'the game was told of a place nobody went to');

slid(2 * WIDE);
mock.timers.tick(200);
slid(0); // a finger slides the room back to the door
mock.timers.tick(200);
deepStrictEqual(lit(), ['door'], 'a finger that slid the room no longer lights the tab');
deepStrictEqual(room.spot, 'door');

console.log('The lit tab follows the newest press, and the finger.');
