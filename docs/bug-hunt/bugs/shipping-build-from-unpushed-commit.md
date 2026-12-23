A shipping build could be packaged from a commit that was never pushed to GitHub, so nobody else could get the code the build was made from. Now `Tools/package-game.sh --shipping` stops and says to push first. Test builds can still be made from a commit that isn't pushed.

Found: 2026-12-23
Fixed: 2026-12-23
Where: tools
