The check of the browser game's start could not time a page whose title is up before its pictures have arrived.
To see that Chrome really slowed the network down, the check compares what has arrived with what a slow
connection can carry in the time the title took. But it added up everything that had arrived by a quiet second
after the title, and held that against the time to the title alone. A page that showed its title at once and
then fetched 80 KB was refused with "The slow network didn't take hold", and the check failed. The game's own
page fetches next to nothing right after its title, so it never hit this. Had a job moved 190 KB of pictures
to just after the title, every pull request would have failed for no reason anybody could see.

Found: 2026-12-24
Fixed: 2026-12-24
Where: tools
Link: https://github.com/SubparSalad/FeloniousActivity/pull/380
Commit: ec96ea95c4e5
Title: The size check refused a page that showed its title before its pictures arrived
Page: checks-and-scripts

## What was broken

```diff
@@ budget.mjs @@
!       if (method === 'Network.loadingFinished') received += params.encodedDataLength;
        if (method === 'Runtime.bindingCalled' && params.name === 'titleIsUp') {
          done({ titleAt: Number(params.payload) });
        }
-     const result = { ms: titleAt - started, files, elsewhere, received, wrong };
      if (result.ms < (result.received / DOWN_BYTES_PER_S) * 1000 * 0.9) throw new Error(`The slow network didn't take hold: …`);
```

`received` is a running total: every time a file has fully arrived, its size is added. `ms` is how long the title
took. The last line is the sanity test: if more arrived than a slow connection can carry in `ms`, the slowing
down can't have worked, and the time is thrown away. The trouble is when the two numbers were read. `ms` stops
at the title. `received` kept growing for the quiet second the check waits afterwards, so it also held files
that arrived after the title, which have nothing to do with how long the title took.

## What fixed it

```diff
@@ budget.mjs @@
+   let byTheTitle = 0; // and how many of them when the title came up
        if (method === 'Runtime.bindingCalled' && params.name === 'titleIsUp') {
+         byTheTitle = received;
          done({ titleAt: Number(params.payload) });
        }
+     const result = { ms: titleAt - started, files, elsewhere, received: byTheTitle, wrong };
```

`byTheTitle` is a second note that copies the running total at the moment the page says its title is up. The
sanity test now compares two numbers taken at the same moment: the bytes that had arrived by the title, and
the time to the title. What arrives afterwards is still counted as part of the start's size, as before. It just
no longer counts against the time. A test builds exactly such a page, a title at once and 80 KB after it, and
fails if the two notes are ever mixed up again.
