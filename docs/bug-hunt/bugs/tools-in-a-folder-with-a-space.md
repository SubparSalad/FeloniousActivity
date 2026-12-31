Two of the checks fail when the repository's folder, or one above it, has a space in its name. `Tools/stress-saves/run.sh` stops with "No rule to make target", because make splits the path at the space, and `Tools/test-tools.py` can't build the step counter in `Tools/speed`, because the linker does the same. Both pass from a folder without a space.

Found: 2026-12-31
Where: tools
