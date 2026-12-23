# To review: police balance after the warrant fix

Nothing is built yet. The job is paused and picks up from here, so nothing waits on you. Every pick is an assumption you can reverse.

The numbers come from main as it was before 23 December's later merges, which changed the case tables. They get measured again before anything is applied.

## The open choices

| Choice | Picked (assumption) | Why | The other way |
| --- | --- | --- | --- |
| An arrest with nothing to charge ([the street page's question](../street-deputy.md#open-question-for-the-director)) | **No charge, no arrest, everywhere**, so the detective's warrant and the door knock as well as the street | Getting caught should always cost something. Today this arrest empties the file for free. Keeping the file but still arresting could arrest you again and again for the same evidence | Allow it, as today: you're arrested, the file empties, and the arrest still counts |
| Casual players are searched in 30% of games, and I aimed for 25% or less | **Accept 30%** | It keeps the hustler searched in 28% of games, inside their 25% or more | Keep evidence fresh 7 days, not 8: searched 24% casual, 20% hustler, 17% steady |
| No hire pays for itself on today's numbers | **Leave crew numbers alone here.** Publish the replayed table, and give crew pay a job of its own | This job is the police only | Retune crew wages and output in this job |
| Four tests fail with the new numbers | **Lengthen two day loops to follow the table, and try a 10-day wait before touching the other two tests** | One of them holds a design promise, that a careless seller is searched within 20 days. At 14 days one run slips to day 26 | Keep the 3-day wait: a steady player's first arrest then comes around day 53, not 64 |

## The police numbers picked so far

| Number | Now | Picked |
| --- | --- | --- |
| Warning signs: `WhisperChancePerDay` in `DT_CaseRules` | 0.4 | 0.6 |
| Wait after a refused warrant: `RetryWarrantDays` in `DT_CaseRules` | 3 days | 14 days, or 10 if the test above needs it |
| Search evidence stays fresh: `FreshDays` in `DT_CaseWarrants` | 7 days | 8 days |

In 160 simulated games each, a steady player's first arrest moves from day 38 to day 64 and their laundromat from day 72 to 65. A hustler keeps $72,000 instead of $43,000. How often sellers are searched barely changes.

The pick for the empty arrest is a rule change, not a balance number (booking is in `CustodyModel.cpp`, around line 1068), so it would be its own small change.
