# Naming and folders

A game picks up thousands of files. These conventions keep them findable, and they're the ones most Unreal teams use, so bought assets, tutorials and Claude all speak the same language.

## Where things go

```text
Content/
├── FeloniousActivity/        Everything made for this game
│   ├── Core/                 Game mode, player controller, game state, save game, input
│   ├── Characters/
│   │   ├── Player/
│   │   └── Visitors/         Whoever comes to the door, their pets and what they carry
│   ├── Growing/              Plants, pots, soil, lights, watering
│   ├── Products/             Scale, bags, labels, packaging
│   ├── Economy/              Money, prices, orders, the daily summary
│   ├── Heat/                 Smell, noise, neighbors, police
│   ├── Interaction/          Picking up, pulling open, inspecting
│   ├── Environment/
│   │   ├── Studio/           The first apartment: walls, props, lighting
│   │   ├── Hallway/          What you can see of the hallway from inside
│   │   ├── Street/           What you can see from the window
│   │   ├── Papers/           Letters, notes, cards and envelopes
│   │   └── Gifts/            What people bring you
│   ├── Data/                 Data assets and data tables: strains, prices, rules
│   ├── UI/                   Phone, menus, HUD
│   ├── Audio/
│   └── Maps/                 Levels
└── (bought packs)            Fab and other packs stay in the folder they install to
```

- **Group by game system, then by type.** Everything for growing lives under `Growing/`, whether it's a mesh, a material or a Blueprint. Add subfolders like `Growing/Meshes/` only when a folder gets crowded.
- **Never edit a bought pack in place.** Copy the asset into `Content/FeloniousActivity/` first, then change the copy. Updating or removing the pack then can't break the game.
- **Move and rename inside Unreal, never in the file manager or a terminal.** Unreal leaves redirectors so references don't break. After moving things, right-click the folder → **Fix Up Redirectors**.
- **Gray boxes are fine.** Prototype stand-ins get the same names and folders as final assets, so swapping art in later is one replace.

## Asset names

`Prefix_Name_Variant`, in PascalCase, with no spaces or special characters. Linux file names are case-sensitive, so `BP_Plant` and `Bp_plant` are two different files: always match the case exactly. For example: `SM_GrowLamp_GC75`, `BP_Plant`, `T_Leaf_Healthy_D`.

| Prefix | Asset type | Example |
| --- | --- | --- |
| `BP_` | Blueprint | `BP_Plant`, `BP_FrontDoor` |
| `WBP_` | Widget Blueprint (UI) | `WBP_Phone`, `WBP_DaySummary` |
| `ABP_` | Animation Blueprint | `ABP_Player` |
| `GA_` / `GE_` | Gameplay Ability / Gameplay Effect | `GA_Harvest`, `GE_PlantStress` |
| `SM_` | Static mesh | `SM_Pot_Fabric11L` |
| `SK_` | Skeletal mesh | `SK_Player` |
| `AM_` / `AS_` | Animation montage / sequence | `AM_WeighBag` |
| `Curve_` | Curve: a [motion](../animation/README.md) a Timeline plays | `Curve_Phone_Buzz` |
| `M_` / `MI_` | Material / material instance | `M_PlantLeaf`, `MI_PlantLeaf` |
| `T_` | Texture, with a suffix for its kind: `_D` color, `_N` normal, `_ORM` packed masks. Interface pictures have no suffix: `T_Icon_` for icons, `T_Key_` for keys and buttons | `T_Leaf_N`, `T_Icon_Check` |
| `Font_` | Font, named for its job rather than its maker. `_World` on the end for the copy that Text Render uses | `Font_Interface`, `Font_Handwritten_World` |
| `NS_` | Niagara particle system | `NS_LampDust` |
| `DA_` / `DT_` | Data asset / data table | `DA_Strain_Starter`, `DT_Customers` |
| `IA_` / `IMC_` | Input action / input mapping context | `IA_Interact`, `IMC_Room` |
| `E_` / `F_` | Enum / struct | `E_GrowthStage`, `F_PlantState` |
| `ST_` / `STT_` | StateTree / StateTree task, from demo version 2 | `ST_Visitor`, `STT_ShowSign` |
| `MS_` / `SW_` | MetaSound / sound wave | `MS_Snip`, `SW_Snip_01` |
| `L_` | Level (map) | `L_Studio` |
| `L_Test_` | A level made for a test. It never touches your save | `L_Test_Pot` |

## C++ code

Claude follows Epic's [coding standard](https://dev.epicgames.com/documentation/en-us/unreal-engine/epic-cplusplus-coding-standard-for-unreal-engine): class prefixes `A` for actors, `U` for objects and components, `F` for structs, `E` for enums and `I` for interfaces, with tabs for indentation. `#include` paths must match the file's case exactly, since Linux treats `Plant.h` and `plant.h` as different files. Game code lives under `Source/FeloniousActivity/`, grouped by the same systems as `Content/`. Simulation models (the plant first) live in the `FeloniousSim` plugin under `Plugins/FeloniousSim/`, in plain C++ that tests can run without Unreal; see its [README](../../Plugins/FeloniousSim/README.md). The CSV sources of the data tables live in `Data/`, grouped the same way.
