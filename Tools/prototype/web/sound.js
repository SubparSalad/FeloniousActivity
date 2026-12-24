// The door to the game's sound. It is all the title screen has to carry: the sound itself is in soundmix.js
// and comes after it, or with the first touch if that is sooner.
//
// Browsers stay silent until you touch the page, and only a touch may start the sound. So the browser's
// part is started here, inside the touch, and the mix takes it over when it arrives.

// Not sooner: build/budget.mjs counts everything asked for until the page has been quiet for a second.
const AFTER_TITLE_MS = 2500;

function newAudio() {
  const Context = window.AudioContext || window.webkitAudioContext;
  if (!Context) return null;
  // On an iPhone this lets your own music play on, and the switch on its side keep the game quiet.
  try { if (navigator.audioSession) navigator.audioSession.type = 'ambient'; } catch (error) { /* an older one */ }
  try { return new Context(); } catch (error) { return null; }
}

export function createSound(settings) {
  let mix = null;
  let coming = null;
  let first = null; // what the first touch started, until the mix is here
  let page = null;  // how the game stood when it last drew
  let timer = 0;

  function load() {
    if (!coming) {
      coming = import('./soundmix.js').then(({ createMix }) => {
        mix = createMix(settings, newAudio, first);
        first = null;
        if (page) mix.scene(page);
      }).catch(() => { coming = null; }); // no connection for a moment: the next touch asks again
    }
  }

  function wake() {
    if (mix) { mix.wake(); return; }
    if (!first) first = newAudio();
    if (first && first.state !== 'running') first.resume().catch(() => {}); // too early: the next touch tries again
    load();
  }

  return {
    // A mouse or a key counts as it goes down, a finger as it lifts, and a screen reader may send
    // nothing but the click.
    wakeOn(target) {
      for (const type of ['pointerdown', 'pointerup', 'touchend', 'keydown', 'click']) target.addEventListener(type, wake, true);
    },
    volumes() { if (mix) mix.volumes(); },
    play(name, detail) { if (mix) mix.play(name, detail); },
    // Water running for as long as the can is tipped.
    pouring(on) { if (mix) mix.pouring(on); },
    // The page calls this every time it draws. What changed since the last time is heard.
    scene(now) {
      if (!timer) timer = setTimeout(load, AFTER_TITLE_MS);
      page = now;
      if (mix) mix.scene(now);
    },
    stop() {
      if (mix) mix.stop();
      else if (first) { first.close().catch(() => {}); first = null; }
    },
  };
}

// The phone in the player's hand can buzz too, on the browsers that allow it.
const BUZZES = {
  PhoneBuzz: [120, 80, 120],
  Knock_Lenny: [40, 110, 40, 330, 60],
  Knock_Kai: [40, 80, 40, 80, 40],
  Knock_Nadia: [40, 190, 40, 190, 40],
  Knock_Val: [70, 260, 40],
  Knock_Generic: [40, 130, 40, 130, 40],
  Small: [12],
  Seal: [10, 40, 24],
  Payday: [14, 50, 14, 50, 26],
};

export function vibrate(settings, name) {
  if (!settings.get('Vibration') || !navigator.vibrate) return;
  try {
    navigator.vibrate(BUZZES[name] || BUZZES.Small);
  } catch (error) {
    // Some browsers refuse inside a frame. The screen and the sound still say it.
  }
}
