# Resume: the open heat bugs

Status (24 December 2026): done. All six are fixed, each with a test that failed before and a bug page that explains it.
Fixed: the two in the hallway rules (the knock at exactly the noise limit, the flyer before the notice) in pull request 323, and the four in `HeatModel` (the sag, the highest level, heat switched off, the hour's report) after it.
Decisions: the hour's report compares with the level the last report gave, which the save now holds (heat's field 9). A full list merges the two marks of a cause that are closest in time.
Checked: with today's tables every heat number, roll and response is the same as before, in every version (random play, 173,000 hours for each). A second reader found no bug.
Old saves: one from before the new field works its first report out from the heat, as it used to.
Open questions, next actions: none. Heat's own component is demo version 2.
