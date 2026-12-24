// The name stake in the pot (web/parts/planttag.js): it names both packets as the game does, has real
// lengths for every stage, and is only a thing to tap when it can't take a tap meant for something else.
//
// Usage: node planttag.test.mjs <built web folder> [wasm or js]

import assert from 'node:assert';
import { readFileSync } from 'node:fs';
import { resolve } from 'node:path';
import { open } from './robot.mjs';
import planttag, { stakeArt, tagFacts } from '../web/parts/planttag.js';

const folder = resolve(process.argv[2] || 'Saved/Prototype/web');
const engine = process.argv[3] === 'js' ? 'js' : '';

const call = await open(folder, engine ? 'sim-js.mjs' : 'sim.mjs');
const rules = JSON.parse(call('rules'));

// The stages the game can send, read from where it names them.
const source = readFileSync(new URL('../core/GameView.cpp', import.meta.url), 'utf8');
const naming = source.slice(source.indexOf('FGame::StageRow'), source.indexOf('// ---- The reply'));
const stages = [...naming.matchAll(/return "(\w+)";/g)].map((found) => found[1]);
assert.ok(stages.length >= 7, `the game's stages were found (${stages.join(', ')})`);

// Both packets, every stage.
// The last two are the loose seeds, which only the Sandbox gives out (loose-seeds.test.mjs).
assert.deepEqual(rules.seeds.map((seed) => seed.displayName), ['Northern Lights Auto', 'Maui Wowie', 'Afghan Kush', 'Bagseed']);
for (const seed of rules.seeds) {
  for (const stage of stages) {
    const facts = tagFacts({ strain: seed.strain, stage }, rules.seeds);
    assert.equal(facts.name, seed.displayName);
    assert.ok(facts.stage && facts.length, `${seed.displayName} has words for ${stage}`);
    assert.ok(facts.strain.includes(seed.displayName.replace(/ Auto$/, '')), `${seed.displayName} has its own record`);
  }
}
// Only a plant that flowers by light can be kept in leafy growth.
const [auto, maui] = rules.seeds.map((seed) => tagFacts({ strain: seed.strain, stage: 'Vegetative' }, rules.seeds).length);
assert.match(auto, /can’t be held/);
assert.match(maui, /as long as they choose/);

for (const word of 'Northern Lights Auto'.split(' ')) assert.ok(stakeArt('Northern Lights Auto').includes(`>${word}</text>`), word);

// In the closet: the stake is drawn over the pictures, and dimmed with the lamp off.
let opened = '';
const part = planttag({ game: { open: (name) => { opened = name; } } });
const scene = part.scenes.closet({ build: () => '', update() {}, things: () => [{ id: 'pot' }, { id: 'lamp' }] });
const drawn = { attributes: {}, getAttribute(name) { return this.attributes[name] ?? null; }, setAttribute(name, value) { this.attributes[name] = value; }, innerHTML: '' };
const root = { querySelector: () => drawn };
const ui = (pot = {}, page = {}, more = {}) => ({
  view: { closet: { opened: true }, lamp: { on: true }, pot: { planted: true, strain: rules.seeds[0].strain, stage: 'Seedling', ...pot }, ...more },
  page, rules,
});

scene.update(root, ui());
assert.ok(drawn.innerHTML.includes('Northern'), 'drawn once something is planted');
assert.equal(drawn.attributes.filter, 'none');
scene.update(root, ui({}, {}, { lamp: { on: false } }));
assert.equal(drawn.attributes.filter, 'url(#closet-unlit)', 'dark with the lamp off');

const ids = (state) => scene.things(state).map((thing) => thing.id);
// After the pot, whose place reaches up the plant and over the label, and before the lamp, which wins.
assert.deepEqual(ids(ui()), ['pot', 'planttag', 'lamp']);
assert.deepEqual(ids(ui({ planted: false, strain: '', stage: '' })), ['pot', 'lamp'], 'no stake in an empty pot');
assert.deepEqual(ids(ui({}, { held: 'can' })), ['pot', 'lamp'], 'nothing to tap with full hands');
assert.deepEqual(ids(ui({}, { pouring: true })), ['pot', 'lamp']);
assert.deepEqual(ids(ui({}, {}, { closet: { opened: false } })), ['pot', 'lamp']);
scene.things(ui()).find((thing) => thing.id === 'planttag').onTap();
assert.equal(opened, 'planttag');

console.log('  ✓ The name stake reads right for both packets at every stage.');
