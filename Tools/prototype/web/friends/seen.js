// The view is one and the same for everybody in the room. This is what one seat's screens
// draw from it: somebody else's naming box and trim stay theirs, and what they hold reads
// as taken before anybody presses it.

const HELD = { can: ['pour'], trim: ['cut'], scale: ['weigh', 'seal'] };

export function seen(view, seat) {
  const room = view?.room;
  if (!room) return view; // alone
  const another = (thing) => room[thing] && room[thing] !== seat;
  const out = { ...view };
  if (another('scale') && out.naming?.open) out.naming = { open: false, refused: false };
  if (another('trim') && out.trim?.open) out.trim = { open: false };
  if (out.can) {
    const can = { ...out.can };
    for (const [thing, keys] of Object.entries(HELD)) {
      if (another(thing)) for (const key of keys) can[key] ||= 'Taken';
    }
    out.can = can;
  }
  return out;
}

// A change of who holds what changes what these parts say to a seat.
export function touched(changed) {
  return changed?.includes('room') ? [...new Set([...changed, 'naming', 'trim', 'can'])] : changed;
}

// The line under the room's name: who is busy, and how many are asleep.
export function doing(view, seat, name = (other) => `P${other}`) {
  const room = view?.room;
  if (!room) return '';
  const lines = [];
  for (const [thing, what] of [['trim', 'is trimming'], ['scale', 'is at the scale'], ['can', 'is watering'], ['door', 'is at the door']]) {
    if (room[thing] && room[thing] !== seat) lines.push(`${name(room[thing])} ${what}`);
  }
  if (room.asleep.length) lines.push(`${room.asleep.length} of ${room.players.length} asleep`);
  return lines.join(' · ');
}
