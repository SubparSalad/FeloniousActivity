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
  ['The page itself', [['Tap', 'A button'], ['Refuse', 'Not now'], ['Paper', 'Paper'], ['PickUp', 'Something soft in your hand']]],
];

export const SPOTS = [['closet', 'The closet, open'], ['table', 'The table'], ['door', 'The front door'], ['bed', 'The bed and the window']];
