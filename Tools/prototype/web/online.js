// The switches for the day the game has a website of its own, all in one place. Every one is
// off, and here they stay off: the page then talks to nobody but the server it came from.
// What each is for, and what has to happen first: docs/research/ads-and-visitor-counts.md,
// "When we're ready". The counter (count.js), the ad spot (adspot.js) and the age question
// (age.js) read them, and still have to be put into the game in main.js.
//
// Don't turn one on in this file. Tools/prototype/build/online.test.mjs fails if one is.

export const AD_SPOTS = ['off', 'ours', 'google']; // nothing, our own card for the PC game, or Google's ads

export const ONLINE = Object.freeze({
  site: '', // the game's own address, such as https://example.com
  maker: '', // the name you go by. The privacy notice says who runs the page
  contact: '', // the email address players can write to. It's in the privacy notice
  counter: '', // where the counts go. Empty: nothing is counted
  adSpot: 'off', // one of AD_SPOTS
  pcGame: '', // the page our own card opens
  ageQuestion: false, // asks once, before the title screen, whether the player is an adult
});

const isAddress = (text) => /^https:\/\/[a-z0-9-]+(\.[a-z0-9-]+)+(\/\S*)?$/i.test(text);
const isSite = (text) => isAddress(text) && !text.slice('https://'.length).includes('/');
const isEmail = (text) => /^[^\s@]+@[^\s@]+\.[^\s@]+$/.test(text);

// The names of the switches that are on.
export const turnedOn = (switches = ONLINE) => Object.keys(switches).filter((name) => switches[name] && switches[name] !== 'off');

// What is wrong with a set of switches, in plain sentences. None means the page may go out with it.
export function problems(switches = ONLINE) {
  const { site, maker, contact, counter, adSpot, pcGame, ageQuestion } = switches;
  const found = [];
  const say = (wrong, what) => { if (wrong) found.push(what); };
  for (const name of Object.keys(ONLINE)) say(typeof switches[name] !== typeof ONLINE[name], `"${name}" is missing, or isn't the kind of value it should be.`);
  for (const name of Object.keys(switches)) say(!(name in ONLINE), `There is no switch called "${name}".`);
  if (found.length) return found;
  say(site && !isSite(site), '"site" has to be a full https address that ends with its name, without even a slash after it.');
  say(contact && !isEmail(contact), '"contact" has to be an email address.');
  say(counter && !isAddress(counter), '"counter" has to be a full https address.');
  say(pcGame && !isAddress(pcGame), '"pcGame" has to be a full https address.');
  say(!AD_SPOTS.includes(adSpot), `"adSpot" has to be one of these: ${AD_SPOTS.join(', ')}.`);
  // Whoever counts players or shows them an ad has to say who they are and how to reach them.
  const why = counter ? 'The counter' : adSpot === 'google' ? "Google's ads" : '';
  say(why && !site, `${why} can't be on without "site".`);
  say(why && !contact, `${why} can't be on without "contact": the privacy notice needs it.`);
  say(why && !maker.trim(), `${why} can't be on without "maker": the privacy notice has to say who you are.`);
  say(adSpot === 'google', "\"adSpot\" can't be google yet: its card isn't built, and the privacy notice doesn't have its words.");
  say(adSpot === 'ours' && !pcGame, 'Our own card can\'t be on without "pcGame": it would open nothing.');
  say(why && !ageQuestion, `${why} can't be on without "ageQuestion": nothing may be counted or shown before the player says they're an adult.`);
  return found;
}
