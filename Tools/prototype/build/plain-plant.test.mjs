// The plain drawing that stands in while the plant's pictures load shows male flowers and a
// waiting plant's two white hairs.
// Run: node Tools/prototype/build/plain-plant.test.mjs

import assert from 'node:assert/strict';

const { drawPlant } = await import('../web/plant.js');
const count = (svg, name) => svg.split(`class="${name}"`).length - 1;
const look = { stage: 'Flowering', size: 0.8, heightCm: 40, budFill: 0.4 };
const draw = (more) => drawPlant({ ...look, ...more }).svg;

assert.equal(count(draw(), 'male-flowers'), 0, 'none on a plant whose nights are fine');
const shut = draw({ maleFlowers: true, malesOpen: 0.5 });
assert.equal(count(shut, 'male-flowers'), 6, 'six bunches, as on the live plant');
assert.notEqual(draw({ maleFlowers: true, malesOpen: 1 }), shut, 'open ones look different');
assert.equal(count(draw({ maleFlowers: true, budFill: 0 }), 'male-flowers') > 0, true, 'they show before there are side buds');
assert.equal(count(draw({ maleFlowers: true, stage: 'Dead' }), 'male-flowers'), 0, 'not on a dead plant');

const growing = { stage: 'Vegetative', budFill: 0 };
assert.equal(count(draw(growing), 'white-hairs'), 0, 'no hairs before the plant waits');
assert.equal(count(draw({ ...growing, waitingForNight: true }), 'white-hairs'), 1, 'two white hairs while it waits');
assert.equal(count(draw({ waitingForNight: true }), 'white-hairs'), 0, 'gone once it flowers');

console.log('plain plant: male flowers and white hairs are drawn');
