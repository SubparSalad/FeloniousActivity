# Vehicles and deliveries

**In one line:** deliver, and the sale leaves your doorstep and comes with you onto the street.

| | |
| --- | --- |
| **Fits** | Stage 3, the first stage with a road ("one car", #50, in the [roadmap](../roadmap.md#stage-3-playable-slice)), with more in Updates 1 and 2 |
| **Builds on** | [The town](../world/README.md), heat, the case file, what regulars remember, and the Driving skill in [progression](progression.md) |
| **What exists** | The numbers in [Data/Road](../../Data/README.md#the-road-stage-3-switched-off-until-then), and the rules in plain C++ with tests, in the [simulation plugin](../../Plugins/FeloniousSim/README.md#how-the-road-works-in-short), including "bring it" orders sold at the customer's door |
| **What doesn't** | Anything you can see. The road is switched off in both one-room demo presets, and a test checks that both demos play exactly the same with it wired in |

## How it plays

Nadia wants a quarter by six. So does somebody on the Terrace you've only met once. You put both bags in the trunk, because last time they rode on the seat and you thought about them the whole way there.

You walk around the car with the lights on. One side of the tail is dark. The bulb is twelve dollars, but the shop is the other way, and it's twenty to six. You go.

The lights come on behind you at Laundry corner. You have as long as it takes somebody to get out of a car and walk. Phone away. Hands where they can see them.

"Do you know why I stopped you?"

You do.

## What to build first

**Deliveries on foot, one build week.** Someone texts, you walk to their door, you hand it over, you walk home. It needs no car and no police stop, and it already does the main thing: it takes the sale off your doorstep.

| Piece | Build weeks | What it adds | Cut it if stage 3 runs late? |
| --- | --- | --- | --- |
| Deliveries on foot | 1 | The run: who to visit, in what order, before when | No. This is the smallest version |
| One car | 1.5, plus the town's week for streets a car can use | The trunk, the tag, the lights, a reason to be stopped | Third |
| The traffic stop | 1 | The officer at the window | Second. A car without it is still a car |
| A bike | 0.5 | Speed without plates | First. It needs a riding animation |

**If stage 3 runs late, move the car, the stop and the bike to Update 1.** That's four build weeks, in a stage with [two to eight left over](../world/README.md#stages-2-and-3-are-too-full), and the simulation says you'd lose little. In the first neighborhood a car saves about a minute on a run. Once Ropewalk opens across the bridge, it halves the run:

| Four doors and home again | In stage 3 | Late or missed | Across the bridge (Update 1) | Late or missed |
| --- | --- | --- | --- | --- |
| On foot | 5.7 real minutes | none | 11.3 | 1 in 4 |
| By bike | 4.3 | none | 7.3 | 3 in 100 |
| By car | 4.5 | none | 6.1 | 1 in 100 |

A car beats a bike only on the long roads, because you park it, and the trunk takes longer to open than a backpack.

## What you ride, and when

| Release | What arrives |
| --- | --- |
| Stage 2 | Your feet: the first stage with an outside |
| Stage 3 | Deliveries on foot, then one car (#50), then a bike (#166) |
| Update 1 | Trips worth driving, the bus, a compartment in the car you have (#142), the checkpoint on Merrow Bridge and its dog (#147) |
| Update 2 | Runners and drivers from [the crew](crew.md), dead drops (#23) |
| Later | Chases and losing a tail (#73), breakdowns and fuel (#200), motorcycles, trucks, boats and planes (#199) |

Speeds, room and plates are in `DT_TravelModes` with the rest of the town. Prices are in `DT_Unlocks` with every other unlock.

## The run

**An order becomes a choice.** From stage 3 a regular's text can end two ways: come here, or bring it. Everybody who comes to your door is somebody the hallway sees, and past four a day each one counts for three. The road takes as many as you have time for.

**Say "bring it"** and they wait at home. The sale goes like one at your door, bag, haggle and all, but it happens at theirs: no heat at home, and nobody in your hallway.

**They wait, but not forever.** Each regular has a window (`MeetingWindowHours` in `DT_Customers`, which nothing used until now): Lenny and Tobes two hours, Kai three, Wren four, Nadia six. An in-game hour is two real minutes, so Lenny's window is four. It opens at the time they named. You can be half an hour early; any earlier and nobody's home yet. After the window they'll wait one more hour, and then they've gone.

| You turn up | They remember |
| --- | --- |
| In the window | On time |
| Up to an hour after | Late |
| Not at all | A missed meeting, the worst of the three |
| You text before the window opens to say you can't | Nothing. You lose the sale |
| You text after it has opened to say you can't | A missed meeting |

They cost the same trust as at your own door, but they're memories of their own in [`DT_TrustEvents`](../../Data/README.md#whats-here), so nobody complains about your door when it was theirs. Your notebook has a line for each. The customers have none yet: those get written when the road is built.

**Assumed for now:** what they pay at their door goes straight in the jar, like a sale at yours, and a run counts the order as dropped off once you're there, even if the sale then falls through.

**What it's worth.** An order is about $52. Two runs a day to six doors each is about $4,400 a week, a little over what the "On the road" rung asks for at its best. On foot that takes 16 of the day's 48 real minutes, and by car 13.

**What it does for your home.** Four sales a day at your own door add about 11 points of heat with nothing else going on. The neighbor starts to say things at 15. Half of them delivered makes it 6, and all of them makes it nothing.

**A clean run** has something delivered, nothing late, no stop and no scrape. It's what Driving practice is made of, and it has to be driven: a walk teaches your feet nothing.

## Where you carry it

The choice before every run. Slow is safe, and quick is seen.

| Place | Seconds at each door | Holds | An officer at the window smells it from | Who finds it |
| --- | --- | --- | --- | --- |
| On you | 4 | Under two ounces | 28 g | A pat-down |
| Your backpack | 8 | 2.5 kg | 40 g | A pat-down when you're wearing it. In the car it's on the back seat, closed |
| Loose in the car | 5 | Anything | 28 g | Anyone who looks |
| The trunk | 15 | Anything you'll have in stage 3 | 187 g | A full search |
| A compartment (Update 1) | 45 | 800 g | 560 g | One full search in seven, and then the car goes too |

Smell-proof bags let out a tenth, so the same places hold ten times as much before anyone notices.

**Cash** rides in the same places. A search leaves money alone up to $1,000. Over that, or beside any product at all, it goes with them.

**What a run takes** is the way there and back, plus at each door the table's seconds and 20 more for the talk and the money. On anything you ride, every leg also loses time to parking and setting off: 12 seconds in a car, 4 on a bike. `RunSeconds` adds it up, with `TalkSeconds` and `ParkSeconds` from the tables.

## Traffic stops

**An officer needs a reason, and you could have known it.** That's the whole design. If a patrol car can't see you, or you've given it no reason, nothing happens and no dice roll. A patrol car close enough to see you is one you can see, so there's time to turn off, park, or put the phone down.

**The same reason can't stop you twice in twelve hours.** A different one can. A reason counts as used once you've been stopped for it, or have owned up to it and it's on the ticket, and each new stop starts the twelve in-game hours again.

| The reason | How you'd know | How it ends | Ticket |
| --- | --- | --- | --- |
| They know your name | People say someone has been asking about you | Go quiet. Or be searched with nothing on you, which buys three days: on foot or on a bike the pat-down is enough, in a car they have to look through the car | none |
| The tag | A date on the plate, and your phone three days before | $85 and an hour at the county office | $90 |
| A tail light | Walk behind the car with the lights on | $12 and 15 minutes | $40 |
| A headlight | The road is lit on one side | $18 and 15 minutes | $40 |
| No lights after dark | So is the dashboard | One key | $50 |
| A phone in your hand | It's in your hand | Read texts when you've parked | $75 |
| Speeding | The needle, a fifth over the sign | Slow down | $120 |
| The hour | It's past ten and yours is the only car | Drive by day | none |
| The checkpoint (Update 1) | Cones and lights at the foot of the bridge | The bus, or another day | none |

On foot, only the first one applies.

**The stop.** There's no chase in stage 3. The lights come on, a short fade, and you're at the curb with the window down.

1. **Fifteen real seconds.** Whatever you put away now, you put away with somebody watching you do it.
2. **At the window.** Something in sight, or enough to smell, needs no questions. They search. From here the stop goes by what you were carrying, and where, at this moment: moving things later changes nothing.
3. **"Do you know why I stopped you?"** Name the right reason and the officer relaxes, and half the time the ticket becomes a warning. Name a different one that's also true, and now they know about that too.
4. **"Where are you headed?"** Short is fine. A long story isn't. Driving level 4 opens a calmer answer. If police already have a case that makes you a suspect, they pat you down here.
5. **"Mind if I take a look?"** Only if they're suspicious enough to ask, which is about one stop in five by day. "I'd rather you didn't" is always there, costs a slower ticket, and is never held against you. One officer in ten looks anyway, and whatever that finds [won't stand up](after-the-arrest.md).

From Update 1 an officer who already suspects you can answer "no" by sending for a dog, about half the time.

A ticket takes 20 in-game minutes and a search 30 more. Nobody can skip time on Real pace, so that's 40 real seconds and another 60, with Lenny looking at his phone.

**What one stop costs,** by day, with 20 grams in plain baggies on board. Each number is the chance that it's gone:

| Where it is | Nothing on file about you | You're already a suspect |
| --- | --- | --- |
| On the seat | Always, and you're arrested | Always, and you're arrested |
| On you | 2% if you say no, 20% if you say go ahead | Always (the pat-down), and you're arrested |
| Backpack or trunk | 2%, or 20% | 5%, or 50% with an arrest. The dog makes that 5% a 27% |
| Compartment | Under 1%, or 3% | Under 1%, or 7% |

## How it adds up

Eight in-game weeks on the real map with the real tables, two runs a day to four doors, played 200 times each. The habits are guesses until playtests can count them.

| How they drive | Stops in ten days | Of those, police leave with something | Tickets a week | Suspected by week eight | Arrested |
| --- | --- | --- | --- | --- | --- |
| **Careful.** By day, lights and tag checked, phone away, trunk, smell-proof bags, "I'd rather you didn't" | none | none | none | none | none |
| **Careful, but only after dark** | 0.4 | 2% | none | none | none |
| **Ordinary.** A third of runs at night, fast one time in four, phone one time in ten, backpack, says yes three times in ten | 1.1 | 9% | $53 | 28% | none |
| **Careless.** Bags on the seat, fast more often than not, never fixes anything, argues | 2.8 | 57% | $51 | everyone | everyone, around day 9 |
| **Ordinary, on foot** | none | none | none | none | none |

Those are promises, and tests hold them: change a number in `Data/Road` far enough to break one, and `bash Tools/test-sim.sh` says which.

## What police write down

The road never decides what evidence is worth. It tells the [case file](../../Plugins/FeloniousSim/README.md#how-the-case-file-works-in-short) what happened, and the case file's own search rules do the rest, so nothing here is a new kind of evidence.

- **Every stop in a car writes down whose it is.** From then on the plate is your name.
- **Something in sight** is evidence before anyone picks it up, and then they weigh it. Together that's enough to arrest you by itself.
- **Something found with your permission** is a number in your file. It's an arrest only if police already suspected you before they looked, however much they find. If they'd never heard of you, you drive home without it and with a file.
- **Nothing found is never an arrest,** however strong the case is. The detective works through a judge. An officer at a window works with what they can see.
- **A stop isn't a raid.** Nothing at home is touched. An arrest hands over to [After the arrest](after-the-arrest.md).

## Buying a car, and keeping it

| | Private sale, $1,500 dirty | From a dealer, $4,000 clean |
| --- | --- | --- |
| What's wrong with it | A tail light, on the day you buy it. Nobody mentions it | Nothing |
| The tag | Two weeks | A year |
| Whose name is on it | The last owner's, until a stop or a new tag | Yours, from the first day |
| Parts | Go half again as fast | Go at the normal rate |

Lights go with distance: one about every seven weeks of stage 3 deliveries in a dealer's car, every four or five in a private one, and about twice as often after Update 1. The game never tells you. Fuel and insurance are part of the rung's weekly costs, so there's no gauge to watch.

## Co-op

- **What's on you is yours. What's in the car belongs to whoever is driving.** The officer talks to the driver, and passengers aren't searched in the first version.
- **Whoever drives a friend to the door gets the practice too.** The run counts for both of you, late or on time.
- **Nobody helps a friend out of a stop.** Until it ends the car can't be driven or sold, and nobody can take, sell or stash what you or the car carry. The stop goes by what was there when the officer arrived.
- **The cars and the orders belong to the host's run,** like the jar and the rent. Any player can take an order out, so two of you can split the neighborhood.
- **Everyone has their own stop and their own file.** A car is in the name of whoever bought it from the dealer or last renewed its tag, so police can know it as one player's and not another's.
- **The server decides.** A client asks to answer, hand over or hide something. It never says what was found, and it's never told how suspicious the officer is.
- **Driving is the real risk.** Epic's own developer calls networked vehicle physics [experimental, and a large and complex commitment](https://forums.unrealengine.com/t/ai-controlled-vehicles-stop-working-when-physics-prediction-is-enabled/2835577) (August 2026). So one day goes on a test before anything is built on it: step 2 below. If a guest can't drive well, the host drives and friends ride, and nothing else here changes.

## Building it, in order

Each step works without the ones after it.

1. **One door** (1 week). A text with a place and a time, a walk, a knock, a handover, the walk home. **Done when** you deliver an order you could have sold at home, because you wanted to.
2. **The drive test** (1 day). Two players and the Unreal template's own car, with the Bad [network emulation](../multiplayer.md) profile on. **Done when** a guest can park it and neither of you sees it jump.
3. **The car** (1.5 weeks, after the town's week of streets). Buy it, load the trunk, drive, park, renew the tag, change a bulb. **Done when** you walk around it before a run without being told to.
4. **The stop** (1 week). One officer, one patrol car on a fixed loop, the lights, the window, three questions. **Done when** a tester who gets stopped can say why before the officer does.
5. **The bike** (half a week). **Done when** it's the way you'd choose to go somewhere at noon.

**Keeping it cheap.**

- **The car needs no rigging.** Unreal 5.9's Vehicle template builds its cars from [static pieces attached to an empty skeleton](https://dev.epicgames.com/documentation/unreal-engine/variants-in-game-templates?lang=en-US). One generated body and one generated wheel, used four times, can hang on that skeleton.
- **Generate blank plates** and type the letters in Unreal, because generated writing comes out wrong.
- **No police driving.** The patrol car follows a fixed loop, and the fade puts it behind you.
- **The car uses Chaos Vehicles,** the plugin the template already switches on. A search in December 2026 found no problem with it that is only on Linux. Epic's modular vehicles need a destruction feature this game doesn't, so skip those.

**In Unreal,** a road component on the game state's server side keeps one `FRoad` and calls `AdvanceTo` with the clock. A patrol car that comes within `SightMeters` of a player with nothing in the way calls `MeetPatrol` once as it passes. What comes back becomes shared game events: `Delivery.Window.Opened`, `Delivery.Handed`, `Delivery.Missed`, `Road.Stop.Began`, `Road.Stop.Ended`, `Car.Tag.Expiring`, and the ones progression already named, `Drive.Run.Clean`, `Drive.Stop.Passed` and `Stop.Passed`. A "bring it" order goes through `RoadSales.h`, with the road and the selling model advanced to the same minute. The road's rules never move money or product themselves: the sale at their door is the selling model's.

## What the other designs own

| Subject | Who decides | What the road gives them |
| --- | --- | --- |
| What evidence is worth, and arrest | The case file, then [After the arrest](after-the-arrest.md) | Whose car it is, what was found and with what right |
| Runners and drivers | [The crew](crew.md) | Nothing yet. A hired driver is stopped on 1.5% of runs, more than a careful player and far less than an ordinary one, so hiring is worth it and never beats taking care |
| Streets, patrols, the bus and the checkpoint | [The town](../world/README.md) | How long people take to get anywhere |
| Which customers buy from you | [Rival crews](rivals.md) and the regulars' memory | On time, late or missed |
| Prices and practice | [Progression](progression.md) | Clean runs and passed stops |

One thing for progression to change if the car moves to Update 1: the "On the road" rung starts when you own a car, and it should start with your first delivery instead.

## Content rules

- **Rule 3.** Nobody drives after using, and nothing here gets better for it.
- **Rule 5.** Every driver, passenger and customer is an adult.
- **Rule 6.** The town, its police and its cars are invented. No real badge, plate or make.
- **Rule 9.** A generated car body is something players see, so it goes on the list for Steam's content survey.
- **Rule 10.** Stops, searches, dogs and compartments stay at the level of the news. The numbers are the game's own, and nothing explains how to build a compartment or get past a real officer.

## Questions worth playing before deciding

- Is a minute and a half at the curb tense, or just long? `StopMinutes` and `SearchMinutes` in `DT_RoadRules` are the dials.
- Is an arrest for one bag on the seat fair the first time? It follows from what the case file says those things are worth, and it's the easiest mistake here to never make twice.
- Do you want the car in Early Access even if it costs something else? The [store page draft](../marketing/steam-store-page.md) promises one, so if it moves, that page changes too.

## Sources

Checked in December 2026.

- Epic, Unreal Engine 5.9: [setting up a vehicle](https://dev.epicgames.com/documentation/en-us/unreal-engine/how-to-set-up-vehicles-in-unreal-engine), [vehicle art setup](https://dev.epicgames.com/documentation/en-us/unreal-engine/vehicle-art-setup-in-unreal-engine), [the Vehicle template](https://dev.epicgames.com/documentation/en-us/unreal-engine/vehicle-template-in-unreal-engine), [modular vehicles](https://dev.epicgames.com/documentation/en-us/unreal-engine/chaos-modular-vehicles-quickstart).
- Epic forums, on guests driving: [client stutter](https://forums.unrealengine.com/t/is-there-a-proper-way-to-replicate-chaos-vehicle/629603), [why sending only the steering feels late](https://forums.unrealengine.com/t/the-multiplayer-vehicle-control-dilemma-in-ue5-6-breaking-the-pawn-possession-paradigm/2672922).
- What players of Schedule I say about its cars: [slower than its skateboard, and mostly storage](https://steamcommunity.com/app/3164500/discussions/1/830459392060075075), and [a customer's text throws you out of a moving car](https://steamcommunity.com/app/3164500/discussions/3/591768102733108736/?l=danish). That's why texts here wait until you park.
- Why stops are ordinary: police in the US pull over [more than 50,000 drivers on a typical day](https://openpolicing.stanford.edu/findings).
- Why the dog needs a suspicion: the US Supreme Court's [2015 ruling](https://www.scotusblog.com/2015/04/opinion-analysis-traffic-stops-cant-last-too-long-or-go-too-far-and-no-extra-dog-sniffs) that a finished ticket can't be stretched to wait for one.
