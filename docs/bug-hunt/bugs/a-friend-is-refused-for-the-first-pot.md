A friend's window decided what to refuse by looking at the first pot only, even when the command named another. It now looks at the pot the command names.

Found: 2026-12-24
Fixed: 2026-12-24
Where: browser prototype
Link: https://github.com/SubparSalad/FeloniousActivity/pull/464
Commit: 78c0b9c2ca9b
Title: A friend's second pot got the first pot's answer
Page: browser-runs

## What was broken

```diff
@@ friends/member.js @@
- return !line.endsWith(' end') && CAN.has(verb) ? view.can?.[verb] : '';
```

`view.can` holds why each thing can't be done right now, such as "the pot already has soil". It is about the first pot. A command like `soil Pot2` was checked against it, so a full first pot refused soil for an empty second one.

## What fixed it

```diff
@@ friends/member.js @@
+ const one = /^Pot\d$/.test(words.at(-1)) ? view.pots?.find((pot) => pot.key === words.pop()) : null;
+ return words.at(-1) !== 'end' && CAN.has(verb) ? one?.can[verb] ?? view.can?.[verb] : '';
```

The first line looks at the last word of the command. `/^Pot\d$/` is a pattern meaning "Pot followed by one digit", and if it matches, `one` becomes that pot. The second line then asks that pot first; `??` means "if there is no answer there, use the next one".
