# Corvale: the town past the one-room demo

**Status: design and data for stage 2 onward.** The rules for renting and buying are written and tested, and switched off until stage 3. Nothing else here is built, and none of it belongs to stage 1. The one-room demo doesn't change. Numbers like #29 are idea numbers in the [design doc](https://claude.ai/artifact/Ptj1GLUosdvbepAJHhhn6y), and "I" is Claude.

The town lives in tables, in [Data/World](../../Data/World/README.md). The maps and every table on this page are drawn from them by `python Tools/make-world-map.py`, so when a number changes, this page changes with it. What each block is like to stand on, who's there and what the signs say is in [the town guide](town-guide.md).

## The short version

- **The place is Corvale, an invented city in an invented county.** It has six districts and 24 blocks, about 1.1 by 1.3 km, plus a farm valley and a prison outside town. Apartment 4B is the center of the map.
- **The city line runs along a railway viaduct, right beside your building.** Your side is county land, so the sheriff polices it. Walk under the bridge and it's the city police. That's why the [ladder](../design/progression.md) swaps agencies when you move up from the door to the road.
- **It opens a slice at a time:** your own block in stage 2, half a neighborhood in stage 3, the other half in stage 4, then a district with each of the first four updates.
- **There are 19 places to rent, buy or be given,** from 4B to a farm. The house is the hinge of stage 3, and the laundromat is the one the money-washing code already knows.
- **It costs about 26.5 build weeks before Early Access,** and about 73 in all. No stage spends more than 30% of its time on the town.
- **Stages 2 and 3 hold more work than they have weeks,** and the town isn't the main reason. I have a fix for each. See [stages 2 and 3 are too full](#stages-2-and-3-are-too-full).

## The map

![Map of Corvale and its county. Kilnside is west of the railway, Calder is east of it, Ropewalk is south across the river, Pellmoor is east, the Exchange is north, and Harrow Valley and the prison are far to the west.](corvale-map.svg)

| District | What it's for | What changes when you get there |
| --- | --- | --- |
| **Kilnside** (stage 2) | Home, the first regulars and the first time you're watched. | [A deputy on the street](../design/street-deputy.md) can see your window, and what you carry. |
| **Calder** (stage 3) | The neighborhood you learn by heart: a house, a front, shops and a rival. | City police, a rival crew, and a car worth having. |
| **Ropewalk** (Update 1) | The port. Wholesale costs 20% less here (DT_Backgrounds, `PortTown`). | One bridge in and out, so a checkpoint means something. |
| **Pellmoor** (Update 2) | The suburb: quiet houses to hide things in, and customers with money. | Low patrols, but neighbors who write things down. |
| **The Exchange** (Updates 3 and 4) | Court and jail first, then downtown for full servers. | The law's own ground, and the crowds. |
| **Harrow Valley** (later) | Land, greenhouses and the county line. | Free sunlight that anyone can see from the air (#18). |

Risk follows #115: the suburb is low risk with few customers, and the port and downtown are high risk with many. Each district uses a starting place that [character creation](../design/progression.md) already has, so a player from the port town comes from Ropewalk.

**Licensed shops (#26) are over the county line.** The state allows them, but Corvale County never did. That keeps your market yours, and gives the endgame a line to cross (#236).

## The first neighborhood

![Plan of Kilnside and Calder with numbered places: eight blocks either side of the railway viaduct.](first-neighborhood.svg)

This is the whole game until Early Access, so it's small on purpose: eight blocks, about 350 m across. The tech plan asks for 6 to 10.

**Stage 2 gives you the way out of the door.** You get the Halcyon's stairs and lobby, and both sides of Tallow Street. It's the view from 4B's window, except now you're standing in it, and so is a patrol.

**Stage 3 opens three Calder blocks.** The Terrace has your house, Laundry corner has your front, and the Market side has the shops and the crew who say it's theirs. That's one block to live on, one to earn on and one to argue over.

**Stage 4 opens the other three.** Calder Green is the park, the school fence and the police station: the block that teaches you where not to stand (#249). The Towers has the most customers on one block and the most eyes. The Yard is where the night happens.

The people on those last three blocks exist as data from stage 3. They text you and buy from you, and a block only needs streets once you walk on it. That moved about three weeks of building out of the crowded stage.

**Every block has to earn its place:** one reason to go, one person you know by name, and one thing that can go wrong there. If a block can't say all three, it doesn't get built.

### All 24 blocks

"People from" is when a block's residents start buying. "Walk there from" is when you can stand on it.

<!-- BEGIN GENERATED: blocks -->
| Block | People from | Walk there from | Risk | Residents | Spend a week | Patrols a day | What it's for |
| --- | --- | --- | --- | --- | --- | --- | --- |
| **Kilnside** (sheriff) | | | | | | | |
| The Halcyon block | Stage 2 | Stage 2 | medium | 170 | $1,306 | 2 | Your building and its neighbors. |
| The Brickyard | Stage 2 | Stage 2 | medium | 110 | $845 | 2 | The view from your window: the bus stop, the corner store and a low brick row. |
| **Calder** (city police) | | | | | | | |
| The Terrace | Stage 3 | Stage 3 | medium | 90 | $644 | 3 | Row houses with basements. Your first house. |
| Calder Green | Stage 3 | Stage 4 | medium | 40 | $208 | 8 | A park, a school and the police station: nowhere to sell. |
| Laundry corner | Stage 3 | Stage 3 | medium | 150 | $1,200 | 4 | The front: the laundromat, with flats above it. |
| The Market side | Stage 3 | Stage 3 | medium | 130 | $1,193 | 4 | Shops: garden supplies, the dry cleaner's, the bank machine. |
| The Towers | Stage 3 | Stage 4 | medium | 240 | $1,958 | 4 | The most customers on one block, and the most eyes. |
| The Yard | Stage 3 | Stage 4 | medium | 60 | $720 | 3 | Nights: the bar, the hardware store and the lot where cars change hands. |
| **Ropewalk** (city police) | | | | | | | |
| The Rows | Update 1 | Update 1 | high | 220 | $2,138 | 3 | Dockworkers' row houses, packed tight. The first grow house. |
| Sardine Flats | Update 1 | Update 1 | high | 170 | $1,809 | 3 | Flats in an old cannery over a bar that never shuts. |
| The Docks | Update 1 | Update 1 | high | 0 | $0 | 6 | Where product comes in. Nobody lives here. |
| The Sheds | Update 1 | Update 1 | high | 20 | $168 | 2 | Lock-ups, boat sheds and the mechanic: room to work on a car. |
| The Truck stop | Update 1 | Update 1 | high | 50 | $638 | 3 | The Connect's table, and the road out of town. |
| **Pellmoor** (sheriff) | | | | | | | |
| Quarry Road shops | Update 2 | Update 2 | low | 20 | $208 | 4 | A strip mall, a car wash and a car lot: fronts with parking. |
| Pellmoor Drive | Update 2 | Update 2 | low | 80 | $832 | 4 | Lawns, driveways and the residents' association. |
| Pellmoor Court | Update 2 | Update 2 | low | 60 | $624 | 3 | A dead-end street. Quiet, and every car on it is somebody's news. |
| The Hill | Update 2 | Update 2 | low | 60 | $924 | 5 | Big houses and the best-paying customers on the map. |
| **The Exchange** (city police) | | | | | | | |
| Courthouse Square | Update 3 | Update 3 | high | 120 | $1,075 | 10 | The courthouse, the county jail and the lawyers around them. |
| The Arcade | Update 4 | Update 4 | high | 320 | $4,256 | 8 | Clubs, bars and the old crew's social club. |
| Market Hall | Update 4 | Update 4 | high | 460 | $4,379 | 7 | Crowds: the easiest place to vanish and the easiest to be seen. |
| The Heights | Update 4 | Update 4 | high | 900 | $7,830 | 7 | Apartment towers, homes for a full server's players and customers. |
| The Civic block | Update 4 | Update 4 | high | 180 | $1,462 | 12 | City hall, the hospital and police headquarters. |
| **Harrow Valley** (sheriff) | | | | | | | |
| The Crossroads | Later | Later | low | 120 | $576 | 1 | One store, one bar and a grange hall. Everyone knows everyone. |
| Harrow farms | Later | Later | low | 40 | $192 | 1 | Fields, barns and greenhouses. |
<!-- END GENERATED: blocks -->

## The Halcyon

![The Halcyon's upper floors, its ground floor, and a slice through the building and across Tallow Street.](halcyon.svg)

The building is worked out from the [studio's measured layout](../level/studio-layout.md), so the demo's room and hallway drop in without moving a wall.

- **Four floors and 14 homes.** One hallway is built once and used four times. Only 4A (Doreen), 3B (who gets your leaks), the MGMT office and the lobby ever need an inside.
- **The front door is straight below your window.** The demo says you can never see who's at the entrance, and this is why.
- **One stair, on the west side.** Everyone who comes up passes every landing. That's good for you when you listen, and bad for you when you carry.

## Places you can hold

<!-- BEGIN GENERATED: properties -->
| Property | From | Where | What it costs | What it opens |
| --- | --- | --- | --- | --- |
| The Halcyon, unit 4B | Stage 1 | The Halcyon block | $160 a week | Everything you start with: one closet, one door and a view of the street. |
| The house on Calder: two rooms and a basement | Stage 3 | The Terrace | $230 a week, $2,000 to move in, or buy for $140,000 from Update 2, mortgage possible | A second and third tent, the news room (#252), then a wired grow room and the lab in the basement in Update 1. |
| Bright Side Laundry | Stage 3 | Laundry corner | $9,000 | Clean money, and a job that explains your bank account. |
| A lock-up at the Sheds | Update 1 | The Sheds | $90 a week, $360 to move in | A bay to build a compartment out of sight (#142), and a place to keep a second car. |
| An end-of-row house | Update 1 | The Rows | $260 a week, $2,000 to move in | The grow house: 30 plants and up, a drying room and a power bill that needs explaining. |
| The boarded-up house on the Brickyard | Update 2 | The Brickyard | $20,000 clean or $26,000 dirty | The first place that isn't your home to keep what you wouldn't want found there. |
| A bungalow at the end of the court | Update 2 | Pellmoor Court | $235,000, mortgage possible | A garage that shuts, no shared walls and a bank that wants to see tax returns. |
| Shed 12 | Update 2 | The Sheds | $1,350 a week, $12,000 to move in | Hundreds of plants behind a real business, with a loading door. |
| The food truck pitch | Update 2 | The Yard | priced in Update 2 | The cheapest second front. It moves between blocks. |
| The empty shop on Calder Street | Update 2 | The Market side | priced in Update 2 | Chairs, appointments and tips nobody can count. |
| Sunup Grocery | Update 2 | The Brickyard | priced in Update 2 | The shop you used to buy lighters in. |
| The Late Shift | Update 2 | The Yard | priced in Update 2 | The biggest cash business in Calder, and the most witnesses. |
| Halfshaft Motors | Update 2 | The Sheds | priced in Update 2 | Your own compartments, and other people's (#149). |
| Quarry Road Car Wash | Update 2 | Quarry Road shops | priced in Update 2 | High takings that are hard to count, and a queue of witnesses. |
| Quarry Road Motors | Update 2 | Quarry Road shops | priced in Update 2 | Big single sales, and cars that don't trace to you (#149). |
| A halfway house room | Update 3 | Courthouse Square | nothing: it's assigned | Somewhere to sleep after prison if you lost everything else (#45). |
| A flat in the Heights | Update 4 | The Heights | $300 a week, $2,600 to move in | A home for every player on a full server. |
| The boat shed | Later | The Sheds | $160 a week, $640 to move in | River runs (#199). |
| A farm at the end of the road | Later | Harrow farms | $180,000, mortgage possible | Greenhouses and open fields: free sunlight that anyone can see from the air (#18). |
<!-- END GENERATED: properties -->

Each property differs in things you can feel, and all of them are columns in the table:

- **Shared walls** carry noise and smell. 4B has two, the bungalow has none.
- **The power supply** caps how much you can grow: 1,440 W in 4B, 19,200 W in the house, 38,400 W in the grow house.
- **Exits** decide how a raid goes. 4B has one door.
- **Crew slots** say how many people can work there in a day before it looks odd ([the crew](../design/crew.md)).
- **Stash level** runs from 0, a halfway house where rooms get searched, to 4, a garage that shuts (#177).

**Three kinds of money open three kinds of place.** Dirty cash rents a room or a lock-up. Clean cash buys a front. Only income you can prove gets a mortgage on the bungalow, and that's the clearest reason to wash money at all.

### Getting a place, and keeping it

These rules are written and tested ([how they work](../../Plugins/FeloniousSim/README.md#how-places-around-town-work-in-short)), and switched off until stage 3. They start with the six places you reach first. Every number is in [DT_PropertyRules](../../Data/World/DT_PropertyRules.csv).

| Place | To get it | Each week | Before the first bill | Plants, and wired | Crew a day |
| --- | --- | --- | --- | --- | --- |
| The house on Calder, rented | $2,000, half of it a deposit | $230 | 4 weeks | 6, then 12 | 2 |
| The lock-up | $360, half of it a deposit | $90 | 2 weeks | none | 1 |
| The grow house | $2,000, half of it a deposit | $260 | 4 weeks | 36, comes wired | 3 |
| The stash house | $20,000 clean, or $26,000 in cash | $40 | 1 week | 3 | 2 |
| The bungalow, with a mortgage | $47,000 clean | $418 | 1 week | 6, then 12 | 1 |
| Shed 12 | $12,000, half of it a deposit | $1,350 | 4 weeks | 200, comes wired | 8 |

- **Rent is late slowly, and never by surprise.** After 5 days there's a $25 fee. After 7 a letter comes with a date on it, two weeks off. Pay everything before that date and it's forgotten. Miss it and you're out, the deposit is gone, and nobody lets you have that place again for 8 weeks.
- **A bank is slower and costs more.** A place you own gets its letter after 4 weeks and 8 more to pay. Then it's sold for 70% of its price, and you get what's left after the loan.
- **The deposit comes back if you leave the place as you found it.** Wire a grow room into a rented house and it's gone.
- **A mortgage wants a fifth down in clean money, and proof.** The bank looks at the last 8 weeks of what your front paid you. All the places you own may together cost a third of that. Rents aren't counted. The house on Calder needs about $657 a week, and the bungalow about $1,268. The realtor takes you there.
- **Buying never washes money.** The deposit on a place you rented comes back in cash when you buy it, never off the price. You can sell after 8 weeks, and 8% goes to the agent and the county. A place bought with street money sells for street money.
- **A search that finds a grow costs you the rooms.** The second one at the same address costs you the place. Police finding nothing costs nothing. They remember the address, also after you move out, get evicted or come back from prison.
- **Nobody throws you out while you're locked up.** A letter counts only the days you're home: you come back with the days you had left on it, never fewer than one, and being let out early brings the date forward by the same days. A letter that arrives while you're inside gets its whole wait from the day you're home. At a booking nobody knows yet how long you'll be, so at least two days are left after it. A long sentence ends every lease, and what you own waits for you.
- *Assumption, yours to reverse:* a lock-up stops a letter's count instead of starting it again, so being booked every couple of weeks can't keep a place for free.
- **Lose your home and you're back in the studio.** 4B is always there, for its rent.

**What it did to the long climb.** In the [eleven-month playthrough](../balance/long-game.md) the players now rent through these rules. The first car, the laundromat, the first hire and the Boss rung all came within about a week of where they were. A mortgage on the house is possible from about day 220 for the careful player, the earliest. Buying it is a real choice: it pushes the way out from day 267 to about day 323 for that player, and 28 of 80 didn't get there in eleven months. The bank counts a front's pay less the soap its owner bought, which is about a fifth lower, and that moved none of these days: the down payment is what the player waits for.

**What's left open.** Tenants, prices that move with the block, and the four places that aren't in the list or a front: the halfway room, the flat, the boat shed and the farm. They have rows, and wait for their updates. Who holds a block is up to who sells there, never to who owns a house on it ([rivals](../design/rivals.md)). A house also keeps savings out of the county's reach: a prison stay takes a quarter of the bank and none of a house, and selling costs 8%. That matters from Update 3, and wants another look then.

**One price, one place.** Prices that already live in another table (the house, the stash house, the laundromat, 4B's rent) stay there, and this table points to them. The data check fails if two tables give two prices.

### The fronts

Bright Side Laundry is the `Laundromat` in [DT_FrontTypes](../../Data/Money/DT_FrontTypes.csv), the front the money-washing code is tested on. Its door hours, 7 am to 9 pm every day, come to the 98 hours a week that table counts on. What it's like to own is in [Running a front business](../design/fronts.md).

Seven more fronts are placed for Update 2, all in the front types the economy design lists. Their first numbers wait in [DT_FrontPlans](../../Data/Fronts/DT_FrontPlans.csv), and move to `DT_FrontTypes` when they're built. Two are shops you'll already know by then: the grocery and the bar.

## Police, court and prison

<!-- BEGIN GENERATED: law -->
| Place | Where | Outside from | Inside from | What it's for |
| --- | --- | --- | --- | --- |
| Sheriff's substation, County Road 9 | County Road 9, west of Kilnside | Update 5 | Update 5 | Where Deputy Coombs and the county patrols come from. |
| Corvale County Jail | Courthouse Square | Update 3 | Stage 2, as a set | Booking, the holding cell and the interview room. |
| Corvale City Police, Calder Station | Calder Green | Stage 4 | Update 5 | Where the city's patrol cars leave from. |
| Corvale County Courthouse | Courthouse Square | Update 3 | Stage 3, as a set | One courtroom and a hallway. |
| Fallow Ridge State Prison | its own map, north-west of town | Update 3 | Update 3 | The prison game (#42). |
| The library at Fallow Ridge | its own map, north-west of town | Update 3 | Update 3 | Where Legal knowledge is earned. |
| Parole and Probation | The Market side | Update 3 | Update 3 | Meetings, tests and a chair that faces the door (#45). |
| Corvale City Police Headquarters | The Civic block | Update 5 | Update 5 | The detectives' floor and the evidence room. |
<!-- END GENERATED: law -->

**A set is an inside with no outside.** You're arrested, the screen fades, and you're in the booking hall. Nobody has to build downtown for that. So the jail works in stage 2, a courtroom works in stage 3, and the square around them waits for Update 3.

**Until then police arrive from where they'd come from:** patrol cars from the west for the sheriff, and from Calder Green for the city. The two stations and headquarters get insides only when players can work there, in Update 5.

**Fallow Ridge is a separate map.** The van ride there hides the load.

What happens in these rooms is in [After the arrest](../design/after-the-arrest.md). This page says where they are and when they get built.

## Getting around

<!-- BEGIN GENERATED: travel -->
| From the house on Calder to | From | Along the roads | On foot | By bike | By bus | By car |
| --- | --- | --- | --- | --- | --- | --- |
| The Halcyon | Stage 3 | 260 m | 74 s (0.6 h) | 40 s (0.3 h) | no bus | 22 s (0.2 h) |
| The laundromat | Stage 3 | 141 m | 40 s (0.3 h) | 22 s (0.2 h) | no bus | 12 s (0.1 h) |
| The bar | Stage 4 | 160 m | 46 s (0.4 h) | 25 s (0.2 h) | no bus | 13 s (0.1 h) |
| The truck stop in Ropewalk | Update 1 | 793 m | 227 s (1.9 h) | 122 s (1.0 h) | 170 s (1.4 h) | 66 s (0.6 h) |
| The bungalow in Pellmoor | Update 2 | 860 m | 246 s (2.0 h) | 132 s (1.1 h) | 181 s (1.5 h) | 72 s (0.6 h) |
| Courthouse Square | Update 3 | 537 m | 153 s (1.3 h) | 83 s (0.7 h) | 124 s (1.0 h) | 45 s (0.4 h) |
| The far end of the Exchange | Update 5 | 729 m | 208 s (1.7 h) | 112 s (0.9 h) | 185 s (1.5 h) | 61 s (0.5 h) |
| The farm in Harrow Valley | Later | 2,511 m | 717 s (6.0 h) | 386 s (3.2 h) | no bus | 209 s (1.7 h) |
<!-- END GENERATED: travel -->

The times are real seconds, with in-game hours in brackets, on Real pace: the 48-minute day you chose for the full game. One real minute is half an in-game hour.

- **On foot covers everything until Early Access.** The longest walk there and back in the first neighborhood is about two and a half minutes. That's long enough to be seen and short enough not to be a chore.
- **The car isn't for distance at first.** In stage 3 it's for the trunk and for looking like you belong, and its plates lead back to you. It earns its speed in Update 1, when it halves a delivery run ([vehicles and deliveries](../design/vehicles.md#what-to-build-first)).
- **The bus starts in Update 1.** Inside the first neighborhood it would be slower than walking. You sit in it, look out and answer texts, and nobody can trace a plate to you.
- **The bridge is the one gate.** Merrow Bridge is the only road to Ropewalk, so it's the only place a checkpoint has to be built (#147).
- **The farm is the long drive,** about three and a half minutes each way. It's the price of land nobody walks past.

Nobody can skip time on Real pace, so a bigger map would mean more minutes spent driving. That's the reason to stop at about 1.3 km: your patience runs out before the PC does.

## People and what they spend

<!-- BEGIN GENERATED: demand -->
| By | Residents on the map | Who buys | What they spend a week | The rung you're on | Its full week of sales | Share of local spending |
| --- | --- | --- | --- | --- | --- | --- |
| Stage 2 | 280 | 45 | $2,150 | The door | $1,600 | 74% |
| Stage 3 | 990 | 159 | $8,074 | On the road | $4,000 | 50% |
| Stage 4 | 990 | 159 | $8,074 |  |  |  |
| Update 1 | 1,450 | 245 | $12,827 | Supplier | $10,000 | 78% |
| Update 2 | 1,670 | 274 | $15,415 | Operator | $30,000 | 1.9 times it, so most is sold off the map |
| Update 3 | 1,790 | 294 | $16,490 |  |  |  |
| Update 4 | 3,650 | 593 | $34,417 |  |  |  |
| Later | 3,810 | 612 | $35,185 | Boss | $80,000 | 2.3 times it, so most is sold off the map |
<!-- END GENERATED: demand -->

This checks the map against the [ladder](../design/progression.md): could the people who live here really buy what each rung sells?

- **Kilnside runs out on purpose.** A full week at the door sells to about three quarters of everything its two blocks spend. You feel the ceiling, and that's what sends you under the viaduct.
- **On the road, you need half of what the neighborhood spends.** The rival crew holds much of the rest, so growing means taking.
- **From Supplier up you sell mostly to sellers.** By Operator the whole town couldn't buy what you make, so product has to leave on the road from the truck stop.

Most residents are only data. In stage 3 about 60 of the 990 get a face, a home and a daily routine. The rest buy, talk and move money without ever being drawn.

## How it gets built

Everything here is generated: gray boxes from a script, textures from an image generator, and single props from a 3D generator. No bought packs, as the [art plan](https://claude.ai/artifact/1BUEazXGHSdCpEDwD9VEwt) decided. One rule makes that affordable: **build few pieces, and use them everywhere.**

Stage 2's street and the Halcyon's stairs have walkthroughs, piece by piece: [build weeks 39 to 43](../guides/build-weeks/weeks-39-43.md).

### Three measurements that never change

1. **A 3 m grid.** Every wall, window and door piece is 3 m wide, and every floor is 3 m high. The studio is two pieces wide, so it already fits.
2. **One street.** Every city street is 17.5 m from wall to wall, the distance the studio's window view was measured with. One road, one curb and one crossing then work everywhere.
3. **One block.** Most city blocks are 82.5 m long, so one block's sidewalk, corners and street lights fit the next.

### The kits

A kit is a set of 10 to 20 wall, window, door and roof pieces that snap together. Nine kits build all 24 blocks, with a few extra pieces for the docks and downtown. The prison has its own kit.

<!-- BEGIN GENERATED: kits -->
| Kit | First needed | Blocks it builds | What's new in it |
| --- | --- | --- | --- |
| Walk-up | Stage 2 | 3 | The first one, so everything is new |
| Shopfront | Stage 3 | 4 | A 4 m ground floor with big windows. Walk-up walls above it |
| Terrace | Stage 3 | 2 | A narrow house front, a step and a basement window |
| Slab | Stage 4 | 2 | One balcony piece, repeated eight floors high |
| Shed | Stage 4 | 4 | A big plain box, a roller door and a fence. The cheapest |
| Civic | Stage 4 | 3 | Wide steps, a stone front and a flagpole |
| Cottage | Update 2 | 4 | A pitched roof, a garage and a lawn |
| Strip mall | Update 2 | 1 | A long low roof and a sign on a pole |
| Farm | Later | 1 | A barn, a greenhouse and fences |
<!-- END GENERATED: kits -->

### One block, start to finish

1. **Row first.** Add it to `DT_Blocks` and run the map script. If the script complains, the block is in the wrong place.
2. **Gray boxes.** The kit pieces come from a script like `Tools/make-graybox-meshes.py`, which made the studio's props, built on the shapes in `Tools/meshkit.py`. I write the script, and you place the pieces in Unreal.
3. **Walk it.** Can you find the shop, the alley and the way out without a map?
4. **Fill it with people and check the frame rate.** Do this before any texture, because a slow gray block never gets faster.
5. **One texture set per kit,** plus signs. Words on signs are typed in Unreal, never painted by a generator.
6. **Clutter last.** Bins, puddles, posters and parked cars are scattered by rules, not by hand.

### The first street

Stage 2's piece of Tallow Street, between the Halcyon and the Brickyard, has its gray boxes: 39 kit pieces on the 3 m grid, on the 17.5 m street, placed in the demo room's coordinates. Nothing has been opened in Unreal yet. The cross streets aren't built, so both ends of the street are open.

![Plan of the first street from above.](../level/street-plan.png)

The [layout table](../level/street-layout.csv) says where every piece goes, and there are pictures of [the street from eye level](../level/street-views.png) and [the pieces](../level/street-pieces.png). To make the models, the table and the pictures again (it also walks the street to check that nothing blocks the way):

```fish
git lfs pull
python3 Tools/make-street-kit.py
```

### In Unreal

- **World Partition** loads the map in squares around the player. Its defaults are squares of 128 m, loaded up to 256 m away ([Epic](https://dev.epicgames.com/documentation/en-us/unreal-engine/world-partition-in-unreal-engine)). The first neighborhood is about 350 m across, so nearly all of it is loaded at once. Plan its speed as if nothing ever unloads. Loading in pieces only starts to help with Ropewalk, across the river.
- **Far blocks become one simple shape.** Unreal calls this [HLOD](https://dev.epicgames.com/documentation/unreal-engine/world-partition-hierarchical-level-of-detail-in-unreal-engine), and it's how you see Ropewalk's cranes from Calder without loading Ropewalk.
- **A building is a Packed Level Actor.** It turns all of a building's wall pieces into one cheap object, and it's meant for static buildings and facades ([Epic](https://dev.epicgames.com/documentation/unreal-engine/level-instancing-in-unreal-engine?lang=en-US)). It keeps only the plain meshes, so doors, lights and anything you can use are placed beside it.
- **An inside is a Level Instance.** The house, the laundromat and each hallway are small levels of their own, placed on the map. Change the hallway once and all four floors change.
- **The viaduct is a wall across the view,** so each side of the first neighborhood mostly draws only itself.

## What each stage's slice costs

<!-- BEGIN GENERATED: weeks -->
| Slice | New blocks | New kits | Places to go inside | Build weeks | Share of the stage |
| --- | --- | --- | --- | --- | --- |
| Stage 2 | 2 | 2 | 2 | **6** | 23% of about 26 weeks |
| Stage 3 | 3 | 2 | 5 | **11** | 25% of about 43 weeks |
| Stage 4 | 3 | 3 | none | **9.5** | 18% of about 52 weeks |
| Update 1 | 5 | 1 | 6 | **9.5** | no dates yet |
| Update 2 | 4 | 2 | 12 | **9** | no dates yet |
| Update 3 | 1 | 1 | 15 | **10.5** | no dates yet |
| Update 4 | 4 | 1 | 3 | **9.5** | no dates yet |
| Update 5 | none | none | 3 | **2.25** | no dates yet |
| Later | 2 | 1 | 3 | **6** | no dates yet |

The whole town is about 73 build weeks, 26.5 of them before Early Access. A build week is about 20 hours, as in the [one-room demo plan](../demo/one-room-demo.md).
<!-- END GENERATED: weeks -->

These are estimates, and nobody has built a block yet. The first real measurement is stage 2's street and walk-up kits. Write the true number of weeks into the `ActualWeeks` column of [build-plan.csv](build-plan.csv), run the script, and every later slice is rescaled by how far off I was. If that pushes a stage past 30%, the script warns you instead of failing, because the honest number is the useful one.

**If a slice runs late, cut in this order.**

| Slice | Cut first | Then | Never cut |
| --- | --- | --- | --- |
| Stage 2 | The Halcyon's roof | The brick row's far end | The lobby and the front steps: that's where you get caught |
| Stage 3 | The first textures (a gray block can still be fun) | The garden store's inside, since you can order online | The house and the laundromat |
| Stage 4 | The Towers, as a backdrop you can't walk to | Shopfronts that change | The speed pass |
| Update 1 | The Sardine Flats block | The dock's insides | The bridge |

### Stages 2 and 3 are too full

Sizing the town meant adding up everything else that lands in the same months. Every design counts its own weeks, and nobody had added them together.

| | Stage 2 | Stage 3 |
| --- | --- | --- |
| Weeks there are | about 26 | about 43 |
| The town | 6 | 11 |
| Demo versions folded in by the [roadmap](../roadmap.md) | 12, for version 2 | 21 to 26, for versions 3 and 5 and part of 4 |
| Getting arrested, booked and bailed | about 8, besides the jail set above | not counted here |
| The [first rival crew](../design/rivals.md) | none | 3 to 4, and the month stage 3 gained for it |
| **Left for the rest** | **none** | **2 to 8** |
| What the rest is | The patrolling officer, witnesses, the warrant and the raid | [Deliveries and the car](../design/vehicles.md) (1 to 4 weeks), the front, residents with routines, co-op for four, saves that hold and character creation |

**What I'd do in stage 2: build the smallest version of the arrest first.** Its design sizes that at about 4 weeks. Version 2 already brings heat and a first knock, so the 4 weeks this frees can go to the patrol and the raid.

**What I'd do in stage 3: move demo version 5, "a room that feels lived in", to stage 4.** That frees 8 weeks. Stage 4 has about 52 and carries 9.5 for the town and 6 for version 6, so it has room. The room's comforts also matter most right before strangers see the game.

Even then both stages are tight. The honest answer comes at the fun check, when you know how long 22 planned weeks really took you.

### Every item

<!-- BEGIN GENERATED: items -->
**Stage 2, 6 weeks**

| Weeks | What gets built |
| --- | --- |
| 1 | Street kit in gray boxes: road, curb, sidewalk, lamp, sign, bus stop, parked car. One street section for the whole city, the 17.5 m one measured from 4B's window |
| 1.5 | Walk-up kit in gray boxes: wall, window, door, steps, stairs, roof edge, all on a 3 m grid. The studio is two 3 m bays wide, so it already fits |
| 1 | The Halcyon: stairs, four hallways, lobby, front steps and roof. One hallway, reused on every floor |
| 0.5 | Tallow Street: the two block faces you see from the window. Street fronts only |
| 1 | The walk out of the front door: patrol route, walking paths, street lighting at night |
| 1 | County jail: booking hall, holding cell, interview room. A set with no outside. What happens in it belongs to the after-the-arrest design |

**Stage 3, 11 weeks**

| Weeks | What gets built |
| --- | --- |
| 1 | The big map: streaming cells, buildings as level instances, the demo room placed at the center |
| 1.5 | Shopfront and terrace kits in gray boxes. Both reuse the walk-up kit's walls and windows |
| 1.5 | Calder's first three blocks: the Terrace, Laundry corner, the Market side |
| 1 | The house: two rooms, a basement and the news room corner |
| 1 | The laundromat floor and its back office |
| 1 | Potter's Row Garden Supply and Sunup Grocery |
| 0.5 | One courtroom and a hallway. A set until Update 3 |
| 1 | Streets a car can use: lanes, parking, signs. The car itself is a separate feature |
| 2 | First textured pass: brick, stucco, asphalt, glass, signs. Generated textures on the gray-box kits |
| 0.5 | 60 frames a second in the walkable blocks |

**Stage 4, 9.5 weeks**

| Weeks | What gets built |
| --- | --- |
| 1.5 | Slab, shed and civic kits |
| 1.5 | Calder's other three blocks: Calder Green, the Towers, the Yard |
| 2 | Final look for Kilnside and Calder |
| 1 | Street clutter placed by rules: bins, puddles, posters, parked cars |
| 1 | Night, rain and what they do to the street |
| 1 | Shopfronts that change: open, shut, boarded up, reopened (#49) |
| 1.5 | 60 frames a second on a mid-range PC and a steady rate on Steam Deck |

**Update 1, 9.5 weeks**

| Weeks | What gets built |
| --- | --- |
| 1 | The Merrow, its banks and Merrow Bridge |
| 0.5 | The bus: a seat, a window and a fixed line. You sit in it, so it needs no driving code |
| 1 | Dock pieces: big shed, crane, container, chain fence |
| 2.5 | Ropewalk's five blocks |
| 2 | A lock-up, the mechanic's, the truck stop, the retired cook's kitchen, the grow house |
| 0.5 | The house's basement, wired as a grow room and fitted as a lab |
| 0.5 | A checkpoint on the bridge that comes and goes |
| 1 | Rust, wet concrete, container paint, water |
| 0.5 | Speed pass |

**Update 2, 9 weeks**

| Weeks | What gets built |
| --- | --- |
| 1 | Cottage and strip mall kits |
| 2 | Pellmoor's four blocks |
| 3.5 | Seven fronts fitted out: food truck, nail salon, grocery, bar, garage, car wash, car lot. The nail salon and bar shells are already built |
| 1.5 | The bungalow, the boarded-up house, Shed 12, the realtor's and the accountant's |
| 0.5 | Lawns, siding, driveways |
| 0.5 | Speed pass |

**Update 3, 10.5 weeks**

| Weeks | What gets built |
| --- | --- |
| 1.5 | Prison kit: cell, tier, bars, concrete, fence, tower |
| 5.5 | Fallow Ridge: cell block, yard, chow hall, kitchen, laundry, workshop, library, chapel, infirmary, visiting room, segregation. The law design's list |
| 0.5 | The van there and the bus back. Hides the map load |
| 0.75 | Courthouse Square around the jail and courtroom sets |
| 0.75 | The parole office, the lawyer's office, the halfway room |
| 1 | Prison and square |
| 0.5 | Speed pass |

**Update 4, 9.5 weeks**

| Weeks | What gets built |
| --- | --- |
| 1.5 | Downtown towers and the arcade |
| 3 | The rest of the Exchange |
| 1.5 | The hospital, St. Brannoc's Hall, a flat in the Heights |
| 1.5 | Streaming for 32 to 64 players spread across the city |
| 1 | Downtown at night |
| 1 | Speed pass with a full server |

**Update 5, 2.25 weeks**

| Weeks | What gets built |
| --- | --- |
| 2.25 | Calder Station, headquarters and the sheriff's substation, inside. For player cops |

**Later, 6 weeks**

| Weeks | What gets built |
| --- | --- |
| 2 | Harrow Valley's hills, fields and County Road 9 |
| 1 | Barn, greenhouse, fence, silo |
| 1.5 | The Crossroads and the farms |
| 1.5 | The Long Matinee, Slip Nine and the airstrip |
<!-- END GENERATED: items -->

## Changing the town

Open the CSV in VS Code or a spreadsheet, change it, then run:

```
python Tools/make-world-map.py
```

It checks the town, redraws the maps and refills this page. Things to try:

- **Move a block:** change `CenterXM` in [DT_Blocks](../../Data/World/DT_Blocks.csv). Push it into a road and the script names both.
- **Change a rent:** `RentPerWeekUSD` in [DT_Properties](../../Data/World/DT_Properties.csv). Raise the house too far and `python3 Tools/check-data.py` tells you the deposit no longer matches.
- **Make landlords kinder:** `RentOutAfterDays` in [DT_PropertyRules](../../Data/World/DT_PropertyRules.csv) is how long the letter gives you.
- **Give a place more room:** `PlantSpots` and `PlantSpotsWired` in [DT_Properties](../../Data/World/DT_Properties.csv).
- **Move a street:** its points are in [roads.csv](roads.csv), in meters from 4B. X is east and Y is south, so Unreal's numbers are these times 100.

The script fails if blocks overlap, if a road cuts through one, if a place is far from its block, if the wrong police patrol a street, if a walk or drive takes too long, if the ladder needs more than the residents spend, or if a stage spends more than 30% of its weeks on the town. GitHub runs it on every push.

## Questions for you

None of these is urgent. I've designed for the recommended answer each time, and each one is a row or two to change.

| # | Question | What I recommend | Decide by |
| --- | --- | --- | --- |
| W1 | Should demo version 5 move from stage 3 to stage 4? | Yes. Stage 3 doesn't fit otherwise | The fun check |
| W2 | Should stage 2 start with the smallest version of the arrest? | Yes, and add the rest if weeks are left | The fun check |
| W3 | Character creation lets you come from the farm county, the suburb or the port in stage 4, but those districts open in Updates 1 and 2 and later. What then? | Everyone starts at the Halcyon. Your hometown gives its skills, prices and people by phone from the start, and becomes somewhere to visit when it opens | Stage 4 |
| W4 | Does the name Corvale stay? | Yes. The tables and the story already use it. I searched the web for the city, district and prison names and found no real town or known game place using them | Before the Steam page |
| W5 | Is one more district per update the right rhythm? | Yes, until Update 4. After that, finish and change the blocks you have (#49) before adding more | Update 1 |

## Checked against the content rules

- **Everything here is invented:** the city, the county, the agencies, the shops and the prison.
- **No children, anywhere.** The school is a building, a fence and a sign, and you never go in. Selling near it only ever costs you more.
- **Every resident who buys is an adult,** and so is everyone in the bars and at the tables.
- **Checkpoints, patrols and searches** stay at the level of news reports. No table says how to beat one.
- **The casino and the poker table** come later and use game money only.
- **The retired cook's lessons** use the invented chemistry.

## Where this comes from

**Ideas:** #18, #26, #29, #31, #41, #42, #45, #47, #49, #50, #61, #65, #115, #141, #142, #147, #149, #156, #160, #177, #199, #208, #236, #247, #249 and #252. No new idea list was made for this.

**From this repository:** the [roadmap](../roadmap.md) for when things open, the [progression ladder](../design/progression.md) for rungs, contacts and unlocks, the [studio layout](../level/studio-layout.md) for every measurement, and the [money tables](../../Data/README.md#money-stage-3-switched-off-in-the-demo) for the laundromat.

**From outside:** the mortgage's 7% is close to the US average for a 30-year loan, 7.15% on December 17, 2026 ([Freddie Mac](https://www.freddiemac.com/pmms)). Real lenders generally want two years of history from somebody who works for themselves, and sometimes accept one ([Fannie Mae](https://selling-guide.fanniemae.com/sel/b3-3.5-01/underwriting-factors-and-documentation-self-employed-borrower)). The game asks for eight weeks, because a whole playthrough is about eleven months. The rest of the numbers are mine.

**From the design docs:** a dense town of about 2 by 2 km that starts at 6 to 10 blocks (tech plan), 3,000 to 5,000 residents on a full server and about 90 for each player (economy design), and the list of rooms at Fallow Ridge (law design).
