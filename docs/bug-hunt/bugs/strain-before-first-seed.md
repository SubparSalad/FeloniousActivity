The choice between three strains came after the first harvest, too late for that second seed to ripen before the demo ended, and scenes with Kai, Lenny and Doreen could play at the wrong moment. The choice was moved ahead of the first seed, and the scenes got stricter rules. A later change moved the choice back, and faster plants added the same day give that second seed time.

Found: 2026-12-22
Fixed: 2026-12-22
Where: game rules
Link: https://github.com/SubparSalad/FeloniousActivity/pull/123
Commit: afe7290780bc
Title: The strain pick came too late, and some scenes were mistimed
Page: growing

## What was broken

```diff
@@ DT_StoryScenes.csv @@
- Plumber_Strains_01,…"next one's your pick. …,Time.Morning,Story.Tutorial.Harvested,…
! Kai_Tacos_01,…,7,Time.Morning,Story.Kai.Visited,5,…
! Doreen_OutageWarm_01,…,Power.Outage,Story.Doreen.Friendly,5,…
```

Each of these table rows starts a scene, and names the event that starts it and a flag that must be set first. The offer of three strains waited for the morning after the first harvest, and the demo's plants then grew too slowly for a seed planted that late to ripen. Kai's breakfast started by the clock on day 7 or later, whether or not the door's list had Kai coming. Doreen's scene started the moment the power went out, even with a customer at the door.

## What fixed it

```diff
@@ DT_StoryScenes.csv @@
+ Plumber_Strains_01,…"three packets on the shelf. pick one. …,Room.Closet.Opened,,…
@@ DT_HallVisits.csv @@
+ Doreen_Outage,5,Doreen,None,PowerOutage,0,Friendly,…,Doreen_OutageWarm,…
@@ HallwayModel.h @@
+ PowerOutage,      // the power has just gone out in the building
@@ Data/Story/README.md @@
+ - **Who comes to the door:** … starts from that visit, never from the clock, …
+ - **Sharing a moment:** … Read every OnlyIf at the moment the event happens, before any of those scenes plays. …
```

The strain offer moved to the moment the closet first opens, though a later change the same day put it back. Doreen now has visits in the door's own list, for a new cause named `PowerOutage`, so she waits at home while a customer is at your door. For Kai the story guide got a rule: a scene that a visit plays starts from that visit and never from the clock. Lenny got another: every `OnlyIf`, the column naming that flag, is read before any scene of that moment plays, so one scene can't switch on the next in the same visit. The same change also reworded lines that took things for granted, such as a rug you might never buy, and made the story check stricter.
