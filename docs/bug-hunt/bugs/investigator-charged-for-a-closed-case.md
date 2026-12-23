The accountant and the tax settlement took money even when the case had already gone cold, so a
player could pay for nothing. Both now need the case to be open. The investigator is switched off
until a later stage.

Found: 2026-12-23
Fixed: 2026-12-23
Where: game rules
Link: https://github.com/SubparSalad/FeloniousActivity/pull/252
Commit: 6d7f81edf72c
Title: You could pay to answer a case that had already gone cold
Page: money

## What was broken

```diff
@@ InvestigatorModel.cpp @@
- EAnswer HireAccountant(FFile& File, const FData& Data, LaunderingSim::FMoney& Money, …
  …
- if (File.Stage != EStage::Asking)
  …
- if (File.Stage != EStage::Asking || Case.CaseNumber != File.CaseNumber)
```

These lines belong to the two ways of paying to answer the investigator's letter, an accountant and a settlement. `Stage` says how far the inquiry has got, and `Asking` means a letter is out (`!=` means "is not"). The investigator only closes the inquiry on a cold case at their next look, so until then the stage still said `Asking`. The accountant's code was never even handed the case. The settlement checked which case it was, but not whether that case was still open.

## What fixed it

```diff
@@ InvestigatorModel.cpp @@
+ EAnswer HireAccountant(FFile& File, const FData& Data, const CaseSim::FCase& Case, …
  …
+ if (File.Stage != EStage::Asking || Case.CaseNumber != File.CaseNumber || Case.State != CaseSim::ECaseState::Open)
  {
    return EAnswer::NothingAsked;
```

The accountant's code is now given the case, so it can ask. `||` means "or", so any one of these three is enough to leave with "nothing asked", before any money moves. A case that has gone cold is not `Open`. An automated test lets a case go cold, tries to settle, and checks that the bank keeps every cent.
