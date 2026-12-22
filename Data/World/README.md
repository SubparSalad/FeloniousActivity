# World data

The town past the one-room demo, as eight tables. Nothing here is in the game yet: every row has a `Release`, the roadmap stage or update that first uses it, and version one imports none of it. The design, with the maps and the build weeks, is [docs/world](../../docs/world/README.md), and what each block is like to stand on is in [the town guide](../../docs/world/town-guide.md).

| File | What it holds | Rows |
| --- | --- | --- |
| [DT_Districts.csv](DT_Districts.csv) | The six parts of the map: who polices each one and which starting place it is | 6 |
| [DT_Blocks.csv](DT_Blocks.csv) | Every city block: who lives there, what they spend, how often police pass, its size and its building kit | 24 |
| [DT_Places.csv](DT_Places.csv) | Everywhere you can go or see: shops, bus stops, the police, the court, the jail and the places where contacts are found | 43 |
| [DT_Properties.csv](DT_Properties.csv) | Everything you can rent, buy or be given, with what it costs and what fits in it | 19 |
| [DT_PropertyRules.csv](DT_PropertyRules.csv) | How renting and buying work in one release: the deposit, how long a landlord or a bank waits, what a mortgage asks for, and what a search costs you. `DT_GameRules` names the row in `PropertyRules` | 3 |
| [DT_TravelModes.csv](DT_TravelModes.csv) | Ways to get around: speed, fare, what you can carry and whether your plates can be read | 4 |
| [DT_Brands.csv](DT_Brands.csv) | Every invented shop, brand and service, with its slogan and the day somebody checked that no real company has the name | 60 |
| [DT_Signs.csv](DT_Signs.csv) | The words on the walls: shop signs, windows, notices, posters and old paint, block by block | 102 |

Two planning tables live with the design, because the game never reads them: the streets in [roads.csv](../../docs/world/roads.csv) and the build weeks in [build-plan.csv](../../docs/world/build-plan.csv).

## Check it, then redraw it

After changing a number, run both. They work in fish.

- `python3 Tools/check-data.py` checks the links between tables: every contact has a place to be found, no price is written twice, a front is open the hours its takings count on, every name has been looked up, and every place you can see has a sign that fits.
- `python3 Tools/make-world-map.py` checks the ground: nothing overlaps, the right police patrol each side of the city line, trips aren't too long, and the people who live there can buy what the ladder sells. Then it redraws the maps and refills the tables in the design page.

## Rules that hold in every table

- **Map positions** are meters from apartment 4B, the center of the map. X is east and Y is south, so Unreal's X and Y are these numbers times 100.
- **`None` means none.** A cell that names a row of another table says `None` when there isn't one.
- **One price for one thing.** If a price lives in another table, it's 0 here and `PriceFrom` says where to look.
- **Prices here are final.** They already include the district, so nothing multiplies them again. A starting place's `RentMultiplier` in `DT_Backgrounds` is for the starting home's rent only.

## What the columns mean

### DT_Districts

| Column | Meaning |
| --- | --- |
| `Release` | When its first block opens |
| `Place` | The starting place in `DT_Backgrounds` that this district is. Its `WholesaleMultiplier` applies to product you buy here |
| `PatrolAgency` | Who patrols: `Sheriff` outside the city line, `CityNarcotics` inside it |

### DT_Blocks

| Column | Meaning |
| --- | --- |
| `Release` | When its residents exist as data: they text, buy and talk |
| `WalkRelease` | When you can walk there. Never before `Release` |
| `RiskZone` | `Low`, `Medium` or `High` (#115) |
| `Kit` | The set of building pieces it's made from |
| `Residents` | How many people live there. All of them are adults |
| `CustomerShare` | The part of them who buy, from 0 to 1 |
| `SpendPerCustomerUSD` | What each buyer spends in a week, on everyone's product, not only yours |
| `PatrolsPerDay` | Patrols that pass in a day when nothing is wrong. Heat adds to it |
| `CenterXM`, `CenterYM`, `WidthM`, `DepthM` | Where it is and how big, wall to wall, without the streets |

### DT_Places

| Column | Meaning |
| --- | --- |
| `Release`, `EnterRelease` | When it exists, and when you can go in. `Never` stays shut for good. A place can open before its block does: the jail is a set in stage 2 |
| `Block` | The block it stands on, or `None` for a bridge or somewhere outside town |
| `Kind` | What sort of place it is |
| `OpenHour`, `CloseHour` | Hours from 0 to 24. A bar that closes at 2 is open past midnight |
| `Contact` | The contact in `DT_Contacts` you meet here |
| `Agency` | The agency whose place it is |
| `bProtected` | Protected ground (#249): selling here costs more |

### DT_PropertyRules

The row decides which places are open: `Stage3` has the house, `Update1` adds the lock-up and the grow house, and `Update2` adds buying. The numbers are the same in all three today, except that only `Update2` names who takes you to the bank.

| Column | Meaning |
| --- | --- |
| `BillHour` | The hour the day's bills and letters come |
| `DepositPercent` | How much of the money to move in is a deposit. The rest is rent paid ahead, in whole weeks |
| `LateFeeAfterDays`, `LateFeeUSD` | A bill later than this gets the fee, once until everything is paid |
| `RentNoticeAfterDays`, `RentOutAfterDays` | How late rent is before a letter comes, and how many days the letter gives you |
| `LoanNoticeAfterDays`, `LoanOutAfterDays` | The same for a place you own: the bank, or the county for its taxes |
| `RefusedWeeks` | After you lose a place, how long nobody lets you have it again |
| `SearchesToLose` | Searches of one place that find a grow before the place is gone. Never the first one |
| `DownPaymentPercent`, `LoanYears`, `LoanInterestPercent` | The mortgage. Interest is by the year |
| `LoanPaymentPercent`, `ProvenWeeks` | The most of your proven pay that owning places may cost, and how many weeks of pay the bank looks at |
| `LoanContact` | The row of `DT_Contacts` who takes you to the bank, or `None` |
| `SellAfterWeeks`, `SellFeePercent` | How long you have to keep a place, and what selling it costs |
| `ForeclosurePercent` | What part of its price a place sells for when it's taken over debts |

### DT_Properties

| Column | Meaning |
| --- | --- |
| `Tenure`, `BuyRelease` | `Rent`, `Buy`, `Either` or `Assigned`, and when buying opens |
| `PriceFrom` | Where the opening price lives: `Here`, `Unlock` (`DT_Unlocks`), `FrontType` (`DT_FrontTypes`), `Bills` (`DT_Bills`) or `None` |
| `Grant` | What `DT_Unlocks` gives you when you get it. Its routes say how you can |
| `FrontType`, `Place` | For a front: its row in `DT_FrontTypes`, and the shop on the map it is |
| `RentPerWeekUSD`, `UpfrontUSD` | The rent, and the money you hand over to move in |
| `PriceUSD`, `UpkeepPerWeekUSD`, `bMortgage` | The price to buy it, what owning it costs a week, and whether a bank lends on it. A bank wants income you can prove |
| `FloorAreaM2` | Floor area in square meters |
| `GrowTier` | The growing design's grow space tier, 0 to 5. 0 means nowhere to grow |
| `PlantSpots`, `PlantSpotsWired` | How many plants there is room and power for, and how many once a grow room is wired. The same number where none fits, or where the place comes wired |
| `PowerLimitWatts` | What the wiring can carry for grow gear. 0 means it isn't for that |
| `bFitsGrowRoom`, `bFitsLab`, `bFitsWorkshop`, `bFitsNewsRoom` | Which rooms you can build there |
| `StashLevel` | How safe it is to keep things, from 0 (searched as a rule) to 4 (a garage that shuts) (#177) |
| `CrewSlots` | How many people can work there in a day before the comings and goings look odd |
| `SharedWalls` | Walls with a neighbor on the other side, who hears and smells |
| `Exits` | Ways out |
| `ParkingSpaces` | Cars it holds |

### DT_TravelModes

| Column | Meaning |
| --- | --- |
| `SpeedMps` | Average speed in meters a second, with stops |
| `WaitGameMinutes`, `FareUSD` | Wait before it leaves, in in-game minutes, and the ticket |
| `CarryLiters` | How much you can carry |
| `bHasPlates`, `bStoppedAtCheckpoints` | Whether it can be traced to you, and whether a checkpoint stops it |

### DT_Brands

| Column | Meaning |
| --- | --- |
| `Release` | When its name first turns up anywhere, even on a poster |
| `Kind` | `Product`, `Service`, `Shop`, `Bank` or `News` |
| `Sells`, `Slogan` | What it sells, and the line under its name |
| `Place` | Its shop in `DT_Places`, if it's on the map. The two have the same `DisplayName` |
| `CheckedOn` | The day somebody searched the web and found no real company with the name. [How to check one](../../docs/world/town-guide.md#checking-a-name) |

### DT_Signs

| Column | Meaning |
| --- | --- |
| `Release`, `ComesDown` | When it goes up, and when it's taken down or replaced. `Never` stays up |
| `Block`, `Place` | The block it's on, and the place it belongs to. `None` for a bridge, or for a shop that isn't a place yet |
| `Brand` | Its row in `DT_Brands`, if it's one |
| `Kind` | `ShopSign`, `Window`, `Notice`, `Poster` or `Painted`. It sets how many letters fit |
| `Text`, `SmallText` | The words, and the small print under them |
| `Where` | Where it hangs, for whoever builds the wall |

In every table, `DisplayName` is what the player reads, `WhatFor` (or `Unlocks`) is the reason the row exists, and `Notes` are for us.
