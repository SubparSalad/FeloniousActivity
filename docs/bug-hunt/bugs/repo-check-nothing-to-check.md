Started from a folder outside the repository, or in a copy without its `.git` folder, the repository check (`Tools/check-repo.sh`) said "No commits yet, nothing to check" and passed without checking anything. Now it checks the repository it sits in, whichever folder it's started from, and when Git can't read that repository it says nothing was checked and fails.

Found: 2026-12-23
Fixed: 2026-12-23
Where: tools
