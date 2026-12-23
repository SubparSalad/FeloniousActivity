Letting someone on your crew go with a full week's pay, and nothing still owed, means they don't leave angry. That week was counted at whatever their wage was that minute, so cutting the wage to one cent first made five cents enough. Now the week is counted at their wage or at the wage they would ask for, whichever is more. This is the crew of Update 2, which isn't in the game yet.

Found: 2026-12-23
Fixed: 2026-12-23
Where: game rules
Link: https://github.com/SubparSalad/FeloniousActivity/pull/239
Commit: f5e9ab28cf82
Title: Cutting a wage to one cent made firing cost five cents
Page: money

## What was broken

```diff
@@ CrewModel.cpp @@
- const bool bSoftened = Severance >= Found->Wage * …TiredAfterShifts;
```

Severance is the money you hand somebody when you let them go. `bSoftened` notes, yes or no, whether it was enough to keep them from leaving angry, and enough meant five shifts at `Found->Wage`, their wage at that moment. Nothing stopped you from cutting that wage to one cent first. Five cents then passed the test.

## What fixed it

```diff
@@ CrewModel.cpp @@
+ const FCents Worth = AskedWage(Data, Worker);
+ return (Worker.Wage > Worth ? Worker.Wage : Worth) * …TiredAfterShifts;

+ const bool bSoftened = Severance >= FullSeverance(Data, *Found);
```

A new function, `FullSeverance`, works out a week's pay. `AskedWage` is what they'd ask at their skill today, and `A ? B : C` picks B when A is true and C when it isn't, here the bigger of that wage and the one they have now. So however far you cut the wage on the way out, a week never costs less than five shifts at what they'd ask. Somebody paid more than that has their week counted at the higher wage, though cutting it back to what they'd ask still lowers the week.
