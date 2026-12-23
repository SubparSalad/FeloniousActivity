On a copy of the project where the sound files were never downloaded, the browser game builds without a word
of warning, and then plays only its made-up tones instead of the recordings. Git LFS leaves a small text
file in place of each sound, and the build copies those. The published page has the real sounds. To see it:
clone with LFS downloads switched off and run the build script. Until it's fixed, run "git lfs pull" first.

Found: 2026-12-23
Where: tools
