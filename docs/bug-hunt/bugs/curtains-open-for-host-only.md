The guide asked for the curtains' open-or-drawn state to reach every player, but for nothing that redraws them there, so opening the curtains would have changed them in the host's window only. The guide now asks for both. Not tried in Unreal.

Found: 2026-12-23
Fixed: 2026-12-23
Where: guides
Link: https://github.com/SubparSalad/FeloniousActivity/pull/235
Commit: 73decbb9a059
Title: A friend would not have seen the curtains open
Page: guides-and-art

## What was broken

```diff
@@ weeks-27-29.md @@
- 8. **Curtains are a choice, not a switch.** … Ask Claude for a replicated, saved `bDrawn` that starts drawn. When it's off, swap both meshes to `SM_Curtain_Open`.
```

This step makes curtains a player can draw or open. `bDrawn` is a yes or no note of whether they are drawn. **Replicated** means the host's computer sends that note on to every other player's computer. But a note arriving changes nothing you can see. The step asked for nothing that swaps the curtain models when the note arrives, so a friend would still have seen drawn curtains after somebody opened them.

## What fixed it

```diff
@@ weeks-27-29.md @@
+ 8. **Curtains are a choice, not a switch.** … Ask Claude for a saved RepNotify `bDrawn` that starts drawn and that only the server changes. Its OnRep swaps both meshes on every PC, the host's too: `SM_Curtain_Open` when it's off. …
```

A **RepNotify** note comes with a function, a named set of steps, that runs on a computer when a new value reaches it. Here it is called **OnRep**. With the swap inside that function, every player's curtains change. The words "the host's too" matter: written in C++, the function does not run on the host's computer unless the code calls it there.
