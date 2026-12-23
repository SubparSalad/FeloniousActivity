If the list of changes since the last full save was damaged partway, the log said only the last change was lost, even when it was a hundred. One damaged bit in a save's version number could make the game refuse it as made by a newer version without trying the backup, and if the game had stopped while saving, a power cut at the next start could catch it writing over its newest copy. Now the log counts what was lost, the backup loads, and the newest copy is moved into place first.

Found: 2026-12-22
Fixed: 2026-12-22
Where: saves
Link: https://github.com/SubparSalad/FeloniousActivity/pull/162
Commit: c4361797ed0e
Title: A damaged save said one change was lost, even when it was a hundred
Page: saves-damaged

## What was broken

```diff
@@ SaveStore.cpp @@
  if (!ReadRecord(Cursor, Record))
  {
      Report.JournalBytesDropped = Cursor.Remaining();
  …
-     Report.Notes.push_back("The last change in the journal was cut off (" + …
-         + " bytes) and was dropped; everything before it was kept.");
  …
      break;
  }
```

The journal is the list of changes made since the last full save. This code reads it one change at a time, and `break` stops the reading at the first change it can't make sense of, so every change after that one is skipped too. The message was written for the everyday case, a last change left half written when the power went out. It said "the last change" even when a hundred had gone.

```diff
@@ SaveStore.cpp @@
  const EDecode Header = ReadHeader(Cursor, KindSnapshot);
- if (Header != EDecode::Ok)
  {
      return Header;
  }
- // Check the whole file before reading any of it.
  …
- if (Crc32(Data.data(), BodyEnd) != ChecksumCursor.U32())
```

The second mistake was one of order. `ReadHeader` reads the first few bytes of the save, including a version number for how the file is laid out. `!=` means "is not", so anything but a clean answer went straight back through `return`, "made by a newer game" included. The check for damage, the line with the `Crc32` checksum, came further down and never got a turn. One damaged bit (a single 0 or 1) in the version number could make a broken save look like a newer one.

## What fixed it

```diff
@@ SaveStore.cpp @@
+ const std::uint64_t Lost = CountLostChanges(Cursor, Record.Sequence, std::max(Sequence, LeftOut));
  …
+ if (LeftOut == 0 && Lost > 1)
  {
+     Report.Notes.push_back("The journal is damaged partway, so the last " + std::to_string(Lost) + " changes" + …
+         + " are lost; everything before them was kept.");
  }
```

Each change in the journal carries a number, so a new function, `CountLostChanges`, looks past the damaged part for whole changes and works out how many are gone. The message now says that number. When more than one change is lost, a copy of the damaged journal is also kept as `Run.fajournal.damaged`, to send with a bug report.

```diff
@@ SaveStore.cpp @@
+ if (!EndsInItsChecksum(Data))
  {
      return EDecode::Damaged;
  }
+ if (Header == EDecode::Newer)
  {
+     return Header;
  }
```

A checksum is a number worked out from every byte of a file, so it stops matching when a byte changes. `!` means "not": a file that doesn't match is damaged, whatever its version number says, and the backup is tried. Only a file that matches is believed when it claims to be newer. The same change also made the game try to put the newest copy in its place before it writes anything over it.
