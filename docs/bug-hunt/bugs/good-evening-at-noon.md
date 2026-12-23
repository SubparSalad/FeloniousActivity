Lenny's texts say "Good day". They used to say "Good evening" at any hour, one in the afternoon included.

Found: 2026-12-23
Fixed: 2026-12-23
Where: browser prototype
Link: https://github.com/SubparSalad/FeloniousActivity/pull/291
Commit: 11c134ec2c37
Title: Lenny wished you a good evening at noon
Page: browser-runs

## What was broken

```diff
@@ DT_Barks.csv @@
- Lenny_Order_01,Lenny,Order,Text,"Good evening. {Amount} of the {ProductName} please, …
```

This is a row of the table with everything anybody says. The words in curly brackets are filled in when the text is sent: how much, of what, and for when. "Good evening" isn't in brackets, so it is sent as it stands. Customers write from morning to night, and the game picks a line without looking at the clock.

## What fixed it

```diff
@@ DT_Barks.csv @@
+ Lenny_Order_01,Lenny,Order,Text,"Good day. {Amount} of the {ProductName} please, …
```

"Good day" is true at any hour, and it still sounds like Lenny. A line that may be used at any time can't name one.
