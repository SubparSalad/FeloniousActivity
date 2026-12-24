# Story data

Every line of dialogue in the one-room demo, as CSV files that Unreal imports as data tables. The story itself, the cast and the endings are explained in [the demo story](../../docs/story/demo-story.md), and every line can be read like a script in [the demo script](../../docs/story/demo-script.md).

| File | What it holds | Imported as |
| --- | --- | --- |
| `DT_Characters.csv` | Everyone who speaks: name, how the phone shows them, age, voice notes | Data table |
| `DT_StoryScenes.csv` | Scripted conversations that play once: texts, voicemails, door talks, notes, endings | Data table |
| `DT_Barks.csv` | Single lines the game picks from when something comes up: an order text, a light bag, a haggle | Data table |
| `DT_CaughtCast.csv`, `DT_CaughtScenes.csv`, `DT_CaughtLines.csv` | The same three for what happens after an arrest, in stage 2: [the story after an arrest](#the-story-after-an-arrest) | Data tables, from stage 2 |
| `DT_RivalCast.csv`, `DT_RivalScenes.csv`, `DT_RivalLines.csv` | The same three for the rival crews, from stage 3: [the rival crews' story](#the-rival-crews-story) | Data tables, from stage 3 |
| `DT_CrewCast.csv`, `DT_CrewScenes.csv`, `DT_CrewLines.csv`, `DT_CrewNames.csv` | The people you hire and everything they say, from Update 2: [what the crew says](#what-the-crew-says) | Data tables, from Update 2 |
| `DT_StoryTags.csv` | Every event name the dialogue uses, made by the build script | Data table of Gameplay Tags |
| `Tokens.csv` | The words in braces, such as `{Rent}`, and where the game gets each value | Not imported: a reference |

## Changing a line

1. Open the CSV in a spreadsheet (LibreOffice Calc works) or a text editor, or ask Claude: *"Make Lenny's knock line funnier."*
2. Change the text in the **Line** column. Keep row names the same, because other rows point at them.
3. Run `python3 Tools/story.py build`. It checks every table and rewrites the script and the tag table. If something is wrong, it says which row and why.
4. In Unreal, right-click the data table and choose **Reimport**.

GitHub runs `python3 Tools/story.py check` on every push, so a broken link or a missing token can't slip in. It checks every cell the way [every other table](../README.md#editing-rules) is checked, then the rules only dialogue has.

Customers also have a row in `Data/Economy/DT_Customers.csv` (prices, budgets, how often they order). The row names are the same in both tables, and the check fails if a customer's DisplayName, Age or Version differs between them, so the two tables can't drift apart.

When saving from a spreadsheet, keep the file as CSV in UTF-8, with commas between cells. When opening it there, have it cut at commas only, because these tables have semicolons inside their texts: [the clicks](../../docs/guides/changing-numbers.md#with-a-spreadsheet).

## How scenes play

Each row of `DT_StoryScenes.csv` is one line. Rows with the same **Scene** sit together and play from the first row down.

- **Starting:** a scene plays once, the first time the event in **StartsOn** happens on or after **Day**, and only if the story flag in **OnlyIf** is set. These three go on the scene's first row only. A scene with no StartsOn is started by a prop or another system by name, like the welcome note on the fridge.
- **Who comes to the door:** a scene named in the **Plays** column of [`DT_HallVisits`](../Hallway/DT_HallVisits.csv) starts from that visit, never from the clock, and its OnlyIf still counts. If the scene can't play, don't plan the visit. If nobody opens and the visit doesn't try again, the scene is gone. So Kai's breakfast never plays to an empty hallway on Monday, and he doesn't knock on the second Sunday with nothing to say.
- **Sharing a moment:** when several scenes start on the same event, they play one after another in the table's order. Read every OnlyIf at the moment the event happens, before any of those scenes plays. Otherwise a flag set by the first scene lets in the next one on the same knock: Lenny would sell his tools and give his picture away in one visit.
- **Moving on:** after a row, the scene goes to the row in **Next**. An empty Next ends the scene.
- **Choices:** a row with **Choice1** to **Choice3** shows those as buttons instead of moving on. Each choice says where it goes in **Choice1Next** to **Choice3Next**; empty means the scene ends. A choice in brackets, like *(Pay {Rent})*, is an action, not something Ash says.
- **Events:** when a row plays, the event in **Event** goes out on the game's shared event list. `Story.` events are story flags that later scenes check with OnlyIf, and any other event a line has sent works as a flag too, such as `Job.Accepted`. OnlyIf can also ask what another system knows (`Customer.Nadia.Loyal`, `Room.Grow.Visible`, `Cash.Enough.Rent`). The others ask a system to act, such as `Order.Requested` (Speaker is the customer) or `Rent.Pay`. The server checks and applies them, so the dialogue never moves money itself.
- **Channel** says how the line shows: `Text`, `Call`, `Voicemail`, `Radio`, `Door`, `Note`, `Inspect`, `Thought`, `Goal`, `Prompt`, `Summary` or `Ending`. [The screens plan](../../docs/ui/README.md#every-line-has-a-home) says where each one appears.
- **Note** is for the director and the builder: stage directions, sounds, what the peephole shows. The game never shows it.

The PC game's rules for playing them are `StorySim::FSceneBook` in `Plugins/FeloniousSim` (`Story/ScenePlayer.h`), and the save keeps which have played and where each is (`Story/StoryState.h`, section 80). Nothing shows them on screen yet.

## How single lines play

`DT_Barks.csv` is for things that happen again and again. The game picks a random row that matches the **Speaker**, the **Situation** (such as `Order`, `Haggle` or `LightBag`) and the **Channel**. To add variety, add a row with the same three and a new row name.

The PC game's rules for the pick are `StorySim::FLineBook` in `Plugins/FeloniousSim` (`Story/LinePicker.h`). A line with a token the moment has no value for isn't picked, and the same moment never gets the same line twice running, unless it is the only one.

**What people tell you.** Two kinds of situation are never picked at random: `Personal` and the ones that start `PersonalRare_`. Each is said once a run, at the door, after a sale with a bag that isn't light: never on a first visit, and one a game day over everybody. The order of the rows is the order a person opens up in. A `PersonalRare_` row waits for the moment its situation names (`RentDay`, `LateNight`, `RecordPlaying` or `OwnHarvest`, with their hours in `Tools/prototype/tuning.csv`) and can come as soon as the steps above it have been told. `Tools/story.py` refuses a moment the game doesn't know. On the PC this is `FLineBook::OpenUp`, which is told which moments are true.

The situations version one needs, for each of Lenny, Kai and Nadia: `FirstOrder`, `Order`, `Declined`, `DoorHello`, `Haggle`, `MetInMiddle`, `HeldPays`, `HeldLeaves`, `TooExpensive`, `Thanks`, `LightBag` and `HeavyBag`. Plus each regular's `NoAnswer` text when they give up on a door nobody opened, Pruitt's `RentReminder` and `RentTaken`, and the Narrator's `NamePrompt`, `NameRefused`, `EvictedPlain` and day summaries. The day summary shows two lines: a money line (`Summary_FirstDay`, `Summary_GoodDay`, `Summary_NoSales`, `Summary_Shorted`, `Summary_RentTomorrow`, or `Summary_RentTomorrowCovered` when the jar already holds the rent, and `Summary_RentPaid`) and, when something is wrong with the plant or it's ready, a plant line (`Summary_PlantDied`, `Summary_NothingPlanted`, `Summary_PlantReady`, `Summary_Burned`, `Summary_Soggy`, `Summary_Thirsty`, `Summary_Stretching`, picked in that order), plus `Summary_PassedOut` when nobody went to bed. [The first ten minutes](../../docs/demo/first-ten-minutes.md) says when each one shows.

Version two adds the heat lines in [How heat plays](#how-heat-plays): Doreen's `Comment_` lines and `PatrolSeen`, Coombs's `CallAbout_`, `KnockAgain`, `IgnoredAgain` and `CleanAgain`, the Player's `PatrolOutside` and `Hiding` thoughts, the Narrator's `GaveAway_` lines and a summary line for each close call.

Version three adds everything a regular says once they remember you, in [How remembering plays](#how-remembering-plays). Version four adds the plant, the gear and two teachers, in [How growing plays](#how-growing-plays). Version five adds the room, the radio and Mom on the phone, in [How the room plays](#how-the-room-plays). Version six adds four ways to finish, in [How the endings play](#how-the-endings-play).

**Offering less by text.** Every customer in `DT_Customers` has `OfferTakes` (they take the smaller bag, at the time they first said) and `OfferWaits` (they'd rather wait for the whole one another day), both on `Text`. The lines name no size, because any smaller bag can be offered.

## How heat plays

Heat is version 2 of the demo, "Someone is watching". The heat model in `Plugins/FeloniousSim` keeps a list of everything somebody noticed (each a row of `Data/Heat/DT_HeatEvents.csv`, such as `SmellLeak` or `UndercoverSale`) and each morning lets the heat level in `DT_HeatLevels.csv` set off one response. The heat component in Unreal, written when version 2 starts, turns those into events on the shared event list, and the dialogue answers:

| In the heat model | Event it sends | What plays |
| --- | --- | --- |
| A cause adds heat for the first time in a run | `Heat.Noticed.` plus its DT_HeatEvents row, such as `Heat.Noticed.SmellLeak` | A one-off scene that shows the leak: a thought about the smell, the glowing window, the fan or a late knock; MGMT's text about the bin; Doreen about the visitors; the foil shining by day |
| `NeighborComment` (Noticed) | none: the game shows a line | Doreen's `Comment_` line for the biggest cause a neighbor noticed, such as `Comment_SmellLeak`. At the door if `Story.Doreen.Friendly` is set, as a note otherwise |
| `InspectionNotice` (People are talking) | `Building.Inspection.Announced` and `Heat.Tipline.Posted` | The notice and the sheriff's flyer. On `{InspectionDay}`, `Visitor.Arrived.Inspector` brings Ms. Varga: `Inspection_Clean` or `Inspection_Seen` |
| `PatrolSlowsDown` (Watched) | `Heat.Patrol.Slowed` | The first time, `Patrol_First` (and Doreen's tip if she's friendly). Later, the `PatrolOutside` thoughts and friendly Doreen's `PatrolSeen` notes |
| `PoliceKnock` (Police at the door) | `Heat.Knock.Police` | The first time, `Deputy_Knock`, with the `Hiding` thoughts during the thirty seconds. When the door opens, Coombs's `CallAbout_` line for the biggest cause of heat, then `Deputy_Clean` or `Deputy_Caught`. Later knocks use `KnockAgain`, `IgnoredAgain` and `CleanAgain` |
| `WarningEnding` (Raided) | `Heat.Raid.Started` | `Deputy_Raid`, then the caught ending. In stage 2 a judge's warrant replaces it ([below](#the-story-after-an-arrest)) |
| The caught ending | `Demo.Ending.Caught` | `End_Caught_Card`, with the `GaveAway_` line for each of the top three causes of heat, biggest first |
| The day's summary | none: the summary shows lines | `Summary_` plus the response for each close call that day, and `Summary_HeatRose` or `Summary_HeatFell` when the level changed |

Other systems report heat to the model from what the dialogue sends: a sale and a knock at the door (the economy), a high electric bill (`Power.Bill.High`, the `PowerBillSpike` row), Sal seeing the closet (the visit that plays `Repairman_Seen`, the `RepairmanSeesGrow` row), and the inspection (`Building.Inspection.Done` with smell, or `Building.Inspection.GrowSeen`, both the `LandlordSmellsGrow` row).

`python3 Tools/story.py check` makes sure every cause has its lines. It fails if a row of `DT_HeatEvents` has no `GaveAway_` or `CallAbout_` line, if a cause a neighbor notices (`NoticedBy` Neighbor) has no Doreen `Comment_` line at the door and as a note, if a heat level's response has no summary line or starts no scene, or if a `Heat.Noticed.` event names a row that doesn't exist. A new cause of heat needs code first (ask Claude), and then its lines.

## How remembering plays

Version 3 of the demo is "Customers who remember": a regular acts differently on day 5 because of day 2. The memory code in `Plugins/FeloniousSim` keeps a diary for each regular. Each thing they can remember is a row of `Data/Economy/DT_TrustEvents.csv`, such as `LightBag` or `MissedMeeting`, and it changes two things about what they say.

**What they bring up.** While a memory is vivid, the regular's next order text or hello at the door is about it instead of the usual `Order` or `DoorHello`. The row's `OrderLine` and `DoorLine` name the situation:

| They remember | Next order text | Next hello at the door |
| --- | --- | --- |
| A light bag | `OrderAfterLightBag` | `DoorAfterLightBag` |
| A generous bag, or a better grade than last time | `OrderAfterGoodBag` | `DoorAfterGoodBag` |
| A worse grade than last time | `OrderAfterWorseBag` | usual |
| Waiting a long time at the door | `OrderAfterLate` | `DoorAfterLate` |
| Nobody opening at all | `OrderAfterMissed` | `DoorAfterMissed` |
| Being sent home without a sale | `OrderAfterSentAway` | `DoorAfterSentAway` |
| An order text you never answered | `OrderAfterNoReply` | usual |
| A higher price | `OrderAfterPriceRise` | usual |
| Credit, while they still owe it | `OrderAfterCredit` | `DoorAfterCredit` |
| Being refused credit | `OrderAfterNoCredit` | usual |
| A bad batch | `OrderAfterBadBatch` | `DoorAfterBadBatch` |
| A free sample they liked | `OrderAfterSample` | usual |

A right-sized bag, opening on time, a lower price, a slow reply and a free sample they didn't like are too small for a line of their own. They still move trust, and the notebook writes them down.

**How warm they are.** Any situation can have two more versions, ending in `_Wary` and `_Loyal`. The game looks for the one that matches how the regular feels about you now, such as `OrderAfterLate_Wary`, and falls back to the plain one. Wary and loyal are measured from where each regular started (`StartingTrust` in `DT_Customers`), not from one number for everybody, because Tobes starts at 20 and Kai at 55: 8 points below their start is wary, 8 above is loyal.

**Only after a first visit.** A situation can also have a version ending in `_Again`, for lines that only make sense from somebody who has been before, such as `Haggle_Again` ("For a loyal customer?"). From a customer's second knock those lines join the plain ones. On the first visit only the plain ones can be picked, so there has to be at least one.

**Numbers they quote.** `{MemoryWeight}` is what the remembered bag weighed and `{MemoryMinutes}` is how long they stood outside, so Nadia can say the exact figure three days later. Use them only in lines for a memory that has that number; the check fails otherwise.

Every order text has `{Amount}` and `{Time}` in it, whatever else it says, because it's still the order.

The other lines version three needs for each regular: `OrderWindow` (an order with a meeting window), `Waiting` (a text from outside the door), `GaveUp`, `Tip`, `BadBatch` (the text when a bag makes them sick) and `StopsTexting` (their goodbye, when trust falls so low that they stop ordering). `AsksCredit` and `CreditRefused` are for the ones who ask for credit, which Nadia never does. `Referral` is the text from whoever sends a friend. A friend's first text is `FirstOrder`, unless they've already been at the door, like Tobes when Kai brings him along.

| When this happens | Event it sends | What plays |
| --- | --- | --- |
| A regular remembers something new | `Customer.` plus their DT_Customers row, `.Remembers.` and the DT_TrustEvents row, such as `Customer.Lenny.Remembers.LightBag`. It stays set as a flag until they forget. The same event goes out with `Anyone` in place of the name | Word of mouth the player can hear (#21): `Kai_HeardLight` and `Kai_HeardGood` about Lenny, `Nadia_AboutWren`. Plumber's lessons: `Plumber_MissedDoor`, `Plumber_Book` for the first credit, `Plumber_BatchSold` |
| A regular's trust turns loyal | `Customer.` plus the name and `.Loyal`, and the same with `Anyone` | `Plumber_Regulars`, the first time |
| A regular stops texting | `Customer.` plus the name and `.Left`, and the same with `Anyone` | Their `StopsTexting` line, and `Plumber_LostOne` the first time |
| Kai offers to bring Tobes (`Kai_PlusOne`) | `Story.Stranger.Coming` | `Stranger_Door` that evening. From then on Tobes is a regular like the others, and the memory code doesn't send him a second time. If he hears about you from Kai first, he just starts texting |
| The player spots a fake bill while the buyer is still at the door | `Cash.Fake.Spotted` | `Stranger_FakeBill` (only Tobes pays with fakes), then `Kai_FakeBill` the next morning if the player says something |
| The player finds a fake later, or takes it anyway | `Cash.Fake.Found` | `Plumber_FakeBill` |
| Lenny's knock on day 10 or later | `Visitor.Arrived.Lenny` | `Lenny_Trouble` (#204), once. Helping him or sending him home ends the visit with no sale and isn't a `SentAway`. Selling to him goes on as usual and reports the `CustomerInTrouble` row of `DT_HeatEvents`. Each choice has its own next morning |
| A harvest turns out bad | `Product.Batch.Bad` | `Batch_Bad` (#133): throw it out, or bag it. A buyer whose bag makes them sick remembers `SoldBadBatch` |

**What makes a batch bad.** In version 3 there is one cause: a plant cut while its pot is still soaked. Mold on the plant, a jar closed too damp and leaf spray that hadn't worn off come in version 4 ([what goes wrong with a grow](../../docs/proposals/grow-problems.md)). A bag under `SickBelowSafety` in `DT_TrustRules` makes the buyer sick about half a day later: that is when their `BadBatch` text comes and when they remember it, not at the door. The simulation says all of this today. The events themselves are sent once the plant and the tray are joined to the dialogue in Unreal.

**The notebook and the calendar.** The notebook of who owes what (#228) is in Ash's handwriting. It writes the Player's `Notebook_` line for each thing a regular will remember (`Notebook_LightBag`, `Notebook_GaveCredit`), `Notebook_PaidBack`, `Notebook_StoppedTexting`, and on its first page a `NotebookAbout_` line for each person who has bought here. It tells the player what each regular knows without showing a trust number. The calendar (#303) uses the Narrator's `Calendar_` lines.

**Mitch remembers nothing.** The undercover buyer (`bIsUndercover`) has no memory lines on purpose. Short his bag, sell him a moldy one or leave him in the hallway and he never mentions it. Everyone else in the building would, so his silence is one of his tells.

`python3 Tools/story.py check` makes sure nobody goes blank. It fails if a regular has no line for something they can remember, at any of the three trust levels; if an order text has no `{Amount}` or `{Time}`; if a line quotes a number its memory doesn't have; if a row of `DT_TrustEvents` has no `Notebook_` line; or if a `Customer.` event names a person or a memory that doesn't exist. A new regular needs the same set of lines, and the check lists the ones that are missing.

## Lines for haggling

What the regulars say when they try for less than you agreed, and about a thin or a fat bag. The rules are [the price at the door](../../docs/mechanics/16-the-price-at-the-door.md). Nothing shows these lines yet: its later steps do.

| Situation | Speaker, Channel | When |
| --- | --- | --- |
| `Push_` plus a row of [`DT_HaggleReasons`](../Economy/DT_HaggleReasons.csv), such as `Push_ShortOnCash` | Lenny, Kai, Nadia: `Door` | They push at the door, with that reason. `{OfferPrice}` is what they'd rather pay. Nadia has no `Push_LooksSmall`, because that one is always a bluff and she never bluffs |
| The same with `Text` on the end, such as `Push_ShortOnCashText` | The same three: `Text` | They push on the phone, right after your yes. Only for the reasons that can come by text |
| `PushMetInMiddle`, `PushHeldPays`, `PushHeldLeaves` | The same three: `Text` | How a push on the phone ends: `{MiddlePrice}`, your price, or no sale |
| `GotDiscount` | The same three: `Door` | You let them have it |
| `ThinBag` | The same three: `Door` | The bag shows it's thin, and `{OfferPrice}` is what they'll pay for what's in it |
| `NoExtra` | The same three: `Door` | You ask money for the extra in a fat bag, and they'd rather not |
| `LightBagHome` | Lenny, Kai: `Text` | They find out on their own scales at home. Nadia's `LightBag` lines are that text already |

**The words never say whether it's a bluff.** A bluff and the truth use the same lines, so a line may only claim what the player can check: a payday, a last bag, the bag on the scale. The day in a `Push_ShortOnCash` line has to be their `PayDay` in [`DT_Customers`](../Economy/DT_Customers.csv), and `python3 Tools/check-data.py` checks that and that nobody lacks a line for a reason they can give.

## Lines for bigger bags and later regulars

Nothing shows these yet: [the block](../../docs/browser/mobile-game.md#four-small-parts) and [bigger bags](../../docs/proposals/lamps-and-gear.md#regulars-order-bigger-bags) do, once they're built. They're all Version 6, so the browser game and the first fortnight never pick one.

| Situation | Speaker, Channel | When |
| --- | --- | --- |
| `OrderStepUp_` plus a row of [`DT_PackageSizes`](../Economy/DT_PackageSizes.csv): `OrderStepUp_Quarter`, `OrderStepUp_Half`, `OrderStepUp_Ounce` | Nine regulars: `Text` | The first time they ask for that size, after two fair bags in a row. An order like any other, so it has `{Amount}` and `{Time}`. Only sizes above their `UsualOrder` have a line, and Nadia and Winslow stop at a half |
| `OrderStepDown` | The same nine: `Text` | Their next order after a thin bag they noticed: one size smaller |
| `Sharing_Half`, `Sharing_Ounce` | The same nine: `Door` | Who the bag is for, said as they take it. Once a run for each row, in the rows' order: Dusty's ounce has two, and the second only works after the first |

**Four regulars who come later:** Opal, Dusty, Winslow and Midge have every line a regular needs, and rows in `DT_Customers`, `DT_Characters`, `DT_HallPeople` and `DT_PhoneContacts`. Their `FirstDay` is 31 to 52, so they stay asleep. `ReferredBy` is None for now, and the sender's name is in their `Notes`: Kai, Lenny, Wren and Dusty. Naming the sender there makes the sender roll dice for them, and needs a `Referral` line from each. Who they are is in [the characters' page](../../docs/story/characters.md#opal).

## Lines for a quiet room

What your character thinks when nothing has happened for a while. Only the browser game shows them so far: [when, and why](../../docs/browser/mobile-game.md#thoughts-in-a-quiet-room).

| Situation | Speaker, Channel | When |
| --- | --- | --- |
| `Quiet_Morning`, `Quiet_Afternoon`, `Quiet_Evening` | Player: `Thought` | Before noon, before 5 p.m., and after that. Once each in a run, in the table's order |

**A line may only say what is true on any day.** It can come on day 1 or day 5, with a plant or without. So no weather, no plant, no money in the jar, nobody the player hasn't met, and no knock on your own door or buzz of your own phone, because those two mean something. It never gives advice either. The building's other tenants may be heard and not named: the saw is 3C, and the record is 4C.

## The grow cycle's lines

The words for [one grow, as it plays](../../docs/proposals/perfect-weed-simulator.md#one-grow-as-it-plays). Nothing shows them yet: each slice's code picks them up by Situation. Their rows are Version 4, so version one never sees them, and their `Note` starts `Grow cycle:`, so the rows for the cut's slice can be tagged in one go.

| Situation | Speaker, Channel | When |
| --- | --- | --- |
| `BudLeafy`, `BudLoose`, `BudAiry`, `BudBurnt`, `BudNoSmell`, `BudJarDamp`, `BudRefused`, `BudSeeded`, `BudGood`, `BudWorthLess`, `BudUnderpriced` | Lenny, Kai, Nadia: `Door` | They look and smell. `BudWorthLess` names their price once (`{OfferPrice}`). `BudUnderpriced` is said once the bag is theirs |
| `BudWeak`, `BudSleepy`, `BudHarsh`, `BudOverfed`, `BudUncured`, `BudSmooth`, `BudSeeded`, `BudGreat`, `BudUsual` | The same three: `Text` | About 20 game minutes after the sale. `BudUsual` is what they're used to: the stash jar |
| A cause with `_First` on the end, such as `BudHarsh_First` | The same three, on the cause's own channel. `BudSeeded_First` is at the `Door` | The first time a run meets that cause, whoever says it: the same remark, ending in a buyer's guess at the step. After that, the plain one. If there is no `_First` row for that channel, play the plain one |
| `Branch...`, `SeedsLast`, `SeedsSent`, `PacketSlow` | Plumber: `Text` | Day 2's branch and his advice; the last seed; the slow packet and the timer, at noon on day 3 |
| `Look...`, `Stem...`, `Jar...`, `Loupe...`, `Hairs...`, `Dial...`, `NightBroken`, `Male...` | Player: `Inspect` | What the player sees. None of them says what to do |
| `BagDamp`, `BagMoldy`, `JarNotAired`, `JarLeftOpen` | Player: `Thought`, `Prompt` | A bag refused, and the mattress's two jar lines |
| `HarvestMade`, `Heard...`, `RunEnd...` | Narrator: `Summary` | A harvest's last line and the result card |
| `Summary_PlantPastBest`, `Summary_WaitingForNight`, `Summary_NightBroken`, `Summary_NightBrokenAgain`, `Summary_Trouble_Hungry`, `Summary_Trouble_FeedBurn` | Narrator: `Summary` | The plant's line at bedtime. `Summary_PlantPastBest` takes the place of `Summary_PlantReady` |
| `Summary_JarDamp`, `JarDamp` | Narrator: `Summary`. Player: `Thought`. Plumber: `Text` | A jar that went in wet: its buds are still soft after an airing |
| `Packet_` or `Label_` or `Card_`, plus the row in `DT_PlantStrains` or `DT_Equipment` | Narrator: `Note` | Printed in the room: the packet backs, the bottle and the loupe's card. The strain's name is on the front, from `DT_Seeds` |
| `Label_Cut`, `Label_Loupe...`, `Label_Hung...`, `Label_Stems...`, `Label_Glass`, `Label_Aired`, `Label_NotAired` | Player: `Note` | A jar's label, one line for each thing done or seen. It never says how the bud turned out |
| `Label_Cut`, `Label_Hung`, `Label_Stems`, `Label_Glass` | Plumber: `Note` | The stash jar's label, written the same way |
| `Back_...` | Narrator: `Prompt` | The card on coming back: the clock, a line for each place, its sign after a real day, and what's new in the room |

The three greyed reasons are in [`DT_ScreenText`](../UI/DT_ScreenText.csv): `Reason_PotTaken`, `Reason_NothingToHang` and `Reason_TooDampToBag`. No line types a strain's name: a line that needs it uses `{StrainName}`.

## How growing plays

Version 4 of the demo is "A better grower": a careful second grow sells for clearly more than a careless first. So the lines have two jobs. They say what the plant is showing, and they make the wait worth it.

**Two teachers.** Plumber texts rules nine to thirteen, each the first time it matters. Denise, at Potter's Row Garden Supply, sells the gear and calls every plant a tomato. She taught him. In the demo she is only ever on the phone, so ordering gear stands in for visiting the store, and she offers her lesson once `DT_Contacts` says she's met.

**When something goes wrong,** the same five lines tell it, one set for each problem:

| Situation | Who says it | When |
| --- | --- | --- |
| `Trouble_<problem>` | Ash, a thought | The first time the sign can be seen on a plant (`Grow.Trouble.<problem>`) |
| `Advice_<problem>` | Denise by text once `Story.Denise.Met` is set, Plumber before that | A little later the same day. Show one of them, never both |
| `Summary_Trouble_<problem>` | The day's summary, on the plant line | If it's still there at bedtime |
| `Journal_<problem>` | The grow journal, in Ash's handwriting | Once the player has seen it |

If the same problem comes back, show the thought and the summary line again but not the advice. The problems are `Hungry`, `FeedBurn`, `PhLockout`, `HeatStress`, `SpiderMites`, `FungusGnats`, `PowderyMildew`, `BudRot` and `RootRot`. A pot that's thirsty, soggy or too close to the lamp keeps the lines it has had since version one.

**Everything has a line.**

| When this happens | Event | What plays |
| --- | --- | --- |
| The first sale is done, and the gear shop opens | `Story.FirstSale.Done` | `Plumber_Store` |
| The first gear order | `Gear.Ordered` | `Denise_Hello`. Every order: Denise's `Sells_<row>` for one thing in it, and the app's `OrderPlaced`. On the day, `DriverNear` as he starts up the stairs, then `Delivered` or `NoAnswer` |
| A piece of gear is fitted or picked up | `Gear.Installed.<DT_Equipment row>` | Ash's `Inspect_<row>`, once. `Plumber_Tent` and `Plumber_Test` for two of them |
| The first pack of smell-proof bags | `Gear.Installed.Bags_Mylar_50` | `Plumber_SmellProof`, after Ash's `Inspect_` line. It sends `Contact.Plumber.SmellProofBags`, which teaches the recipe ([how recipes are learned](../README.md#learning-a-recipe)) |
| The box arrives | `Visitor.Arrived.DeliveryDriver` | `Driver_Clean` or `Driver_Seen` the first time. Later his `DoorHello` and `Thanks`, or `SeesGrow` with the grow in sight |
| The driver tells the app | `Heat.Noticed.DeliverySeesGrow` | `App_Reported`, then `Plumber_DriverSaw` |
| Denise will teach | `Contact.GardenClerk.Met` | `Denise_Offer`. Paying sends `Contact.GardenClerk.Lesson`. Later lessons use her `Lesson` lines |
| The morning after the first harvest | `Time.Morning` with `Story.Tutorial.Harvested` | `Plumber_Strains`: three seeds to choose from. The first plant is always the starter strain, so the first rent doesn't hang on the choice. The second grow has to be ripe before the demo ends, which is what the `Demo` row's `BiologySpeed` in `DT_PlantRules` is for |
| A plant is tall enough to top, topped, or trained | `Grow.Plant.ReadyToTop`, `Grow.Plant.Topped`, `Grow.Plant.Trained` | `Plumber_Topping`, then Ash's `Topped` and `Trained` |
| A male plant can be told apart, or has seeded the others | `Grow.Male.Seen`, `Grow.Plant.Seeded` | `Plumber_Male`, Ash's `Seeded` |
| Seeds go up, a cutting is taken, a cutting roots | `Supply.PriceRaise`, `Grow.Clone.Cut`, `Grow.Clone.Rooted` | `Denise_Cuttings`, `Plumber_Clones`, `Clone_Rooted` |
| A harvest is cut early, on time or late | `Grow.Harvest.Early`, `.Peak`, `.Late` | `Summary_Harvest…` and `Journal_Harvest…`. Plumber's `HarvestEarly` or `HarvestLate` |
| The harvest has dried, a jar is opened, a jar went in damp | `Product.Dried`, `Cure.Jar.Opened`, `Cure.Jar.Damp` | `Plumber_Jars`, Ash's `JarOpened`, `JarDamp` from Ash and Plumber |
| A harvest gets its grade | `Product.Grade.<DT_GradePrices row>` | Ash's `Graded_<row>`, once for each. `Summary_BetterHarvest` or `Summary_WorseHarvest` |
| A plant gets better | `Grow.Plant.Recovered` | Ash's `Recovered`, now and then Denise's |
| A skill goes up a level | `Skill.<DT_Skills row>.Up` | Ash's `SkillUp_<row>`. What changed is the milestone's own text |
| A regular tries the bag | none: the selling code picks the line | `HighQuality` for Loud and Exotic, `LowQuality` for Mids and Shake, `RightScent` when it's their `PreferredScent`, `NewProduct` when there's a second name to ask for |

**What the summary says about the plant.** Still one line a day, and version one's order still holds. The new ones fit around it. The first that applies wins:

1. `PlantDied`, `NothingPlanted`
2. Things that can't wait: `Trouble_BudRot`, `Trouble_RootRot`, `JarDamp`, `MaleSeen`, `Seeded`
3. The harvest: `HarvestEarly`, `HarvestPeak` or `HarvestLate` on the day it's cut, `BetterHarvest` or `WorseHarvest` on the day it gets its grade, and `PlantReady`
4. The other troubles: `SpiderMites`, `PowderyMildew`, `HeatStress`, `PhLockout`, `FeedBurn`, `Hungry`, `FungusGnats`
5. `Burned`, `Soggy`, `Thirsty`, `Stretching`
6. Good or quiet news: `Recovered`, `CloneRooted`, `Cured`, `Drying`

`DeliverySeesGrow` isn't a plant line. It goes with the day's close calls, like the heat lines of version two.

**Saying no isn't the end.** `Denise_Offer`, and in version 5 `Denise_Job`, can be turned down. The question stays at the bottom of her text thread with its buttons, so the player can say yes on any later day.

**Not built yet:** strains, clones and males are in the simulation, but most of these events are still only names. Whoever writes the version 4 components should send exactly these.

`python3 Tools/story.py check` fails if a strain, a grade, a version 4 piece of gear, a skill or a grow problem is missing one of its lines. A new row in one of those tables lists what it still needs.

## How the room plays

Version 5 is "A room that feels lived in", done when a tester calls the room "my place" unprompted. So **no line in the game ever says it first**, and the check makes sure.

**People leave things.** Most of what makes the room Ash's comes from somebody. A scene brings each thing and sends `Room.Gift.<thing>`, the room puts it out, and looking at it plays Ash's `Inspect_<thing>`:

| Thing | Who and when | Only if |
| --- | --- | --- |
| `Folder` | Nadia, once she's loyal | `Customer.Nadia.Loyal` |
| `IndexCard` | Wren, once she's loyal | `Customer.Referral.Loyal` |
| `Tin` | Doreen, day 6 | She's friendly |
| `NameTag` | Denise, for taking the job, day 7 | `Story.Denise.Met` |
| `MitchCard` | Mitch, from day 8. It doesn't say which warehouse | |
| `Tomato` | Denise, in the first gear order from day 8 | `Story.Denise.Met` |
| `GhostDrawing` | Mom's box, day 9 | |
| `TobesClock` | Tobes, from day 9. It can be refused | |
| `VendingLabel` | Kai, from day 10 | He came for breakfast |
| `Wrench` | Lenny, from day 12 | Ash helped him or sent him home |
| `BusPhoto` | Lenny, from day 12 | Ash sold to him that night |

The ones that come at the door are in the room as soon as the line plays. Three are only promised by text, so they turn up later: the tomato is in the box Emmett brings for that order, and the name tag and Mom's box are inside the door the next morning.

A thing left in the room is never worth money and never does anything. That's the point of it.

**The room becomes theirs.** When enough of it is the player's own, the room sends `Room.Feels.Home` once. How much is enough is a number for a data table, set when the room is built. From then on, an `Inspect_` situation with a `_Home` version uses that one: *It came with the apartment. So did the stain* turns into *My mattress. My stain.* Regulars say `RoomNoticed` the first time something new shows through the gap.

**Mom calls.** `Mom_Text` on day 8 asks what the job is. The answer sets `Story.Mom.Job.Deliveries`, `.Service`, `.Plants` or `.NotSaid`. On day 13 the phone rings with a live call (`Mom_Call`, channel `Call`), and an hour after it she texts about whichever one it was. That evening, picked up or not, she has heard about the garden store if Ash works there (`Mom_GardenJob`). If Ash starts to come clean, she stops Ash and sets `Story.Mom.Knows`. In the moving-up ending each of the five has its own P.S. A player who tried to tell her gets two, and they agree with each other.

**The radio** has two stations and one set of stories. A bulletin is `News_Open`, two stories, the weather (`News_Dry`, `News_Rain` or `News_Storm`) and `News_Close`, which comes to about 20 to 30 seconds. Both stations need every story. The news can mention what the block has noticed (`News_TipLine`, after the flyer) and never what the player did. Which story plays when, the ads and the idents are in [Data/Radio](../Radio/README.md): every radio line here needs a row there. To read the two stations side by side, open [the radio script](../../docs/story/radio-script.md).

**The outage** sends `Power.Outage` and, when it's over, `Power.Restored`. Put it in the evening, while 4C's record is playing, because the best moment in it is the record stopping. Doreen's visit comes from `DT_HallVisits` (the cause `PowerOutage`), so she waits her turn if a customer is at the door. If a storm causes it, `News_Storm` that morning is the only warning.

**The job.** `Denise_Job` offers shifts at Potter's Row, ten to four. `Job.Accepted` starts them. A shift is skipped with one `Shift` thought, then `Summary_Shift`, and Denise texts `ShiftDone`, `ShiftMissed` or `ShiftTired`. She only asks for a day when nobody in `DT_HallVisits` is due at the door between ten and four, so a shift never costs the player a box, a repair or breakfast with Kai.

**What the summary says about the day.** One extra line at most, after the money and the plant. The first that happened wins: `SmokeAlarm`, `Outage`, `ShiftMissed`, `MomMissed`, `Gift`, `Shift`, `CookedMeal`.

**The small lines.** `Meal`, `Hungry`, `SmokeAlarm`, the `Street_` and `Footsteps_` thoughts, and `StickyNote` for notes in Ash's handwriting. Show a street or footsteps thought only when that sound is really playing, and each one rarely: the sound should do the work.

**Who you are.** The character card uses the Narrator's `WhoYouAre`, `WhoYouAreLater` and `PlayerNameRefused`, and the mirror uses `Inspect_MirrorChanged` after a change. No line describes the character, so none of them has to change with the look.

## How the endings play

Version 6 is "Ready to share", done when a stranger plays to an ending. So every run ends on a card, whatever the player did, and the check makes sure.

**Which ending.** `Demo.Ending.Caught` goes out the moment it happens, on any day. The others are decided in the morning, when the player wakes up, by the first of these that fits:

1. **None today:** the heat model picked the raid this morning (`WarningEnding`). The day plays on until the deputies come, and that's the ending.
2. **`Demo.Ending.Evicted`:** a rent has gone unpaid for more than `EvictionDaysLate` nights. With 3, a rent due on day 7 can still be paid through day 10, and the eviction is on the morning of day 11.
3. **None yet:** the last day (`DemoLengthDays` in `DT_GameRules`) isn't over, or a rent is late.
4. **`Demo.Ending.MoveUp`:** when the last day ended, every rent was paid, nothing was owed, and the jar held `MovingUpSavingsUSD` or more after the rent.
5. **`Demo.Ending.Stayed`:** everybody else.

So an ending normally comes the morning after the last day, once that day's visits, texts and rent are over. The jar is counted once, as the last day ends (`CashAtEnd` in the day's ledger), and `{JarAtEnd}` on the card is that number. Someone who is late with the last rent plays on for up to three more days, and what they earn in them keeps the apartment but doesn't buy the move.

`DemoLengthDays` 0 means there is no last day, as in version one and the full game. Then only the caught and evicted endings can happen, and nothing about moving up plays: no `MoveUp_Hint` scene, no `GoalMoveUp` and none of its summary lines.

**Once an ending starts, it's the only thing that happens.** The clock stops, and with it the plant, the rent, the orders and the heat, so nobody is raided on moving day. Every visit, text, call and note that hasn't come yet is called off, including the ones that start on that morning's `Time.Morning`. Only scenes that start from the ending's own events play. The light outside follows the scene notes instead of the clock.

**An ending waits for the player.** This game teaches people not to open the door, so an ending can't depend on it. With the clock stopped there's no limit on waiting:

- **At the door** (`End_MoveUp_Cousin`, `End_MoveUp_Pruitt`, `End_Stayed_Pruitt`, `End_Evicted_Door`), Mr. Pruitt keeps knocking. After the third time he says his lines through the closed door, and the choices still show. When he takes the keys, he takes them from under the door.
- **On the phone** (`End_MoveUp_Plumber`), it buzzes again every so often until it's read and answered.
- **Everything after that** plays whether or not anybody looks at the phone. A text that offers an answer doesn't wait for one.
- These four door scenes start from the ending's events, not from `DT_HallVisits`.

**What it takes is said once, in time.** The first `Rent.Paid` plays `MoveUp_HintPlumber` and puts `GoalMoveUp` on the goal list. The summary helps on the last two nights: `Summary_SavingsOnTrack` or `Summary_SavingsShort` the night before the last day, and `Summary_LastDay` on it.

**Moving up, in order.** Everything after the offer starts on `Story.MoveUp.Accepted` and plays in the table's order:

| What | Scenes | How it plays |
| --- | --- | --- |
| The offer | `End_MoveUp_Plumber` | The morning after the last day |
| Moving day | `End_MoveUp_Boxes`, then the goodbyes | Late afternoon at the end of the week. The player walks around while the texts and notes arrive one at a time. Looking at something plays its `_Leaving` line |
| The keys | `End_MoveUp_Pruitt` | When the last goodbye is in |
| The closing scene | `End_MoveUp_Window`, `End_MoveUp_Tease` | At the window. Its first line sends `Story.MoveUp.Window`, which starts the 39 seconds of music |
| The card | `End_MoveUp_Card` | Then the numbers, then `End_MoveUp_Wishlist` |

An `Inspect_` situation with a `_Leaving` version uses that one from the offer until the keys. Without one it falls back to `_Home`, then to the plain line. Everything a scene can leave in the room needs one, and the check says so.

**Staying, in order.** `End_Stayed_Pruitt`, whoever has something to say about it, then `End_Stayed_Mailbox`. That last moment is for everybody, and its first line sends `Story.Stayed.Mailbox`, which starts the music. Then `End_Stayed_Card`.

**The card's numbers** are the `EndCard_` rows of [`DT_ScreenText`](../UI/DT_ScreenText.csv), each named after a row of `DT_TrackedStats`. They come after the card's last line, on every ending. On the moving-up card the achievements that run earned follow, under `EndCard_Achievements`.

**The wishlist line** plays on the two endings where something went right, and only with `Feature.SteamPage` on, so not before the page is up.

**Without versions 3 to 5.** [The roadmap question](../../docs/proposals/roadmap-order.md) is whether version 6 comes straight after version 2. The endings work either way:

- Exactly one of two switches is on. `Feature.Front` is Plumber's front, from version 4. `Feature.ShortEnding` is for a demo without versions 3 to 5: it lets in Mr. Pruitt's cousin (`MoveUp_HintPruitt`, `End_MoveUp_Cousin`, `End_Stayed_PruittCousin`), a goodbye from each regular, and an R. who warns about the jar and not about a man to pay.
- `python3 Tools/story.py early` lists what that demo takes from version 6, table by table: scenes, single lines, screen words, settings, music and stats. If the early order is picked, those rows get Version 2 and the rest stay at 6. Its `DT_GameRules` row also needs `DemoLengthDays` and `MovingUpSavingsUSD`. The goal list only arrives in version 3, so until then `GoalMoveUp` needs a place on the screen, or the text from Mr. Pruitt has to be enough.
- The check plays all four endings both ways. It fails if one can miss its card, has two, or has something after it; if two scenes both start what comes next; if one ending sets off another; or if a line in the early demo names somebody who isn't in it. It reads the tables only: the rules above about the clock and the door are for the code.

## The story after an arrest

Stage 2 is where being caught stops ending the run. [The arrest and court story](../../docs/story/caught-story.md) says what happens and why, and every line is in [the arrest and court script](../../docs/story/caught-script.md). It has its own three tables, because `Version` only knows the demo. They work like the demo's three, with these differences:

- **Release** says which stage a row arrives in, as in every table past the demo. Somebody who arrives in demo versions 3 to 5, such as Mom, folds into stage 3, so her lines here are Stage3 and nothing in stage 2 leans on them.
- **Build** is `Smallest` for the first, four-week build of stage 2 and `Full` for the rest ([in what order](../../docs/design/after-the-arrest.md#10-what-to-build-and-when)). The `Smallest` rows make a whole story without the others.
- **bOnce:** a scene here plays again on a later arrest unless this is `True`. Each case is a new story, so clear every `Story.` flag these scenes send when the case closes. Making up with Doreen lasts: if `Story.Doreen.Thawed` is set, first set `Story.Doreen.Friendly` and clear `Story.Doreen.Cold`. An arrest while out on bail is the same case, so it clears nothing. The demo's own flags, such as `Story.Doreen.Friendly`, stay.
- **The stay-away list:** from the moment the player gets out until the case ends, somebody on it doesn't text, call or drop by. Skip any scene that opens with their `Text`, `Call` or `Door` line, except the ones that start on `Custody.Week.OnTheList`. The one phone call comes before there is a list. They can't be asked for a letter either.
- **Small events:** `WrongFile` and `OnTheList` play once in a run. If a small event has no scene left to play, draw another.
- **The signs:** `Case.Whisper.` plus a sign from the case file means play *one* scene, not all of them: the first in the table that fits, from somebody who's still around, that hasn't played for 28 days. Keep the day each one last played in the save. If none is left, nothing comes. `Car_Window`, `Records_Bill` and `Keen_Thought` wait for the player to look or for Mitch to leave. If that hasn't happened by bedtime, play the next one that fits. The rules also send `AskingAround` and `SameCarTwice` when there's no case, and nothing on screen may show the difference. With no case open, Doreen's three flags go by how things stand that day.
- **The search:** `Case.Search.Started` replaces `Heat.Raid.Started` while the case file is on. Then comes either the arrest (`Custody.Scene.Arrest` with `Arrest.Raid`) or `Case.Search.Empty`. `Deputy_Raid`, the evening one, belongs to the demo.
- **`Talk`** is one more channel: face to face, anywhere but the player's own door.
- **Speaker** is a row of `DT_CaughtCast` or `DT_Characters`. Nobody is in both.

In the full game, `Demo.Ending.Caught` starts the arrest instead of the end card. The rules in `Plugins/FeloniousSim` decide what happens, and events tell the story about it. The end of the script lists every event, when it comes, and what the dialogue sends back.

`python3 Tools/story.py check` reads these tables with the demo's, and then checks what only they have (`Tools/caught_story.py`): every row of the custody tables that stage 2 can reach has its scene or its lines, every event is one the game sends, a phone call opens with the words in `DT_PhoneCalls`, a ruling that says a line is out agrees with `DT_WeakSpots`, every sign the case file can send reaches a player who has no regulars left, no line of a sign that can be false gives it away, and every player gets something at every step, in both builds, on a first arrest and on a later one.

## The rival crews' story

Stage 3 brings the first rival crew. [The rival crews' story](../../docs/story/rival-story.md) says who they are and why, and every line is in [the rival crews' script](../../docs/story/rival-script.md). It has three tables of its own, like the arrest story, and they work like the demo's three with these differences:

- **Release** says which stage or update a row arrives in. The Pressers have whole scenes. The later crews only have single lines so far.
- **Standing** says how things have to stand between the crew and the player for a row to play. `Quiet`, `Deal`, `Trouble` and `Gone` are the four ways, and it's always exactly one of them. `Open` is any of the first three, and `Any` is all four. The end of the script says when each is true.
- **StartsOn and DaysLater:** the scene is due that many days after the event, or right away if DaysLater is 0.
- **Counting the days that things stand one way:** there are two ways to do it.
  - `Rival.Now.` counts them in a row. If things change, the count is thrown away, and it starts from nothing when they come back. The card three days before a deal runs out works like that.
  - `Rival.InAll.` counts them in all. A change only stops the count for a while. From its day on, the scene is due whenever things stand that way, until it has played. The first meetings with Pearl, Rory and Billie work like that, so somebody who keeps changing their mind still meets them.
- **OnlyIf, Unless and Standing** are looked at once, on the day the scene is due and before any other scene that's due that day plays. If they don't fit, that scene is gone until its event comes again. **Unless** names a flag that must not be set.
- **Place** is where a `Talk` happens. It waits there until the player comes by, for as long as its Standing and Unless still fit. Play one such conversation a day: Billie's first, because the player was asked to come or asked for it, and then the one that has waited longest. If one stops fitting before the player came, look again at every scene with the same StartsOn and DaysLater, except those that count days. That's how the jacket finds the player after a change of mind. A `Talk` with no Place goes straight on from the one before it.
- **Where the player lives:** `Rival.Home.Halcyon` is true while they still live in 4B, and `Rival.Home.Elsewhere` once they've moved. It's always one of the two, and a moment with a scene for one has a scene for the other.
- **Hours:** Billie's own talks at the dry cleaner's are on the step at the back, once it has closed. Everybody else is out front while it's open.
- **bOnce** is `True` for a scene that plays once in a run. The others play every time.
- **The number with no name:** Billie's texts come from `Unknown` on the phone until `Story.Billie.Named` is set. From then on the same thread is called what `ShownAs` says in her row of [`DT_PhoneContacts`](../Phone/README.md).
- **Single lines** have a Standing too. `Passing` is for walking by somebody the player has already met.
- **Speaker** is a row of `DT_RivalCast` or `DT_Characters`. Nobody is in both, and nobody is in `DT_CaughtCast` as well.

The rules in `Plugins/FeloniousSim` decide what the crew does, and events tell the story about it. The end of the script lists every one of them, and the two answers the dialogue sends back.

`python3 Tools/story.py check` reads these tables too, and then checks what only they have (`Tools/rival_story.py`): every moment is one the rules send and can come while things stand the way the scene needs, every crew has its boss, every regular has something to say about leaving, and the number a line says in words is the number in its table. Then it plays the story day by day. Everybody starts quiet, as they do in the real rules, and then stays small, signs or says no, in 4B or on Calder Street. It plays every change between those on every day, a player who changes their mind every few days for months, one who stays in for weeks, and a crew that folds. It fails if anybody misses one of the six things there are to find out.

## What the crew says

From Update 2 people work for the player. [The crew's story](../../docs/story/crew-story.md) says who they are, how to tell that one of them is about to leave, and what the game has to do, and every line is in [the crew script](../../docs/story/crew-script.md). Four tables:

- **`DT_CrewCast`** has a voice for each row of `DT_CrewHires`, with the same name (`Hire`), and three spare voices with `Hire` None for the second person of a kind.

  | Column | What it means |
  | --- | --- |
  | `DisplayName`, `ContactName` | What they're called, and their name in the phone. A spare voice's `DisplayName` is only a label for the script |
  | `Age` | The same as in `DT_CrewHires`. Empty for a spare voice |
  | `SlipsAfter` | How far their loyalty has to fall under where it started before they sound cold. Halfway from there to `QuitBelowLoyalty` counts too, if that comes first. 0 is never, which only an undercover officer has |
  | `WarmsAfter` | How far over it before they sound warm. 0 is never |
  | `Role`, `Voice` | Who they are and how they talk, for whoever writes the next line |
  | `Slips` | What changes in how they write once they've gone cold |

- **`DT_CrewScenes`** has two kinds of scene: meeting somebody you could hire (`Crew.Meet.` and the voice), and a favor that isn't work (`Crew.Favor.` and the voice). `bOnce` is False only for the spare voices, who speak for several people.
- **`DT_CrewLines`** has everything else. `Situation` says when. The end of the script lists them all.
- **`DT_CrewNames`** has first names for the people who get a spare voice.

To change a line, do the same as for [the demo's](#changing-a-line). `python3 Tools/story.py check` then checks what only the crew has (`Tools/crew_story.py`): everybody has a line for everything the rules in `Data/Crew` can do to them and none for what they can't, the first choice at a meeting is paying the week up front, and each person's habit is in every ordinary text and missing from the cold one. The habits are in `HABITS`, near the top of that file.

## Versions

Every row has a **Version** from 1 to 6: the version of the [demo plan](../../docs/demo/one-room-demo.md) that first needs it. Version one only needs the rows marked 1: the three regulars' texts and door lines, the haggle, the light bag, the rent reminder and the eviction screen. The game can skip any row above the version it's built as, so everything can be imported now.

## Words in braces

`{Rent}`, `{ProductName}`, `{Time}` and the rest are filled in when the line shows. `Tokens.csv` lists each one and where its value comes from, mostly the data tables in [Data](../). The numbers never live in the dialogue, so changing rent never means rewriting a line.

## Keeping lines translatable

The demo is in English, but the tables are ready for other languages. [Keeping the text translatable](../../docs/translation/README.md) has the reasons. While writing:

- **A row's name is its line's name tag.** Never rename a row, and never reuse one for a different line. Add new rows instead.
- **Whole sentences only.** A line doesn't continue from a button or from another line.
- **Write around plurals.** "Rent is due Sunday" needs none. If a line must say "3 days", use Unreal's form: `{DaysSurvived} {DaysSurvived}|plural(one=day,other=days)`.
- **Use the Note column** to say who's joking, and about what. A translator sees a list, not the scene.
- **A line may start with a token.** The game gives "a quarter" its capital letter when it starts a sentence, except for people who never use capitals, like Kai.

## Importing into Unreal

Each data table needs a row structure whose fields match the column names (the first column, **Name**, becomes the row name). The simulation plugin brings them, in [`StoryRows.h`](../../Plugins/FeloniousSim/Source/FeloniousSim/Public/Story/StoryRows.h): **Story Character Row** for `DT_Characters`, **Bark Row** for `DT_Barks` and **Story Scene Row** for `DT_StoryScenes`. The field types:

| Columns | Type |
| --- | --- |
| Line, Choice1, Choice2, Choice3, DisplayName, ContactName | Text |
| Scene, Speaker, Situation | Name |
| Channel | The Story Channel list (`EStoryChannel`) |
| Version | Integer |
| Role, Voice, Note | String |
| Next, Choice1Next, Choice2Next, Choice3Next, Event, StartsOn, OnlyIf, Day, Age | String, because these cells can be empty and an empty cell only imports cleanly into text. `StoryRowName` in the same file turns one into a Name |

Then, for each CSV:

1. In the Content Browser, open `Content/FeloniousActivity/Data/Story/` and click **Import**.
2. Pick the CSV, choose **DataTable** and the matching row structure. For `DT_StoryTags.csv`, pick **GameplayTagTableRow**.
3. Save. After changing the CSV, right-click the table and choose **Reimport**.

To make the event names real Gameplay Tags, open **Project Settings → Gameplay Tags** and add `DT_StoryTags` to **Gameplay Tag Table List**.

## Content rules

Every line here was checked against the [content rules](../../docs/content-rules.md). The build script checks what a script can: every character is 18 or older, every token exists, every choice fits on a button and no line uses an emoji the game font may not draw. The rest is on whoever writes the line:

- Players make their own character: a card in version 5, the full creator in version 6. Write `{PlayerName}` instead of Ash, and never give Ash a gender or describe Ash's looks. The build script catches the name.
- No real brands, places, agencies or people. The city is Corvale, the building is the Halcyon and the police are the Corvale County Sheriff's Office.
- Nobody, Ash included, gains anything from using product. Customers use off screen. Plumber's rule 5 says it out loud.
- The costs are shown, never preached: Lenny's sister, Mom's questions, the record in the caught ending.
- Growing tips stay at the level of what the game shows (droopy leaves, crispy tips), and police and street tactics stay at the level of news reports.
