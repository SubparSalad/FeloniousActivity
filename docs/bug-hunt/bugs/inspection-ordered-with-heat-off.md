With heat switched off, as in version one, an inspection can still be ordered and its day comes, and a power bill over the limit says it added heat when it added none. Nothing in version one asks for either, so nobody would see it today. Fixed by asking first if anybody could notice anything.

Found: 2026-12-23
Fixed: 2026-12-23
Where: game rules
Commit: 57995cb659cb
Title: An inspection could be ordered with heat switched off
Page: police

## What was broken

```diff
@@ HeatModel.cpp @@
- if (!(Data.Responses.InspectionOdorLimit > 0.f) || Heat.InspectionAtMinute != 0)

- AddMark(Heat, Data, EHeatEvent::PowerBillSpike, EventRowOf(Data, EHeatEvent::PowerBillSpike).HeatAdded);
- return true;
```

The first line decides if an inspection has to be refused. `||` means "or", and `!` means "not". It refused when there were no rules for inspections, or when one was already announced. Version one has the rules in its tables, but heat itself is switched off, and that was never asked.

The other two lines are for a power bill far over the normal amount. They added heat and then answered "yes, it added heat". With heat switched off, `AddMark` adds nothing, but the answer was still yes.

## What fixed it

```diff
@@ HeatModel.cpp @@
+ if (!(Data.Responses.InspectionOdorLimit > 0.f) || !EventRowOf(Data, EHeatEvent::LandlordSmellsGrow).bActive || Heat.InspectionAtMinute != 0)

+ return RecordMark(Heat, Data, EHeatEvent::PowerBillSpike, EventRowOf(Data, EHeatEvent::PowerBillSpike).HeatAdded) > 0.f;
```

An inspector comes to notice something, so the first line now also asks if that is switched on (`bActive`). And the bill no longer assumes its answer: `RecordMark` says how much heat it really added, and only more than nothing (`> 0.f`) is a yes.
