A warning that should come only once in a run, such as the inspection notice, could have come a second time after loading, if Unreal gave a heat level's name back with other capitals. Heat belongs to demo version 2, so nobody has met this in a game. Now the name is found again whatever its capitals.

Found: 2026-12-22
Fixed: 2026-12-22
Where: saves
Link: https://github.com/SubparSalad/FeloniousActivity/pull/143
Commit: ac83a3bd8c2d
Title: A once-only warning could come again after loading
Page: saves-lost

## What was broken

```diff
@@ HeatSaveSections.cpp @@
  int LevelIndexOf(const std::vector<std::string>& LevelNames, const std::string& Name)
  {
      const int Count = UsableLevels(LevelNames);
      for (int Index = 0; Index < Count; ++Index)
      {
-         if (LevelNames[static_cast<std::size_t>(Index)] == Name)
```

The save writes down, by name, which heat levels have already given their once-only warning, such as `Talked`. On loading, `LevelIndexOf` looks for each saved name in the game's list of levels. `==` compares text letter by letter, so to it `Talked` and `talked` are different. Unreal ignores capitals in names, and a packaged game (the finished build players get) may hand one back spelled differently. Then the level wasn't found, the game forgot the warning had happened, and it could come again.

## What fixed it

```diff
@@ HeatSaveSections.cpp @@
+         if (SameRowName(LevelNames[static_cast<std::size_t>(Index)], Name))
```

`SameRowName` compares two names as if every capital were a small letter, which is how Unreal sees them. Other parts of the save, such as the one for regulars, already used it. The heat part had been left with `==`.
