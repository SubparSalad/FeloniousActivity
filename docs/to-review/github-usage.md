# To review: using less of GitHub

The job: run fewer and shorter checks without dropping a test. These picks were made without asking, and each is easy to change.

| Choice | Picked | Why | The other way |
| --- | --- | --- | --- |
| The browser game's check when the simulation changes | **Once a day on main**, not on each pull request | It is one of the two slowest checks and ran for 4 changes in 5, for a game that is closed. A break is found within a day, after the merge | Run it on every simulation change again (put `Plugins/FeloniousSim/**` and `Data/**` back on its list) |
| Checks on main after a merge | **Still run**, but only the checks the merge touches, and waiting runs are replaced by the newest | Main doesn't require branches to be up to date, and twice two clean merges broke tests together | Only the nightly run checks main. It saves about a sixth more, and a broken main goes unseen for up to a day |
| The nightly run | **09:17 UTC**, skipped when nothing was merged | It covers the browser game and anything a list of files missed | Weekly, on bug day |
| Running your own GitHub runner on your PC | **No** | On a public repository a stranger's pull request could run code on your PC | A private repository first, then a runner |
