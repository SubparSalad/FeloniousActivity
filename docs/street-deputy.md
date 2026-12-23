# The deputy on your street

From stage 2 you can walk out of the Halcyon's front door, and some nights somebody else is out there. A second deputy walks Tallow Street, on foot, with a flashlight and nowhere to be. This page says what he sees, what he does about it, and what it costs you.

[Build week 45](guides/build-weeks/weeks-44-47.md#week-45-the-officer-on-tallow-street) builds him, step by step. Its rules came first and most of them are here unchanged. Trying them on the real case file found two holes, and [this page closes both](#what-a-stop-does-to-the-case). Nothing here is in the game yet.

> **Draft, parked on December 23, 2026.** It isn't ready to merge. Fix these first, then delete this note. Where the whole job stands is in [the resume note](resume/deputy-test.md).
>
> 1. **The first row of the table in [What a stop does to the case](#what-a-stop-does-to-the-case) is wrong.** By week 45's rules he never stops anybody below suspicion, so nothing is seen and there is no 35. It should only say that he says good evening and you keep the bag.
> 2. **That section says two holes and describes one.** Say both. What he sees is never taken, so you keep the bag even when you're arrested. And an arrest with nothing to charge empties the file.
> 3. **The second one isn't only a hole.** The code on main already has that ending on purpose: booking answers `NothingToCharge`, Deputy Coombs says there's nothing to charge you with, and the case keeps one more arrest on its count. So "a clean slate" is too strong. Ask the director whether the street should refuse that trade, as this page does, or allow it, as the door does. Check whether the detective's own arrest warrant can end the same way.
> 4. **"If you run"** needs a meaning without a run key, because the game has none yet: leaving while he's walking up to you.
> 5. **After he gives up, he mustn't follow again at once,** or he turns to and fro. Add a number for it to the table, such as `FollowAgainSeconds`, starting at 90.
> 6. **The first follow** needs one more sentence: if you stand still he walks past and says good evening. "First" means first in this case number, and the save keeps that number.
> 7. **The round, the three minutes and the 98%** come from a rough sketch of the street, not from the level. Say so, and give a range: two to three real minutes a round. The route from week 43 decides.
> 8. **Testing needs a command that sends him out now.** On a 2-minute test day his four hours last 20 real seconds.
> 9. **Customers.** [The town page](world/README.md) used to say a patrol can see who comes to your door, and week 43 turns one point of his route to face it. This page changed that line and says he never counts customers. The reason belongs here in a sentence: every visitor already reaches the case as a neighbor's tip, in `Data/Law/DT_CaseFeeds.csv`, so he'd count them twice. A customer who arrives while he's at the steps could wait at the bus stop, as they wait on the stairs for Deputy Coombs.
> 10. **Pockets.** The page says he never looks in a pocket or a bag in stage 2. Find out what a player can carry out of sight by then. If product fits in a pocket, a stop can never find any, and the page has to say so or change.
> 11. **The curfew.** [After the arrest](after-the-arrest.md) says "You're home anyway", from before there was a street. Read the curfew's row in `Data/Custody` and the custody code before promising that he reports you.
> 12. **The `Coming:` line** in `docs/changes/added-street-deputy-design.md` probably has to go: a design page is a plan, and plans get no line. Think again about the deputy test's line too, since that test may never ship.
> 13. **Two of you** should say that he leaves a follow for something he recognizes.
> 14. **From stage 3** should say that on the road a stop is a roll of the dice, and here it's certain, and which of the two wins.
>
> **What differs from week 45,** to tell the walkthroughs' thread when this merges: a thing he recognizes is a reason at any line; the first follow never ends in a stop; product in your hand is taken, with `ResolveSearch` between `RecordEvidence` and `Arrest`; no arrest without a charge, and no `ResolveSearch` for a clean stop; ten to two, by the night's chance; noticing takes light and keeping you in sight doesn't; one stop a night for the whole street; the column names; three saved values for each player; his name and eight draft lines. Week 44's knock has the question in point 3 as well.

- [What he's for](#what-hes-for)
- [One night](#one-night)
- [What he does](#what-he-does)
- [What he sees](#what-he-sees)
- [What's in your hands](#whats-in-your-hands)
- [Followed, then stopped](#followed-then-stopped)
- [What a stop does to the case](#what-a-stop-does-to-the-case)
- [His hours and his round](#his-hours-and-his-round)
- [His numbers](#his-numbers)
- [How you know, whoever you are](#how-you-know-whoever-you-are)
- [Two of you](#two-of-you)
- [What he never does](#what-he-never-does)
- [Who he is](#who-he-is)
- [How it connects](#how-it-connects)
- [From stage 3](#from-stage-3)
- [Building him](#building-him)
- [Yours to decide](#yours-to-decide)

## What he's for

**Cars count heat. The man on foot counts the case.** From version 2 you read the neighborhood's mood by [counting patrol cars](people-at-the-door.md#deputy-coombs-and-the-patrol-cars) from the window. The detective's file has no sign like that. You get [whispers](../Plugins/FeloniousSim/README.md#how-the-case-file-works-in-short), and some of them are false.

The deputy never is. If he says good evening and walks on, police have nothing much. If his steps start to match yours, they know your name. It's the one honest answer in the game about where you stand, and you have to go outside to get it.

He also gives the street a reason to be a street. Without him the walk to the bus stop is 25 seconds of scenery.

## One night

Half past ten. You're at the window with the lamp off. A man in uniform comes along the brick row, stops at the bus stop and looks up, and for a second his flashlight is on your glass. The curtains are shut. He writes nothing, and walks on.

He crosses. Now you can't see him: [the window never shows your own side of the street](level/studio-layout.md). You know roughly how long he takes over there, so you count, and he comes out on the far side again.

Tomorrow at six there may be a knock, or so Lenny's cousin says. There's a jar on the table that would be better off somewhere else tonight. You put it down again. You go out with nothing, just to see.

"Evening," he says.

Eight steps later there are two pairs of footsteps.

## What he does

| When the case is | He |
| --- | --- |
| **Below suspicion,** or there's no case | Walks his round. Says good evening. Looks up at 4B when a light shows, and writes |
| **At reasonable suspicion** | The same, and if he sees you he follows. If you let him reach you, he asks what's in the bag. Once a night at most |
| **At probable cause** | Looks exactly the same from the outside. If he reaches you and there's something to charge you with, it's an arrest |

Three rules sit on top of the table:

- **What he can recognize in your hands is a reason by itself,** whatever the case says. Week 45 had him wish you a good evening while you carried a plant past him, and the first tester would have called that a bug.
- **The first time is only a sign.** The first time he follows you in a case, he follows and gives up. So nobody with empty hands is ever stopped who hasn't heard the footsteps before.
- **You can always walk away.** He's a little slower than you, he never runs, and he never comes through the building's front door. No chase, no fight and no gun in this stage.

**If you run,** he doesn't. He writes it down, and he's out again tomorrow night for certain. That's all it does. Being scared isn't evidence, so nothing goes in the file.

## What he sees

He sees with eyes: from where he is, in front of him, with nothing in between.

| | |
| --- | --- |
| **Under a lamp** | From 15 m |
| **Between two lamps** | From 7 m |
| **In one of the three dark places** | Never, even from a step away |
| **What's in your hands** | From 5 m, in the light |
| **4B's window** | From the far sidewalk only. From your own steps it's straight above him |

**Noticing you takes light. Keeping you in sight doesn't.** Once he follows, the dark between two lamps won't hide you: he knows who he's following. It takes a wall, a dark place, or being 25 m away, for two seconds. Without that rule he'd lose you at the edge of every lamp, and turn to and fro.

**The three dark places** are the ones from [week 43](guides/build-weeks/weeks-39-43.md#part-3-light-and-dark): by the parked cars, the far end of the brick row, and the doorway of the boarded-up house. Stand in one and he walks past, close enough to hear his radio. That's a promise, so it has no exceptions.

**A light in your window** is already in the rules. Every hour from ten at night to six in the morning that a lit grow shows, heat counts it (`LightLeakHour`) and the case file gets a patrol's sighting. He's how you see it happen. He never adds a second one, and he only writes in an hour that counted. On nights he isn't out, it was a car, as before.

## What's in your hands

| You're carrying | He |
| --- | --- |
| **Nothing** | Has nothing to ask about. He may still stop you, and it's a short talk |
| **Something shut or ordinary:** a tied trash bag, a cardboard box, groceries, a new lamp in its carton | Asks once: *What's in the bag?* Whatever you answer, he doesn't look inside, and nothing is written down |
| **Something he can recognize:** buds, a sealed bag, a pre-roll, a plant, the scale | Doesn't need to ask |

Which is which comes from the item's kind, not from a list of its own: `Product` in `DT_CraftItems`, any plant, and the scale. Trimmings in a tied trash bag are trash. They count once, in [the building's bin](../Data/README.md), and never again here.

Money in your hand is no reason for anything. If he finds product, the money beside it goes too, which is the rule [on the road](vehicles.md) as well.

There's a way to play this. Five meters is close, he's slow, and he has a flashlight. Before he's that near you can put it down, hand it to a friend, or go back in.

## Followed, then stopped

1. **He sees you, and he has a reason.** He lets you get about 15 m ahead, twenty steps. His steps match yours.
2. **You keep walking.** He's slower, so after about 20 seconds you're out of reach, and after 45 seconds he gives up whatever happens. If you go home he stops at the steps, waits a moment, and turns back.
3. **You stand in the dark.** He loses you, slows down, and walks past.
4. **You stand still in the light.** He walks up. It takes about ten seconds, and you can change your mind for all of them.
5. **He's there.** What counts is what's in your hands at that moment, and the server writes the result down before the first word is spoken. So quitting in the middle doesn't undo it, and it can't be talked worse.
6. **Three answers,** the same buttons as at the door: `Groceries`, `Trash`, `Do I have to say?`. The third is always there, always fine, and never held against you. They change what he says back, and nothing else.
7. **"Have a good night."** He walks on, and he won't follow you again until tomorrow. Being stopped with nothing buys you the rest of the night. That's meant: [on the road](vehicles.md#traffic-stops) it buys three days.

**Something he recognizes skips the line.** From five meters he walks straight up, first time or not, stopped tonight or not. You still have until he's there: put it down or hand it over in the light, right in front of him, and he has already seen it. In the dark, or behind the shelter, he hasn't.

## What a stop does to the case

These come from the real case file and its tables (`Data/Law`), tried in a small program on December 23, 2026. A case is suspicion at 20 and probable cause at 50.

| On file before | Stopped with nothing | He sees 20 g in your hand, by week 45's rules | The same, and he takes it |
| --- | --- | --- | --- |
| Nothing | He walks past | 35. He says good evening, or lets you go, and you keep the bag | 70. Arrested, possession, $500 bail |
| Light in the window, and a witness (34) | Still 34 | 78. Arrested, **charged with nothing, and the file is empty afterwards** | 125. Arrested, possession, $500 bail |
| Two sales to an undercover officer (26) | Still 26 | 76. Arrested for the sales, not for the bag | 136. Arrested for both, $8,000 bail |
| Every kind of tip, record and witness, confirmed, and no sale (103) | By week 45: arrested, **charged with nothing, and the file is empty afterwards** | The same | 201. Arrested, possession, $500 bail |

**The two holes.** An arrest sends the whole file to court, and a new one starts at zero. If nothing in it is a crime by itself, there's no charge, and you walk home with a clean slate. So by the first rules the best thing you could do with a dangerous case was to go outside and get arrested.

**Closed like this:**

- **He takes what he saw.** The order is the one a stop on the road already uses: `RecordEvidence` with `PlainView`, then `ResolveSearch` on the basis `PlainView` with the grams, the scale and the cash beside them, then `Arrest`. The bag leaves the world and goes into the file. Product in your hands is then always an arrest, with a charge that says why: possession for a bag, the same with intent if the scale is with it, cultivation for a plant.
- **He only arrests for something he can name.** Before any arrest the server tries `Arrest` on a copy of the file. If the copy's `ChargeCount` is 0, he says good night, and the detective goes on waiting for a warrant. That covers empty hands at probable cause. It also covers a scale by itself: he keeps it, the file grows, and you go home, because owning a scale isn't a crime.
- **A clean stop is never a search.** Don't call `ResolveSearch` for it. An empty search cuts the case by 30%, and that's for [a home they turned over](guides/build-weeks/weeks-44-47.md#week-46-the-warrant), not for a question on the sidewalk.

## His hours and his round

**From ten to two.** Ten is when a light in the window starts to count, so when he writes, something was written. It's also after the last customer's usual hour and after [Deputy Coombs's knocks](people-at-the-door.md#deputy-coombs-and-the-patrol-cars), so the two are never about at once.

**Not every night.** The server decides at ten, from the run's seed and the day, so loading a save can't change it.

| The case | Chance he's out | In four weeks |
| --- | --- | --- |
| Below suspicion | 35% | About 10 nights |
| Reasonable suspicion | 60% | About 17 |
| Probable cause | 85% | About 24 |

**His round** is the eight points from [week 43](guides/build-weeks/weeks-39-43.md#part-2-the-patrols-route), at 1.2 m a second, the same as Deputy Coombs in the hallway. Paced out on a plan of the street it's about 180 m and just under three real minutes, with his stops:

- He's on the far sidewalk nearly half the time, where you can watch him.
- He's on your side, where you can't, for two fifths of it. Start with six seconds at your front steps, looking at the door.
- With the demo's 24-minute day he gets round once or twice a night, and with the full game's 48-minute day nearly three times. A 15-minute day isn't enough for one whole round, so test him on a longer one.

**When he's out, he'll see you.** A walk to the bus stop and back takes about 40 seconds, and in 4,000 tries on that plan he noticed 98% of them. So the choice isn't whether to sneak past him. It's whether to go out while he's there, and what to have in your hands. The dark places are for when you already did.

## His numbers

One table, `DT_PatrolRules` in `Data/Law`, with one row, `Stage2`. Week 45 makes it. These are where to start:

| Column | Start with | What it is |
| --- | --- | --- |
| `FromHour`, `ToHour` | 22, 2 | The hours he walks |
| `NightChance`, `NightChanceSuspected`, `NightChanceProbable` | 0.35, 0.6, 0.85 | How likely he's out, by the case's line |
| `WalkMps` | 1.2 | His own pace, in meters a second |
| `SeesInLightMeters`, `SeesInDarkMeters` | 15, 7 | How far he notices a person |
| `SeesAngle` | 120 | How wide, in degrees. While he stands still he looks all round |
| `KnowsItMeters` | 5 | How near he has to be to recognize what you hold. 0 switches that reason off |
| `FollowMeters` | 15 | How far behind he stays |
| `FollowSpeedShare` | 0.85 | His pace while following, as a share of the player's own. Under 1, or nobody can walk away |
| `WalkUpMps` | 1.5 | How fast he comes up when you stand still |
| `LosesAtMeters`, `LosesAfterSeconds` | 25, 2 | When he has lost you |
| `FollowSeconds` | 45 | When he gives up anyway |
| `StopsPerNight` | 1 | For the whole street, not for each player |
| `bFirstFollowOnlyWatches` | true | The first follow in a case never ends in a stop |

`FollowSpeedShare` is a share and not a speed because the player's walking speed [isn't picked yet](level/studio-layout.md#decisions-for-the-director). At 3.5 m a second he's 15 m behind you, and 25 m behind after 19 seconds and 67 m.

**In the save,** next to each player's case file: the day he last stopped them, the day he's certain to be back, and whether they've had their first follow. Where he's standing isn't saved. After a load he starts his round again.

## How you know, whoever you are

No meter, no icon and no music. Everything he does has to be seen, heard and read.

| What's happening | You see | You hear | In words |
| --- | --- | --- | --- |
| He's out tonight | A man on the far sidewalk, or his flashlight | Slow steps, a radio with no words in it | *[A radio, down in the street]* |
| He's looking at something | The flashlight comes on, and points at it | A click | *[Click of a flashlight]* |
| He's writing | The light stays on your window, his head goes down | | *[He writes something down]* |
| He's following you | Under each lamp, a second shadow next to yours | His steps match yours | *[Footsteps behind you]* |
| He's walking up | The shadow gets longer | The steps get quicker | *[Footsteps, closer]* |
| He's lost you | The light sweeps the parked cars, then goes off | The steps slow down | *[The footsteps go past]* |

The flashlight is off while he walks. So from the window you can tell where he's looking, and that's the fairest warning in the game.

Ordinary dark still has to show shapes on a dim screen: week 43 checks it at both ends of the **Brightness** setting.

## Two of you

- **One deputy, one person at a time.** He follows whoever he has a reason for, and if that's both of you, the nearer one. He stays with them until he's lost them.
- **One stop a night, for everybody.** So one of you can go out with empty hands and be the reason he's busy. It's a good plan, and he's not supposed to see through it.
- **Everyone has their own case.** A stop goes into the file of the person he stopped, for what was in *their* hands. Handing the bag over before he's within five meters works, and then it's your friend's bag.
- **Somebody at the window** can text what he's doing, but only for the half of the round they can see.
- **On both screens** he looks at the same player, the flashlight points at the same thing, and the one who isn't stopped watches it from the outside. The server decides all of it. A client is never told the case's line, or why he follows.

## What he never does

- **He never goes by who somebody is.** Not a face, a coat, a body or the hour. He has two reasons, and both are things you did: police know your name, or he can see what you're holding.
- **He never counts your customers.** Doreen does that. One pair of eyes on the door is enough, and a sale that counted twice would feel like a cheat. They walk past him, and he says good evening to them too.
- **He never searches a bag, a pocket or your home** in this stage. See [stage 3](#from-stage-3).
- **He never lies to you, and refusing is never held against you.**
- **He never shows how police work.** He walks, looks, asks and writes, at the level of a news report and no closer. [Rule 10](content-rules.md) covers what players do as well: standing in the dark works because it's a game's dark place, not because it's advice.

## Who he is

**Deputy Teague,** 29, polite and bored. Not Deputy Coombs, who knocks on doors and is tired: Coombs has seen it all, and Teague would like to see any of it. Nights were supposed to be more interesting. Coombs's body, another head, another coat, and boots you can hear.

Eight lines to start from, for `DT_Barks`. They're drafts, and yours to change:

| When | He says |
| --- | --- |
| He passes you | "Evening." |
| He passes you again | "Still evening." |
| He looks up and writes | "Fourth floor. Somebody's up late." |
| He stops you, with a bag | "What's in the bag?" |
| He stops you, with nothing | "Just walking? Me too. They pay me for it, that's the difference." |
| You ask if you have to say | "No. I have to ask, though. It's most of the job." |
| You run | "I'm not running. ...I'll put down that you did." |
| He lets you go | "All right, then. Have a good night." |

And one for the night it goes wrong, before [the arrest](after-the-arrest.md) takes over: "That's not groceries. Put it on the step for me, would you? Slowly's fine. I've got until two."

## How it connects

| | |
| --- | --- |
| **Heat** | He raises none. A light in the window counts once, whoever saw it |
| **The case file** | He's the one sign that follows the case's line exactly. He adds something only when he recognizes what you hold |
| **The knock** | At the chain [the same hole is open](guides/build-weeks/weeks-44-47.md#week-44-the-file): something seen, nothing taken, and an arrest that clears the file. The copy test above closes it there, too |
| **After the arrest** | A stop that ends badly goes to booking, like any other. The clue for a patrol's sighting says *stand where the car was*. On nights he was out, that's the bus stop, and the line needs a second version |
| **Out on bail** | A new file starts at zero, so he walks past you again. On supervised release your curfew is ten o'clock and he's the one person who'd notice: if he sees you outside, that's `BreakRule` with `Curfew`, once a night |
| **Nerve** | A follow is a close call, about as bad as a patrol car slowing down. One more row in `Data/Nerve`, and not needed for week 45 |
| **Mitch** | Every real customer looks at their shoes when they pass him. [Mitch nods](people-at-the-door.md). A second chance to notice, for one row of data |
| **The deputy test** | [That hour](proposals/solo-cop-career.md) is about two doors, not the street. Teague isn't in it |

## From stage 3

[Traffic stops](vehicles.md#traffic-stops) arrive with the first car, and their rules already cover somebody on foot. Then there should be one kind of stop, not two:

- **He keeps** his hours, his eyes, his round and the follow. They stay in `DT_PatrolRules`.
- **The stop becomes the road's.** When he reaches you he calls `MeetPatrol`, with `KnownToPolice` as the reason. If you're already a suspect he may check your pockets and your backpack, and a stop with nothing on you buys three days.
- **The road needs one more reason** before that: what's in your hands. Its tables have no place for something carried in the open by somebody on foot.
- **Calder has the city's police,** and more of them. Teague stays in Kilnside.

## Building him

It fits [build week 45](guides/build-weeks/weeks-44-47.md#week-45-the-officer-on-tallow-street). What this page adds is about a day: recognizing what's in your hands, taking it, trying the arrest on a copy, and the first follow.

1. **He walks, and he looks up.** His round, his hours, the flashlight. *Done when* you can tell from the window where he's looking, and `fa.Case` shows the same number of sightings with him and without him.
2. **He follows.** Eyes, the dark places, giving up. *Done when* testers find a dark place without being told, and nobody who keeps walking is ever caught.
3. **He stops you.** Hands, the three answers, the arrest. *Done when* every row of [the table above](#what-a-stop-does-to-the-case) comes out as its last column says, in plain C++, without Unreal.

**If the week runs late, cut in this order:** Mitch's nod, the curfew, the line for passing you twice. Never the flashlight or the footsteps: without them he's unfair.

## Yours to decide

The page follows the first answer to each. Changing any of them later is one number or one small rule.

| Question | This page says | The other way |
| --- | --- | --- |
| Does he act on what's in your hands when police don't know you? | Yes, from 5 m | `KnowsItMeters` 0. Kinder to a first evening outside, and strange to look at |
| Is the first follow only a sign? | Yes | `bFirstFollowOnlyWatches` false. Tenser, and somebody will say the arrest came from nowhere |
| What happens to something you put down outside and leave? | It's gone by morning, and it's nobody's. No evidence, no product | It stays where it is. Then the street is a free hiding place, and the search at six in the morning loses its teeth |
