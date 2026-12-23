Two debug calls could write a save that would not load again: a bag offered with a safety score that wasn't a number, and a clock moved to a minute no save can hold. Both are now refused.

Found: 2026-12-23
Fixed: 2026-12-23
Where: saves
Link: https://github.com/SubparSalad/FeloniousActivity/pull/209
