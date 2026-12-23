Ctrl-C while the balance sweep, the long game or the session replay was still building stopped the script and left its compilers running, which then printed errors into the terminal. Now the compilers stop with the script, and they are started one for each processor core at a time instead of all at once.

Found: 2026-12-23
Fixed: 2026-12-23
Where: tools
