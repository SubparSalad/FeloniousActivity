Lenny could thank you with "Pleasure as always. Same knock next time." for the very first bag you sold him. Now
that line waits until his second knock, and the first sale gets the thank-you that fits somebody new.

Found: 2026-12-23
Fixed: 2026-12-23
Where: game rules
Link: https://github.com/SubparSalad/FeloniousActivity/pull/296
Commit: 3ce1b050e21a
Title: Lenny said "as always" the first time he bought
Page: people-and-words

## What was broken

```diff
@@ DT_Barks.csv @@
- Lenny_Thanks_02,Lenny,Thanks,Door,Pleasure as always. Same knock next time.,1,,
```

This is a row of the dialogue table. The third column, `Thanks`, says when the line can be said: after any sale.
Nothing in it says that the line only fits somebody who has been here before, so the game could pick it on day one.

## What fixed it

```diff
@@ DT_Barks.csv @@
+ Lenny_Thanks_02,Lenny,Thanks_Again,Door,Pleasure as always. Same knock next time.,1,,
```

`Thanks_Again` is the same moment, but only from a customer's second visit on. The game already knew that ending:
it was added for ["For a loyal customer?"](loyal-customer-on-the-first-visit.md), which went wrong in the same way.
So this fix is one word in a table, and no code changed.
