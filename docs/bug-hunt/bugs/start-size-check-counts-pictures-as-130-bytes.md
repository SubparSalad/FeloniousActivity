GitHub's check of the browser game's start counts every picture kept in Git LFS as about 130 bytes. The checks fetch
the repository without its LFS files, so a picture there is a few lines of text that say where the real one is, and
`Tools/prototype/build/budget.mjs` weighs that text. The title's small picture is such a file, and the start asks for it:
it weighs 4.4 KB on a player's phone and 0.1 KB in the check. So the check can say the start is within its 450 KB
when the real page is over. Measured on a PC after `git lfs pull` the number is right.

Found: 2026-12-24
Where: tools
Link: https://github.com/SubparSalad/FeloniousActivity/pull/351
