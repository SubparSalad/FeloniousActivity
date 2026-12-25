# Resume: show why a caller leaves (quality line R3)

**The browser game was closed on 24 December 2026:** its next steps below won't be done.

**Status (24 December 2026):** built and tested in the browser game; pull request 421 reviewed, 3 minor findings fixed.
**Decisions:** no new lines. Price refusals keep their lines and the caller waits for them. Shutting the door stays wordless (docs/to-review/caller-leaves.md).
**Done:** `web/callerscript.js` (`hear` step), `web/callerstage.js` (waits for the line), `build/caller.test.mjs`.
**Open:** R3 also names three refusals with no words at all (`web/words.js`); not part of this job.
**Next:** merge when the checks are green.
**Risks:** the flat stand-in person, shown only if pictures don't load, still goes after 0.65 s (`web/main.js`).
