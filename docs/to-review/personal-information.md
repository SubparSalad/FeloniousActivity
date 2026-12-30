# Keeping personal information off GitHub: choices to review

The rule is in [CONTRIBUTING.md](../../CONTRIBUTING.md#keep-personal-information-out). These are the picks made while applying it.

| Choice | Picked, and why | The other option |
| --- | --- | --- |
| Links to private design and try-out pages | **Taken out of the files.** They open for nobody else, but they're private links. The list is kept outside the repository | Put them back: one click from a page to its design doc |
| Session links and the "Requested by" line that Claude adds to commits and pull requests | **Left off from now on** | Keep them: they open only for the owner, and lead from a change to the chat that made it |
| The computer's specs and Linux distribution in `CLAUDE.md` and the guides | **Kept.** The build scripts and guides depend on them, and they don't say who anybody is | Move them out of the repository, and lose most of the point of the Linux guides |
| Older commits, pull request text and large files | **Left as they are.** History can't be cleaned without rewriting it, and GitHub keeps pull requests' old commits even then | A new repository that starts from today's files, with the old one made private |
| `docs/status.md`, which still has the old links | **Left for the Tuesday run**, which writes the page again | Remake it sooner |
