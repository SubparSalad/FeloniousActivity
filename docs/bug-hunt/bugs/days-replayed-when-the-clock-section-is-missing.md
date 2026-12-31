On the PC, the money side can still play every day since at once, with every order missed, when the save has no
readable clock section: its orders or bills are damaged and the clock is missing, or `StartNewRun` is called again
after the save is deleted mid-level. `StartNewRun` (`EconomyComponent.cpp`) should also take the live clock's minute
and the saved money's minute. Nothing in the game does the second yet. Read from the code, not seen on screen.

Found: 2026-12-31
Where: game rules
