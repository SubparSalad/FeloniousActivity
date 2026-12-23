When the police had enough to hold you but nothing they could charge you with, the arrest still sent your case file to court, and you walked home with an empty one. Getting arrested with nothing on you was a free way to start over. Now nobody is arrested without something to charge them with, and the file stays. Arrests belong to a later stage, which can't be played yet.

Found: 2026-12-23
Fixed: 2026-12-23
Where: game rules
Commit: 1cfc287d615b
Link: https://github.com/SubparSalad/FeloniousActivity/pull/330
Title: An arrest with nothing to charge wiped your case file
Page: police

## What was broken

```diff
@@ CaseModel.cpp @@
  FArrestReport Report = BuildReport(Case, Data, LiveView(Case), Data.Rules.ProbableCauseAt);
  if (Enabled(Data))
  {
      Report.Caught = Report.bHeld ? ECaught::Bail : ECaught::Warning;
```

`Arrest` asks `BuildReport` what the police can do with your file. `bHeld` says whether they hold you, and it only asked whether the file was strong enough (probable cause), not whether anything in it was a crime. When it was true, the code below moved everything in the file to court and started a new, empty one, even with no charges at all.

## What fixed it

```diff
@@ CaseModel.cpp @@
  FArrestReport Report = BuildReport(Case, Data, LiveView(Case), Data.Rules.ProbableCauseAt);
+ Report.bHeld = Report.bHeld && Report.ChargeCount > 0;
  if (Enabled(Data))
```

`&&` means "and": police now hold you only if the file is strong enough and there's at least one charge. If not, `Arrest` stops early, nothing goes to court and the file stays as it was. The detective also waits for a charge before asking a judge for an arrest warrant. A new test tries an arrest, a warrant and a search with plenty of witnesses and no crime.

The first version of this fix had two holes, found in review before it was merged. After a search that turned up nothing to charge, police never acted again: they searched a case only once, and now could not arrest either. And an arrest warrant was still served if the charge had gone by the morning. Now they can ask for another search after such a raid, but only after a few days and only on what has turned up since, so old sightings are never used twice. A warrant with nothing left to charge is dropped.
