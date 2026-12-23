# Save fixture: file layout 2

A save in the second file layout, written as hex text so it stays readable in Git. In this layout the journal starts with the mark of the snapshot it goes on from, so another copy's journal is never put on top of it. What the sections hold is the same as in [`SaveVersion1`](../SaveVersion1/README.md). The test *a save in the second file layout loads whole* checks that it loads with its exact values, and that the game still writes this layout to the byte for as long as it is the newest.

**Never edit or regenerate these files.** They stand for every player's save made with layout 2. When the file layout changes again, add a new folder beside this one (such as `SaveVersion3`) and keep this one loading. See [Saving.md](../../../Saving.md).

What it holds: run info (`VersionOne` rules, build `fixture-2`), the clock at 9:05 on day 4, pot `Pot1` with a flowering Short Notice under the starter lamp at 90 cm, tray `Tray1` with a harvested batch, an empty tray `Tray2`, and a journal of three changes: the clock moves an hour; the lamp goes down to 70 cm and the clock moves another hour, as one action; and `Tray2` is deleted.
