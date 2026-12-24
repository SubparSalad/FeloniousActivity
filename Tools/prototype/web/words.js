// Every word the page says on its own: verbs, reasons, buttons and menus.
//
// Lines that people or the narrator say never live here. They come from the
// game's own tables through the core, and core.text() fills them in.

// Why something can't be used yet, in the voice of the greyed prompt.
const REASONS = {
  HasSoil: 'The pot is full already',
  NeedsSoil: 'Needs soil first',
  AlreadyPlanted: 'Something is growing already',
  DeadPlant: 'Clear it out first',
  NoSeeds: 'No seeds left',
  NothingPlanted: 'Nothing planted yet',
  IsMale: 'That one is a male. Pull him instead',
  NotAMale: 'That one is no male',
  NoEnvelope: 'That envelope is gone',
  ShelfNotFull: 'The shelf has room',
  ShelfFull: 'Tip an envelope out first',
  CapfulInCan: 'A capful is in the can already',
  NoFood: 'There is no plant food here',
  NothingToCut: 'Not ready to cut',
  TooFast: 'Too quick. Take your time',
  NothingToSell: 'Not enough to sell yet',
  NoSuchOrder: 'That order is over',
  TrayInCloset: 'Nothing to weigh yet',
  NothingToWeigh: 'Nothing to weigh yet',
  PanNotEmpty: 'Empty the pan first',
  TrayEmpty: 'Nothing left on the tray',
  PanEmpty: 'Nothing on the pan',
  NoBaggies: 'Out of baggies',
  NameFirst: 'Name your strain first',
  TrimFirst: 'Finish trimming first',
  Taken: 'Somebody else has it',
  NameEmpty: 'It needs a name',
  NameTooLong: 'That name is too long',
  NameCharacters: "Letters, numbers, spaces and - ' only",
  NameTaken: 'That name is in use already. Pick another',
  DoorShut: 'The door is shut',
  ClosetShut: 'The closet is shut',
  Dark: 'Too dark to see',
  NoTimer: 'No timer yet',
  NoMaleFlowers: 'Nothing to pick',
  NobodyThere: 'Nobody is there',
  NoSuchBag: 'That bag is gone',
  BagTooLight: "That's less than they asked for",
  BadSave: "That save can't be read",
  NewerSave: 'That save is from a newer version',
  AnswerFirst: 'Answer the offer first',
  NoHost: 'Changing host, try again',
  // A press that lands just too late, or a second time.
  NoPacket: 'Nothing on the door handle',
  NoSuchPot: 'There is no pot there',
  NoSuchLamp: 'There is no second lamp',
  NotSandbox: 'Only the Sandbox hands out gear',
  PotInUse: 'That pot has something in it',
  NotHaggling: 'The haggling is over',
  NotTrimming: "You're not trimming now",
  // The drying line and the jars.
  // Val's text and her tin.
  ValNotAsking: 'Val is not asking',
  ValTooLate: 'No time left tonight',
  ValNoJar: 'That jar changed. Pour again',
  ValMoldy: "Moldy. She won't take it",
  ValTooLittle: 'Not a dollar worth yet',
  NoBranch: 'That branch is gone',
  NoPlace: "Can't hang it there",
  NotHung: "It isn't hanging",
  NoJar: 'That jar is gone',
  JarFull: 'A jar holds one harvest. Use the empty one',
  NoAmount: 'Nothing to pour',
  Damp: "Too damp, it would mold. Hang it or air it",
  StillHanging: "Still on the line. Take it down first",
  BagMoldy: "Moldy, so they won't take it. Offer another",
};

export function reasonText(why) {
  return why ? REASONS[why] || '' : '';
}

// What the page says about how an order ended.
export const ORDER_STATUS = {
  Accepted: 'Accepted',
  AtDoor: 'At the door',
  Haggling: 'At the door',
  Declined: 'Declined',
  Missed: 'Missed',
  Sold: 'Sold',
  WalkedAway: 'Walked away',
  GaveUp: 'Gave up waiting',
  SentAway: 'Sent away',
  Offered: 'They\'re thinking',
  TheyWait: 'They\'ll wait',
};

// Asked before a new run takes the place of the one on this device.
export function startOverText(last) {
  return `Start over? Your run${last ? ` on day ${last.day}` : ''} will be deleted.`;
}

export function capital(text) {
  return text ? text[0].toUpperCase() + text.slice(1) : '';
}

export function escapeHtml(text) {
  return String(text).replace(/[&<>"']/g, (c) => ({ '&': '&amp;', '<': '&lt;', '>': '&gt;', '"': '&quot;', "'": '&#39;' }[c]));
}

// Grams as the scale and the screens write them: one decimal place.
export function gramsText(grams) {
  return `${Number(grams).toFixed(1)} g`;
}

// A bag size's weight, without a decimal it doesn't need: 1 g, 3.5 g, 7 g.
export function sizeText(grams) {
  return `${Number(grams)} g`;
}

// Seeds left to plant, of every kind the run has had. pot.seeds counts only the starter's.
export const seedsLeft = (view) => (view.packets ? view.packets.kinds.reduce((sum, kind) => sum + kind.left, 0) : view.pot.seeds);
// The seeds in the envelopes on the shelf, which are planted from there and not from the packet.
export const envelopeSeeds = (view) => (view.envelopes ? view.envelopes.list.reduce((sum, one) => sum + one.seeds, 0) : 0);

// What the scale said about a sealed bag, against the size it is sold as: "3.1 g, 0.4 under".
// Within fairGrams of it there is nothing to add.
export function bagWeight(grams, sizeGrams, fairGrams) {
  const off = Math.round((grams - sizeGrams) * 10) / 10;
  const words = gramsText(grams);
  return Math.abs(off) <= fairGrams + 1e-6 ? words : `${words}, ${Math.abs(off).toFixed(1)} ${off < 0 ? 'under' : 'over'}`;
}
