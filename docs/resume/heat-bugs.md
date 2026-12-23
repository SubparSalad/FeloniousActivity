# Resume: the open heat bugs

Status: paused on 23 December 2026 to free a job place. The two hallway bugs (noise sign, flyer) are fixed since; the four in HeatModel wait for the police rebalance.
Decisions: fix only the six known bugs, failing test first, one pull request, Opus read before merge. Heat is version two, so version one and the browser game must play the same.
Done: all six reproduced (72 probe cases). Version one's behavior is recorded (all 1256 tests passed at 1e85935). Both are in project files heat-bugs/heat-probes-and-baseline.tar.gz; unpack in /tmp, then run.sh <repo-dir>.
Split: HeatModel.* (level report, sag, highest level, heat off) / HallwayModel.* and Data/Hallway (noise sign, flyer). Helpers in separate worktrees were refused by permissions.
Level report: a passed knock cuts heat between hours, so "skip this hour's marks" isn't enough; a saved last level is likely needed.
Sag: far worse than reported at long fades (89% lost at 365 days); merging the two same-cause marks closest in time stayed within 0.007%.
Highest level: count the hour's leaks after fading, but still record a peak from a sale.
Noise: only the noise sign needs "louder than" (other signs sit exactly at 1). Heat off: refuse the inspection order and the power bill.
Flyer: same day as the notice, exactly two days from notice to inspection, for orders at any hour from 7 to 23.
Next: HeatModel fixes, then hallway fixes, then the probes, the baseline, Tools/test-sim.sh and Tools/check-repo.sh.
Risks: the save bugs work edits saving files and the police rebalance tunes nearby numbers, so take in main first. The browser game reads the hallway model.
