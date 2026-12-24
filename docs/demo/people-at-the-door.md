# The people outside the door

The one-room demo has customers who knock, a neighbor, a landlord, an inspector, a plumber and a deputy. The [story](../story/demo-story.md) says what they say, and the heat and selling code says when it matters. This page says how they **behave**: when they come, where they stand, what they notice, what they do about it and how they leave.

**Status:** designed, with its data and its planner written and tested (`bash Tools/test-sim.sh`). Nothing here has been built in the Unreal editor yet. Version one needs only a small part of it. How to build version two's part, click by click, is in [build weeks 30 to 38](../guides/build-weeks/README.md#stage-2-heat-police-and-what-comes-after).

- [The idea in one minute](#the-idea-in-one-minute)
- [What each demo version needs](#what-each-demo-version-needs)
- [What gets through the door](#what-gets-through-the-door)
- [Rules everyone follows](#rules-everyone-follows)
- [The visitor's state chart](#the-visitors-state-chart)
- [Customers](#customers)
- [Doreen, 4A](#doreen-4a)
- [Mr. Pruitt and Ms. Varga](#mr-pruitt-and-ms-varga)
- [Sal, the real plumber](#sal-the-real-plumber)
- [Emmett, the delivery driver](#emmett-the-delivery-driver)
- [Deputy Coombs and the patrol cars](#deputy-coombs-and-the-patrol-cars)
- [Nobody: the rival's card](#nobody-the-rivals-card)
- [The day at a glance](#the-day-at-a-glance)
- [Build it in Unreal](#build-it-in-unreal)
- [The planner, for whoever writes the code](#the-planner-for-whoever-writes-the-code)
- [Choices for the director](#choices-for-the-director)

## The idea in one minute

**The hallway is your heat meter.** You never see a heat number. You see a peephole go dark, a dog sniff at the bottom of your door, a customer cover her nose, a second patrol car. Every one of those signs stands for something the game really counted, and every person gives it in their own way.

Three promises keep that honest:

1. **A sign never changes anything.** Watching Nadia cover her nose adds no heat. The smell had already added it. So a sign can be cut, moved or missed without breaking the balance.
2. **A sign never lies.** Ms. Varga's pen moves at exactly the smell that fails the inspection, and the data check fails if one number moves without the other.
3. **Customers keep the selling code's time.** The economy decides when a customer knocks and when they give up. Everything here fits around that.

## What each demo version needs

| Version | Who is new | What to build | Tables to import |
| --- | --- | --- | --- |
| **1** | Lenny, Kai, Nadia | A gray-box body that walks in, knocks in its own rhythm, waits its turn, trades and walks off. **No AI**: five simple states in one Blueprint. The door is shut until you open it, so nobody ever sees more | `DT_HallPeople` |
| **2** | Doreen, Mr. Pruitt, Ms. Varga, Sal, Deputy Coombs, Mitch, the rival's card | The peephole and the window arrive, so now you can watch. Routines, visits that aren't orders, signs, people who come inside. This is when Unreal's StateTree is worth learning | All four |
| **3** | Tobes, Wren | Nothing new to build: two more rows in each table. Tobes walks in with Kai the first time. When someone has waited a while they text that they're outside, which is the selling code's job | None new |
| **4** | The Plumber, and Emmett the delivery driver | Two more visits. The Plumber collects, and knocks once. Emmett brings the gear you ordered and is gone in nine seconds | None new |
| **5** | Nobody new. Kai twice, without an order | He comes for breakfast on the two Sundays, and sits down against your door | None new |
| **6** | Nobody | Better models and animation, if the fun is there | None new |

**Scope guard.** Don't build version two's behavior while you're in version one. In version one the only things a player can tell through a shut door are *who* is knocking (the rhythm), *how patient* they are (the gap between knocks), and *that someone is still there*.

## What gets through the door

Measured on the [studio plan](../level/studio-layout.md): the hallway is 180 cm wide, your door opens 9.6 cm on its chain, and the stairs are at the west end.

**What you can tell about them**

| | Door shut, version 1 | Peephole, version 2 | On the chain | Window, version 2 |
| --- | --- | --- | --- | --- |
| **See** | Nothing | The far wall from the stairs to 4D, with Doreen's door, and whoever stands at yours | Whoever is at the gap | Streetlights, the bus stop, a patrol car. Never your own building's entrance |
| **Hear** | Their knock, the stair door, footsteps, the deputy's radio | The same | Everything they say | Tires on a wet road |
| **Light** | From version 2, a shadow crosses the line of light under the door just before the knock | | | A car's lights sweep the ceiling |

**What they can tell about you**

| Sense | At the shut door | At the chain | Let inside |
| --- | --- | --- | --- |
| **See** | A thin line of light under the door | The table, the fridge, and the closet if it's open. Never the cash jar, the mattress or the loose floorboard | The whole room, one spot at a time |
| **Smell** | The smell that reaches the hallway (`SmellReachingHallway`, 0 to 10) | The same | The smell in the room, which is stronger |
| **Hear** | Your fans, at night. Doreen hears them through the wall | The same | The same |

The server works all of this out from its own numbers: the smell, the noise, whether the closet is open, whether the lamp is on. It never asks a player's camera what it can see.

## Rules everyone follows

**One person at the door.** First come, first served. Whoever is second waits, doesn't knock, and steps up when the first has gone.

This happens more than you'd think. An hour in the game is about 40 real seconds in version one and 60 in the full demo, and a sale can easily take that long. In version one a customer waits two in-game hours, so if you leave Lenny knocking at 6 p.m., Kai is standing behind him at 7.

**Where they wait** is a column, `IfBusy`:

| Value | What it looks like | Who |
| --- | --- | --- |
| `Behind` | Stands in the hallway behind whoever is at the door, at `Spot_VisitorWait` | Lenny, Kai, Mitch, Tobes, Sal, Mr. Pruitt |
| `Stairs` | Out of sight at the stairs end, at `Spot_VisitorArrive`. Take the body away and bring it back | Nadia, Wren, the deputy, the Plumber |
| `Home` | Goes back into her own flat and tries again | Doreen |

**Police and customers never meet at your door.** The deputy lets a customer finish. While he's on the floor, everyone else who came up the stairs goes back to them, even the ones who'd normally stand behind. It's good manners, it's funny, and it means the player never has to handle both at once. Two people stay where they'd stand anyway, Mitch and Tobes, because their signs for a deputy, in the table of what they react to below, are something to be seen doing. The rule reads `DT_HallReactions`: a `Police` row whose `Action` is `WaitsOnStairs` sends its person to the stairs, and a `Police` row with any other `Action` keeps them in view.

**A customer's clock starts at their knock, a visitor's at your door.** A customer who has waited behind someone else has used up some of their patience: that's the selling code's rule. The deputy, Mr. Pruitt and the rest start counting when they reach the door, so a slow sale never eats your thirty seconds to hide.

**If five customers come in one evening, two share an hour.** There are only four knocking hours (6 to 9 p.m.). If you never open the door to the first of those two, the second gives up at the same moment without ever having knocked. The tests found this one. It needs a very busy evening and a player who ignores the door, so it's left alone.

**Everyone finishes what they're doing.** Nobody vanishes while you can see them. Take a body away only at `Spot_VisitorArrive`, which nothing in your room can see, or inside 4A.

**A crewmate isn't a visitor.** Someone joining your game comes up the same stairs with their own keys, never knocks, and counts for nothing here. They wait in the hallway until the door is clear, as [the first ten minutes](first-ten-minutes.md) says.

**They come whether or not you're awake.** Sleep skips time, so a knock you sleep through is a knock nobody answered: the customer gives up, Doreen leaves a note, Sal tries tomorrow. The [choices below](#choices-for-the-director) cover the two people who should wake you.

## The visitor's state chart

Everyone who comes to the door runs the same chart. Only the numbers and the gestures change, and those are columns in the tables.

```mermaid
stateDiagram-v2
    state "Walking in" as WalkingIn
    state "At the door" as AtTheDoor
    state "Walking off" as WalkingOff
    [*] --> WalkingIn: a few seconds before their knock
    WalkingIn --> Waiting: someone is at the door
    WalkingIn --> Knocking: the door is free
    Waiting --> Knocking: the one in front has gone
    Knocking --> Knocking: KnockAgainMinutes pass
    Knocking --> AtTheDoor: a player opens the door
    Knocking --> WalkingOff: nobody opened in time
    Waiting --> WalkingOff: they ran out of time
    AtTheDoor --> Inside: they have to come in, version 2
    AtTheDoor --> WalkingOff: business done, or sent away
    Inside --> WalkingOff: business done
    WalkingOff --> [*]: out of sight by the stair door
```

| State | What they do | What ends it |
| --- | --- | --- |
| **Walking in** | Appear at `Spot_VisitorArrive`, beside the stair door where neither the chain gap nor the peephole can see, as its sound plays. Walk to `Spot_Visitor`. Doreen starts at `Spot_NeighborDoor` | They reach a spot |
| **Waiting** | Stand at `Spot_VisitorWait`, or go out of sight. Play their `Waits` gesture. No knocking | The one in front leaves |
| **Knocking** | Knock, wait `KnockAgainMinutes`, knock again. Between knocks, `Waits` | The door opens, or their time is up |
| **At the door** | The scene, the haggle, the hand-over, the signs | Sale, walk-out, sent away, or the talk ends |
| **Inside** | Version 2 only: Ms. Varga, Sal and the police. Walk the `Spot_Inside…` points in order | The scene ends |
| **Walking off** | Walk to where they came from. The deputy stops at 4A on the way | They're out of sight |

**The walk starts early so the knock lands on time.** Lenny is at your door 5 real seconds after the stair door opens, Kai in under 3. The planner turns those seconds into game minutes for the length of day you're playing.

## Customers

Version one builds the first three. All of them come up the stairs, and all of them are on the selling code's clock.

| | Walk | Knocks again after | While waiting | If someone's at the door | What it tells you |
| --- | --- | --- | --- | --- | --- |
| **Lenny** | Slow, 90 cm a second | 20 game minutes | Leans on the wall | Stands behind | You've got time. He'll do the whole knock again, exactly the same |
| **Kai** | Fast, 160 | 15 | Sits on the floor | Stands behind and talks to them | Can't wait quietly. "Knocked like a hundred times" |
| **Nadia** | Steady, 140 | 30 | Checks her watch | Waits on the stairs | One knock should be enough. The silence is the pressure |
| **Mitch** (v2) | Unhurried, 130 | 30 | Looks at the doors | Stands behind, listening | Too relaxed |
| **Tobes** (v3) | 140 | 15 | Looks at the doors | Stands behind | Looks at every door but yours |
| **Wren** (v3) | 130 | 30 | Reads an index card | Waits on the stairs | Following Nadia's rules to the letter |

**What they react to, from version two** (`DT_HallReactions`):

| | Waiting | Smell in the hallway | Seeing the grow | A deputy on the floor |
| --- | --- | --- | --- | --- |
| **Lenny** | Looks into the wrong side of the peephole | Sniffs, pleased | | Back to the stairs |
| **Kai** | Waves at the peephole again | Sniffs, impressed | | Back to the stairs |
| **Nadia** | Checks her watch after 10 minutes | Covers her nose, and says so when you open | | Back to the stairs |
| **Mitch** | | Breathes in, slowly | Looks at the closet instead of the bag, and starts asking questions | **Nods hello** |
| **Tobes** | | | Looks past you | Looks at the doors. Neither hides nor nods |
| **Wren** | Rereads the card with Nadia's rules | | | Back to the stairs |

**Mitch's nod is a real clue.** Every other buyer hides from a deputy. A player who watches the peephole on the right evening can work out what he is before the money does it for them. Keep it: it's the cheapest good detective scene in the demo.

**Lenny's bad night (version 3, day 10).** One evening his knock comes out wrong, and the peephole shows him in slippers with one hand on the wall. The [story](../story/demo-script.md) has the scene (`Lenny_Trouble`). It's the one visit that breaks his own row on purpose: play the `Generic` knock, once, and let him slide down the wall instead of leaning on it. Helping him or sending him home isn't a **Send Away**, so nobody's trust drops. Never play it for laughs.

**Leaving.** Sold to, they walk off at their normal speed. Sent away or left knocking, the same, and the text that follows says how they feel. Lenny goes to sit in his car. Tobes walks in with Kai on his first visit (`FirstVisitWith`) and alone after that.

## Doreen, 4A

Doreen lives across the hallway, so she's the one person with a life you can watch. Her day is in `DT_HallRoutines`. Most of her times move a few minutes from day to day, so she feels like a person, but the order never changes, so a player can learn her.

| When | Where | What you see or hear |
| --- | --- | --- |
| About 7:15 a.m. | In the hallway | Her door opens. She picks up the paper in her robe and looks at your door |
| Weekdays, 11 to 1 | Out | Her door locks, twice. She walks her old mail route along Tallow Street |
| Sundays, 9:30 to 2 | Out | At her sister's, with a foil plate |
| About 4:15 to 5 p.m. | In her doorway | Sergeant walks the hallway. He sits down in front of your door |
| About 5:45 to 10:15 p.m. | At her peephole | The small light in her door goes out for as long as someone stands at yours |
| 11:15 p.m. | Asleep | The strip of light under her door goes out |
| Any other time | At home | A podcast through the wall, from 2:15 to 9 p.m. |

```mermaid
stateDiagram-v2
    direction LR
    state "At home" as AtHome
    state "In the hallway" as InTheHallway
    state "At her peephole" as AtHerPeephole
    state "Visiting you" as VisitingYou
    [*] --> AtHome
    AtHome --> InTheHallway: the paper, the cat's walk
    AtHome --> Out: her route, her sister
    AtHome --> AtHerPeephole: evening
    AtHome --> Asleep: lights out
    AtHome --> VisitingYou: she has something to say
    AtHerPeephole --> VisitingYou: the same
```

From every box she goes back to **At home** when its time is up, or when she has said her piece.

**What she notices depends on where she is.** At her peephole she sees who knocks. At home she hears your fan through the wall and knocks on it, three times. In the hallway she smells what Sergeant smells. If two people are waiting outside your door, or a deputy is on the floor, her door opens on its chain. Out or asleep, she gives no sign at all.

**Being out doesn't make you safe.** The heat rules count the whole floor as the neighbor, and 4C and 4D have ears too. Doreen being away only means you don't get her warning. Mechanic [M3, the grapevine](../mechanics/03-the-grapevine.md), is where her absence could start to count, and it should read her hours from this table rather than keep its own.

**When she comes to your door.** She walks across, knocks three times, waits half an hour at most and goes home. Friendly, she says it to your face. Otherwise it's a note under the door, and you hear the paper before you see it.

| Visit | When | Friendly | Not friendly |
| --- | --- | --- | --- |
| Banana bread | Day 3, about 5:20 p.m. | This is where you find out which she'll be | |
| A comment on whatever she noticed most | 2:30 to 3:30 p.m. | Knocks | Note |
| Too many visitors today | 10 minutes after the last straw | Knocks | Note |
| The patrol car this afternoon | Between 4:45 and 5:45 p.m., after the car | Note | Nothing. She doesn't warn you |
| The deputy knocked on hers too | 5 minutes after he leaves | Note: she covered for you | Note: she didn't |

## Mr. Pruitt and Ms. Varga

**His rounds.** Weekdays at about 9 a.m. he tries the stair light and writes something down. Lawsuit, the dog, stops and sniffs at your door if there is any smell at all in the hallway. It's a free warning: the landlord on the floor isn't the landlord *at the door*, so rounds never add heat.

**Rent day, version two.** Two flat knocks at about 4:15 to 4:35 p.m., well before the evening's customers. He counts it twice. If the hallway smells while he's at your door, the dog sniffs, he says his line, and the game adds `LandlordSmellsGrow`, as the heat table already says. If nobody opens he goes away, and rent comes out of the jar at midnight as it does in version one, so ignoring him is never worse than it was.

**The inspection.**

```mermaid
stateDiagram-v2
    state "Notice under the door" as NoticeUnderDoor
    state "Flyer under the door" as FlyerUnderDoor
    state "Working down the hallway" as WorkingTheFloor
    state "At your door" as AtYourDoor
    state "Smoke alarm" as SmokeAlarm
    state "Under the sink" as UnderTheSink
    state "The closet" as TheCloset
    [*] --> NoticeUnderDoor: the morning after heat reaches People are talking
    NoticeUnderDoor --> FlyerUnderDoor: an hour or two later
    FlyerUnderDoor --> WorkingTheFloor: two days later, just before 10 a.m.
    WorkingTheFloor --> AtYourDoor: 10 a.m. exactly
    AtYourDoor --> SmokeAlarm: you open, or he uses his key
    SmokeAlarm --> UnderTheSink
    UnderTheSink --> TheCloset
    TheCloset --> Leaving: she has seen what she's seen
    Leaving --> [*]: the letter comes by text
```

- **The same day, whoever sends it.** Heat posts its notice in the morning. An inspection ordered later, such as by the rival crew at 10, gets its notice right then and the flyer a few minutes behind it, so there are still two days to get ready.
- **You hear it coming.** From about 9:40 they work down the hallway: a knock at 4D, voices, a knock at 4C. Yours is third and 4A is last.
- **Mr. Pruitt knocks and Ms. Varga never does.** She stands behind him reading her clipboard.
- **Inside**, she goes to `Spot_InsideDoor` (the smoke alarm), `Spot_InsideSink`, then `Spot_InsideCloset`. Mr. Pruitt stays by the door. The dog sits on your floor.
- **Her pen is the result.** If the smell in the room is at or above `InspectionOdorLimit`, she breathes in and writes. If the grow is in sight, the flashlight stops on it. Neither one? "Mm-hm", and she moves on.
- **Nobody opens:** you had two days' notice, so he uses his key.

When they leave, the game calls the heat model's `ResolveInspection`. Don't add `LandlordSmellsGrow` as well: that call already does.

## Sal, the real plumber

The pipe bursts, MGMT texts you a time, and Sal comes at least an hour later, between 12:30 and 1:30 p.m. You can hear him whistling on the stairs. He puts the toolbox down, knocks, waits half an hour, and tries again tomorrow if you don't open. The leak keeps leaking.

He walks straight to `Spot_InsideSink`, and he passes the closet on the way. If the grow is in sight there's a long pause, and then the conversation about what not seeing things costs. Whether it adds `RepairmanSeesGrow` depends on what you say to him, as the script has it.

## Emmett, the delivery driver

From version 4 you can order gear, and somebody has to carry it up four floors. He comes the morning after you order, between 11:36 and 12:18, knocks three times fast, and waits **nine game minutes**, which is nine real seconds at the full demo's day length: the app he works for times him at every door. Nobody opens, and there's a slip under the door and another try tomorrow.

He doesn't come in and he isn't after anything. But the app asks him if there was anything unusual at the address, and if the closet was open with the lamp on, there was. That's the `DeliverySeesGrow` heat, and the app thanks *you* for it by text. So the lesson is a habit: closet first, then the door.

The hallway code calls this cause `Delivery`: call `PlanVisits` with it on the morning an order goes out. In the same way, call it with `PowerOutage` when the lights go out in version 5, and Doreen comes over with a flashlight or leaves a note.

## Deputy Coombs and the patrol cars

**Count the cars.** The window is version two's other meter. Cars pass whether or not anyone is after you, and more pass as heat climbs (`FromHeat` in `DT_HallRoutines`):

| Heat level | Each evening |
| --- | --- |
| Calm | One car rolls past, about 8:25 |
| Noticed | And one about 10:35 |
| People are talking | And one about 6:35 |
| Watched | And one parks across the road from about 7:10 until nearly 8, lights off. Nobody gets out |

The slow car with its lights on is different: that's the heat model's response, once, at about 4 p.m. on a day it chooses, and Doreen's note follows.

**The knock.**

```mermaid
stateDiagram-v2
    state "On the stairs" as OnTheStairs
    state "Card under the door" as CardUnderDoor
    state "Knocking on 4A" as Knocking4A
    [*] --> OnTheStairs: one evening, between about 6 and 10 p.m.
    OnTheStairs --> Knocking: your door is free
    Knocking --> Talking: you open the door
    Knocking --> CardUnderDoor: you stay quiet
    Talking --> Knocking4A: nothing in sight
    Talking --> Arrest: something in sight, the run ends
    CardUnderDoor --> Knocking4A
    Knocking4A --> [*]: Doreen's note comes a few minutes later
```

- **When:** between about 6:25 and 9:35 p.m. While heat is at Police at the door, the heat model decides each morning whether today is the day, about one day in three.
- **Before:** the stair door, slow steps, a radio. From the peephole you see him look at the wrong door on purpose.
- **Three hard knocks.** The thirty seconds to hide start on the first one, and he knocks again halfway through.
- **At the chain** he sees what the gap shows: the table and the open closet. A strong smell makes him breathe in, but what he can act on is what's in sight, as the heat rules say.
- **After**, he always knocks on 4A. If you're at the peephole you can watch Doreen decide.

**The warrant.** In the demo, between about 7 and 9 p.m., when heat reaches Raided. (From stage 2 a judge signs one instead, and they come [at six in the morning](../story/caught-story.md#the-morning-they-come).) A lot of knocks at once, several voices, no waiting. The door opens and the run ends. Keep it at the level of a news report: no tactics, no procedure. See the [content rules](../content-rules.md).

## Nobody: the rival's card

On day 12, between 4 and 5 a.m., an index card comes under the door. Nobody is in the hallway if you look, and nobody ever is. **Never make a body for this one.** A player who stays up to catch them should hear one soft step and see an empty hall.

## The day at a glance

All of version two, on a day when everything happens at once, which it never does. Two rows are for later versions and say so.

| Time | At the door | In the hallway | From the window |
| --- | --- | --- | --- |
| 4 to 5 a.m. | The rival's card, day 12 | | |
| 7:15 a.m. | | Doreen and her paper | |
| 8 to 10 a.m. | The inspection notice, then the flyer | Mr. Pruitt's rounds, 9 a.m. | |
| 10 a.m. | The inspection, two days later | Doors knocked one after another | |
| 10:30 to 11 a.m. | Kai with breakfast, days 7 and 14 (version 5) | | |
| 11 a.m. to 1 p.m. | | Doreen is out (weekdays) | |
| 11:36 a.m. to 12:18 p.m. | Emmett with a box (version 4) | | |
| 12:30 to 1:30 p.m. | Sal | | |
| 2:30 to 3:30 p.m. | Doreen's comment | | |
| 4 p.m. | | Sergeant's walk, until 5 | The car that slows down |
| 4:15 to 4:35 p.m. | Rent | | |
| 4:45 to 5:45 p.m. | Doreen's note about the car. Banana bread on day 3 | | |
| 6 to 10 p.m. | **Customers, on the hour.** The deputy, in between | Doreen at her peephole | Patrol cars |

Before 6 p.m. no two people can ever want your door at once, and a test keeps it that way. From 6 p.m. on, the [line at the door](#rules-everyone-follows) sorts it out.

## Build it in Unreal

These steps were written ahead, without an editor to test them in, like the [build weeks](../guides/build-weeks/README.md).

### Version one, inside build weeks 15, 16 and 22

Do this at the end of weeks [15 and 16](../guides/build-weeks/weeks-14-18.md#weeks-15-and-16-three-regulars-at-the-door), once a regular can knock and buy. It adds three things to that `BP_Visitor`: a walk that starts early enough for the knock to land on time, the second knock, and the line at the door.

1. **Import the table.** `Data/Hallway/DT_HallPeople.csv`, row type **HallPersonRow**, into `Content/FeloniousActivity/Data`.
2. **Place the waiting spot.** `Spot_VisitorWait` from the [studio plan](../level/studio-layout.md): a Target Point at -330, -400, 0 with Yaw 30.
3. **Ask Claude:**

   > BP_Visitor from weeks 15 and 16 works. Now make it behave as docs/demo/people-at-the-door.md says, version one only. On the server, keep a HallwaySim setup built from DT_HallPeople. While any order is accepted or at the door, each game minute: get the callers with CallersFromOrders, spawn one BP_Visitor for each at Spot_VisitorArrive early enough for WalkMinutes, let AtTheDoor choose who may knock, send everyone else to Spot_VisitorWait, and play PlanKnocks' cues. A visitor who steps up knocks as soon as they reach the door. After a load, whoever had already knocked stands at their spot at once, and the cues before now are dropped. Their hello still comes from GetVisitorsAtDoor. The economy still decides when they knock and give up. Make the states an enum on BP_Visitor, sent to every player: WalkingIn, Waiting, Knocking, AtTheDoor, WalkingOff. No StateTree and no AI. Tell me what's left for me.

4. **Move them simply.** On the server, a Timeline or **VInterp To Constant** between two spots at `WalkCmPerSec` is enough. A capsule doesn't need to find a path down an empty hallway. The bob of each step, the looks from side to side, a nod and a head shake are [ready-made motions](../animation/README.md#the-phone-and-the-door-weeks-14-to-17).
5. **In week 22**, each person's `Knock` picks their sound: `Lenny` plays `MS_Knock_Lenny`, and `Generic` is for anyone without their own.

**Done when:**

- [ ] With Lenny accepted and the door shut, you hear his knock, and the same knock again every 20 game minutes (about 12 real seconds) until he gives up
- [ ] With Lenny unanswered at 6 and Kai due at 7, Kai doesn't knock until Lenny has gone. Send Lenny away and Kai knocks a second or two later
- [ ] With your eyes shut, you can tell the three of them apart
- [ ] **Two players:** both windows hear the same knocks and see the same person at the gap. Then once with the **Bad** network profile

To see the second one, accept every order and leave the door shut. In 200 simulated runs, somebody ended up waiting behind somebody else by the evening of day 3 every time, and on day 2 in about half of them.

### Version two: when it's worth learning StateTree

Now the player can watch, so people need to look like they mean it. Unreal's StateTree is a state chart you draw in the editor, which is what the charts on this page are. Learn it on Doreen: she's one person, always there, with a simple day.

1. **Switch it on.** **Edit → Plugins**, enable **StateTree** and **GameplayStateTree**, and restart, as in [Epic's quick start](https://dev.epicgames.com/documentation/en-us/unreal-engine/statetree-quick-start-guide). Do that tutorial first: it's an evening, and it covers states, transitions and tasks.
2. **Import the other three tables:** `DT_HallRoutines` as **HallRoutineRow**, `DT_HallVisits` as **HallVisitRow**, `DT_HallReactions` as **HallReactionRow**.
3. **Place the version two spots** from the studio plan: `Spot_NeighborDoor` and the three in **Studio/Spots**.
4. **Doreen first.** `BP_Neighbor`, in `Content/FeloniousActivity/Heat`, is a Character with an AI Controller, and the controller runs `ST_Neighbor`. Her states are the ones in [her chart](#doreen-4a). The **Move To** task walks a character for you, but it [needs that AI Controller](https://dev.epicgames.com/documentation/unreal-engine/API/Plugins/GameplayStateTreeModule/FStateTreeMoveToTask) and a **Nav Mesh Bounds Volume** around the hallway.
5. **The tree asks, the planner answers.** Don't type hours into the tree. Claude adds one component that knows where everyone should be (`WhereIs`) and sends the tree an event when that changes, with [Send StateTree Event](https://dev.epicgames.com/documentation/unreal-engine/BlueprintAPI/Gameplay/StateTree/SendStateTreeEvent). Each state changes on its event.
6. **Then the visitor.** `ST_Visitor` is [the chart above](#the-visitors-state-chart), with **Inside** added. Swap it into `BP_Visitor` in place of version one's enum. The spots, the knocks and the line don't change. Doreen's **Visiting you** box is this same chart, so ask Claude to share it rather than draw it twice.
7. **Signs last.** One task, `STT_ShowSign`, asks the planner for the sign that applies now (`React`), plays its `Action`, its caption and its line, and remembers it's done.

**How the chart's words map to StateTree's:**

| On this page | In StateTree |
| --- | --- |
| A box | A **State** |
| An arrow | A **Transition** |
| "after something happens" on an arrow | The transition's **Trigger**: a task finished, or an event |
| "only if" | An **Enter Condition** on the state it points at |
| What they do in a box | **Tasks** on that state |

You don't need behavior trees, Smart Objects or AI Perception for any of this. The server already knows the smell, the noise and who is where, so nobody has to *sense* anything. Those tools earn their place on the street in stage 3, where people find things to do by themselves.

**The gestures** are the `Waits`, `Leaves` and `Action` columns: 24 short poses in all, shared between people. In gray box, a gesture can be a lean, a turn of the head box and a caption. Make the ones you see most first: `ChecksWatch`, `SniffsAir`, `LooksPastYou`, `DarkensPeephole`, `OpensOnChain`.

**Done when:**

- [ ] You can stand at the peephole for a day and say what Doreen does and roughly when
- [ ] With the closet open and no filter, someone gives you a sign before the first comment comes
- [ ] The deputy arrives during a sale, waits for it to end, and you still get the full thirty seconds
- [ ] With Mitch at the door and the deputy on the floor, you can see the nod
- [ ] An inspection you pass and one you fail look different before the text comes
- [ ] **Two players:** one at the peephole and one at the window agree about who was where. Someone who joins in the middle of a visit sees the visitor in the right place

## The planner, for whoever writes the code

`HallwayModel.h` in the [simulation plugin](../../Plugins/FeloniousSim/README.md) is plain C++ with no Unreal in it, like the other models. It keeps no state, so it adds nothing to the save: every time is worked out from the run's seed, the day and the row's name.

| Ask it | When | What you get |
| --- | --- | --- |
| `CallersFromOrders` | Each game minute while an order is accepted | Every customer on the way or at the door, on the economy's times |
| `PlanVisits(cause)` | When something happens: midnight (`StoryDay`), a rent day, a heat response, a burst pipe | Who comes because of it, and the minute they come |
| `CallerFromVisit`, `StepUp` | When a planned visit's minute comes, and when it first reaches the door | The same kind of caller as a customer, whose wait starts at the door |
| `AtTheDoor`, `WaitsWhere` | Each game minute anyone is there | Who may knock, and where everyone else stands |
| `PlanKnocks`, `WalkMinutes` | When someone sets off or steps up | Walk in, knock, knock again, give up, each with its minute |
| `PlanDay`, `WhereIs` | At midnight, and whenever a tree asks | Everyone's day, and where one person is now |
| `React` | While someone can notice something | The one sign that applies, or none |

- **Heat responses are named the same** in both models, so `PatrolSlowsDown` from the heat model is the cause `PatrolSlowsDown` here. The heat model decides at `WakeUpHour`; this decides what time of day it shows.
- **Chain the causes.** When `Patrol_Slows` happens, fire `Heat.Patrol.Slowed` and call `PlanVisits(PatrolSlowed)`. When the deputy leaves a clean door, call `PlanVisits(KnockPassed)`.
- **Check the scene before you plan the visit.** If `Plays` names a scene whose OnlyIf isn't met, or that has already played, leave the visit out. The scene then starts from the visit, never from its own StartsOn.
- **After `Tomorrow`**, plan the same visit again from the next midnight.
- **When a new run starts**, make one seed that isn't 0 and save it in Run info (`FRunInfoSave::Seed`). **On loading a save**, call the same functions with the seed from there; if it is 0, the save is from before the hallway, so make one then. A visit already played is the story's flag to remember, not this model's.
- **`Plays`** in `DT_HallVisits` is a story tag to fire, a scene to start, or the first part of a bark situation (`Comment_` plus the heat event). The data check makes sure it exists.
- **Only the economy's knocks count as visitors for heat.** Doreen, Mr. Pruitt and the rest never do.

**To change something:** edit the CSV in `Data/Hallway/`, run `python3 Tools/check-data.py` and `bash Tools/test-sim.sh`, then reimport. The tests catch a visit from someone who's out, two people wanting the door in the afternoon, and anyone in two places.

## Choices for the director

Each is set to the recommendation now, and each is easy to change.

1. **Should a police knock wake you?** Recommended: yes, and the inspection and the warrant too. They're the big scenes, and sleeping through one would feel like the game cheated. Everyone else you can sleep through. *To change it:* it's one check in the sleep code, when version two builds it.
2. **When is rent taken in version two?** Recommended: when you hand it to Mr. Pruitt, and at midnight if you never opened. Then a player can still sell on the evening of rent day, as in version one.
3. **Does Doreen being out make the hallway safer?** Recommended: not in version two. It would reward players for a timetable instead of for a filter. It's a good question again when the grapevine (M3) gives her a memory.
4. **Is Mitch's nod too easy?** Recommended: keep it for the first playtest. If most testers spot him on it, lower its `Priority` so he covers it sometimes, or drop the row.

## Check against the content rules

- Everyone who comes to the door is an adult, with a row in `DT_Characters`.
- Police behavior is what a neighbor would see through a peephole: a knock, a card, a car. No tactics or procedures, and no real agency.
- Signs show the player that the game noticed. None of them teaches how to hide anything from anyone real.
- The people buying aren't the joke, and Lenny least of all. What's funny is waiting in a hallway.
