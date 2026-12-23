A tool test that was skipped was counted as passed. The font test is skipped when the font files haven't been downloaded, which is how GitHub runs the tool tests, so it could never fail there. Now the summary says how many tests were skipped, names each one with its reason, and says they checked nothing.

Found: 2026-12-23
Fixed: 2026-12-23
Where: tools
