# Similar games: what sells, what players say, and the gaps we can fill

*Researched on 21 December 2026. Every link was opened that day.*

**The short version.** One game, Schedule I, earns more than 70% of the money made by crime games on Steam, and the games that copy it flop. The crime games that do well each own a different hook: the cop's side (The Precinct), co-op break-ins (Crime Simulator), laundering by hand (Cash Cleaner Simulator), or a pizza shop with favors out back (I Know a Guy). No game makes **a case that builds against you** the center of play, and no game lets **getting caught open new play**. Those two gaps line up with what Felonious Activity already plans, so they should lead how we describe and market it.

This builds on [Outside ideas and suggestions](https://claude.ai/artifact/3U6qgjL9cwvhxiCHgiuFzx) (ideas O1 to O46, which became #95 to #140 in the [design doc](https://claude.ai/artifact/Ptj1GLUosdvbepAJHhhn6y)). That research covered what Schedule I players ask for and lessons from games outside the genre. This one covers the market itself: who the competitors are, what they charge, how they sold, what reviews praise and complain about, and where the openings are. Numbers like #27 are idea numbers in the design doc.

## How to read the numbers

- **Estimates disagree.** Sales trackers guess from public data, and they can be far apart. For Schedule I, AppMagic estimates 10.7 million copies and Raijin estimates 6.6 million. Treat any estimate as a rough size, and trust numbers a developer or publisher announced more.
- **Revenue is gross** (before Steam's cut, taxes and refunds) unless it says net.
- **Prices are US list prices** on Steam.
- **Review scores** are the share of positive Steam user reviews.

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

**What it is.** By Bunch'o'Nerds, Early Access April 2026 and full release September 2026, $12.99. Run a pizza shop by day and do illegal favors for NPCs out back: get rid of evidence, order restricted goods online and so on. Each job raises pay, risk and police attention. The shop and the underworld have separate reputations. Solo or co-op for 4 ([Steam](https://store.steampowered.com/app/4173620/I_Know_a_Guy)).

**Reviews and sales.** 90% of 685 positive, 97% recently. About $1.7M ([AppMagic](https://appmagic.rocks/blog/steam-crime-games-2026)).

**What we take from it.** A legal front with its own reputation, side by side with the crime, is a hook players like. That's our fronts (#29) and cover life (#108), and it says two separate reputations work.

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

## Sources

Every page below was opened on 21 December 2026.

**Market data:** [AppMagic on Steam crime games, 16 Dec 2026](https://appmagic.rocks/blog/steam-crime-games-2026), [GameDiscoverCo on Cash Cleaner](https://newsletter.gamediscover.co/p/how-cash-cleaner-simulator-hit-100k), [Game World Observer on simulator medians](https://gameworldobserver.com/2024/07/02/simulator-games-trend-drug-dealer-simulator-2-100k-copies), [Raijin player counts](https://raijin.gg/app/3164500/Schedule_I/player-count), [TweakTown on Schedule I's peak](https://www.tweaktown.com/news/104474/schedule-hits-459k-peak-players-the-most-by-solo-developer-in-steam-history/index.html)

**Schedule I:** [Notebookcheck](https://www.notebookcheck.net/New-dealer-simulation-dominates-on-Steam-99-positive-reviews-and-three-time-No-1-in-SteamDB-charts.986388.0.html), [Vaporlens](https://vaporlens.app/app/3164500/schedule_i.md), [PC Gamer mixing guide](https://www.pcgamer.com/games/sim/best-schedule-1-mixing-recipes-guide), [Destructoid on the recipe calculator](https://www.destructoid.com/how-to-use-schedule-1-recipe-calculator/), [Prima Games on the cartel](https://primagames.com/tips/how-does-the-cartel-work-in-schedule-1), [Switchblade Gaming update guide](https://www.switchbladegaming.com/schedule-i/update-guide-2026/), [Game8 on the studio](https://game8.co/articles/latest/schedule-is-one-guy-dev-team-expands-but-updates-wont-be-faster), [Techloy on Game Pass](https://www.techloy.com/brief/schedule-i-crime-sim-joins-xbox-game-pass-in-december-jzutok/), [VICE on Australia](https://www.vice.com/en/article/schedule-1-developer-responds-after-drug-dealing-sim-is-banned-temporarily-in-australia), [Australian Classification](https://www.classification.gov.au/titles/schedule-i)

**Other crime games:** [Drug Dealer Simulator on Steam](https://store.steampowered.com/app/682990), [Drug Dealer Simulator 2 on Steam](https://store.steampowered.com/app/1708850), [WN Hub on Drug Dealer Simulator 2 sales](https://wnhub.io/news/finance/item-46412), [Weed Shop 3 on Steam](https://store.steampowered.com/app/1182110), [PC Gamer on Weedcraft Inc](https://pcgamer.com/weedcraft-inc-review), [Sportskeeda on Cartel Tycoon](https://www.sportskeeda.com/esports/cartel-tycoon-review-putting-new-spin-crime-sim-genre), [PC Gamer on Empire of Sin](https://pcgamer.com/empire-of-sin-review), [Vaporlens on Baking Bad](https://vaporlens.app/app/3107310/baking_bad.md), [Schedule Store Simulator on Steam](https://store.steampowered.com/app/4091920), [Pure Xbox on Schedule 1: Dope Empire](https://www.purexbox.com/games/xbox-series-x/schedule_1_dope_empire), [GAMINGbible on DRUG Schedule](https://www.gamingbible.com/news/platform/steam/drug-schedule-free-game-2026-625941-20260106), [I Know a Guy on Steam](https://store.steampowered.com/app/4173620/I_Know_a_Guy), [GameGrin on Crime Simulator](https://www.gamegrin.com/reviews/crime-simulator-review/)

**Law and prison:** [Game World Observer on Contraband Police](https://gameworldobserver.com/2024/03/25/contraband-police-sales-800k-copies-10-million-revenue), [Gamepressure on Contraband Police](https://gamepressure.com/newsroom/contraband-police-goes-big-on-steam-playway-shows-numbers/zf53cd), [Paradox on Prison Architect 2](https://www.paradoxinteractive.com/media/press-releases/paradox-interactive/prison-architect-2-is-coming-spring-2027)

**Hands-on sims:** [iXBT on Supermarket Simulator](https://ixbt.games/news/2025/06/21/vysla-polnaya-versiya-tureckogo-xita-s-93-polozitelnyx-otzyvov-v-steam.html), [GamesRadar on TCG Card Shop Simulator](https://www.gamesradar.com/games/simulation/tcg-card-shop-simulator-finally-hits-1-0-on-steam-after-4-million-players-96-percent-positive-reviews-and-2-years-in-early-access/), [Outlook Respawn on its solo developer](https://respawn.outlookindia.com/gaming/gaming-originals/the-solo-dev-who-built-a-card-shop-game-and-watched-it-explode), [PCGamesN on Big Ambitions](https://www.pcgamesn.com/big-ambitions/1-0-tycoon-life-sim)

**Crafting:** [Wikipedia on Potion Craft](https://en.wikipedia.org/wiki/Potion_Craft), [Wikipedia on Big Pharma](https://en.wikipedia.org/wiki/Big_Pharma_(video_game)), [CGMagazine on Brewmaster](https://www.cgmagonline.com/review/game/brewmaster-beer-brewing-simulator-review)

**Roleplay and GTA VI:** [LOW.MS on GTA VI for PC](https://low.ms/blog/gta-6-online-pc-release-whats-confirmed), [TweakTown on NoPixel](https://www.tweaktown.com/news/107861/rockstar-confirms-partner-for-grand-theft-auto-6-roleplaying/index.html)
