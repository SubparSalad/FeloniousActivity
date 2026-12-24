# Achievements and tracked stats

**In one line:** the game remembers how you played, and gives you a nod for playing small, careful or kind as readily as for getting rich.

| | |
| --- | --- |
| **Fits** | Nothing in the Unreal version one. It starts counting in demo version 6, with the end-of-demo stats (#230). Steam achievements arrive with stage 4. The browser game counts version one's eleven already, as [jobs and a sticker book](../browser/mobile-game.md#the-build-order) |
| **What exists** | This page, 58 achievements in [DT_Achievements](../../Data/Progression/DT_Achievements.csv), the 62 numbers behind them in [DT_TrackedStats](../../Data/Progression/DT_TrackedStats.csv), and a check that both hold together |
| **What doesn't** | Any code in the Unreal game. Nothing adds these numbers up there yet, and its save has no place for them |

## The short version

- **Eight ways to play, and money is one of them.** Five of the 54 achievements at launch are for money. As many are for staying small, and twice as many for staying quiet.
- **Nothing pops up in the room.** An achievement shows with the day's summary or on the last card, because one that popped up at the door would tell you what the game is hiding.
- **They give nothing.** No cash, no perk, no head start.
- **One list of numbers.** Titles, achievements and the end card all read the same stats, so nothing is counted twice in two ways.
- **Nearly everything is already recorded.** The simulation says when a sale, a rent or a knock happens. What's missing is something that adds it up and remembers it.
- **Steam gives a new game 100.** We plan 54 by Early Access, so each update can bring its own.

## The rules

What an achievement may be for:

1. **A way of playing, not an amount of playing.** Apart from *The Way Out*, which is the end of the whole story, the longest takes 100 in-game days. Many take one good week.
2. **Every one about money has a small twin.** *Ten Grand* sits next to *Small Business*, and a careful player with two plants earns both.
3. **Nothing is lost for good.** A missed one comes around in the next run. The ones that depend on luck count over all your runs.
4. **Coming back counts, losing doesn't.** Being evicted or caught earns nothing. Starting over and making the first rent does.

What no achievement is ever for:

- **Using product**, by the player or anyone else ([content rule 3](../content-rules.md#the-rules)). Australia refuses games that reward it.
- **Cheating people or selling to someone in trouble.** *Not Tonight* is for looking after Lenny. There is nothing for the other choice.
- **Betting.** No wins, no streaks.
- **Fast hands or good hearing.** The [accessibility settings](../demo/settings-and-accessibility.md) never switch achievements off.

`python3 Tools/check-data.py` holds the table to most of this: the limits, the balance between the eight ways to play, names that suit all ages, and no stat that counts something on the second list.

## When you see one

| | When | Why |
| --- | --- | --- |
| Most of them | With the day's summary, after you lie down | The room stays quiet while you play, and nothing gives away a bag's true weight or who smelled what |
| Five that need an ending | On the card when you move up | *Never sold to Mitch* can only be said once the run is over, and saying it sooner would tell you who Mitch is |

Four are marked as spoilers. Steam hides those until they're earned: *Kevin*, *The Good Wrench*, *Something About Mitch* and *The Last Tenant*.

## The list

**When** is the demo version, or the stage or update for what comes after the demo. The table has the exact number each one needs.

### The grower

| Name | What to do | When |
| --- | --- | --- |
| From Scratch | Harvest your first plant. | 1 |
| Not a Dry Day | Harvest a plant that never once went thirsty. | 1 |
| Steady Hands | Trim a plant almost perfectly. | 1 |
| Top Shelf | Grow a batch that grades Loud or better. | 4 |
| Better Than Last Time | Harvest a better batch than the one before. | 4 |
| Chip off the Old Block | Take a cutting and get it to root. | 4 |
| Plant Doctor | Cure something that was wrong with a plant. | 4 |
| One of Each | Harvest four different strains, over as many runs as it takes. | 4 |

### Fair dealing

| Name | What to do | When |
| --- | --- | --- |
| To the Gram | Sell five bags in a row at exactly the right weight. | 1 |
| Fair Enough | Meet a customer in the middle five times. | 1 |
| Not Selling That | Throw out a bad batch instead of selling it. | 3 |
| Funny Money | Spot a fake bill before the buyer leaves. | 3 |
| On the First Knock | Open the door on time five times in a row. | 3 |
| Square | Pay the Plumber back on time. | 4 |
| Twenty-Five Straight | Sell twenty-five bags in a row at exactly the right weight. | Stage 2 |

### People

| Name | What to do | When |
| --- | --- | --- |
| Everybody Got Theirs | Go a whole week without one customer leaving empty-handed. | 1 |
| Good Neighbors | Get on Doreen's good side. | 2 |
| The Usual | Have two loyal customers. | 3 |
| Second Chances | Win back a customer who had stopped trusting you. | 3 |
| Good for It | Let somebody pay later, and get paid. | 3 |
| Not Tonight | Look after a customer in trouble instead of selling to them. | 3 |
| Payday | Pay everyone who works for you on time, ten paydays in a row. | Update 2 |
| Nobody Left Inside | Bail out somebody who works for you. | Update 2 |

### Quiet

| Name | What to do | When |
| --- | --- | --- |
| Quiet Week | Sell three bags in a week without anyone noticing a thing. | 2 |
| What Smell? | Harvest a plant without the neighbors ever bringing up the smell. | 2 |
| Nothing to See Here | Pass a building inspection. | 2 |
| Good Evening, Deputy | Open the door to a police knock with nothing in sight. | 2 |
| Never Heard a Thing | Move up without people ever talking about you. | 6 |
| Something About Mitch | Move up without ever selling to Mitch. | 6 |
| Cold Case | Have a case against you go cold. | Stage 2 |
| Clean House | Have a search come up empty. | Stage 2 |
| Mirror, Signal | Finish five clean delivery runs in a row, by bike or car. | Stage 3 |
| The Numbers Add Up | Keep eight weeks of books nobody would question. | Stage 3 |
| Not a Word | Keep quiet in questioning until your lawyer gets there. | Update 3 |

### Staying small

| Name | What to do | When |
| --- | --- | --- |
| On the Books | Take the job at the garden store. | 5 |
| Small Circle | Move up with three customers or fewer. | 6 |
| One at a Time | Move up without ever growing two plants at once. | 6 |
| Enough | Pay a week's bills from four sales or fewer. | Stage 2 |
| Small Business | Go 60 days without ever growing more than two plants at once. | Stage 3 |

### Getting by

| Name | What to do | When |
| --- | --- | --- |
| Still Here | Pay the rent on time. | 1 |
| Cutting It Fine | Pay the rent with $40 or less left in the jar. | 1 |
| Moving Day | Save enough to move somewhere better. | 6 |
| Second Lease | Lose the place, start over, and pay the first rent on time. | 6 |
| A Hundred Days | Stay in business for 100 days. | Stage 3 |
| The Way Out | Finish on the right side of the law. | Later |

### Money

| Name | What to do | When |
| --- | --- | --- |
| Open for Business | Make your first sale. | 1 |
| That's the Price | Hold your price five times and get it. | 1 |
| The First Thousand | Earn $1,000 from sales, over as many runs as it takes. | 1 |
| Ten Grand | Earn $10,000 from sales in one run. | Stage 3 |
| Paid by Check | Take home your first clean money from a business you own. | Stage 3 |

### The room and the people in it

| Name | What to do | When |
| --- | --- | --- |
| Kevin | Name a strain you bred Kevin. | 4 |
| More Than a Mattress | Put enough of yourself into the room that it shows. | 5 |
| It's Sunday | Sit down with Kai on a Sunday. | 5 |
| Hi, Mom | Pick up when Mom calls. | 5 |
| Good Enough | Fix a broken piece of gear yourself. | 5 |
| Things People Give You | Keep five things people gave you. | 5 |
| The Good Wrench | Keep what Lenny brings you. | 5 |
| The Last Tenant | Find what was left behind. | 6 |

## Can they be earned?

The simulated players from the [week](../balance/week-one.md), the full demo and the [long game](../balance/long-game.md) played these on December 22, 2026: 300 first weeks, more than 2,000 14-day demos and 320 long games. They don't play the story, so the ones about people's scenes, the inspection and the knock weren't tried. A day below is the middle one of forty games.

| Achievement | What happened |
| --- | --- |
| To the Gram | The players who weigh to the crumb sell five exact bags in most first weeks. The others never manage more than two |
| Not a Dry Day | Only players who look at the plant every waking hour do it. Three of the five never do |
| Steady Hands | A careful trimmer always, a decent one in a hurry about one week in five, the rest never |
| Cutting It Fine | The careless player, about one week in four. Nobody else ends below $55 |
| Everybody Got Theirs | Careful and casual players every time. The one who goes to bed early never |
| The Usual | Lenny and Kai are loyal by day 14 for every careful or ordinary player. Nadia takes until day 16, so the number is two, not three |
| Second Chances | Four to six light bags make someone wary. Full bags after that win them back by day 12 |
| Top Shelf | A careful second grow of Northern Lights Auto or Maui Wowie under the better lamp. An ordinary one gives Good |
| Never Heard a Thing | Afghan Kush stays under the line without a filter, and about half of its careful runs save enough to move up. Maui Wowie needs the $70 filter, and then about four in ten do |
| Small Circle, One at a Time | Every run with Maui Wowie and the better lamp, on Lenny, Kai and Nadia alone |
| Small Business, A Hundred Days | A careful player with two plants was never evicted and never arrested in eleven months |
| Ten Grand | Around day 56 for a careful player, with one plant, two or twelve |
| Paid by Check | Around day 57 to 71, the week after buying [the laundromat](../balance/long-game.md#the-laundromat). The careless player gets there in about one game in four |
| The Numbers Add Up | Around day 106 to 127, once eight honest weeks are in the books. A player with one or two plants gets there first |
| Mirror, Signal | Nearly every careful or casual player, a careful one around day 96. About one in three of the Steady and Hustler players. Runs on foot don't count, because nearly every one of them is clean |
| Cold Case | Only by hardly selling for weeks. The careless player gets there in about half of the games. Everyone else keeps selling, and an open case stays open |
| Payday, Nobody Left Inside | Around day 200, and only for the players who hire a crew: nearly all of them pay ten paydays in a row, and about four in five bail somebody out. Players who stay small never hire, and miss nothing in the first release |

## What the simulation records today

Each row of `DT_TrackedStats` says where its number comes from (`RecordedBy`) and what's still missing (`Missing`). The check opens the simulation's headers and the story's event list, and fails when a name isn't there any more.

| | Stats | What it means |
| --- | --- | --- |
| Recorded | 41 | An event or a field says it. It only has to be added up |
| Recorded in part | 18 | One more thing has to be remembered |
| Not recorded | 3 | Plants growing at once, arrests where you kept quiet, and the license at the very end |

**The one big gap is the adding up.** Events are sent and forgotten, the day's ledger keeps two days, and a new run knows nothing about the last one. Only heat, skills and the regulars' trust remember a whole run.

The smaller gaps come in a few kinds:

- **By the week and the day.** Bags sold, customers lost and the most heat since the last rent day, for three of the stats. The averages behind the titles need each day's count.
- **Per plant.** Whether it ever went thirsty, and whether anyone complained about the smell while it grew.
- **How many pots are in use.** Two achievements need it.
- **The last harvest's score**, and the list of strains harvested.
- **How the last run ended**, kept with the player, not with the run.
- **One event.** The last line of `Kai_Sunday` in [the story tables](../../Data/Story/README.md) sends nothing. It's a one-cell change, for when version 5 is built.

## How it gets built

Nothing now. Version one stays as it is, so the fun check tests the game and not a list of goals.

| When | What gets built | Done when |
| --- | --- | --- |
| Demo version 6 | **The tally**: a small plain C++ model beside the others. It listens to the one event list, adds up the stats, and gets its own section in the save. The end card shows eight of them (#230) | A test plays a 14-day demo, and the tally matches the money, bags and plants the other models end with, to the cent. Saving and loading in the middle changes nothing |
| Demo version 6 | **The player's own file**, next to the saves and not inside one: totals over all runs, and what's been earned | A new run starts at zero and *The First Thousand* carries on |
| Stage 4 | **Steam**: the names, lines and icons, and one small piece that tells Steam what was earned | Earned offline, it shows up on Steam at the next start with a connection |
| Each update | Its own rows | The check passes, and a simulated player earns each one that can be simulated |

**In co-op the server keeps the tally**, like everything else ([the one rule](../multiplayer.md#the-one-rule)). At the end of the day it tells each player only what they earned, never the heat or the true weight behind it. Most go to everybody who was there. Four go only to the hands that did it: *Steady Hands*, *To the Gram*, *Twenty-Five Straight* and *Mirror, Signal*.

**The end card's eight:** days in business, plants harvested, bags sold, people you sold to, money from sales, rents paid on time, the most attention you drew (as a word, never a number) and your best grade. Bags sold to Mitch never goes on it. Their words are the `EndCard_` rows of `DT_ScreenText`.

## Steam's rules

Read in December 2026, on pages last changed in October 2026. Check them again before stage 4.

| Rule | What it means for us |
| --- | --- |
| A new game gets [100 achievements](https://partner.steamgames.com/doc/features/achievements/ach_guide). Up to 5,000 come later, with "profile features" | 54 at launch, 58 planned in all. Achievements that are archived still count toward the limit |
| [Profile features](https://partner.steamgames.com/doc/marketing/profile) come once enough people buy and play. Steam doesn't publish the number. Until then the achievements work, but don't count toward a player's totals on their profile | Nothing to do. Don't promise anything about it |
| [Names and icons should suit all ages](https://partner.steamgames.com/doc/features/achievements) | No drug words and no leaf in either. The check reads the names and lines |
| [Demos should have achievements switched off](https://partner.steamgames.com/doc/store/application/demos). The full game can read the demo's save and give them then | The demo keeps the tally and shows the end card. The full game reads its save and gives what was earned |
| Icons are square, 256 x 256 pixels, one in color and one in gray | 58 pairs, in stage 4. Steam makes the gray one |
| Achievements now come in [sets](https://www.windowscentral.com/gaming/pc-gaming/steam-achievement-sets-beta), and new content gets a new set | One set per update, so nobody's finished set is unfinished again |

Two habits to keep:

- **A row's name in the table is its name on Steam.** Never change one after release: to Steam that's a different achievement, and what people earned wouldn't come along.
- **Put the four spoilers into Steam last.** In September 2026 the [achievements of about 90 unreleased games](https://www.techradar.com/gaming/pc-gaming/steam-achievements-for-multiple-upcoming-and-unannounced-games-have-leaked-and-its-an-ugly-situation-for-valve) turned up on a tracking site, and nobody has said how.

## Adding or changing one

1. Open `Data/Progression/DT_Achievements.csv` and copy the row closest to what you want.
2. Give it a new `Name`, `DisplayName` and `Description`, and pick the `Stat` it reads.
3. If no stat fits, add a row to `DT_TrackedStats.csv`. Where the simulation doesn't record it yet, leave `RecordedBy` empty and say what's missing in `Missing`.
4. Add it to the list on this page.
5. Run `python3 Tools/check-data.py`. It says which cell to fix and what to put there.

Every column is explained in [row-structs.md](../../Data/row-structs.md#progressionprogressionrowsh).
