The bed in the browser prototype warned you about a customer who was still on the way, but said nothing about one already at your door. You could go to bed, shut the door on them and lose the sale without any warning. Now the bed warns about whoever is at the door first, then about the next one on the way.

Found: 2026-12-22
Fixed: 2026-12-22
Where: browser prototype
Link: https://github.com/SubparSalad/FeloniousActivity/pull/153
Commit: e7c96633f15d
Title: The bed didn't warn you about somebody at your door
Page: browser-runs

## What was broken

```diff
@@ bed.js @@
  const { coming, prompt } = view.mattress;
  …
- warning: coming ? `… is coming at ${core.clockText(coming.visitMinute)}` : null,
```

This is where the bed gets the words of its warning. `coming` is the next order you said yes to that has yet to arrive. `a ? b : c` reads as "if a, then b, otherwise c", and `null` here means no warning. Once a customer reached the door they no longer counted as coming, and nothing here ever looked at the door.

## What fixed it

```diff
@@ bed.js @@
+ const { knocking, caller } = view.door;
  …
+ const warning = caller ? `${nameOf(caller.customer)} is still at the door`
+   : knocking ? 'Somebody is at the door'
+     : coming ? `${nameOf(coming.customer)} is coming at ${core.clockText(coming.visitMinute)}` : null;
```

Now the bed looks at the door first. `caller` is who you can see with the door open, so the warning can name them. `knocking` means somebody is behind a shut door, so it can only say "Somebody". When there is nobody at the door, it talks about who is coming, as before.
