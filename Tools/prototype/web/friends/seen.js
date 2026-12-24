// The view is one and the same for everybody in the room. This is what one seat's screens
// draw from it: somebody else's naming box and trim stay theirs, and what they hold reads
// as taken before anybody presses it.

const HELD = { can: ['pour'], lamp: ['lamp'], trim: ['cut'], scale: ['weigh', 'seal'] };

export function seen(view, seat) {
  const room = view?.room;
  if (!room) return view; // alone
  const another = (thing) => room[thing] && room[thing] !== seat;
  const out = { ...view };
  if (another('scale') && out.naming?.open) out.naming = { open: false, refused: false };
  if (another('trim') && out.trim?.open) out.trim = { open: false };
  const taken = (was) => {
    const can = { ...was };
    for (const [thing, keys] of Object.entries(HELD)) {
      if (another(thing)) for (const key of keys) can[key] = can[key] || 'Taken';
    }
    return can;
  };
  if (out.can) out.can = taken(out.can);
  if (out.pots) out.pots = out.pots.map((one) => ({ ...one, can: taken(one.can) }));
  return out;
}

// A change of who holds what changes what these parts say to a seat.
export function touched(changed) {
  return changed?.includes('room') ? [...new Set([...changed, 'naming', 'trim', 'can', 'pots'])] : changed;
}

// The line under the room's name: who is busy, and how many are asleep.
export function doing(view, seat, name = (other) => `P${other}`) {
  const room = view?.room;
  if (!room) return '';
  const lines = [];
  for (const [thing, what] of [['trim', 'is trimming'], ['scale', 'is at the scale'], ['can', 'is watering'], ['lamp', 'has the lamp'], ['door', 'is at the door']]) {
    if (room[thing] && room[thing] !== seat) lines.push(`${name(room[thing])} ${what}`);
  }
  if (room.asleep.length) lines.push(`${room.asleep.length} of ${room.players.length} asleep`);
  return lines.join(' · ');
}

// What to say when this player's screen has left the scale or the door they still hold.
export function walkedOff(view, seat, screen, spot) {
  const room = view?.room;
  if (!room || view.phase !== 'awake') return [];
  const lines = [];
  if (room.scale === seat && screen !== 'station' && screen !== 'naming') lines.push('letgo scale');
  if (room.door === seat && spot !== 'door' && view.door?.caller?.status !== 'Haggling') lines.push('letgo door');
  return lines;
}
