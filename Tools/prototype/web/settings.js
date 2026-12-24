// The settings that matter on a phone. Names, help lines, limits and defaults
// follow Data/UI/DT_Settings.csv and DT_SettingOptions.csv, so what a tester
// learns here holds in the real game.

import { countRow } from './count.js';

// Every key kept on the device begins with one of these: the screens', the game's and the friends page's.
const OURS = ['fa.', 'felonious-prototype.', 'crew/'];
const KEY = 'fa.settings';

export const ABOUT = 'About'; // a page to read, not rows: about.js
export const TABS = ['Controls', 'Sound', 'Captions', ABOUT];

export const ROWS = [
  { key: 'HoldToUse', tab: 'Controls', name: 'Hold to use', help: 'Hold to pour and seal, or press once to start and again to stop.', fallback: 'Hold', options: [['Hold', 'Hold'], ['Toggle', 'Press on and off']] },
  { key: 'InteractionHints', tab: 'Controls', name: 'Interaction hints', help: 'The word shown on things you can use.', fallback: 'Always', options: [['Always', 'Always'], ['FirstTime', 'First time only'], ['Off', 'Off']] },
  { key: 'CameraMovement', tab: 'Controls', name: 'Camera movement', help: 'Reduced turns off sway, sliding and shake.', fallback: 'Full', options: [['Full', 'Full'], ['Reduced', 'Reduced']] },
  // Only here: the PC game has no strip, so DT_Settings has no row for it (docs/browser/mobile-game.md).
  { key: 'GoalStrip', tab: 'Controls', name: 'Goal strip', help: 'A line at the top says what to do next and shows the jar against the rent. Off is the quiet room of the PC game.', fallback: true },
  // Only here too: the browser game's own pace (docs/browser/mobile-game.md, step 6). A run keeps the pace it started with.
  { key: 'PhonePace', tab: 'Controls', name: 'Phone pace', help: "A shorter day, and the first customer knocks soon after the first text. Off is the PC game's pace. Changes start with your next new run.", fallback: true },
  { key: 'Vibration', tab: 'Controls', name: 'Vibration', help: 'The phone in your hand buzzes for texts and knocks.', fallback: true },
  ...countRow(), // only here, and only on a website that counts
  // Only here: a phone is where you want silence in one press. The PC game has the slider below.
  { key: 'Mute', tab: 'Sound', name: 'Mute', help: 'Turns every sound off at once. The sliders stay where they are.', fallback: false },
  { key: 'MasterVolume', tab: 'Sound', name: 'Everything', help: 'Turns all sound up or down together.', fallback: 100, min: 0, max: 100, step: 5, unit: '%' },
  { key: 'CuesVolume', tab: 'Sound', name: 'Phone and knocks', help: 'The sounds that want an answer.', fallback: 100, min: 0, max: 100, step: 5, unit: '%' },
  { key: 'EffectsVolume', tab: 'Sound', name: 'Things you do', help: 'Pouring, snipping, the scale, sealing bags, counting cash.', fallback: 100, min: 0, max: 100, step: 5, unit: '%' },
  { key: 'BackgroundVolume', tab: 'Sound', name: 'Room and street', help: 'The lamp, the fridge, the hall, the street and the neighbors.', fallback: 100, min: 0, max: 100, step: 5, unit: '%' },
  // Only here: off, the browser game doesn't download the music at all.
  { key: 'Music', tab: 'Sound', name: 'Music', help: 'A piece now and then. Off, it is never downloaded.', fallback: true },
  { key: 'MusicVolume', tab: 'Sound', name: 'Music volume', help: 'How loud the music is.', fallback: 100, min: 0, max: 100, step: 5, unit: '%' },
  { key: 'SoundCaptions', tab: 'Captions', name: 'Sound captions', help: 'Shows sounds that matter as words, such as [Phone buzzes]. Speech always shows.', fallback: false },
  { key: 'TextSize', tab: 'Captions', name: 'Text size', help: 'The size of everything you read: captions, prompts, the phone and menus.', fallback: 100, options: [[100, 'Normal'], [130, 'Large'], [160, 'Largest']] },
  { key: 'CaptionBackground', tab: 'Captions', name: 'Caption background', help: 'How dark the box behind captions is.', fallback: 75, min: 0, max: 100, step: 25, unit: '%' },
  { key: 'CaptionTime', tab: 'Captions', name: 'Caption time', help: 'How long captions stay on screen.', fallback: 100, options: [[100, 'Normal'], [150, 'Longer'], [200, 'Longest']] },
];

const LEARNED_AFTER = 3; // "First time only": a hint goes away after this many uses

// The browser's own storage. It can be missing or full, so nothing depends on it.
export const store = {
  read(key) {
    try {
      return JSON.parse(localStorage.getItem(key));
    } catch (error) {
      return null;
    }
  },
  write(key, value) {
    try {
      localStorage.setItem(key, JSON.stringify(value));
    } catch (error) {
      // Private windows and full disks: the setting simply lasts until the page closes.
    }
  },
  // Everything the game keeps, whichever page asks. The friends page renames keys in key() and
  // removeItem() (friends/start.js), which hides the solo run from them. Object.keys and delete
  // go by the names as they are stored.
  clear() {
    try {
      for (const key of Object.keys(localStorage)) if (OURS.some((start) => key.startsWith(start))) delete localStorage[key];
    } catch (error) {
      // Nothing was kept.
    }
  },
};

// Names the game removes only when it deletes everything.
const GONE_WHEN_DELETED = [KEY, 'felonious-prototype.book', 'felonious-prototype.logs', '.history', 'friends.name'];

// Whether a `storage` event says another tab pressed "Delete everything".
export const deletedElsewhere = ({ key, newValue }) => key === null || (newValue === null && GONE_WHEN_DELETED.some((end) => key.endsWith(end)));

// What the settings are until somebody changes them.
function firstValues() {
  const first = Object.fromEntries(ROWS.map((row) => [row.key, row.fallback]));
  if (window.matchMedia && window.matchMedia('(prefers-reduced-motion: reduce)').matches) first.CameraMovement = 'Reduced';
  return first;
}

export function createSettings() {
  const saved = store.read(KEY) || {};
  const values = firstValues();
  for (const row of ROWS) if (saved.values && row.key in saved.values) values[row.key] = saved.values[row.key];
  let uses = saved.uses || {};
  const listeners = [];

  // Another tab may have changed a setting since this one was opened, so only what changed here goes over
  // what is stored. Without that, an open tab would switch Phone pace back on.
  const keep = (changed = {}) => {
    const now = store.read(KEY) || {};
    store.write(KEY, { values: { ...values, ...now.values, ...changed }, uses: { ...now.uses, ...uses } });
  };

  function apply() {
    const root = document.documentElement;
    root.style.setProperty('--ts', String(values.TextSize / 100));
    root.style.setProperty('--caption-bg', String(values.CaptionBackground / 100));
    root.classList.toggle('ts-large', values.TextSize === 130);
    root.classList.toggle('ts-largest', values.TextSize === 160);
    root.classList.toggle('calm', values.CameraMovement === 'Reduced');
    for (const listener of listeners) listener(values);
  }

  return {
    get: (key) => values[key],
    set(key, value) {
      values[key] = value;
      keep({ [key]: value });
      apply();
    },
    // Whoever switched the counter off has to switch it on again themselves.
    reset() {
      const off = [values, store.read(KEY)?.values].some((one) => one?.CountVisits === false); // also in another tab
      Object.assign(values, firstValues(), off && { CountVisits: false });
      keep({ ...values });
      apply();
    },
    // As on the first visit. Nothing is written down until something is set again.
    forget() {
      Object.assign(values, firstValues());
      uses = {};
      apply();
    },
    // For the counter (count.js). An Off pressed in another tab counts here at once.
    mayCount: () => Boolean(values.CountVisits) && store.read(KEY)?.values?.CountVisits !== false,
    onChange: (listener) => listeners.push(listener),
    apply,
    textScale: () => values.TextSize / 100,
    captionTime: () => values.CaptionTime / 100,
    holdMode: () => values.HoldToUse,
    hintMode: () => values.InteractionHints,
    showsHint: (key) => values.InteractionHints === 'Always'
      || (values.InteractionHints === 'FirstTime' && (uses[key] || 0) < LEARNED_AFTER),
    countUse(key) {
      if ((uses[key] || 0) >= LEARNED_AFTER) return;
      uses[key] = (uses[key] || 0) + 1;
      keep();
    },
  };
}
