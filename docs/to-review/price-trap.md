# To review: the $12-a-gram trap

Asking $12 a gram, one dollar over the best price, lost the second rent in every test week. Lenny, the biggest
buyer, pays at most $11 and left at every knock. The pick is in the game; nothing waits on this.

| Choice | Picked | Why | The other way |
| --- | --- | --- | --- |
| What happens when you ask more than a regular's most? | **They name their usual price,** once: take it or lose the sale. A bag that shows short still comes off it | No single price loses the rent now, and asking high earns less than asking $11, so it isn't a trick | Raise the regulars' limits in `DT_Customers`. It only moves the cliff to $13 or $14 |
| How high can you ask before they just leave? | **Double their most** (about $22 a gram for Lenny) | A $12 to $20 ask is a mistake to learn from. Past double is plainly silly | `NamesPriceUpToShare` in `DT_HaggleRules`: 0 is the old way, 0.5 is half over, 5 is nearly never |
| What do they offer? | **Nine tenths of their usual price,** in whole dollars, so asking high costs you something | Their full usual made a silly price the safe way to get it, with no push for a discount | `NamedPriceShare` in `DT_HaggleRules`. 0.95 is gentler; 1 is their full usual |
| The first private version (VersionOne) | **Left as it was** | Its prices don't follow the bud, only old saves play it, and the PC long game uses the same switch | Turn the rule on there too, which changes its balance pages |

Measured with `bash Tools/cut-sweep.sh --rows ships careful+price=12 …`, 100 runs each, over two weeks. "Money" is
what the sales brought in; "rent" is how many runs paid the second rent.

| Asks, a gram | Careful: money before → after | Rent before → after | Casual: money before → after | Rent before → after |
| --- | --- | --- | --- | --- |
| $10 (the phone's own) | $661 → $661 | 100% → 100% | $445 → $445 | 100% → 100% |
| $11 (the best) | $699 → $699 | 100% → 100% | $469 → $469 | 100% → 100% |
| $12 | $234 → $617 | 0% → 100% | $81 → $421 | 0% → 100% |
| $16 | $0 → $578 | 0% → 100% | $0 → $390 | 0% → 100% |
| $30 | $0 → $94 | 0% → 0% | $0 → $36 | 0% → 0% |

$30 is more than double what anyone pays, so they still leave. The careless player pays the second rent in 57 runs
of 100 at $10, which hasn't changed, and still in none at $12: they're on the edge already, and the lower price
they're offered is enough to tip them. Their first rent at $12 is paid in 96 runs of 100.
