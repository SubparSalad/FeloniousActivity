// The moments that fill the screen (web/bigmoments.js): which sale gets one, how full the jar on the
// windowsill is drawn, and whether every picture the lists name is there. How it all looks takes a
// phone and eyes.
//
// Usage: node bigmoments.test.mjs <built web folder>

import { deepStrictEqual } from 'node:assert';
import { existsSync, readFileSync } from 'node:fs';
import { pathToFileURL } from 'node:url';
import { resolve } from 'node:path';

const folder = resolve(process.argv[2] || 'Saved/Prototype/web');

// stage.js and settings.js touch the page as they load. Nothing else in here needs one.
globalThis.document = { createElement: () => ({}), head: { appendChild(link) { link.onload?.(); } }, documentElement: { classList: { contains: () => false, toggle() {} }, style: { setProperty() {} } }, addEventListener() {} };
const load = (name) => import(pathToFileURL(`${folder}/${name}`));
const { jarQuarters, saleKind, soldOrders } = await load('bigmoments.js');
const room = (await load('pictures/moments-room.js')).default;
const hall = (await load('pictures/moments-hall.js')).default;
const check = (true_, what) => { if (!true_) throw new Error(what); };

const tests = {
  'the jar on the windowsill shows any money at all, and is full at the rent'() {
    deepStrictEqual([0, -5, 1, 2400, 4000, 8000, 12000, 16000, 99999].map((cash) => jarQuarters(cash, 16000)), [0, 0, 1, 1, 1, 2, 3, 4, 4]);
    check(jarQuarters(500, 0) === 4, 'no rent at all: a jar with money in it is full');
  },

  'the first sale ever, and the first of bud you grew, each get one moment'() {
    const of = (sold, everSold, ownBud, ownShown) => saleKind({ sold, everSold, ownBud, ownShown });
    check(of(1, false, false, false) === 'first', 'the very first sale');
    check(of(1, false, true, false) === 'first', 'the very first sale is of your own bud: it is the first sale');
    check(of(1, true, false, false) === '', 'a new run of somebody who has sold before');
    check(of(4, false, false, false) === '', 'the fourth sale');
    check(of(4, true, true, false) === 'own', 'the first of your own');
    check(of(5, true, true, true) === '', 'already shown');
  },

  'sales are counted from the orders on the phone'() {
    check(soldOrders(undefined) === 0, 'no view yet');
    const order = (status) => ({ order: { status } });
    check(soldOrders({ phone: { threads: [{ entries: [order('Sold'), order('Missed'), {}] }, { entries: [order('Sold')] }] } }) === 2, 'two sold');
  },

  'every picture the lists name is there, and what lies on a picture lies inside it'() {
    const { night, sale } = room;
    const { rent, evicted } = hall;
    const files = [night.plate, night.jar.file, sale.plate, sale.after.file, sale.notes.file, rent.plate, rent.dark, rent.envelope.file, evicted.plate, evicted.off, evicted.open];
    for (const file of files) check(existsSync(`${folder}/pictures/${file}`), `pictures/${file} is missing`);
    for (const [name, box] of Object.entries({ jar: night.jar.box, after: sale.after.box, envelope: rent.envelope.box })) {
      check(box.x >= 0 && box.y >= 0 && box.x + box.w <= 100 && box.y + box.h <= 100, `${name} lies outside its picture`);
    }
    check(rent.foot < rent.envelope.box.y, 'the envelope lies in front of the door, and goes up to it');
  },

  'the moments are fetched after the first touch, never with the start'() {
    const code = readFileSync(`${folder}/bigmoments.js`, 'utf8');
    check(!/^import .*pictures\//m.test(code), 'a list of pictures is imported at the top');
    check(/import\('\.\/pictures\/moments-room\.js'\)/.test(code), 'the lists are imported when needed');
  },
};

let failed = 0;
for (const [name, run] of Object.entries(tests)) {
  try { run(); console.log(`  ok: ${name}`); } catch (error) { failed += 1; console.log(`  FAILED: ${name}\n    ${error.message}`); }
}
console.log(`bigmoments: ${Object.keys(tests).length - failed} of ${Object.keys(tests).length} passed`);
process.exit(failed ? 1 : 0);
