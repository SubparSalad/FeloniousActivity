GitHub's check of the browser game could print that every test passed and then sit there until it was cancelled
after 15 minutes. Node 24, the program that runs those tests, can hang while it closes. The tests now run
without the part of Node that causes it, and a script that doesn't end within five minutes is stopped and named.

Found: 2026-12-23
Fixed: 2026-12-23
Where: tools
Link: https://github.com/SubparSalad/FeloniousActivity/pull/314
Commit: 6dce735937e6
Title: The browser game's check could hang after everything passed
Page: checks-and-scripts

## What was broken

```diff
@@ test-prototype.sh @@
- "$NODE" "$Test" "$WEB" || FAILED=$((FAILED + 1))
```

This starts one test in Node and waits for it to end, for as long as that takes. The test did end: its last
line tells Node to close. While closing, Node waits for its helper threads. One helper can be waiting for
memory that only the main thread could free, and the main thread is waiting for that helper, so both wait
forever. It's [a known fault in Node](https://github.com/nodejs/node/issues/64274), and it's rare: over 280
runs of these tests here never hit it. A setting made for testing Node did bring on the same standstill.

## What fixed it

```diff
@@ test-prototype.sh @@
+   run_node "$Test" "$WEB" || FAILED=$((FAILED + 1))
@@ run-node.sh @@
+   timeout --foreground --kill-after=5 "$Limit" "$NODE" --no-maglev --no-concurrent-sparkplug "$@" || Answer=$?
```

The helpers that ask for memory are two compilers, called Maglev and Sparkplug, that make long-running
JavaScript faster. The two words that start with `--no-` leave them out, and the tests come out the same
without them. `timeout` is the second safety net: it stops a script after five minutes, and a script that
was stopped counts as failed, never as passed.
