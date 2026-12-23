A visitor who was still on the way to the door was planned to knock and give up on the same minute, with no second knock. Their wait only starts once they reach the door, and the plan took the missing wait for no wait at all. Now someone on the way only walks in and knocks, and the later knocks and the giving up are left until they reach the door. This only touched planned visits, which can't be played yet. Version one's customers were never affected.

Found: 2026-12-23
Fixed: 2026-12-23
Where: game rules
Link: https://github.com/SubparSalad/FeloniousActivity/pull/229
Commit: d05c32024664
Title: A visitor on the way gave up at the first knock
Page: people-and-words

## What was broken

```diff
@@ HallwayModel.cpp @@
  std::vector<FCue> Cues = {
      { ECue::WalksIn, KnockMinute - WalkMinutes(Setup, Person, WalkCentimetres) },
      { ECue::Knocks, KnockMinute },
  };
  const FMinute Again = Setup.People[static_cast<size_t>(Person)].KnockAgainMinutes;
! for (FMinute Next = KnockMinute + Again; Again > 0 && Next < LeaveMinute; Next += Again)
  {
      Cues.push_back({ ECue::KnocksAgain, Next });
  }
! Cues.push_back({ ECue::GivesUp, std::max(KnockMinute, LeaveMinute) });
```

This writes the list of what a visitor does at your door: walk in, knock, knock again every few minutes, give up. `LeaveMinute` is the minute they give up. Somebody still on the way has no such minute yet, because their wait only starts at the door. The game writes "not yet" down as the number -1, and this code never asked about it. It took -1 for a real minute, one long gone. So the loop that adds the later knocks never ran, and the last line put giving up on the same minute as the first knock.

## What fixed it

```diff
@@ HallwayModel.cpp @@
+ if (LeaveMinute == Never)
+ {
+     // A planned visit on its way: its wait only starts when it steps up, so there is
+     // no minute to give up on yet. Plan again after StepUp for the rest.
+     return Cues;
+ }
  const FMinute Again = Setup.People[static_cast<size_t>(Person)].KnockAgainMinutes;
```

`Never` is the name for that -1. Now the code looks for it first. If it's there, the plan is only "walk in and knock", and `return` hands that back. Once they are at the door and their wait has started, the game is meant to ask for the plan again, and that one has the later knocks and the giving up in it.
