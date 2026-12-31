On the PC, a money side that started after a bill's first due day took the bill at once, night after night, and could
evict you at the first midnight with no reminder. Only a save with a clock and no money reached it, and only with real
bills, which the room didn't have yet. A save from before the rent had the same trouble on one day in seven: loaded on
rent day, it owed the rent that same night. Now a bill that wasn't on the books yet is first due on the next of its own
days after today, so there is always at least a day to save up for it.

Found: 2026-12-31
Fixed: 2026-12-31
Where: game rules
Commit: 834bab4315b5
Title: Rent was due at once when a run started late
Page: money

## What was broken

```diff
@@ EconomyModel.cpp @@
! Economy.Bills[Index].NextDueDay = Setup.Bills[Index].FirstDueDay;
@@ EconomySaveSections.cpp @@
! while (!FromSave[Index] && State.NextDueDay < Today)
  {
    State.NextDueDay += Interval;
  }
```

`NextDueDay` is the day a bill has to be paid, and `FirstDueDay` is what the bills table says: day 7 for the rent. The first line copied that day whatever the date was, so a run that started on day 20 owed a rent that was 13 days old. The loop under it is the one for a loaded save. It did move an old day on a week at a time, but `<` means "before", so it stopped at today and the rent came out the same night.

## What fixed it

```diff
@@ EconomyModel.cpp @@
+ return Bill.FirstDueDay > Today ? Bill.FirstDueDay : Bill.FirstDueDay + ((Today - Bill.FirstDueDay) / Interval + 1) * Interval;
+ const int Today = DayOf(Economy.Minute);
+ Economy.Bills[Index].NextDueDay = Today > 1 ? FirstDueDayAfter(Setup.Bills[Index], Today) : Setup.Bills[Index].FirstDueDay;
@@ EconomySaveSections.cpp @@
+ Economy.Bills[Index].NextDueDay = EconomySim::FirstDueDayAfter(Setup.Bills[Index], Today);
```

`A ? B : C` picks B when A is true and C when it isn't. The first line is a new function, `FirstDueDayAfter`: a due day still to come stays as it is, and one that is today or past moves on by whole weeks until it is after today. A new run and a loaded save both use it now, so they can't disagree again. A run that starts on day 1 keeps what the table says, even a bill due that very night.
