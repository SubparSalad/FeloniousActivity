# Picking up: the room split into levels (build queue job 1)

- **Status (30 December):** done, reviewed and committed locally on `claude/studio-split`, not pushed (GitHub usage is being kept low).
- **Base:** `claude/maui-wowie`, which has harvest and trim in it.
- **Decided:** [seven levels and why](../to-review/studio-split.md); who changes which is in [How not to clash](../../CONTRIBUTING.md#the-3d-rooms-levels).
- **Done:** `Tools/build-studio-level.py` and `Tools/studio/`, the two-player test (`Tools/two-player-test.sh`), every actor compared before and after, tests inside Unreal on and passing.
- **Next:** nothing here. The thread that combines the finished work adds this branch.
- **Risks:** a branch that saves the old one-file `L_Studio` can't be merged with this one; rebuild its level with the new script instead.
