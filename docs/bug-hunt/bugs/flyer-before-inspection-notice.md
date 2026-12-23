When an inspection was ordered late in the morning, as the rival crew's is at 10, the police flyer came under the door a day before the inspection notice, and the notice left one day to get ready instead of two. Now the notice comes the day the inspection is ordered, whatever the hour from 7 in the morning to 11 at night, with the flyer after it. The inspection that heat sets off by itself, at 7, plays as before. Full game only.

Found: 2026-12-23
Fixed: 2026-12-23
Where: game rules
Commit: a292514f526c
Title: The police flyer came a day before the inspection notice
Page: police

## What was broken

```diff
@@ HallwayModel.cpp @@
! while (Soonest > StartOfDay(Day) + Row.ToMinute)
! {
!   if (Row.bTodayOnly)
  …
!   ++Day;
! }
```

This picks the day a visit happens. `Soonest` is the earliest minute it could, and `Row.ToMinute` is when its hours end: 8:30 for the landlord's notice, 10:00 for the flyer. `++Day` adds one to the day, and `while` repeats that until the hours are still ahead. At 10 o'clock the notice's hours were over, so it moved to tomorrow, while the flyer's weren't, so it came today. The heat rules had already set the inspection for two days after today, so tomorrow's notice left only one.

## What fixed it

```diff
@@ HallwayModel.cpp @@
+ if (Row.Cause == ECause::InspectionNotice && Soonest > StartOfDay(Day) + Row.ToMinute)
+ {
+   return Soonest;
+ }
```

`Cause` says what set the visit off, and `&&` means "and". So: if these are papers about an inspection and today's hours have gone, `return` hands back `Soonest` right away and nothing below runs. Every other visit still waits for tomorrow.

The flyer's row in `DT_HallVisits.csv` also got 5 in `AfterMinutes`, so that when both papers are late it slides under the door 5 minutes after the notice, not in the same minute. The mistake was an assumption: that an inspection is only ever ordered early in the morning.
