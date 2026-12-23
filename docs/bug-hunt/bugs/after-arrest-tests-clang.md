With Clang, one of the two compilers GitHub uses to turn the code into a program, the rules test script stopped before it ran a single test. A counter in the after-arrest tests was added to and never read, and Clang refused that. Now the counter is gone and the tests build with both.

Found: 2026-12-22
Fixed: 2026-12-22
Where: tools
Link: https://github.com/SubparSalad/FeloniousActivity/pull/170
Commit: 37676c32be27
Title: The after-arrest tests would not build with Clang
Page: checks-and-scripts

## What was broken

```diff
@@ CustodyModelTests.cpp @@
  int Convictions = 0;
- int Strikes = 0;
  FMinute Last = 0;
  for (const FEvent& Event : Run.Events)
  {
  …
-   Strikes += Event.Type == EEventType::Strike ? 1 : 0;
  }
```

This test plays 5,000 random players through being arrested and checks that each one comes out the other end properly. `int Strikes = 0;` starts a counter, a whole number, and `+=` adds to it. Nothing ever looked at the total. The tests are built with `-Werror`, which turns every warning into a failure, and Clang warns about a counter that is never read. GCC, the other compiler, let it through.

## What fixed it

```diff
@@ CustodyModelTests.cpp @@
  int Convictions = 0;
  FMinute Last = 0;
  for (const FEvent& Event : Run.Events)
```

Both counter lines are gone. The test checks exactly what it checked before, and now both compilers can build it.
