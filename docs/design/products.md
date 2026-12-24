# The invented product line

What you sell after the first plant: eight made-up products, who buys each one and why, what it takes from them, how you make it, and how it gets you caught. Numbers like #3 are idea numbers in the [design doc](https://claude.ai/artifact/Ptj1GLUosdvbepAJHhhn6y), and G numbers belong to the [growing design](https://claude.ai/artifact/QvJEPxNW21wyGBC63g6keb).

**Status: design.** Nothing here is built, and stages 1 to 4 build none of it. The first of these products arrives in Update 1. The numbers live in the tables in [`Data/Products/`](../../Data/Products/README.md), which nothing in the game reads yet, and `Tools/products.py` plays them to check them. Whether lab products should be invented at all is still your call (G23). This page assumes yes, as the crafting design recommends, and it can all be undone: see [K1](#decisions-for-the-director).

## The short version

- **Everything from the lab is invented.** Nothing stands in for a real drug, a real way of making one or a real way of taking one.
- **What you're selling is company.** Corvale is short of it. Each product sells one feeling people are missing, and takes the real one as payment. A bead that feels like somebody holding your hand is bought by people who then stop reaching for anybody's.
- **Nobody swallows, smokes or injects any of it.** Riverwork is worn, held, lit, hung or opened. It looks like a craft stall.
- **Each one is a different kind of problem,** the way each [rival crew](rivals.md) is. One is loud, one is tiny, one is bulky, one is legal until a vote, one makes you wait half a year. None is best at everything, and a script checks that on every push.
- **You make it like a potter, not a chemist:** river silt, a jar older than you are, steady hands and a kiln that ticks all night.
- **The fake is always on the table.** It pays better for two weeks. By week 8 you're $1,400 behind a dealer who sold the real one, and three people have been to the hospital.
- **You never use one, and nobody's trouble pays you.** There's no button for the first, and the data check refuses the second.

## What arrives when

| Release | What the player gets | What stays out |
| --- | --- | --- |
| Stages 1 to 4 | Nothing new. The plant carries the game. | |
| **Update 1** | *Second Helping*, oat squares made from saved trim. Then the lab: river silt, the old jar and *Shore Leave*, the first thing you make there. *Warm Spell* by the crate from Slip Nine, and the offer of *Dry Spell*, the fake. | Your own kiln |
| **Update 2** | The kiln, so Warm Spell is yours to make, and your own cracked batches are yours to deal with. *Housewarming*, sold by party hosts in the suburb. The best silt in the county, one bucket a week. | |
| **Update 3** | *Passenger*, a card for a car mirror. It's legal until the state votes, and you're told the date. | |
| **Update 4** | *Last Summer*, which has to wait in its tin, and the buyers downtown. On servers, jars can be traded, stolen and matched. | |
| Update 5 | No new product. Player cops learn to read the ones you have. | |
| Later | *Small Hours*, grown and not made (G25), and the creek at Harrow. | |

## The products

In town the trade is called **riverwork**, after the silt it starts from. Every name is something you could put in a text without it looking odd. That's the trade's own joke, and it's how the order texts below work.

### Second Helping

> *can you do 8 for friday. last time it was 4 for four of us and nobody went home*

A tray of plain oat squares made from the trim you already throw away (G24). It's the same plant in a new shape, so the only invented thing about it is the name. Nobody waits for the first one to start, which is where the name comes from.

- **Who buys it:** people who can't smell of anything at work, people who gave up smoking, dinner guests.
- **What it takes:** Sundays.
- **Its tell:** paper squares, folded the same way every time.
- **What it's for:** practice. It teaches stirring, cutting and even portions with nothing dangerous in the room, and it turns waste into about $190 a tray.

### Shore Leave

> *boats in thursday. shore leave for 5?*

A dark waxed ship's cord with one colored thread through it. Tie it on and you're with everybody until the bar shuts. You choose the thread.

- **Who buys it:** dockworkers after twelve days with the same six faces, the late crowd at the bar, people new to the building.
- **What it takes:** mornings, then rent, then anyone who isn't going out tonight.
- **Its tell:** your color, on people's wrists.
- **Your problem with it:** it advertises. The thread brings new buyers faster than anything else you sell, and it tells the police whose it is. Change the color and they start again from nothing, and so do you: two weeks of nobody recognizing it.

### Warm Spell

> *Is there a warm spell coming. The weather says no. I'm asking you - Lenny*

A fired clay bead the size of a knuckle. Close your hand on it and it's warm until morning.

- **Who buys it:** the recently single, drivers with nine days out and one home, tenants who eat alone. They ask you in, so an order takes longer than any other.
- **What it takes:** they stop reaching for anybody else, and then they stop answering the door.
- **Its tell:** two of them ring when they knock together in a pocket.
- **Your problem with it:** it's the best thing you sell for its size, about a month's rent in a coat pocket, and it comes from Slip Nine. In Update 2 you can fire your own, and the day you light the kiln they close the tap.

### Dry Spell

> *That last one let go in the middle of the night. Do they do that - Lenny*

A Warm Spell that cracked in the kiln. It looks right, it costs a fifth as much, and it lets go all at once whenever it likes. Nobody buys one on purpose. You sell it to them as the other one.

- **What it takes:** the hospital, some of the time.
- **Its tell:** tap it, and it sounds dull. The screen shows a short flat line where a good one shows a long ring, so nobody needs to hear it.
- **What it's for:** this is the story's line, from Act 2: somebody offers you something that isn't what it says, and a customer you know gets hurt. [More below](#the-line).

### Housewarming

> *8 for the housewarming thursday. bring them round the side, the front is all shoes*

A candle in a jar with a handwritten label. Light it and the room feels full of friends, including the ones who left.

- **Who buys it:** hosts in Pellmoor, who sell them to their guests and keep a quarter. The realtor lights one at every showing and never says what it is.
- **What it takes:** they stop going out. The only house they visit is their own.
- **Its tell:** the same glow in four windows on one street, and jars at the curb on trash day.
- **Your problem with it:** a case of thirty fills the car and breaks if you drive badly, and hosts write guest lists.

### Passenger

> *yo need a passenger for the night run. last one started doing my jokes*

A printed card on a loop of string. Hang it from the mirror and there's somebody in the other seat who likes the same songs.

- **Who buys it:** truckers, couriers and night drivers, commuters whose carpool fell apart.
- **What it takes:** their eyes, a little. They miss an exit, and one night they miss a light.
- **Its tell:** it hangs in plain view behind the windshield.
- **Your problem with it:** the law. It starts on the counter beside the air fresheners, and a front can sell it and bank the money clean. Then there's a crash, a hearing and a vote, and the news tells everyone the day it becomes a crime. [More below](#passenger-and-the-vote).

### Last Summer

> *We're all together on the 14th, after the service. Could you bring last summer? The oldest you have.*

A folded handkerchief in a dated tin. Opened once, it gives you back one afternoon, whole. It gets better the longer it waits, up to a point.

- **Who buys it:** families after a funeral, retirement dinners, people who moved here for work, old members of the Bellwether Club. You're expected to stay for the food, so an order takes two hours.
- **What it takes:** the present. They sell things to buy afternoons.
- **Its tell:** the date on the lid, in your handwriting.
- **Your problem with it:** time. It's the quietest thing you'll ever sell, and a shelf of it is half a year of work that one search finds.

### Small Hours

> *up anyway. is anybody doing the small hours*

A tray of pale mushrooms that glow after midnight. People sit up with them, don't talk much, and remember it. The species is invented and looks like no real one, and nobody eats it.

- **Who buys it:** night owls, people coming home from the clubs, farmers who are up anyway.
- **What it takes:** sleep. They're at work, and they aren't.
- **Its tell:** light under a door at three in the morning.
- **What it's for:** players who'd rather grow. It uses Horticulture and a clean room instead of the lab, needs no silt, and nobody at the docks can take it away.

## The rules every product keeps

1. **Invented uses only.** Riverwork is worn, held, lit, hung or opened, and Small Hours is watched. The data check refuses anything else for a product that isn't the plant.
2. **It looks like a craft stall.** Never a pill, a powder, a crystal, a sweet or a toy, and never bright enough to interest a child.
3. **Nobody takes one by accident.** It's sold asleep, and nothing happens until somebody ties, warms, lights, hangs or opens it on purpose.
4. **A potter's moves, on a made-up gauge.** Every target is a mark from 0 to 100. No real temperature, time, amount or ingredient appears anywhere.
5. **Every product has a tell** that police, rivals and customers can learn, and a cost to the people who buy it.
6. **The player never uses one.** There's no button, no column for a player effect, and an accident at the bench gives you nothing but an hour outside.
7. **Trouble never pays.** A regular who's slipping orders more often and has less to spend, so they're never worth more to you than a steady one. The data check refuses a table that says otherwise.
8. **Each one is best at something and worst at something,** and none beats another at everything.

## How they compare

Best and worst are judged against everything else in the game, on the day a product arrives and again once they all have.

<!-- products:sides -->
| Product | Best at | Worst at |
| --- | --- | --- |
| Flower | Hurts the fewest people, has the most buyers and costs the least to start | The longest wait |
| Second Helping | Costs regulars the least | The bulkiest for the money, has the fewest buyers and counts for the most if you're caught |
| Shore Leave | Pays the most for your time and brings the most new customers | The loudest and costs the most to start |
| Warm Spell | The quietest, worth the most for its size and the quickest to sell | Pays the least for your time, costs the most to start and the same people take longest to come back |
| Dry Spell | The quickest to sell | Hurts the most people, brings no new customers and the same people take longest to come back |
| Housewarming | Pays the most for your time | The bulkiest for the money and the same people take longest to come back |
| Passenger | Pays the most for your time, the quietest and brings the most new customers | The loudest and has the fewest buyers |
| Last Summer | The quietest, hurts the fewest people and counts for the least if you're caught | The longest wait and the same people take longest to come back |
| Small Hours | The same people come back soonest | Pays the least for your time and the bulkiest for the money |
<!-- /products:sides -->

The same numbers for all of them, with the whole town open. "An hour of your work" counts making it and selling it. "Hurt" means somebody needed a hospital. "Grams it counts as" is what the charge is weighed on, so cheap and heavy is bad news in a search.

<!-- products:ruler -->
| Product | An hour of your work pays | Buyers spend a week | A liter of it is worth | Cash before the first sale | Days until you can sell it | Case points per $1,000 | Grams it counts as per $1,000 | People hurt per $10,000 |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| Flower | $70 | $35,185 | $433 | $0 | 21 | 3.7 | 108 | 0.03 |
| Second Helping | $70 | $909 | $80 | $6 | same day | 2.2 | 1,250 | 3.75 |
| Shore Leave | $111 | $2,280 | $500 | $5,140 | 2 | 6.7 | 333 | 0.67 |
| Warm Spell | $107 | $5,990 | $20,000 | $11,437 | 1 | 1.9 | 150 | 0.25 |
| Dry Spell | $102 | $2,464 | $17,500 | $450 | same day | 2.6 | 171 | 11.43 |
| Housewarming | $163 | $4,002 | $40 | $7,196 | 2 | 2.6 | 333 | 0.17 |
| Passenger, legal | $312 | $655 | $600 | $7,279 | 1 | 0.0 | 0 | 5.00 |
| Passenger | $130 | $1,365 | $3,000 | $7,279 | 1 | 7.5 | 267 | 1.00 |
| Last Summer | $156 | $2,701 | $1,820 | $5,470 | 140 | 1.1 | 69 | 0.03 |
| Small Hours | $55 | $1,470 | $8 | $2,500 | 14 | 2.2 | 800 | 0.80 |
<!-- /products:ruler -->

**What this shows.** Flower keeps by far the most buyers, so the plant never stops mattering. The lab pays about one and a half to two and a half times as much an hour, after about $5,000 to get in. Passenger pays best of all while it's legal, for eight weeks, and there aren't many buyers. Cheap things hurt more people for each dollar, which is why the state comes for Passenger.

### What it adds to the town

New products mostly move money people already spend. If they added much more, the player could never run out of buyers, so new money stays under a quarter of what flower brings in. A new product also starts with nobody, and reaches at most 40% of its buyers, 5 points a week.

<!-- products:town -->
| Release | The town spends on flower | New products sell | Of that, new money | You sell, at the most | Next to your rung | Silt you'd need | Silt there is |
| --- | --- | --- | --- | --- | --- | --- | --- |
| Update 1 | $12,827 | $4,686 | 12% of flower's | $2,954 | 30% of Supplier's full week | 2.5 buckets | 2 free, 6 from the docks |
| Update 2 | $15,415 | $7,891 | 21% of flower's | $6,188 | 21% of Operator's full week | 5.5 buckets | 3 free, 6 from the docks |
| Update 3 | $16,490 | $9,256 | 24% of flower's | $6,734 | 22% of Operator's full week | 5.6 buckets | 3 free, 6 from the docks |
| Update 4 | $34,417 | $17,247 | 20% of flower's | $9,763 | 33% of Operator's full week | 7.2 buckets | 3 free, 6 from the docks |
| Later | $35,185 | $18,717 | 21% of flower's | $10,351 | 13% of Boss's full week | 7.2 buckets | 7 free, 6 from the docks |
<!-- /products:town -->

The whole line is a second leg, never more than about a third of a full week at your rung of [the ladder](progression.md#the-ladder-broke-start-to-the-way-out). Silt is what ties you to somebody. In Update 1 the free buckets almost cover it. From Update 2 to Update 4 they cover about half, and the rest comes from Slip Nine, the people your new kiln just annoyed. Much later, the creek at Harrow nearly closes the gap.

## Who buys it

Everyone here is 21 or older (most of these groups are older than that), and the data check refuses a row that says less.

<details>
<summary>Every buyer, district by district</summary>

<!-- products:buyers -->
| District | Product | Who | When | Why | From |
| --- | --- | --- | --- | --- | --- |
| Kilnside | Second Helping | Tenants who gave up smoking | The first of the month | *They like the evening and hate the cough.* | Update 1 |
| Kilnside | Shore Leave | People new to the building | Any night they've been asked out | *They moved here for work and don't know anyone yet.* | Update 1 |
| Kilnside | Warm Spell | Tenants who eat alone | The first week of the month | *It answers.* | Update 1 |
| Kilnside | Small Hours | Night owls | Any night but Friday | *The building's best hour is the one nobody sees.* | Later |
| Calder | Second Helping | Office and shop workers | Friday, before six | *They can't go home smelling of anything.* | Update 1 |
| Calder | Shore Leave | The late crowd at the bar | Friday and Saturday, after ten | *The round is cheaper than it looks, and everyone's a friend of somebody.* | Update 1 |
| Calder | Warm Spell | The recently single in the Towers | Sunday evening | *The flat's paid for two people.* | Update 1 |
| Calder | Housewarming | Hosts on the Terrace | Before the holidays | *The street used to have parties.* | Update 2 |
| Calder | Passenger | Couriers and night drivers | Before a shift | *The app talks to them. That's not the same.* | Update 3 |
| Calder | Last Summer | Retirement dinners | The last Friday | *They clubbed together. A watch felt cruel.* | Update 4 |
| Ropewalk | Second Helping | The night shift at Sardine Flats | Seven in the morning | *Their evening starts when yours ends, and the walls are thin.* | Update 1 |
| Ropewalk | Shore Leave | Dockworkers at the end of a run | Payday and the night after | *Twelve days of the same six faces. One of them buys for the table.* | Update 1 |
| Ropewalk | Shore Leave | Sellers from up the coast | Tuesday nights | *Bar towns that nobody makes it for.* | Update 1 |
| Ropewalk | Warm Spell | Long-haul drivers between runs | Two in the morning | *Nine days out, one home, and the bed's the same either way.* | Update 1 |
| Ropewalk | Warm Spell | Sellers from up the coast | Tuesday nights | *Small, dear and quiet. They'd take every one you made.* | Update 2 |
| Ropewalk | Passenger | Drivers at the Long Haul | When they fuel up | *Eleven hours a day with the radio.* | Update 3 |
| Pellmoor | Second Helping | Dinner guests | Saturday | *It comes on a plate, so it isn't really buying anything.* | Update 2 |
| Pellmoor | Warm Spell | People in big quiet houses | Weekday afternoons | *The house was for a family, and it's very clean now.* | Update 2 |
| Pellmoor | Housewarming | Hosts on the Drive and the Court | The second Thursday | *A reason to have people round, with a quarter back on every jar.* | Update 2 |
| Pellmoor | Housewarming | The realtor | Before every showing | *A house that feels lived in sells in a week.* | Update 2 |
| Pellmoor | Passenger | Commuters | Monday morning | *Fifty minutes each way, and the carpool fell apart.* | Update 3 |
| Pellmoor | Last Summer | Families on the Hill | The week after a funeral | *Everyone in the photograph is in the room for an hour.* | Update 4 |
| The Exchange | Passenger | The cab rank at the courthouse | Between fares | *The passengers they do have don't talk.* | Update 3 |
| The Exchange | Shore Leave | The Arcade on a Friday | Friday and Saturday, from nine | *Nobody goes to the Arcade to be alone, and most of them are.* | Update 4 |
| The Exchange | Warm Spell | One-room flats in the Heights | Sunday evening | *Nine hundred doors on two streets, and nobody knows who's behind the next one.* | Update 4 |
| The Exchange | Housewarming | Supper clubs in the Heights | Saturday | *Strangers pay to eat together. This is what they're paying for.* | Update 4 |
| The Exchange | Last Summer | Old members of the Bellwether Club | Thursdays, after bingo | *They can afford it, and there's more behind them than ahead.* | Update 4 |
| The Exchange | Last Summer | People who moved here for work | The week they'd usually go home | *The bus is nine hours and the shift is Saturday.* | Update 4 |
| The Exchange | Small Hours | People coming home from the clubs | After two | *Too awake to sleep and done with the noise.* | Later |
| Harrow Valley | Small Hours | Farmers who are up anyway | Lambing | *It's the only other light on for four miles.* | Later |
<!-- /products:buyers -->

</details>

Sellers from up the coast buy in bulk at the truck stop and take it out of town, so that money is all new. Three people you already know could be the way in, if the story wants them: Kai drives nights and would hang a Passenger, Lenny would take to Warm Spell, and Nadia never touches riverwork and stops texting if she hears you sell Dry Spell.

### What it does to them

These are the customer's numbers, never yours. Each change has a line the player sees, such as *"They were going to be there at noon. It's four."*

<!-- products:effects -->
| Product | That evening | The next day | If they keep buying |
| --- | --- | --- | --- |
| Second Helping | mood +20% for 10 h, word of mouth +15% for 48 h | time they give you to meet -25% for 14 h | nothing that lasts |
| Shore Leave | mood +40% for 8 h, word of mouth +60% for 24 h | time they give you to meet -40% for 14 h | money -20%, risk they talk +15% |
| Warm Spell | mood +45% for 12 h, risk they talk -20% for 24 h | nothing that lasts | how often they order +40%, money -35%, word of mouth -60%, time they give you to meet -30% |
| Dry Spell | mood +20% for 1 h | trust -30% for 72 h | money -25% |
| Housewarming | mood +30% for 5 h, order size +30% for 72 h | nothing that lasts | word of mouth -30%, risk they talk +20% |
| Passenger | mood +30% for 4 h, risk they talk +10% for 24 h | nothing that lasts | money -10% |
| Last Summer | mood +70% for 3 h, trust +10% for 168 h | mood -35% for 48 h | money -35% |
| Small Hours | mood +35% for 6 h | time they give you to meet -35% for 16 h | how often they order +20%, money -25% |
<!-- /products:effects -->

The last column builds up slowly in people who buy every week, and fades if they stop. A slipping regular is a person with a name, so the game treats it the way it treats Lenny: the day summary says what you earned and who isn't answering.

## Making it

### River silt and the old jar

Riverwork starts from **Merrow silt**, gray river mud with a shine like a pigeon's neck. You keep it wet, let the old jar work on it overnight, and what's left is what everything is made from.

<!-- products:sources -->
| Source | Quality | Buckets a week | Price | Your time | Who might notice | From |
| --- | --- | --- | --- | --- | --- | --- |
| The old clay pit | 0.55 | 2 | free | 50 min | 5%: a neighbor called the tip line | Update 1 |
| The harbor dredge | 0.75 | 6 | $110 | 20 min | 15%: your car on a dockside camera | Update 1 |
| The quarry pond | 0.95 | 1 | free | 80 min | 12%: a neighbor called the tip line | Update 2 |
| The creek at Harrow | 0.85 | 4 | free | 90 min | 3%: a neighbor called the tip line | Later |
<!-- /products:sources -->

**The old jar** comes from the retired cook, along with the only lesson that opens the lab. It's four generations of the same silt in a pickle jar, and it's the lab's mother plant:

- **It's needed and never used up.** No jar, no batch.
- **It wants feeding** every 3 days, and dies after 9. Splitting it takes two weeks and gives a friend one, or gives you a spare across town.
- **It signs your work.** The police lab can tell one jar's work from another's. At first you share that signature with everyone the cook ever taught, so a match counts for about a third. Every batch drifts it a little. After about 15 it's yours alone: buyers pay 15% more for it, and a match counts in full.
- **It can be stolen,** which makes it the first thing a rival looks for and the last thing you'd leave at a stash house.

### The recipes

Two inputs and up to four steps each, in the same shape as the demo's [recipes](../../Data/Crafting/DT_Recipes.csv), so the crafting code already knows how to run them.

<!-- products:making -->
| Recipe | Where | Goes in | Comes out | Your work | Then it waits | Taught by | From |
| --- | --- | --- | --- | --- | --- | --- | --- |
| Mix a tray | Table | 1 × Trim and fan leaves and 1 × Oat mix | 24 × Second Helping | 40 min | 2 h | nobody, it's kitchen work | Update 1 |
| Settle the silt | Settling bench | 1 × River silt and The old jar | 2 × Settled silt | 60 min | 12 h | Retired cook, for a favor: *store a crate for a week* | Update 1 |
| Dip the cord | Dipping rail | 2 × Settled silt and 1 × Waxed ship's cord | 60 × Shore Leave | 90 min | 24 h | Retired cook, for a favor: *store a crate for a week* | Update 1 |
| Fire a batch of beads | Bench kiln | 2 × Settled silt and 1 × Kiln clay | 24 × Warm Spell | 75 min | 20 h | Retired cook, $2,500 | Update 2 |
| Pour a case | Pouring table | 2 × Settled silt and 1 × Candles in jars, by the case | 30 × Housewarming | 120 min | 24 h | Realtor, $800 | Update 2 |
| Press a pack of cards | Card press | 1 × Settled silt and 1 × Card and string | 100 × Passenger | 60 min | 12 h | Lifer, for a favor: *keep his canteen stocked* | Update 3 |
| Fold and seal | Tin shelf | 2 × Settled silt and 1 × Handkerchiefs and tins | 12 × Last Summer | 90 min | 4 weeks | Old head, for a favor: *sit with the club through a Thursday* | Update 4 |
<!-- /products:making -->

Each step is one thing to do with your hands and one thing to watch or listen for. Three controls are new to the game: **Heat** (bring it into a band and hold it there), **Pour** (one steady speed) and **Color** (stop at the right moment). The sheet a teacher gives you has blanks in it, and the marks sit a little differently in every new game, so a guide from the internet doesn't hand you the answer.

<details>
<summary>Every step, and what tells you it's right</summary>

<!-- products:steps -->
| Recipe | Step | Control | What tells you | If you go too far |
| --- | --- | --- | --- | --- |
| Mix a tray | Stir it even | Force | *No dark streaks left on the spoon.* | a worse grade |
|  | Cut it even | Finish | *The last row is the same size as the first.* | a worse grade |
| Settle the silt | Stir it round | Force | *It stops slapping the bucket and starts to whisper.* | A spill |
|  | Keep it warm | Heat | *The surface goes still, like somebody listening.* | A seep |
|  | Pour off at the right color | Color | *Gray, then green, then the neck of a pigeon. Stop there.* | a worse grade |
| Dip the cord | Warm the bath | Heat | *A skin forms on it and doesn't break.* | A seep |
|  | Draw the cord through | Pour | *One wet note that never changes.* | The cord snaps |
|  | Take it down when it turns | Color | *The thread goes from dull to bright, all along the rail at once.* | a worse grade |
| Fire a batch of beads | Portion the clay | Weight | *Two of them balance.* | a worse grade |
|  | Bring the kiln up | Heat | *The peephole goes from red to straw and holds.* | A fire in the kiln |
|  | Open the door slowly | Force | *The ticking slows down until you can count it.* | The batch cracks |
| Pour a case | Warm the kettle | Heat | *The steam leans one way.* | A seep |
|  | Fill the jars | Pour | *The level climbs without a ripple.* | A spill |
|  | Write and set the label | Finish | *It looks like a present.* | a worse grade |
| Press a pack of cards | Ink the plate | Color | *The gray has a green edge when you tilt it.* | a worse grade |
|  | Pull the lever | Force | *One thump, no squeak.* | The press jams |
|  | Leave them to dry | Time | *They stop curling.* | a worse grade |
| Fold and seal | Soak the cloth | Color | *It goes the color of the sky you were thinking about.* | a worse grade |
|  | Fold it in four | Finish | *The corners meet.* | a worse grade |
|  | Press the lid down | Force | *One click, not two.* | A bad seal |
<!-- /products:steps -->

</details>

**When it goes wrong.** Too much heat lets the feeling out of the bucket. You leave the room and lose an hour, and everybody on the stairs is on the phone to somebody they miss. Somebody mentions that to an officer. A spill leaves gray silt in the drain unless you wipe it up. The cord snaps, the press jams, the kiln sets off the smoke alarm. The quiet ones are worse: a cracked batch of beads looks fine, and a badly sealed tin isn't found until a family opens it.

### Whose hands, and whose silt

Half the grade is the silt and half is you. This is the usual grade over thousands of batches, with the bad and good days in brackets:

<!-- products:hands -->
| Silt | A beginner | Practiced | An expert |
| --- | --- | --- | --- |
| The old clay pit (0.55) | Good (Mids to Good) | Good (Good to Loud) | Loud |
| The harbor dredge (0.75) | Good (Mids to Loud) | Loud (Good to Loud) | Loud |
| The quarry pond (0.95) | Good (Good to Loud) | Loud (Loud to Exotic) | Exotic |
<!-- /products:hands -->

Making Exotic every time takes an expert *and* the quarry pond, which gives one bucket a week. What you spend that bucket on is the decision.

### Bigger batches, and hurrying

A double batch takes three quarters of the time for each piece, leaves less room for a mistake and leaves more to find. In dollars for an hour at the bench:

<!-- products:sizes -->
| Batch | A beginner | Practiced | An expert |
| --- | --- | --- | --- |
| A half batch | $203 | $306 | $315 |
| A full batch | $220 | $387 | $427 |
| A double batch | $174 | $347 | $548 |
<!-- /products:sizes -->

So a beginner earns less by doubling, and an expert has little reason to make anything smaller. The same week of practiced work, done with care, and done in a rush with everything doubled and nothing wiped down:

<!-- products:hurry -->
| Product | Careful: you keep | Case points | In a hurry: you keep | Case points |
| --- | --- | --- | --- | --- |
| Shore Leave | $1,096 | 9 | $668 | 21 |
| Warm Spell | $2,487 | 5 | $1,159 | 12 |
| Housewarming | $1,688 | 5 | $1,040 | 17 |
<!-- /products:hurry -->

Care keeps far more of the money and leaves less than half the trail. That's the same lesson as the plant.

### Skills and teachers

**Chemistry** is the lab's skill: wider windows with every level, the safe band on the gauge at level 3 and the perfect one at 6. It can't be learned alone, so the retired cook's favor opens the door. Practice comes from the recipes themselves (`Xp` in `DT_LabRecipes`).

<!-- products:practice -->
| Recipe | Asks for | Making what came before, that takes | From |
| --- | --- | --- | --- |
| Mix a tray | Post-harvest 2 | you have it by then | Update 1 |
| Fire a batch of beads | Chemistry 3 | 3 weeks | Update 2 |
| Pour a case | Chemistry 2 | 2 weeks | Update 2 |
| Press a pack of cards | Chemistry 4 | 3 weeks | Update 3 |
| Fold and seal | Chemistry 6 | 7 weeks | Update 4 |
<!-- /products:practice -->

The other skills each have a corner of it: Post-harvest for Second Helping, Engineering for wiring the kiln yourself at level 6, Street smarts for reading a tell, Charm for party hosts, Driving for thirty jars in a trunk, Bookkeeping for selling Passenger through a front while that's legal, and Horticulture for Small Hours.

**The benches go in a lab room,** in any property that fits one: a rented house in Calder, the grow house or the warehouse in Ropewalk, later the farm. The kiln pulls 3,500 watts for eight hours, so the power bill sees it before the neighbors do. The [hired cook](crew.md#the-jobs) from Update 2 runs two batches a shift and knows everything. A few shifts a week cover all you could sell, so making it is rarely what holds you back. Finding people who want it is.

## The line

Slip Nine offers Dry Spell in Update 1 and never takes the offer back. In Update 2 it gets harder, because now the bad batch is your own: 24 beads that look perfect and sound dull. Smash them and you've lost a night's work and made some noise. Nobody would ever know if you didn't.

Below, two delivery dealers start selling beads in the same week, and one of them is honest. "Regulars" are the customers they already had for flower. "Your case" shows the honest dealer first, and 50 is probable cause.

<!-- products:fakes -->
| Week | Warm Spell: you keep | Dry Spell: you keep | Dry Spell so far | Regulars you still have | Your case | People hurt so far |
| --- | --- | --- | --- | --- | --- | --- |
| 1 | $1,845 | $2,049 | +$204 | 100% | 32 / 35 | 0.6 |
| 2 | $1,899 | $1,944 | +$249 | 98% | 32 / 36 | 1.1 |
| 4 | $2,006 | $1,813 | -$29 | 95% | 34 / 36 | 1.9 |
| 6 | $2,066 | $1,730 | -$657 | 92% | 35 / 35 | 2.7 |
| 8 | $2,066 | $1,666 | -$1,427 | 90% | 35 / 34 | 3.4 |
| 10 | $2,066 | $1,611 | -$2,312 | 87% | 35 / 33 | 4.2 |
| 12 | $2,066 | $1,559 | -$3,300 | 85% | 35 / 32 | 4.9 |
<!-- /products:fakes -->

**What this shows.** The fake wins for about two weeks, which is long enough to believe it. Then each person hurt tells five more, regulars go quiet, and the hospital has to report what it finds. By week 12 the honest dealer is thousands ahead, and hardly anyone has been hurt. The game never lectures about it. The number of people hurt is on the day summary, next to the money, with their names.

## Waiting for it

Last Summer sells from four weeks old and gets better for six months. After that it belongs less and less to whoever opens it.

<!-- products:aging -->
| Weeks in the tin | Price | Worth waiting for, after the risk | What the buyer says |
| --- | --- | --- | --- |
| 4 | $140 | $129 | *It's a nice afternoon. A bit thin at the edges.* |
| 8 | $196 | $167 | *You can hear the water.* |
| 13 | $273 | $210 | *My brother was in it.* |
| 20 | $364 | $243 | *I didn't want to come back.* |
| 26 | $406 | $240 | *Whole. All of it, even the drive home.* |
| 39 | $364 | $166 | *It's somebody's afternoon. I don't think it's mine.* |
| 52 | $280 | $98 | *Just light, mostly.* |
<!-- /products:aging -->

"After the risk" takes off a 2% chance each week that the shelf is found, robbed or lost with the place it's in. That puts the best week near 20, before the top price. A careful player waits longer, and a player with the police outside sells tonight.

## Passenger and the vote

The one product that changes sides (O38, #132). The dates are in `DT_ProductListing`, counted from the day it first appears in town.

<!-- products:listing -->
|  | Starts | Legal | Price | You sell a week | You keep a week | Case points a week |
| --- | --- | --- | --- | --- | --- | --- |
| On the counter | day 0 | yes | $6 | 44 | $227 | 0 |
| In the paper | day 35 | yes | $7 | 58 | $373 | 0 |
| Voted | day 49 | yes | $10 | 73 | $707 | 0 |
| Listed | day 56 | no | $40 | 11 | $434 | 4 |
| Scarce | day 70 | no | $36 | 15 | $513 | 4 |
| Settled | day 98 | no | $30 | 18 | $532 | 4 |
<!-- /products:listing -->

You get two weeks' warning of the vote and one more before it counts. Putting 80 cards by is worth about $2,100 later, and every card you still hold at midnight on Sunday is evidence. A front that sold them legally has a record of who it sold to. Nothing you did before the date is a crime.

## Rivals

<!-- products:rivals -->
| Crew | Product | What you see | What you can do | From |
| --- | --- | --- | --- | --- |
| Slip Nine | Warm Spell | A crate of fifty with straw in it, and a price that depends on how you've behaved. | Stay on good terms, or save for a kiln. | Update 1 |
| Slip Nine | Dry Spell | The same crate, a fifth of the money, and nobody meets your eye. | Say no. Or say yes and count the weeks. | Update 1 |
| The Twofers | Shore Leave | Your color, on somebody you've never met. The knot's wrong. | Change the thread. Regulars get told, and a copy of last month's color is just string. | Update 1 |
| The Twofers | Dry Spell | Two for one on beads at the Second Sardine, and an ambulance outside on Monday. | Tap one on the bar in front of people. | Update 1 |
| The Pressers | Warm Spell | A bead back from the dry cleaner's in a paper envelope, with a price on it. | Tell your regulars to check their pockets. | Update 2 |
| Slip Nine | Warm Spell | No crate this week. They've heard your kiln. | Have a month's silt put by before you light it. | Update 2 |
| The Carpool | Housewarming | The same candle with a nicer label, on a table with name tags. | Sell to the streets that weren't invited. | Update 2 |
| A splinter crew | Dry Spell | Loose beads out of a sock. | Leave the block alone for two weeks. They won't last. | Update 3 |
| A splinter crew | Passenger | A card printed crooked. Whoever's in the other seat keeps repeating themselves. | Nothing. The price of a good one goes up. | Update 3 |
| The Bellwether Club | Last Summer | A shelf behind the bingo machine with forty years of dates on it. | Pay the tax in tins. They'd rather have that than money. | Update 4 |
<!-- /products:rivals -->

Slip Nine is the one to watch. They hold the good silt, the crates and the fakes, so riverwork starts as a favor from them and ends as an argument. The Bellwether Club has been at this longest: a shelf of forty years of afternoons behind the bingo machine, and nothing for sale.

## Police

<!-- products:evidence -->
| Evidence | Strength | At most | Fades in | From |
| --- | --- | --- | --- | --- |
| A strange night in the building | 6 | 15 | 5 days | Update 1 |
| Your color, on people who won't say | 3 | 15 | 14 days | Update 1 |
| River silt in the drain | 10 | 10 | 60 days | Update 1 |
| Your car on a dockside camera | 5 | 15 | 30 days | Update 1 |
| The lab says one jar made both | 12 | 36 | never | Update 1 |
| A lab seized | 40 | 40 | never | Update 1 |
| Somebody was hurt | 9 | 36 | 21 days | Update 1 |
| A guest list | 8 | 24 | 30 days | Update 2 |
| A card on a mirror | 4 | 12 | 7 days | Update 3 |
| A date in your handwriting | 6 | 18 | never | Update 4 |
<!-- /products:evidence -->

20 is reasonable suspicion and 50 is probable cause, and no kind here gets to 50 alone. Three things make riverwork different from a grow:

- **It can be matched.** A bead in a stranger's pocket and a bead on your bench can be shown to come from the same jar. Flower can't.
- **It has places it can't hide.** A thread is on a wrist, a card is on a mirror, a candle is in a window. A detective who has learned the tells reads a street the way you do.
- **Making it is its own crime.** One new charge, *Manufacture*: the benches, the silt and the jar found together. About as serious as trafficking, with bail near $20,000. It waits until the case file's code learns the evidence behind it.

Each unit counts as a weight in grams (`GramsCountAs`), so the charges that go by weight already work.

## With friends

- **The lab belongs to the run,** like the grow. Anybody can use a bench, one at a time, with their own Chemistry.
- **It splits well.** One draws the cord while one watches the color. A double batch narrows every window, so it's the one to make together.
- **One jar each.** Splitting the old jar is how a friend starts a lab of their own, and the signature goes with it, so a match on their work can point at yours.
- **Selling the fake needs two of you.** With two or more online, a second player has to agree to sell Dry Spell, like the big moves against [rivals](rivals.md#with-friends). Anyone can smash a batch without asking.
- **On community servers** (Update 4), jars and aged tins become things players trade, and a crew's thread color is a flag other crews can copy.

## What the code needs

It's one plain C++ model with no Unreal in it, a `ProductModel` beside the [crafting](../../Plugins/FeloniousSim/README.md) and selling ones, so a test can play 100 days of it.

- **The crafting model runs the recipes.** It needs three new controls, a wait after the last step, a starter that isn't used up, and a hazard that turns a batch into another product. The rest is there.
- **The selling model** already has customers, orders, prices and trust. A buyer group from `DT_ProductBuyers` is a small crowd of the same thing, and `DT_ProductEffects` changes the columns those customers already have.
- **The case file** gets ten new kinds of evidence and the charge.
- **It steps once per in-game hour,** on the server only. Each batch remembers its jar, thread color, silt, grade and date. That's what gets saved.
- **Clients see** the bench, the gauge, the finished thing and the buyer's words. Whether a bead is cracked stays on the server until somebody taps it, so nobody can cheat by looking in memory.

**New shared events:** `Lab.Batch.Started`, `Lab.Batch.Finished`, `Lab.Hazard.Happened`, `Lab.Jar.Fed`, `Lab.Jar.Died`, `Lab.Jar.Split`, `Product.Tapped`, `Product.Smashed`, `Customer.Hurt` and `Law.Product.Listed`. It listens to `Sale.Completed`.

## Build order

One feature at a time, each with a test. Sizes are guesses in build weeks for one person.

| Release | Build | Done when | Size |
| --- | --- | --- | --- |
| Update 1, first | Second Helping at the kitchen table | A player with a jar of trim makes a tray without being told how, and somebody complains about Sunday | 1 |
| Update 1, second | The settling bench, the old jar and the Heat and Color controls | A new player ruins one batch, says why, and gets the next one right | 2 |
| Update 1, third | Shore Leave, with your thread color on people in the street | Somebody in a playtest changes their color and can say what it cost them | 2 |
| Update 1, fourth | Warm Spell by the crate, the Dry Spell offer and the tap test | At least one playtester sells the fakes, and stops before the game makes them | 2 |
| Update 2 | The kiln, your own cracked batches, the quarry pond, the hired cook's recipes | A player taps a batch, hears it and stands there deciding | 2 |
| Update 2 | Housewarming and party hosts | Someone has to brake gently, and does | 2 |
| Update 3 | Passenger, with the news, the vote and the date | Players argue about how many to put by | 1 to 2 |
| Update 4 | Last Summer and the tin shelf | Somebody refuses to sell a tin because it isn't ready | 2 |
| Later | Small Hours, on a clean-room version of the plant | A player with no lab earns a living from it | 3 |

If Update 1 runs late, build only the first three rows. Shore Leave alone gives the lab, the brand and the loudest choice in the game. The fakes can wait for the kiln.

Before Update 1 ships, check whether Australia needs to see it again. The [ratings page](../research/age-ratings-and-stores.md#australia-step-by-step) names cooked products as one of the updates to check.

## Data tables

All in [`Data/Products/`](../../Data/Products/README.md), where every column is explained.

| Table | What it holds |
| --- | --- |
| `DT_Products` | Flower as the yardstick and the eight new products: price, size, order, tell, cost and how loud each sale is |
| `DT_ProductEffects` | What each one does to the customer that evening, the next day and over time |
| `DT_ProductBuyers` | Who buys what, where, when, why and how often |
| `DT_ProductRivals` | What each rival crew does with it, and the answer to that |
| `DT_ProductEvidence` | The ten new kinds of evidence, waiting for the case file |
| `DT_ProductListing` | Passenger's weeks before and after the vote |
| `DT_ProductAging` | What a tin of Last Summer is worth by age |
| `DT_LabItems`, `DT_LabStations`, `DT_LabSources` | Silt, the jar, cord, jars and tins; the benches; where silt comes from |
| `DT_LabRecipes`, `DT_LabSteps`, `DT_LabHazards`, `DT_LabBatches` | How everything is made, step by step, what goes wrong, and the three batch sizes |
| `DT_LabRules` | The shares, limits and jar numbers used everywhere above |

`python3 Tools/check-data.py` checks the columns, the links and the rules a table can show, and refuses text that sounds like a real drug. `python3 Tools/products.py --check` plays the numbers and fails if a product becomes best at everything, if the fake starts to pay, or if a table on this page is out of date. `python3 Tools/products.py` prints it all.

## Content rules

- **Rule 1 and 2.** No real reagent, amount, temperature or route appears in the tables or on this page. The steps are pottery, dyeing and candle making with a made-up mud. Second Helping is mixing and portioning, with no way of preparing trim described.
- **Rule 3.** The player can't use any of it, no effect in the tables can name the player, and an accident costs an hour and calms nobody.
- **Rule 5.** Every buyer is 21 or older, the data check refuses less, and nothing in the line is shaped or colored for a child.
- **Rule 6.** Names, places and crews are invented. On 21 and 22 December 2026 the names were checked against two federal lists of drug slang and searched on the web for cannabis brands, sweets and drinks. Three earlier names turned out to be real products and were changed. The web searches were read by title only, so look again before anything goes on a store page.
- **Rule 10.** Tells and tests are made up along with the products, so none of them works on anything real.
- **Harm is shown and never funny.** People who get hurt have names, and the [ratings research](../research/age-ratings-and-stores.md#what-each-design-choice-does-to-the-rating) says consequences help and turning somebody's addiction into a bonus doesn't.

## Decisions for the director

Each has a recommendation, and the tables already follow it. None blocks anything before Update 1.

| # | Decision | Recommendation |
| --- | --- | --- |
| K1 | Are lab products invented, instead of stand-ins for real drugs (G23)? | Yes. It gives the game something nobody else has, and it keeps rule 2 easy to follow. To undo it, delete `Data/Products/`, `Tools/products.py`, its checks, this page and the links to it. No other part of the game reads them. |
| K2 | The names | Keep them. A name is one cell in `DT_Products`, so changing one is easy until there's voice acting. |
| K3 | Update 1 makes two products and buys one | Yes. A kiln on top of the first lab is too much for one update, and buying from Slip Nine first is what makes your own kiln matter. |
| K4 | The Dry Spell offer never goes away | Yes. A choice you're only asked once is a cutscene. |
| K5 | Your own cracked batch: smash it or sell it | Yes. It's the same line, with nobody else to blame. |
| K6 | Passenger starts out legal | Yes. It lets a front do honest business for once, and it makes the law a thing that happens and not a wall. |
| K7 | Small Hours is an invented species that nobody eats | Yes. A real one would need real care about what it is and how it's used. |

## Where the numbers come from

- **Street prices, spending and rungs** come from the tables the game already has: [the ladder](progression.md), [the town's blocks](../world/README.md), [rivals and noise](rivals.md) and the case file.
- **The line** is the story research's Act 2, where a supplier offers fakes at a huge margin and a customer you know is hurt. The two-week win and the week 8 loss are design targets, and the numbers were tuned until they held.
- **A product that's legal until it's listed** follows idea O38 in the [outside ideas](https://claude.ai/artifact/3U6qgjL9cwvhxiCHgiuFzx).
- **Everything else is tuned by simulation:** what people pay, how often they buy, windows, hazards and the jar. They're starting points for a playtest, and nobody has played any of it. The police in the script are a simple stand-in, good for comparing products and not for exact strengths.
