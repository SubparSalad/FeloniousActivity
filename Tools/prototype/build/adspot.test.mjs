// The ad spot (web/adspot.js): it's played through 14 days of the real game, and shows only after
// the End of the day card, never on day 1, once a day at most, and never over a customer or a hand
// game. Switched off, or with nothing to show, the morning starts at once.
//
// Usage: node adspot.test.mjs <built web folder>

import { pathToFileURL } from 'node:url';
import { join, resolve } from 'node:path';
import { pretendPage } from './pretend-page.mjs';
import { open, Robot } from './robot.mjs';

const folder = resolve(process.argv[2] || '.');
const head = pretendPage();
const { createAdSpot } = await import(pathToFileURL(join(folder, 'adspot.js')).href);

const check = (true_, what) => { if (!true_) throw new Error(what); };
const same = (a, b, what) => check(JSON.stringify(a) === JSON.stringify(b), `${what}: ${JSON.stringify(a)} is not ${JSON.stringify(b)}`);

const PC_GAME = 'https://pretend.example/pc-game';
const OFF = { adSpot: 'off', pcGame: '' };
const OURS = { adSpot: 'ours', pcGame: PC_GAME };
const buttons = (spot) => spot.el.all((node) => node.tag === 'button');
const links = (spot) => spot.el.all((node) => node.tag === 'a');
const night = (day) => ({ view: { phase: 'summary', summary: { day } } });

// Plays a run the way the page does: Wake up asks the ad spot first, and its Close button wakes
// you again. Hands back the days it showed on, and how many mornings came.
async function play(switches, days = 14) {
  const raw = await open(folder, 'sim.mjs', null);
  const view = {};
  const shown = [];
  let mornings = 0;
  let up = false; // the ad spot covers the screen
  const game = { wake() {
    if (spot.due(view)) {
      up = true;
      spot.opened({ view });
      shown.push(view.summary.day);
    } else {
      up = false;
      mornings += 1;
    }
  } };
  const spot = createAdSpot(game, { switches });
  const call = (line) => {
    if (line === 'wake') {
      game.wake();
      check(!view.door.caller && !view.door.knocking && !view.trim.open && !view.naming.open, `day ${view.summary.day}: something was still going on`);
      if (up) {
        buttons(spot)[0].listeners.click();
        check(!up, `day ${view.summary.day}: Close did not close it`);
      }
    }
    check(!up, `"${line}" was played with the ad spot up`);
    const answer = raw(line);
    Object.assign(view, JSON.parse(answer).view);
    if (view.phase !== 'summary') check(!spot.due(view), `day ${view.clock?.day}: it would show while ${view.phase}`);
    return answer;
  };
  new Robot(call, { style: 'Careful', seed: 3, days, reopen: [], pace: 'phone' }).play();
  return { shown, mornings };
}

const steps = {
  async 'in 14 days it shows after every day but the first, once each'() {
    const { shown, mornings } = await play(OURS);
    same(shown, Array.from({ length: 13 }, (_, index) => index + 2), 'the days it showed on');
    same(mornings, 14, 'mornings');
  },
  async 'switched off, it never shows and no morning waits'() {
    same(await play(OFF), { shown: [], mornings: 14 }, 'switched off');
  },
  async "with nothing to show, the morning starts at once: Google's card isn't built, or ours has no page to open"() {
    for (const switches of [{ adSpot: 'google', pcGame: PC_GAME }, { adSpot: 'ours', pcGame: '' }]) {
      same(await play(switches, 4), { shown: [], mornings: 4 }, JSON.stringify(switches));
    }
  },
  'it is a screen that covers everything and stops the game'() {
    const spot = createAdSpot({}, { switches: OURS });
    check(spot.region === 'full' && spot.pauses === true, 'it is not a full screen that pauses');
  },
  'one Close button, highlighted, and one link that opens the PC game beside this one'() {
    const spot = createAdSpot({}, { switches: OURS });
    spot.opened(night(2));
    spot.opened(night(3));
    same(buttons(spot).map((node) => [node.className.includes('primary'), node.textContent.startsWith('Close')]), [[true, true]], 'the buttons');
    same(links(spot).map(({ attributes: { href, target, rel } }) => [href, target, rel]), [[PC_GAME, '_blank', 'noopener noreferrer']], 'the links');
  },
  'it says it is an ad, and gives nothing for looking'() {
    const spot = createAdSpot({}, { switches: OURS });
    spot.opened(night(2));
    const words = spot.el.textContent;
    check(/\bad\b/i.test(words), `it doesn't say it's an ad: ${words}`);
    check(!/\$|reward|free|bonus|earn/i.test(words), `it promises something: ${words}`);
  },
  'its style goes in once'() {
    same(head.all((node) => node.id === 'adspot-css').length, 1, 'styles');
  },
};

let failed = 0;
for (const [name, run] of Object.entries(steps)) {
  try {
    await run();
    console.log(`  ✓ ${name}`);
  } catch (error) {
    failed += 1;
    console.log(`  ✗ ${name}\n      ${error.message}`);
  }
}
process.exit(failed ? 1 : 0);
