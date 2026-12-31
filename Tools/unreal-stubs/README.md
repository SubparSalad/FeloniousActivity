# Stand-ins for Unreal's headers

`Tools/check-unreal.py` compiles the Felonious Sim plugin and the row structs in [Data/row-structs.md](../../Data/row-structs.md) without Unreal. A compiler needs to know what an `FString` or a `UDataTable` is, so this folder describes the small part of Unreal that our code uses.

**None of this is Unreal's code, and the game never builds against it.** The files are written by hand from Epic's public API pages. Only the check reads them.

```bash
python3 Tools/check-unreal.py              # everything, about 15 seconds
python3 Tools/check-unreal.py --rules      # only the header tool's rules, no compiler needed
python3 Tools/check-unreal.py --self-test  # plants 33 mistakes and makes sure each is caught
python3 Tools/check-unreal.py --with-self-test  # everything, then the self-test, without compiling the same code twice
```

GitHub runs all of it on every pull request. `Tools/check-repo.sh` runs the rules. To run everything on your PC, install the compiler once: `sudo pacman -S --needed clang libc++`.

## What a pass means

- The code follows the Unreal Header Tool's rules, as far as the script knows them.
- Every file compiles with Unreal's kind of compiler and most of its strictness: Clang 20, C++20, its standard library, warnings as errors.
- Every function that is called is written somewhere, and one module never calls a function another module keeps to itself. In the editor each module is a library of its own, so the tests can only use what the plugin marks `FELONIOUSSIM_API`.
- Every Unreal header, and every header of another module of ours, comes from a module that the code's own `Build.cs` lists.

## What it can't see

Only a build in Unreal itself shows these:

- **The real header tool.** The script knows its common rules, not all of them, and only a few of the thousands of names Unreal already uses.
- **Linking against the engine.** A call can match a stand-in and still not exist, or not be shared with plugins, in 5.9.
- **A mistake in a stand-in.** If one describes a call wrongly, code that is wrong in the same way passes.
- **Most of Unreal.** A header that isn't here stops the check, even if the code is right.
- **The game's own module calling the plugin.** Whether it uses something the plugin keeps to itself is only checked for code that is in this repository, and `Source/` isn't yet.
- **Whether it works.** Importing tables, sending changes to a second player, and writing save files are only described here, never run.

These calls weren't confirmed on any Epic page, so look at them first if the first build complains:

- the order of the arguments in `DOREPLIFETIME_WITH_PARAMS_FAST` and `MARK_PROPERTY_DIRTY_FROM_NAME`, and the path `Net/Core/PushModel/PushModel.h`;
- the C++ form of `AActor::HasAuthority`, `UObject::GetWorld` and `GetNameSafe`;
- every last argument our code leaves out, because Epic's pages never print default values;
- `NetMulticast` together with `Reliable`, which one Epic guide seems to rule out and its reference allows.

And these, which only the tests in `FeloniousSimTests` and the save's choice of folder use:

- `GIsAutomationTesting` in `CoreGlobals.h`. Epic's page for it is empty in 5.9; the 4.27 one and projects from 2026 have it. The plugin itself uses it, so if it's gone the build stops at that name in `SaveGameSubsystem.cpp`. Then let `GetSaveFolder` always return the run's own folder, and the save tests refuse to run until there's another way to tell;
- `AActor::HasActorBegunPlay` and `DispatchBeginPlay`, and whether CQTest's little world starts Begin Play by itself (the tests handle both);
- the forms of `AddError`, `AddInfo`, `AddExpectedError` and `TestTrue`, `TStrongObjectPtr`, `FString::Replace` and `FString::Equals`;
- `UWorld::GetMapName`, read on the 4.26 page, and that the name keeps its `L_Test_` while the level plays. The save uses it, in the editor only;
- `FActorTestSpawner`, `CreateTableFromCSVString`, `LoadObject` and `FindFilesRecursively`, which were read on the 5.8 pages;
- `AddDynamic`, which was read on a 5.6 page, and the function behind it, `__Internal_AddDynamic`, on the 5.8 one.

And these, which the voice player (`VoiceLineSubsystem`) uses:

- `operator/` between an `FString` and a `TCHAR` pointer. No Epic page showing it was found, only the one for `/=`;
- the path `Engine/TimerHandle.h`, read on the 5.3 and 4.27 pages (the newer page for `FTimerHandle` is empty);
- `USoundBase::Duration`, read on the 4.27 page;
- `FWaveModInfo`, `TEnumAsByte`, `UWorld::GetSubsystem` and `UWorldSubsystem::GetWorld`, read on the 5.8 pages;
- that `CoreGlobals.h` is where `LogTemp` comes from, which Epic's logging guide says without giving its declaration.

These, which the settings (`PlayerSettings`) use, were written down from a build that Unreal 5.9 accepted and not from Epic's pages: `USaveGame`, `UGameUserSettings`, `UGameViewportClient`, `EWindowMode`, the save functions of `UGameplayStatics`, `GetWorldFromContextObject`, `FIntPoint`, `FVector2D`, `NSLOCTEXT`, `TestEqual`, `AddExpectedMessage` and `FTSTicker`.

## When the check says a header or a name is missing

1. Look the call up in [Epic's API reference](https://dev.epicgames.com/documentation/en-us/unreal-engine/API) for 5.9. Don't write it from memory.
2. Add it to the file here with the same path as Unreal's, exactly as Epic declares it. Leave the body out. Only functions that take a lambda need one.
3. A new file needs a line `// Module: Engine` with the module Epic's page names. The check uses it to compare with the `Build.cs`.
4. If Epic's page can't confirm it, add it to the list above.

When a real build turns up a mistake that this check let through, fix the stand-in or the rule, and add the mistake to `PLANTED` in the script so it can't slip past again.
