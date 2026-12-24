// The try-out's pretend core. The real rules for drying and curing are built in the C++
// simulation (docs/proposals/perfect-weed-simulator.md, slices 2 and 3). Every number here
// is a stand-in picked for feel, not the game's. The hand games only read `view` and
// send() commands, so the real core can take this file's place.

export const STANDIN = {
  hoursToDry: 12.5,     // a middling branch on the line, until the stem snaps
  lampSpeed: 2,         // the rail by the lamp dries in about half the time
  creaksFrom: 0.7,      // share of the way to dry
  crispFrom: 1.7,       // past this a stem crumbles
  touchSlow: 0.6,       // a touching branch dries this much as fast
  moldAfterHours: 8,    // of touching
  apart: 150,           // of a line 1000 wide: closer than this and two branches touch
  dryShare: 0.27,       // what's left of the wet weight
  jarHolds: 8,          // grams
  sweatPerHour: 0.3,
  airPerHour: 0.5,
};

const tenth = (x) => Math.round(x * 10) / 10;
const clamp = (x) => Math.max(0, Math.min(1, x));
const HANGING = ['line', 'lamp'];

export function createStandin() {
  let branches;
  let jars;
  let tray;
  let hour;

  function branch(id, fat, wet, done, place, at) {
    return { id, fat, wet, done, place, at, touchedHours: 0, tag: null };
  }

  // wet: how much damp is still inside (0 is dry at the snap). sweat: what has come out to
  // the surface. aired: hours of lid off past that.
  function jar(id, grams, damp, sweat) {
    return { id, grams, damp, sweat, aired: 0, lidOff: false };
  }

  function reset(state = {}) {
    hour = 0;
    branches = [
      branch(1, 1.0, 16, 0.35, 'line', 150),
      branch(2, 1.0, 14, 0.85, 'line', 500),
      branch(3, 0.9, 12, 1.05, 'line', 850),
      branch(4, 1.15, 18, 0, 'basket', 0),
      branch(5, 0.85, 11, 0, 'basket', 0),
    ];
    tray = { grams: 12, damp: state.dampTray ? 0.35 : 0 };
    jars = [jar(1, 0, 0, 0), jar(2, 6, 0, 0.75), jar(3, 7, 0.6, 0.4)];
  }

  function touching(b) {
    if (!HANGING.includes(b.place)) return [];
    return branches.filter((o) => o !== b && o.place === b.place && Math.abs(o.at - b.at) < STANDIN.apart).map((o) => o.id);
  }

  const stemOf = (done) => (done < STANDIN.creaksFrom ? 'bends' : done < 1 ? 'creaks' : done < STANDIN.crispFrom ? 'snaps' : 'crumbles');
  const gramsOf = (b) => tenth(b.wet * (1 - (1 - STANDIN.dryShare) * Math.min(1, b.done)) * (1 - 0.05 * clamp(b.done - 1)));

  function skip(hours) {
    for (let h = 0; h < hours; h += 1) {
      hour += 1;
      for (const b of branches) {
        if (!HANGING.includes(b.place)) continue;
        const close = touching(b).length > 0;
        if (close && b.done < 1) b.touchedHours += 1;
        const speed = (b.place === 'lamp' ? STANDIN.lampSpeed : 1) * (close ? STANDIN.touchSlow : 1) / b.fat;
        b.done += speed / STANDIN.hoursToDry;
      }
      for (const j of jars) {
        if (!j.grams) continue;
        if (j.lidOff) {
          const off = Math.min(j.sweat, STANDIN.airPerHour);
          j.sweat -= off;
          j.damp = Math.max(0, j.damp - STANDIN.airPerHour / 4);
          if (!off) j.aired += 1;
        } else {
          j.sweat = clamp(j.sweat + STANDIN.sweatPerHour * (0.3 + j.damp) * (j.aired ? 0.3 : 1));
        }
      }
    }
  }

  // The same three jar signs the rules will use: crisp, soft, fog.
  const surface = (j) => (!j.grams ? 'empty' : j.damp >= 0.3 ? 'fog' : j.sweat >= 0.5 ? 'soft' : 'crisp');
  const smellOf = (j) => ({ empty: '', fog: 'Sharp, like cut grass', soft: 'Muggy and sweet', crisp: j.aired >= 2 ? 'Faint' : 'Full and rich' }[surface(j)]);

  const view = () => ({
    clock: { hour },
    line: {
      apart: STANDIN.apart,
      branches: branches.map((b) => ({
        id: b.id, place: b.place, at: b.at, fat: b.fat, wetGrams: b.wet, grams: gramsOf(b),
        stem: stemOf(b.done), dryness: clamp(b.done / STANDIN.crispFrom), // for drawing droop and colour, never as a number or a bar
        touching: touching(b), moldy: b.touchedHours >= STANDIN.moldAfterHours, tag: b.tag && { ...b.tag },
      })),
    },
    tray: { grams: tenth(tray.grams), damp: tray.damp },
    jars: jars.map((j) => ({
      id: j.id, grams: tenth(j.grams), holds: STANDIN.jarHolds, pouring: j.grams > 0 && j.grams < STANDIN.jarHolds - 0.05, lidOff: j.lidOff, sign: surface(j), damp: j.sweat, aired: j.aired > 0, smell: smellOf(j),
      fog: !j.lidOff && surface(j) === 'fog' ? clamp((j.damp + j.sweat - 0.2) / 0.8) : 0,
    })),
  });

  const ok = { ok: true };
  const no = (why) => ({ ok: false, why });

  // clip <branch> line|lamp <at 0..1000> · weigh <branch> · down <branch>
  // fill <jar> <grams> · lid <jar> on|off · skip <hours> · reset [damp]
  function send(command) {
    const [verb, a, b, c] = String(command).split(' ');
    if (verb === 'skip') { skip(Number(a) || 1); return ok; }
    if (verb === 'reset') { reset({ dampTray: a === 'damp' }); return ok; }
    if (['clip', 'weigh', 'down'].includes(verb)) {
      const it = branches.find((x) => x.id === Number(a));
      if (!it || it.place === 'tray') return no('NoBranch');
      if (verb === 'clip') {
        if (!HANGING.includes(b)) return no('NoPlace');
        const at = Math.max(0, Math.min(1000, Math.round(Number(c))));
        if (!Number.isFinite(at)) return no('NoPlace');
        it.place = b;
        it.at = at;
      } else if (verb === 'weigh') {
        if (!it.tag) it.tag = { grams: gramsOf(it), hour };
      } else {
        if (!HANGING.includes(it.place)) return no('NotHung');
        const grams = gramsOf(it);
        const damp = Math.max(0, 1 - it.done);
        tray.damp = (tray.damp * tray.grams + damp * grams) / (tray.grams + grams);
        tray.grams += grams;
        it.place = 'tray';
      }
      return ok;
    }
    const j = jars.find((x) => x.id === Number(a));
    if (!j) return no('NoJar');
    if (verb === 'lid') { j.lidOff = b === 'off'; return ok; }
    if (verb === 'fill') {
      if (tray.grams <= 0.001) return no('TrayEmpty');
      if (j.grams >= STANDIN.jarHolds - 0.001) return no('JarFull');
      const grams = Math.min(Number(b) || 0, tray.grams, STANDIN.jarHolds - j.grams);
      if (grams <= 0) return no('NoAmount');
      j.damp = (j.damp * j.grams + tray.damp * grams) / (j.grams + grams);
      j.grams += grams;
      tray.grams -= grams;
      return ok;
    }
    return no('NoCommand');
  }

  reset();
  return { send, get view() { return view(); } };
}
