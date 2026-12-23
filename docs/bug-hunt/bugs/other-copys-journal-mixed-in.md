If one file of another copy of the same run landed in the save folder on its own (copied by hand, or by a sync program that moves one file at a time) and that file was the list of latest changes, the game could put the other copy's changes on top of this one's: cash from one moment, bags from another. It only happened when the other copy's change numbers happened to follow on from this one's. Now the list of changes says which save file it goes on from, and beside any other save file it is left out. If it held newer changes than the save, the game's log says so and a copy of the list is kept. A save from before this fix still loads, latest changes included.

Found: 2026-12-23
Fixed: 2026-12-23
Where: saves
Link: https://github.com/SubparSalad/FeloniousActivity/pull/224
Commit: 95f0e8528c4c
Title: Changes from another copy of the save could be mixed into yours
Page: saves-damaged

## What was broken

```diff
@@ SaveStore.cpp @@
-     if (bMissing || Record.Sequence != Sequence + 1)
      {
  …
          continue;
      }
      Sequence = Record.Sequence;
      ++Report.JournalRecordsApplied;
```

A save is two files: a snapshot with everything in it, and a journal, which is the list of changes made since. Every change has a number, `Record.Sequence`. This code skips a change (`continue` goes on to the next one) unless its number is exactly one higher than the last: `!=` means "is not". So it took "the numbers follow on" to mean "this journal belongs to this snapshot". But another copy of the run counts its changes in the same way. If its journal landed beside this snapshot, and its numbers happened to follow on, its changes went on top of the wrong save.

## What fixed it

```diff
@@ SaveStore.cpp @@
+     const FBytes Header = EncodeJournalHeader(SnapshotMark(Snapshot));
```

The game empties the journal each time it writes a new snapshot. Now it also writes a mark at the start: a number worked out from everything that is in the snapshot. Two different snapshots don't share one, short of a chance of one in four billion.

```diff
@@ SaveStore.cpp @@
+     return Said == Mark ? EJournalOf::ThisSnapshot : EJournalOf::AnotherSnapshot;
  …
+     if (bMissing || JournalOf == EJournalOf::AnotherSnapshot)
      {
  …
          continue;
      }
```

When it loads, the game works out the mark of the snapshot it just read and compares it with what the journal said. `==` asks "are these the same?", and the two answers after the `?` are for yes and for no. The changes of a journal that belongs to another snapshot are all skipped, whatever their numbers are.
