# Picking up: the phone (build queue job 6)

- **Status (31 December UTC):** built, tested and played in Unreal. Unreal is free again.
- **Branch:** `claude/phone`, with `claude/combined` (clock and carrying) merged in. Not pushed.
- **Passes:** 1931 sim tests, 33 Unreal tests, the phone, studio and carry play tests, the two-player test with its phone part, `check-unreal.py`, `check-repo.sh`.
- **Next:** hand the branch to "Grow the plant in the closet" and tell the coordinator.
- **Unverified:** the buzz's sound, mouse clicks and Tab on the screen, a real keyboard in a window, a packaged build.
- **Bugs left open:** the three bug files named `phone-shows-the-old-time-of-a-moved-first-visit`, `unread-text-never-buzzes-after-loading` and `second-new-run-keeps-the-old-texts`.
- **Choices:** [to review](../to-review/phone.md).
- **Merge care:** `Tools/unreal-stubs` took the clock branch's `GameStateBase.h` and `GetGameState`; `EconomyComponent.cpp`'s Publish gained one line the clock branch also works near.
