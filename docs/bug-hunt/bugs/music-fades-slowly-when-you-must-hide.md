In the PC game's sound rules, the night score kept playing for up to twelve seconds after the police knocked, when you have thirty to hide and need to hear the hallway. It also lingered under the radio. It now stops at once. Nobody heard this: the Unreal player isn't built.

Found: 2026-12-24
Fixed: 2026-12-24
Where: game rules
Link: https://github.com/SubparSalad/FeloniousActivity/pull/459
Commit: 680be7186a25
Title: The score faded out slowly while you had to hide
Page: police

## What was broken

```diff
@@ SoundscapeModel.cpp @@
! else if (!bHeard && (Moment.bQuiet || Now < Row.HushedUntil))
  {
      Fade = std::min(Fade, Data.Rules.HushFadeSeconds);
  }
```

A sound that must stop gets a fade time. This line picked the short one for a card on screen and for a hushed sound, but forgot the police knock and the radio. Those faded as slowly as the table says for an ordinary change, which is twelve seconds for the score.

## What fixed it

```diff
@@ SoundscapeModel.cpp @@
+ else if (!bHeard && (Moment.bQuiet || bGivesWay || Now < Row.HushedUntil || (IsMusicThatRuns(Sound) && Now < MusicQuietUntil)))
```

`||` means "or". The short fade is now used for any of the four reasons. `std::min` takes the smaller of two numbers, so a sound that was already quicker stays quicker.
