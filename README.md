<div align="center">

<img src="docs/pictures/banner.svg" width="100%" alt="Two fingers part a window blind and an eye looks out, with red light on one side and blue on the other">

# Felonious Activity

**Suspected of everything. Convicted of nothing.**

A crime empire sim that starts with one room, one plant and rent due on Sunday.

**Home** · [Project status](docs/status.md) · [Roadmap](docs/roadmap.md) · [Patch notes](docs/patch-notes/README.md) · [Bug hunt](docs/bug-hunt/README.md) · [All docs](docs/README.md)

</div>

> [!NOTE]
> **In development, with nothing public to play yet.** What runs today is a browser version of the first week, which the developer tests on a phone. The 3D game in Unreal Engine 5 comes after it.

## The game

You move into a run-down studio apartment with a cheap lamp and a cash jar that won't cover the rent. You grow one plant in the closet, weigh and bag it by hand, answer the texts and sell at the door.

Every sale makes money. In the full game, every sale also leaves something behind: a smell in the hallway, a neighbor who noticed, a power bill that climbs. The police never see a meter. They have a file, and it fills up with what people saw, smelled and heard.

<p align="center">
  <picture>
    <source media="(max-width: 700px)" srcset="docs/pictures/browser-game-narrow.png">
    <img src="docs/pictures/browser-game.png" width="100%" alt="Four screens of the browser version: a flowering plant under a lamp in the closet, a text from Lenny with an order, buds on a scale that reads exactly 7.0 grams, and Lenny haggling through the door chain">
  </picture>
  <br>
  <em>The browser version, December 2026</em>
</p>

1. **Grow.** Water, light and patience. You read the plant by looking at it.
2. **Answer.** A regular texts an order and a time. Say yes and you have to have it.
3. **Weigh.** Bag it to the tenth of a gram. Customers notice a light bag.
4. **Sell.** They haggle through the door chain, the cash goes in the jar, and the rent comes out on Sunday.

## What works today

| Where&nbsp;it&nbsp;stands | What it is |
| --- | --- |
| ![Playable](docs/pictures/label-playable.svg) | **The first week, in a phone browser:** one plant, three regulars, haggling and rent. It's private while it's being tested. [How it works](Tools/prototype/README.md) |
| ![Tested](docs/pictures/label-tested.svg) | **Rules for later, written and tested, then switched off until their turn:** the police case, arrest and court, rival crews, strains, plant problems and a laundromat that washes money. [How they work](Plugins/FeloniousSim/README.md) |
| ![Planned](docs/pictures/label-planned.svg) | **The 3D game.** Nothing runs in Unreal yet. The room is measured, and placeholder models, sounds and build guides are waiting for it. |

[Project status](docs/status.md) goes through it part by part.

## Where it's going

| &nbsp;&nbsp;&nbsp;When&nbsp;&nbsp;&nbsp; | What it brings |
| --- | --- |
| ![Now](docs/pictures/label-now.svg) | **One room, in the browser:** the first week, made to play like a phone game. |
| ![Next](docs/pictures/label-next.svg) | **A deeper grow, still in the browser:** drying, curing, feeding, and light and dark. |
| ![Later](docs/pictures/label-later.svg) | **The same room in 3D,** built in Unreal Engine 5. |
| ![Later](docs/pictures/label-later.svg) | **Heat:** neighbors, a patrol car, a warrant, a raid, and a week out on bail. |
| ![Later](docs/pictures/label-later.svg) | **A neighborhood:** a front business, a car, a rival crew and co-op for up to four. Then Early Access. |
| ![Later](docs/pictures/label-later.svg) | **After launch:** invented products, a crew of your own, prison, community servers and player cops. |

The [roadmap](docs/roadmap.md) has the order and says when each step counts as done.

## Look around

| If you want to | Go to |
| --- | --- |
| See what's new | [Patch notes](docs/patch-notes/README.md) |
| See what broke and how it was fixed | [Bug hunt](docs/bug-hunt/README.md) |
| Read how the game is designed | [All docs](docs/README.md), starting with the [one-room demo](docs/one-room-demo.md) |
| Know what the game will never do | [Content rules](docs/content-rules.md) |
| Read the code behind it | [The simulation](Plugins/FeloniousSim/README.md) in C++, and [every number](Data/README.md) as a table |
| Report a bug or share an idea | [Open an issue](https://github.com/SubparSalad/FeloniousActivity/issues/new/choose) |

## Working on it

The rules of the game are plain C++ that runs without a game engine, so they can be tested on any Linux PC with a compiler:

```bash
bash Tools/test-sim.sh           # test the simulation
bash Tools/build-prototype.sh    # build the browser version (needs Emscripten)
bash Tools/check-repo.sh         # check files, tables and links before a push
```

[Tools](Tools/README.md) lists every command, and [Contributing](CONTRIBUTING.md) says how a change gets in.

<details>
<summary><b>What's in each folder</b></summary>

```text
FeloniousActivity/
├── Data/             Every number and line of dialogue, as tables
├── Plugins/          The simulation in C++, and its tests
├── SourceArt/        Models, sounds and fonts, with their licenses
├── Tools/            The browser version, and the scripts that check, test and draw
├── docs/             Plans, designs, guides, patch notes and the bug hunt
└── .github/          Issue forms, the pull request checklist and automatic checks
```

Big files, such as models, sounds and pictures, are stored with [Git LFS](https://git-lfs.com).

</details>

## Who makes it

One developer designs, directs and tests it. The code is written with Claude, an AI, which also drafts the dialogue and these pages.

Copyright © 2026 SubparSalad. All rights reserved. The code is public to read, but it isn't open source: no part of the game may be copied or reused without permission. See the [license](LICENSE).
