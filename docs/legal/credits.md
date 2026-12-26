# Credits for other people's work

*Checked on 22 December 2026. [What it's for and when](README.md).*

Everything in the game that somebody else made, and what they ask for in return. The words themselves are in [`credits.txt`](credits.txt). `Tools/package-game.sh` copies that file into every build's `Licenses` folder, beside the fonts' licenses, and fills in the year.

## What's in the game

| Whose | What | What they ask for | Done? |
| --- | --- | --- | --- |
| [Poly Haven](https://polyhaven.com/) | Room and street models and the plank floor, in `Content/FeloniousActivity/Art` | Nothing ([CC0](https://polyhaven.com/license)) | Nothing to do |
| [ambientCG](https://ambientcg.com/) | Plaster, road and sidewalk surfaces, in the same folder | Nothing ([CC0](https://docs.ambientcg.com/license/)) | Nothing to do |
| Epic Games | Unreal Engine 5.9 | Two sentences in the credits, word for word, if the game has credits ([license](https://www.unrealengine.com/eula/unrealengine), section 9). Epic's logo needs its own permission, so it isn't used | Yes, in `credits.txt` |
| The Inter project's authors | [Inter](https://github.com/rsms/inter) 4.1 | The license travels with the font, and nobody sells the font by itself | Yes |
| JetBrains | [JetBrains Mono](https://github.com/JetBrains/JetBrainsMono) 2.304 | The same | Yes |
| Google | [Caveat Brush](https://github.com/google/fonts/tree/main/ofl/caveatbrush) 1.096 | The same | Yes |
| Everybody whose code is inside Unreal | Sound, physics, text and image libraries, and Unreal's built-in font | It differs. Each has a license in Unreal's own folder | **No.** [See below](#still-missing-unreals-own-list) |

Every sound, piece of music, model, motion and icon was made by this project's own scripts, so nobody is owed anything for them ([source art](../../SourceArt/README.md), and the [list of every file](../../SourceArt/asset-log.csv)).

**Compare Epic's two sentences by eye once,** before a build leaves your PC: open the license, press **Ctrl+F**, type `in the credits`, and hold them against `credits.txt`. Claude could read that page only in pieces.

**The lines about you and Claude** aren't asked for by anyone. They're there because the project's [own rule](../marketing/README.md#house-rules-for-anything-you-publish) is to say who does what. Change them if you'd like another name on it. Steam's question about AI is separate, and its answer is in the [store page draft](../marketing/steam-store-page.md#ai-disclosure).

**Tools that made something but aren't in the game** need no credit: Python, NumPy, fontTools, Git, VS Code.

## Still missing: Unreal's own list

Unreal contains other people's code, more than 100 licenses' worth, and Epic has [no official way](https://forums.unrealengine.com/t/how-do-we-figure-out-what-third-party-notices-we-should-include-with-our-games/371226) to tell which ones end up in your game. It needs Unreal on the PC, so it waits for the first packaged build. Then ask Claude:

> Unreal is in ~/UnrealEngine/5.9. Look through Engine/Source/ThirdParty/Licenses, and compare it with the libraries that are really in my Linux build. Add the notices that build needs to docs/legal/credits.txt, and say in docs/legal/credits.md which ones you weren't sure about.

Leaving in a notice too many does no harm. Leaving one out can.

## The browser version

The page made from [`Tools/prototype`](../../Tools/prototype/README.md) uses no Unreal, so of the credits above it needs only the three fonts'. It brings them cut down to the letters the game uses, and each font's license is beside it in [`Tools/prototype/web/fonts/`](../../Tools/prototype/web/fonts/), as the license asks. The license's other rules are kept by not doing a thing: the fonts aren't sold by themselves, they stay under their license, and their authors' names aren't used to advertise the game. Its Inter is cut from the one file with every weight that the font's own site offers ([rsms.me/inter](https://rsms.me/inter/), the same release 4.1 as the files above). And the program that turns the game's C++ into something a browser can run, Emscripten 7.0.5, puts pieces of itself into the page:

| Piece | License | What it asks for |
| --- | --- | --- |
| [Emscripten's](https://github.com/emscripten-core/emscripten/blob/main/LICENSE) own code | MIT, or the University of Illinois license | Its copyright line and license text go along |
| A few functions from Node.js, inside Emscripten | MIT | The same |
| [musl](https://github.com/emscripten-core/emscripten/blob/main/system/lib/libc/musl/COPYRIGHT), the basic C library | MIT | The same |
| [LLVM's](https://github.com/emscripten-core/emscripten/blob/main/system/lib/libcxx/LICENSE.TXT) C++ library | Apache 2.0, with an exception for programs built with it | Nothing, for a built program |
| [dlmalloc](https://github.com/emscripten-core/emscripten/blob/main/system/lib/dlmalloc.c), which hands out memory | Given to the public (CC0) | Nothing |

**The page shows this** under **Settings, About**, from `Tools/prototype/web/about.js`. Change both when something is added:

> The letters are Inter, Copyright (c) 2016 The Inter Project Authors, JetBrains Mono, Copyright 2020 The JetBrains Mono Project Authors, and Caveat Brush, Copyright 2015 Google Inc. Each is used under the SIL Open Font License 1.1, which is beside them in this page's fonts folder.
>
> Built with Emscripten, Copyright (c) 2010-2014 Emscripten authors, with portions of Node.js, Copyright Joyent, Inc. and other Node contributors, and musl, Copyright © 2005-2020 Rich Felker, et al. All are used under this license:
>
> Permission is hereby granted, free of charge, to any person obtaining a copy of this software and associated documentation files (the "Software"), to deal in the Software without restriction, including without limitation the rights to use, copy, modify, merge, publish, distribute, sublicense, and/or sell copies of the Software, and to permit persons to whom the Software is furnished to do so, subject to the following conditions:
>
> The above copyright notice and this permission notice shall be included in all copies or substantial portions of the Software.
>
> THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.

## The people's pictures

The nine people in [`SourceArt/Characters/Cast`](../../SourceArt/Characters/Cast/) are pictures rendered with [Blender](https://www.blender.org/) and [MPFB](https://github.com/makehumancommunity/mpfb2), the MakeHuman add-on. Neither asks for anything on the pictures it makes. The bodies, skins and some of the clothes are given to the public (CC0). The rest are from [MakeHuman's asset packs](https://static.makehumancommunity.org/assets/assetpacks.html) under [CC BY](https://creativecommons.org/licenses/by/4.0/), which asks for a credit and a word that they were changed. **They were:** recolored, dirtied, cut and posed.

| Whose | What | Worn by |
| --- | --- | --- |
| Elvaerwyn | Hooded sweat jacket, men's trousers, shirt with a tucked tie | Kai, Dusty, Lenny, Deputy Coombs, Opal |
| Mindfront (Sweden) | Oxford shoes for men and women, men's trousers 2, knitted hat 01, fishing hat 01, women's biker boots | Lenny, Nadia, Deputy Coombs, Dusty, Winslow, Midge |
| punkduck | Classic jeans, running shoes 01 (CC BY 3.0), medieval boots | Kai, Dusty, Mitch |

**Lenny, Kai, Nadia, Opal, Dusty, Winslow and Midge are in the browser game's build** (the last four are asleep), so their clothes are credited on its **About** page (`NOTICE` in `Tools/prototype/web/about.js`) and in `credits.txt`. Mitch and Deputy Coombs aren't in anything a player can open yet. When one of them is, add what they wear to both.

## Adding something new

1. Read its license at the source, not on a page that sums it up. It has to allow selling a game with it inside.
2. Add a row to [the list of files](../../SourceArt/asset-log.csv) and one to the table above.
3. Put its notice in `credits.txt`, and its license next to it if the license asks for that.
4. **Anything bought:** stop first. The repository has to be private before it's committed ([why](../guides/project-setup.md#public-repository-and-bought-assets)).

A credits screen in the game shows the same words. It comes with the Steam page (stage 4), or earlier if the game gets credits before that.
