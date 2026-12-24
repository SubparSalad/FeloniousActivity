# Build weeks 53 and later: the rest of the arrest, if there's time

These weeks are extra. Stage 2 is finished without them, and nothing in stage 3 needs them. They hold the arrest scenes that didn't fit, **best first**: do one, two or none, in this order, and stop whenever you'd rather build something else.

These steps were written ahead, without an editor to test them in. See [the note on the index page](README.md).

[← Weeks 48 to 52](weeks-48-52.md) · [Build weeks](README.md)

---

## Before you start any of them

- [ ] [Stage 2's four tests](weeks-48-52.md#part-4-stage-2s-test) pass. If one doesn't, that's what the spare week is for
- [ ] Nobody has asked for something else more. Look through your testers' notes first
- [ ] You've picked **one** week from the table

| Week | What it adds | Worth it because |
| --- | --- | --- |
| [A](#week-a-one-phone-call) | One phone call, dialed from memory | It's the scene people will tell each other about |
| [B](#week-b-three-questions) | Three questions, and *I want a lawyer* | What you say comes back a week later |
| [C](#week-c-the-tray-ten-fingers-and-the-cell) | The tray, the prints, the ride, the cell in the evening | It slows the night down |
| [D](#week-d-a-week-with-surprises) | Doreen's notes, a boat, a box, the last night | The second time on bail isn't the first time again |
| [E](#week-e-days-in-county) | Three things to do inside, and a man with soup | County is a place instead of a fade |

All the lines are written. In `DT_CaughtScenes` they're the rows marked `Full`, and week 49's `fa.ArrestFull 1` plays them. So each week begins the same way: turn that on, play it through, and see what's there with no hands in it yet.

---

## Week A: One phone call

*Idea #312.*

**Goal:** your phone is in a tray with everyone's number in it. There's a phone on the wall. Whose number do you know?

Branch `mcp/one-call`.

### Part 1: Ask Claude

> Build week A of docs/guides/build-weeks/weeks-53-and-later.md. The PhoneCall scene after the photo. WBP_WallPhone with twelve keys that work with the mouse, the number keys and a controller, and a small window with the digits so far. Seven digits, then it rings. The server looks the number up in DT_PhoneCalls and calls MakeCall; a number that's nobody's is WrongNumber, and the client never gets the list. The setting Remember numbers for me, off by default, shows the names of people the player has met. While the player's free, a contact's page in the Phone shows the number, and one number can be written on the back of the hand. Hang up is always there.

### Part 2: Your parts

1. **The phone on the wall** by the counter: a box, a handset, a cord, twelve keys. Two numbers painted above it: the public defender and Night Heron.
2. **The sounds.** A tone for every key, a ring far away, a click. Twelve tones that differ are how fingers remember.
3. **The number on your hand.** On a contact's page in the Phone, a small button, `Write it on my hand`. It shows on the hand that holds the bag. One number only, gone after a week.
4. **Pick each person's sound of picking up.** Lenny drops it first. Mr. Pruitt breathes.

### Test it

1. Get arrested, and call somebody from memory. You, the person, not the game.
2. Every number in the table once, and one wrong one.
3. Call the defender: one more question on the file in the morning. Call Night Heron: the first payment is smaller on the card. Call Kai: somebody watered the plant.
4. With the setting on. With a controller. With the sound off and captions on.

**Done when:**

- [ ] A tester knows Kai's number the second time, and is proud of it
- [ ] Each call changes one thing you can point at
- [ ] It passes [every feature's network check](README.md#every-features-network-check)

**Commit:** `feature: one phone call, if you know the number`.

---

## Week B: Three questions

*Idea #35, and [lies are inventory](../../mechanics/10-lies-are-inventory.md).*

**Goal:** Detective Pike has a folder, a coffee and all day.

Branch `mcp/questions`.

### Part 1: Ask Claude

> Build week B of docs/guides/build-weeks/weeks-53-and-later.md. The Questions scene at Jail_Table, after the photo or the call. Four answers each time through WBP_DoorChoices, always in this order: I want a lawyer, answer, dodge, lie. AnswerQuestion on the server. The first ends the scene, costs nothing, and is on screen from the first question to the last. A dodge plays the line where Pike shows what he has, from this player's file. A lie is kept, and comes back at the rulings as LieFound. Check every line against the content rules: this scene never teaches how a real interview works or how to get through one.

### Part 2: Your parts

1. **Pike's half of the table.** A folder, thicker than the one you'll see tomorrow. A paper cup. The coffee goes down by a third with every question, so the player can see how long this is.
2. **Silence.** After each question, nothing for two seconds before the buttons come. In a game that's an age.
3. **Where a lie goes.** Ask for the word *said* and the lie's own line on the rulings call. The player should groan, not wonder.

### Test it

1. Four runs, one with each answer from the first question on.
2. The lawyer button is always first, always lit, and pressing it is met with respect.
3. Lie about the visitors, then on day 6 listen to the call.

**Done when:**

- [ ] Asking for a lawyer feels like the right answer, because it is
- [ ] A dodge is worth something, and a lie has a price
- [ ] It passes [every feature's network check](README.md#every-features-network-check)

**Commit:** `feature: three questions, and you don't have to answer them`.

---

## Week C: The tray, ten fingers and the cell

*Ideas #35 and #313.*

**Goal:** the slow parts. They're short, and they make the photo and the small hours land harder.

Branch `mcp/booking`.

### Part 1: Ask Claude

> Build week C of docs/guides/build-weeks/weeks-53-and-later.md: the Ride, Property, Fingerprints, CellEvening, CellDawn and PropertyBack scenes. The tray holds what the player was really carrying, one thing at a time, named aloud by the clerk. The sheet can be read or just signed, and reading can show the paperwork slip that PaperworkGap already rolled. Fingerprints use week 10's trimming control: steady and slow, a smudge means again, with an assist setting. RepeatMinutes for a second arrest: shorter, and other lines. Any scene is skipped by holding E.

### Part 2: Your parts

1. **The ride** is a gray box with one small window, two benches and a radio. Outside, a long plane with your own street painted on it as boxes slides by. The song is one you like, very quiet. The game's own stations get their sound in stage 3, so any loop you have will do.
2. **The tray:** gray plastic, deep enough that things land with a sound. Use the sounds the props already have.
3. **The glass** for the prints lights up under the finger. A good one is a soft tick. After ten of them the clerk says something kind, or something tired.
4. **The other person in the cell.** Two characters from the cast, one friendly, one quiet, sitting at the far end of the bench. They're adults, they're dressed, and they're people.
5. **Morning.** A slot, a tray, an orange. Somebody would like your orange.

### Test it

1. The whole night, first time: about ten minutes from the cuffs to the file.
2. The whole night, second time: under five.
3. Somebody with shaky hands, or your left hand, can do the prints with the assist on.

**Done when:**

- [ ] Nobody holds E the first time, and nobody minds holding it the third
- [ ] It passes [every feature's network check](README.md#every-features-network-check)

**Commit:** `feature: the long way through the booking hall`.

---

## Week D: A week with surprises

*Idea #316.*

**Goal:** Doreen has notes. The check-in officer thinks you own a boat. Somebody wants a box kept warm for one night. And before court, a quiet evening.

Branch `mcp/bail-surprises`.

### Part 1: Ask Claude

> Build week D of docs/guides/build-weeks/weeks-53-and-later.md. DT_CustodyEvents' random BailWeek rows, SmallEventsPerWeek of them, and the scenes marked Full for the fixed days: NewsTravels, DoreenKnows, OneBox, LastNight. The judge's view as a sheet in the case file, filled from JudgesView: each good or bad mark with its line, and how many more it takes for a step on the ladder. The appointments that move it: AskForALetter, EveningClass, HelpOut, CourtClothes, WriteAStatement. In stage 2 the box comes from an unknown number, as the script says.

### Part 2: Your parts

1. **Doreen at the door** with a notebook. She has the visit tree from week 33. Whether she comes in is up to you.
2. **The box.** A cardboard box that isn't yours, in the middle of a room where deputies stop by. Don't let the player open it. It's better that way.
3. **The jacket** hangs on the inside of the door from the day you buy it. It's the first thing you see when you wake up.
4. **Who gets the key?** On the last night, one choice between two or three people. If you go inside, that's who waters.

### Test it

1. Two weeks on bail in a row. They have to feel like two different weeks.
2. Take the box in, with a visit planned the same evening: `fa.DeputyVisit`.
3. Read the judge's sheet on day 7. Do you agree with it?

**Done when:**

- [ ] A tester tells you about the boat without being asked
- [ ] The judge's sheet has no mark that needs explaining
- [ ] It passes [every feature's network check](README.md#every-features-network-check)

**Commit:** `feature: things happen during the week on bail`.

---

## Week E: Days in county

*Ideas #314 and #546.*

**Goal:** instead of a line and a fade, three to ten minutes in a place with its own small economy, where the money is soup.

Branch `mcp/county`. Leave this one for last. The rules for it (the routines, the soup, the events) aren't in the plugin yet, so Claude writes and tests those first.

### Part 1: Ask Claude

> Build week E of docs/guides/build-weeks/weeks-53-and-later.md, following section 4 of docs/design/after-the-arrest.md. First the rules in plain C++ with tests, no graphics: how many stops a stay has from its RealMinutes, one routine at each from DT_InsideRoutines, one event between them, soups as a small number that ends when you leave, and the two-for-one debt. Then the scenes. Lie low always skips and never costs anything. Nothing from section 7 ever happens here.

### Part 2: Your parts

1. **A day room** next to the cell in `L_Jail`: tables with fixed stools, a television nobody chose, a shelf for the cart.
2. **Push the cart:** one tray through each slot. It's your weighing hand again: don't spill.
3. **The phone line:** four minutes, real ones, and what you ask for happens at home.
4. **Coming home.** Somebody was placed in your unit. He's gone now. Mostly. Move three things, and leave one that isn't yours.

### Test it

1. The three stays, `fa.Sentence` with rungs 4, 5 and 6. They should take about three, six and ten minutes.
2. Borrow soup on day one, and see what Friday's like.
3. Lie low all the way. Nothing bad comes of it.

**Done when:**

- [ ] A tester remembers a name from inside
- [ ] The skip is never punished
- [ ] It passes [every feature's network check](README.md#every-features-network-check)

**Commit:** `feature: county jail is a place now`.

---

## What comes after stage 2

- **[The deputy test](../../roadmap.md#the-deputy-test-one-hour-as-a-cop):** one case at the Halcyon, played from the other side of the door. It reuses the street, the search and the case file from these pages. If stage 2 ran more than two months late, skip it.
- **Stage 3,** the playable slice. Its walkthroughs aren't written yet, and that's on purpose: by the time you're there, you'll have changed your mind about something. When you're a month away, say: *"Write the build weeks for stage 3, in the same shape as the ones for stage 2."*

---

[← Weeks 48 to 52](weeks-48-52.md) · [Build weeks](README.md)
