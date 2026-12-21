# Saving your work

Every working version of the game gets saved to GitHub, so any mistake can be undone. This is the loop for each feature, done in GitHub Desktop. You can also ask Claude Code to do any step: *"commit this as a feature and push it."*

## The daily loop

1. **Start fresh.** In GitHub Desktop, click **Fetch origin** (or **Pull origin** if it shows). This matters most if you also work from a second PC.
2. **Pick one small feature** from the [roadmap](../roadmap.md), such as "a plant that grows in three stages". Describe it to Claude in plain words: what the player does and what should happen.
3. **Test it.** Press **Play** in Unreal. When it involves anything networked, also test with two players: next to Play, open the **⋮** menu, set **Number of Players** to 2 and **Net Mode** to **Play As Listen Server**.
4. **Save in Unreal.** **File → Save All** (Ctrl+Shift+S).
5. **Check the changes.** GitHub Desktop lists every changed file. It should only show files you expect. Nothing under `Saved/`, `Intermediate/` or `Binaries/` should ever appear.
6. **Commit.** Write a one-line summary that starts with its type, then click **Commit to main**:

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

7. **Push.** Click **Push origin**. Now it's safe on GitHub.

If the change is something a player would notice, add a line for it under **Unreleased** in [CHANGELOG.md](../../CHANGELOG.md) in the same commit.

## Habits that keep you out of trouble

- **One feature per commit.** Small commits are easy to undo. A week of work in one commit isn't.
- **Commit before every big change.** If the next step goes wrong, you can go straight back.
- **Push at the end of every session**, even when the work is half done. A dead hard drive then costs nothing.
- **Never commit passwords, keys or payment details.** The repository ignores common key files such as `.env`, but check anyway.

## Undoing mistakes

| Situation | What to do in GitHub Desktop |
| --- | --- |
| Changed files you haven't committed and want them back the way they were | Right-click the files in **Changes → Discard changes** |
| A commit broke something and isn't pushed yet | **History** tab, right-click the commit → **Undo commit** |
| A commit broke something and is already pushed | **History** tab, right-click the commit → **Revert changes in commit**. This adds a new commit that cancels it, which is safe |

Never use **force push**. If GitHub Desktop suggests it, stop and ask Claude.

## Trying something risky

Work done through the Unreal MCP plugin, or any experiment you might throw away, goes on its own branch.

1. **Branch → New branch**, and name it after the work, such as `mcp/plant-stages` or `try/new-lighting`.
2. Work and commit as usual. `main` stays untouched.
3. When it works, click **Preview Pull Request**, then **Create pull request**. On GitHub, read what changed and click **Merge pull request**. The pull request checklist reminds you what to check.
4. If it didn't work out, switch back to `main` and delete the branch. Nothing is lost on `main`.

## Making a build

When a build is ready to share (the first one will be 0.1.0, the one-room prototype):

1. Package the game from Unreal to a folder **outside** the repository, such as `C:\Dev\Builds`.
2. Run `Tools/draft-changelog.sh` (or ask Claude to) to draft the list of changes since the last build. In [CHANGELOG.md](../../CHANGELOG.md), rename **Unreleased** to the version and date, such as `## [0.1.0] - 2027-03-14`, and start a new empty **Unreleased** section above it.
3. Write the player-facing patch notes in [docs/patch-notes](../patch-notes/README.md).
4. Commit as `docs: release 0.1.0` and push.
5. On GitHub, open **Releases → Draft a new release**, create the tag `v0.1.0`, paste the patch notes, and publish.
