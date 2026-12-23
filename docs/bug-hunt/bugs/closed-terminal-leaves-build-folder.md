Closing the terminal while the balance sweep or the long game was playing could leave its build folder behind
in `/tmp`: the script removed the folder at once, while the part still playing was tidying up inside it. The
scripts now wait for that part to finish before removing the folder. It also made GitHub's repo check fail now
and then.

Found: 2026-12-23
Fixed: 2026-12-23
Where: tools
