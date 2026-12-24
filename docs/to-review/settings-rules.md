# Settings rules: picks to look over

All are easy to change. The rules are in `Plugins/FeloniousSim/Source/FeloniousSim/Public/UI/SettingsModel.h`.

| Choice | Picked | Why | The other option |
| --- | --- | --- | --- |
| ‹ › past the last answer of a choice | Goes round to the first; a slider stops at its ends | An On/Off choice would otherwise have one dead arrow | Stop at the ends |
| A saved value that no longer fits | A slider takes its nearest step; anything else reads as the default, and the saved text is left alone | A value from a newer build comes back when that build runs again | Write the default over it |
| How long a sound's caption stays | 2.6 seconds times Caption time, as in the browser game. Speech is worked out from its length | The job said to match the browser | Work sounds out from their length too |
| Where the timing numbers live (reading speed, 3 s second press, 10 s keep-or-undo, 3 uses for a hint, text sizes) | Defaults in `FTuning` that the widgets can override | The design keeps them as widget variables | A new data table for them |
