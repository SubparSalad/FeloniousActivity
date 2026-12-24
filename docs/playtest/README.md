# Playtest kit

Everything you need to watch somebody play and learn from it: what to test in each build week and with whom, what to say and what to keep to yourself, a sheet to write on, a short survey, and how a finding turns into a change. It covers [version one of the one-room demo](../demo/one-room-demo.md) up to the fun check in week 24.

| Page | Use it |
| --- | --- |
| [Running a session](running-a-session.md) | On the day. The words to say, what to do when they ask for help, and the talk afterwards |
| [Sheets to print](sheets.html) | On the day. Two sheets for you and two pages for the tester. Open the file in your browser and press Ctrl+P |
| [The fun check](fun-check.md) | Before week 24. What counts as a pass, decided before anyone plays, and what to do with a near miss |
| [Findings](findings.md) | Afterwards. How to write a finding down, name it, rank it, and find the number that fixes it |
| [The session log](session-log.md) | From week 9. The game writes down what happened, and `Tools/replay-session.sh` plays it again and gives you a page of facts |
| [Step through a run](step-through.md) | After any run with a log, yours on the phone included. A page that walks through it moment by moment and marks where they were stuck or idle |

## The short version

1. **Watch, and keep quiet.** What people do is worth more than what they say, and what they say by themselves is worth more than what they say when you ask.
2. **A first-timer can only be used once.** After one sitting they know where everything is. You need at least six, and nine is safer ([the list](#the-people-you-need)). Start the list in week 1.
3. **Test the smallest thing that answers the question.** Most weeks that's you, or one picture and one question to somebody nearby.
4. **Write down what happened, not what to change.** Decide what to change the next day, with every finding in front of you.
5. **Change one number at a time,** and only after you know what you want it to do.

## The people you need

| Who | What they're for | How many |
| --- | --- | --- |
| **You** | Whether it works, and whether it feels right. You can never tell whether it's clear, because you know how it works | 1 |
| **Your co-op friend** | Anything that needs a second player, and practice runs of the session itself. They may see everything, so they never count as a first-timer | 1 |
| **A glance** | Somebody nearby who looks at a picture or a ten-second clip for two minutes and answers one question. They can be anyone who isn't on your first-timer list | whoever is around |
| **First-timers** | Checkpoints and the fun check. They haven't seen the game, or heard you describe how it plays | 1 for Checkpoint A, 1 for Checkpoint B, 3 for the fun check and 1 spare. Add 3 for a second round if you need one |

**Every tester is an adult.** The game is about growing and selling an illegal product, and it's headed for an 18+ rating ([content rules](../content-rules.md)). Say what it's about when you invite them, so nobody is surprised.

**Who makes a good first-timer:**

- Somebody who has moved around a 3D game with a mouse and keyboard, or a gamepad. They don't need to play much. If looking and walking is new to them, that's what your notes will be about.
- For the fun check, at least one who plays this sort of game (Schedule I, a farming game, a shop simulator) and one who doesn't.
- People you know less well tell you more. Close friends and family want to be kind, so lean on what they do rather than what they say.

**Inviting them.** Something like: *"I'm making a video game and I need someone who hasn't seen it to play for an hour while I watch. It's about a small-time crook, with drugs and crime in it, so adults only. You don't need to be good at games, and you can stop whenever you like."* If they ask how it plays, say that not knowing is what makes them useful.

**Keep the list on your own PC,** not in this repository, which is public: a name, whether they're free, and which test they were used for. In notes, logs and findings they're only ever a label, such as `F2` ([how labels work](findings.md#names-for-testers-and-findings)).

## What to test each week

The **Done when** test in each [build week](../guides/build-weeks/README.md) says whether a feature works. This table is about the other question: whether somebody understands it and likes it. Each row is an evening at most, and usually ten minutes.

"Cold" means first thing in a sitting, before you open the editor to work. It's the closest you get to playing like somebody else.

| Week | Feature | The question | With whom | How |
| --- | --- | --- | --- | --- |
| 1 | Groundwork | None yet | You | Nothing to play. Start your list of first-timers |
| 2 | The studio | Does the room say where to go first? | A glance | A screenshot from the mattress. *"What would you look at first in here?"* You want to hear "the closet" or "the light" |
| 3 | Pick up and use | Is picking up the can pleasant the tenth time? | You, then your co-op friend | Pick it up and put it down ten times, cold. Then your friend does it as the client, with the **Bad** network profile |
| 4 | Time | Can you feel the day going by? | You, a glance | Sit through one whole 15-minute day and write down when you first got bored. Then show a screenshot at noon and one at 8 p.m.: *"What time of day is it?"* |
| 5 and 6 | The plant grows | Do the stages look different? | A glance | Four pictures, shuffled: seedling, growing, flowering, ripe. *"Put these in order."* Two people out of two should get it right |
| 7 | Plant health | Can someone see how it's doing? | A glance | Healthy, tired and sick side by side. *"Which one is doing well? What would you do about the others?"* |
| 8 | Watering | Do they stop pouring in time? | Your co-op friend | Hand them the can: *"Water it."* Nothing else. Watch for the moment they stop, and ask why they stopped |
| 9 | The lamp | **[Checkpoint A](#checkpoint-a-week-9)** | First-timer `A1` | 15 minutes, with the [session script](running-a-session.md). The first session with a [log](session-log.md) |
| 10 | Harvest and trim | Do they want to trim another? | Your co-op friend | Give them the scissors and a ripe plant, no instructions. Then offer to stop. Do they stop? |
| 11 and 12 | The scale and bags | Does weighing get quicker and stay fun? | You, your co-op friend | Three eighths in a row (3.5 g). Time each. The third should be the quickest. The [report](session-log.md#read-the-report) counts grabs and seconds for you |
| 13 | The name | Do they enjoy naming it? | Your co-op friend | Watch their face at the prompt. Did they type something real, or the first letters they hit? |
| 14 | The phone | Do you notice a text while you're busy? | You, your co-op friend | Weigh a bag with your back to the phone. Then ask your friend: *"What does Lenny want, and when?"* |
| 15 and 16 | The door | Do they get to the door in time, and like who's there? | Your co-op friend | They wait in the closet for the knock. Time it to the open door. Then ask them to describe the customer |
| 17 | Price and haggling | Does losing a sale make sense? | Your co-op friend | Tell them to try any price they like. When someone walks off: *"Why did they leave?"* |
| 18 | The cash jar | **[Checkpoint B](#checkpoint-b-week-18)** | You, then first-timer `B1` | You play seed to cash. Then 15 minutes with somebody new |
| 19 | Rent | Do you feel it coming? | You | One whole week at normal speed, with a log. Read your report beside the simulated players' |
| 20 and 21 | Sleep and saving | Do they sleep when there's nothing to do? Do they come back? | Your co-op friend | They play for 20 minutes and quit. The next day they carry on. Do they remember what they were doing? |
| 22 | Sounds | Is it better with sound on? | Your co-op friend | Ten minutes with the sound off, ten with it on, and *"what was different?"* Then play them each sound with their eyes shut: *"What was that?"* |
| 23 | Tuning | Does your own week hit the targets? | You, your co-op friend | Three fresh weeks, each with a log. Then a practice run of the whole hour with your friend: script, sheets, log and report |
| 24 | **[The fun check](fun-check.md)** | Is selling the first harvest fun? | First-timers `F1`, `F2`, `F3` (and `F4` if one doesn't count) | An hour each, one at a time, on different days if you can |
| 25 and 26 | Spare | Did the fix work? | New first-timers `G1` to `G3` | Only if the fun check says so |

**When a glance goes wrong** (they can't tell the sick plant from the healthy one), fix it that week. It's the cheapest moment there will ever be.

## Checkpoint A, week 9

**One first-timer, 15 minutes,** the day after you've done the [grow-one, starve-one test](../guides/build-weeks/weeks-05-09.md#checkpoint-a) yourself. There's a closet, a plant, a can and a lamp, and nothing to sell yet, so this is only about whether the room teaches itself.

Use the [session script](running-a-session.md) and the first of the two sheets. After 15 minutes ask only two things: *"What was going on there?"* and *"What did the plant need?"*

| Look for | Good | Worry |
| --- | --- | --- |
| They open the closet | within 45 seconds | after 2 minutes |
| They plant a seed | within a minute and a half | after 3 and a half minutes |
| They water it | within two and a half minutes | after 5 minutes, or they pour until it drowns |
| They touch the lamp | at all | they never notice it can move |
| "What did the plant need?" | water, light, or both, in their own words | "I don't know" |

Fifteen minutes is about one in-game day, so they won't see it grow much. That's fine. One worry is a note for the backlog. **Two or more worries: fix the teaching before week 10,** because every later test depends on somebody getting this far.

## Checkpoint B, week 18

**You first:** the seed-to-cash run in [week 18](../guides/build-weeks/weeks-14-18.md#checkpoint-b). **Then one new first-timer, 15 minutes,** at normal speed. The stash jar in the closet means the phone, the scale, the door and the haggle can all happen on day 1.

The same table as Checkpoint A applies, plus:

| Look for | Good | Worry |
| --- | --- | --- |
| They read the first text | within a minute of the buzz | they never pick the phone up |
| They weigh and seal a bag | without asking you anything | they stand at the scale for two minutes with nothing in the bag |
| They open the door | before the regular gives up | the knock goes unanswered |
| The first sale | a word, a laugh or a smile | nothing at all |
| They sleep when nothing's left to do | by themselves | they stand and wait for more than two minutes |

**Two or more worries: spend a spare week on them now.** Weeks 25 and 26 exist for this. A fun check with a confusing first day measures the confusion, not the fun.

## Before every session with someone else

- [ ] Commit and push, then make sure the thing you're testing starts and works. Play the first five minutes yourself
- [ ] A fresh save. The build has to be one made [for somebody else](../guides/making-a-build.md#part-4-a-build-for-somebody-else), because a test build saves inside its own folder. Delete `~/.config/Epic/FeloniousActivity/Saved/SaveGames/Felonious/`, and `Settings.sav` beside it, because it remembers which first-use hints the last tester saw
- [ ] The log is on, with the tester's label ([how](session-log.md#start-a-log))
- [ ] [The sheets](sheets.html) are printed, and you have two pens and a stopwatch (your phone works)
- [ ] Notifications are off on the PC, and sound is on, with headphones if the room is noisy
- [ ] The tester has the [notice about what you keep](../legal/privacy-notice.md#part-1-for-testers), with its blanks filled in
- [ ] You've read the [script](running-a-session.md) through once

## Where this advice comes from

- Valve's [approach to playtesting](https://cdn.fastly.steamstatic.com/apps/valve/2009/GDC2009_ValvesApproachToPlaytesting.pdf) (GDC 2009): watching, asking and logging each miss something the others catch, "people don't know why they do what they do", and averages hide the extreme cases.
- Wireframe magazine on [playtesting on a budget](https://wireframe.raspberrypi.com/articles/how-to-playtest-your-game-on-a-budget): a few players studied closely beat many studied loosely, friends and family hold back, and what players do is safer to act on than what they say. Its piece on [playtest surveys](https://wireframe.raspberrypi.com/articles/how-to-write-a-playtest-survey): people are bad at predicting what they'll do later, so ask about what just happened.
- Nielsen Norman Group on [talking to people during a test](https://www.nngroup.com/articles/talking-to-users/): hand a question back, and count to ten before you speak.
- Schell Games on [playtest questions](https://schellgames.com/blog/the-definitive-guide-to-playtest-questions-for-video-game-playtesters): a leading question gets you the answer you were hoping for.

The numbers on what three testers can and can't show are worked out in [the fun check](fun-check.md#what-three-testers-can-tell-you).
