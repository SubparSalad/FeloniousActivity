// Which recording stands in for which tone. To try another one, change the file name: every file
// in sounds/ is listed with its source in sounds/CREDITS.md. Delete a line to go back to the tone.
// Each file already sits level with the tone it replaces; loud turns one up (2) or down (0.5).
export const PICKS = {
  KnockOne: { takes: ['knock-1.mp3'], group: 'Cues', loud: 1 }, // one knock, played in each visitor's rhythm
  PhoneBuzz: { takes: ['buzz-wood.mp3'], group: 'Cues', loud: 1 },
  Snip: { takes: ['snip-1.mp3', 'snip-2.mp3', 'snip-3.mp3'], group: 'Effects', loud: 1 },
  Cash: { takes: ['cash-notes.mp3'], group: 'Effects', loud: 1 },
  Seal: { takes: ['zip-pouch.mp3'], group: 'Effects', loud: 1 },
  Tap: { takes: ['tap-click.mp3'], group: 'Effects', loud: 1 },
  Refuse: { takes: ['refuse-low.mp3'], group: 'Effects', loud: 1 },
  StepDone: { takes: ['done-chime.mp3'], group: 'Effects', loud: 1 },
  Creak: { takes: ['creak-short.mp3'], group: 'Effects', loud: 1 },
  DoorClose: { takes: ['shut-thud.mp3'], group: 'Effects', loud: 1 },
  Paper: { takes: ['paper-1.mp3'], group: 'Effects', loud: 1 },
};
