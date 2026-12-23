The dialogue check (`Tools/story.py`) passes a line about a plant problem that doesn't exist, such as a made-up `Trouble_` line, when the line is on the wrong channel for its kind, so it never plays and nobody is told. The check caught this before it was changed to read the real list of plant problems. Tried on a copy with a made-up line, before and after that change. Read from the code, a wrong speaker gets through the same way.

Found: 2026-12-23
Where: tools
