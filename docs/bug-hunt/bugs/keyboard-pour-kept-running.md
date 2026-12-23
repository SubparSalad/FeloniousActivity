A pour started with a key kept running after you moved on from the pot with Tab. Now it stops when the keyboard leaves the pot.

Found: 2026-12-23
Fixed: 2026-12-23
Where: browser prototype
Link: https://github.com/SubparSalad/FeloniousActivity/pull/217
Commit: 703beca8dd77
Title: A pour started with a key kept going after you left the pot
Page: browser-controls

## What was broken

```diff
@@ room.js @@
! if (thing.mode === 'hold' || thing.mode === 'pour') pressToggle(thing);
```

With a finger you normally pour by holding, and lifting the finger stops the water. With a key, `pressToggle` works like a light switch: one press starts the pour and the next press on the pot stops it. Tab moves the keyboard on to the next thing in the room, and nothing told the pour that you had gone. The can kept pouring behind your back.

## What fixed it

```diff
@@ room.js @@
+ // A pour switched on with a key ends when the keyboard moves on from the pot.
+ host.addEventListener('focusout', (event) => {
+   const found = state.running && findThing(event.target);
+   if (found && found.thing.id === state.running.thing.id) stopRunning();
+ });
```

`focusout` is the browser saying that the keyboard has left something. If a pour is running and the thing the keyboard left is the one doing the pouring, `stopRunning` ends it. `&&` means "and": the thing is only looked up while a pour is running, and the `if` needs both its sides to be true.
