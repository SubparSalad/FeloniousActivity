// The people at the door, as moving pictures: who stands in the gap, breathing, blinking and talking,
// and how they take the bag and leave. What they do, and in which order, is in callerscript.js; the
// pictures were rendered from 3D people (SourceArt/Characters/Cast/README.md) and packed by
// Tools/browser-art/people.py.
//
// Nothing here is drawn frame by frame. A person is a stack of boxes that each show one part of a sheet:
// the body, and over it the head, so a face can change while a hand is busy. To move, the next picture
// fades in over the last one, and the breathing and the slow sway are loops the phone runs by itself
// (caller.css). Somebody who stands and waits costs no script at all between two blinks.
//
// door.js fetches this file at the first touch, and it fetches a person's sheets when they are on
// their way. Until a sheet is here, or if it can't be had, the door draws the old flat person.

import { BLINKS, HOME, PEOPLE, TALKS, acts, goodbye, haggle, idle, mouths, turnToYou, walkUp } from './callerscript.js';
import { calm, loadSheet, make, openStage, sharedStyles, sprite, styles } from './stage.js';

const FADE_MS = 90;       // one picture into the next
const MOUTH_MS = 45;      // a mouth is quicker
const SHUT_MS = 400;      // a moment with the mouth shut after the last word, before they turn to go
const LOOK_MS = 300;      // how often somebody waiting to go looks whether they have said it all
const between = ([least, most]) => 1000 * (least + (most - least) * Math.random());

// A box that shows one picture of a sheet after another, each fading in over the last.
function reel(parent, sheet) {
  const sides = [make('div', 'caller-pic', parent), make('div', 'caller-pic', parent)];
  let on = 0;
  let name = '';
  const fade = (node, to, ms, delay) => {
    node.style.opacity = to;
    if (ms > 0 && node.animate) node.animate([{ opacity: 1 - to }, { opacity: to }], { duration: ms, delay, fill: 'backwards', easing: 'linear' });
  };
  const place = (node, picture) => {
    const { at, size, per, stands } = sheet.parts[picture];
    node.style.width = `${size[0] / per}px`;
    node.style.height = `${size[1] / per}px`;
    node.style.transform = `translate(${stands[0]}px, ${stands[1]}px)`;
    node.style.backgroundPosition = `${-at[0] / per}px ${-at[1] / per}px`;
  };
  const { per } = Object.values(sheet.parts)[0];
  for (const side of sides) {
    side.style.backgroundImage = `url("${sheet.url}")`;
    side.style.backgroundSize = `${sheet.size[0] / per}px ${sheet.size[1] / per}px`;
  }
  return {
    // '' shows nothing. The old picture only goes once the new one is all there, so the wall behind
    // never shines through a person: the second box lies over the first, which tells who waits for whom.
    show(picture, ms) {
      if (picture === name) return;
      const over = on === 0;
      if (name) fade(sides[on], 0, ms / 2, picture && over ? ms : ms / 2);
      if (picture) {
        on = 1 - on;
        place(sides[on], picture);
        fade(sides[on], 1, over ? ms : ms / 2, 0);
      }
      name = picture;
    },
  };
}

// Goes once what comes over it is all there.
function goAfter(node, ms) {
  node.style.opacity = 0;
  if (ms > 0 && node.animate) node.animate([{ opacity: 1 }, { opacity: 0 }], { duration: ms / 2, delay: ms, fill: 'backwards' });
}

// One person, put together from their sheets. Hidden until somebody calls for them.
function figure(parent, who, sheets) {
  const { breath } = PEOPLE[who];
  const at = make('div', 'caller-at', parent);
  at.hidden = true;
  at.style.setProperty('--breath', `${breath}s`);
  if (PEOPLE[who].back) at.style.scale = PEOPLE[who].back;
  make('div', 'caller-shadow', at);
  const stands = make('div', 'caller-stands', at);
  // Resting, the body is three pictures of one breath that fade into each other for as long as it lasts.
  const rest = make('div', 'caller-breath', stands);
  for (const picture of ['rest', 'in1', 'in2']) sprite(sheets.body, picture, rest).classList.add(`caller-${picture}`);
  // The head goes up with that breath, and whatever else the body does goes with the head.
  const bob = make('div', 'caller-bob', stands);
  bob.style.setProperty('--in1', `${sheets.neck.in1[1]}px`);
  bob.style.setProperty('--in2', `${sheets.neck.in2[1]}px`);
  const body = reel(bob, sheets.body);
  const neck = make('div', 'caller-neck', bob);
  const head = reel(neck, sheets.head);
  const walks = make('div', 'caller-walks', at);
  const walk = reel(walks, sheets.walk);

  let up = { body: '', head: '', walk: '' };
  return {
    node: at,
    show(next, ms) {
      if (next.walk !== up.walk) {
        // Turned to face you or away, they are one picture again. The two fade into each other like any other.
        walk.show(next.walk, ms);
        if (next.walk && !up.walk) goAfter(stands, ms);
        else if (!next.walk) stands.style.opacity = 1;
      }
      if (next.body !== up.body) {
        const resting = next.body === 'rest';
        body.show(resting ? '' : next.body, ms);
        if (resting) rest.style.opacity = 1;
        else if (up.body === 'rest') goAfter(rest, ms);
        const [x, y] = sheets.neck[next.body];
        neck.style.transitionDuration = `${ms}ms`;
        neck.style.transform = resting ? 'none' : `translate(${x}px, ${y}px)`;
      }
      head.show(next.head, ms);
      up = { ...next };
    },
    stand(x, ms) {
      at.style.transitionDuration = `${ms}ms`;
      at.style.transform = `translateX(${x}px)`;
    },
  };
}

export async function createCallerStage(stage) {
  const ours = styles('caller.css');
  await Promise.all([sharedStyles, ours]);

  // ---- The hallway they stand in
  const gap = make('div', 'hallway', stage.node);
  make('div', 'hallway-door', gap);
  make('div', 'hallway-number', gap).textContent = '4A';
  make('div', 'hallway-floor', gap);
  const spot = make('div', 'hallway-spot', gap);
  make('div', 'hallway-dim', gap);
  make('div', 'hallway-flicker', gap);

  // ---- Their pictures
  const people = new Map();   // name -> 'coming', or their figure
  function fetchPerson(who) {
    if (!PEOPLE[who] || people.has(who)) return;
    people.set(who, 'coming');
    import(`./pictures/${PEOPLE[who].file}.js`).then(async ({ default: list }) => {
      const [head, body, walk] = await Promise.all([list.head, list.body, list.walk].map(loadSheet));
      people.set(who, figure(spot, who, { head, body, walk, neck: list.neck }));
      stage.whenReady();
    }).catch(() => setTimeout(() => people.delete(who), 30000)); // the drawing stays, and a better moment may come
  }
  const ready = (who) => typeof people.get(who) === 'object';

  // ---- What is up right now
  let who = '';              // the one in the gap, '' for nobody
  let pose = null;           // what the steps say: { body, head, walk }
  let mouth = '';            // a talking picture over the pose's face
  let lids = '';             // a blinking one
  let steps = [];            // still to do
  let todo = [];             // and after that: { do, who, how, bag }
  let leaving = false;
  let fidgeting = false;     // only passing the time: anything that happens cuts it short
  let stepTimer = 0;
  let idleTimer = 0;
  let blinkTimer = 0;
  let mouthTimer = 0;
  let beats = [];
  let said = 0;              // lines said at the top of the screen so far
  let quietAt = 0;           // when a mouth will have finished the newest of them
  let owed = 0;              // the count of lines at which whoever is leaving has said theirs
  let held = 0;              // while the step that waits for that is on: the soonest it can end. 0 otherwise
  let last = 0;              // the newest cue that was dealt with
  let status = '';
  let open = false;
  let before = '';           // who was at the open door the last time

  const seen = () => !stage.node.classList.contains('away') && !document.hidden && !document.getElementById('app')?.classList.contains('covered');
  const draw = (ms) => people.get(who).show({ ...pose, head: lids || mouth || pose.head }, calm() ? 0 : ms);

  function hide() {
    for (const timer of [stepTimer, idleTimer, blinkTimer, mouthTimer]) clearTimeout(timer);
    if (who) people.get(who).node.hidden = true;
    who = '';
    steps = [];
    beats = [];
    mouth = lids = '';
    leaving = fidgeting = false;
    held = 0;
  }

  function enter(name, how) {
    hide();
    who = name;
    pose = { body: 'rest', head: 'rest', walk: '' };
    const { node } = people.get(who);
    node.hidden = false;
    people.get(who).stand(how[0]?.x ?? 0, 0);
    draw(0);
    if (how.length) play(how);
    blinkTimer = setTimeout(blink, between(PEOPLE[who].blink));
  }

  function play(list) {
    clearTimeout(stepTimer);
    clearTimeout(idleTimer);
    steps = calm() ? list.filter((step) => step.key || step === list.at(-1) && leaving) : list.slice();
    next();
  }

  function next() {
    held = 0;
    const step = steps.shift();
    if (!step) { settled(); return; }
    // Somebody behind them, or a second thing to do: they hurry.
    const pace = PEOPLE[who].pace * (todo.length ? 0.55 : 1);
    const ms = calm() ? Math.max(step.ms, 1000) : step.ms * pace;
    if (step.walk) pose = { body: 'rest', head: 'rest', walk: step.walk };
    else if (step.body || step.head) pose = { body: step.body ?? pose.body, head: step.head ?? pose.head, walk: '' };
    if (mouth && !TALKS[pose.head]) mouth = '';
    if (!BLINKS[pose.head]) lids = '';
    draw(Math.min(ms * 0.7, FADE_MS));
    if (step.x !== undefined) people.get(who).stand(step.x, calm() ? 0 : ms);
    stepTimer = setTimeout(next, ms);
    if (step.hear) { held = performance.now() + ms; wait(); }
  }

  // They go once they have said it all. A line that was still to come and has been dropped (a pause
  // clears the top of the screen) isn't waited for. Nor is anything with somebody behind them: the
  // door's buttons are that one's already.
  function wait() {
    clearTimeout(stepTimer);
    const now = performance.now();
    const saying = beats.length || (said < owed && document.querySelector('#captions .speech'));
    if (saying && !todo.length) { stepTimer = setTimeout(wait, LOOK_MS); return; }
    stepTimer = setTimeout(next, Math.max(0, held - now, todo.length ? 0 : quietAt - now));
  }

  // Out of steps: gone, on to the next thing, or waiting again.
  function settled() {
    fidgeting = false;
    if (leaving) hide();
    if (todo.length) { start(todo.shift()); return; }
    if (who && !calm()) idleTimer = setTimeout(fidget, between(PEOPLE[who].every));
  }

  function start(act) {
    fidgeting = false;
    if (act.do === 'arrive') { enter(act.who, act.walks ? walkUp() : turnToYou()); return; }
    if (act.who !== who) enter(act.who, []);
    if (act.do === 'haggle') { play(haggle()); return; }
    leaving = true;
    owed = act.owed;
    play(goodbye(who, act.how, act.bag));
  }
  function ask(act) {
    if (steps.length || leaving) todo.push(act);
    else { start(act); return; }
    if (held) wait();
    else if (fidgeting) { clearTimeout(stepTimer); next(); }
  }

  // ---- Small things nobody asked for
  function fidget() {
    if (!who) return;
    if (!seen() || beats.length || !HOME.includes(pose.head)) { idleTimer = setTimeout(fidget, 900); return; }
    fidgeting = true;
    play(idle(who, Math.random, pose.head));
  }

  function blink() {
    if (!who) return;
    const lidsDown = calm() || mouth || !seen() ? null : BLINKS[pose.head];
    const face = pose.head;
    let i = 0;
    const move = () => {
      if (!who) return;
      lids = lidsDown && pose.head === face ? lidsDown[i] ?? '' : '';
      draw(40);
      i += 1;
      blinkTimer = setTimeout(lids ? move : blink, lids ? (lids.endsWith('blink') ? 95 : 45) : between(PEOPLE[who].blink));
    };
    if (lidsDown) move();
    else blinkTimer = setTimeout(blink, 700);
  }

  // Their line is up: the mouth says it, for as long as a mouth would take.
  function talk(text) {
    const words = mouths(text);
    said += 1;
    quietAt = performance.now() + words.reduce((sum, [, ms]) => sum + ms, SHUT_MS);
    if (who && !calm()) {
      beats = words;
      clearTimeout(mouthTimer);
      speakOn();
    }
    if (held) wait();
  }
  function speakOn() {
    if (!who) return;
    const shapes = TALKS[pose.head];
    if (!shapes && beats.length) { mouthTimer = setTimeout(speakOn, 120); return; } // busy with the bag: the mouth waits
    const beat = beats.shift();
    lids = '';
    mouth = beat?.[0] ? shapes[beat[0]] ?? '' : '';
    draw(MOUTH_MS);
    if (beat) mouthTimer = setTimeout(speakOn, beat[1]);
  }
  addEventListener('speech', (event) => talk(event.detail.text));

  // ---- The game, as it goes on
  stage.shows = ready;
  stage.update = ({ view, core }) => {
    const { door, phone } = view;
    if (!door) return;
    // Whoever is on their way, so their pictures are there when they knock.
    fetchPerson(door.knock?.replace('Knock_', ''));
    fetchPerson(door.caller?.customer);
    for (const thread of phone?.threads ?? []) {
      if ((thread.entries ?? []).some((entry) => ['Accepted', 'AtDoor'].includes(entry.order?.status))) fetchPerson(thread.contact);
    }

    const cues = (core.heard ?? []).filter((cue) => cue.n > last);
    last = core.heard?.at(-1)?.n ?? last;
    const opened = door.open && !open;
    open = door.open;
    if (!open) { hide(); todo = []; before = status = ''; return; }

    // This runs before the lines of the same moment come up at the top, so the count to wait for is ahead.
    for (const act of acts(cues)) if (ready(act.who)) ask({ ...act, owed: said + act.lines });
    const now = door.caller?.customer ?? '';
    const known = who === now && !leaving || todo.some((act) => act.do === 'arrive' && act.who === now);
    // Whoever comes to a door that stands open walks up to it. Whoever knocked, or was drawn flat until
    // their pictures came, is there already.
    const comes = now !== before && !opened;
    before = now;
    if (now && !known && ready(now)) ask({ do: 'arrive', who: now, walks: comes });
    const stands = door.caller?.status ?? '';
    if (stands !== status && stands === 'Haggling' && ready(now)) ask({ do: 'haggle', who: now });
    status = stands;
  };

  openStage(stage.node);
  stage.ready = true;
  stage.whenReady();
}
