<!-- Made by Tools/bugs.py from the files in docs/bug-hunt/bugs/. Don't edit this page: add or change a bug file instead. -->

# Bug hunt

Every bug found in Felonious Activity so far: what went wrong, what was done about it, and what is still open.

[Home](../../README.md) · [Project status](../status.md) · [Roadmap](../roadmap.md) · [Patch notes](../patch-notes/README.md) · **Bug hunt** · [All docs](../README.md)

**[How each bug was fixed](fixes/README.md)** shows the code that was broken and the code that replaced it, in plain words.

| Part | What it is | Fixed | Still open |
| --- | --- | ---: | ---: |
| Browser prototype | The version the developer tests with on a phone or in a browser | 125 | 38 |
| Game rules | How plants, people, police and money behave. Most of these are for later versions, not playable yet | 130 | 43 |
| Saves | Keeping your game and opening it again | 47 | 6 |
| Art and sound | Models, pictures and sounds | 4 | 1 |
| Guides | The written guides and plans | 8 | 1 |
| Tools | The project's own scripts and checks | 61 | 5 |
| **All** | | **375** | **94** |

> [!NOTE]
> Nothing here was found by a player yet, because there is no build to play. These bugs were found by tests, by the bug checks and by the developer in the browser version. No fix has been tried in Unreal Engine.

## Still open

- **Browser prototype.** What Val says through the gap has no speaker's name over it. The page looks her name up among the regulars, and she isn't one. Read from the code, not seen on screen. *Found 24 December 2026.*
- **Browser prototype.** While a regular is thinking about a smaller bag you offered, Val doesn't count that bag as spoken for. The line under her tin can say you'd have more left than you will, and she can text when there's really under 7 g to spare. *Found 24 December 2026.*
- **Browser prototype.** With a caller at the door and a bag smaller than they asked for, the top line says "You have nothing to sell Lenny" while the bag is in your hand under a "Hand over" tag. Each tap only says "That's less than they asked for". The line should say the bag is too small. ([more](https://github.com/SubparSalad/feloniousactivity/pull/431)) *Found 24 December 2026.*
- **Game rules.** The sound plan says lightning flashes two to four seconds before its thunder. The PC game's sound rules hand out the thunder with no delay, so the game has no time to flash first. Version 5. *Found 24 December 2026.*
- **Game rules.** The Unreal economy component's `BagPriceUSD(price a gram, grams)` takes no share, so a phone screen built on it would show a half at $140 while the order asks $84. No screen uses it yet; the order's own price is right. Read from the code and not tried. *Found 24 December 2026.*
- **Browser prototype.** With two plants and the first pot in hand, a tap on the lower middle of the second plant opens the first pot's name stake where it should harvest. The stake should win only over its own pot. ([more](https://github.com/SubparSalad/FeloniousActivity/pull/468)) *Found 24 December 2026.*
- **Browser prototype.** While somebody at the door is haggling, a text from another customer can name the bud in the bag you are holding out, such as your jar's, instead of what you are selling now. The same goes for a text in the very minute the haggler leaves. Found by reading the code, not yet seen in play. *Found 24 December 2026.*
- **Browser prototype.** With several pots, the little moments for a first sprout, a broken night and male flowers don't say which pot they are about, and can play three at once. ([more](https://github.com/SubparSalad/FeloniousActivity/pull/464)) *Found 24 December 2026.*
- **Browser prototype.** When a regular makes their one final offer on a bag that's short, the price comes down by weight, but their line only talks about the price or the bud. Nothing tells you the bag was light. *Found 24 December 2026.*
- **Game rules.** In the PC game's settings rules, a window setting the screen doesn't offer is shown as something else: a frame limit of 144 reads as 60, and a render scale of 67% as 65%. The PC keeps running its own value. ([more](https://github.com/SubparSalad/FeloniousActivity/pull/456)) *Found 24 December 2026.*
- **Tools.** If somebody is weighing from a jar while its bud is in Val's tin, and the tin closes within the same game minute, the pan shrinks in the game but not in the replay of the session log. The replay later says its scale is empty. Money and bud stay right in the game. It takes a friend at the scale, or very quick hands. Read and run by the review, not fixed. *Found 24 December 2026.*
- **Tools.** The play-test robot and two scoring scripts work out the plant's height from the lamp's height and its gap. Once a plant grows into the lamp the gap reads 0, so their first move raises the lamp too little, and the next one puts it right. They should read the plant's own height. *Found 24 December 2026.*
- **Tools.** The playtest report counts a customer who is still thinking about your smaller bag as a text you haven't answered. It lasts until their reply, at most a few real seconds, and only the report is affected. *Found 24 December 2026.*
- **Tools.** A played sitting that bred plants can't be replayed truthfully. The session log records only the strain of a planted seed, so the replay grows an ordinary packet plant where the player grew a loose seed, which may have been male. *Found 24 December 2026.*
- **Browser prototype.** With the visitor counter on, a second tab that starts over after **Delete everything** in the first counts the opening again the same day. The counter is switched off today. *Found 24 December 2026.*
- **Browser prototype.** A ripe pot says "Wet when cut. Cut in the evening" from morning on, whatever the plant can stand. On a test run the pot read "Harvest" at 7:05 and "Harvest (late)" by 10:25, with the same advice under it both times, so waiting for evening as told costs the ripe window. The words go by the clock only (`cutWarning` in `Tools/prototype/web/drying.js`). ([more](https://github.com/SubparSalad/feloniousactivity/pull/431)) *Found 24 December 2026.*
- **Browser prototype.** On day 2 at 6 PM a fresh branch from Plumber appears in the basket with no text, no packet and no line of any kind, and the top line just says to hang your branches. The design has Plumber say they left it on the door handle, and the line is written (`Plumber_BranchLeft_01` in `Data/Story/DT_Barks.csv`), but nothing sends it. ([more](https://github.com/SubparSalad/feloniousactivity/pull/431)) *Found 24 December 2026.*
- **Browser prototype.** On the first day the plant food's "Pick up" tag lies over the stash jar, so a tap on the middle of the jar picks up the plant food instead. This happens while the top line says to carry the jar to the table. On a 360 by 640 screen the food takes 43% of the jar's touch area. ([more](https://github.com/SubparSalad/feloniousactivity/pull/431)) *Found 24 December 2026.*
- **Browser prototype.** On the smallest phone (320 by 568) with the largest text, holding the plant food brings up a bar so tall that the closet is squeezed away under the goal strip. The can and the pot can't be seen or touched until the food is put down. *Found 24 December 2026.*
- **Game rules.** In the full demo, which can't be played yet, an ordinary player who grows the quick strain twice and buys no upgrades can't pay day 14's rent in about one run of three. They have about $127 when $160 is due, a few grams left and too few customers to sell them to. It happened in 17 of 50 runs, and all 17 had lost the room by the morning of day 18. The slower strains do better, but a late start can cost them the rent too. In the browser game's rules an ordinary player paid both rents in 100 of 100 runs. The test of the whole demo now watches this, so it can't get much worse unnoticed. Where the money goes, over 500 runs: they start with $60 and sell 52 g for $489, which is Plumber's ounce for $273, the first harvest for $136 and 10 g of the second for $83. Out of that go Plumber's $150, $40 for the second seed, a drying line and jars, and $27 of electricity, which leaves $12 after both rents on average. A regular pays them $9.35 a gram where the browser game's pay $12.20, because there the price follows the harvest's score. The smallest repair measured: with Plumber owed $110, not $150, they pay both rents in 100 of 100, and so does a careful player with no upgrades. The good ending's bar would then have to rise from $140 to $180 to stay as hard. [Week two's balance](../balance/week-two.md#why-the-pc-demos-two-weeks-look-poorer) sets the two games side by side. ([more](https://github.com/SubparSalad/FeloniousActivity/pull/357)) *Found 24 December 2026.*
- **Browser prototype.** When the plant's rendered pictures haven't loaded, the plain drawing that stands in for them doesn't show the new leaf that grows among the buds after a first broken night, so the free warning can't be seen. *Found 24 December 2026.*
- **Browser prototype.** If the connection drops just as you first go to the table or the bed, the old flat drawing can stay there until you close the game and open it again, even after the connection is back. Lost pictures are asked for again, but the place's own code and stylesheet aren't. The game plays as normal. *Found 24 December 2026.*
- **Game rules.** In the game rules, when an order you said yes to disappears without a word, as in an arrest, the phone calls it off and its card shows what the bag costs now instead of the price you agreed. The order is already gone when the phone looks, and the card of an open order holds no price. Nobody can see it yet: arrests aren't playable. *Found 24 December 2026.*
- **Game rules.** The PC game's line picker never says a line with `{HarvestGrams}` in it, such as the narrator's line when a harvest is made: none of its facts fills that token, because the line writes its own "g" and no kind of value gives a bare weight with one decimal. Nobody meets it yet, since the PC game has no harvest screen and the line is in a later slice. *Found 24 December 2026.*
- **Browser prototype.** In a friends room, with a browser that won't keep runs, the clock runs on behind the pause card, so the card is drawn again each game minute. **Copy the save**'s "Copied" goes back to its old words, and where the clipboard failed, the box of text to copy by hand is wiped before it can be copied. *Found 24 December 2026.*
- **Game rules.** In the PC game's sound rules, opening the front door makes the hall louder over four seconds, so a door opened and shut quickly is barely heard. *Found 24 December 2026.*
- **Game rules.** The sticker for never letting a plant go thirsty is judged over all pots together: planting one pot clears another's thirst. No effect yet, since only the Sandbox has more pots and it gives no stickers. ([more](https://github.com/SubparSalad/FeloniousActivity/pull/464)) *Found 24 December 2026.*
- **Browser prototype.** With friends and two pots, leaves you cut and left can still be counted on a new plant, if a friend finishes the old one and sows the same pot while your page is closed. With several pots the page only knows a plant is gone when it sees the pot empty. ([more](https://github.com/SubparSalad/FeloniousActivity/pull/468)) *Found 24 December 2026.*
- **Game rules.** On a community server (Update 4, switched off today), three things go wrong if an admin or a fault moves the server's own clock a long way. Set back past the moment a crew left, after police had worked 100 hours: police work no hour for the next 100. Thrown 400 days ahead once while a crew comes back from a vacation: their next vacation is locked for over a year, because that date is never pulled back. Set back past a crew's leaving just before they log in: they don't count as having been away, so the days they missed are run in full, rent and all, and they can lose the room. All three were run by a second reader. A clock that only goes forward, as a healthy server's does, has none of them. *Found 24 December 2026.*
- **Game rules.** On a community server (Update 4, switched off today), police can come in person in the very second you log in, with none of the ten minutes you're meant to get. It takes a warrant that a judge signs during the hours the case file catches up on your way back: it counts as signed while you were on, so it isn't "waiting" for you, and if those same hours reach its serving time police are sent at once. A second reader tried every leaving hour and gap: 3 of 576 did it, such as leaving about seven in the morning and staying off about 46 real minutes. The fix would be to count a warrant signed during the catch-up as waiting. *Found 24 December 2026.*
- **Browser prototype.** Two crosses, or a cross and a shop strain, can be given names that differ only by a space, a hyphen, an apostrophe or an accent, such as "MauiWowie" beside "Maui Wowie", because the check for a name already taken only ignores capital letters. *Found 24 December 2026.*
- **Browser prototype.** In a Sandbox run with loose seeds, the morning card can say there are seeds in the buds of a pot whose seeded plant was already cut, cleared or pulled, because the news is only emptied when the player wakes. *Found 24 December 2026.*
- **Browser prototype.** Looking closely at the branch Plumber gave you says "Tight, frosty, smells loud. Huh. I made that." You didn't grow it. `Tools/prototype/core/BudTalk.cpp` knows the tray is a gift and still falls back to that line. ([more](https://github.com/SubparSalad/feloniousactivity/pull/431)) *Found 24 December 2026.*
- **Browser prototype.** A cross named with one long word runs off both sides of the name stake in the pot. *Found 24 December 2026.*
- **Browser prototype.** If the plant has grown past a lamp nobody moved, the drawn closet shows the lamp inside the plant until the rendered pictures have loaded. Found by reading the code (`drawLamp` in `web/plant.js`), not yet seen in play. *Found 24 December 2026.*
- **Browser prototype.** At the largest text size on a small phone, other words in the closet, such as "Lift", "Pick up" or "Look", can lie over the watering can or the plant food. A tap on that part goes to the words' own thing instead. Nothing is cut or lost, since the pot's "Harvest" words now sit under every thing. *Found 24 December 2026.*
- **Game rules.** A feminized Afghan Kush crossed back with a son of Maui Wowie and a regular Afghan Kush should count as family, because he is half Kush. The simulation takes the two for strangers, so the seeds grow about 7% too fast (0.152 a day against 0.142). A packet plant carries flat copies of its strain's numbers, with none of the strain's own pattern to recognise a relative by. Two plants of one bought strain are already put right when their seed is planted. Doing the same for a cross means measuring the second generation again, so it waits. The grower's cut sells only the regular Kush, so it can't happen there. *Found 24 December 2026.*
- **Browser prototype.** On a small phone, and with the largest text, the wide "Harvest" hint and its warning lie over part of the name stake's "Read", and at the largest text "Read" lies on the harvest words. There is no clear spot close enough for a hint that wide; wrapping the warning onto two lines would make one. *Found 24 December 2026.*
- **Browser prototype.** On a small phone (320 wide) with the largest text, the harvest hint's warning is wider than the room, so its last words ("Cut in the evening") are cut off at the right edge. It needs to wrap onto a second line. *Found 24 December 2026.*
- **Tools.** The friends hand-over test stops after a fixed stretch of real time, then fails with "too few host changes" if it didn't get far enough. On a slower or busier computer it fails with nothing wrong in the game: it did on main in a cloud container, while GitHub's machine passed the same code. *Found 24 December 2026.*
- **Saves.** The frozen save for the later systems (`Tests/Fixtures/LaterSystemsVersion1`) has every value it loads with written down beside it, so that two values that swap their save numbers in the reader and the writer alike are noticed. Four pairs of neighbours slip through, because the made-up state gave both the same value: in the arrest, what was paid and what is still to pay (both 60000); in the deputy's hour, blocks left and asks left (both 1); and for every regular, the day they were introduced and the day they are well again (both 0), and the grade of the last bag and of the sample (both the same). A swap inside one of those pairs would change nothing in the test. No such swap exists today. The frozen save itself must not be made again, so the fix is a second frozen save beside it, from a state where those neighbours differ (`MakeFrozenSave` and `MakeFrozenValues` in `Tests/SaveFixtureMaker.h`). Two smaller things from the same review: when a frozen save is first made, the list of values is also written if one of its sections failed to load (that run fails, so it shows); and the save check doesn't see a kind of section written with braces instead of an equals sign. *Found 24 December 2026.*
- **Game rules.** The PC game's settings rules trust the PC for window settings, so on a very first start Unreal's own defaults would win over the game's, unless the screen's code applies the game's defaults first. ([more](https://github.com/SubparSalad/FeloniousActivity/pull/456)) *Found 24 December 2026.*
- **Browser prototype.** With two lamps and an envelope on the shelf, part of the right-hand lamp's drag area opens the envelopes instead when that lamp hangs low. *Found 24 December 2026.*
- **Art and sound.** The sound plan gives the daytime music four to seven minutes of rest after each pass. The table's gaps are counted from the start of one pass to the start of the next, so the rest is about a minute shorter. Version 5. *Found 24 December 2026.*
- **Game rules.** After handing over a light bag and choosing "Charge what it weighs", which the customer called fair, the end of the day still says "You shorted a customer. They'll be back once, to tell you about it." `DayModel.cpp` counts any light bag as shorting, whatever was charged. ([more](https://github.com/SubparSalad/feloniousactivity/pull/431)) *Found 24 December 2026.*
- **Saves.** A saved run edited by hand can carry a cross name the naming box would refuse, and it is shown as it stands, to friends too. No markup gets through, only a refused or odd word. *Found 24 December 2026.*
- **Browser prototype.** The browser game now keeps the parts of a save it doesn't read and writes them back. One corner can still lose such a part. A new harvest goes into a tray named "Tray" and the next number, and the page doesn't look at what it is carrying when it picks that name. If a save holds buds under the key `Tray3` that the page's own list of trays doesn't name, the page's second harvest takes the same key (the jar a run starts with is already `Tray1`, and the first harvest is `Tray2`), the page's own tray wins, and the carried one is gone for good. No save written by any page so far is like that: a tray the list names is read, not carried. It would take a newer page that keeps a tray somewhere else, or a save changed by hand. The fix is to skip keys that are carried when a tray gets its name (`Game.cpp`, where a harvest is put in a tray). The same review named four moments the new test doesn't play: a run that ends in eviction and is started again, the sticker book of a save with carried parts, a save that is refused while such a run is on, and a run by the oldest rules. By reading the code all four are right. *Found 24 December 2026.*
- **Game rules.** The price card's "Best this lamp can grow" fell from $38 to $29 after the harvest dried too long by the lamp, and no line on the card says drying took anything. The best is worked out from the batch as it is now, drying losses included, and drying isn't one of the causes the card lists (`BudStory.cpp`). ([more](https://github.com/SubparSalad/feloniousactivity/pull/431)) *Found 24 December 2026.*
- **Browser prototype.** If you read Val's Saturday text and don't answer it, the mattress still lights in the evening, though the goal line says to answer her. Lying down loses her visit for the week. A regular's unanswered text keeps the mattress dark. Found by the check of the review fixes. *Found 24 December 2026.*
- **Browser prototype.** # Bags can change places when the game is closed and opened A bag that comes back from a refused haggle goes to the end of the list on screen. Closing the page and opening it again puts the bags back in number order, so two bags swap places. Nothing is lost and no money changes. The bud tests found it when run from a different seed. *Found 24 December 2026.*
- **Browser prototype.** On a slow connection, the Back button on the "Opening…" card spans the place where Settings then shows "Put everything back", so a tap on Back just as Settings arrives could reset the settings. *Found 24 December 2026.*
- **Browser prototype.** In a Sandbox run with loose seeds, a female that seeds herself after broken nights gets no line on the morning card and no pollen cue, unlike one that a male seeded. *Found 24 December 2026.*
- **Game rules.** A seed planted at dusk still stretches in its first night. Since [the one-night rule](bugs/a-seed-planted-at-dusk-is-starved-of-light.md) a new plant isn't judged starved of light in its first night, but the day's light on record still reads 0 in those hours, and the stretch for low light goes by that number. After twelve dark hours a seed's stretch stood at 0.47 at the end of its first day (0.81 before the fix). Nothing dies and the harvest weighs the same, so it's minor. Whether one night should stretch a seedling at all is the question to settle first. Found by the check of the fix, measured with the frozen rules of the 240-grow fingerprint, not with the demo's own row. ([more](https://github.com/SubparSalad/FeloniousActivity/pull/348)) *Found 24 December 2026.*
- **Browser prototype.** While a friend holds the scissors, a tap on the other ripe pot says somebody else has it and doesn't take that pot in hand, so its stake, close looks and lift wait until the friend is done. ([more](https://github.com/SubparSalad/FeloniousActivity/pull/468)) *Found 24 December 2026.*
- **Browser prototype.** When a regular goes back to a smaller bag, after a thin one they noticed or a bigger one they didn't get, their next text is an ordinary one. The lines written for it (`OrderStepDown`) aren't in the browser game's presets, and nothing says them. *Found 24 December 2026.*
- **Game rules.** A command that names a pot or lamp that doesn't exist, such as Pot10, is carried out on the first one instead of being refused. Only the session log or a hand-typed command could send one. ([more](https://github.com/SubparSalad/FeloniousActivity/pull/464)) *Found 24 December 2026.*
- **Browser prototype.** The sticker book can show an earlier generation and old parents for a cross when its parent cross was named between two copies of the same book, because the higher generation is only kept when the parents' text matches. *Found 24 December 2026.*
- **Game rules.** A customer who first turns up in demo version 2 says nothing at all after knocking and getting no answer. The other customers send a text about it, but none is written for this one, and the version 3 text for giving up is missing too. Tried with the selling code and the data tables. It can't be met before demo version 2. *Found 23 December 2026.*
- **Game rules.** Right after the light timer is changed, a photoperiod plant can start flowering without one unbroken night. Six dark hours, twelve lit and six dark count as a twelve-hour night, because the check joins the newest hour of the last day to the oldest one. On a steady timer it is right. Tried with the plant's own code in a small test. *Found 23 December 2026.*
- **Game rules.** In a game with friends, the same broken light can be ticketed once for each of you. After a stop, the reason you were stopped for can't stop you again for twelve hours, but that is remembered for the driver and not for the car. Let a friend take the wheel and the next patrol can write up the same light. A fault or old paperwork belongs to the car, so the car should remember those. Driving belongs to a later update and isn't in the game yet. *Found 23 December 2026.*
- **Game rules.** On version one's rules a ripe plant can still get a little stronger while it stands, because the care and light it gets after turning ripe keep counting toward its strength. One plant left a while after ripening, with no water or food, went from 15.2 to 15.9. The books say strength peaks at ripe and then fades. The grower's cut loses more to amber than this adds. *Found 23 December 2026.*
- **Game rules.** A story visit happens on one set day, yet both visit checks compare it with the person's routines on every day of the week. A new weekday errand could make them refuse a visit that only ever falls on a Sunday. ([more](https://github.com/SubparSalad/FeloniousActivity/pull/279)) *Found 23 December 2026.*
- **Saves.** A sealed bag on the shelf may hold any safety number, but an open order only loads with zero or more. A bag with a negative one, which takes a hand-edited save, would make the save unreadable once offered at the door. *Found 23 December 2026.*
- **Game rules.** At the laundromat, the seller never says "Over" about a week's page that added up when it was written, even after more cash goes through the till another way and the week no longer adds up. The seller talks as if the page were only close to the line, while the week waits for the investigator. Tried with the laundromat's own code in a small test. The laundromat belongs to stage 3 and isn't in the game yet. *Found 23 December 2026.*
- **Game rules.** The number of seeds a pollinated harvest gives is cut to a whole number with no upper limit. A damaged or edited save with an impossible weight of bud can make a number too big for its box, and then a PC, the browser game and the browser game for old phones each count a different number of seeds. Not reachable in normal play. Read from the code and not tried. *Found 23 December 2026.*
- **Saves.** While a player's own game is trying to join a friend's game, nothing it does is saved, and nothing says so. The save code refuses every write while Unreal calls the world a client, and Epic's own bug list (UE-274620, for 5.6) says Unreal already does that for a world whose join is still connecting. If the join then fails or is cancelled and the player carries on alone, what was written in those seconds is gone for good, while anything that saves its whole state again later catches up. In the proof a sale made during the join keeps its cash after a restart and has its bag back on the shelf. Shown on stand-in headers with the daily Unreal check's save harness, last on main of 23 December 2026. Not tried in Unreal, and whether 5.9 still answers "client" there needs a real build. Joining comes with stage 3, so nobody can meet it yet. *Found 23 December 2026.*
- **Browser prototype.** Who is in the room after a new run depends on what the page played before. A new run or an opened save keeps the friends who are in the room, unless it plays at another pace than the run before it: then the room starts empty. A page that was just opened plays by the PC's rules, and the browser game starts its runs at the phone's pace, so a friend who joined before the run started is gone on that page and still there on a page that had played before. Found by the same-game audit, and shown by its test. *Found 23 December 2026.*
- **Saves.** When police pull you over you get fifteen real seconds before the officer reaches your window. The save says that you're being stopped, but not how many of those seconds have gone, so loading during them could start the count again. The part that counts them isn't built yet, so it can still be made right the first time: either the save keeps the seconds left, or loading puts the officer at the window. Driving belongs to a later update and isn't in the game yet. *Found 23 December 2026.*
- **Browser prototype.** A line the game refuses can still change the game. Hold the watering can and press something that isn't allowed, such as filling a pot that is already full: the answer says no, but the pour has ended and the plant has its water, and the scale or the door you held is free. The page that explains the core says a refused line changes nothing. Alone that is how doing one thing lets go of another. With friends who all play the same list of lines, a list that leaves refused lines out drifts apart. Found by the same-game audit, and shown by its test. *Found 23 December 2026.*
- **Game rules.** Someone on your crew asks for a raise. Teach them two levels before you give it, so that they are still underpaid after the raise, and you can take it back without the charge that is meant to stop that trick. Tried with the crew's own code in a small test. This is the crew of Update 2, which isn't in the game yet. *Found 23 December 2026.*
- **Browser prototype.** A game saved in the middle of a pour, such as when the page is closed with the can still tipped, keeps the water but not the fact that the plant was watered. After loading, the first-watering nudge can come for a plant that has had its water, the day isn't marked as one with a watering, and the pot shows no drip until the next pour. The night's plant line came out the same in the one run where it was compared. The save adds a pour in progress to the saved plant (`GameSave.cpp`), but only `StopPouring` in `Game.cpp` sets `bWatered` and the day's mark. Found by the save measurement for the friends design. *Found 23 December 2026.*
- **Game rules.** The card under an order's text says how the order ended. For an order you said you'd bring, it always says that you opened your door and sent them home, also when you never went or called it off late. The phone only hears that the customer is gone, and there's no ending yet for "you never came". Bringing orders to people belongs to a later update and isn't in the game yet, so the ending can be added with it. *Found 23 December 2026.*
- **Saves.** If the half-finished file of another copy of the same run (`Run.fasave.next`, which only exists for a moment while the game saves) lands in the save folder, the game takes it for its own newest save, even beside a good save with a list of later changes that belongs to it. You would go back to the other copy's moment. The log says so, the list of changes is kept, and the save that was there becomes the backup. A sync program would have to catch the other PC in the middle of a save. [What the fix needs](../proposals/save-plan.md#the-open-bug-another-copys-half-finished-file) is in the save plan. *Found 23 December 2026.*
- **Game rules.** In the grower's cut rules, soaking wet buds put straight into a jar with the lid left off never mold, however wet they are, and dry at half the speed of the line. It never beats careful hanging, but it beats hanging every branch crowded together. The browser game's jar screen can do this. *Found 23 December 2026.*
- **Guides.** A friend who joins while a door stands open will see it swing open and hear it once more, as if somebody had just used it, and the front door's chain clanks. Joining a running game comes with stage 3, so nobody can meet it yet. The multiplayer plan now lists it with the way to fix it. Reasoned from how Unreal sends a door's state, not tried there. *Found 23 December 2026.*
- **Game rules.** A bank report and the lifestyle letters only count once a case is already open. So with a clean file, one deposit of any size, even $5,000,000, never starts one, while the same money paid in at $9,000 a day does. With a case open the two now weigh the same, at most. The developer decided on 23 December 2026 that it stays this way: the deposit goes on file and counts once police look at you for something else. So there is nothing left to fix here. This is the bank of the front businesses, which isn't in the game yet. *Found 23 December 2026.*
- **Game rules.** A worker paid through payroll for weeks is tied to you when they're arrested. Hand them one cent in cash just before, and the arrest says they were never on payroll, so the tie is gone. You still paid nearly all the payroll tax, but the case loses its link. Fixing it needs a second record of any payroll money, which is a rule for the developer to choose. This is the crew of Update 2, which isn't in the game yet. *Found 23 December 2026.*
- **Game rules.** When something harvests the plant at the very moment the pot says it is ripe, the rest of that hour's news still follows, so an empty pot can say it is thirsty or hungry once. From the next hour on it is quiet. Nothing in the demo harvests that way yet. *Found 23 December 2026.*
- **Game rules.** Somebody you promised to bring an order to, and never did, may not text the next day. A customer with an order still open is passed over when the game decides at midnight who writes that day, and a delivery stays open until an hour after they stopped expecting you. Somebody who expects you at ten in the evening and waits six hours is still waiting at midnight, so you lose the sale and a day of theirs too. Bringing orders to people belongs to a later update and isn't in the game yet. *Found 23 December 2026.*
- **Browser prototype.** On a quiet evening the mattress lights up to say there is nothing left to do today. If you close the page and open the game again, the light is out, although it's still the same quiet evening. It comes back later, once the room has been quiet for the same time again. The page doesn't keep in the save that it had already lit the mattress. *Found 23 December 2026.*
- **Game rules.** A lamp whose best distance is far below zero is accepted. The plant under it soon holds numbers no save can hold, and then the pot stops saving and says so. It takes a wrong number in a lamp's settings, so it can't happen in play. *Found 23 December 2026.*
- **Game rules.** A neighbor whose knock is behind someone else's starts waiting only when they reach your door. If you keep the first caller talking late at night, the neighbor can still be at your door after the time they go to sleep. ([more](https://github.com/SubparSalad/FeloniousActivity/pull/279)) *Found 23 December 2026.*
- **Game rules.** In long test runs, paying one early tax settlement could keep the money investigator from ever coming back for the next forty weeks, even with heavy unexplained spending. The cause is not found yet. The investigator is switched off until a later stage. *Found 23 December 2026.*
- **Game rules.** When a big watering washes the food out of the soil far enough to leave the plant hungry, the game never announces that it has gone hungry, because at the next hour it was hungry already. Only Unreal's plant listens for that news today. *Found 23 December 2026.*
- **Game rules.** When you ask a dollar more than a customer offers, "Hold your price" and "Meet in the middle" show the same amount, because the middle is always at least a dollar over the offer. Meeting in the middle then gets you your full price for sure, so holding is a choice nobody should pick. *Found 23 December 2026.*
- **Game rules.** A skill table gives experience for reading a grow guide (`Book_GrowGuide`), but nothing in any table offers that book, so the experience could never be earned. *Found 23 December 2026.*
- **Browser prototype.** With the game open in two tabs on a phone whose storage is full, one tab can drop the other tab's sitting from the list of sittings. Its log stays on the device, but the playtest page no longer shows it. *Found 23 December 2026.*
- **Game rules.** With the lamp's dial on fewer than 12 lit hours, the night a Rent Party starts flowering in is judged 12 hours after dark instead of when the lamp comes on. A look into the closet early in a 16-hour night is then called a broken night, although 12 whole dark hours follow it. It shows the leaf and costs nothing by itself, but it is half of what male flowers need. Every later night is judged right, and so is every night on 12 and 12. Counted over every hour to plant and to look: 6 of 120 looks on 8 lit hours, 1 of 91 on 10, none on 11 or 12. *Found 23 December 2026.*
- **Game rules.** Every traffic stop you get through teaches you some driving, also with nothing on you. Now that a new reason can stop you again the same night, an old car with everything broken earns that practice several times over, with only tickets to lose. Either an empty car should teach nothing, or a night should count once. Driving belongs to a later update and isn't in the game yet. *Found 23 December 2026.*
- **Game rules.** In the full demo and the full game, taking buds down just before they are dry, when they dried much faster than on a line, skips what the rush should cost: they come out as smooth as a gentle dry and keep more of their smell. The grower's cut preset is not affected, because it judges a rush however early the buds come down. *Found 23 December 2026.*
- **Game rules.** A customer can pay more at the door than what is left of their week's budget. The budget is only checked when they decide whether to text, so a price raised after that is still paid. It may be fine, but nobody has decided it. *Found 23 December 2026.*
- **Game rules.** Clean money can look unexplained. Take cash out of your bank and spend it where people see it, and the money meter counts it as cash you cannot explain, so it can put a lifestyle flag in your case file, and the money investigator can send a letter about it. The bank's own records should explain it. This is the bank of the front businesses, which isn't in the game you can play today. *Found 23 December 2026.*
- **Game rules.** A bail route that gives back exactly what was paid, in two parts, can be refused by one check and taken by the other. 0.3 and 1.3 percent given back as 1.6 is refused by the game, and 0.1 and 0.7 given back as 0.8 by the data check. ([more](https://github.com/SubparSalad/FeloniousActivity/pull/279)) *Found 23 December 2026.*
- **Game rules.** Break house arrest, get arrested again and make bail: nothing tells your places you're home, so the dates on a landlord's or bank's letters may keep waiting until the old last day of the house arrest, while you're free. Read from the code and not tried. The places of the later updates aren't in the game yet. *Found 23 December 2026.*

## Fixed on 25 December 2026 (1)

**Tools**

- [Links on the bug hunt pages went nowhere](fixes/checks-and-scripts.md#links-on-the-bug-hunt-pages-went-nowhere)

## Fixed on 24 December 2026 (104)

**Browser prototype**

- ["Look around, or bed" wasn't a sentence](fixes/browser-controls.md#look-around-or-bed-wasnt-a-sentence)
- [A caller sent away still slid with camera movement reduced](fixes/browser-controls.md#a-caller-sent-away-still-slid-with-camera-movement-reduced)
- [A caller you turned down left in the middle of their sentence](fixes/browser-controls.md#a-caller-you-turned-down-left-in-the-middle-of-their-sentence)
- [A click with no touch or key before it didn't bring the lit closet](fixes/browser-controls.md#a-click-with-no-touch-or-key-before-it-didnt-bring-the-lit-closet)
- [A customer who walked off left their bag on your mind](fixes/browser-runs.md#a-customer-who-walked-off-left-their-bag-on-your-mind)
- [A finished jar was taken for a half-poured one](fixes/browser-runs.md#a-finished-jar-was-taken-for-a-half-poured-one)
- [A friend was left on the title after the age question](fixes/browser-runs.md#a-friend-was-left-on-the-title-after-the-age-question)
- [A friend's second pot got the first pot's answer](fixes/browser-runs.md#a-friends-second-pot-got-the-first-pots-answer)
- [A goal hint named the wrong plant](fixes/browser-controls.md#a-goal-hint-named-the-wrong-plant)
- [A new plant could start half trimmed](fixes/browser-runs.md#a-new-plant-could-start-half-trimmed)
- [A new run was stuck behind the old run's seed shelf](fixes/browser-runs.md#a-new-run-was-stuck-behind-the-old-runs-seed-shelf)
- [A pot that was taken away stayed on the page](fixes/browser-runs.md#a-pot-that-was-taken-away-stayed-on-the-page)
- [A quick second press lit the old place's tab for a moment](fixes/browser-controls.md#a-quick-second-press-lit-the-old-places-tab-for-a-moment)
- [A second tab brought the deleted sticker book back](fixes/browser-runs.md#a-second-tab-brought-the-deleted-sticker-book-back)
- [A seed shelf that didn't download left a blank screen](fixes/browser-controls.md#a-seed-shelf-that-didnt-download-left-a-blank-screen)
- [A sleeping laptop emptied the friends room](fixes/browser-runs.md#a-sleeping-laptop-emptied-the-friends-room)
- [A text from Lenny read as a broken sentence](fixes/browser-controls.md#a-text-from-lenny-read-as-a-broken-sentence)
- [A wet jar's words crossed the lid's arrow](fixes/browser-controls.md#a-wet-jars-words-crossed-the-lids-arrow)
- [Bagging from a half-poured tray stopped the jar curing](fixes/browser-runs.md#bagging-from-a-half-poured-tray-stopped-the-jar-curing)
- [Captions covered the face of the person talking](fixes/browser-controls.md#captions-covered-the-face-of-the-person-talking)
- [Delete everything left your own run behind on the friends page](fixes/browser-runs.md#delete-everything-left-your-own-run-behind-on-the-friends-page)
- [Enter could put every setting back](fixes/browser-controls.md#enter-could-put-every-setting-back)
- [Five lines used a different apostrophe from the rest](fixes/browser-controls.md#five-lines-used-a-different-apostrophe-from-the-rest)
- [Following the line at the top lost the plant](fixes/browser-controls.md#following-the-line-at-the-top-lost-the-plant)
- [Friends couldn't deal with Val](fixes/browser-controls.md#friends-couldnt-deal-with-val)
- [Friends couldn't tip out a seed envelope](fixes/browser-controls.md#friends-couldnt-tip-out-a-seed-envelope)
- [Hints and messages lay on top of buttons](fixes/browser-controls.md#hints-and-messages-lay-on-top-of-buttons)
- [Kai said they were fired, not laid off](fixes/browser-controls.md#kai-said-they-were-fired-not-laid-off)
- [Lenny sounded British for one text](fixes/browser-controls.md#lenny-sounded-british-for-one-text)
- [Meeting in the middle cost nothing when they were a dollar apart](fixes/browser-controls.md#meeting-in-the-middle-cost-nothing-when-they-were-a-dollar-apart)
- [Nadia wrote numbers two ways](fixes/browser-controls.md#nadia-wrote-numbers-two-ways)
- [One player's cut threw everybody onto the seed shelf](fixes/browser-controls.md#one-players-cut-threw-everybody-onto-the-seed-shelf)
- [One soaked pot made every pot look soaked](fixes/browser-runs.md#one-soaked-pot-made-every-pot-look-soaked)
- [Seeds that could never sprout turned dark](fixes/browser-controls.md#seeds-that-could-never-sprout-turned-dark)
- [Some lists had a comma the others didn't](fixes/browser-controls.md#some-lists-had-a-comma-the-others-didnt)
- [Step through a run said "The Plumber"](fixes/browser-controls.md#step-through-a-run-said-the-plumber)
- [Tapping a tall plant's buds did nothing](fixes/browser-controls.md#tapping-a-tall-plants-buds-did-nothing)
- [Tapping the watering can started cutting the plant](fixes/browser-controls.md#tapping-the-watering-can-started-cutting-the-plant)
- [The counter missed the day after Delete everything](fixes/browser-runs.md#the-counter-missed-the-day-after-delete-everything)
- [The credits ran off the side of the screen](fixes/browser-controls.md#the-credits-ran-off-the-side-of-the-screen)
- [The curing jars had two names](fixes/browser-controls.md#the-curing-jars-had-two-names)
- [The door number and the jar labels used the phone's own fonts](fixes/browser-controls.md#the-door-number-and-the-jar-labels-used-the-phones-own-fonts)
- [The drying line hid a new harvest](fixes/browser-controls.md#the-drying-line-hid-a-new-harvest)
- [The game sent you to bed while Val was on her way](fixes/browser-runs.md#the-game-sent-you-to-bed-while-val-was-on-her-way)
- [The grow lamp could be pushed down inside the plant](fixes/browser-controls.md#the-grow-lamp-could-be-pushed-down-inside-the-plant)
- [The lamp timer glowed in the dark closet](fixes/browser-controls.md#the-lamp-timer-glowed-in-the-dark-closet)
- [The lamp timer said "1 hours of light"](fixes/browser-controls.md#the-lamp-timer-said-1-hours-of-light)
- [The Money card didn't rise on the rent's evening](fixes/browser-controls.md#the-money-card-didnt-rise-on-the-rents-evening)
- [The page could not tell which seed fits which pot](fixes/browser-runs.md#the-page-could-not-tell-which-seed-fits-which-pot)
- [The phone lost the keyboard](fixes/browser-controls.md#the-phone-lost-the-keyboard)
- [The plant food bottle glowed in the dark closet](fixes/browser-controls.md#the-plant-food-bottle-glowed-in-the-dark-closet)
- [The pot said "Dry by morning" two hours too early](fixes/browser-runs.md#the-pot-said-dry-by-morning-two-hours-too-early)
- [The power cable showed through the closet door as it faded](fixes/browser-controls.md#the-power-cable-showed-through-the-closet-door-as-it-faded)
- [The ripe top bud drew as balls floating above the plant](fixes/browser-controls.md#the-ripe-top-bud-drew-as-balls-floating-above-the-plant)
- [The stand-in plant drawing showed no male flowers](fixes/browser-controls.md#the-stand-in-plant-drawing-showed-no-male-flowers)
- [The timer's Set button covered the lamp tag](fixes/browser-controls.md#the-timers-set-button-covered-the-lamp-tag)
- [Three turned-down presses made a sound and said nothing](fixes/browser-controls.md#three-turned-down-presses-made-a-sound-and-said-nothing)
- [Your friends run went old once somebody else hosted](fixes/browser-runs.md#your-friends-run-went-old-once-somebody-else-hosted)
- Pressing the phone's Back button in the browser game left the game, even with only the phone or a menu open. Nothing listened for Back, only for a keyboard's Escape key. Back now closes what is open, one page at a time, and leaves only when there is nothing left to close.

**Game rules**

- [A crash just after joining could put rent off for weeks](fixes/money.md#a-crash-just-after-joining-could-put-rent-off-for-weeks)
- [A dead plant hushed the words about the seeds](fixes/growing.md#a-dead-plant-hushed-the-words-about-the-seeds)
- [A greyed out resolution could be changed](fixes/people-and-words.md#a-greyed-out-resolution-could-be-changed)
- [A long server crash could turn a waiting search into a full one](fixes/police.md#a-long-server-crash-could-turn-a-waiting-search-into-a-full-one)
- [A moved bill could still count as late](fixes/money.md#a-moved-bill-could-still-count-as-late)
- [A piece of music, once started, played over everything](fixes/police.md#a-piece-of-music-once-started-played-over-everything)
- [A price one dollar too high lost every sale to the biggest buyer](fixes/money.md#a-price-one-dollar-too-high-lost-every-sale-to-the-biggest-buyer)
- [A save right after hanging put the branches back in the basket](fixes/growing.md#a-save-right-after-hanging-put-the-branches-back-in-the-basket)
- [A search signed late in the police week never came](fixes/police.md#a-search-signed-late-in-the-police-week-never-came)
- [A second seed made the first plant's old trouble news again](fixes/growing.md#a-second-seed-made-the-first-plants-old-trouble-news-again)
- [A seed planted at dusk was starved of light on its first night](fixes/growing.md#a-seed-planted-at-dusk-was-starved-of-light-on-its-first-night)
- [A third press called off a confirmed seal](fixes/people-and-words.md#a-third-press-called-off-a-confirmed-seal)
- [After a power cut, the room would have stayed silent](fixes/police.md#after-a-power-cut-the-room-would-have-stayed-silent)
- [An empty pot spoke as if nothing was planted](fixes/growing.md#an-empty-pot-spoke-as-if-nothing-was-planted)
- [Captions would have shrunk when their own size setting arrived](fixes/people-and-words.md#captions-would-have-shrunk-when-their-own-size-setting-arrived)
- [Coming back every hour stopped police and businesses](fixes/police.md#coming-back-every-hour-stopped-police-and-businesses)
- [Defaults wiped settings the screen did not show](fixes/people-and-words.md#defaults-wiped-settings-the-screen-did-not-show)
- [Hanging one branch dried the whole harvest](fixes/growing.md#hanging-one-branch-dried-the-whole-harvest)
- [Logging out restarted the police-free minutes](fixes/police.md#logging-out-restarted-the-police-free-minutes)
- [Looking in without selling kept every regular](fixes/money.md#looking-in-without-selling-kept-every-regular)
- [The good ending asked for more money than anybody could have](fixes/money.md#the-good-ending-asked-for-more-money-than-anybody-could-have)
- [The phone's card forgot the price you agreed on](fixes/money.md#the-phones-card-forgot-the-price-you-agreed-on)
- [The score faded out slowly while you had to hide](fixes/police.md#the-score-faded-out-slowly-while-you-had-to-hide)
- [The settings screen couldn't learn the real window after a restart](fixes/people-and-words.md#the-settings-screen-couldnt-learn-the-real-window-after-a-restart)
- [The window arrows skipped "Keep these settings?"](fixes/people-and-words.md#the-window-arrows-skipped-keep-these-settings)
- [Time away used up the police-free minutes before an arrest](fixes/police.md#time-away-used-up-the-police-free-minutes-before-an-arrest)
- [Visiting once a day stopped the rent](fixes/money.md#visiting-once-a-day-stopped-the-rent)
- [You could be evicted while you were away](fixes/money.md#you-could-be-evicted-while-you-were-away)

**Saves**

- [A later game's lamps were opened as cheap ones and saved over](fixes/saves-lost.md#a-later-games-lamps-were-opened-as-cheap-ones-and-saved-over)
- [A newer plant in a second pot read as a broken save](fixes/saves-damaged.md#a-newer-plant-in-a-second-pot-read-as-a-broken-save)
- [An older copy would forget a cross's family](fixes/saves-lost.md#an-older-copy-would-forget-a-crosss-family)
- [Seeds in a second pot's buds weren't marked in the save](fixes/saves-lost.md#seeds-in-a-second-pots-buds-werent-marked-in-the-save)
- [Taking a pot away lost its plant at the next reload](fixes/saves-lost.md#taking-a-pot-away-lost-its-plant-at-the-next-reload)

**Tools**

- [A made-up plant problem passed the dialogue check on the wrong channel](fixes/checks-and-scripts.md#a-made-up-plant-problem-passed-the-dialogue-check-on-the-wrong-channel)
- [A speed test passed with the customers missing from the save](fixes/checks-and-scripts.md#a-speed-test-passed-with-the-customers-missing-from-the-save)
- [An emptied planning table passed every check](fixes/checks-and-scripts.md#an-emptied-planning-table-passed-every-check)
- [Nothing tested that the size check weighs a picture GitHub never downloaded](fixes/checks-and-scripts.md#nothing-tested-that-the-size-check-weighs-a-picture-github-never-downloaded)
- [Packaging without a home folder didn't say what to set](fixes/checks-and-scripts.md#packaging-without-a-home-folder-didnt-say-what-to-set)
- [The browser check was cut off after passing](fixes/checks-and-scripts.md#the-browser-check-was-cut-off-after-passing)
- [The check allowed a custody release the game refuses](fixes/checks-and-scripts.md#the-check-allowed-a-custody-release-the-game-refuses)
- [The long game kept its own parking and door talk times](fixes/balance-tools.md#the-long-game-kept-its-own-parking-and-door-talk-times)
- [The packaging and test scripts didn't start through a link](fixes/checks-and-scripts.md#the-packaging-and-test-scripts-didnt-start-through-a-link)
- [The score saw text sizes that weren't there](fixes/checks-and-scripts.md#the-score-saw-text-sizes-that-werent-there)
- [The score's robot never dried its harvest](fixes/checks-and-scripts.md#the-scores-robot-never-dried-its-harvest)
- [The size check refused a page that showed its title before its pictures arrived](fixes/checks-and-scripts.md#the-size-check-refused-a-page-that-showed-its-title-before-its-pictures-arrived)

## Fixed on 23 December 2026 (189)

**Browser prototype**

- ["Make rent" with the rent already made](fixes/browser-runs.md#make-rent-with-the-rent-already-made)
- ["Not enough bud" for a bag on the table](fixes/browser-runs.md#not-enough-bud-for-a-bag-on-the-table)
- [A bag of the wrong size was handed over without a word](fixes/browser-runs.md#a-bag-of-the-wrong-size-was-handed-over-without-a-word)
- [A continued run always opened at the closet](fixes/browser-runs.md#a-continued-run-always-opened-at-the-closet)
- [A dead plant was called growing](fixes/browser-controls.md#a-dead-plant-was-called-growing)
- [A full device hid the run it was still holding](fixes/browser-runs.md#a-full-device-hid-the-run-it-was-still-holding)
- [A green tick for shutting out a customer](fixes/browser-runs.md#a-green-tick-for-shutting-out-a-customer)
- [A new price reached the customer already at the door](fixes/browser-runs.md#a-new-price-reached-the-customer-already-at-the-door)
- [A new text counted as read before you saw it](fixes/browser-runs.md#a-new-text-counted-as-read-before-you-saw-it)
- [A pour started with a key kept going after you left the pot](fixes/browser-controls.md#a-pour-started-with-a-key-kept-going-after-you-left-the-pot)
- [A second tab undid your settings](fixes/browser-controls.md#a-second-tab-undid-your-settings)
- [A session log's label could hold any characters](fixes/browser-runs.md#a-session-logs-label-could-hold-any-characters)
- [A thought covered the question](fixes/browser-runs.md#a-thought-covered-the-question)
- [Enter on the end-of-day card quit instead of waking you up](fixes/browser-controls.md#enter-on-the-end-of-day-card-quit-instead-of-waking-you-up)
- [Full storage lost progress while the page said your run was saved](fixes/browser-runs.md#full-storage-lost-progress-while-the-page-said-your-run-was-saved)
- [Holding a key down counted as many presses](fixes/browser-controls.md#holding-a-key-down-counted-as-many-presses)
- [Large text pushed Texts and Price under "Put the phone down"](fixes/browser-controls.md#large-text-pushed-texts-and-price-under-put-the-phone-down)
- [Large text pushed the scale's buttons off the screen](fixes/browser-controls.md#large-text-pushed-the-scales-buttons-off-the-screen)
- [Lenny wished you a good evening at noon](fixes/browser-runs.md#lenny-wished-you-a-good-evening-at-noon)
- [One damaged value left the page on Starting for good](fixes/browser-runs.md#one-damaged-value-left-the-page-on-starting-for-good)
- [Putting the phone away cut the sound dead](fixes/browser-controls.md#putting-the-phone-away-cut-the-sound-dead)
- [Tab reached the room behind the pause screen](fixes/browser-controls.md#tab-reached-the-room-behind-the-pause-screen)
- [The bag sealed itself while you were away](fixes/browser-controls.md#the-bag-sealed-itself-while-you-were-away)
- [The Decline button ran off the side of the order card](fixes/browser-controls.md#the-decline-button-ran-off-the-side-of-the-order-card)
- [The last sale's money popped up again](fixes/browser-runs.md#the-last-sales-money-popped-up-again)
- [The night went by behind the pause card](fixes/browser-controls.md#the-night-went-by-behind-the-pause-card)
- [The phone let you promise bud you didn't have](fixes/browser-runs.md#the-phone-let-you-promise-bud-you-didnt-have)
- [The pot said to hold when you had to press](fixes/browser-controls.md#the-pot-said-to-hold-when-you-had-to-press)
- [The shut closet turned see-through for a moment](fixes/browser-controls.md#the-shut-closet-turned-see-through-for-a-moment)
- [The strip asked for a bag you couldn't make](fixes/browser-runs.md#the-strip-asked-for-a-bag-you-couldnt-make)
- [The strip pointed at an empty scale with a customer waiting](fixes/browser-controls.md#the-strip-pointed-at-an-empty-scale-with-a-customer-waiting)
- [The summary promised a harvest from a plant that had died](fixes/browser-runs.md#the-summary-promised-a-harvest-from-a-plant-that-had-died)
- [The trays' names lay on top of the buds](fixes/browser-controls.md#the-trays-names-lay-on-top-of-the-buds)
- [The trimming screen drew buds that weren't there](fixes/browser-runs.md#the-trimming-screen-drew-buds-that-werent-there)
- [The words on things were not buttons](fixes/browser-controls.md#the-words-on-things-were-not-buttons)
- [When the seeds ran out, nothing said so](fixes/browser-runs.md#when-the-seeds-ran-out-nothing-said-so)
- With the game open and the phone's clock set back, the browser game stopped saving as you played: it saved at most once a second by that clock, so nothing more was kept until the clock caught up, a night passed or the page was put away. A page closed by the phone before then lost what was done.
- The closet looked wide open before it had been opened: the door covered only the right side. Now it is shut, with the lamp showing under it, and tapping anywhere on the door opens it.
- A tray with nothing left on it stayed as a tab at the scale. Now it drops out of the row.
- Where a browser couldn't keep the run, the end of the day still showed "Save and quit" and said nothing. On a full device the other screens also blamed the browser. Now the end of the day says so, with the right reason, and its button says "Quit to title".
- With a keyboard, Enter pressed straight after Tab had moved to a thing in another place was lost while the room turned. Now the room is there at once and Enter works.
- The pulsing ring round the chip that says what to do next made a slow phone paint the whole room again for every frame, so just waiting kept its processor busy almost half of every second. The ring is now drawn on a layer of its own that fades as one piece.
- While a customer haggled over a bag bigger than they asked for, with a right-sized one still on the table, a text for that bigger size showed no "not enough bud" warning, though the sale would leave nothing to fill it. Now the bag on offer doesn't count, and neither does the order it is being haggled over.
- With a bag or the can in your hand, the bar for it lay over the bottom of the room, and on a small phone the phone, the bags and the mattress couldn't be touched until you put it down. Now the bar has its own room under the drawing, and with large text on a narrow phone it keeps to the name and the button. Only the price card of a haggle still lies over the room.
- A lamp hung high could sit under the goal strip on a small phone, where it could no longer be dragged down. Now its light is a handle too.
- On a phone held upright, the count on the right-most pile of bags was half off the edge. Now the piles stand a little further left.
- In a browser that keeps nothing, an update of the page while you were on the title screen lost the run. Now the page takes its copy along.
- With one run open in two tabs, each kept its own copy and the last one closed won, without a word. Now the tab that started or continued the run last owns it, and the other stops, says so and offers to take it back.
- Closing the page while naming your product lost what you had typed, and closing it while trimming lost the cuts you had made. Both are still there when you come back to the job.

**Game rules**

- ["Nothing went wrong" above a lost customer](fixes/people-and-words.md#nothing-went-wrong-above-a-lost-customer)
- [A bag the scale read as right was marked light](fixes/growing.md#a-bag-the-scale-read-as-right-was-marked-light)
- [A deputy sent even those meant to stay back to the stairs](fixes/police.md#a-deputy-sent-even-those-meant-to-stay-back-to-the-stairs)
- [A door path with no real length gave a nonsense walk time](fixes/people-and-words.md#a-door-path-with-no-real-length-gave-a-nonsense-walk-time)
- [A giant deposit could wrap the bank balance below zero](fixes/money.md#a-giant-deposit-could-wrap-the-bank-balance-below-zero)
- [A harvest would have come off wet with nowhere to dry it](fixes/growing.md#a-harvest-would-have-come-off-wet-with-nowhere-to-dry-it)
- [A knock on the wall that came with no heat](fixes/people-and-words.md#a-knock-on-the-wall-that-came-with-no-heat)
- [A lamp swapped during a long skip wasn't noticed](fixes/growing.md#a-lamp-swapped-during-a-long-skip-wasnt-noticed)
- [A lamp switching every six hours made a plant flower](fixes/growing.md#a-lamp-switching-every-six-hours-made-a-plant-flower)
- [A manager who never worked still did the whole job](fixes/money.md#a-manager-who-never-worked-still-did-the-whole-job)
- [A missed delivery could wait forever](fixes/people-and-words.md#a-missed-delivery-could-wait-forever)
- [A missing homecoming was taken to be the first event](fixes/police.md#a-missing-homecoming-was-taken-to-be-the-first-event)
- [A pinch on the scale counted buds the jar no longer had](fixes/growing.md#a-pinch-on-the-scale-counted-buds-the-jar-no-longer-had)
- [A raise given and taken back beat giving no raise at all](fixes/money.md#a-raise-given-and-taken-back-beat-giving-no-raise-at-all)
- [A regular took every moldy free sample you handed over](fixes/people-and-words.md#a-regular-took-every-moldy-free-sample-you-handed-over)
- [A regular who almost never orders texted every day](fixes/people-and-words.md#a-regular-who-almost-never-orders-texted-every-day)
- [A ripe plant with no buds could be cut for an empty batch](fixes/growing.md#a-ripe-plant-with-no-buds-could-be-cut-for-an-empty-batch)
- [A sentence with no end could cost you your place](fixes/police.md#a-sentence-with-no-end-could-cost-you-your-place)
- [A visitor on the way gave up at the first knock](fixes/people-and-words.md#a-visitor-on-the-way-gave-up-at-the-first-knock)
- [A wrong table row could have turned street cash clean](fixes/money.md#a-wrong-table-row-could-have-turned-street-cash-clean)
- [An arrest with nothing to charge wiped your case file](fixes/police.md#an-arrest-with-nothing-to-charge-wiped-your-case-file)
- [An empty pot went on growing after the harvest](fixes/growing.md#an-empty-pot-went-on-growing-after-the-harvest)
- [An inspection could be ordered with heat switched off](fixes/police.md#an-inspection-could-be-ordered-with-heat-switched-off)
- [An overripe plant was promised for tomorrow](fixes/growing.md#an-overripe-plant-was-promised-for-tomorrow)
- [Changing the wake-up hour gave a save two mornings, or none](fixes/police.md#changing-the-wake-up-hour-gave-a-save-two-mornings-or-none)
- [Cutting a wage to one cent made firing cost five cents](fixes/money.md#cutting-a-wage-to-one-cent-made-firing-cost-five-cents)
- [Every guest's computer grew a plant of its own](fixes/growing.md#every-guests-computer-grew-a-plant-of-its-own)
- [Feeding a huge amount broke the pot's save](fixes/growing.md#feeding-a-huge-amount-broke-the-pots-save)
- [Guests ran their own drying tray and money](fixes/growing.md#guests-ran-their-own-drying-tray-and-money)
- [Heat picked up after midnight was on no day's summary](fixes/police.md#heat-picked-up-after-midnight-was-on-no-days-summary)
- [Heat sagged after months of the same smell](fixes/police.md#heat-sagged-after-months-of-the-same-smell)
- [Lenny asked for a loyalty discount on the first visit](fixes/people-and-words.md#lenny-asked-for-a-loyalty-discount-on-the-first-visit)
- [Lenny said "as always" the first time he bought](fixes/people-and-words.md#lenny-said-as-always-the-first-time-he-bought)
- [Lenny's years on the buses didn't add up](fixes/people-and-words.md#lennys-years-on-the-buses-didnt-add-up)
- [Money spent after an arrest went unnoticed for the rest of the day](fixes/money.md#money-spent-after-an-arrest-went-unnoticed-for-the-rest-of-the-day)
- [Moving product during a traffic stop hid it](fixes/police.md#moving-product-during-a-traffic-stop-hid-it)
- [Nadia blamed all weak bud on the day it was cut](fixes/people-and-words.md#nadia-blamed-all-weak-bud-on-the-day-it-was-cut)
- [News from the pot arrived before the plant's new look](fixes/growing.md#news-from-the-pot-arrived-before-the-plants-new-look)
- [One bag could be paid for by two customers](fixes/growing.md#one-bag-could-be-paid-for-by-two-customers)
- [One empty traffic stop made a car safe for twelve hours](fixes/police.md#one-empty-traffic-stop-made-a-car-safe-for-twelve-hours)
- [One plant could fill two drying trays](fixes/growing.md#one-plant-could-fill-two-drying-trays)
- [One player's arrest sent away the other player's customer](fixes/police.md#one-players-arrest-sent-away-the-other-players-customer)
- [Opening the door twice could have sent the game round in circles](fixes/people-and-words.md#opening-the-door-twice-could-have-sent-the-game-round-in-circles)
- [Padded takings hid spending from the money investigator](fixes/money.md#padded-takings-hid-spending-from-the-money-investigator)
- [Paying wages a few cents at a time cost no tax](fixes/money.md#paying-wages-a-few-cents-at-a-time-cost-no-tax)
- [Police could search an empty home before the search was due](fixes/police.md#police-could-search-an-empty-home-before-the-search-was-due)
- [Regulars could still change their minds after you were evicted](fixes/people-and-words.md#regulars-could-still-change-their-minds-after-you-were-evicted)
- [Settling one tax letter wiped an earlier finding too](fixes/money.md#settling-one-tax-letter-wiped-an-earlier-finding-too)
- [Signing a deal and breaking it cancelled every rival move](fixes/money.md#signing-a-deal-and-breaking-it-cancelled-every-rival-move)
- [Some seeds had a smell from neither parent](fixes/growing.md#some-seeds-had-a-smell-from-neither-parent)
- [The bus stop's description got the checkpoint backwards](fixes/people-and-words.md#the-bus-stops-description-got-the-checkpoint-backwards)
- [The day-length choices left out the full demo's own day](fixes/people-and-words.md#the-day-length-choices-left-out-the-full-demos-own-day)
- [The highest heat level could be one the game never showed](fixes/police.md#the-highest-heat-level-could-be-one-the-game-never-showed)
- [The hourly heat report missed changes of level](fixes/police.md#the-hourly-heat-report-missed-changes-of-level)
- [The jeweler's scale was held to one decimal place](fixes/growing.md#the-jewelers-scale-was-held-to-one-decimal-place)
- [The midweek deal would have shown the wrong day](fixes/people-and-words.md#the-midweek-deal-would-have-shown-the-wrong-day)
- [The money investigator got three sums wrong](fixes/money.md#the-money-investigator-got-three-sums-wrong)
- [The most even seeds scored worst for being even](fixes/growing.md#the-most-even-seeds-scored-worst-for-being-even)
- [The neighbor's follow-up visits came hours late](fixes/people-and-words.md#the-neighbors-follow-up-visits-came-hours-late)
- [The police could knock before the inspection notice went up](fixes/police.md#the-police-could-knock-before-the-inspection-notice-went-up)
- [The police flyer came a day before the inspection notice](fixes/police.md#the-police-flyer-came-a-day-before-the-inspection-notice)
- [The scale showed buds that had already left the jar](fixes/growing.md#the-scale-showed-buds-that-had-already-left-the-jar)
- [The stash jar held buds too wet to sell](fixes/growing.md#the-stash-jar-held-buds-too-wet-to-sell)
- [The visit check forgot midnight and the note under the door](fixes/people-and-words.md#the-visit-check-forgot-midnight-and-the-note-under-the-door)
- [The words about ripeness and moldy bags were wrong](fixes/growing.md#the-words-about-ripeness-and-moldy-bags-were-wrong)
- [Three lab texts disagreed with their own numbers](fixes/people-and-words.md#three-lab-texts-disagreed-with-their-own-numbers)
- [Two huge piles of cash counted as no cash at all](fixes/money.md#two-huge-piles-of-cash-counted-as-no-cash-at-all)
- [Two loopholes let extra street money through the laundromat](fixes/money.md#two-loopholes-let-extra-street-money-through-the-laundromat)
- [Two of Plumber's lines shared one name](fixes/people-and-words.md#two-of-plumbers-lines-shared-one-name)
- [Two small burns could hide that a plant went thirsty](fixes/growing.md#two-small-burns-could-hide-that-a-plant-went-thirsty)
- [Wren was said to knock later than the game ever lets her](fixes/people-and-words.md#wren-was-said-to-knock-later-than-the-game-ever-lets-her)
- [You could pay to answer a case that had already gone cold](fixes/money.md#you-could-pay-to-answer-a-case-that-had-already-gone-cold)
- The front businesses and the rival crew each use one row of dice for what the world does and for what you do, so a free action of yours moves the world's next roll. Load a save, fold one sheet at the laundromat, and who comes in on Monday, what breaks or the news changed in 12 of 40 saves. Load the save from the morning a rival crew plans a move, spread a story first, and the move was never planned in 46 of 51. The selling rules promise that a reload can't re-roll anything, and these two don't keep it. The fix is a second saved row of dice in each, which changes the save, so it needs its own job. Neither is in the game yet.
- Nobody was thrown out of a place while they were locked up: a notice waited until you've been home two weeks (eight for a place on a loan). Every booking started that wait again, even a single night in the cells. In a two-year run with the real tables, a player who paid for a rented place once and was booked every 13 days was never thrown out and owed $136,375 that nobody collected; one who was never booked lost a place on a loan after 92 days, and kept it for the whole two years with a booking every 55 days. Now a lock-up stops the count instead: only days you're home count, so you come back with the days you had left, never fewer than one. These are the places of the later updates, which aren't in the game yet.
- Someone on your crew counts as paid on paper, with a real job, by how their last payment was made. Pay a week's $1,240 as $1,239.99 in cash and one cent through payroll, and they are on payroll for one cent of tax instead of $99.20: they talk no more than somebody with a real job, though nearly all of it came in an envelope. The rule that rounds payroll tax up closed paying in tiny pieces, not this. A fix has to remember how the whole week was paid, which is one more thing in the save, so it is left for its own job. This is the crew of Update 2, which isn't in the game yet.
- Putting street money into the bank was noticed, but not by how much: one deposit of $13,200, one of $270,000 and one of $5,000,000 each left the same small bank report, so once police had a case open, a single giant deposit weighed far less than the same money paid in bit by bit. Now the bank's reports grow with the money, however a day's deposits are cut up, up to the same ceiling as deposits split to stay under the reporting line. A big deposit still opens no case by itself, so with nothing else on file it stays the quieter way: splitting is the trap. This is the bank of the front businesses, which isn't in the game yet.

**Saves**

- [A bag with a made-up grade stopped the cash and orders loading](fixes/saves-damaged.md#a-bag-with-a-made-up-grade-stopped-the-cash-and-orders-loading)
- [A customer at the door would have vanished when you loaded](fixes/saves-lost.md#a-customer-at-the-door-would-have-vanished-when-you-loaded)
- [A giant lamp number made the saved plant impossible to load](fixes/saves-damaged.md#a-giant-lamp-number-made-the-saved-plant-impossible-to-load)
- [A harvest made as the level started could be wiped away](fixes/saves-lost.md#a-harvest-made-as-the-level-started-could-be-wiped-away)
- [A new run after an eviction could bring the old run back](fixes/saves-lost.md#a-new-run-after-an-eviction-could-bring-the-old-run-back)
- [A pot that had stopped saving still offered its harvest](fixes/saves-damaged.md#a-pot-that-had-stopped-saving-still-offered-its-harvest)
- [A raised lamp dropped back to 80 cm after loading](fixes/saves-lost.md#a-raised-lamp-dropped-back-to-80-cm-after-loading)
- [A rent day set far off made the cash and orders impossible to load](fixes/saves-damaged.md#a-rent-day-set-far-off-made-the-cash-and-orders-impossible-to-load)
- [A run started after the game opened got no Continue button](fixes/saves-lost.md#a-run-started-after-the-game-opened-got-no-continue-button)
- [A save copy pasted back over the folder loaded a third moment](fixes/saves-damaged.md#a-save-copy-pasted-back-over-the-folder-loaded-a-third-moment)
- [A save edited by hand could lose everything you did after loading it](fixes/saves-damaged.md#a-save-edited-by-hand-could-lose-everything-you-did-after-loading-it)
- [A stand-in plant could be harvested for a second crop](fixes/saves-lost.md#a-stand-in-plant-could-be-harvested-for-a-second-crop)
- [A test bag or a far-off minute made a save that would not load](fixes/saves-damaged.md#a-test-bag-or-a-far-off-minute-made-a-save-that-would-not-load)
- [A tray with a save problem took a harvest and lost it](fixes/saves-lost.md#a-tray-with-a-save-problem-took-a-harvest-and-lost-it)
- [A trust level set for testing was forgotten after loading](fixes/saves-lost.md#a-trust-level-set-for-testing-was-forgotten-after-loading)
- [After a delete went wrong, the new run couldn't be read back](fixes/saves-lost.md#after-a-delete-went-wrong-the-new-run-couldnt-be-read-back)
- [An edited save could cut bud with no strength number](fixes/saves-damaged.md#an-edited-save-could-cut-bud-with-no-strength-number)
- [An edited save could leave a pot that would not save again](fixes/saves-damaged.md#an-edited-save-could-leave-a-pot-that-would-not-save-again)
- [Changes from another copy of the save could be mixed into yours](fixes/saves-damaged.md#changes-from-another-copy-of-the-save-could-be-mixed-into-yours)
- [Continue would have been offered with nothing to continue](fixes/saves-lost.md#continue-would-have-been-offered-with-nothing-to-continue)
- [Heat that started on day 5 thought it was the first morning](fixes/saves-lost.md#heat-that-started-on-day-5-thought-it-was-the-first-morning)
- [The game saved numbers too big for it to load again](fixes/saves-damaged.md#the-game-saved-numbers-too-big-for-it-to-load-again)
- [The phone forgot its texts when you loaded](fixes/saves-lost.md#the-phone-forgot-its-texts-when-you-loaded)

**Art and sound**

- [Doreen's podcast played while Doreen was out](fixes/guides-and-art.md#doreens-podcast-played-while-doreen-was-out)
- [The clock touched the closet door's frame](fixes/guides-and-art.md#the-clock-touched-the-closet-doors-frame)

**Guides**

- [A friend would not have seen the curtains open](fixes/guides-and-art.md#a-friend-would-not-have-seen-the-curtains-open)
- [A friend's end-of-day card would have shown the day before](fixes/guides-and-art.md#a-friends-end-of-day-card-would-have-shown-the-day-before)
- [A friend's lamp could have slid up as the game started](fixes/guides-and-art.md#a-friends-lamp-could-have-slid-up-as-the-game-started)
- [The guide expected a new plant model to reset its own materials](fixes/guides-and-art.md#the-guide-expected-a-new-plant-model-to-reset-its-own-materials)
- [The guide's plant leaves would have vanished from one side](fixes/guides-and-art.md#the-guides-plant-leaves-would-have-vanished-from-one-side)
- [The list of data tables had fallen behind the tables](fixes/guides-and-art.md#the-list-of-data-tables-had-fallen-behind-the-tables)

**Tools**

- [A bondsman could take more than the whole bail off](fixes/checks-and-scripts.md#a-bondsman-could-take-more-than-the-whole-bail-off)
- [A build for others could come from code that was never pushed](fixes/checks-and-scripts.md#a-build-for-others-could-come-from-code-that-was-never-pushed)
- [A damaged table could stop other checks with a Python error](fixes/checks-and-scripts.md#a-damaged-table-could-stop-other-checks-with-a-python-error)
- [A folder where a table belongs stopped the data check with a Python error](fixes/checks-and-scripts.md#a-folder-where-a-table-belongs-stopped-the-data-check-with-a-python-error)
- [A patch note line with no empty line above it went missing](fixes/checks-and-scripts.md#a-patch-note-line-with-no-empty-line-above-it-went-missing)
- [A percent sign in a folder name broke the app launcher](fixes/checks-and-scripts.md#a-percent-sign-in-a-folder-name-broke-the-app-launcher)
- [A row called none slipped past the data check](fixes/checks-and-scripts.md#a-row-called-none-slipped-past-the-data-check)
- [A skipped tool test was counted as passed](fixes/checks-and-scripts.md#a-skipped-tool-test-was-counted-as-passed)
- [A spreadsheet cut cells in two and the check blamed a comma](fixes/checks-and-scripts.md#a-spreadsheet-cut-cells-in-two-and-the-check-blamed-a-comma)
- [A test took a correct refusal for a bug](fixes/checks-and-scripts.md#a-test-took-a-correct-refusal-for-a-bug)
- [Bail hours could run backwards and pass the data check](fixes/checks-and-scripts.md#bail-hours-could-run-backwards-and-pass-the-data-check)
- [Closing the terminal could leave a build folder behind](fixes/balance-tools.md#closing-the-terminal-could-leave-a-build-folder-behind)
- [Ctrl-C didn't stop the balance sweep or the long game](fixes/balance-tools.md#ctrl-c-didnt-stop-the-balance-sweep-or-the-long-game)
- [Ctrl-C left the compilers running](fixes/balance-tools.md#ctrl-c-left-the-compilers-running)
- [Gathering a release could empty or double the changelog](fixes/checks-and-scripts.md#gathering-a-release-could-empty-or-double-the-changelog)
- [Killing the tool tests left their helper programs running](fixes/checks-and-scripts.md#killing-the-tool-tests-left-their-helper-programs-running)
- [One stray comma could cut the list of made art short](fixes/checks-and-scripts.md#one-stray-comma-could-cut-the-list-of-made-art-short)
- [Renaming a row broke a later check without saying which row](fixes/checks-and-scripts.md#renaming-a-row-broke-a-later-check-without-saying-which-row)
- [Scripts ended in an error dump instead of saying what was wrong](fixes/checks-and-scripts.md#scripts-ended-in-an-error-dump-instead-of-saying-what-was-wrong)
- [Swapped plant stages or grades would have passed every check](fixes/checks-and-scripts.md#swapped-plant-stages-or-grades-would-have-passed-every-check)
- [The browser game built without its sounds and hardly said so](fixes/checks-and-scripts.md#the-browser-game-built-without-its-sounds-and-hardly-said-so)
- [The browser game's check could hang after everything passed](fixes/checks-and-scripts.md#the-browser-games-check-could-hang-after-everything-passed)
- [The changelog check vouched for what it never compared](fixes/checks-and-scripts.md#the-changelog-check-vouched-for-what-it-never-compared)
- [The data check and the game disagreed about half a minute](fixes/checks-and-scripts.md#the-data-check-and-the-game-disagreed-about-half-a-minute)
- [The data check refused reasons that fit on the screen](fixes/checks-and-scripts.md#the-data-check-refused-reasons-that-fit-on-the-screen)
- [The example report named a log that was deleted as the script ended](fixes/balance-tools.md#the-example-report-named-a-log-that-was-deleted-as-the-script-ended)
- [The long game said it had written a page that wasn't there](fixes/balance-tools.md#the-long-game-said-it-had-written-a-page-that-wasnt-there)
- [The long game showed the bank too much pay](fixes/balance-tools.md#the-long-game-showed-the-bank-too-much-pay)
- [The repository check passed without checking anything](fixes/checks-and-scripts.md#the-repository-check-passed-without-checking-anything)
- [The save tests in the editor never read the journal](fixes/checks-and-scripts.md#the-save-tests-in-the-editor-never-read-the-journal)
- [Two logs could share a walk page, and one replaced the other](fixes/balance-tools.md#two-logs-could-share-a-walk-page-and-one-replaced-the-other)
- [Unreal scripts started through a link lost their settings](fixes/checks-and-scripts.md#unreal-scripts-started-through-a-link-lost-their-settings)
- [Without Chrome the size check counted main.js twice](fixes/checks-and-scripts.md#without-chrome-the-size-check-counted-mainjs-twice)

## Fixed on 22 December 2026 (75)

**Browser prototype**

- [A click could get lost and a double tap could accept an order](fixes/browser-controls.md#a-click-could-get-lost-and-a-double-tap-could-accept-an-order)
- [A fifth kind of bag was hidden and couldn't be picked up](fixes/browser-controls.md#a-fifth-kind-of-bag-was-hidden-and-couldnt-be-picked-up)
- [A run saved in the middle of a haggle would not open](fixes/browser-runs.md#a-run-saved-in-the-middle-of-a-haggle-would-not-open)
- [A sideways drift stopped whatever you were holding](fixes/browser-controls.md#a-sideways-drift-stopped-whatever-you-were-holding)
- [A tap picked up the bag next to the one you touched](fixes/browser-controls.md#a-tap-picked-up-the-bag-next-to-the-one-you-touched)
- [Copy the save copied nothing, yet said Copied](fixes/browser-runs.md#copy-the-save-copied-nothing-yet-said-copied)
- [One full watering was called drowning](fixes/browser-runs.md#one-full-watering-was-called-drowning)
- [Scrolling with a thumb could move a slider](fixes/browser-controls.md#scrolling-with-a-thumb-could-move-a-slider)
- [Tapping the lamp dropped it onto the plant](fixes/browser-controls.md#tapping-the-lamp-dropped-it-onto-the-plant)
- [The bed didn't warn you about somebody at your door](fixes/browser-runs.md#the-bed-didnt-warn-you-about-somebody-at-your-door)
- [The button "Try other numbers" didn't say what it was](fixes/browser-runs.md#the-button-try-other-numbers-didnt-say-what-it-was)
- [The end-of-day buttons covered part of the page](fixes/browser-controls.md#the-end-of-day-buttons-covered-part-of-the-page)
- [The page promised your run was saved, and an iPhone forgot it](fixes/browser-runs.md#the-page-promised-your-run-was-saved-and-an-iphone-forgot-it)
- [The playtest page called a sick plant fine and an open door shut](fixes/browser-runs.md#the-playtest-page-called-a-sick-plant-fine-and-an-open-door-shut)
- [The scale wouldn't open while there were still buds](fixes/browser-controls.md#the-scale-wouldnt-open-while-there-were-still-buds)
- [The scrollbars came out light on a computer](fixes/browser-controls.md#the-scrollbars-came-out-light-on-a-computer)
- [The sound was lost when you left the page on an iPhone](fixes/browser-controls.md#the-sound-was-lost-when-you-left-the-page-on-an-iphone)

**Game rules**

- [A fix moved the strain pick and made the first rent depend on it](fixes/growing.md#a-fix-moved-the-strain-pick-and-made-the-first-rent-depend-on-it)
- [A knock at 10 p.m. sharp could count as an evening visit](fixes/police.md#a-knock-at-10-pm-sharp-could-count-as-an-evening-visit)
- [A late court bill could take the rent money out of the jar](fixes/money.md#a-late-court-bill-could-take-the-rent-money-out-of-the-jar)
- [An arrest scared off a regular who had already left you](fixes/police.md#an-arrest-scared-off-a-regular-who-had-already-left-you)
- [An ending could depend on a door you never opened](fixes/people-and-words.md#an-ending-could-depend-on-a-door-you-never-opened)
- [Billie came to your old street after you had moved](fixes/people-and-words.md#billie-came-to-your-old-street-after-you-had-moved)
- [Heat and the case file rolled the same dice as the selling](fixes/police.md#heat-and-the-case-file-rolled-the-same-dice-as-the-selling)
- [Losing a place made police forget they had searched it](fixes/police.md#losing-a-place-made-police-forget-they-had-searched-it)
- [Opening a jar over and over dried fresh buds at once](fixes/growing.md#opening-a-jar-over-and-over-dried-fresh-buds-at-once)
- [Phone tips could come a day late, or not be true](fixes/people-and-words.md#phone-tips-could-come-a-day-late-or-not-be-true)
- [Pollen made a plant's buds swell by half on the spot](fixes/growing.md#pollen-made-a-plants-buds-swell-by-half-on-the-spot)
- [Regulars could leave for good, and reloading held off a rival](fixes/people-and-words.md#regulars-could-leave-for-good-and-reloading-held-off-a-rival)
- [Selling buds still wet paid far better than drying them](fixes/growing.md#selling-buds-still-wet-paid-far-better-than-drying-them)
- [The arrest story had nothing to say to some players](fixes/police.md#the-arrest-story-had-nothing-to-say-to-some-players)
- [The arrest story told you things that had not happened](fixes/police.md#the-arrest-story-told-you-things-that-had-not-happened)
- [The crew had one excuse each, and a one-seat van gave lifts](fixes/money.md#the-crew-had-one-excuse-each-and-a-one-seat-van-gave-lifts)
- [The police search left out how new the hiding place was](fixes/police.md#the-police-search-left-out-how-new-the-hiding-place-was)
- [The radio news could give away a secret call to the police](fixes/people-and-words.md#the-radio-news-could-give-away-a-secret-call-to-the-police)
- [The rent reminder was skipped when rent was due on day 2](fixes/people-and-words.md#the-rent-reminder-was-skipped-when-rent-was-due-on-day-2)
- [The rules took an opened door for one nobody answered](fixes/people-and-words.md#the-rules-took-an-opened-door-for-one-nobody-answered)
- [The strain pick came too late, and some scenes were mistimed](fixes/growing.md#the-strain-pick-came-too-late-and-some-scenes-were-mistimed)

**Saves**

- [A bag you had sold could come back after a damaged save](fixes/saves-damaged.md#a-bag-you-had-sold-could-come-back-after-a-damaged-save)
- [A damaged save could hold a traffic stop with no reason](fixes/saves-damaged.md#a-damaged-save-could-hold-a-traffic-stop-with-no-reason)
- [A damaged save could make the rival crew play years in one go](fixes/saves-damaged.md#a-damaged-save-could-make-the-rival-crew-play-years-in-one-go)
- [A damaged save said one change was lost, even when it was a hundred](fixes/saves-damaged.md#a-damaged-save-said-one-change-was-lost-even-when-it-was-a-hundred)
- [A damaged save with wild money loaded once and never again](fixes/saves-damaged.md#a-damaged-save-with-wild-money-loaded-once-and-never-again)
- [A full disk stopped the saving without telling you](fixes/saves-lost.md#a-full-disk-stopped-the-saving-without-telling-you)
- [A full week at a front could make a save that wouldn't load](fixes/saves-damaged.md#a-full-week-at-a-front-could-make-a-save-that-wouldnt-load)
- [A garbled save could load as a brand new cash jar or an empty pot](fixes/saves-damaged.md#a-garbled-save-could-load-as-a-brand-new-cash-jar-or-an-empty-pot)
- [A night that couldn't be saved would have locked you in](fixes/saves-lost.md#a-night-that-couldnt-be-saved-would-have-locked-you-in)
- [A once-only warning could come again after loading](fixes/saves-lost.md#a-once-only-warning-could-come-again-after-loading)
- [A save that couldn't be opened was treated as no save](fixes/saves-lost.md#a-save-that-couldnt-be-opened-was-treated-as-no-save)
- [A save with more Nerve than there can be loaded as good](fixes/saves-damaged.md#a-save-with-more-nerve-than-there-can-be-loaded-as-good)
- [A saved plant could vanish when the lamp started before the pot](fixes/saves-lost.md#a-saved-plant-could-vanish-when-the-lamp-started-before-the-pot)
- [An older game could write over a newer game's damaged save](fixes/saves-damaged.md#an-older-game-could-write-over-a-newer-games-damaged-save)
- [An update could break an older save's cars and traffic stops](fixes/saves-lost.md#an-update-could-break-an-older-saves-cars-and-traffic-stops)
- [Deleting the save could leave a damaged one behind](fixes/saves-lost.md#deleting-the-save-could-leave-a-damaged-one-behind)
- [Impossibly big numbers in a damaged save loaded as good](fixes/saves-damaged.md#impossibly-big-numbers-in-a-damaged-save-loaded-as-good)
- [Version one's save picked up zeros for pre-rolls](fixes/saves-lost.md#version-ones-save-picked-up-zeros-for-pre-rolls)

**Art and sound**

- [Small leaves would have barely shown burnt tips](fixes/guides-and-art.md#small-leaves-would-have-barely-shown-burnt-tips)
- [The peephole and lock would not have swung with the door](fixes/guides-and-art.md#the-peephole-and-lock-would-not-have-swung-with-the-door)

**Guides**

- [The build weeks skipped steps and disagreed with other pages](fixes/guides-and-art.md#the-build-weeks-skipped-steps-and-disagreed-with-other-pages)
- [The motion guide's hand-over would have gone on forever](fixes/guides-and-art.md#the-motion-guides-hand-over-would-have-gone-on-forever)

**Tools**

- [A damaged playtest log could freeze the report](fixes/balance-tools.md#a-damaged-playtest-log-could-freeze-the-report)
- [A mistyped option was read as letters to look up](fixes/checks-and-scripts.md#a-mistyped-option-was-read-as-letters-to-look-up)
- [A regular who stopped texting was logged as an unnamed event](fixes/balance-tools.md#a-regular-who-stopped-texting-was-logged-as-an-unnamed-event)
- [Advice about a made-up plant problem passed the dialogue check](fixes/checks-and-scripts.md#advice-about-a-made-up-plant-problem-passed-the-dialogue-check)
- [Learned recipes stopped the sweep and the replay from building](fixes/balance-tools.md#learned-recipes-stopped-the-sweep-and-the-replay-from-building)
- [Neighbors talking stopped every delivery on foot](fixes/balance-tools.md#neighbors-talking-stopped-every-delivery-on-foot)
- [Players in the long game couldn't deliver without a car](fixes/balance-tools.md#players-in-the-long-game-couldnt-deliver-without-a-car)
- [Saving the closet's air stopped two scripts from building](fixes/balance-tools.md#saving-the-closets-air-stopped-two-scripts-from-building)
- [The after-arrest tests would not build with Clang](fixes/checks-and-scripts.md#the-after-arrest-tests-would-not-build-with-clang)
- [The balance page compared 40 games with 16](fixes/balance-tools.md#the-balance-page-compared-40-games-with-16)
- [The data check passed tables the game would refuse](fixes/checks-and-scripts.md#the-data-check-passed-tables-the-game-would-refuse)
- [The long game stopped building when two branches were joined](fixes/balance-tools.md#the-long-game-stopped-building-when-two-branches-were-joined)
- [The repository check let secrets and binary files slip through](fixes/checks-and-scripts.md#the-repository-check-let-secrets-and-binary-files-slip-through)
- [The story check would have rejected two finished letters](fixes/checks-and-scripts.md#the-story-check-would-have-rejected-two-finished-letters)
- [Unreal tests could pass on old code or half a run](fixes/checks-and-scripts.md#unreal-tests-could-pass-on-old-code-or-half-a-run)

## Fixed on 21 December 2026 (6)

**Game rules**

- [A light bag could be sold as a full one](fixes/growing.md#a-light-bag-could-be-sold-as-a-full-one)
- [A regular who got no answer at the door left without a word](fixes/people-and-words.md#a-regular-who-got-no-answer-at-the-door-left-without-a-word)
- [One impossible number could ruin the plant and its save](fixes/growing.md#one-impossible-number-could-ruin-the-plant-and-its-save)
- [Plumber's debt reminder could say "1 days"](fixes/people-and-words.md#plumbers-debt-reminder-could-say-1-days)
- [When a regular texted depended on how often the clock ticked](fixes/people-and-words.md#when-a-regular-texted-depended-on-how-often-the-clock-ticked)

**Saves**

- [A second window or copy of the game could write over the save](fixes/saves-lost.md#a-second-window-or-copy-of-the-game-could-write-over-the-save)

---

*A script makes this page from one small file for each bug, once a week. [How to add a bug](how-to.md).*
