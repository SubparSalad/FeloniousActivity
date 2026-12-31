# Choices: the one push to GitHub

| Choice | Picked | Why | The other way |
| --- | --- | --- | --- |
| What goes up | One new commit on top of `main` holding the combined copy's files | A privacy scan of the unpushed history found local time zones and two short quotes in old versions of a note. One commit leaves all of that behind, rewrites no branch anybody is working on, and uploads less | Rewrite every unpushed commit and push the full history |
| The open pull requests it covers | Close them by hand once the combined one is in | Their commits aren't in the one commit, so GitHub won't mark them merged | Merge them one by one first, which needs far more checks |

To make the commit when GitHub is back, after `python3 Tools/check-all.py --all` and a scan of the files:

```sh
TZ=UTC git branch -f claude/one-push "$(TZ=UTC git commit-tree 'claude/combined^{tree}' -p origin/main -m 'feature: the room, from seed to cash in the jar')"
```
