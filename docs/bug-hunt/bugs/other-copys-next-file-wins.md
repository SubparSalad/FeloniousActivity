If the half-finished file of another copy of the same run (`Run.fasave.next`, which only exists for a moment while the game saves) lands in the save folder, the game takes it for its own newest save, even beside a good save with a list of later changes that belongs to it. You would go back to the other copy's moment. The log says so, the list of changes is kept, and the save that was there becomes the backup. A sync program would have to catch the other PC in the middle of a save. [What the fix needs](../../proposals/save-plan.md#the-open-bug-another-copys-half-finished-file) is in the save plan.

Found: 2026-12-23
Where: saves
