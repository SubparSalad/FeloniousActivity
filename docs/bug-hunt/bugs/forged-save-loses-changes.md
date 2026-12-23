A save file edited by hand to claim the very highest change number loaded like any other, and then everything you did afterwards could be gone at the next start, without a word. Somebody passing a save around could do that to whoever opened it. Now the game has its own limit, far below that highest number. A file that claims more is refused as damaged, and with a file exactly at the limit the game stops saving and marks the save as damaged, so your changes aren't lost in silence.

Found: 2026-12-23
Fixed: 2026-12-23
Where: saves
Link: https://github.com/SubparSalad/FeloniousActivity/pull/224
Commit: 05ba144c3495, b39104cbfed3
Title: A save edited by hand could lose everything you did after loading it
Page: saves-damaged

## What was broken

```diff
@@ SaveStore.cpp @@
! const std::uint64_t LastSequence = Body.U64();
  …
  ++Sequence;
  return AppendRecord(EncodeJournalRecord(Sequence, Effective));
  …
  if (Record.Sequence <= Sequence)
  {
      continue; // already in the snapshot
  }
```

Every change the game saves gets a number one higher than the last, so loading can tell which changes the full save already holds. The first line read the full save's number from the file and took it as true, whatever it said. `++` adds one, and adding one to the biggest number the counter can hold, about 18 billion billion, wraps round to 0. So the next changes got numbers far below the file's, and `continue` skipped them at the next start as already included.

## What fixed it

```diff
@@ SaveStore.h @@
+ inline constexpr std::uint64_t HighestSequence = std::uint64_t(1) << 62;
```

```diff
@@ SaveStore.cpp @@
+ if (LastSequence > HighestSequence)
+ {
+     return EDecode::Damaged; // not a number the game ever wrote
+ }
```

`<< 62` doubles the number 1 sixty-two times, which puts `HighestSequence` at a quarter of the biggest number. That is still far more changes than any game will ever make. A file that claims more was made by hand, so it now counts as damaged: the backup is tried, and with no good copy the file is left as it is and nothing loads.

```diff
@@ SaveStore.cpp @@
+ if (Sequence >= HighestSequence)
+ {
+     bCanWrite = false;
+     WhyNoWriting = ESaveProblem::Damaged;
+     return false;
+ }
```

A second commit closed the gap at the limit itself. A file that claims exactly the limit may still load, but the next change would get a number the next start refuses. So the game now stops saving first and marks the save as damaged.
