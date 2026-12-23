# To review: police balance after the warrant fix

Nothing is built yet. The job is paused and picks up from here, so nothing waits on you. You've decided the empty arrest. Every other pick is an assumption you can reverse.

The numbers come from main as it was before 23 December's later merges, which changed the case tables. They get measured again before anything is applied.

## The choices

| Choice | Picked | Why | The other way |
| --- | --- | --- | --- |
| An arrest with nothing to charge ([the street page's question](../street-deputy.md#open-question-for-the-director)) | **Decided by you, 23 December: no charge, no arrest** | Police hold off until they have something to charge, on the street, by warrant and at the door, so your case file is never emptied for free | You passed on arresting you but keeping the file, and on leaving it as it is |
| Casual players are searched in 30% of games, and I aimed for 25% or less | **Accept 30%** | It keeps the hustler searched in 28% of games, inside their 25% or more | Keep evidence fresh 7 days, not 8: searched 24% casual, 20% hustler, 17% steady |
| No hire pays for itself on today's numbers | **Leave crew numbers alone here.** Publish the replayed table, and give crew pay a job of its own | This job is the police only | Retune crew wages and output in this job |
| Four tests fail with the new numbers | **Lengthen two day loops to follow the table, and try a 10-day wait before touching the other two tests** | One of them holds a design promise, that a careless seller is searched within 20 days. At 14 days one run slips to day 26 | Keep the 3-day wait: with only the new warning signs, a steady player's first arrest comes on day 53, not 64 |

## The police numbers picked so far

| Number | Now | Picked |
| --- | --- | --- |
| Warning signs: `WhisperChancePerDay` in `DT_CaseRules` | 0.4 | 0.6 |
| Wait after a refused warrant: `RetryWarrantDays` in `DT_CaseRules` | 3 days | 14 days, or 10 if the test above needs it |
| Search evidence stays fresh: `FreshDays` in `DT_CaseWarrants` | 7 days | 8 days |

In 160 simulated games each, a steady player's first arrest moves from day 38 to day 64 and their laundromat from day 72 to 65. A hustler keeps $72,000 instead of $43,000. How often steady, casual and hustling sellers are searched barely changes, but careless ones are searched in 95% of games instead of 79%.

The empty-arrest decision is a rule change, not a balance number, so it would be its own small change. Today `CaseSim::Arrest` (`CaseModel.cpp`, around line 1779) holds you on the strength of the case alone, with no charge needed.
