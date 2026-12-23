`Tools/package-game.sh` ends in "HOME: unbound variable" where the home folder setting (HOME) isn't set, even with UE_ROOT pointing at Unreal, unless BUILDS_DIR is set too. It doesn't say which setting it needs. Tried on a copy of the project with stand-ins for Unreal and the project file. It can't be met until the Unreal project is in the repository, in stage 1.

Found: 2026-12-23
Where: tools
