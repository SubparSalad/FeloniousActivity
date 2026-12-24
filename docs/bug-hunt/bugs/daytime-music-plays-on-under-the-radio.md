In the PC game's sound rules, a daytime piece of music that had started could not be stopped: turning the radio on a few seconds later would have played both at once, and a card or the police knock would not have stopped it either. The rules now say when to stop it. Nobody heard this: the Unreal player isn't built.

Found: 2026-12-24
Fixed: 2026-12-24
Where: game rules
Link: https://github.com/SubparSalad/FeloniousActivity/pull/459
Commit: 680be7186a25
Title: A piece of music, once started, played over everything
Page: police

## What was broken

```diff
@@ SoundscapeModel.cpp @@
  if (Sound.Kind == EKind::Loop)
  {
!     OutLoops.push_back({ Index, bHeard ? Level(Index, Moment) : 0.f, Fade });
      continue;
  }
```

`OutLoops` is the list of how loud each running sound should be. Only loops were on it. The daytime piece is started once, like a creak, so after it began the rules never mentioned it again.

## What fixed it

```diff
@@ SoundscapeModel.cpp @@
+ const bool bMusicSpot = Sound.Kind == EKind::Spot && IsMusicThatRuns(Sound);
+ if (Sound.Kind == EKind::Loop || bMusicSpot)
```

A piece of music that is started once is now on the list too. A volume of 0 there tells the game to stop it.
