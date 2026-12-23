// What the listening page offers, in the order you meet it in the game. Each line is a sound's name in
// web/sound-picks.js and what it is for. "place" lines start what a part of the room sounds like.

export const GROUPS = [
  ['The first minutes', [
    ['Start', 'You come in and lock the door'], ['Creak', 'The closet door'], ['Step', 'Walking to another part of the room'], ['StepDone', 'A step ticked off'],
    ['GrabSoil', 'Lifting the soil bag'], ['Soil', 'Filling the pot'], ['GrabSeeds', 'The seed packet'], ['Pat', 'Patting the seed in'],
    ['GrabCan', 'The watering can'], ['PotDrips', 'Water dripping under the pot'], ['ChainTick', "The lamp's chain, one notch"], ['PutDown', 'Setting something down'],
  ]],
  ['The scale and the bags', [
    ['ScaleOpen', 'Sitting down at the scale'], ['GrabJar', 'The stash jar'], ['Buds', 'A bud on the scale'], ['ScaleBeep', 'The scale has settled'],
    ['Seal', 'Sealing a bag'], ['GrabBag', 'Picking up a bag'],
  ]],
  ['The phone and the door', [
    ['PhoneBuzz', 'A text, with the phone on the table'], ['TextPing', 'A text, with the phone in your hand'],
    ['Knock:Knock_Lenny', "Lenny's knock"], ['Knock:Knock_Kai', "Kai's knock"], ['Knock:Knock_Nadia', "Nadia's knock"], ['Knock:Knock_Generic', "A stranger's knock"],
    ['DoorOpen', 'The lock and the front door'], ['Chain', 'The chain'], ['Offer', 'They hold out less than you asked'], ['Cash', 'Counting notes'],
    ['Tally', "The jar's sum climbing"], ['DoorClose', 'The front door shuts'],
  ]],
  ['The plant', [
    ['Sprout', 'The seedling comes up'], ['Grow', 'It grew'], ['Harvest', 'Taking the plant down'], ['Snip', 'One leaf off'], ['Nick', 'The blade nicks the bud'],
    ['Marker', 'Writing the name on the label'],
  ]],
  ['The day', [
    ['Yawn', "You're tired"], ['LightsOut', 'The light goes off'], ['DayEnd', "The day's page"], ['Wake', 'Morning'], ['RentPaid', 'The rent is paid'], ['Evicted', 'You are out'],
  ]],
  ['What comes and goes by itself', [
    ['Leaves', "The plant's leaves, when you stand beside it"], ['HallSteps', 'Somebody on the stairs'], ['DoorDownHall', 'A door down the hall'],
    ['StepsOverhead', 'The upstairs neighbor'], ['Pipes', 'Somebody ran a bath'], ['HouseCreak', 'An old building cooling down'],
    ['CarPass', 'A car at night'], ['SirenFar', 'A siren, far off'],
  ]],
  ['The page itself', [['Tap', 'A button'], ['Refuse', 'Not now'], ['Paper', 'Paper'], ['PickUp', 'Something soft in your hand']]],
];

export const SPOTS = [['closet', 'The closet, open'], ['table', 'The table'], ['door', 'The front door'], ['doorway', 'The front door, open'], ['bed', 'The bed and the window']];

// The hours you can stand there: what the button says, the clock's minute after midnight, and the window.
export const HOURS = [['By day', 13 * 60, 'day'], ['In the evening', 19.5 * 60, 'orange'], ['At night', 23 * 60, 'dark']];

// The music, by the names in web/music-takes.js. In the game each comes in softly, now and then.
export const PIECES = [['day', 'An ordinary day'], ['neighbor', "The evening: 4C's record, through the wall"], ['night', 'The night'], ['rent', 'Rent day']];
