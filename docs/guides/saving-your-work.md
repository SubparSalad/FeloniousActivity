# Saving your work

Every working version of the game gets saved to GitHub, so any mistake can be undone. This is the loop for each feature, using the **Source Control** panel in VS Code (Ctrl+Shift+G). You can also ask Claude Code to do any step: *"commit this as a feature and push it."*

## The daily loop

1. **Start fresh.** In VS Code's Source Control panel, open the **⋯** menu and choose **Pull**. This matters most if you also work from a second computer.
2. **Pick one small feature** from the [roadmap](../roadmap.md), such as "a plant that grows in three stages". Describe it to Claude in plain words: what the player does and what should happen.
3. **Test it.** Press **Play** in Unreal. When it involves anything networked, also test with two players: next to Play, open the **⋮** menu, set **Number of Players** to 2 and **Net Mode** to **Play As Listen Server**.
4. **Save in Unreal.** **File → Save All** (Ctrl+Shift+S).
5. **Check the changes.** The Source Control panel lists every changed file. It should only show files you expect. Nothing under `Saved/`, `Intermediate/` or `Binaries/` should ever appear.
6. **Commit.** Type a one-line message that starts with its type, then click **Commit** (choose **Always** if it asks about staging all changes):

   | Type | Use it for |
   | --- | --- |
   | `feature:` | Something new the player can do or see |
   | `fix:` | Something broken that now works |
   | `balance:` | Numbers: prices, timings, growth rates |
   | `art:` | Models, materials, lighting, sound, animation |
   | `performance:` | Faster or lighter, nothing else changes |
   | `docs:` | Docs, guides and patch notes |
   | `tools:` | Repo setup, scripts and editor tools |

   Example: `feature: plant grows through three stages`

7. **Push.** Click **Sync Changes**. Now it's safe on GitHub.

If the change is something a player would notice, add a line for it under **Unreleased** in [CHANGELOG.md](../../CHANGELOG.md) in the same commit.

The same loop in a terminal, if you prefer:

```fish
git pull
bash Tools/check-repo.sh
git add -A
git commit -m "feature: plant grows through three stages"
git push
```

## Habits that keep you out of trouble

- **One feature per commit.** Small commits are easy to undo. A week of work in one commit isn't.
- **Commit before every big change.** If the next step goes wrong, you can go straight back.
- **Push at the end of every session**, even when the work is half done. A dead drive then costs nothing.
- **Never commit passwords, keys or payment details.** The repository ignores common key files such as `.env`, and GitHub blocks pushes that contain known secret formats, but check anyway.

## Undoing mistakes

| Situation | What to do |
| --- | --- |
| Changed files you haven't committed and want them back the way they were | In Source Control, right-click the files → **Discard Changes** |
| A commit broke something and isn't pushed yet | Source Control **⋯** menu → **Commit → Undo Last Commit** |
| A commit broke something and is already pushed | Ask Claude: *"revert the commit that did X"*. It adds a new commit that cancels the bad one, which is safe. In a terminal: `git revert <commit id>` |

Never force push. If anything suggests it, stop and ask Claude.

## Trying something risky

Work done through the Unreal MCP plugin, or any experiment you might throw away, goes on its own branch.

1. Click the branch name (`main`) at the bottom left of VS Code → **Create new branch…**, and name it after the work, such as `mcp/plant-stages` or `try/new-lighting`.
2. Work and commit as usual, then click **Publish Branch**. `main` stays untouched.
3. When it works, open the repository on GitHub, click **Compare & pull request**, then **Create pull request**. Read what changed, and click **Merge pull request**. The pull request checklist reminds you what to check.
4. If it didn't work out, click the branch name and switch back to `main`. Nothing is lost on `main`.

## Making a build

When a build is ready to share (the first one will be 0.1.0, the one-room prototype):

1. In Unreal, use **Platforms → Linux → Package Project** and save the build to a folder **outside** the repository, such as `~/Dev/Builds`.
2. Run `bash Tools/draft-changelog.sh` (or ask Claude to) to draft the list of changes since the last build. In [CHANGELOG.md](../../CHANGELOG.md), rename **Unreleased** to the version and date, such as `## [0.1.0] - 2027-03-14`, and start a new empty **Unreleased** section above it.
3. Write the player-facing patch notes in [docs/patch-notes](../patch-notes/README.md).
4. Commit as `docs: release 0.1.0` and push.
5. On GitHub, open **Releases → Draft a new release**, create the tag `v0.1.0`, paste the patch notes, and publish.
