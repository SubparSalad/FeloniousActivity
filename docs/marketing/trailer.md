# Trailer script and shot list

*Written on 22 December 2026. Nothing here has been filmed, because nothing is playable in Unreal yet.*

**The short version.** One idea, three cuts, each made when the build can show it. All three are filmed through the player's own eyes, in the real game, with its real screens. Every line spoken or shown is already in the game's dialogue tables.

| Cut | Length | Filmed from | Where it goes | Earliest |
| --- | --- | --- | --- | --- |
| **A. First look** | 30 s | Demo version 1, gray boxes | Developer places and your own channels. Not Steam. | After build week 22 |
| **B. The knock** | 50 s | Demo version 2, after the room's art pass | The first Steam page, and the demo | When version 2 is done |
| **C. Every sale leaves evidence** | 60 s | Stage 3, plus stage 2's arrest scenes | The Early Access page and Next Fest | End of stage 3 |

The dates are in the [calendar](calendar.md). This replaces the trailer beats that used to be in the [store page draft](steam-store-page.md#trailer-beats).

## The idea

**You never leave the room.** There are no swooping cameras and no shots the player couldn't see. The viewer stands where the player stands, so when somebody knocks, they knock on the viewer's door. It's also the cheapest way to film, and Steam wants a page's first trailer to be mostly gameplay ([Valve](https://partner.steamgames.com/doc/store/trailer)).

Six rules for every cut:

1. **Open on a picture that moves, never on black.** Valve warns that a viewer may give you less than 10 seconds, and many watch without sound. So the first frame is a door jumping in its frame, not a knock you have to hear.
2. **It works muted.** The game's own captions stay on, and the trailer adds few words of its own.
3. **Each shot shows one thing.** Steam also builds a short silent clip from the first trailer, so shots have to make sense alone.
4. **No music while you hide.** After the knock the score hits once and stops. The thirty seconds are breathing, a lamp chain and a fist on the door.
5. **The case leads, the product follows.** This is the game's difference, and it's also the safest thing to show ([video rules](../research/age-ratings-and-stores.md#videos-streams-and-ads)).
6. **Only what's in the build.** If a shot's feature got cut or changed, the shot goes too.

## Cut A: First look

For people who like watching games get made. It says "gray boxes on purpose" in the first five seconds, so nobody judges the art.

![Storyboard of cut A, fourteen frames](storyboard/cut-a.png)

<!-- BEGIN GENERATED: cut-A -->
| Time | Length | Shot | Picture | On screen | Sound |
| --- | --- | --- | --- | --- | --- |
| 0:00.0 | 1.4 s | Knock | The front door rattling with Lenny's own knock | *[Knock knock. Knock.]* | `SW_Knock_Lenny_01`, `SW_FrontDoor_Rattle_01`, (`SW_Amb_Hallway_Loop`) |
| 0:01.4 | 3.0 s | Handover | A bag going out and cash coming in through a gap ten centimeters wide | "Pass it through the chain? Like a drive-through." | `SW_DoorChain_Clank`, `SW_CashTake_01` |
| 0:04.4 | 2.0 s | Title | The logo on black | **Early prototype. Gray boxes on purpose.** | (`SW_Music_Neighbor4C_Loop`) |
| 0:06.4 | 2.4 s | FirstLight | The first frame of the game: waking up facing a closet with light coming out of it | **One room.** | (`SW_Amb_LampHum_Loop`) |
| 0:08.8 | 2.4 s | Note | Reading the landlord's note on the fridge | "RENT IS $160 CASH EVERY SUNDAY." | `SW_ClosetCreak_Short` |
| 0:11.2 | 1.6 s | JarEmpty | The cash jar on its shelf with $60 in the bottom | **You have $60.** | `SW_CashCount_01` |
| 0:12.8 | 3.6 s | Grow | The plant going from sprout to ripe: four or five stages, cut on the same spot | **Grow it.** | `SW_SproutCrack`, (`SW_Amb_LampHum_Loop`) |
| 0:16.4 | 1.4 s | Pour | Water going into the pot and the soil turning dark |  | `SW_PourWater_Start` |
| 0:17.8 | 1.6 s | Trim | Scissors taking a bud off the branch and dropping it in the tray |  | `SW_Snip_01` |
| 0:19.4 | 3.2 s | Scale | The scale's close-up: 3.3, a pinch, 3.4, a crumb, 3.5, and the beep | **Weigh it by hand.** | `SW_Scale_Tap_01`, `SW_Scale_Beep` |
| 0:22.6 | 1.6 s | Name | Typing a name for the product | **Name it.** |  |
| 0:24.2 | 1.8 s | Order | The phone buzzes on the table and Lenny's order text comes up | "An eighth of the Kevin please" | `SW_PhoneBuzz_01` |
| 0:26.0 | 1.6 s | JarFull | Money landing in the jar, and the pile inside going up a step | **Make rent.** | `SW_CashCount_02` |
| 0:27.6 | 2.4 s | EndCard | The logo, then the tagline | **Suspected of everything. Convicted of nothing.** | `SW_FrontDoor_Close` |
<!-- END GENERATED: cut-A -->

## Cut B: The knock

The one that matters most. It starts at the worst moment, goes back two weeks, shows how you got there one small mark at a time, and ends by naming the reason.

![Storyboard of cut B, twenty-six frames](storyboard/cut-b.png)

<!-- BEGIN GENERATED: cut-B -->
| Time | Length | Shot | Picture | On screen | Sound |
| --- | --- | --- | --- | --- | --- |
| 0:00.0 | 1.8 s | PoliceKnock | Bags on the table, and past them the front door jumping in its frame | *[Three hard knocks]* | `SW_Knock_Generic_01`, `SW_FrontDoor_Rattle_01`, `SW_Score_KnockSting` |
| 0:01.8 | 3.2 s | Deputy | A deputy in the hallway, hand still up from knocking | "Corvale County Sheriff's Office. Can you open the door, please?" | `SW_Spot_PoliceRadio_01`, (`SW_Amb_Hallway_Loop`) |
| 0:05.0 | 1.6 s | TurnAround | The turn from the peephole: the whole room, everything in it lit and in plain sight | **You have thirty seconds.** | (`SW_Amb_LampHum_Loop`) |
| 0:06.6 | 0.9 s | LampOff | The grow lamp going out |  | `SW_LampChain_Notch_01` |
| 0:07.5 | 0.9 s | ClosetShut | The closet door swinging shut on a dark closet |  | `SW_ClosetCreak_Short` |
| 0:08.4 | 1.2 s | ClearTable | Hands taking the bags off the table two at a time. Cut before they go anywhere |  | `SW_BagSeal_02` |
| 0:09.6 | 1.4 s | Pounding | The door shaking without stopping and the chain swinging | *[Pounding on the door]* | `SW_Knock_Generic_02`, `SW_FrontDoor_Rattle_02` |
| 0:11.0 | 2.0 s | Title | The logo on black |  |  |
| 0:13.0 | 1.5 s | FirstLight | The first frame of the game: waking up facing a closet with light coming out of it | **Two weeks earlier.** | (`SW_Music_Neighbor4C_Loop`) |
| 0:14.5 | 2.5 s | Grow | The plant going from sprout to ripe: four or five stages, cut on the same spot |  | `SW_SproutCrack` |
| 0:17.0 | 1.0 s | Pour | Water going into the pot and the soil turning dark |  | `SW_PourWater_Start` |
| 0:18.0 | 1.0 s | Trim | Scissors taking a bud off the branch and dropping it in the tray |  | `SW_Snip_02` |
| 0:19.0 | 2.2 s | Scale | The scale's close-up: 3.3, a pinch, 3.4, a crumb, 3.5, and the beep |  | `SW_Scale_Tap_02`, `SW_Scale_Beep` |
| 0:21.2 | 1.5 s | Name | Typing a name for the product |  |  |
| 0:22.7 | 1.6 s | Order | The phone buzzes on the table and Lenny's order text comes up | "An eighth of the Kevin please" | `SW_PhoneBuzz_02` |
| 0:24.3 | 2.4 s | Handover | A bag going out and cash coming in through a gap ten centimeters wide | "Pass it through the chain? Like a drive-through." | `SW_DoorChain_Clank`, `SW_CashTake_02` |
| 0:26.7 | 1.7 s | JarFull | Money landing in the jar, and the pile inside going up a step | **Every sale leaves evidence.** | `SW_CashCount_03`, (`SW_Score_TenseLow_Loop`) |
| 0:28.4 | 2.2 s | Nadia | Nadia at the chain with her sleeve over her nose | "I could smell your door from the stairwell." |  |
| 0:30.6 | 1.4 s | Doreen | Doreen in her doorway across the hall, writing something down |  | (`SW_Score_TensePulse_Loop`) |
| 0:32.0 | 1.8 s | PowerBill | The landlord's text about the electric meter | "ARE YOU RUNNING A TANNING SALON." | `SW_PhoneBuzz_03` |
| 0:33.8 | 1.9 s | Mitch | A new customer in a brand new work jacket, asking | "How much do you move, like weekly?" |  |
| 0:35.7 | 2.2 s | Patrol | A patrol car slowing down four floors below, its lights on the ceiling | *[A car slows down outside]* | `SW_Spot_PatrolPass_01` |
| 0:37.9 | 2.8 s | OpenUp | The door opening onto its chain, and the deputy filling the gap | "Evening. We had a call about an odor on this floor." | `SW_FrontDoor_Open`, `SW_DoorChain_Clank` |
| 0:40.7 | 0.8 s | Black | Black. One sound |  | `SW_FrontDoor_Close` |
| 0:41.5 | 4.7 s | Caught | The caught ending's card, naming the reason | "What gave you away, biggest first: The smell. You got used to it. The hallway never did." | `SW_Score_Ending_Caught` |
| 0:46.2 | 3.8 s | EndCard | The logo, then the tagline | **Suspected of everything. Convicted of nothing.** |  |
<!-- END GENERATED: cut-B -->

- **"Two weeks earlier"** fits the full demo's 14 days. If the save you film from is a different length, change the words to match.
- **The visitors after "Every sale leaves evidence"** each bring one kind of evidence: smell, a neighbor, power, a customer who asks too much, a patrol.
- **The bags leave the table and the shot ends there.** Never show where they go (content rule 10).

## Cut C: Every sale leaves evidence

Cut B with a second half. The door opens, and instead of ending, the game goes on.

![Storyboard of cut C, thirty-one frames](storyboard/cut-c.png)

<!-- BEGIN GENERATED: cut-C -->
| Time | Length | Shot | Picture | On screen | Sound |
| --- | --- | --- | --- | --- | --- |
| 0:00.0 | 1.8 s | PoliceKnock | Bags on the table, and past them the front door jumping in its frame | *[Three hard knocks]* | `SW_Knock_Generic_01`, `SW_FrontDoor_Rattle_01`, `SW_Score_KnockSting` |
| 0:01.8 | 3.2 s | Deputy | A deputy in the hallway, hand still up from knocking | "Corvale County Sheriff's Office. Can you open the door, please?" | `SW_Spot_PoliceRadio_01`, (`SW_Amb_Hallway_Loop`) |
| 0:05.0 | 1.6 s | TurnAround | The turn from the peephole: the whole room, everything in it lit and in plain sight | **You have thirty seconds.** | (`SW_Amb_LampHum_Loop`) |
| 0:06.6 | 0.9 s | LampOff | The grow lamp going out |  | `SW_LampChain_Notch_01` |
| 0:07.5 | 0.9 s | ClosetShut | The closet door swinging shut on a dark closet |  | `SW_ClosetCreak_Short` |
| 0:08.4 | 1.2 s | ClearTable | Hands taking the bags off the table two at a time. Cut before they go anywhere |  | `SW_BagSeal_02` |
| 0:09.6 | 1.4 s | Pounding | The door shaking without stopping and the chain swinging | *[Pounding on the door]* | `SW_Knock_Generic_02`, `SW_FrontDoor_Rattle_02` |
| 0:11.0 | 1.8 s | Title | The logo on black |  |  |
| 0:12.8 | 1.4 s | FirstLight | The first frame of the game: waking up facing a closet with light coming out of it | **Two weeks earlier.** | (`SW_Music_Neighbor4C_Loop`) |
| 0:14.2 | 2.5 s | Grow | The plant going from sprout to ripe: four or five stages, cut on the same spot |  | `SW_SproutCrack` |
| 0:16.7 | 1.0 s | Pour | Water going into the pot and the soil turning dark |  | `SW_PourWater_Start` |
| 0:17.7 | 1.0 s | Trim | Scissors taking a bud off the branch and dropping it in the tray |  | `SW_Snip_02` |
| 0:18.7 | 2.0 s | Scale | The scale's close-up: 3.3, a pinch, 3.4, a crumb, 3.5, and the beep |  | `SW_Scale_Tap_02`, `SW_Scale_Beep` |
| 0:20.7 | 1.3 s | Name | Typing a name for the product |  |  |
| 0:22.0 | 1.5 s | Order | The phone buzzes on the table and Lenny's order text comes up | "An eighth of the Kevin please" | `SW_PhoneBuzz_02` |
| 0:23.5 | 2.4 s | Handover | A bag going out and cash coming in through a gap ten centimeters wide | "Pass it through the chain? Like a drive-through." | `SW_DoorChain_Clank`, `SW_CashTake_02` |
| 0:25.9 | 1.6 s | JarFull | Money landing in the jar, and the pile inside going up a step | **Every sale leaves evidence.** | `SW_CashCount_03`, (`SW_Score_TenseLow_Loop`) |
| 0:27.5 | 2.2 s | Nadia | Nadia at the chain with her sleeve over her nose | "I could smell your door from the stairwell." |  |
| 0:29.7 | 1.3 s | Doreen | Doreen in her doorway across the hall, writing something down |  | (`SW_Score_TensePulse_Loop`) |
| 0:31.0 | 1.7 s | PowerBill | The landlord's text about the electric meter | "ARE YOU RUNNING A TANNING SALON." | `SW_PhoneBuzz_03` |
| 0:32.7 | 1.8 s | Mitch | A new customer in a brand new work jacket, asking | "How much do you move, like weekly?" |  |
| 0:34.5 | 1.8 s | Street | Your car outside your front business at dusk, with a patrol car two spaces behind |  | (`SW_Amb_StreetNight_Loop`) |
| 0:36.3 | 2.4 s | Crew | A friend at the window with one hand up: the patrol car is back | **Bring a crew.** | `SW_Spot_PatrolPass_01` |
| 0:38.7 | 2.6 s | OpenUp | The door opening onto its chain, and the deputy filling the gap | "Evening. We had a call about an odor on this floor." | `SW_FrontDoor_Open`, `SW_DoorChain_Clank` |
| 0:41.3 | 0.6 s | Black | Black. One sound |  | `SW_FrontDoor_Close` |
| 0:41.9 | 2.4 s | Photo | The booking photo: stand on the painted feet and hold a face for a count of three | **Getting caught isn't the end.** |  |
| 0:44.3 | 1.8 s | Cell | The cell door closing, seen from the bunk |  | `SW_Spot_DoorDownHall_01` |
| 0:46.1 | 4.0 s | File | The lawyer opening the police file on the table: one clue, who saw it and when | "An officer saw a purple light, four floors up, from a moving car." | (`SW_Score_Ending_Caught`) |
| 0:50.1 | 2.4 s | Release | The door opening onto early light, then the bus stop outside your building |  | (`SW_Amb_StreetDay_Loop`) |
| 0:52.5 | 3.2 s | Again | Home again. The phone buzzes on the table | "Is the store open. I know it's not a store." | `SW_PhoneBuzz_01` |
| 0:55.7 | 4.3 s | EndCard | The logo, then the tagline | **Suspected of everything. Convicted of nothing.** |  |
<!-- END GENERATED: cut-C -->

Gray frames with words are places that don't exist yet, not even as a floor plan. Plan those shots again when their sets are built.

## The two title cards

Every cut has a **Title** card early on and an **EndCard** at the end. Both show the [logo](logo-and-capsules.md), the blinds, in its full colors on black. The logo is the name, so don't type the name again.

| Card | Under the logo |
| --- | --- |
| **Title**, cut A | "Early prototype. Gray boxes on purpose." |
| **Title**, cuts B and C | Nothing |
| **EndCard**, every cut | "Suspected of everything. Convicted of nothing." |

To make one in Kdenlive:

1. In a terminal in the project folder, run `python3 Tools/make-store-art.py --png`. The logo is then at `Saved/StoreArt/blinds/logo.png`, with nothing behind it.
2. Add a black **color clip** to the lower video track, and put `logo.png` on the track above it.
3. Add the **Transform** effect to the logo and set X 360, Y 300, W 1200 and H 383. That's for a 1920 x 1080 video.
4. Type the line under it with a **title clip**, in Inter, the game's own font (`sudo pacman -S inter-font`).

## Short vertical clips

Five clips for YouTube Shorts and similar, 10 to 20 seconds, cut from the same recordings. Turn the picture upright by cropping, so keep the subject in the middle third when you film.

| Clip | Shots | On screen | Product in view? |
| --- | --- | --- | --- |
| Drive-through | Knock, Handover | Lenny's line | A bag |
| Thirty seconds | PoliceKnock, Deputy, TurnAround, LampOff, ClosetShut, Pounding | "You have thirty seconds." | For a moment: use a table with no bags for TikTok |
| 3.4 | Scale | The number, and nothing else | Yes |
| Tanning salon | PowerBill | The landlord's text | No |
| She writes it down | Doreen, Patrol | "She writes it down." | No |

TikTok bans showing drugs and makes no exception for games, so post only the clips marked No there.

## The shot list

Every shot once, with where to stand. Positions are in the [studio layout](../level/studio-layout.md)'s own numbers, in centimeters.

- **Look** is pitch, then yaw. Down is negative.
- **Zoom** means the picture is blown up in the edit by that much. It isn't a camera setting.
- **Eye height** is 165 cm unless it says otherwise. If the player can't crouch yet, film those standing and tilt down a little more.

<!-- BEGIN GENERATED: shots -->
| Shot | What it is | Stand at (X, Y) | Look (Pitch, Yaw) | The room | Ready when |
| --- | --- | --- | --- | --- | --- |
| **FirstLight** | The first frame of the game: waking up facing a closet with light coming out of it | -120, 130 | -6, 5 | Morning of day 1. The closet door is ajar | Week 9 (lamp and closet light) |
| **Note** | Reading the landlord's note on the fridge. Line: `Pruitt_Welcome_01` | 180, -20 | -14, -18, zoom 1.7x | Day 1. Look at the note and press E | Week 3 (picking things up) and the note screen |
| **JarEmpty** | The cash jar on its shelf with $60 in the bottom | -65, -170 | -10, -90, zoom 1.7x | Day 1, before any sale | Week 18 (the cash jar) |
| **Grow** | The plant going from sprout to ripe: four or five stages, cut on the same spot | 130, 172 (eyes at 140 cm) | -26, 2, zoom 1.4x | Stand on the same mark each game day. Closet door wide open | Weeks 5 and 6 (the plant's stages) |
| **Pour** | Water going into the pot and the soil turning dark | 180, 172 (eyes at 150 cm) | -52, 2, zoom 1.3x | Pale, dry soil. Hold the left mouse button and pour | Week 8 (watering) |
| **Trim** | Scissors taking a bud off the branch and dropping it in the tray | 10, 112 (eyes at 140 cm) | -55, -90, zoom 1.6x | A ripe plant, just cut. Stand on the window side of the table | Week 10 (harvest and trim) |
| **Scale** | The scale's close-up: 3.3, a pinch, 3.4, a crumb, 3.5, and the beep |  | The game's own screen | Buds on the pan, one crumb short of an eighth | Week 11 (the scale) |
| **Name** | Typing a name for the product. Line: `Narrator_NamePrompt_01` |  | The game's own screen | First bag of a harvest. The name is yours to choose | Week 13 (naming) |
| **Order** | The phone buzzes on the table and Lenny's order text comes up. Line: `Lenny_Order_01` |  | The game's own screen | Product already named, so the text uses it | Week 14 (the phone) |
| **Knock** | The front door rattling with Lenny's own knock. Line: `Knock_Lenny` | -120, -60 | -10, -112, zoom 1.2x | Lenny's order accepted, 6 in the evening | Weeks 15 and 22 (the regulars and their knocks) |
| **Handover** | A bag going out and cash coming in through a gap ten centimeters wide. Line: `Lenny_FirstDoor_03` | -122, -196 | -14, -122, zoom 1.7x | Lenny's first visit. The door opens as far as its chain | Weeks 15 and 16 (selling at the door) |
| **JarFull** | Money landing in the jar, and the pile inside going up a step | -65, -170 | -10, -90, zoom 1.7x | The same spot as JarEmpty, right after a sale | Week 18 (the cash jar) |
| **PoliceKnock** | Bags on the table, and past them the front door jumping in its frame. Line: `Knock_Police` | 110, 190 | -14, -122 | Evening. Six sealed bags on the table and the closet open | The knock (#273), with the door that shakes |
| **Deputy** | A deputy in the hallway, hand still up from knocking. Line: `Deputy_Knock_01` | At the door | Through the peephole | Walk to the peephole on the second knock | The peephole (#272) and Deputy Coombs |
| **TurnAround** | The turn from the peephole: the whole room, everything in it lit and in plain sight | -95, -70 | -19, 36, zoom 1.6x | Turn away from the door, take two steps and hold still for one second | The peephole (#272) and the knock (#273) |
| **LampOff** | The grow lamp going out | 130, 172 (eyes at 140 cm) | -26, 2, zoom 1.4x | Hiding: the lamp first | The knock (#273), with a lamp you can switch off |
| **ClosetShut** | The closet door swinging shut on a dark closet | 60, 120 | -8, 18, zoom 1.3x | Hiding: the closet second | The knock (#273) |
| **ClearTable** | Hands taking the bags off the table two at a time. Cut before they go anywhere | 60, 118 | -42, -100, zoom 1.2x | Hiding: the table last | The knock (#273) |
| **Pounding** | The door shaking without stopping and the chain swinging. Line: `Knock_PoliceLast` | -120, -60 | -10, -112, zoom 1.2x | The last ten seconds, from where Knock was filmed | The knock (#273), with the door that shakes |
| **Nadia** | Nadia at the chain with her sleeve over her nose. Line: `Nadia_Smell_02` | -122, -196 | -6, -122, zoom 1.9x | A ripe plant and no fan running, so the hallway smells | Smell in the hallway (#231) |
| **Doreen** | Doreen in her doorway across the hall, writing something down | At the door | Through the peephole | Look through the peephole just after a customer leaves. She's small at the edge of the lens, so blow the picture up to double in the edit | The peephole (#272) and the neighbor (#165) |
| **PowerBill** | The landlord's text about the electric meter. Line: `Pruitt_PowerBill_01` |  | The game's own screen | Scroll so the last line is in the middle of the phone | The electric bill (#234) |
| **Mitch** | A new customer in a brand new work jacket, asking. Line: `Undercover_Probing_02` | -122, -196 | -6, -122, zoom 1.9x | Mitch's second visit, before you hand anything over | The undercover buyer (#34) |
| **Patrol** | A patrol car slowing down four floors below, its lights on the ceiling. Line: `PatrolCar` | -110, 225 | -50, 90, zoom 1.2x | Stand 35 cm from the window and look down | The window (#257) and the patrol car (#217) |
| **OpenUp** | The door opening onto its chain, and the deputy filling the gap. Line: `Deputy_CallAbout_SmellLeak_01` | -122, -196 | -6, -122, zoom 1.9x | The end of the thirty seconds | The knock (#273) and the visit at the door |
| **Black** | Black. One sound |  | Made in the edit | None | The edit |
| **Caught** | The caught ending's card, naming the reason. Line: `End_Caught_Card_03+Narrator_GaveAway_SmellLeak_01` |  | The game's own screen | Get caught with smell as the biggest cause | The warning ending (#274) |
| **Title** | The logo on black |  | Made in the edit | None | The edit |
| **EndCard** | The logo, then the tagline |  | Made in the edit | None | The edit |
| **Photo** | The booking photo: stand on the painted feet and hold a face for a count of three |  | A new set | A first arrest | Booking (#160), stage 2 |
| **Cell** | The cell door closing, seen from the bunk |  | A new set | The same arrest | The night in the cell (#160), stage 2 |
| **File** | The lawyer opening the police file on the table: one clue, who saw it and when. Line: `docs/design/after-the-arrest.md` |  | The game's own screen | The same arrest. Pick the file's best line | The discovery scene (#215), stage 2 |
| **Release** | The door opening onto early light, then the bus stop outside your building |  | A new set | The way out, the next morning | Bail (#160), stage 2 |
| **Crew** | A friend at the window with one hand up: the patrol car is back | 20, 40 | -6, 122 | Two players. Player 2 at the window | Online co-op (#95), stage 3 |
| **Street** | Your car outside your front business at dusk, with a patrol car two spaces behind |  | A new set | Drive over at sunset | The neighborhood, the car (#50) and the front business (#29), stage 3 |
| **Again** | Home again. The phone buzzes on the table. Line: `Lenny_Order_02` |  | The game's own screen | The first evening back | Any build with the way home in it, stage 3 |
<!-- END GENERATED: shots -->

### What the storyboard already found

The frames are drawn from the measured room, so they caught problems before anything was built:

- **The door chain hangs right across people's faces.** It's 160 cm up, and so are they. From a normal standing height you see eyes above the chain, which looks good. Lean down even 7 cm and it hides them. Film every door shot standing.
- **From the front door you can hardly see the plant.** It's more than 6 meters away. The "turn around" shot works two steps into the room.
- **You can't see the near lane of the street unless you're close to the window.** At 35 cm the patrol car is in view.
- **Doreen is tiny in the peephole.** The shot needs blowing up to double, or it reads as an empty hallway.

These come from a drawing, not the game. Check each one the first time the room exists.

## How to film it

1. **Make a save for each part.** One on day 1, one per plant stage, one on the evening of the knock. Copy the save folder, so you can film a take again.
2. **Turn captions on, and text to its normal size.** Leave the HUD on.
3. **Stand on the mark.** In the editor, move the **Player Start** to the shot's X and Y and turn it to the yaw, then press Play. For a before-and-after shot, such as the plant growing, don't touch it between takes.
4. **Move like a person.** Slow turns, one action, then hold still for a second at each end. That second is what you cut on.
5. **Record** with GPU Screen Recorder at 60 frames a second, and at 2560x1440 or more if your screen has it, so zoomed shots stay sharp. Record three takes of each.
6. **Cut in Kdenlive** to the times above. Export at 1920x1080, H.264 and AAC in an .mp4, at 5,000 Kbps or more, as Valve asks.
7. **Watch it once with no sound**, then show it to somebody who doesn't know the game. Ask what they think you do in it. If they say "hide something from the police", it works.

**Sound.** The names in the tables are the [placeholder sounds](../audio/README.md), and those in brackets sit quietly underneath. There's no police knock of its own yet, so the plan uses the generic knock with the door's rattle.

## Before you publish any cut

- [ ] Every shot is from the build people can play or will be sold.
- [ ] Every line on screen is still in the game.
- [ ] The [content rules checklist](../content-rules.md#checklist-for-a-new-feature) passes: nobody uses product, no hiding place is shown, no real brand is in the picture.
- [ ] If AI made any picture, voice or music in it, the [AI disclosure](steam-store-page.md#ai-disclosure) says so. That includes the logo: a script Claude wrote drew it.
- [ ] The Steam version's end card has no "Wishlist now". The version for other sites may have one, once the page exists.
- [ ] Valve's [trailer page](https://partner.steamgames.com/doc/store/trailer) was read again that month. It was last read on 22 December 2026.
- [ ] Before any advertising in Australia, ask about the ["Check the Classification" rule](../research/age-ratings-and-stores.md#australia-step-by-step).

## Changing the script

The tables come from two files: [trailer-shots.csv](trailer-shots.csv), one row per shot, and [trailer-cuts.csv](trailer-cuts.csv), which puts the shots in order. Edit those, then run:

```
python3 Tools/make-storyboard.py
```

It refuses a cut that runs the wrong length, a line that isn't in the game, words nobody has time to read, or a shot that needs a later version than its cut. Then it redraws the pictures. `--animatic B` also makes a rough video of cut B with the placeholder sounds, in `Saved/Trailer/`, which takes about five minutes. It needs Python's numpy and Pillow, Chromium for the logo, and ffmpeg for the video.
