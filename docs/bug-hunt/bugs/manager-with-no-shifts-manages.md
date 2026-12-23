A manager stops most of the stealing, keeps work moving while you're away and hires people who never meet you. All of that came from holding the job, not from doing it: a manager given no work days was paid nothing and still did all three. Now a manager manages only on the days they work, for a day from the hour each shift begins, and a shift they're in the middle of can't be called off. This is the crew of Update 2, which isn't in the game yet.

Found: 2026-12-23
Fixed: 2026-12-23
Where: game rules
Link: https://github.com/SubparSalad/FeloniousActivity/pull/239
Commit: f5e9ab28cf82
Title: A manager who never worked still did the whole job
Page: money

## What was broken

```diff
@@ CrewModel.cpp @@
-     SkimChance *= HasManager(Crew) && … ? Rules.ManagerSkimShare : 1.f;

-     if (Met == 0 && !HasManager(Crew))
```

The first line makes stealing less likely when there is a manager (`*=` multiplies the chance, `&&` means "and", and `? :` picks one of two numbers). The second turns down a hire that no player met, unless there is a manager (`!` means "not"). Both asked `HasManager`, which means "does somebody hold the job?", and the speed of work while you're away asked the same thing another way. None of them asked whether that person works, though a manager with no work days is paid nothing.

## What fixed it

```diff
@@ CrewModel.cpp @@
+ return Start >= Worker.AvailableFrom && (Worker.WorkDays >> … & 1) != 0;

+ if (Met == 0 && !ManagerAtWork(Crew, Data))

+ if (bAtWork && !bGoesOn && Found->Role == ERole::Manager)
+ {
+     return EResult::NotNow;
+ }
```

`Start` is the last time the manager's shift hour came round. The first line asks whether that shift counts: it has to fall on a work day, after their hours were last set (`return` hands the answer back, and `>>` and `& 1` pick that weekday out of `WorkDays`). All three perks now ask whether the manager is at work in this sense. In the last lines, `bAtWork` means a shift is under way right now, and `bGoesOn` that the change would keep it. Those lines refuse a change of hours or days that would call off a manager's shift. A shift that's called off is never paid, and the others would already have had the good of the manager.
