<div align="center">

<picture>
  <source media="(max-width: 700px)" srcset="docs/pictures/banner-narrow.webp">
  <img src="docs/pictures/banner.webp" width="100%" alt="A hand behind a window blind spreads two slats apart, and a wary eye looks out of the dark. Police lights shine red on one side and blue on the other, and in the eye">
</picture>

# Felonious Activity

**Suspected of everything. Convicted of nothing.**

A crime empire sim that starts with one room, one plant and rent due on Sunday.

**Home** · [Project status](docs/status.md) · [Roadmap](docs/roadmap.md) · [Patch notes](docs/patch-notes/README.md) · [Bug hunt](docs/bug-hunt/README.md) · [All docs](docs/README.md)

</div>

> [!NOTE]
> **In development, with nothing public to play yet.** Today it's a private browser version of the first week. The 3D game for PC, in Unreal Engine 5, comes after it. Follow along in the [patch notes](docs/patch-notes/README.md).

## The game

You move into a run-down studio apartment with a cheap lamp and a cash jar that won't cover the rent.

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

Every sale makes money. In the full game, as planned, everything you do will also leave something behind: a smell in the hallway, a neighbor who noticed, a power bill that climbs. The police will never see a meter. They'll have a file, and it will fill up with what people saw, smelled and heard.

## Where it stands

<!-- The numbers from here to the next marker are made by python3 Tools/status.py. Don't change them by hand. -->

**The browser version is 50% of the way** through its plan as a phone game: 3 of 6 steps are built.

| Stage | Groundwork | In 3D |
| --- | ---: | ---: |
| **One room:** grow, bag, sell and make rent, with friends able to join | 94% | 0% |
| **Heat:** neighbors, a patrol car, a warrant, a raid and bail | 84% | 0% |
| **The deputy test:** one hour on the other side of the door | 75% | 0% |
| **A neighborhood:** a front business, a car and a rival crew | 80% | 0% |
| **Demo and Early Access:** a store page, a free demo and playtests | 71% | 0% |
| **After launch:** invented products, a crew, prison, servers and player cops | 58% | 0% |

Groundwork is what a stage needs before it can be built in 3D: designs, numbers, tested rules, words and art. A script counts what is in this repository, about once a week.

<!-- End of the numbers made by python3 Tools/status.py. -->

<img src="docs/pictures/label-playable.svg" alt="Playable" align="absmiddle"> **The first week, in a phone browser:** one plant, three regulars, haggling and rent. It's private: the developer tests it, and there is no public link. [How it works](Tools/prototype/README.md)

<img src="docs/pictures/label-tested.svg" alt="Tested" align="absmiddle"> **Rules for later, written and tested, then switched off until their turn:** the police case, arrest and court, a rival crew, strains, plant problems and a laundromat that washes money. [How they work](Plugins/FeloniousSim/README.md)

<img src="docs/pictures/label-planned.svg" alt="Planned" align="absmiddle"> **The 3D game.** Nothing runs in Unreal yet. The room is measured, and placeholder models, sounds and build guides are waiting for it.

[Project status](docs/status.md) goes through it part by part.

## What comes next

<img src="docs/pictures/label-now.svg" alt="Now" align="absmiddle"> **One room, in the browser:** the first week, made to play like a phone game.

<img src="docs/pictures/label-next.svg" alt="Next" align="absmiddle"> **A deeper grow, still in the browser:** buds that customers judge and pay for, then drying, curing, feeding, and light and dark.

<img src="docs/pictures/label-later.svg" alt="Later" align="absmiddle"> **The 3D game,** stage by stage, in the order of the table above.

The [roadmap](docs/roadmap.md) has the order, says when each stage counts as done, and goes on past launch.

## Look around

| If you want to | Go to |
| --- | --- |
| See what's new | [Patch notes](docs/patch-notes/README.md) |
| See which bugs were found, and which are still open | [Bug hunt](docs/bug-hunt/README.md) |
| Read the broken code next to the fix, in plain words | [How each bug was fixed](docs/bug-hunt/fixes/README.md) |
| Read how the game is designed | [All docs](docs/README.md), starting with the [one-room demo](docs/one-room-demo.md) |
| Know what the game will never do | [Content rules](docs/content-rules.md) |
| Read the code behind it | [The simulation](Plugins/FeloniousSim/README.md) in C++, and [every number](Data/README.md) as a table |
| Report a bug or share an idea | [Open an issue](https://github.com/SubparSalad/FeloniousActivity/issues/new/choose) |

## Build and test

The rules of the game are plain C++ that runs without a game engine, so testing them takes only Git and a C++ compiler on a Linux PC:

```bash
# Test the simulation's rules
bash Tools/test-sim.sh

# Build the browser version
bash Tools/build-prototype.sh

# Check the repository
bash Tools/check-repo.sh
```

Building the browser version also needs Emscripten. [Tools](Tools/README.md) lists every command, and [Contributing](CONTRIBUTING.md) says how a change gets in.

<details>
<summary><b>What's in each folder</b></summary>

```text
FeloniousActivity/
├── Data/       Numbers, words
├── Plugins/    Simulation code
├── SourceArt/  Art and sound
├── Tools/      Game and scripts
├── docs/       Plans and guides
└── .github/    Checks and forms
```

Big files, such as models, sounds and pictures, are stored with [Git LFS](https://git-lfs.com).

</details>

## Who makes it

One developer designs, directs and tests it. The code is written with Claude, an AI, which also drafts the dialogue and these pages.

Copyright © 2026 SubparSalad. All rights reserved. The code is public to read, but it isn't open source: no part of the game may be copied or reused without written permission. Fonts and sounds made by others keep their own licenses. See the [license](LICENSE).
