On a device whose storage was full to the last character, the browser prototype offered no Continue, though the run was still on the device. Now a full device is still read, and the run is there to go on with.

Found: 2026-12-23
Fixed: 2026-12-23
Where: browser prototype
Link: https://github.com/SubparSalad/FeloniousActivity/pull/231
Commit: edec5f57c5fc
Title: A full device hid the run it was still holding
Page: browser-runs

## What was broken

```diff
@@ core.js @@
  try {
    real = globalThis.localStorage;
    real.setItem(`${KEY}try`, '1');
    real.removeItem(`${KEY}try`);
  } catch (error) {
-   real = null;
  }
```

When the page opens, it tests the browser's storage by writing a tiny value and taking it out again. `try` runs lines that might fail, and `catch` says what to do if they do. `real = null` means "there is no storage here". A full device refuses the test write but can still be read. The page took "no room to write" for "no storage at all", so it never looked for your run.

## What fixed it

```diff
@@ core.js @@
+ const isFull = (error) => error?.name === 'QuotaExceededError' || …
  …
+   if (!isFull(error)) real = null; // a full device still holds what it held, and can be read
```

`isFull` looks at the name of the error to see whether it means there is no room left. Browsers use one of two names for that. Now only some other failure makes the page give up on storage, so a full device is read like any other and Continue is there. An automated test fills a pretend device to the last character and checks that the run is still offered.
