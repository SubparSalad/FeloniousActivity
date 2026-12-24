The browser game's build now ends by counting every file that was never downloaded, where it counted only the
sounds. A page built before `git lfs pull` has a few lines of text in place of each font, and quietly writes in
whatever font the phone has; pictures and music are missing the same way. It is one small script,
`Tools/prototype/build/never-downloaded.py`, with tests, and it still only warns, because GitHub's checks build
without these files on purpose. [The fonts](../../Tools/prototype/README.md#the-fonts).
