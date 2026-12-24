// Where a hint goes (the words on a thing in the room). A hint has a spot picked by hand. It stays
// there unless that would hide a quarter of a thing you can touch, its own included, or lie on
// another hint: then it takes the nearest spot that doesn't (quality line R5,
// docs/browser/mobile-quality.md). Boxes are [left, top, width, height] in the room's own units.

export const MOST_HIDDEN = 0.2; // of a thing's touch area; the quality score fails at a quarter
export const NEAR = 40;         // a moved hint stays this close to its own thing, or it reads as another's
const STEP = 4, FAR_X = 160, FAR_Y = 200;

// Every way to move a hint, the shortest first. Sideways counts for more, because a hint beside
// its thing is easier to take for the neighbour's than one above or under it.
// Listed at the first hint that has to move, not while the game is starting.
let listed = null;
function moves() {
  if (listed) return listed;
  listed = [];
  for (let dx = -FAR_X; dx <= FAR_X; dx += STEP) for (let dy = -FAR_Y; dy <= FAR_Y; dy += STEP) listed.push([dx, dy]);
  const long = ([dx, dy]) => Math.abs(dx) * 1.5 + Math.abs(dy);
  return listed.sort((a, b) => long(a) - long(b));
}

const shared = (x, y, w, h, [ox, oy, ow, oh]) => Math.max(0, Math.min(x + w, ox + ow) - Math.max(x, ox)) * Math.max(0, Math.min(y + h, oy + oh) - Math.max(y, oy));

// How far a box is from its thing: 0 where they touch.
export const gap = (x, y, w, h, [ox, oy, ow, oh]) => Math.hypot(Math.max(0, ox - x - w, x - ox - ow), Math.max(0, oy - y - h, y - oy - oh));

// `want` is the hand-picked box, `things` the touch areas, `chips` the hints already placed, `room`
// the edges a moved hint stays inside and `own` the area of the hint's own thing. Answers the box to
// draw. Where nowhere near is clear, the one near that hides the least.
export function placeChip(want, things, chips, room, own) {
  const [left, top, width, height] = want;
  const near = own ? Math.max(NEAR, gap(left, top, width, height, own)) : Infinity;
  const wrongAt = (x, y) => {
    let wrong = 0;
    for (const chip of chips) wrong += shared(x - 1, y - 1, width + 2, height + 2, chip) / (width * height);
    for (const thing of things) wrong += Math.max(0, shared(x, y, width, height, thing) / (thing[2] * thing[3]) - MOST_HIDDEN);
    return wrong;
  };
  let least = wrongAt(left, top), best = want;
  if (least === 0) return want;
  for (const [dx, dy] of moves()) {
    const x = left + dx, y = top + dy;
    if (x < room.left || x + width > room.right || y < room.top || y + height > room.bottom) continue;
    if (own && gap(x, y, width, height, own) > near) continue;
    const wrong = wrongAt(x, y);
    if (wrong === 0) return [x, y, width, height];
    if (wrong < least) { least = wrong; best = [x, y, width, height]; }
  }
  return best;
}
