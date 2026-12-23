A save file that was there but couldn't be opened for a moment (a virus scan or a cloud-sync program had it, or the disk gave an error) was treated as a missing one. The game started an empty run and wrote it over the real one, or quietly fell back to the older backup and dropped the newest changes. Now it shows a message, changes nothing, and the run is there on the next start.

Found: 2026-12-22
Fixed: 2026-12-22
Where: saves
Link: https://github.com/SubparSalad/FeloniousActivity/pull/76
Commit: 7fe2c8a94c00
Title: A save that couldn't be opened was treated as no save
Page: saves-lost

## What was broken

```diff
@@ SaveStore.cpp @@
      for (const std::string& Name : Candidates)
      {
          FBytes Data;
          if (!Storage.Read(Name, Data))
          {
!             continue;
          }
```

The game looks for the save in a few files, one after another. `Read` says no both when a file isn't there and when it is there but won't open. The `!` means "not", so the `if` asks whether the read failed. `continue` then skips to the next file, so a locked file counted as a missing one. The file of newest changes was read the same way. With nothing left to load, the game took it for a first start. With the main file locked and the backup fine, it loaded the older backup.

## What fixed it

```diff
@@ SaveStore.cpp @@
+     if (Storage.Exists(Name))
+     {
+         if (Name == BackupName())
+         {
+             bBackupUnreadable = true;
+         }
+         else if (Unreadable.empty())
+         {
+             Unreadable = Name;
+         }
+     }

+ if (!Unreadable.empty())
+ {
+     Refuse(Unreadable);
+     return Report;
+ }
```

`Exists` only asks whether there is a file by that name, so "won't open" can now be told apart from "not there". The name of such a file is kept in `Unreadable` (the backup gets a note of its own), and `!Unreadable.empty()` means "a name is in there". Then `Refuse` sets the message to show, and `return` leaves before anything is written. A locked backup beside a good main file is let through, because the backup is always the older of the two.
