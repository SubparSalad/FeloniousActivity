# M6. Making change

**In one line:** customers pay in real bills, the jar holds real bills, and getting the change right at a door held open on the chain is a small, tense skill.

| | |
| --- | --- |
| **Fits** | Version 3, alongside #69 counting cash note by note and #179 a fake bill |
| **Builds on** | #258 the cash jar, #69 count and band cash, #179 counterfeit cash, #228 your ledger, the economy design's "cash is a physical object", the `FakeBillChance` column in `DT_Customers`, and 279 in the 500-idea list (a customer who tips when the bag weighs right) |
| **New here** | Bills by denomination, change from the jar, what to do when you have none, and round prices as something players discover |
| **Size** | About 1 week |

The similar-games research found that hands-on money handling sells: Cash Cleaner Simulator is a hit built on it. This is the smallest version of that pleasure, at the door, and it sets up laundering later.

## How it plays

Kai's eighth comes to $35. Through the gap in the chain he hands you two twenties. You need a five. The jar has twenties from Kai's last visit, Lenny's crumpled fives and ones from his envelope marked "plant money", and one ten. You pull out a five and hand it back. Kai's gone in eight seconds.

Next week the jar is all twenties, and Kai hands you two more. You have no five. You can:

- **Owe him.** "I got you next time." It goes in your notebook (#228). Forget it and he remembers (M7).
- **Top up the bag.** Add 0.4 g of crumbs instead of money (M1). It costs you product, and Kai likes it more than the five.
- **Round in his favor.** Give him the ten back instead of a five. It costs you $5, and he notices the good price.
- **Ask for exact change next time.** He'll try. Nadia always pays exact without being asked.

Each choice takes a moment of thought at an open door while the hallway listens, and that small pressure is the point.

After a few weeks, a lot of players will move their price so that bags come to round numbers. Nobody tells them to. That is how street prices really cluster, and the game lets players find it.

Then someone pays with a hundred. It's hard to break, it empties your small bills, and it's where fake bills hide. Holding it up to the light takes a few seconds, with the door open and someone standing in the hallway.

## The rules

**Bills.** Cash is a count of each denomination: $1, $5, $10, $20, $50, $100. The jar, each customer's wallet and the rent envelope all hold bills, not a number. The money still lives on the server, as version one requires.

**Prices round.** A bag's price is the price per gram times the weight, rounded to the nearest dollar (`PriceRoundingUSD`, which could be 5 on a harder setting).

**Wallets.** Each customer pays from a wallet drawn from their profile:

| Who | Usually pays with |
| --- | --- |
| Lenny | Fives and ones, in an envelope, sometimes short |
| Kai | Twenties, rarely exact |
| Nadia | Exact change, always |
| A stranger | Twenties, sometimes a hundred |

**Change.** You pick bills from the jar and hand them over. The server checks the sum. Giving too much is a gift and counts as `PriceBelowUsual` with that customer; giving too little is noticed by careful customers (Nadia always, Lenny usually, Kai rarely) and counts as `PriceAboveUsual`. Both trust events already exist.

**No change.** The four choices above, each with its own result: a debt line in the notebook, product, a trust event, or nothing.

**Fake bills.** `FakeBillChance` is the chance that one of a customer's bills is fake, and it's higher for big bills. Checking a bill takes a few seconds at the door. An unchecked fake turns up later in the jar or the rent envelope, and `Cash.Fake.Found` already exists as a story event.

**Small bills pile up.** Street money comes in twenties, so the jar gets bulky (M4: cash takes space). Banding what you're keeping into [bricks](../../Plugins/FeloniousSim/README.md#how-cash-bricks-work-in-short) helps with that, and a banded twenty can't make change until you open the brick. From stage 3, breaking twenties into larger bills costs a fee at the corner store, and a stack of small bills at the bank looks exactly like what it is, which is where the economy design's money signals start.

## How it connects

- **Economy:** sets up laundering. Denominations, bulk and where you swap bills all become signals later.
- **Regulars keep a diary (M7):** short change, a debt you forgot and a kind top-up all become memories.
- **The grapevine (M3):** a long transaction is a long visit, and Doreen counts long ones differently from short ones.
- **Story:** Lenny's envelope, Tobes's fake bill and Pruitt counting the rent envelope are already in the script.

## Data it needs

| Table | Columns | Meaning |
| --- | --- | --- |
| `DT_Wallets` (new) | `Profile`, `Ones`, `Fives`, `Tens`, `Twenties`, `Fifties`, `Hundreds`, `ExactChangeChance` | The usual mix of bills for each kind of customer |
| `DT_Customers` | `Wallet`, `NoticesShortChange` | Which wallet a customer uses, and how carefully they count |
| `DT_GameRules` | `PriceRoundingUSD`, `StartingBills` | Rounding, and the bills the run starts with ($60 as two twenties, a ten, a five and five ones, say) |

## Build it small

- **Server first.** Cash becomes six counts instead of one number. Every transfer (sale, change, rent, debt) moves counts, and a test checks the total in dollars never drifts.
- **Gray box.** Bills are flat colored cards in the jar, sorted by color. Picking change is clicking bills onto the chain-lock ledge.

## Done when

- The automated test runs 1,000 random sales with change and rent payments, and the total in dollars is exact at the end.
- In the editor, Kai's two twenties for a $35 eighth need a five from the jar. With no fives, the four choices appear, and each one's trust result shows up in the debug readout. In the two-player test, player 2 sees the same bills move.

## Risks

- **Tedious by the 50th sale.** Make it fast: one click per bill, a snap-to-exact if the jar can make it, and later a float pouch upgrade (M8) that gives change automatically. The tactile part should stay in the early game, where it's fun.
- **Arithmetic stress.** Some players don't enjoy mental math. An accessibility option shows the change due on the ledge.

**Content rules:** cash is game money only, and nothing here touches real money (rules 4 and 7).
