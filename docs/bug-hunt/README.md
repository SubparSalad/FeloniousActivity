<!-- Made by Tools/bugs.py from the files in docs/bug-hunt/bugs/. Don't edit this page: add or change a bug file instead. -->

# Bug hunt

Every bug found in Felonious Activity so far: what went wrong, what was done about it, and what is still open.

[Home](../../README.md) · [Project status](../status.md) · [Roadmap](../roadmap.md) · [Patch notes](../patch-notes/README.md) · **Bug hunt** · [All docs](../README.md)

**[How each bug was fixed](fixes/README.md)** shows the code that was broken and the code that replaced it, in plain words.

| Part | What it is | Fixed | Still open |
| --- | --- | ---: | ---: |
| Browser prototype | The version the developer tests with on a phone or in a browser | 32 | 2 |
| Game rules | How plants, people, police and money behave. Most of these are for later versions, not playable yet | 74 | 23 |
| Saves | Keeping your game and opening it again | 35 | 6 |
| Art and sound | Models, pictures and sounds | 3 | 0 |
| Guides | The written guides and plans | 8 | 1 |
| Tools | The project's own scripts and checks | 35 | 7 |
| **All** | | **187** | **39** |

> [!NOTE]
> Nothing here was found by a player yet, because there is no build to play. These bugs were found by tests, by the bug checks and by the developer in the browser version. No fix has been tried in Unreal Engine.

## Still open

- **Game rules.** The check that refuses tables sending someone to your door while they're asleep or out has two gaps. It doesn't follow a wait past midnight, and it treats the minute a note is slid under the door as free. Today's rows are nowhere near either edge, but a later change to the tables could slip through, and the data check has the same gaps. *Found 23 December 2026.*
- **Game rules.** A customer who first turns up in demo version 2 says nothing at all after knocking and getting no answer. The other customers send a text about it, but none is written for this one, and the version 3 text for giving up is missing too. Tried with the selling code and the data tables. It can't be met before demo version 2. *Found 23 December 2026.*
- **Game rules.** Right after the light timer is changed, a photoperiod plant can start flowering without one unbroken night. Six dark hours, twelve lit and six dark count as a twelve-hour night, because the check joins the newest hour of the last day to the oldest one. On a steady timer it is right. Tried with the plant's own code in a small test. *Found 23 December 2026.*
- **Game rules.** Nobody is stopped twice within twelve hours, which is meant to keep one patrol from nagging you. It also covers a car that gives a new reason. A player who gets stopped empty on purpose (about $35 in tickets) and then drives the load was stopped in 0 of 500 nights, past 36 patrols that each saw a suspect's known car speeding with its lights off; without the first stop it was stopped in all 500 and lost everything. Which reasons should break the twelve hours is the developer's choice, so nothing was changed. These are the traffic stops of the first update, which aren't in the game yet. *Found 23 December 2026.*
- **Game rules.** At the laundromat, the seller never says "Over" about a week's page that added up when it was written, even after more cash goes through the till another way and the week no longer adds up. The seller talks as if the page were only close to the line, while the week waits for the investigator. Tried with the laundromat's own code in a small test. The laundromat belongs to stage 3 and isn't in the game yet. *Found 23 December 2026.*
- **Saves.** While a player's own game is trying to join a friend's game, nothing it does is saved, and nothing says so. The save code refuses every write while Unreal calls the world a client, and Epic's own bug list (UE-274620, for 5.6) says Unreal already does that for a world whose join is still connecting. If the join then fails or is cancelled and the player carries on alone, what was written in those seconds is gone for good, while anything that saves its whole state again later catches up. In the proof a sale made during the join keeps its cash after a restart and has its bag back on the shelf. Shown on stand-in headers with the daily Unreal check's save harness, last on main of 23 December 2026. Not tried in Unreal, and whether 5.9 still answers "client" there needs a real build. Joining comes with stage 3, so nobody can meet it yet. *Found 23 December 2026.*
- **Tools.** Renaming a row that the repository's scripts look up by name, such as `PayInFull`, `PublicDefender` or `KeepYourSide`, gets past the data check, and the repository check then ends in a Python error instead of saying which row is missing. *Found 23 December 2026.*
- **Game rules.** Someone on your crew asks for a raise. Teach them two levels before you give it, so that they are still underpaid after the raise, and you can take it back without the charge that is meant to stop that trick. Tried with the crew's own code in a small test. This is the crew of Update 2, which isn't in the game yet. *Found 23 December 2026.*
- **Browser prototype.** In the browser prototype, somebody playing by keyboard who picks up the phone with no order on the screen to answer ends up nowhere: no button has the keyboard, and Enter does nothing until they press Tab. The phone puts the keyboard on its highlighted button, and then the only one is the hidden "Next text" button. Tried in Chrome with the keyboard alone, with the page running on a PC build of the game. *Found 23 December 2026.*
- **Saves.** The phone forgets after loading. Open orders come back, but texts you already answered, the rent reminder and "rent taken" are gone, and nothing remembers which texts you had read. They are sent once and never saved. ([more](https://github.com/SubparSalad/FeloniousActivity/pull/224)) *Found 23 December 2026.*
- **Tools.** `Tools/package-game.sh` ends in "HOME: unbound variable" where the home folder setting (HOME) isn't set, even with UE_ROOT pointing at Unreal, unless BUILDS_DIR is set too. It doesn't say which setting it needs. Tried on a copy of the project with stand-ins for Unreal and the project file. It can't be met until the Unreal project is in the repository, in stage 1. *Found 23 December 2026.*
- **Tools.** Started through a link (a shortcut made with `ln -s`), `Tools/package-game.sh` and `Tools/test-unreal.sh` stop at once with "unreal-env.sh: No such file or directory". The scripts that open and build the project follow the link to their real folder and don't. Tried with links to copies of the scripts. *Found 23 December 2026.*
- **Saves.** If one file of another copy of the same run lands in the save folder on its own (copied by hand, or by a sync program that moves one file at a time) and that file is the list of latest changes, the game can apply the other copy's changes on top of this one's: cash from one moment, bags from another. It only happens when the other copy's change numbers happen to follow on from this one's. Every other mix of files that was tried loads as a moment the run really had. Tying the list of changes to the save file it belongs to would close it. ([more](https://github.com/SubparSalad/FeloniousActivity/pull/224)) *Found 23 December 2026.*
- **Guides.** A friend who joins while a door stands open will see it swing open and hear it once more, as if somebody had just used it, and the front door's chain clanks. Joining a running game comes with stage 3, so nobody can meet it yet. The multiplayer plan now lists it with the way to fix it. Reasoned from how Unreal sends a door's state, not tried there. *Found 23 December 2026.*
- **Game rules.** Putting street money into the bank is noticed, but not by how much. With the real tables, one deposit of $13,200, one of $270,000 and one of $5,000,000 each end as the same evidence: one bank report and four letters about your lifestyle, a case strength of about 42. The same $270,000 paid in at $9,000 a day does worse, at 55. So the safest way to clean any amount is one giant deposit, and a front business is never needed. How evidence should grow with the amount is the developer's choice, so nothing was changed. This is the bank of the front businesses, which isn't in the game yet. *Found 23 December 2026.*
- **Game rules.** Someone on your crew counts as paid on paper, with a real job, by how their last payment was made. Pay a week's $1,240 as $1,239.99 in cash and one cent through payroll, and they are on payroll for one cent of tax instead of $99.20: they talk no more than somebody with a real job, though nearly all of it came in an envelope. The rule that rounds payroll tax up closed paying in tiny pieces, not this. A fix has to remember how the whole week was paid, which is one more thing in the save, so it is left for its own job. This is the crew of Update 2, which isn't in the game yet. *Found 23 December 2026.*
- **Game rules.** At exactly the night noise limit the neighbor knocks on the wall, though no heat is added, and a sign must never show without its heat. A hair louder gives both, a hair quieter neither. No machine is rated at the limit today (the nearest are 35 and 44 decibels), so nobody would see it yet. *Found 23 December 2026.*
- **Game rules.** When something harvests the plant at the very moment the pot says it is ripe, the rest of that hour's news still follows, so an empty pot can say it is thirsty or hungry once. From the next hour on it is quiet. Nothing in the demo harvests that way yet. *Found 23 December 2026.*
- **Tools.** The dialogue check (`Tools/story.py`) passes a line about a plant problem that doesn't exist, such as a made-up `Trouble_` line, when the line is on the wrong channel for its kind, so it never plays and nobody is told. The check caught this before it was changed to read the real list of plant problems. Tried on a copy with a made-up line, before and after that change. Read from the code, a wrong speaker gets through the same way. *Found 23 December 2026.*
- **Game rules.** Nobody is thrown out of a place while they're locked up: a notice waits until you've been home two weeks (eight for a place on a loan). Every booking starts that wait again, even a single night in the cells. In a two-year run with the real tables, a player who paid for a rented place once and was booked every 13 days was never thrown out and owed $136,375 that nobody collected; one who was never booked lost a place on a loan after 92 days, and kept it for the whole two years with a booking every 55 days. A fix has to choose a rule, such as letting each notice wait for a lock-up only once, so it is left for the developer. These are the places of the later updates, which aren't in the game yet. *Found 23 December 2026.*
- **Game rules.** During a traffic stop the rules look again at what you carry with every answer you give, instead of going by what was there when the lights came on. Twenty grams in a jacket were found in 500 of 500 stops; moved to the trunk after the first answer, in 140 of 500. Whether a player can reach the trunk during a stop is up to the room side, so this is written down for when it is built: either the stop remembers the load it began with, or moving things during a stop is itself seen. These are the traffic stops of the first update, which aren't in the game yet. *Found 23 December 2026.*
- **Game rules.** Heat's report for an hour says the level an hour ago, but reads it after that hour's sales and visitors were counted. So when a sale at the door raises the level, the report shows no change to react to. Nothing reads it yet. *Found 23 December 2026.*
- **Game rules.** A lamp whose best distance is far below zero is accepted. The plant under it soon holds numbers no save can hold, and then the pot stops saving and says so. It takes a wrong number in a lamp's settings, so it can't happen in play. *Found 23 December 2026.*
- **Game rules.** In long test runs, paying one early tax settlement could keep the money investigator from ever coming back for the next forty weeks, even with heavy unexplained spending. The cause is not found yet. The investigator is switched off until a later stage. *Found 23 December 2026.*
- **Game rules.** With heat switched off, as in version one, an inspection can still be ordered and its day comes, and a power bill over the limit says it added heat when it added none. Nothing in version one asks for either, so nobody would see it today. *Found 23 December 2026.*
- **Game rules.** The run's record of the highest heat level can sit one level above anything the game ever showed. The hour's smell and light leaks are counted at full strength, before the hour's fading. Only the save reads the record so far. *Found 23 December 2026.*
- **Saves.** A run that gets its heat part way through starts heat's clock at 7 on day 1, whatever day the run is on. That happens when a save holds no heat yet or its heat can't be read. From then on late visits don't count as night visits, mornings come at the wrong hour and an inspection is dated in the past. Still open: starting heat needs to be told the run's own time. *Found 23 December 2026.*
- **Game rules.** Heat can sag by up to two fifths and climb back with nothing changed in the room. It happens when a cause of heat is set to linger for weeks: the list of marks fills, the oldest are merged into one, and that one runs out all at once. Today's numbers never fill the list (smell lasts five days), so it only shows if a cause is tuned to last much longer. *Found 23 December 2026.*
- **Saves.** A pot that has stopped saving (its saved plant couldn't be loaded, or a number in it got too big for a save) refuses to be harvested and says why in red, but Can Harvest still says yes. A prompt built on it offers a cut that does nothing. The tray does the same: it shows its grams and gives none. *Found 23 December 2026.*
- **Browser prototype.** While a customer haggles over a bag bigger than they asked for, with a right-sized one still on the table, a text for that bigger size shows no "not enough bud" warning, though the sale will leave nothing to fill it. The page is not told which bag is on offer. *Found 23 December 2026.*
- **Game rules.** A skill table gives experience for reading a grow guide (`Book_GrowGuide`), but nothing in any table offers that book, so the experience could never be earned. *Found 23 December 2026.*
- **Game rules.** The front businesses and the rival crew each use one row of dice for what the world does and for what you do, so a free action of yours moves the world's next roll. Load a save, fold one sheet at the laundromat, and who comes in on Monday, what breaks or the news changed in 12 of 40 saves. Load the save from the morning a rival crew plans a move, spread a story first, and the move was never planned in 46 of 51. The selling rules promise that a reload can't re-roll anything, and these two don't keep it. The fix is a second saved row of dice in each, which changes the save, so it needs its own job. Neither is in the game yet. *Found 23 December 2026.*
- **Game rules.** When an inspection is ordered late in the morning, as the rival crew's is at 10, the police flyer comes under the door a day before the inspection notice, and the notice leaves one day to get ready instead of two. The inspection that heat sets off by itself, at 7, is fine. Full game only. *Found 23 December 2026.*
- **Game rules.** The game accepts any amount of feed. Feeding a plant an enormous amount twice makes its feed infinite, the next big watering turns it into not a number, and the save then refuses the pot. *Found 23 December 2026.*
- **Tools.** If a data table's place is taken by a folder, or by a link that points to itself, the data check ends in a Python error instead of naming the file and saying what is wrong. *Found 23 December 2026.*
- **Saves.** Quit with a customer at your door and load again: the order is still open and can still be sold to or sent away, but nothing tells the room to show somebody in the hallway. The knock is announced once, when it happens, and not again after loading. It will show as soon as the hallway figure is built the way the build weeks describe, so the figure has to be put there from the open orders when the room starts. ([more](https://github.com/SubparSalad/FeloniousActivity/pull/224)) *Found 23 December 2026.*
- **Tools.** A bail condition in `Data/Custody/DT_Conditions.csv` can start at or after the hour it ends and pass the data check and every other repository check, and the game then won't load the custody tables. *Found 23 December 2026.*
- **Game rules.** Clean money can look unexplained. Take cash out of your bank and spend it where people see it, and the money meter counts it as cash you cannot explain, so it can put a lifestyle flag in your case file, and the money investigator can send a letter about it. The bank's own records should explain it. This is the bank of the front businesses, which isn't in the game you can play today. *Found 23 December 2026.*
- **Tools.** The `BondReady` phone call in `Data/Custody/DT_PhoneCalls.csv` can take more than 100 percent off the bail and pass every repository check, and the game then refuses to load the custody tables. *Found 23 December 2026.*

## Fixed on 23 December 2026 (106)

**Browser prototype**

- [A bag of the wrong size was handed over without a word](fixes/browser-runs.md#a-bag-of-the-wrong-size-was-handed-over-without-a-word)
- [A continued run always opened at the closet](fixes/browser-runs.md#a-continued-run-always-opened-at-the-closet)
- [A full device hid the run it was still holding](fixes/browser-runs.md#a-full-device-hid-the-run-it-was-still-holding)
- [A pour started with a key kept going after you left the pot](fixes/browser-controls.md#a-pour-started-with-a-key-kept-going-after-you-left-the-pot)
- [A session log's label could hold any characters](fixes/browser-runs.md#a-session-logs-label-could-hold-any-characters)
- [Enter on the end-of-day card quit instead of waking you up](fixes/browser-controls.md#enter-on-the-end-of-day-card-quit-instead-of-waking-you-up)
- [Full storage lost progress while the page said your run was saved](fixes/browser-runs.md#full-storage-lost-progress-while-the-page-said-your-run-was-saved)
- [Holding a key down counted as many presses](fixes/browser-controls.md#holding-a-key-down-counted-as-many-presses)
- [Large text pushed the scale's buttons off the screen](fixes/browser-controls.md#large-text-pushed-the-scales-buttons-off-the-screen)
- [One damaged value left the page on Starting for good](fixes/browser-runs.md#one-damaged-value-left-the-page-on-starting-for-good)
- [Tab reached the room behind the pause screen](fixes/browser-controls.md#tab-reached-the-room-behind-the-pause-screen)
- [The Decline button ran off the side of the order card](fixes/browser-controls.md#the-decline-button-ran-off-the-side-of-the-order-card)
- [The phone let you promise bud you didn't have](fixes/browser-runs.md#the-phone-let-you-promise-bud-you-didnt-have)
- [The summary promised a harvest from a plant that had died](fixes/browser-runs.md#the-summary-promised-a-harvest-from-a-plant-that-had-died)
- [When the seeds ran out, nothing said so](fixes/browser-runs.md#when-the-seeds-ran-out-nothing-said-so)

**Game rules**

- [A bag the scale read as right was marked light](fixes/growing.md#a-bag-the-scale-read-as-right-was-marked-light)
- [A deputy sent even those meant to stay back to the stairs](fixes/police.md#a-deputy-sent-even-those-meant-to-stay-back-to-the-stairs)
- [A door path with no real length gave a nonsense walk time](fixes/people-and-words.md#a-door-path-with-no-real-length-gave-a-nonsense-walk-time)
- [A giant deposit could wrap the bank balance below zero](fixes/money.md#a-giant-deposit-could-wrap-the-bank-balance-below-zero)
- [A lamp swapped during a long skip wasn't noticed](fixes/growing.md#a-lamp-swapped-during-a-long-skip-wasnt-noticed)
- [A lamp switching every six hours made a plant flower](fixes/growing.md#a-lamp-switching-every-six-hours-made-a-plant-flower)
- [A manager who never worked still did the whole job](fixes/money.md#a-manager-who-never-worked-still-did-the-whole-job)
- [A raise given and taken back beat giving no raise at all](fixes/money.md#a-raise-given-and-taken-back-beat-giving-no-raise-at-all)
- [A regular who almost never orders texted every day](fixes/people-and-words.md#a-regular-who-almost-never-orders-texted-every-day)
- [A ripe plant with no buds could be cut for an empty batch](fixes/growing.md#a-ripe-plant-with-no-buds-could-be-cut-for-an-empty-batch)
- [A sentence with no end could cost you your place](fixes/police.md#a-sentence-with-no-end-could-cost-you-your-place)
- [A visitor on the way gave up at the first knock](fixes/people-and-words.md#a-visitor-on-the-way-gave-up-at-the-first-knock)
- [A wrong table row could have turned street cash clean](fixes/money.md#a-wrong-table-row-could-have-turned-street-cash-clean)
- [An empty pot went on growing after the harvest](fixes/growing.md#an-empty-pot-went-on-growing-after-the-harvest)
- [Changing the wake-up hour gave a save two mornings, or none](fixes/police.md#changing-the-wake-up-hour-gave-a-save-two-mornings-or-none)
- [Cutting a wage to one cent made firing cost five cents](fixes/money.md#cutting-a-wage-to-one-cent-made-firing-cost-five-cents)
- [Every guest's computer grew a plant of its own](fixes/growing.md#every-guests-computer-grew-a-plant-of-its-own)
- [Guests ran their own drying tray and money](fixes/growing.md#guests-ran-their-own-drying-tray-and-money)
- [Heat picked up after midnight was on no day's summary](fixes/police.md#heat-picked-up-after-midnight-was-on-no-days-summary)
- [Lenny's years on the buses didn't add up](fixes/people-and-words.md#lennys-years-on-the-buses-didnt-add-up)
- [Nadia blamed all weak bud on the day it was cut](fixes/people-and-words.md#nadia-blamed-all-weak-bud-on-the-day-it-was-cut)
- [News from the pot arrived before the plant's new look](fixes/growing.md#news-from-the-pot-arrived-before-the-plants-new-look)
- [One plant could fill two drying trays](fixes/growing.md#one-plant-could-fill-two-drying-trays)
- [Paying wages a few cents at a time cost no tax](fixes/money.md#paying-wages-a-few-cents-at-a-time-cost-no-tax)
- [Signing a deal and breaking it cancelled every rival move](fixes/money.md#signing-a-deal-and-breaking-it-cancelled-every-rival-move)
- [The bus stop's description got the checkpoint backwards](fixes/people-and-words.md#the-bus-stops-description-got-the-checkpoint-backwards)
- [The day-length choices left out the full demo's own day](fixes/people-and-words.md#the-day-length-choices-left-out-the-full-demos-own-day)
- [The jeweler's scale was held to one decimal place](fixes/growing.md#the-jewelers-scale-was-held-to-one-decimal-place)
- [The midweek deal would have shown the wrong day](fixes/people-and-words.md#the-midweek-deal-would-have-shown-the-wrong-day)
- [The neighbor's follow-up visits came hours late](fixes/people-and-words.md#the-neighbors-follow-up-visits-came-hours-late)
- [The police could knock before the inspection notice went up](fixes/police.md#the-police-could-knock-before-the-inspection-notice-went-up)
- [The scale showed buds that had already left the jar](fixes/growing.md#the-scale-showed-buds-that-had-already-left-the-jar)
- [The words about ripeness and moldy bags were wrong](fixes/growing.md#the-words-about-ripeness-and-moldy-bags-were-wrong)
- [Three lab texts disagreed with their own numbers](fixes/people-and-words.md#three-lab-texts-disagreed-with-their-own-numbers)
- [Two huge piles of cash counted as no cash at all](fixes/money.md#two-huge-piles-of-cash-counted-as-no-cash-at-all)
- [Two loopholes let extra street money through the laundromat](fixes/money.md#two-loopholes-let-extra-street-money-through-the-laundromat)
- [Two of Plumber's lines shared one name](fixes/people-and-words.md#two-of-plumbers-lines-shared-one-name)
- [Wren was said to knock later than the game ever lets her](fixes/people-and-words.md#wren-was-said-to-knock-later-than-the-game-ever-lets-her)
- With two players, one player's arrest was done to the whole room: it sent away the customer the other player was serving and cancelled tonight's order, though somebody was still home. Now, when the rules are told somebody is still home, the customer at the door or haggling stays, and so do today's orders that were already texted, and those customers aren't scared off. An arrest before the day's texts go out still costs that day's orders, because every regular holds off while somebody is inside. The jar, the bags, the regulars who hold off and the rent are still shared and still taken or changed as before: who pays for an arrest is an open choice in the multiplayer plan. Co-op with arrests comes with stage 3.
- The accountant and the tax settlement took money even when the case had already gone cold, so a player could pay for nothing. Both now need the case to be open. The investigator is switched off until a later stage.
- Takings a front business declared that it could never have earned still counted as honest pay, so padding the books also hid spending from the money investigator. Only takings the business could have earned count now. The investigator is switched off until a later stage.
- After an arrest, the money investigator ignored everything spent for the rest of that day, and a settlement or spending flag from before the arrest could come back. Now only the money the case went to court over is set aside. The investigator is switched off until a later stage.
- The money investigator could be fooled in three ways: paying from old savings let new dirty spending pass as settlement money, repeated one-night arrests renewed the whole answer time, and one shop's padded books could eat another shop's honest pay. All three are fixed. The investigator is switched off until a later stage.
- Settling a later tax letter also removed an earlier net worth analysis the investigator had already filed, so a player could clear a finding by paying for the next letter. Settling now takes only the money meter's spending flags, never a filed analysis. The investigator is switched off until a later stage.
- A regular used to take every moldy free sample handed over in one visit, twelve of twelve. Now they take one. They take no other while it's still going to make them sick, or while they remember that it did. Samples belong to demo version 3, which can't be played yet.
- With two players, one sealed bag could be paid for twice. A customer who makes a counter-offer is remembered with the bag's numbers, not the bag, so the same bag could go to the next customer at the door while the first was still thinking, and both paid. Now no bag can be offered to anyone else until the waiting customer is answered. The bag itself is still shared: the game rules don't take it out of the room, so the Unreal hand-over, not built yet, must hold it while a customer thinks, as the browser game does.
- After eviction, when the run is over, another part of the game could still change what a customer remembers and how much they trust you. Now nothing new is recorded.
- When the jar dried out or was burped while buds sat on the scale, adding or taking a pinch worked from the old weight, so the pan could show more than there was. Now the scale catches up with the jar before every pinch.

**Saves**

- [A bag with a made-up grade stopped the cash and orders loading](fixes/saves-damaged.md#a-bag-with-a-made-up-grade-stopped-the-cash-and-orders-loading)
- [A giant lamp number made the saved plant impossible to load](fixes/saves-damaged.md#a-giant-lamp-number-made-the-saved-plant-impossible-to-load)
- [A harvest made as the level started could be wiped away](fixes/saves-lost.md#a-harvest-made-as-the-level-started-could-be-wiped-away)
- [A new run after an eviction could bring the old run back](fixes/saves-lost.md#a-new-run-after-an-eviction-could-bring-the-old-run-back)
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
- [Continue would have been offered with nothing to continue](fixes/saves-lost.md#continue-would-have-been-offered-with-nothing-to-continue)
- [The game saved numbers too big for it to load again](fixes/saves-damaged.md#the-game-saved-numbers-too-big-for-it-to-load-again)

**Art and sound**

- [Doreen's podcast played while Doreen was out](fixes/guides-and-art.md#doreens-podcast-played-while-doreen-was-out)

**Guides**

- [A friend would not have seen the curtains open](fixes/guides-and-art.md#a-friend-would-not-have-seen-the-curtains-open)
- [A friend's end-of-day card would have shown the day before](fixes/guides-and-art.md#a-friends-end-of-day-card-would-have-shown-the-day-before)
- [A friend's lamp could have slid up as the game started](fixes/guides-and-art.md#a-friends-lamp-could-have-slid-up-as-the-game-started)
- [The list of data tables had fallen behind the tables](fixes/guides-and-art.md#the-list-of-data-tables-had-fallen-behind-the-tables)
- Build week 7 said that swapping the plant's model puts its own materials back. It doesn't: the materials set on the old model stay, slot for slot, so the leaf material could land on the wrong part of the next model. The guide now clears them after every swap. Nobody has tried the new steps in the editor yet.
- Build week 7 never said to tick Two Sided on the plant's leaf material. The leaves are flat sheets, so from one side they would have been gone. The step is in the guide now, with a check from above and from below.

**Tools**

- [A build for others could come from code that was never pushed](fixes/checks-and-scripts.md#a-build-for-others-could-come-from-code-that-was-never-pushed)
- [A patch note line with no empty line above it went missing](fixes/checks-and-scripts.md#a-patch-note-line-with-no-empty-line-above-it-went-missing)
- [A percent sign in a folder name broke the app launcher](fixes/checks-and-scripts.md#a-percent-sign-in-a-folder-name-broke-the-app-launcher)
- [A skipped tool test was counted as passed](fixes/checks-and-scripts.md#a-skipped-tool-test-was-counted-as-passed)
- [A spreadsheet cut cells in two and the check blamed a comma](fixes/checks-and-scripts.md#a-spreadsheet-cut-cells-in-two-and-the-check-blamed-a-comma)
- [Ctrl-C didn't stop the balance sweep or the long game](fixes/balance-tools.md#ctrl-c-didnt-stop-the-balance-sweep-or-the-long-game)
- [Ctrl-C left the compilers running](fixes/balance-tools.md#ctrl-c-left-the-compilers-running)
- [Gathering a release could empty or double the changelog](fixes/checks-and-scripts.md#gathering-a-release-could-empty-or-double-the-changelog)
- [Killing the tool tests left their helper programs running](fixes/checks-and-scripts.md#killing-the-tool-tests-left-their-helper-programs-running)
- [One stray comma could cut the list of made art short](fixes/checks-and-scripts.md#one-stray-comma-could-cut-the-list-of-made-art-short)
- [Scripts ended in an error dump instead of saying what was wrong](fixes/checks-and-scripts.md#scripts-ended-in-an-error-dump-instead-of-saying-what-was-wrong)
- [Swapped plant stages or grades would have passed every check](fixes/checks-and-scripts.md#swapped-plant-stages-or-grades-would-have-passed-every-check)
- [The changelog check vouched for what it never compared](fixes/checks-and-scripts.md#the-changelog-check-vouched-for-what-it-never-compared)
- [The example report named a log that was deleted as the script ended](fixes/balance-tools.md#the-example-report-named-a-log-that-was-deleted-as-the-script-ended)
- [The long game said it had written a page that wasn't there](fixes/balance-tools.md#the-long-game-said-it-had-written-a-page-that-wasnt-there)
- [The long game showed the bank too much pay](fixes/balance-tools.md#the-long-game-showed-the-bank-too-much-pay)
- [The repository check passed without checking anything](fixes/checks-and-scripts.md#the-repository-check-passed-without-checking-anything)
- [The save tests in the editor never read the journal](fixes/checks-and-scripts.md#the-save-tests-in-the-editor-never-read-the-journal)
- [Two logs could share a walk page, and one replaced the other](fixes/balance-tools.md#two-logs-could-share-a-walk-page-and-one-replaced-the-other)
- [Unreal scripts started through a link lost their settings](fixes/checks-and-scripts.md#unreal-scripts-started-through-a-link-lost-their-settings)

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
