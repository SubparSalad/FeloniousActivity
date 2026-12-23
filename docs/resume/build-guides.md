# Where the build guides stopped

Thread "Write Unreal hookup walkthroughs", paused on 23 December 2026 so the demo's jobs run first.

- **Merged:** the version one weeks (PR 37), the stage 2 weeks (179), the second reading's fixes (186), and the signs, the morning search and two-hour appointments (188).
- **Pushed to `claude/project-thread-vwkaje`, no pull request yet:** weeks 50 to 52 now build from the drawn arrest screens. `Tools/check-repo.sh` passed.
- **What the arrest screens changed in weeks 48 to 52:**
  - Week 50 starts by looking at the pictures instead of asking Claude to draw them, and each prompt names its picture.
  - The case file is a normal screen, opened with E on `BP_CaseFile`. The page lying on the table is gone, and so is "Widget component" in Unreal words. Nobody needs to draw a page in the world.
  - The prompts ask for new rows in `DT_ScreenText` (weights, weak spots, why a way out is closed, the odds, the rulings), two columns in `DT_CustodyRules` for where Medium and Heavy begin, and a bail line for each tie to the town. The server never sends the case's strength.
  - Week 50 builds three ways out. Pay all of it and Take it today wait for the full version.
- **Next:** delete this file and its row in `docs/README.md`, run `python3 Tools/status.py`, open a pull request, and merge it when the checks pass.
- **Still open:** week 45 waits for the design of the deputy on foot. What happens when the player isn't home at six (week 46) is the director's to decide.
- **Untried, from memory:** Final Color (LDR) in RGB as the photo's capture source in week 49. No step in these weeks has been tried in the editor.
