A character description and two notes said Wren, Nadia's friend, mostly comes after 10 p.m., which the
neighbors notice, but the game never picks a knock later than 9 p.m. Now they say Wren knocks between 6 and
9 p.m., like the other regulars. Wren arrives in a later version.

Found: 2026-12-23
Fixed: 2026-12-23
Where: game rules
Link: https://github.com/SubparSalad/FeloniousActivity/pull/247
Commit: 21e7d72fbd73
Title: Wren was said to knock later than the game ever lets her
Page: people-and-words

## What was broken

```diff
@@ DT_Characters.csv @@
- Referral,…Works late, so most visits come after 10 p.m., which the neighbors notice.…
@@ DT_Customers.csv @@
- Referral,…Works late, so most visits come after 10 p.m., which neighbors notice."
```

These rows describe one customer, and they promised late knocks that no code makes. The code that picks a knock
time chooses a whole hour from 6 p.m. up to an hour before night starts at 10 p.m., so 9 p.m. is the latest.

## What fixed it

```diff
@@ DT_Characters.csv @@
+ Referral,…Works late, but knocks between 6 and 9 p.m., like the other regulars.…
@@ DT_Customers.csv @@
+ Referral,…Works late, but knocks between 6 and 9 p.m., like the other regulars."
```

The words changed and the knock times stayed as they were. In this round of fixes, when a text and the numbers
disagreed and both could be right, the text was the one to change.
