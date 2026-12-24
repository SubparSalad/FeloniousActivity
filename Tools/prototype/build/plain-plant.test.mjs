// The plain drawing that stands in while the plant's pictures load shows male flowers and a
// waiting plant's two white hairs, and buds that are solid from bottom to top.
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

// A bud is one solid shape: no wall shows through between its bottom and top calyx. Its filled
// shapes are the calyx ellipses and the core path under them (an M, some Q curves and a Z).
const inEllipse = ([x, y], [cx, cy, rx, ry]) => ((x - cx) / rx) ** 2 + ((y - cy) / ry) ** 2 <= 1;
const inPath = ([x, y], points) => points.reduce((inside, [ax, ay], i) => {
  const [bx, by] = points.at(i - 1);
  return (ay > y) !== (by > y) && x < ax + ((y - ay) / (by - ay)) * (bx - ax) ? !inside : inside;
}, false);
const outline = (d) => {
  const points = [];
  for (const [, command, rest] of d.matchAll(/([MQ])([^MQZ]+)/g)) {
    const n = rest.trim().split(/[ ,]+/).map(Number);
    if (command === 'M') { points.push([n[0], n[1]]); continue; }
    const [x0, y0] = points.at(-1);
    for (let t = 0.1; t < 1.01; t += 0.1) {
      points.push([(1 - t) ** 2 * x0 + 2 * (1 - t) * t * n[0] + t * t * n[2], (1 - t) ** 2 * y0 + 2 * (1 - t) * t * n[1] + t * t * n[3]]);
    }
  }
  return points;
};
function gapsInBuds(svg) {
  let gaps = 0;
  const buds = svg.split('<g class="bud">').slice(1);
  for (const one of buds) {
    const ellipses = [...one.matchAll(/<ellipse cx="([-\d.]+)" cy="([-\d.]+)" rx="([-\d.]+)" ry="([-\d.]+)"/g)]
      .map((m) => m.slice(1).map(Number));
    const core = one.match(/class="bud-core" d="([^"]+)"/);
    const shape = core ? outline(core[1]) : [];
    for (let i = 1; i < ellipses.length; i += 1) {
      for (let t = 0; t <= 1; t += 0.05) {
        const at = [0, 1].map((k) => ellipses[i - 1][k] + (ellipses[i][k] - ellipses[i - 1][k]) * t);
        if (!ellipses.some((e) => inEllipse(at, e)) && !inPath(at, shape)) gaps += 1;
      }
    }
  }
  return { buds: buds.length, gaps };
}
for (const budFill of [0.1, 0.5, 1, 1.2]) {
  for (const heightCm of [20, 40, 80, 130]) {
    const found = gapsInBuds(draw({ stage: budFill < 1 ? 'Flowering' : 'Ripe', size: 1, heightCm, budFill }));
    assert.ok(found.buds > 1, 'a top bud and side buds are drawn');
    assert.equal(found.gaps, 0, `no gaps in a bud (budFill ${budFill}, ${heightCm} cm)`);
  }
}

console.log('plain plant: male flowers, white hairs and solid buds are drawn');
