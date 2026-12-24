// The signs of broken nights on the plant: new leaf among the buds, and bunches of male flowers.
// Run: node Tools/prototype/build/males.test.mjs

import assert from 'node:assert/strict';
import { plantParts } from '../web/plantshape.js';

const flowering = { stage: 'Flowering', size: 0.8, heightCm: 60, budFill: 0.6, droop: 0, yellowing: 0, tipBurn: 0, legginess: 0 };
const plain = plantParts(flowering);
assert.equal(plain.males.length, 0, 'a plant with whole nights has no male flowers');

const leafy = plantParts({ ...flowering, nightLeaves: true });
assert.ok(leafy.leaves.length > plain.leaves.length, 'a first broken night puts new leaf among the buds');
assert.ok(leafy.leaves.filter((l) => l.id.startsWith('nu')).every((l) => leafy.sprays.some((s) => s.id === l.in)), 'and each sits in a spray');

const males = plantParts({ ...flowering, maleFlowers: true, malesOpen: 0.4 });
assert.ok(males.males.length > 0 && males.males.length <= 6, 'a few bunches');
assert.ok(males.males.every((m) => !m.open), 'shut while they swell');
assert.ok(plantParts({ ...flowering, maleFlowers: true, malesOpen: 1 }).males.every((m) => m.open), 'then open');
assert.deepEqual(plantParts({ ...flowering, maleFlowers: true }).males.map((m) => m.id), males.males.map((m) => m.id), 'the same places every time');
assert.equal(plantParts({ stage: 'Vegetative', size: 0.5, heightCm: 30, maleFlowers: true }).males.length, 0, 'none before it flowers');
assert.equal(plantParts({ ...flowering, stage: 'Dead', maleFlowers: true }).males.length, 0, 'none on a dead plant');

console.log('male flowers and night leaves: all good');
