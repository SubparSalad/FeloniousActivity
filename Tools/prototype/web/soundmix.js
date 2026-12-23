// Everything you hear. Recordings from sounds/, balanced in sound-picks.js, through one mix that is loud
// enough for a phone's speaker and never distorts. What belongs to a touch is played by name; what
// belongs to a change in the game is worked out in soundscene.js from the page's state.
//
// sound.js brings this in once the title screen is up, and hands it the page's first touch.

import { createSamples } from './samples.js';
import { MUSIC } from './music-takes.js';
import { PICKS, GRABS, KNOCKS, PLACES, ODDS, ODD_EVERY, MUSIC_LOUD, MIX } from './sound-picks.js';
import { TAKES } from './sound-takes.js';
import { createMusic } from './soundmusic.js';
import { loudHere, oddOne, sceneOf, soundsBetween } from './soundscene.js';

const LEAVE_S = 0.15;  // how fast it fades when you put the phone away
const RETURN_S = 0.6;  // and how slowly it comes back
const FRESH_MS = 1000; // a sound asked for this soon after the first touch waits for the browser to start

// make gives a new sound machine of the browser's, and first is the one a touch has already started, if any.
export function createMix(settings, make, first = null) {
  const samples = createSamples(TAKES, [...Object.keys(PICKS), ...Object.keys(PLACES), ...Object.keys(ODDS)]);
  // What comes by itself is a sound like any other, as loud as in the place where you hear it best.
  const odds = Object.fromEntries(Object.entries(ODDS).map(([name, { hours, ...loud }]) => [name, { loud: Math.max(...Object.values(loud)), group: 'Background', wander: 0.03 }]));
  const picks = { ...odds, ...PICKS };
  const music = createMusic({ takes: MUSIC, loud: MUSIC_LOUD });
  let audio = null;
  let bus = null;        // { door, master, duck, groups } of this audio
  let loops = {};        // name -> { gain, level }: the ones that run
  const wanted = {};     // name -> how loud each should be, also while its file is still on the way
  let wokenAt = -1e9;
  let been = false;      // whether there was sound before, so the next start is a return
  let scene = null;
  const lastAt = {};     // name -> when it last played, for gap
  let oddAt = 0;         // when the next thing comes by itself, in seconds
  let oddBefore = '';

  // ---- Starting, leaving and coming back

  function wake() {
    if (!audio) begin();
    // "suspended" in most browsers, and "interrupted" on an iPhone after a call.
    if (audio && audio.state !== 'running') { wokenAt = performance.now(); audio.resume().catch(() => {}); } // too early: the next touch tries again
  }

  function begin() {
    const fresh = first || make();
    first = null;
    if (!fresh) return;
    try {
      bus = mixer(fresh);
    } catch (error) { // a browser without the parts: the game plays on in silence
      fresh.close().catch(() => {});
      return;
    }
    audio = fresh;
    if (been) {
      bus.door.gain.setValueAtTime(0, audio.currentTime);
      bus.door.gain.linearRampToValueAtTime(1, audio.currentTime + RETURN_S);
    }
    been = true;
    volumes(true);
    oddLater();
    if (scene) places(0.3);
  }

  // Ends everything softly when you leave the page. An iPhone takes the sound away then, and often never
  // gives the same one back (WebKit bugs 276016 and 291892), so coming back makes a new one.
  function stop() {
    if (!audio) return;
    music.stop();
    const old = audio;
    const { gain } = bus.door;
    gain.cancelScheduledValues(old.currentTime);
    gain.setValueAtTime(gain.value, old.currentTime);
    gain.linearRampToValueAtTime(0, old.currentTime + LEAVE_S);
    setTimeout(() => old.close().catch(() => {}), LEAVE_S * 1000 + 100);
    audio = null;
    bus = null;
    loops = {};
  }

  // Most browsers let a page you have already touched start again by itself. Where one doesn't, the
  // next touch does it.
  function back() {
    if (document.hidden || !been || audio) return;
    begin();
    if (audio && audio.state !== 'running') audio.resume().catch(() => {});
  }

  // At once for a new start, or the first sound would come in late. Otherwise a slider glides.
  function volumes(atOnce = false) {
    if (!audio) return;
    const now = audio.currentTime;
    const set = (gain, value) => (atOnce ? gain.setValueAtTime(value, now) : gain.setTargetAtTime(value, now, 0.015));
    set(bus.master.gain, settings.get('Mute') === true ? 0 : MIX.lift * settings.get('MasterVolume') / 100);
    for (const name of Object.keys(bus.groups)) set(bus.groups[name].gain, settings.get(`${name}Volume`) / 100);
  }

  // ---- One sound

  function start(name, { at = 0, loud = 1, pitch = 1 } = {}) {
    const pick = picks[name];
    const take = pick && samples.take(name);
    if (!take) return;
    const source = audio.createBufferSource();
    source.buffer = take.buffer;
    source.playbackRate.value = pitch * (1 + (Math.random() * 2 - 1) * (pick.wander || 0));
    const level = audio.createGain();
    level.gain.value = pick.loud * loud;
    source.connect(level).connect(bus.groups[pick.group]);
    source.start(audio.currentTime + at, take.from, take.long);
    if (pick.group === 'Cues') duckNow(at);
  }

  function duckNow(at) {
    const { gain } = bus.duck;
    const now = audio.currentTime + at;
    gain.setTargetAtTime(MIX.duckTo, now, 0.035);
    gain.setTargetAtTime(1, now + MIX.duckFor, 0.2);
  }

  function play(name, detail, at = 0) {
    if (Array.isArray(window.__soundLog)) window.__soundLog.push(name); // only a test sets this up
    // Asked for in the first touch, it waits a moment for the browser. Later, silence is silence.
    if (!audio || (audio.state !== 'running' && performance.now() - wokenAt > FRESH_MS)) return;
    if (name === 'Knock') {
      const { at: beats, hard, pitch } = KNOCKS[detail] || KNOCKS.Knock_Generic;
      beats.forEach((beat, i) => start('Knock', { at: at + beat, loud: hard[i], pitch }));
      return;
    }
    if (name === 'PickUp' && detail) name = GRABS[String(detail).split(':')[0]] || name;
    // A phone that is already in your hand pings: it isn't lying on the table to rattle it.
    if (name === 'PhoneBuzz' && scene && scene.open === 'phone') name = 'TextPing';
    const pick = picks[name];
    if (!pick) return;
    const now = performance.now() / 1000 + at;
    if (pick.gap && now - (lastAt[name] ?? -1e9) < pick.gap) return;
    lastAt[name] = now;
    start(name, { at });
  }

  // ---- Sounds that run on

  // Turns a loop up or down to a level, starting it the first time it is wanted.
  function run(name, group, level, seconds) {
    const asked = name in wanted && !samples.has(name);
    wanted[name] = level;
    if (!audio) return;
    if (!loops[name]) {
      if (!level) return;
      const loop = samples.loop(name);
      if (!loop) {
        if (!asked) samples.get(name).then(() => { if (samples.has(name)) run(name, group, wanted[name], seconds); else delete wanted[name]; });
        return;
      }
      const source = audio.createBufferSource();
      source.buffer = loop.buffer;
      source.loop = true;
      // The file repeats its beginning after its end, so the turn is smooth wherever a player starts it.
      source.loopStart = 0.1;
      source.loopEnd = 0.1 + loop.long;
      const gain = audio.createGain();
      gain.gain.value = 0;
      source.connect(gain).connect(bus.groups[group]);
      source.start(0, 0.1 + Math.random() * loop.long);
      loops[name] = { gain: gain.gain, level: 0 };
    }
    if (loops[name].level === level) return;
    loops[name].level = level;
    loops[name].gain.setTargetAtTime(level, audio.currentTime, seconds);
  }

  // What the place you stand in sounds like. Nothing while a card stops the game. You walk from one to the
  // next in a moment, and the hours change slowly.
  function places(seconds) {
    for (const [name, line] of Object.entries(PLACES)) run(name, 'Background', loudHere(line, scene), seconds);
  }

  const seconds = () => performance.now() / 1000;
  function oddLater() { oddAt = seconds() + ODD_EVERY[0] + Math.random() * (ODD_EVERY[1] - ODD_EVERY[0]); }

  // Now and then something happens in the building or on the street.
  function oddOnes() {
    if (seconds() < oddAt) return;
    oddLater();
    const name = oddOne(ODDS, scene, oddBefore, Math.random());
    if (!name) return;
    oddBefore = name;
    if (Array.isArray(window.__soundLog)) window.__soundLog.push(name);
    start(name, { loud: loudHere(ODDS[name], scene) / picks[name].loud });
  }

  document.addEventListener('visibilitychange', () => { if (document.hidden) stop(); else back(); });
  samples.fetchAll();
  if (first) wake();

  return {
    wake,
    volumes: () => volumes(),
    play,
    // Water running for as long as the can is tipped.
    pouring(on) { run('Pouring', picks.Pouring.group, on ? picks.Pouring.loud : 0, on ? 0.03 : 0.06); },
    // The page calls this every time it draws. What changed since the last time is heard here.
    scene(page) {
      const before = scene;
      scene = sceneOf(page);
      for (const [name, at] of soundsBetween(before, scene)) play(name, '', at);
      if (!audio) return;
      const stayed = before && before.spot === scene.spot && before.still === scene.still && before.phase === scene.phase;
      places(stayed && before.lamp === scene.lamp ? 2 : 0.3);
      oddOnes();
      // Switched off, it isn't even downloaded.
      music.follow(settings.get('Music') === false ? null : scene, audio, bus.groups.Music);
    },
    stop,
  };
}

// Sound -> its group -> master -> a gentle limiter -> a hard ceiling -> the door, which fades.
function mixer(audio) {
  const door = audio.createGain();
  const ceiling = audio.createWaveShaper();
  ceiling.curve = ceilingCurve(MIX.ceiling);
  ceiling.oversample = '2x';
  const limiter = audio.createDynamicsCompressor();
  limiter.threshold.value = -14;
  limiter.knee.value = 8;
  limiter.ratio.value = 6;
  limiter.attack.value = 0.001;
  limiter.release.value = 0.12;
  const master = audio.createGain();
  master.gain.value = 0; // volumes() sets it
  master.connect(limiter).connect(ceiling).connect(door).connect(audio.destination);
  const duck = audio.createGain(); // the background and the music go down under a knock or a buzz
  duck.connect(master);
  const groups = {};
  for (const name of ['Cues', 'Effects', 'Background', 'Music']) {
    groups[name] = audio.createGain();
    groups[name].connect(name === 'Background' || name === 'Music' ? duck : master);
  }
  return { door, master, duck, groups };
}

// A curve that leaves quiet and middling sound alone and bends anything near the top under the ceiling.
function ceilingCurve(ceiling) {
  const size = 2049;
  const curve = new Float32Array(size);
  const knee = ceiling * 0.7;
  for (let i = 0; i < size; i += 1) {
    const x = (i / (size - 1)) * 2 - 1;
    const over = Math.max(0, Math.abs(x) - knee) / (ceiling - knee);
    curve[i] = Math.sign(x) * (Math.min(Math.abs(x), knee) + (ceiling - knee) * Math.tanh(over));
  }
  return curve;
}
