If you had moved out of 4B, Billie still came looking for you at the stop outside your old home, and a deal made in person had you getting your half of its paper ticket twice. Now the talk fits where you live and the ticket arrives once. These scenes are for a later stage and can't be played yet.

Found: 2026-12-22
Fixed: 2026-12-22
Where: game rules
Link: https://github.com/SubparSalad/FeloniousActivity/pull/175
Commit: 6839a53b2228
Title: Billie came to your old street after you had moved
Page: people-and-words

## What was broken

```diff
@@ DT_RivalScenes.csv @@
- Billie_Trouble_01,…,BusStop_Tallow,Trouble,,Story.Billie.Met,…
```

This table is the story's script, with one row for each line somebody says. Near the end of a row are the columns that decide who hears it. The place between the two commas before `Story.Billie.Met` is the "only if" column, and nothing is in it, so this talk didn't care where you lived. It always happened at the stop on Tallow Street, right outside your first home.

```diff
@@ DT_RivalScenes.csv @@
- SitDown_TroubleAgain_02,…,I'll get the ticket. Don't get up.…,Rival.Answer.Sign,…
```

`Rival.Answer.Sign` is how a row tells the game that you said yes. Your half of the ticket then comes in a scene of its own, a day later. These words had it fetched there and then as well, and the line for a yes at your first sit-down did much the same.

## What fixed it

```diff
@@ DT_RivalScenes.csv @@
+ Billie_Trouble_01,…,BusStop_Tallow,Trouble,Rival.Home.Halcyon,…
+ Billie_AtTheCorner_01,…,BusStop_Calder,Trouble,Rival.Home.Elsewhere,…
```

The first row now has a condition, and `Rival.Home.Halcyon` means you still live in 4B. The second row starts a copy of the talk for a player who has moved out, which is what `Rival.Home.Elsewhere` means. That copy happens at a stop on Calder Street instead.

```diff
@@ DT_RivalScenes.csv @@
+ SitDown_TroubleAgain_02,…,I'll send it over tomorrow. Don't get up.…,Rival.Answer.Sign,…
```

The words now match the rules, since the ticket arrives the next day. The line for a yes at your first sit-down now says who will bring it. Two other lines about the ticket were fixed to match, and one passing remark now plays only in the situation it fits.
