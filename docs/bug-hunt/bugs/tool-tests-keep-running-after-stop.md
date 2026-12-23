Killing the tool tests (`python3 Tools/test-tools.py`), for example by closing their terminal, left their helper programs running and using the processor. Now each helper stops by itself a moment after the runner is gone.

Found: 2026-12-23
Fixed: 2026-12-23
Where: tools
