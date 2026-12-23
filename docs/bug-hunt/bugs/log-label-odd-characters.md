The C++ behind the browser prototype kept any characters it was sent as the label on a session log (the record of one sitting), though a label is meant to be letters and digits. Nobody playing would have met this, because the screens always send P1 and the page's JavaScript already removes other characters. Now the C++ keeps only letters and digits too, when it starts a new run.

Found: 2026-12-23
Fixed: 2026-12-23
Where: browser prototype
Link: https://github.com/SubparSalad/FeloniousActivity/pull/217
Commit: 8a9b8d22eef3
Title: A session log's label could hold any characters
Page: browser-runs

## What was broken

```diff
@@ Game.cpp @@
  void FGame::NewRun(std::uint64_t Seed, const std::string& Tester)
  {
      …
-     R.Tester = Tester;
```

`NewRun` sets up a fresh run. `Tester` is the label it is handed, something short such as F1 that stands for a play tester and is never a name. This line copied the text into the run exactly as it came. The only cleaning was in the JavaScript in front, so a command sent straight to the C++ skipped it.

## What fixed it

```diff
@@ Game.cpp @@
+ R.Tester.clear();
+ for (const char Letter : Tester)
+ {
+     if ((Letter >= '0' && Letter <= '9') || … (Letter >= 'a' && Letter <= 'z'))
+     {
+         R.Tester += Letter;
```

The label now starts empty. `for` goes through the text one character at a time. `&&` means "and" and `||` means "or", so only a digit, a capital or a small letter gets added. The rule now sits in the C++ itself, where every new run is made, so it holds whoever sends the command. An automated test sends a label with an equals sign and a quote in it and checks that only letters and digits are left.
