Someone who asks for a raise minds being ignored, a little more every week. Giving the raise and cutting the wage back a minute later made them glad once, cost no wages, and wiped the slate: their next ask counted as a first one, which costs nothing. Done every time they asked, it left them fonder of you after half a year than saying nothing would have. Now the cut that takes someone from what they're worth to under it costs two weeks of being ignored at once, so a raise given and taken back is no better than no raise at all. One narrow way round is left: teach them so much between the ask and the raise that they're still underpaid after it, and taking it back skips that charge. This is the crew of Update 2, which isn't in the game yet.

Found: 2026-12-23
Fixed: 2026-12-23
Where: game rules
Link: https://github.com/SubparSalad/FeloniousActivity/pull/239
Commit: f5e9ab28cf82
Title: A raise given and taken back beat giving no raise at all
Page: money

## What was broken

```diff
@@ CrewModel.cpp @@
!     if (Worker.Asking > 0)
      {
          ChangeLoyalty(Crew, Data, Worker, ELoyalty::Underpaid);
      }

  if (Found->Asking > 0 && PerShift >= Found->Asking)
  {
!     Found->Asking = 0;
      ChangeLoyalty(Crew, Data, *Found, ELoyalty::RaiseGiven);
```

`Asking` holds the new wage somebody has asked for, and 0 means they aren't asking. On payday, only a person who was already asking minds being underpaid, so the first ask costs nothing. Giving the raise set `Asking` back to 0, and cutting the wage right after cost only about what the raise had earned. The next payday was a first ask all over again.

## What fixed it

```diff
@@ CrewModel.cpp @@
+ else if (bCut && Found->Asking == 0 && PaidUnderWorth(Data, *Found))
+ {
+     ChangeLoyalty(Crew, Data, *Found, ELoyalty::Underpaid);
+     ChangeLoyalty(Crew, Data, *Found, ELoyalty::Underpaid);
+ }
```

`else if` means "otherwise, if", `&&` means "and", and `bCut` is true when the new wage is lower. In this change, a cut that leaves somebody who wasn't asking paid under what they're worth costs two weeks of being ignored on the spot, one for this week and one for the free first ask to come. `PaidUnderWorth` is the payday's own test, moved into a function so both places use it. A later change in the same pull request limited this to the cut that takes them under, so a wage lowered in steps pays it once.
