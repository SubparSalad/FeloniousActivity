Settling a later tax letter also removed an earlier net worth analysis the investigator had already
filed, so a player could clear a finding by paying for the next letter. Settling now takes only the
money meter's spending flags, never a filed analysis. The investigator is switched off until a later
stage.

Found: 2026-12-23
Fixed: 2026-12-23
Where: game rules
Link: https://github.com/SubparSalad/FeloniousActivity/pull/252
Commit: 6d7f81edf72c
Title: Settling one tax letter wiped an earlier finding too
Page: money

## What was broken

```diff
@@ InvestigatorModel.cpp @@
- bool IsLifestyle(CaseSim::EEvidence Kind)
  …
- return Kind == CaseSim::EEvidence::NetWorthGap || Kind == CaseSim::EEvidence::NetWorthAnalysis;
  …
- WithdrawLifestyle(Case, [Sent, bNothingNew](…
```

The case file is the police's pile of evidence against you. A `NetWorthGap` in it is a flag that you spend more than you can explain. A `NetWorthAnalysis` is the investigator's written finding, filed when a letter went unanswered. `IsLifestyle` said yes to both kinds (`||` means "or"). So settling withdrew both kinds, for everything already in the file when the new letter went out, and an earlier finding was always in there by then.

## What fixed it

```diff
@@ InvestigatorModel.cpp @@
+ if (Item.Kind == CaseSim::EEvidence::NetWorthGap && !Item.bWithCourt && … && Which(Item))
  …
    CaseSim::WithdrawItem(Case, Item.Id);
```

The rule now names one kind only. A piece of evidence is taken out when it is a spending flag (`&&` means "and"), isn't with a court yet (`!` means "not"), belongs to this case and passes the test that was handed in, `Which`. A finding that was already filed stays, since nobody paid for that money. An automated test leaves one letter unanswered, settles a later, smaller one, and checks that the first finding is still there.
