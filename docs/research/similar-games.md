# Similar games: what sells, what players say, and the gaps we can fill

*Researched on 21 December 2026. How the games play and the open source part were added on 23 December 2026. Every link was opened on the day its part was written.*

**The short version.** One game, Schedule I, earns more than 70% of the money made by crime games on Steam, and the games that copy it flop. The crime games that do well each own a different hook: the cop's side (The Precinct), co-op break-ins (Crime Simulator), laundering by hand (Cash Cleaner Simulator), or a pizza shop with favors out back (I Know a Guy). No game makes **a case that builds against you** the center of play, and no game lets **getting caught open new play**. Those two gaps line up with what Felonious Activity already plans, so they should lead how we describe and market it.

This builds on [Outside ideas and suggestions](https://claude.ai/artifact/3U6qgjL9cwvhxiCHgiuFzx) (ideas O1 to O46, which became #95 to #140 in the [design doc](https://claude.ai/artifact/Ptj1GLUosdvbepAJHhhn6y)). That research covered what Schedule I players ask for and lessons from games outside the genre. This one covers the market itself: who the competitors are, what they charge, how they sold, what reviews praise and complain about, and where the openings are. Numbers like #27 are idea numbers in the design doc.

## Ideas to pick from

*Added on 23 December 2026. Nothing here is built or decided. Tell Claude the numbers you want, such as "D1 and D4".*

Two days after the market study below, this page got two new parts: [how the closest games play](#how-the-closest-games-play), minute by minute, and [open source](#open-source-what-we-can-use-and-what-we-can-only-learn-from) games and plugins with their licenses. This list is what they add up to.

**The main finding: the plan already answers most of what these games get wrong.** The stash jar, the room that teaches, saves that write every change, sleeping through quiet stretches and the ten [worked-out mechanics](../mechanics/README.md) cover the big lessons. So the list is short. It holds only what is new, or what argues for moving something.

**Which games.** "Schedule 1" is Schedule I by TVGS. "I Know A Guy" was taken to be *I Know a Guy: Shady Life Simulator* by Bunch'o'Nerds, a pizza shop with shady favors out back (Steam, 2026). Our searches found no other game by that name.

**How to tell a fact from a guess.** In the two new parts, every claim carries a tag:

- *(maker says)*: the developer or the store page
- *(source says)*: an open source project's own repository, license file or docs
- *(press)*: reviews, guides and news
- *(players say)*: user reviews, forums and review summaries
- *(our guess)*: our own reading, not a fact

Every idea in this list is *(our guess)*: a lesson we drew from those findings. The "where it comes from" column links to the finding.

**What was left out on purpose.** Only public pages were used: store pages, press, guides, review summaries, and open source projects' own files. No decompiled, leaked or datamined code or numbers, and no mods built from them. Every idea is a lesson about how play works. None copies another game's names, characters, text, art, missions or map.

### For the one-room demo

| | Idea | Where it comes from | What the plan already has | Size |
| --- | --- | --- | --- | --- |
| D1 | **Make an exact bag a skill.** Bring [Bud by bud](../mechanics/01-bud-by-bud.md) into version one, so hitting the weight is something you get better at. | Schedule I's most praised steps are small hand games with timing. Its least liked step is "put it in and press a button" ([praise and complaints](#schedule-i-how-it-plays)). | Feature 10 makes exact, light and heavy bags. Bud by bud is marked "version one (optional) or version 4". | 3 to 5 days, by its own page |
| D2 | **Let the customer's reaction say how your price landed.** One line after they pay: a quick yes means you could have asked more, a sigh means you were at their limit. | A Schedule I reviewer felt "a constant worry that I'm undervaluing my own product" ([customers](#schedule-i-how-it-plays)). | Feature 13: each regular pays, haggles once or leaves. | A few rows in the order text table and one rule |
| D3 | **Watch for the haggle getting "solved".** At the fun check, note whether a tester starts every sale with a silly price to find the limit. If they do, pull a little memory forward from [M7](../mechanics/07-regulars-keep-a-diary.md). | In Dealer's Life 2, wild offers cost nothing, so the reviewer stopped reading the customers ([Dealer's Life 2](#dealers-life-2-a-haggling-game-to-learn-from)). | A silly price sends them away, but in version one regulars forget yesterday. | One line on the playtest sheet. No build |
| D4 | **Orders that ask for different weights.** Odd amounts make the scale worth using. | In Schedule I, haggling mostly starts because an order does not fit the pack you carry ([customers](#schedule-i-how-it-plays)). Our scale bags any weight, which only shows if orders vary. | Order texts come from a data table. | Data rows only |
| D5 | **Try Cog for the debug room.** Free debug windows for abilities, tags, cheats and time, where cheats run on the server. | [Open source, part A](#a-plugins-and-samples-we-could-put-in-our-unreal-game). MIT license, so it can ship with a credit line. | The [debug room](../guides/debug-room.md) with its typed `fa.` commands. Cog would add windows you click, on top of those, not replace them *(our guess)*. | Half a day to see if it builds on Linux with 5.9 |
| D6 | **Hold our plant model against two small open ones.** Read them, write down differences, copy nothing. | Space Station 14's plant holder and the Luanti farming mod ([part B](#b-open-source-games-to-learn-the-approach-from)). | Our growth model and its 100-day test. | An hour or two of reading |

**These confirm choices already made.** No action needed.

- *The first sale on day 1, from the stash jar.* Schedule I's guide promises a first sale "within an hour", and fills the wait with picking up trash.
- *The room teaches, one thing at a time.* Some Schedule I players find its tutorial unclear and its early game slow.
- *Saves that write every change.* Lost saves are among Schedule I's top complaints. Both reference games save by hand at an object in the world (an intercom, a bed). Ours writes each change as it happens and tidies up when you sleep.
- *No police in version one.* Schedule I's curfew is the part players call tedious. Police are worth doing properly in version 2, not quickly now.

### Traps to avoid

1. **A rule that binds only the player.** Schedule I's curfew arrests you on sight while everyone else walks free at night ([police](#schedule-i-how-it-plays)). When police arrive in version 2, the world should follow each rule too.
2. **A clock that cuts off a deal.** Schedule I has to hold the night at 4 AM while deals are booked. Rent and day's end should never land in the middle of a sale.
3. **Hidden dice.** I Know a Guy shows the odds before a risky order ([favors](#i-know-a-guy-how-it-plays)). If chance ever decides something for us, show it first.
4. **Two jobs at once for one player.** The one listed complaint about I Know a Guy is running both sides alone. A knock should not land on a plant emergency in the first days.
5. **Automating the fun away.** Schedule I hands its hand games to hired workers, and players say it "loses steam" ([growth](#schedule-i-how-it-plays)).
6. **Crypto as the shady money.** I Know a Guy pays its shady side in an in-game cryptocurrency. Our [content rules](../content-rules.md) say no. Dirty cash does the same job.
7. **Sample code in a public repository.** Epic's own samples (Lyra, Cropout) may ship inside our game, but Epic's terms bar sharing them as source with outsiders ([license guide](#c-license-guide-for-our-case-plain-words-not-legal-advice)). Same rule as bought assets: go private first.

### For later versions

| | Idea | Where it comes from | Fits |
| --- | --- | --- | --- |
| L1 | **Night pays more and risks more.** | Schedule I and Drug Dealer Simulator 1 both pay extra for night deals. | Version 2 |
| L2 | **Suspicion as a ladder that climbs and comes back down:** calm, noticing, suspicious, searching. | The Dark Mod's guard states (learn only, GPL). | Version 2, with [the grapevine](../mechanics/03-the-grapevine.md) |
| L3 | **What a search finds feeds the case,** not only a fine. | Schedule I: an arrest takes what you carry and a fine. The pages we opened describe nothing after that. | Version 2, with [the search](../mechanics/04-thirty-seconds-and-a-search.md) |
| L4 | **An angry customer has a way back.** | Schedule I's guide knows no way to win back a hostile customer. | Version 3, with [the diary](../mechanics/07-regulars-keep-a-diary.md) |
| L5 | **Trust is the reason a regular returns,** earned by fair weight, time and price. Schedule I also tracks how hooked a customer is. Check that half against the content rules and the [ratings page](age-ratings-and-stores.md) before picking it. | Schedule I's loyalty guide. | Version 3 |
| L6 | **A supplier's credit limit that reopens when you pay.** A second deadline next to rent. | Drug Dealer Simulator 1. Schedule I fronts the first seeds. | Version 4 |
| L7 | **One readable balance between the front and the shady side,** and a daily cap on what each front can clean. | I Know a Guy's meter. Schedule I's deposit cap. | [Fronts](../design/fronts.md) |
| L8 | **Keep the best hand skills worth doing yourself** once there is crew. | Schedule I's late game. | Crew, with [hours in the day](../mechanics/08-hours-in-the-day.md) |
| L9 | **Co-op by role:** one grows, one sells, one watches. | I Know a Guy: one player out front, one out back. | Co-op |
| L10 | **A table of who thinks what of you:** an act toward one group shifts how others see you. | Endless Sky's politics (learn only, GPL). | [Rivals](../design/rivals.md) and police |
| L11 | **Court as play, with several outcomes.** | Daggerfall Unity's court screen (learn only). | [After the arrest](../design/after-the-arrest.md), which already plans this |
| L12 | **Decide early whether demo saves carry into the paid game, and say so.** | Schedule I's free demo came out three months before the game. Its saves reportedly did not carry over. | Version 6 |
| L13 | **Free plugins for later:** SUQS for orders and jobs, SUDS or Flow Graph for conversations, Advanced Sessions for Steam invites. All MIT. | [Open source, part A](#a-plugins-and-samples-we-could-put-in-our-unreal-game). | Versions 3 to 6 |

## How to read the numbers

- **Estimates disagree.** Sales trackers guess from public data, and they can be far apart. For Schedule I, AppMagic estimates 10.7 million copies and Raijin estimates 6.6 million. Treat any estimate as a rough size, and trust numbers a developer or publisher announced more.
- **Revenue is gross** (before Steam's cut, taxes and refunds) unless it says net.
- **Prices are US list prices** on Steam.
- **Review scores** are the share of positive Steam user reviews. Trackers count reviews in every language, and Steam's own page shows English ones by default, so the two differ: Raijin has Schedule I at 98% of 320K, and its [Steam page](https://store.steampowered.com/app/3164500/Schedule_I/) showed 97% of 206,854 English reviews on 23 December 2026.

## The market at a glance

| Game | What it is | Price | Sales | Reviews |
| --- | --- | --- | --- | --- |
| [Schedule I](#schedule-i-the-benchmark) | Grow, mix and sell drugs in a small town, solo or co-op | $19.99 | About $197M and 10.7M copies ([AppMagic](https://appmagic.rocks/blog/steam-crime-games-2026)) | 98% of 320K ([Raijin](https://raijin.gg/app/3164500/Schedule_I/player-count)) |
| [The Precinct](#the-law-and-prison-side) | Single-player cop on patrol | not checked | About $11.3M and 486K copies ([AppMagic](https://appmagic.rocks/blog/steam-crime-games-2026)) | not checked |
| [Crime Simulator](#crime-simulator) | Co-op break-ins against a debt deadline | not checked | Nearly $12M and over 1M copies ([AppMagic](https://appmagic.rocks/blog/steam-crime-games-2026)) | GameGrin 7/10 |
| [Cash Cleaner Simulator](#cash-cleaner-simulator) | Launder and clean dirty money by hand | $15 at launch, $19.99 in AppMagic's list | About $8.2M and 563K copies ([AppMagic](https://appmagic.rocks/blog/steam-crime-games-2026)) | 91% |
| [Contraband Police](#the-law-and-prison-side) | Border guard in a fictional 1980s country | not checked | 836K copies and about $10M net by March 2024, announced ([Game World Observer](https://gameworldobserver.com/2024/03/25/contraband-police-sales-800k-copies-10-million-revenue)) | not checked |
| Dark Hours | Co-op heist horror | $9.99 | About $7.9M ([AppMagic](https://appmagic.rocks/blog/steam-crime-games-2026)) | not checked |
| Scam With Your Friends | Co-op scam game | $9.99 | About $7.1M and 770K copies ([AppMagic](https://appmagic.rocks/blog/steam-crime-games-2026)) | 76% |
| Prison Escape Simulator: Dig Out | Dig your way out of prison | $7.99 | About $2.85M and 609K copies ([AppMagic](https://appmagic.rocks/blog/steam-crime-games-2026)) | 84% |
| [Drug Dealer Simulator 2](#drug-dealer-simulator-1-and-2) | Island drug empire, co-op for 3 | $24.99 | Over 200K copies by Dec 2024, announced; about $1.76M estimated ([WN Hub](https://wnhub.io/news/finance/item-46412)) | 66% of 2.9K ([Steam](https://store.steampowered.com/app/1708850)) |
| [I Know a Guy](#i-know-a-guy) | Pizza shop by day, shady favors out back | $12.99 | About $1.7M ([AppMagic](https://appmagic.rocks/blog/steam-crime-games-2026)) | 90% of 685 ([Steam](https://store.steampowered.com/app/4173620/I_Know_a_Guy)) |
| Police Chief Simulator | Run a police department | $19.99 | About $1.2M and 69K copies ([AppMagic](https://appmagic.rocks/blog/steam-crime-games-2026)) | 74% |
| [Weed Shop 3](#weed-shop-3) | Grow, breed and sell in your own shop | $19.99 | not checked | 94% of 3.5K ([Steam](https://store.steampowered.com/app/1182110)) |
| [Baking Bad](#the-clone-wave) | Bake forbidden treats in an RV, sell and flee police | $10.99 | About $27K ([AppMagic](https://appmagic.rocks/blog/steam-crime-games-2026)) | 33% |
| [Schedule Store Simulator](#the-clone-wave) | Schedule I-style empire in Tokyo | $14.99 | Under $25K ([AppMagic](https://appmagic.rocks/blog/steam-crime-games-2026)) | 73% of 45 ([Steam](https://store.steampowered.com/app/4091920)) |

Six things stand out.

1. **One giant and a long tail.** AppMagic tracked 55 crime games on Steam worth $276.4M in all. Schedule I made over 70% of it, and the other 54 shared $79.4M ([AppMagic](https://appmagic.rocks/blog/steam-crime-games-2026)). For a wider view, GameDiscoverCo found the median Steam game with "Simulator" in its name grossed about $70K from 5,000 to 7,000 copies ([Game World Observer](https://gameworldobserver.com/2024/07/02/simulator-games-trend-drug-dealer-simulator-2-100k-copies)). Hits are real, and so is the median.
2. **Copies of Schedule I fail. A different hook wins.** Every game in the top half of the table owns its own idea. The games that copy Schedule I's pitch earn almost nothing (see [the clone wave](#the-clone-wave)).
3. **Hands-on sims sell to huge audiences.** Supermarket Simulator, TCG Card Shop Simulator and Cash Cleaner Simulator all turn small physical chores into hits (see [hands-on shop sims](#hands-on-shop-sims)). That is the feel of our one-room demo.
4. **Co-op drives sales.** Co-op is Schedule I's most praised feature, and cheap co-op games like Dark Hours and Scam With Your Friends earned millions. AppMagic calls these co-op hits "friendslop" ([AppMagic](https://appmagic.rocks/blog/steam-crime-games-2026)).
5. **The hits cost $20 or less.** Schedule I, Cash Cleaner, Weed Shop 3 and Police Chief Simulator sit at $19.99, and I Know a Guy at $12.99. Drug Dealer Simulator 2 at $24.99 has mixed reviews, and Empire of Sin at $40 flopped.
6. **Wishlists convert very unevenly.** Baking Bad had about 94K wishlists and sold to about 1K people, under 2%. Thick As Thieves converted about 14% of 327K ([AppMagic](https://appmagic.rocks/blog/steam-crime-games-2026)). Cash Cleaner sold 100K copies in its first week from about 42K wishlists ([GameDiscoverCo](https://newsletter.gamediscover.co/p/how-cash-cleaner-simulator-hit-100k)). Wishlists measure interest, and the game still has to hold up on day one.

## Game by game

### Schedule I: the benchmark

**What it is.** A first-person drug empire sim in a run-down coastal town. You grow and make product, mix in ingredients to change its effects, package it, sell to customers who text you, hire dealers and workers to automate, buy property, and deal with police and a rival cartel. Solo or co-op. By TVGS, one developer at launch. Early Access since 24 March 2025 at about $20 ([Notebookcheck](https://www.notebookcheck.net/New-dealer-simulation-dominates-on-Steam-99-positive-reviews-and-three-time-No-1-in-SteamDB-charts.986388.0.html)).

**How it sold.** It peaked at 459,075 players at once in April 2025, the most ever for a solo developer on Steam ([TweakTown](https://www.tweaktown.com/news/104474/schedule-hits-459k-peak-players-the-most-by-solo-developer-in-steam-history/index.html)). AppMagic estimates $197M and 10.7M copies ([AppMagic](https://appmagic.rocks/blog/steam-crime-games-2026)). In December 2026 it averages about 7,100 players at once, with a peak of 16,000 so far this month ([Raijin](https://raijin.gg/app/3164500/Schedule_I/player-count)).

**What players praise** (review topics from [Vaporlens](https://vaporlens.app/app/3164500/schedule_i.md), weighted by how often they come up): playing with friends (0.45), an addictive core loop (0.35), value for money (0.30), runs well on weak PCs (0.25), empire-building progression (0.22), hiring employees (0.15), automation (0.09) and mixing (0.08).

**What players complain about:** repetitive and grindy late game, especially after about 40 hours (0.34), performance (0.34), bugs (0.30), crashes that sometimes erase saves (0.30), feeling unfinished (0.14), slow updates (0.12), and police that feel "disjointed and annoying, with questionable logic" (0.09).

**How its systems work, briefly.**
- *Mixing.* A $500 mixing station, unlocked by rank, combines one product with one ingredient at a time. Each ingredient adds an effect or changes one, and customers look for certain effects ([PC Gamer guide](https://www.pcgamer.com/games/sim/best-schedule-1-mixing-recipes-guide)). Fans built web calculators with reverse lookup and shared recipe lists, so the best mixes are looked up, not discovered ([Destructoid](https://www.destructoid.com/how-to-use-schedule-1-recipe-calculator/)).
- *The cartel.* Added in update 0.4.0 in August 2025. Each region has a cartel influence meter. High influence means robberies and attacks on your dealers and blocks expansion. You can join the cartel, which stops the attacks but takes a cut, or refuse and get harassed ([Prima Games](https://primagames.com/tips/how-does-the-cartel-work-in-schedule-1)).
- *Updates in 2026* ([Switchblade Gaming](https://www.switchbladegaming.com/schedule-i/update-guide-2026/)): storage closets and a new dealer app (February), weather with a bonus for deals in the rain (March), a reorder button and "seeded mixing" (late March), and full controller support in an opt-in beta (July). Hired drivers, fishing and two map expansions are on its roadmap.

**Where it's going.** TVGS opened a Sydney office and planned for four people on the game by the end of 2026. Consoles, translations and mod support wait until the game leaves Early Access ([Game8](https://game8.co/articles/latest/schedule-is-one-guy-dev-team-expands-but-updates-wont-be-faster)). It joins Xbox Game Pass in December 2026 ([Techloy](https://www.techloy.com/brief/schedule-i-crime-sim-joins-xbox-game-pass-in-december-jzutok/)).

**Ratings.** Schedule I was briefly pulled from the Australian Steam store in May 2025 because it had not been classified ([VICE](https://www.vice.com/en/article/schedule-1-developer-responds-after-drug-dealing-sim-is-banned-temporarily-in-australia)). It was then rated R18+ with the advice "High impact drug themes, interactive drug use and simulated gambling" ([Australian Classification](https://www.classification.gov.au/titles/schedule-i)).

**What we take from it.**
- The audience is proven and huge. It is not loyal to one game: players drifted from 459K to about 7K at once.
- Its weak spots are ours to win: the late game (#96), saves and stability (#95), and police that mean something (#6, #31).
- A recipe table players can look up becomes a spreadsheet. Our crafting should keep discovery in the world.
- Content rule 8 (get rated before launch) is not paperwork: the biggest game in the genre lost its Australian sales for a while by skipping it.

### Drug Dealer Simulator 1 and 2

**What they are.** By Byterunners, published by Movie Games. The first game (April 2020, $19.99) has you divide product into portions, write your own recipes and set up labs. It has 84% of 9,557 reviews positive ([Steam](https://store.steampowered.com/app/682990)). The sequel (June 2024, $24.99) moves to a tropical island about six times bigger, with co-op for 3, parkour, two currencies, crooked cops, rival gangs and a militia. You process, mix or purify product to reach a target quality ([Steam](https://store.steampowered.com/app/1708850)).

**How they sold.** The sequel sold 100K copies in 10 days and 200K by December 2024, both announced. GameDiscoverCo estimates about $1.76M ([WN Hub](https://wnhub.io/news/finance/item-46412)). The publisher is working on a casino DLC and a collaboration with the Narcos show.

**What reviews say.** The sequel sits at "Mixed", 66% of 2,881 reviews. The COGconnected review cited in the earlier research says its loop "becomes a slog" and its timed meetings force frantic juggling.

**What we take from it.** A sequel can be bigger and still be liked less. A larger map and more systems did not fix a loop that gets old. Our meeting windows (#101) and a late game that changes the job (#96) answer its two main complaints.

### Weed Shop 3

**What it is.** By Weed Games, Early Access April 2021 and full release April 2022, $19.99. You start growing in a toilet, upgrade your grow, crossbreed strains in a second facility, run a shop whose looks attract better customers, make pre-rolls and solventless concentrates, hire staff and influencers, and earn a cartel's respect for bulk sales. Breeding takes trial and error "unless you know the right people" ([Steam](https://store.steampowered.com/app/1182110)).

**Reviews.** "Very Positive", 94% of 3,524.

**What we take from it.** A shop sim with breeding and a light street side earns very positive reviews. Its "know the right people" shortcut is a nice way to make information a reward, which fits our contacts and mentors (#202).

### Weedcraft Inc

**What it is.** By Vile Monarch, published by Devolver Digital, April 2019, $20. A business sim: perfect strains by tuning nutrients, heat and humidity, sell to different groups in different districts, launder through a front, sabotage rivals, and lobby to legalize. PC Gamer gave it 75 ([PC Gamer](https://pcgamer.com/weedcraft-inc-review)).

**What reviews say.** Growing and perfecting plants is "satisfying", and its politics were "unique in the business-sim genre". But it "stumble[s]" when it crams in relationship management, and "after I perfect a new strain, though, there's nothing to do but click on timers."

**What we take from it.** Deep growing works (#2). It needs a reason to keep going once the best strain is found: changing demand, heat, rivals stealing genetics (#13) or new places to sell.

### Cartel Tycoon

**What it is.** By Moon Moose, published by tinyBuild, full release in July 2022. A top-down 1980s cartel management game: farms and workshops, smuggling through ports and airstrips, dirty money sent to buildings to be cleaned, a "Terror" meter when the wrong goods move through a city, bribes, police blockades and lieutenants with loyalty ([Sportskeeda](https://www.sportskeeda.com/esports/cartel-tycoon-review-putting-new-spin-crime-sim-genre)).

**What reviews say.** The economy and research tree are praised. But the AI sends all the dirty money to be cleaned at once, which leaves workers unpaid and stops production, and heat rises for reasons the player can't see.

**What we take from it.** Laundering and heat must be readable. When a system the player didn't control breaks their business, it feels unfair. Our day summary (#230), ledger (#228) and smell and noise meters (#231) are the answer.

### Empire of Sin

**What it is.** By Romero Games, published by Paradox, December 2020, $40. Run speakeasies, casinos and other rackets in 1920s Chicago, with sit-downs with rival bosses and squad combat. PC Gamer gave it 49 ([PC Gamer](https://pcgamer.com/empire-of-sin-review)).

**What reviews say.** The characters and mob drama were praised. But bugs ended two of the reviewer's campaigns, combat was badly balanced, and after locking down one neighborhood "I never had to think about cash again."

**What we take from it.** A crime game with a great setting still fails if saves break and money stops mattering. Money sinks (#128) and stable saves (#95) are not polish; they hold the game up.

### The clone wave

After Schedule I, many games copied its pitch. Almost all of them failed.

- **Baking Bad** (Funky Armor, February 2026, $10.99): bake forbidden treats in an RV, sell them across cities and flee the police, with a blood sugar mechanic. Players liked the concept, but it has 33% positive reviews and earned about $27K. Its top complaints are performance (weight 0.97), bugs (0.60) and a thin tutorial (0.25) ([Vaporlens](https://vaporlens.app/app/3107310/baking_bad.md), [AppMagic](https://appmagic.rocks/blog/steam-crime-games-2026)).
- **Schedule Store Simulator** (Alkame Games, September 2026, $14.99) and **Mafia Life Simulator**: each earned under $25K ([Steam](https://store.steampowered.com/app/4091920), [AppMagic](https://appmagic.rocks/blog/steam-crime-games-2026)).
- **Schedule 1: Dope Empire** (SimulaMaker, November 2025): a different Xbox game with a near-identical name, released while the real Schedule I wasn't on consoles ([Pure Xbox](https://www.purexbox.com/games/xbox-series-x/schedule_1_dope_empire)).
- **DRUG Schedule**, also called Kingpin Simulator (CrimsonRoute Games, upcoming, free to play): start in an empty room with a burner phone, make product from recipes, hire dealers, set up fronts, launder, and dodge snitches and undercover agents, with crews of up to 4 ([GAMINGbible](https://www.gamingbible.com/news/platform/steam/drug-schedule-free-game-2026-625941-20260106)). About 141K wishlists ([AppMagic](https://appmagic.rocks/blog/steam-crime-games-2026)). Its pitch overlaps ours most, so it is worth watching.

**What we take from it.** Never pitch Felonious Activity as "like Schedule I". A first version that runs badly is fatal in this genre, even with a good idea.

### Cash Cleaner Simulator

**What it is.** By Forklift Interactive, May 2025. A first-person, hands-on sim about counting, cleaning and laundering dirty money, with a sense of humor. It skipped Early Access and launched at $15 ([GameDiscoverCo](https://newsletter.gamediscover.co/p/how-cash-cleaner-simulator-hit-100k)).

**How it sold.** 100K copies in its first week from about 42K wishlists. About $8.2M and 563K copies since, 91% positive, with three DLCs ([AppMagic](https://appmagic.rocks/blog/steam-crime-games-2026)). Its median playtime was 8 hours 22 minutes, three times what the developers expected.

**How it got there.** A Christmas-themed demo in December 2024 brought the first steady wishlists, then a Steam Next Fest demo and a trailer at IGN Fan Fest. The team chose a funny hook over a plain laundromat sim, which they judged "not funny".

**What we take from it.** Laundering can be fun with your hands, not only on a spreadsheet. A funny, clear hook and a well-timed demo can launch a small game. Our dark humor (#227) is part of the pitch, not decoration.

### I Know a Guy

**What it is.** Full name: *I Know a Guy: Shady Life Simulator*. By Bunch'o'Nerds, Early Access April 2026 and full release September 2026, $12.99. Run a pizza shop by day and do illegal favors for NPCs out back: get rid of evidence, order restricted goods online and so on. Each job raises pay, risk and police attention. The shop and the underworld have separate reputations. Solo or co-op for 4 ([Steam](https://store.steampowered.com/app/4173620/I_Know_a_Guy)).

**Reviews and sales.** 90% of 685 positive, 97% recently. About $1.7M ([AppMagic](https://appmagic.rocks/blog/steam-crime-games-2026)).

**What we take from it.** A legal front with its own reputation, side by side with the crime, is a hook players like. That's our fronts (#29) and cover life (#108), and it says two separate reputations work. [How it plays](#i-know-a-guy-how-it-plays) is further down.

### Crime Simulator

**What it is.** By CookieDev, published by Ultimate Games and PlayWay, June 2025. Released from jail owing money, you have three days to pay it back through break-ins and heists. NPCs follow schedules you can exploit, police presence rises after you're caught, and up to 4 play together ([GameGrin](https://www.gamegrin.com/reviews/crime-simulator-review/)).

**Reviews and sales.** GameGrin gave it 7/10: fun to learn, but "progression is glacial" and skill leaflets are lost when a run fails. Nearly $12M and over a million copies ([AppMagic](https://appmagic.rocks/blog/steam-crime-games-2026)).

**What we take from it.** NPC routines you can learn (#47, #245) are a selling point, and a debt with a deadline is a simple, strong pressure, like our weekly rent (#275). The review's main complaints are slow progression and losing skill leaflets when a run fails, which supports "nothing is lost instantly" (#214).

### The law and prison side

- **The Precinct** (Kwalee): a single-player cop game. About $11.3M from 486K copies, with 872K wishlists still waiting ([AppMagic](https://appmagic.rocks/blog/steam-crime-games-2026)). The earlier research noted its booking step was praised and its shift goals repeat (#118).
- **Contraband Police** (CrazyRocks, PlayWay, March 2023): a border guard in a fictional 1980s country. 250K copies in four weeks, which saved the studio from bankruptcy, and 836K copies and about $10M net within a year ([Game World Observer](https://gameworldobserver.com/2024/03/25/contraband-police-sales-800k-copies-10-million-revenue), [Gamepressure](https://gamepressure.com/newsroom/contraband-police-goes-big-on-steam-playway-shows-numbers/zf53cd)).
- **Police Chief Simulator** ($19.99): run a department. About $1.2M and 69K copies, 74% positive ([AppMagic](https://appmagic.rocks/blog/steam-crime-games-2026)).
- **Prison Escape Simulator: Dig Out** ($7.99, July 2025): about $2.85M and 609K copies ([AppMagic](https://appmagic.rocks/blog/steam-crime-games-2026)).
- **Prison Architect 2** (Paradox): delayed indefinitely in 2024, now due in spring 2027 on PC, PS5 and Xbox ([Paradox](https://www.paradoxinteractive.com/media/press-releases/paradox-interactive/prison-architect-2-is-coming-spring-2027)). It's a game about building and running a prison, not living in one.

**What we take from it.** Playing the law sells on its own, solo. The Precinct and Contraband Police each made around $10M with no player-versus-player at all. That's strong evidence for the law side design's solo cop career (L30), which is now a "later milestone", and suggests it could come before player cops (Update 5) need big servers. Prison games are about escaping or managing. Nobody makes prison a chapter of the same character's story, which is our Update 3 (#215).

### Hands-on shop sims

These aren't crime games, but they prove the feel of our one-room demo: small physical chores, done by hand, that add up to a business.

| Game | What you do | Result |
| --- | --- | --- |
| Supermarket Simulator (Nokta Games) | Stock shelves, scan items, set prices | Started as a solo developer's game. Over 51K players at once, 93% positive. Early Access February 2024, full release June 2025 ([iXBT](https://ixbt.games/news/2025/06/21/vysla-polnaya-versiya-tureckogo-xita-s-93-polozitelnyx-otzyvov-v-steam.html)) |
| TCG Card Shop Simulator (Ding Shen Sia) | Run a trading card shop | Made by a solo developer ([Outlook Respawn](https://respawn.outlookindia.com/gaming/gaming-originals/the-solo-dev-who-built-a-card-shop-game-and-watched-it-explode)). 100K copies in 3 days, 4 million players, 96% of nearly 50K reviews. Full release with PS5 and Switch versions announced September 2026 ([GamesRadar](https://www.gamesradar.com/games/simulation/tcg-card-shop-simulator-finally-hits-1-0-on-steam-after-4-million-players-96-percent-positive-reviews-and-2-years-in-early-access/)) |
| Big Ambitions (Hovgaard Games) | Start with a job, then run shops, staff and logistics across a city | Full release around the end of August 2026, about $26, a record 12K players at once, 91% positive ([PCGamesN](https://www.pcgamesn.com/big-ambitions/1-0-tycoon-life-sim)) |
| Cash Cleaner Simulator | Count and clean money by hand | See [above](#cash-cleaner-simulator) |

**What we take from them.** Two of these started with one developer, like ours. The one-room demo's plan (water by hand, trim, weigh, bag, count cash) is the right bet for the fun check. Schedule I packs product by count; exact weighing where a short bag has consequences (#68, #21) is a feel no crime game has nailed yet.

### Crafting and invented chemistry

Our cooked products must use invented chemistry (content rule 2), so the best models are games that made up their own science and still made it feel deep.

- **Potion Craft** (niceplay games, tinyBuild; Early Access September 2021, full release December 2022): grinding and adding ingredients moves a bottle across a hidden map, and where it lands decides the potion. Rock Paper Shotgun called it "the best crafting system ever concocted". It sold over 100K copies and topped Steam's global sellers for three days ([Wikipedia](https://en.wikipedia.org/wiki/Potion_Craft)).
- **Big Pharma** (Twice Circled, Positech; August 2015, Metacritic 72): each ingredient has good and bad effects that only work inside a concentration range on a 0 to 20 scale. Machines raise or lower concentration, combine ingredients, and some formulas need a catalyst. The goal is to push good effects to their peak and keep side effects away from theirs ([Wikipedia](https://en.wikipedia.org/wiki/Big_Pharma_(video_game))).
- **Brewmaster** (October 2022, $20.49, CGMagazine 7/10): a real brewing process sim. Praised for balancing "simulating the real craft and making a fun tinkering game", but pouring is imprecise and it gives little guidance on how each step changes the result ([CGMagazine](https://www.cgmagonline.com/review/game/brewmaster-beer-brewing-simulator-review)).
- **Schedule I's mixing**: well liked, but solved on fan websites (see [above](#schedule-i-the-benchmark)).

**What we take from them.** Four rules for our crafting system:
1. **Make the act physical.** Potion Craft's map and our hand-level actions (#195) beat a menu.
2. **Use ranges, not single answers.** Big Pharma's sweet spots and side effects make a model that feels like chemistry with no real chemistry in it.
3. **Show cause and effect.** Brewmaster's weak point is not knowing what each step did. Show it on the product, in the customer's reaction and in the day summary.
4. **Keep discovery in the world.** If a fixed table decides everything, a wiki solves it in a week. Let what customers say, batch-to-batch variation and testing reveal what a product does.

These went to the crafting system thread on 21 December 2026.

### The roleplay opening, updated

The earlier research's top pick was building for roleplay servers (O12, #106), because GTA VI launched with no PC version. That gap is real today, but it may close before we launch:

- GTA VI launched on 19 November 2026 on PS5 and Xbox only. Sensor Tower estimates 55.1M copies and $4.8B in under two weeks ([AppMagic](https://appmagic.rocks/blog/steam-crime-games-2026)).
- Rockstar has not announced a PC version, an online mode, private servers or roleplay support for it. A PC version in early 2027 is only a rumor ([LOW.MS](https://low.ms/blog/gta-6-online-pc-release-whats-confirmed)).
- Rockstar publicly backs NoPixel, the biggest GTA roleplay server, and NoPixel is coming to the Rockstar Games Launcher ([TweakTown](https://www.tweaktown.com/news/107861/rockstar-confirms-partner-for-grand-theft-auto-6-roleplaying/index.html)).

Our Early Access is planned for months 26 to 38, so about two to three years away. If GTA VI reaches PC with official roleplay before then, roleplay players will have a free choice they already know. **Keep #106, but don't make it the main reason to buy the game.** The case, the consequences and the hands-on feel are hooks GTA doesn't have.

## How the closest games play

*Researched on 23 December 2026. Every link was opened that day. Some pages came back as stored copies from the weeks before. The quotes from PC Gamer, Switchblade Gaming, MKAU Gaming and GameGrin were checked a second time against the pages.*

The sections above cover the market. This one covers **play**: what the player does with their hands, minute by minute, in the games closest to ours. Only public sources were used: store pages, press, guides and review summaries. No game files, mods or datamined numbers.

Each claim carries one of the tags explained [at the top](#ideas-to-pick-from). What these findings mean for the demo is in that list too.

### Schedule I: how it plays

**The first hour.** The sources give the order of steps, not a stopwatch, so the time split below is *(our guess)*.

- *About the first 10 minutes.* You start in a camper van with seeds already planted. You water them, grab what is lying around, then answer a ringing payphone, which starts the story. The van is destroyed once the story starts, and anything left inside is gone *(press, [Switchblade Gaming](https://www.switchbladegaming.com/schedule-i/beginners-guide-2/))*.
- *About 10 to 30 minutes.* The story sends you to a motel room, your first base. A supplier contacts you by phone and sends you to a hidden pickup spot. The first seeds come on credit. You set up pots or a tent and a lamp in the room *(press, [Switchblade Gaming](https://www.switchbladegaming.com/schedule-i/beginners-guide-2/))*.
- *About 30 to 60 minutes.* Possible customers show on the map. They will not buy until they have had a free sample. The guide names a first big sale of 5 bags for about $200 and says the first sale comes "within an hour of playtime" *(press, [Switchblade Gaming](https://www.switchbladegaming.com/schedule-i/beginners-guide-2/))*.
- *How it teaches.* Story quests and phone contacts hand out one job at a time. One guide skips the basics because "you will be introduced to them via the game's tutorial and hints" *(press, [Pro Game Guides](https://progameguides.com/schedule-i/schedule-i-beginners-guide-money-escaping-cops-recipes-and-more/))*.
- *Filling the wait.* While plants grow, guides send you to earn small money another way: pick up trash and sell the bags, about $12 to $15 each, every in-game morning *(press, [Switchblade Gaming](https://www.switchbladegaming.com/schedule-i/beginners-guide-2/))*.
- *Saving.* You save by hand at an intercom by the motel door. It "takes five seconds" *(press, [Switchblade Gaming](https://www.switchbladegaming.com/schedule-i/beginners-guide-2/))*.

**Customers.**

- *Unlocking.* Buyers are marked on the map. You give each a free sample. If they turn it down, you can try the same sample again the next day. Some buyers stay locked until you rank up and open their area *(press, [Pro Game Guides](https://progameguides.com/schedule-i/schedule-i-beginners-guide-money-escaping-cops-recipes-and-more/))*.
- *What makes a sample work.* Quality, the standard of the area, and whether the product has effects the customer likes. Poor areas accept low quality. Rich areas want high quality *(press, [Switchblade Gaming](https://www.switchbladegaming.com/schedule-i/customer-loyalty-guide/))*.
- *How orders arrive.* You mark a product as listed in a phone app, and customers text you on their own *(press, [Switchblade Gaming](https://www.switchbladegaming.com/schedule-i/customer-loyalty-guide/))*.
- *Counter-offers.* You can change the amount and the price before you accept. The common case: a customer asks for one unit and you only carry a jar of five. You can hand over the jar for a small bonus, or counter with the full jar at a higher price. Small orders are harder to push up, and customers "won't always accept" *(press, [GamerBlurb](https://gamerblurb.com/articles/schedule-1-counter-offer-guide))*. Guides warn you not to be unreasonable *(press, [Pro Game Guides](https://progameguides.com/schedule-i/schedule-i-beginners-guide-money-escaping-cops-recipes-and-more/))*.
- *The deal itself.* You pick a time window, go to the customer and hand it over. You can stack several deals and deliver them in one trip. The clock will not pass 4 AM while you still have deals booked, so "you'll never run out of time" *(press, [GamerBlurb](https://gamerblurb.com/articles/schedule-1-counter-offer-guide))*.
- *Loyalty and habit.* Two things grow as you sell to someone: how much they like you, and how hooked they are on the product. The higher of the two sets how often they order. Liking you does not fade. The habit fades when you stop selling. A deal only counts toward liking you if quality is good enough, it is on time and the price is in range *(press, [Switchblade Gaming](https://www.switchbladegaming.com/schedule-i/customer-loyalty-guide/))*. That guide gives exact numbers from "community testing". We left them out because they do not add up and we cannot check them.
- *Bad deals.* A request you let run out counts for nothing. Customers turn hostile after pickpocketing, repeated refusals or the wrong product, and the guide knows no way to win them back *(press, [Switchblade Gaming](https://www.switchbladegaming.com/schedule-i/customer-loyalty-guide/))*.
- *Pricing worry.* One reviewer felt a "constant worry that I'm undervaluing my own product" *(press, [PC Gamer](https://pcgamer.com/games/sim/schedule-1-is-great-because-it-knows-crafting-sucks-unless-you-turn-everything-into-a-fun-minigame))*. The game does not tell you clearly what a customer would have paid *(our guess)*.

**Police.**

- *Curfew.* It runs from 9 PM to 5 AM every night. If an officer sees you then, you are arrested on the spot. Night deals pay more, so the game tempts you out anyway *(press, [Deltia's Gaming](https://deltiasgaming.com/?p=207115))*.
- *Wanted.* A "WANTED" bar sits at the top of the screen. While it is up you cannot enter your own properties. You run and hide, in dumpsters or bushes or by crouching in corners, until it empties *(press, [Deltia's Gaming](https://deltiasgaming.com/?p=207115))*.
- *What starts a chase.* Being out in curfew, dealing where an officer can see, breaking vending machines or cash machines, and hitting people in sight of police *(press, [Deltia's Gaming](https://deltiasgaming.com/?p=208265))*.
- *Searches.* An officer may search your pockets without warning. A quick key press at the right moment saves your product *(press, [Deltia's Gaming](https://deltiasgaming.com/?p=208265))*.
- *What an arrest costs.* Everything you carry is taken, and a fine comes out of your cash *(press, [Deltia's Gaming](https://deltiasgaming.com/?p=208265), [Pro Game Guides](https://progameguides.com/schedule-i/schedule-i-beginners-guide-money-escaping-cops-recipes-and-more/))*. We found no fine amount, and nothing we opened described checkpoints.
- *The complaint.* The curfew binds only the player. Other characters walk around freely at night, which one guide writer says breaks the illusion *(press, [Deltia's Gaming](https://deltiasgaming.com/?p=207115))*. In review summaries, curfew shows up as a "tedious" mechanic *(players say, [Vaporlens](https://vaporlens.app/app/3164500/schedule_i.md))*.

**Growth.**

- *Ranks.* Rank gates almost everything. The first rank tier gives one strain, one supplier, the first neighborhood with about 10 customers, and a first dealer. The next tier opens a second neighborhood, the mixing station, hiring and a warehouse *(press, [Switchblade Gaming](https://www.switchbladegaming.com/schedule-i/beginners-guide-2/))*.
- *Workers and dealers.* There are four kinds of worker: one cleans, one grows, one packs and moves things, one cooks. They are hired at a night market that opens at a set rank *(press, [Pro Game Guides](https://progameguides.com/schedule-i/schedule-i-beginners-guide-money-escaping-cops-recipes-and-more/))*. Dealers set their own prices, often below yours, and haggling only happens on deals you do yourself *(press, [Switchblade Gaming](https://www.switchbladegaming.com/schedule-i/customer-loyalty-guide/))*.
- *Why you hire.* Orders outgrow what one pair of hands can make. A reviewer went from "a one man weed factory" to hiring a dealer, then growers and packers *(press, [PC Gamer](https://pcgamer.com/games/sim/schedule-1-is-great-because-it-knows-crafting-sucks-unless-you-turn-everything-into-a-fun-minigame))*.
- *Property and money.* The store page lists more than 10 properties and businesses to buy *(maker says, [Steam](https://store.steampowered.com/app/3164500/Schedule_I/))*. Cash deposits are capped per day, and each bought business cleans a fixed amount per day, which pushes you to buy more of them *(press, [Pro Game Guides](https://progameguides.com/schedule-i/schedule-i-beginners-guide-money-escaping-cops-recipes-and-more/))*.
- *When it gets boring.* Review summaries list "initially fun but loses steam", "no challenge" and low replay value next to the grind already noted above. The same summaries say automation and worker management are poorly explained, though fun once built *(players say, [Vaporlens](https://vaporlens.app/app/3164500/schedule_i.md))*. The PC Gamer reviewer wondered whether the game "will maintain the same charm once most of these tasks are automated" *(press, [PC Gamer](https://pcgamer.com/games/sim/schedule-1-is-great-because-it-knows-crafting-sucks-unless-you-turn-everything-into-a-fun-minigame))*.

**Praise and complaints at the level of play.**

- *Praise: every step is a small hand game.* Pouring soil, planting, watering, trimming and bagging each have their own. "Chores don't feel like chores when you turn them into minigames" *(press, [PC Gamer](https://pcgamer.com/games/sim/schedule-1-is-great-because-it-knows-crafting-sucks-unless-you-turn-everything-into-a-fun-minigame))*.
- *Praise: the packaging upgrade takes skill.* You spin a wheel of empty bags and fire product into each one in time. The reviewer calls it "difficult to pull off" and "skilled, immersive game design" *(press, [PC Gamer](https://pcgamer.com/games/sim/schedule-1-is-great-because-it-knows-crafting-sucks-unless-you-turn-everything-into-a-fun-minigame))*.
- *Complaint: the one step with no skill.* The mixing station was the same reviewer's least favorite, because it is mostly putting things in and pressing a button *(press, [PC Gamer](https://pcgamer.com/games/sim/schedule-1-is-great-because-it-knows-crafting-sucks-unless-you-turn-everything-into-a-fun-minigame))*.
- *Praise: the first playthrough.* "Amazing first playthrough" and "instantly addictive" early game are review topics *(players say, [Vaporlens](https://vaporlens.app/app/3164500/schedule_i.md))*.
- *Complaint: tutorial and early pace.* Some players find the tutorial unclear and slow to make sense, and say the early game drags before key unlocks *(players say, [Vaporlens](https://vaporlens.app/app/3164500/schedule_i.md))*.
- *Not found.* Nothing we opened praised or complained about the phone screens or about waiting for plants in particular.

**What the maker has said, and the free demo.**

- *The demo.* "Schedule I: Free Sample" came out on 9 December 2024, more than three months before the paid game. The store page says only that it "contains some introductory content from the full version". 96% of its 6,543 English reviews are positive *(maker says, [Steam](https://store.steampowered.com/app/3205720/Schedule_I_Free_Sample/))*. We could not find a public list of where the demo stops.
- *Demo saves do not carry over.* A guide site reports that the developers changed the opening for the full game, so demo saves do not work in it *(press, [GamerBlurb](https://parrot-spinach-nd46.squarespace.com/articles/schedule-1-demo-save-will-it-transfer-to-the-full-game))*. That page was opened at a mirror address, has no date and gives no link to the developers' own words, so treat it as unconfirmed.
- *The plan.* The store page promises big updates every month, about two years in Early Access, and a larger map, more products and more customers by the full version *(maker says, [Steam](https://store.steampowered.com/app/3164500/Schedule_I/))*.
- *The backup plan.* The developer said that if Steam had refused the game, "I could just pivot it to be a farming game", and "strip all the drug stuff out" *(maker says, in [GamesRadar+](https://www.gamesradar.com/games/simulation/creator-of-drug-lord-hit-schedule-1-had-a-backup-plan-so-that-if-steam-wouldnt-take-it-for-whatever-reason-i-could-just-pivot-it-to-be-a-farming-game-and-strip-all-the-drug-stuff-out))*. The loop under the theme is a farming and shop loop that works on its own *(our guess)*.
- *Not found.* We found no statement from the developer on why packaging is done by hand or why the phone works the way it does.

### I Know a Guy: how it plays

The full name on Steam is "I Know a Guy: Shady Life Simulator". Our searches found no other game that goes by this name *(maker says, [Steam](https://store.steampowered.com/app/4173620/I_Know_a_Guy))*. There are far fewer sources than for Schedule I. Most of this comes from one press review, written on 8 April 2026, a week into Early Access. Counts such as levels and unlocks may have changed by the full release.

**The first hour.** You wake up, get kidnapped, and learn you owe a mob a very large debt. You must work it off through a pizza shop. A voiceover explains that the shop out front makes the money and the shady business out back "will gradually grow". You start with three basic machines and one recipe *(press, [MKAU Gaming](https://www.mkaugaming.com/all-review-list/i-know-a-guy-shady-life-simulator-steam-review/))*.

**Customers and favors.**

- *Out front.* You sell pizza to townspeople and keep ingredients in stock *(press, [MKAU Gaming](https://www.mkaugaming.com/all-review-list/i-know-a-guy-shady-life-simulator-steam-review/))*.
- *Out back.* A locked back room holds a bed, where you sleep and save, and a computer for ordering shady goods. Townspeople offer shady work once you have talked to them or leveled up enough to earn their trust. Each request comes with a funny backstory *(press, [MKAU Gaming](https://www.mkaugaming.com/all-review-list/i-know-a-guy-shady-life-simulator-steam-review/))*.
- *Risk you can see.* The reviewer's example: a customer wants a fake handbag. Two sellers offer it, one cheaper with a 75% chance of arriving, one dearer with a 95% chance *(press, [MKAU Gaming](https://www.mkaugaming.com/all-review-list/i-know-a-guy-shady-life-simulator-steam-review/))*.
- *Two kinds of money.* Pizza earns cash. Shady jobs earn a separate currency used for the online orders *(press, [MKAU Gaming](https://www.mkaugaming.com/all-review-list/i-know-a-guy-shady-life-simulator-steam-review/))*. In that game it is an in-game cryptocurrency. Our content rules rule that out, and dirty cash does the same job *(our guess)*.

**Police attention.** "Every job increases payout, risk, and police attention" *(maker says, [Steam](https://store.steampowered.com/app/4173620/I_Know_a_Guy))*. One meter in the middle of the screen shows how the legal side and the shady side are balanced. Lean too far either way and you are in trouble: the reviewer ignored the shady side and the mob sent an enforcer *(press, [MKAU Gaming](https://www.mkaugaming.com/all-review-list/i-know-a-guy-shady-life-simulator-steam-review/))*. We found no source that says what the police do when attention gets too high.

**Growth.** The pizza side has 16 levels and 71 unlocks: recipes, better machines, counters, floors and paint. The shady side has 20 levels and 29 unlocks, such as cleaning cash and items, burning evidence and forgery *(press, [MKAU Gaming](https://www.mkaugaming.com/all-review-list/i-know-a-guy-shady-life-simulator-steam-review/))*. Each side levels up on its own, and bigger setups mean faster work, riskier jobs and higher pay *(maker says, [Steam](https://store.steampowered.com/app/4173620/I_Know_a_Guy))*. In co-op, two players can each run one side *(press, [MKAU Gaming](https://www.mkaugaming.com/all-review-list/i-know-a-guy-shady-life-simulator-steam-review/))*.

**Praise and complaints.** The reviewer praises the funny characters and stories, the cartoon look, the low price and co-op above all. The one listed downside: alone, there is no helper, so running both jobs at once is hard. The reviewer also lost a lot of the shady currency to orders that failed to arrive, though they took that as part of the joke *(press, [MKAU Gaming](https://www.mkaugaming.com/all-review-list/i-know-a-guy-shady-life-simulator-steam-review/))*. We could not open Steam user reviews for this game, so there is no *(players say)* here yet.

### Drug Dealer Simulator 1: what it adds

- *First hour.* A contact teaches three things in turn: order supply, pick it up from a hidden drop, and tag a wall. The reviewer found it "pretty simplistic when you first start, which makes it fairly easy to get into" *(press, [GamingTrend](https://gamingtrend.com/reviews/im-holding-this-for-a-friend-drug-dealer-simulator-review))*.
- *Orders.* Your phone only pings. You can read orders only on the laptop in your hideout. You may leave an order unanswered. Once you accept, a timer starts, about two in-game hours, and running out fails the order *(press, [GamingTrend](https://gamingtrend.com/reviews/im-holding-this-for-a-friend-drug-dealer-simulator-review))*.
- *Portioning.* At a workbench you split product into jars, then bags, in any amounts you like. You can stretch it with filler. Too little filler can hurt customers, which loses them and raises raid risk *(press, [GamingTrend](https://gamingtrend.com/reviews/im-holding-this-for-a-friend-drug-dealer-simulator-review))*.
- *Police.* Patrols see you only within a range. Acting normal lowers the chance of a search. Running makes you a fugitive and makes police more watchful. At night police chase you whatever you carry, but night orders pay more and build risk at half the daytime rate *(press, [GamingTrend](https://gamingtrend.com/reviews/im-holding-this-for-a-friend-drug-dealer-simulator-review))*.
- *Growth.* The supplier gives you a credit limit, and paying it back fast reopens it. Dealers take bulk and pay you after they sell *(press, [GamingTrend](https://gamingtrend.com/reviews/im-holding-this-for-a-friend-drug-dealer-simulator-review))*.
- *Verdict.* An "addictive" loop that the reviewer also calls "repetitive" *(press, [GamingTrend](https://gamingtrend.com/reviews/im-holding-this-for-a-friend-drug-dealer-simulator-review))*.

### Weed Shop 3: what it adds

- *The start.* "Broke and clueless": you grow in a bathroom and dig through trash for loose bills *(maker says, [Steam](https://store.steampowered.com/app/1182110))*. Like Schedule I, it opens in the worst room in town and gives you a small side income while the plant grows *(our guess)*.
- *Customers.* You sell on the street or in your shop, and a better-looking shop draws customers who pay more *(maker says, [Steam](https://store.steampowered.com/app/1182110))*.
- *Trouble.* The threats are a cartel, shoplifters, snitches and thugs. The store page does not mention police as part of play *(maker says, [Steam](https://store.steampowered.com/app/1182110))*.
- *Growth.* Bigger grow setups, stronger strains, staff who each take one job, then a second site and cross-breeding *(maker says, [Steam](https://store.steampowered.com/app/1182110))*.

### Dealer's Life 2: a haggling game to learn from

Not a crime game. It is a pawn shop game built on haggling, the same skill as our chained door.

- *How it starts.* Each customer opens with a short line: who they are and what they want. At first the reviewer read the item, the customer's personality and the description before making "a very carefully-planned offer" *(press, [GameGrin](https://gamegrin.com/reviews/dealers-life-2-review))*.
- *How it breaks.* Soon the reviewer just opened with an extreme offer to find the customer's range. "very few of the customers get impatient", and the game let them "scam them with no backlash" *(press, [GameGrin](https://gamegrin.com/reviews/dealers-life-2-review))*.
- *The result.* The reviewer stopped reading the text, and the game "feels pretty lifeless after a couple of hours". Score: 5 out of 10 *(press, [GameGrin](https://gamegrin.com/reviews/dealers-life-2-review))*.

## Gaps Felonious Activity can fill

| Gap | Evidence | Already planned | What to do |
| --- | --- | --- | --- |
| **A case that builds against you.** Police elsewhere are chases, wanted meters and bribes. | Schedule I's police are "disjointed and annoying". Cartel Tycoon's heat rises for reasons players can't see. Drug Dealer Simulator 2 is fight, bribe or flee. | #6, #31, #32, #121, the tagline | Lead the Steam page and trailer with it. Make the case visible to the player from stage 2. |
| **Getting caught opens new play.** | Prison games are about escaping or running a prison. Crime Simulator's review complains about losing progress when a run fails. | #214, #215, Update 3 | Keep it as a design rule. It's a hook no competitor has. |
| **Exact weight with consequences.** | Hands-on sims sell to millions. Schedule I packs by count. | #68, #195, #21 | Build it in stage 1 as planned, and show it in the first trailer. |
| **Laundering that has to look plausible.** | Cash Cleaner shows hands-on laundering sells ($8.2M). Cartel Tycoon's automatic laundering broke production. | #27, #137, Update 2 | Keep laundering hands-on and readable, never automatic in the background. |
| **A late game that changes the job.** | Top complaint in Schedule I. Weedcraft ends in timers. Empire of Sin stops caring about money. Drug Dealer Simulator 2 becomes a slog. | #96, #128 | Design the late game before Early Access, not after. |
| **Saves and builds that hold.** | Schedule I's crash and save-loss complaints. Empire of Sin's broken campaigns. Baking Bad sunk by bugs and performance. | #95, #104 | Treat stability as a feature at every checkpoint. |
| **Crafting a wiki can't solve.** | Schedule I's mix calculators. Potion Craft's praised map. | #3, #19, #235 | The four rules in [crafting](#crafting-and-invented-chemistry). |
| **The law side, solo.** | The Precinct ($11.3M) and Contraband Police (about $10M net) are single-player. | #4, L30 | Consider the solo cop career before Update 5. |

## What this means for the plan

These are recommendations for your call. None of them changes the design doc until you decide.

1. **Lead with the case, not the drugs.** "Suspected of everything. Convicted of nothing." already says it. The Steam page, trailer and first screenshot should show the case building, because it's the one thing no competitor does.
2. **Never pitch it as "like Schedule I".** Clones earn under $25K. Name the game's own hooks instead.
3. **Keep stage 1 as planned.** The hands-on sims prove the one-room loop can sell. The fun check in week 24 is the right test.
4. **Price at $15 to $20 for Early Access.** That's where every hit in this research sits.
5. **Stability is a feature.** Saves that never break (#95) beat new content in reviews.
6. **Move the solo cop career (L30) earlier?** The single-player cop games sold as well as most crime games. It reuses the same systems and doesn't need big servers. This is a scope question for later, not for stage 1. *Decided on 21 December 2026: a one-hour test after stage 2, then decide ([the design](../proposals/solo-cop-career.md)).*
7. **Roleplay servers (#106) are a bonus, not the pitch.** GTA VI may reach PC with official roleplay before our Early Access.
8. **Plan the free demo around a moment.** Cash Cleaner's seasonal demo and Next Fest drove its wishlists. That belongs with the demo and Early Access plan (#221).
9. **Watch DRUG Schedule.** Its pitch (empty room, burner phone, fronts, snitches, undercover agents, crews of 4) is closest to ours, and it will be free.

## Open source: what we can use and what we can only learn from

*Researched on 23 December 2026. Every link was opened that day. This is not legal advice.*

**The short version.** A handful of free Unreal plugins have licenses that let their code ship inside a sold game, as long as we keep a notice file: Cog (debug windows), SPUD (saves), SUQS and SUDS (quests and dialogue), Flow Graph, Advanced Sessions and an ImGui plugin. Almost every open source *game* with systems like ours uses a license that does **not** let its code into our game (GPL, AGPL, CC BY-SA). Those are still very useful: we can read how they solved a problem and then write our own version. Two games are the exception (Space Station 14 and Daggerfall Unity use MIT for code), but they are written in C# for other engines, so in practice we learn from them too.

**How to read the tags.** *(source says)* means the repository, license file or docs state it. *(our guess)* means it is our own reading of how it fits. The licenses of Cog and Space Station 14 and the quoted lines of Epic's content agreement were checked a second time. "Not checked" means we did not open a page that proves it. Update dates were mostly not visible on the pages we opened, so we note a date only when a file showed one.

**Two things we could not open.** Epic's main engine license page (the Unreal Engine EULA) refused our reader, so the engine rule below comes from Epic's Content License Agreement, which we did open, plus a 2015 forum post that quotes the engine EULA. Read the engine EULA yourself in a browser before relying on it. GitHub folder pages also refused, so file paths below were checked one file at a time.

### A. Plugins and samples we could put in our Unreal game

| Project | What it has for us | Language or engine | License | Can its code go in our sold game? | Best lesson |
|---|---|---|---|---|---|
| [Cog](https://github.com/arnaud-jamin/Cog) | Debug windows for abilities, attributes, effects, tags, cheats, spawning, time scale, net emulation and more. Cheats are sent to the server to run. Off by default in shipping builds. Its sample was saved in Unreal 5.8. *(source says)* | Unreal C++, built on Dear ImGui | [MIT](https://raw.githubusercontent.com/arnaud-jamin/Cog/main/LICENSE) | Yes, with a notice | The debug room can be mostly windows, not level props. Cheats that run on the server match our "server is in charge" rule. *(our guess)* Linux support: not checked. |
| [SPUD](https://github.com/sinbad/SPUD) | Save game and level persistence for UE5. Actors opt in with a marker interface. Properties marked `SaveGame` are stored. Streamed levels keep their state. *(source says)* | Unreal C++ | [MIT](https://raw.githubusercontent.com/sinbad/SPUD/master/License.txt) | Yes, with a notice | It saves a snapshot of chosen objects. We already have our own save code, which writes each change as it happens and is tested without Unreal ([how it works](../../Plugins/FeloniousSim/Saving.md)). Do not switch. SPUD is worth reading later for how it keeps the state of levels that load and unload. The README does not mention multiplayer or Linux. *(our guess)* |
| [GASDocumentation](https://github.com/tranek/GASDocumentation) | The best known written guide to the Gameplay Ability System, with a small multiplayer sample project. Says it is current with Unreal 5.3. *(source says)* | Unreal C++ | [MIT](https://raw.githubusercontent.com/tranek/GASDocumentation/master/LICENSE) | Yes, with a notice | Read before writing our first ability. It is three engine versions behind 5.9, so check each call against Epic's docs. *(our guess)* |
| [Lyra Starter Game](https://dev.epicgames.com/documentation/en-us/unreal-engine/lyra-sample-game-in-unreal-engine) | Epic's sample game: a customized ability system, modular game feature plugins, UI, online multiplayer. Epic's page for it is written for 5.9. You get it from Fab. *(source says)* | Unreal C++ and Blueprints | [Epic Content License Agreement](https://www.unrealengine.com/eula/content). The Fab listing's own license line: not checked | Yes, in an Unreal game only. Not in a public repository (see part C) | Epic's own answer to "how do GAS, inventory and replication fit together". Large and hard for a beginner. Read parts, do not start from it. *(our guess)* |
| [Cropout sample](https://www.unrealengine.com/en-US/blog/cropout-casual-rts-game-sample-project) | Epic's farming themed sample. All Blueprint. Shows save and load, behavior trees, Common UI, Enhanced Input. Epic says its assets can be used in commercial Unreal projects. Needs 5.2.1 or later. *(source says)* | Unreal Blueprints | Same Epic content terms. *(our guess)* Not checked on Fab | Yes, in an Unreal game only | A small, finished, readable game loop. Solo only, so it does not show server rules. *(our guess)* |
| [SUQS](https://github.com/sinbad/SUQS) | Quest system. Quests live in data tables. Progress can be saved. Its [multiplayer guide](https://raw.githubusercontent.com/sinbad/SUQS/master/docs/Multiplayer.md) says to call the quest API only on the server and to build UI from a replicated view. *(source says)* | Unreal C++ | [MIT](https://raw.githubusercontent.com/sinbad/SUQS/master/License.txt) | Yes, with a notice | Matches two of our rules at once: data tables and server in charge. A candidate for orders and jobs later. *(our guess)* |
| [SUDS](https://github.com/sinbad/SUDS) | Dialogue written as plain text scripts: choices, branches, variables, events sent to code, an editor test tool, save support. Multiplayer is not mentioned. *(source says)* | Unreal C++ | [MIT](https://raw.githubusercontent.com/sinbad/SUDS/master/License.txt) | Yes, with a notice | Text files are easy for a new coder to edit and review. Could drive customer texts in solo. *(our guess)* |
| [Flow Graph](https://github.com/MothCocoon/FlowGraph) | A node graph for scripting the flow of events. Each node is an object that waits and reacts. Branch is named `5.x`. *(source says)* | Unreal C++ | [MIT](https://raw.githubusercontent.com/MothCocoon/FlowGraph/5.x/LICENSE) | Yes, with a notice | A base to build on, not a finished quest system. Networking and Linux: not checked. *(our guess)* |
| [ImGui for Unreal](https://github.com/VesCodes/ImGui) | Puts Dear ImGui in Unreal. Each play-in-editor session gets its own context. Can draw remotely for a dedicated server. *(source says)* | Unreal C++ | [MIT](https://raw.githubusercontent.com/VesCodes/ImGui/Main/LICENSE) | Yes, with a notice | Only needed if we want our own debug windows without Cog. *(our guess)* |
| [Advanced Sessions](https://github.com/mordentral/AdvancedSessionsPlugin) | Blueprint nodes for hosting and finding sessions, plus a Steam part. The page still says "for UE4", but its plugin file's version name is 5.9. *(source says)* | Unreal C++ | [MIT style](https://raw.githubusercontent.com/mordentral/AdvancedSessionsPlugin/master/LICENSE.txt) (GitHub labels it MIT) | Yes, with a notice | For the co-op stage, not the demo. *(our guess)* |
| [Daedalic Test Automation](https://github.com/DaedalicEntertainment/ue4-test-automation) | Blueprint integration tests with arrange, act, assert, plus reports for build servers. Supports Unreal 4.23 to 4.27 only and needs an engine built from source. *(source says)* | Unreal C++ | [MIT](https://raw.githubusercontent.com/DaedalicEntertainment/ue4-test-automation/develop/LICENSE) | Yes, with a notice, but too old to use | Borrow the test shape (arrange, act, assert). Use Unreal's built-in automation tests instead. *(our guess)* |
| [Elementus Inventory](https://github.com/lucoiso/UEElementusInventory) | Inventory built on primary asset IDs and the Asset Manager. Archived by its owner on 11 October 2024. *(source says)* | Unreal C++ | [MIT](https://raw.githubusercontent.com/lucoiso/UEElementusInventory/main/LICENSE) | Yes, with a notice, but abandoned | Items as data assets with IDs is the pattern to copy in our own code. *(our guess)* |

**Not found or not checked:** we found no open source Unreal plugin for economy, and no utility AI plugin with a confirmed free license. Searches turned up Wise Feline Lite and others; their licenses are not checked. A current open source, replicated inventory plugin was not found either. Most are paid on Fab.

### B. Open source games to learn the approach from

| Project | What it has for us | Language or engine | License | Can its code go in our sold game? | Best lesson |
|---|---|---|---|---|---|
| [Space Station 14](https://github.com/space-wizards/space-station-14) | Plant growing ([plant holder](https://raw.githubusercontent.com/space-wizards/space-station-14/master/Content.Shared/Botany/Components/PlantHolderComponent.cs) with age, health, dead, ready for harvest and a 15 second cycle), invented chemistry in data files (`Resources/Prototypes/Reagents/`), cargo orders (`Content.Server/Cargo/`), [criminal records](https://raw.githubusercontent.com/space-wizards/space-station-14/master/Content.Shared/Security/SecurityStatus.cs) with statuses from Suspected to Wanted, Detained and Paroled. Has test projects. *(source says)* | C#, own engine | Code [MIT](https://raw.githubusercontent.com/space-wizards/space-station-14/master/LICENSE.TXT). Art and sound mostly CC BY-SA 3.0, some non-commercial *(source says)* | Code: yes with a notice, but it is C# for another engine, so only learn from it. Art, sound and data: no | The closest match to our whole design. Plants tick slowly, the server owns state, and every reagent is a made-up one in a data file. *(our guess)* |
| [tgstation (Space Station 13)](https://github.com/tgstation/tgstation) | Deep plant genetics (`code/modules/hydroponics/`), cargo (`code/modules/cargo/`). *(source says the folders exist; depth is our guess)* | DM (BYOND) | Code [AGPL v3](https://raw.githubusercontent.com/tgstation/tgstation/master/LICENSE). Icons and sound CC BY-SA 3.0 *(source says)* | Only learn from it | Plant traits that combine make naming a strain feel earned. *(our guess)* |
| [Daggerfall Unity](https://github.com/Interkarma/daggerfall-unity) | Crime and law: a legal reputation per region, a list of crimes, guards that spawn ([PlayerEntity.cs](https://raw.githubusercontent.com/Interkarma/daggerfall-unity/master/Assets/Scripts/Game/Entities/PlayerEntity.cs)); a [court screen](https://raw.githubusercontent.com/Interkarma/daggerfall-unity/master/Assets/Scripts/Game/UserInterfaceWindows/DaggerfallCourtWindow.cs) with fines, prison days and banishment; guilds; saves. Needs the original game's files for art. *(source says)* | C#, Unity | Code [MIT](https://raw.githubusercontent.com/Interkarma/daggerfall-unity/master/LICENSE). Art comes from the original game | Code: yes with a notice, but it is Unity C#, so only learn from it. It remakes an old commercial game, so never copy its numbers or text | Getting caught leads to a court scene with outcomes, which is our "getting caught opens new play" gap. *(our guess)* |
| [Endless Sky](https://github.com/endless-sky/endless-sky) | Reputation with each government, offenses, bribes, and fines at most once per day ([Politics.h](https://raw.githubusercontent.com/endless-sky/endless-sky/master/source/Politics.h)); trade prices (`source/Trade.cpp`); all content in text data files; unit tests. *(source says)* | C++ | Code [GPL 3 or later](https://raw.githubusercontent.com/endless-sky/endless-sky/master/copyright). Images CC BY-SA 4.0 or public domain, file by file *(source says)* | Only learn from it | One table says how an act toward group A changes what group B thinks of you. Good model for gangs, police and customers. *(our guess)* |
| [dopewars](https://github.com/benmwebb/dopewars) | The grandfather of our genre: buy low, sell high, debt and bank interest each turn, police encounters. Has a server side file ([serverside.c](https://raw.githubusercontent.com/benmwebb/dopewars/develop/src/serverside.c)). *(source says)* | C | [GPL 2](https://raw.githubusercontent.com/benmwebb/dopewars/develop/LICENCE) | Only learn from it | How few rules a fun price loop needs. Even this tiny game keeps the rules on a server. *(our guess)* |
| [Liberal Crime Squad](https://github.com/bregma/Liberal-Crime-Squad) (a fork) | A crime group sim with a justice step (`src/monthly/justice.cpp`) and sieges on safehouses (`src/daily/siege.cpp`). *(source says the files exist; trials and prison detail not checked)* | C++ *(our guess; the page shows no language)* | [GPL 2](https://raw.githubusercontent.com/bregma/Liberal-Crime-Squad/master/COPYING) | Only learn from it | Justice runs as a monthly step, not in real time. That is cheap to simulate. *(our guess)* |
| [Cataclysm: Dark Days Ahead](https://github.com/CleverRaven/Cataclysm-DDA) | Factions, NPC trade (`src/npctrade.cpp`), saves (`src/savegame.cpp`), all content in JSON (`data/json/`), a large `tests` folder. *(source says)* | C++ | [CC BY-SA 3.0](https://raw.githubusercontent.com/CleverRaven/Cataclysm-DDA/master/LICENSE.txt) for code and data *(source says)* | Only learn from it | The best example of "every number lives in data" plus tests that run with no graphics. *(our guess)* |
| [OpenTTD](https://github.com/OpenTTD/OpenTTD) | Economy (`src/economy.cpp`), town ratings (`src/town_cmd.cpp`), saves (`src/saveload/`). *(source says the files exist)* | C++ | [GPL 2](https://raw.githubusercontent.com/OpenTTD/OpenTTD/master/COPYING.md) | Only learn from it | A long-lived save format that old saves still load into. *(our guess, not checked)* |
| [Naev](https://github.com/naev/naev) | Economy (`src/economy.c`), factions (`src/faction.rs`). GitHub is now a mirror; the project moved to Codeberg. *(source says)* | C, Lua, Rust | Code [GPL 3](https://raw.githubusercontent.com/naev/naev/main/LICENSE). Data CC BY-SA 4.0 *(source says)* | Only learn from it | Standing with a faction gates what you can buy and where you can go. *(our guess)* |
| [Oolite](https://raw.githubusercontent.com/OoliteProject/oolite/master/LICENSE.md) (license file; home page not opened) | A legal status number and bounty saved on the player ([PlayerEntity.m](https://raw.githubusercontent.com/OoliteProject/oolite/master/src/Core/Entities/PlayerEntity.m)); trade goods in a config file. *(source says)* | Objective-C | Code GPL 2 or later. Art and config files GPL 2 or CC BY-NC-SA 3.0 *(source says)* | Only learn from it | One number for "how wanted you are" is enough for a first version of heat. *(our guess)* |
| [Pioneer](https://raw.githubusercontent.com/pioneerspacesim/pioneer/master/README.md) (README; home page not opened) | Crime tracking ([CrimeTracking.lua](https://raw.githubusercontent.com/pioneerspacesim/pioneer/master/data/modules/CrimeTracking/CrimeTracking.lua)) and economy (`data/libs/Economy.lua`) as script modules. *(source says)* | C++ and Lua | Code [GPL 3](https://raw.githubusercontent.com/pioneerspacesim/pioneer/master/licenses/GPL-3.txt). A CC BY-SA 3.0 file sits beside it; which assets it covers: not checked | Only learn from it | Crime is its own small module that listens for events. That is our "one event list" rule. *(our guess)* |
| [Luanti farming mod](https://raw.githubusercontent.com/luanti-org/minetest_game/master/mods/farming/license.txt) (license file; home page not opened) | Crops grow in steps on random timers and only inside a light range ([api.lua](https://raw.githubusercontent.com/luanti-org/minetest_game/master/mods/farming/api.lua)). *(source says)* | Lua | Mod code MIT. The [game around it](https://raw.githubusercontent.com/luanti-org/minetest_game/master/LICENSE.txt) is LGPL 2.1 with CC BY-SA 3.0 media *(source says)* | Mod code: yes with a notice, but it is Lua, so only learn from it | The shortest readable plant growth model we found: one file of a few hundred lines. *(our guess)* |
| [The Dark Mod](https://raw.githubusercontent.com/stgatilov/darkmod_src/trunk/LICENSE.txt) (license file from a GitHub mirror; home page not opened) | Guard AI as separate states: idle, observant, suspicious, searching, agitated searching, combat (`game/ai/States/`). *(source says the files exist)* | C++ | Code GPL 3 or later. Maps, art and sound CC BY-NC-SA 3.0 *(source says)* | Only learn from it | Suspicion climbs a ladder of states and can climb back down. Good for police and nosy neighbors. *(our guess)* |
| [Veloren](https://raw.githubusercontent.com/veloren/veloren/master/README.md) (README from a GitHub mirror; main home is GitLab) | Trading (`common/src/trade.rs`) and a slow world simulation (`rtsim/`). *(source says the files exist)* | Rust | [GPL 3](https://raw.githubusercontent.com/veloren/veloren/master/LICENSE) | Only learn from it | NPCs far from the player run on a cheap, slow simulation. *(our guess, not checked)* |

**Dropped or not checked:** Simutrans (OpenTTD covers the same ground). Open source Godot farming and tycoon samples turned up in search (for example Croptails and Serfdom) but were not opened; they are GDScript and would only show the idea.

### C. License guide for our case (plain words, not legal advice)

- **Fine to put in a sold, closed game, with a notice:** MIT, BSD and Apache 2.0. The 2015 forum post that quotes the engine EULA lists BSD, MIT, Microsoft Public and Apache as allowed. *(source says: [forum post](https://forums.unrealengine.com/t/general-public-license-gpl-or-free-software/328172/2), not written by Epic staff as far as the page shows)* zlib is in the same family. *(our guess; not checked today)*
- **Epic's own samples (Lyra, Cropout) and Fab content:** usable inside our game. The [Epic Content License Agreement](https://www.unrealengine.com/eula/content) lets content ship "incorporated in object code format only as an inseparable part of a Project". *(source says)* The same page generally bars sharing that content in source form with third parties. *(source says)* Our repository is public, so copying Lyra code or assets into it would break that. **Switch the repository to private first**, the same rule we already have for bought assets. *(our guess)*
- **Not allowed: GPL and AGPL.** These say that a program built with their code must be released under the same license, source included. Epic's content agreement bars combining its content with code under licenses such as the GNU GPL or Creative Commons Attribution-ShareAlike. *(source says, section 5(b))* The forum post quotes the engine EULA saying the same for the engine itself. *(source says)* So GPL code cannot sit in an Unreal game at all, sold or free.
- **LGPL is a trap in Unreal.** Epic's text allows LGPL only when the game merely links to it dynamically as a shared library. *(source says, in our words)* Unreal normally packs a shipped game into one program file, which is static linking. *(our guess; not checked today)* Treat LGPL as "no" unless it ships as a separate library file and someone who knows has checked it.
- **CC BY-SA** (ShareAlike) is named by Epic as not compatible. *(source says)* Note that Cataclysm uses it for its code and Space Station 14 for most art. **CC BY-NC** (NonCommercial) cannot be in a game that is sold. Space Station 14's own README says such assets must be removed before commercial use. *(source says)* Plain **CC BY** and **CC0** assets are fine with credit; not checked against Epic's terms today.
- **"Learn from the approach, write our own" in practice.** Ideas, rules and mechanics are free to learn from: "plants update every 15 seconds", "fines at most once a day", "suspicion climbs in steps". Copying is not: code, comments, text, names, data tables with their numbers, art or sound. Read, close the tab, describe the idea in our own words in the design doc, then write new code from that description. Never paste GPL code into a chat and ask for an Unreal version; a translation is still a copy. *(our guess)*
- **No license file means no permission.** A public repository with no license is "all rights reserved". *(our guess; general rule, not checked today)*
- **The attribution chore.** MIT says the copyright line and permission text must be "included in all copies or substantial portions". *(source says, in every MIT file above)* We already have the place for this: the [credits page](../legal/credits.md) and its `credits.txt`, which every build carries. For each thing we add: name, link, version or date taken, license name, and the license text. Add the row in the same commit that adds the code. *(our guess)*
- **The engine EULA changes.** Epic's [change log](https://www.unrealengine.com/en-US/eula-change-log/unreal) lists update 23, dated 10 December 2026, and says in one line that it simplifies the agreement and allows source code distribution. *(source says)* We have not read what that changes for a public repository or for the rules above. Read the current text in a browser before relying on any of this, and again before the first sale.

### D. Stay away from

We did not search for these and did not open any. They are listed so we know the category when we see it.

- **Decompiled game code.** Tools can turn a closed game's files back into readable code. That code still belongs to the studio. Reading it and then writing something similar puts our whole game at risk.
- **Mods and remakes built from decompiled files.** Many mods for closed games, including popular crime sims, start from the game's decompiled code. A friendly license on the mod does not make the game's code free. If a repository for Schedule I or a similar game shows up in a search, do not open its code.
- **Leaked source code**, from any game, however old.
- **Datamined numbers and text:** price tables, recipes, item lists and dialogue pulled out of a closed game's files. Learn from playing and from what reviews say instead.
- **Ripped art, sound and music**, and paid Fab plugins re-uploaded to GitHub.
- **Also for our content rules:** open source games may hold real-world drug detail. Our cooked products use invented chemistry only, so take the system shape (Space Station 14's made-up reagents are the model) and never the details.

### Worth a closer look first: for the demo (debug room, abilities, tests)

1. **Cog.** Try it in the [debug room](../guides/debug-room.md), next to the typed commands we already have. Check it compiles on Linux with 5.9 first. *(our guess)*
2. **Unreal's built-in automation tests,** not an outside test plugin. The one open source test plugin we found stops at Unreal 4.27. *(our guess)*
3. **GASDocumentation.** Read the parts on abilities and attributes before the first networked action (harvest). *(our guess)*
4. **Space Station 14's plant holder and the Luanti farming mod.** Two small, readable plant models to compare with ours before we lock the growth rules. *(our guess)*
5. **Cataclysm's and Endless Sky's test folders.** See how a game checks its rules without graphics, then shape our 100-day test the same way. *(our guess)*

### Worth a closer look later

1. **SUQS** for orders and jobs, when there is more than one kind of order.
2. **SUDS or Flow Graph** for customer conversations and story beats.
3. **Endless Sky's politics and Daggerfall Unity's court** when we build reputation, the case and what happens after an arrest.
4. **The Dark Mod's suspicion states** when police and neighbors start watching.
5. **Advanced Sessions** when co-op and Steam invites start. All five are *(our guess)* on timing.

## Sources

Every page below was opened on 21 December 2026. The pages behind the two parts added on 23 December are linked where they are used, and the main ones are listed at the end.

**Market data:** [AppMagic on Steam crime games, 16 Dec 2026](https://appmagic.rocks/blog/steam-crime-games-2026), [GameDiscoverCo on Cash Cleaner](https://newsletter.gamediscover.co/p/how-cash-cleaner-simulator-hit-100k), [Game World Observer on simulator medians](https://gameworldobserver.com/2024/07/02/simulator-games-trend-drug-dealer-simulator-2-100k-copies), [Raijin player counts](https://raijin.gg/app/3164500/Schedule_I/player-count), [TweakTown on Schedule I's peak](https://www.tweaktown.com/news/104474/schedule-hits-459k-peak-players-the-most-by-solo-developer-in-steam-history/index.html)

**Schedule I:** [Notebookcheck](https://www.notebookcheck.net/New-dealer-simulation-dominates-on-Steam-99-positive-reviews-and-three-time-No-1-in-SteamDB-charts.986388.0.html), [Vaporlens](https://vaporlens.app/app/3164500/schedule_i.md), [PC Gamer mixing guide](https://www.pcgamer.com/games/sim/best-schedule-1-mixing-recipes-guide), [Destructoid on the recipe calculator](https://www.destructoid.com/how-to-use-schedule-1-recipe-calculator/), [Prima Games on the cartel](https://primagames.com/tips/how-does-the-cartel-work-in-schedule-1), [Switchblade Gaming update guide](https://www.switchbladegaming.com/schedule-i/update-guide-2026/), [Game8 on the studio](https://game8.co/articles/latest/schedule-is-one-guy-dev-team-expands-but-updates-wont-be-faster), [Techloy on Game Pass](https://www.techloy.com/brief/schedule-i-crime-sim-joins-xbox-game-pass-in-december-jzutok/), [VICE on Australia](https://www.vice.com/en/article/schedule-1-developer-responds-after-drug-dealing-sim-is-banned-temporarily-in-australia), [Australian Classification](https://www.classification.gov.au/titles/schedule-i)

**Other crime games:** [Drug Dealer Simulator on Steam](https://store.steampowered.com/app/682990), [Drug Dealer Simulator 2 on Steam](https://store.steampowered.com/app/1708850), [WN Hub on Drug Dealer Simulator 2 sales](https://wnhub.io/news/finance/item-46412), [Weed Shop 3 on Steam](https://store.steampowered.com/app/1182110), [PC Gamer on Weedcraft Inc](https://pcgamer.com/weedcraft-inc-review), [Sportskeeda on Cartel Tycoon](https://www.sportskeeda.com/esports/cartel-tycoon-review-putting-new-spin-crime-sim-genre), [PC Gamer on Empire of Sin](https://pcgamer.com/empire-of-sin-review), [Vaporlens on Baking Bad](https://vaporlens.app/app/3107310/baking_bad.md), [Schedule Store Simulator on Steam](https://store.steampowered.com/app/4091920), [Pure Xbox on Schedule 1: Dope Empire](https://www.purexbox.com/games/xbox-series-x/schedule_1_dope_empire), [GAMINGbible on DRUG Schedule](https://www.gamingbible.com/news/platform/steam/drug-schedule-free-game-2026-625941-20260106), [I Know a Guy on Steam](https://store.steampowered.com/app/4173620/I_Know_a_Guy), [GameGrin on Crime Simulator](https://www.gamegrin.com/reviews/crime-simulator-review/)

**Law and prison:** [Game World Observer on Contraband Police](https://gameworldobserver.com/2024/03/25/contraband-police-sales-800k-copies-10-million-revenue), [Gamepressure on Contraband Police](https://gamepressure.com/newsroom/contraband-police-goes-big-on-steam-playway-shows-numbers/zf53cd), [Paradox on Prison Architect 2](https://www.paradoxinteractive.com/media/press-releases/paradox-interactive/prison-architect-2-is-coming-spring-2027)

**Hands-on sims:** [iXBT on Supermarket Simulator](https://ixbt.games/news/2025/06/21/vysla-polnaya-versiya-tureckogo-xita-s-93-polozitelnyx-otzyvov-v-steam.html), [GamesRadar on TCG Card Shop Simulator](https://www.gamesradar.com/games/simulation/tcg-card-shop-simulator-finally-hits-1-0-on-steam-after-4-million-players-96-percent-positive-reviews-and-2-years-in-early-access/), [Outlook Respawn on its solo developer](https://respawn.outlookindia.com/gaming/gaming-originals/the-solo-dev-who-built-a-card-shop-game-and-watched-it-explode), [PCGamesN on Big Ambitions](https://www.pcgamesn.com/big-ambitions/1-0-tycoon-life-sim)

**Crafting:** [Wikipedia on Potion Craft](https://en.wikipedia.org/wiki/Potion_Craft), [Wikipedia on Big Pharma](https://en.wikipedia.org/wiki/Big_Pharma_(video_game)), [CGMagazine on Brewmaster](https://www.cgmagonline.com/review/game/brewmaster-beer-brewing-simulator-review)

**Roleplay and GTA VI:** [LOW.MS on GTA VI for PC](https://low.ms/blog/gta-6-online-pc-release-whats-confirmed), [TweakTown on NoPixel](https://www.tweaktown.com/news/107861/rockstar-confirms-partner-for-grand-theft-auto-6-roleplaying/index.html)

**How the games play (23 December 2026):** [PC Gamer on Schedule I's hand games](https://pcgamer.com/games/sim/schedule-1-is-great-because-it-knows-crafting-sucks-unless-you-turn-everything-into-a-fun-minigame), [Switchblade Gaming beginner's guide](https://www.switchbladegaming.com/schedule-i/beginners-guide-2/), [Switchblade Gaming on customer loyalty](https://www.switchbladegaming.com/schedule-i/customer-loyalty-guide/), [GamerBlurb on counter-offers](https://gamerblurb.com/articles/schedule-1-counter-offer-guide), [Pro Game Guides beginner's guide](https://progameguides.com/schedule-i/schedule-i-beginners-guide-money-escaping-cops-recipes-and-more/), [Deltia's Gaming on curfew](https://deltiasgaming.com/?p=207115), [Deltia's Gaming on police](https://deltiasgaming.com/?p=208265), [Schedule I on Steam](https://store.steampowered.com/app/3164500/Schedule_I/), [Schedule I: Free Sample on Steam](https://store.steampowered.com/app/3205720/Schedule_I_Free_Sample/), [GamesRadar+ on the backup plan](https://www.gamesradar.com/games/simulation/creator-of-drug-lord-hit-schedule-1-had-a-backup-plan-so-that-if-steam-wouldnt-take-it-for-whatever-reason-i-could-just-pivot-it-to-be-a-farming-game-and-strip-all-the-drug-stuff-out), [MKAU Gaming on I Know a Guy](https://www.mkaugaming.com/all-review-list/i-know-a-guy-shady-life-simulator-steam-review/), [GamingTrend on Drug Dealer Simulator](https://gamingtrend.com/reviews/im-holding-this-for-a-friend-drug-dealer-simulator-review), [GameGrin on Dealer's Life 2](https://gamegrin.com/reviews/dealers-life-2-review)

**Open source and licenses (23 December 2026):** each project and license file is linked in [the tables](#open-source-what-we-can-use-and-what-we-can-only-learn-from). Epic's terms: [Content License Agreement](https://www.unrealengine.com/eula/content), [engine license change log](https://www.unrealengine.com/en-US/eula-change-log/unreal)
