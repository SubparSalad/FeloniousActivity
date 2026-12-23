While a deputy is on the floor, every caller went back to the stairs, including the two who are meant to stay where they are. One page and the tables said they stay, another page and the code said everyone goes. The choice is made: the tables are right. A caller whose own sign for a deputy is something other than waiting on the stairs now stays in view, and everyone else still goes back to the stairs. That is easy to change later, in the reactions table. For demo version 2, which can't be played yet.

Found: 2026-12-23
Fixed: 2026-12-23
Where: game rules
Link: https://github.com/SubparSalad/FeloniousActivity/pull/243
Commit: f3de541d6506
Title: A deputy sent even those meant to stay back to the stairs
Page: police

## What was broken

```diff
@@ HallwayModel.cpp @@
- return bPoliceHere && Person.IfBusy == EWait::Behind ? EWait::Stairs : Person.IfBusy;
```

This works out where somebody who isn't at the door waits. `IfBusy` is where that person waits on a normal day, such as behind whoever is at the door. The line says: if a deputy is here (`bPoliceHere`) and (`&&`) this person would stand behind, send them to the stairs, and if not, leave them their usual place. `a ? b : c` means b if a is true and c if it isn't. It never looked at what each person does about a deputy, which is written in a table of reactions, so people whose sign is meant to be seen were sent out of sight too.

## What fixed it

```diff
@@ HallwayModel.cpp @@
+ if (!bPoliceHere || Person.IfBusy != EWait::Behind)
+ {
+     return Person.IfBusy;
+ }
+ bool bOwnSign = false;
+ for (const FReaction& Reaction : Setup.Reactions)
+ {
+     if (Reaction.Person == Who && Reaction.Trigger == ETrigger::Police)
+     {
+         if (Reaction.bWaitsOnStairs)
+         {
+             return EWait::Stairs;
+         }
+         bOwnSign = true;
+     }
+ }
+ return bOwnSign ? Person.IfBusy : EWait::Stairs;
```

With no deputy, or for somebody who wouldn't stand behind anyway, nothing changes (`!` means "not" and `||` means "or"). Otherwise `for` goes through the reaction rows one at a time, looking for this person's rows about the police. A row that says to wait on the stairs sends them there. A police row with any other action sets `bOwnSign`, and unless a stairs row turns up too, they stay in their usual place. With no police row at all, they go to the stairs as before.

```diff
@@ HallwayDataRows.cpp @@
+ Out.bWaitsOnStairs = FindModelName(&HallwaySim::WaitsOnStairsAction, 1, Row.Action) == 0;
```

This is where the table is read in. The rules never saw its `Action` column before, and now each row arrives with a yes or no: does it say to wait on the stairs?
