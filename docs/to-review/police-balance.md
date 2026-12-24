# To review: police balance after the warrant fix

All of this is built and switched off until stage 2. The empty arrest was your pick. The other numbers and rules were picked without you, and you can change any of them.

## The choices

| Choice | Picked | Why | The other way |
| --- | --- | --- | --- |
| An arrest with nothing to charge ([the street page's question](../design/street-deputy.md#decided-no-charge-no-arrest)) | **Decided by you, 23 December: no charge, no arrest** | Police hold off until they have something to charge, on the street, by warrant and at the door, so your case file is never emptied for free | You passed on arresting you but keeping the file, and on leaving it as it was |
| A search that finds nothing to charge | **Police may search again after 8 days, and only on what has turned up since** | A player who keeps product out of the house isn't raided on the same old sightings, but isn't immune either | Never search twice (hiding product then ends police interest), or reuse old sightings (a raid every 9 days in the test case) |
| How often police search | **0.6, 8 days and 8 days (the table below)** | Steady and casual players are searched in 19% and 24% of games, inside the 10 to 25% aimed for | A day more or less on either 8 lifts the casual player to 33 to 36% |
| No hire pays for itself on today's numbers | **Leave crew numbers alone here** | This job is the police only | Give crew pay a job of its own |

## The police numbers

| Number | Before | Now |
| --- | --- | --- |
| Warning signs: `WhisperChancePerDay` in `DT_CaseRules` | 0.4 | 0.6 |
| Wait after a refused warrant: `RetryWarrantDays` in `DT_CaseRules` | 3 days | 8 days |
| Search evidence stays fresh: `FreshDays` in `DT_CaseWarrants` | 7 days | 8 days |

In 480 simulated games for each kind of player:

| Player | Searched | First arrest, middle day | Money kept |
| --- | --- | --- | --- |
| Steady | 22% to 19% | 38 to 60 | $131,000 to $143,000 |
| Hustler | 29% to 22% | 30 to 41 | $50,000 to $79,000 |
| Casual | 28% to 24% | 37 to 68 | $49,000, as before |
| Careless | 54% to 95% | 18, as before | none either way |

Careful and grower players are never searched, before or after.

## Still short, or for later

- The hustler is searched in 22% of games; I aimed for 25 to 40%.
- A scale or phone the police took never fades, so that case never goes cold.
- A future player cop could get an arrest warrant signed on talk alone. The arrest itself would still let you go.
- More warning signs use up the whisper scenes faster.
- Police remember only the last four searches that found something for court, so an older one can't be fought there.
