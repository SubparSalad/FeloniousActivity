After an arrest, a regular who had already left you for a rival crew could be scared off all over again, with a goodbye text and less trust in you, and they threw off the count of regulars you lose. Now only the people who still text you are counted. Arrests belong to a later version, which can't be played yet.

Found: 2026-12-22
Fixed: 2026-12-22
Where: game rules
Link: https://github.com/SubparSalad/FeloniousActivity/pull/178
Commit: 7dccc774c452
Title: An arrest scared off a regular who had already left you
Page: police

## What was broken

```diff
@@ CaughtKeeps.cpp @@
  if (Regular.WellDay > Today)
  {
      ++Waiting;
  }
- else
  {
      Texting.push_back(Index);
  }
```

This goes through your regulars when you're arrested. `Waiting` counts the ones who were scared off before and aren't back yet (`++` means add one), and `push_back` puts everybody else on the `Texting` list. The arrest then scares off part of that list, the least trusting first. `else` means "in every other case", so a regular who had gone over to a rival crew went on the list too, although they weren't texting you at all.

## What fixed it

```diff
@@ CaughtKeeps.cpp @@
  if (Regular.WellDay > Today)
  {
      ++Waiting;
  }
+ else if (!Regular.bElsewhere) // whoever buys from a rival crew has already gone
  {
      Texting.push_back(Index);
  }
```

`bElsewhere` is true while a regular buys from somebody else, and `!` means "not". Somebody who left for a rival crew now stays off the list, so they keep their trust, send no goodbye and aren't counted. A new test hands two regulars to the crew and checks that nothing about them changes.
