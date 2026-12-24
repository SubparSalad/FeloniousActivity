// The numbers behind the game's sounds, to change by hand. Nothing here is about how a sound is made:
// the files are in sounds/, listed with their sources in sounds/CREDITS.md, and every one is equally loud.
//
//   loud     how loud it is in the game, from 0 to 1. This is the balance: change it first.
//   group    which slider in Settings turns it: Cues (phone and knocks), Effects (things you do),
//            Background (room and street).
//   wander   how far each play may drift in pitch, so no two are quite alike. 0.04 is 4 in 100 either way.
//            0 for anything with a tune, or a machine that beeps the same every time.
//   gap      it stays quiet if it last played less than this many seconds ago.
//
// They load in this order after the title screen, so what you hear first comes first.

const cue = (loud, more) => ({ group: 'Cues', loud, wander: 0.02, ...more });
const act = (loud, more) => ({ group: 'Effects', loud, wander: 0.04, ...more });
const tune = (loud, more) => act(loud, { wander: 0, ...more });

export const PICKS = {
  // The first minutes
  Tap: act(0.35),
  Start: act(0.75),
  Creak: act(0.5),
  Step: act(0.32, { gap: 0.35 }),
  StepDone: tune(0.4),
  PickUp: act(0.32),
  PutDown: act(0.6),
  GrabSoil: act(0.55),
  Soil: act(0.75),
  GrabSeeds: act(0.5),
  Pat: act(0.6),
  GrabCan: act(0.5),
  Pouring: act(0.6),
  PotDrips: act(0.5),
  ChainTick: act(0.3, { gap: 0.04 }),
  Refuse: act(0.5, { wander: 0.02 }),
  PhoneBuzz: cue(0.85),
  Knock: cue(1),
  Paper: act(0.45),
  ScaleOpen: act(0.55),
  GrabJar: act(0.45),
  Buds: act(0.55),
  ScaleBeep: tune(0.4),
  Seal: act(0.65),
  GrabBag: act(0.45),
  TextPing: cue(0.45, { wander: 0 }),
  // Selling
  DoorOpen: act(0.65),
  Chain: act(0.5),
  DoorClose: act(0.85),
  Offer: act(0.55),
  Cash: act(0.65),
  Tally: tune(0.35),
  // The plant, brighter than the rest of the room
  Sprout: tune(0.55),
  Grow: tune(0.6),
  Harvest: act(0.75),
  Snip: act(0.65),
  Nick: act(0.8),
  Marker: act(0.5),
  // The day, and the two big moments
  Yawn: act(0.45, { wander: 0.03 }),
  LightsOut: act(0.7),
  DayEnd: act(0.45),
  Wake: act(0.6),
  RentPaid: tune(0.9),
  Evicted: tune(1),
};

// What is in your hand decides how picking it up sounds. Anything else is a plain PickUp.
export const GRABS = { soil: 'GrabSoil', seeds: 'GrabSeeds', can: 'GrabCan', stash: 'GrabJar', bag: 'GrabBag' };

// Each regular has a knock of their own, because the rhythm is how you know who is outside. at is when
// each knock lands, hard how hard, and pitch is the hand: a light one is higher.
export const KNOCKS = {
  Knock_Lenny: { at: [0, 0.17, 0.6], hard: [0.8, 0.75, 1], pitch: 1.04 }, // two close together, then one more
  Knock_Kai: { at: [0, 0.145, 0.285], hard: [0.85, 0.9, 1], pitch: 1.08 }, // quick and light
  Knock_Nadia: { at: [0, 0.26, 0.52], hard: [0.95, 0.95, 0.95], pitch: 0.96 }, // even, and in no hurry
  Knock_Val: { at: [0, 0.34], hard: [1, 0.55], pitch: 0.62 }, // a trolley wheel, low down
  Knock_Generic: { at: [0, 0.2, 0.4], hard: [0.85, 0.85, 1], pitch: 1 },
};

// What each part of the room sounds like: how loud a sound that runs on is while you stand there.
// opened is the closet once its door is open, and doorway the front door while a customer stands in it.
// hours is when it can be heard, from and until, and without it always (docs/audio/README.md has the day).
// All of a place together stays under 0.25, well below what your hands do, or it tires the ear.
export const PLACES = {
  LampHum: { closet: 0.06, opened: 0.12, table: 0.02, door: 0.01, bed: 0.02 },
  Fridge: { closet: 0.02, opened: 0.01, table: 0.11, door: 0.03, bed: 0.03 },
  Hall: { door: 0.09, doorway: 0.17 },
  Neighbors: { closet: 0.01, table: 0.03, door: 0.07, doorway: 0.1, bed: 0.03, hours: [17, 22] }, // everyone is home
  StreetDay: { closet: 0.01, table: 0.04, bed: 0.13, hours: [7, 20] },
  StreetNight: { table: 0.03, bed: 0.12, hours: [20, 7] },
};

// What comes by itself now and then, and how loud it is from where you stand. None of it means anything:
// a siren is always somebody else's night. Leaves needs a plant.
export const ODDS = {
  Leaves: { opened: 0.35 },
  HallSteps: { table: 0.14, door: 0.4, bed: 0.1, hours: [7, 23] },
  DoorDownHall: { closet: 0.1, table: 0.2, door: 0.4, bed: 0.15, hours: [7, 24] },
  StepsOverhead: { closet: 0.22, opened: 0.18, table: 0.3, door: 0.22, bed: 0.35, hours: [6, 24] },
  Pipes: { closet: 0.22, opened: 0.2, table: 0.3, door: 0.12, bed: 0.22, hours: [6, 23] },
  HouseCreak: { closet: 0.2, opened: 0.15, table: 0.22, door: 0.3, bed: 0.3, hours: [21, 9] },
  CarPass: { table: 0.12, bed: 0.4, hours: [20, 7] },
  SirenFar: { table: 0.08, bed: 0.22, hours: [20, 5] },
};
export const ODD_EVERY = [25, 75]; // seconds from one to the next, somewhere in between

// How loud each piece of music is. A little over the room and far under your hands. When each one plays
// is in soundmusic.js. neighbor is 4C's record, so it comes through a wall.
export const MUSIC_LOUD = { day: 0.16, night: 0.16, rent: 0.2, neighbor: 0.16 };

// The whole mix. lift turns everything up to suit a phone's speaker, ceiling is the highest a peak may
// reach (1 is the most there is), and a knock or a buzz pushes the background down to duckTo for duckFor.
export const MIX = { lift: 4.2, ceiling: 0.84, duckTo: 0.4, duckFor: 0.9 };
