# Vehicles and deliveries

**In one line:** deliver, and the sale leaves your doorstep and comes with you onto the street.

**Status: draft, paused.** The rules below are settled enough to build from. No tables or code exist yet, and the numbers marked *rough* were worked out by hand and have never been simulated.

## What you ride, and when

| Release | What arrives | Why then |
| --- | --- | --- |
| Stage 2 | On foot | The first stage with an outside |
| Stage 3 | Deliveries on foot, then one car (#50), then a bike (#166, the first thing to cut) | The "On the road" rung in [the ladder](progression.md) |
| Update 1 | The bus, a van, compartments (#142), the bridge checkpoint and its dog (#147), breakdowns (#200) | The first trips too long to walk, see [the town](world/README.md) |
| Update 2 | Runners and drivers from [the crew](crew.md), dead drops (#23) | The first release with a crew |
| Later | Chases, losing a tail (#73), motorcycles, trucks, boats and planes (#199) | |

In stage 3 the car isn't for speed, because the neighborhood is about 350 m across. It's for the trunk and for looking like you belong. Its plates lead back to you.

## The run

Pack, plan the stops, travel, hand over, come home, count.

- A delivery is the same order text with a place and a time window. The window's length is `MeetingWindowHours` in `DT_Customers`, which nothing uses yet.
- Inside the window is on time. After it is late, then missed. All three reuse the rows of `DT_TrustEvents`, so regulars remember them.
- A delivered sale adds no visitor and no sale at your door, so the home's heat never hears of it. That's the reason to do it.
- Texts buzz while you drive and are read when you're parked. Reading one at the wheel is something an officer can see.
- A clean run (everything on time, police found nothing) gives the Driving practice already in `DT_SkillXp`.

*Rough:* about three runs a day of four orders each reaches the rung's $4,000 a week.

## Where you carry it

| Place | Good | Bad |
| --- | --- | --- |
| On you | Quick at the door, never in sight | Found by a pat-down, which police may do once your case reaches reasonable suspicion |
| Loose in the car | Quickest of all | In plain view of anyone at the window |
| A bag | Holds more | Goes where you go |
| The trunk | Out of sight, and a pat-down doesn't reach it | Slow, and you open it in the street at every stop |
| A compartment (Update 1) | Survives most searches | The car is seized if it's found |

An ounce or so in plain baggies can't be smelled at the window. Much more can. So the decision before each run is how much to take at once, and small loads are the safe answer.

## Traffic stops

**An officer needs a reason, and you could have known it.** No patrol car in sight means no stop. The reasons: a dead light, an expired tag, no headlights after dark, a phone at the wheel, speeding, or police already knowing your car. The checkpoint and dark tint join in Update 1.

1. **"Do you know why I stopped you?"** The officer's first question is this design's own test. Name the right reason and it goes better.
2. **What's in sight or can be smelled** needs no asking.
3. **"Mind if I take a look?"** Yes to an empty car weakens the case against you. No is always allowed, and it costs time while the next customer waits. A search with no reason behind it is thrown out later, with everything it found.
4. **A ticket, and you're free to go,** or an arrest, which hands over to [After the arrest](after-the-arrest.md).

There is no chase in stage 3. The lights come on, a short fade, and you're at the curb with the window down. That needs one officer, one parked patrol car and no police driving.

*Rough:* a run meets a patrol car about one time in four, and a stop should come about once in ten days.

**What it tells the case file.** No new kinds of evidence: the plate ties the car to you, something in sight is `PlainView`, and a search goes through the case file's own search rules with the basis it was made on.

**Two ways to own the car,** at the prices already in `DT_Unlocks`. The private sale is cheap, comes with a fault to find by walking around it, and its tag soon runs out. The dealer's car works, and is in your name from the first day.

## Co-op

What's on you is yours. What's in the trunk belongs to whoever is driving. Money, product and evidence stay on the server.

Driving is the technical risk. Epic's own developer calls networked vehicle physics [still experimental and a large, complex commitment](https://forums.unrealengine.com/t/ai-controlled-vehicles-stop-working-when-physics-prediction-is-enabled/2835577) (August 2026). So spend one day testing a guest at the wheel before building on it. The fallback is that the host drives and friends ride.

## Building it cheaply

- The Unreal 5.9 Vehicle template's cars are now [static mesh pieces attached to an empty skeleton](https://dev.epicgames.com/documentation/unreal-engine/variants-in-game-templates?lang=en-US). One generated body and one generated wheel used four times can hang on that skeleton with no rigging.
- [Setting up a vehicle in 5.9](https://dev.epicgames.com/documentation/en-us/unreal-engine/how-to-set-up-vehicles-in-unreal-engine) needs the Chaos Vehicles plugin. No Linux-only problem turned up in the search.
- Generate blank plates and type the letters in Unreal, because generated text is unreliable.

*Rough* build weeks: deliveries on foot 1, the car 1.5, the stop 1, the bike 0.5. The streets a car needs are a separate week, already in the [town's build plan](world/build-plan.csv). Cut in this order: the bike, the car, the stop. Deliveries on foot are the smallest version, and work alone.

**Done when** a tester who gets stopped can say why before the officer does.

## Left to do

1. Tables: road rules, vehicles, carrying places, stop reasons and the answers at the window. Speeds and liters stay in `DT_TravelModes` and prices in `DT_Unlocks`.
2. A plain C++ road model with tests in the simulation plugin, switched off by a new column in `DT_GameRules` that says `None` in both demo presets, plus a test that both demos play the same.
3. Replace every *rough* number here with a simulated one, then add the co-op, content rules and sources sections the other design pages have.

## Content rules

- **Rule 5.** Every driver, customer and passenger is an adult.
- **Rule 6.** The town, its police and its cars are invented.
- **Rule 10.** Stops, searches and compartments stay at the level of the news, never a how-to.
