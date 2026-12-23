# Free assets: what to use, and when

*Checked on 23 December 2026. Nothing was downloaded, no account was made and no terms were accepted. **Nobody has listened to any sound or tried any model**, so these are candidates until you do. This isn't legal advice.*

Everything in the tables may be used in a game that's sold. Licenses were read on the pages linked here, partly through stored copies a few days or weeks old. Open source code from other games is in [similar games](similar-games.md#open-source-what-we-can-use-and-what-we-can-only-learn-from) and isn't repeated.

## Read this first: our repository is public

A file committed here is handed to everyone. "Free" isn't enough: the license has to let us **share the file itself**.

| Source | May it sit in our public repository? |
| --- | --- |
| CC0 (Poly Haven, ambientCG, Kenney, most picks below) | Yes. No credit owed |
| CC BY, MIT, BSD | Yes, with the credit or license text, added the way [credits](../legal/credits.md#adding-something-new) says |
| **Anything from Fab, Megascans included, free or not** | **No.** The [Fab Standard License](https://www.fab.com/eula?lang=en) lets you share it with people on your project "directly, via a private repository or in the Project", and bars redistributing it "on a standalone basis" |
| **Epic content marked "UE-Only"** | **Treat as no**, until somebody reads terms that say otherwise |
| Sonniss sound bundles | **No.** You may not "supply the sound effects as sound effects to any other person" ([license](https://sonniss.com/gdc-bundle-license/)) |
| Mixamo characters and animations | **Treat as no.** Adobe's [FAQ](https://helpx.adobe.com/ca/creative-cloud/faq/mixamo-faq.html) allows use in projects and grants nothing about sharing the files |

**Epic's engine license changed on 10 December 2026.** Engine *source code* may now be shared publicly ([what changed](https://www.unrealengine.com/news/whats-changing-in-the-unreal-engine-eula-with-5-9)). That announcement says nothing about sample content or assets, and the [agreement](https://www.unrealengine.com/eula/unrealengine) doesn't say plainly either. Don't read it as permission for those.

So: **before the first Fab file is committed, the repository goes private.**

## Top picks

1. **Recorded sounds from Freesound** for knocks, the phone, scissors and money. They replace what you hear most. [Table](#sounds-for-version-one).
2. **Poly Haven and ambientCG** wall and floor textures, for when the room gets its look.
3. **Kenney Interface Sounds** for the browser game's taps and refusals. This one is usable today.
4. **Megascans is free on Fab again** ([news, November 2026](https://digitalproduction.com/2026/11/13/quixel-megascans-free-again/); not checked on Fab itself). The best find for grime and worn surfaces, once the repository is private.
5. **Poly Haven's bulb, pull-chain socket and cardboard box.**
6. **Kenney Input Prompts** for controller buttons, in version 6.

[Gray boxes stay until the fun check](../visual-style.md#the-look-in-five-words), so models and textures wait. Sounds are the one swap worth trying early.

## Sounds for version one

Each page showed "Creative Commons 0". They're plain audio files, so no Unreal version applies (the money count is an AIFF file, which may need saving as WAV first). No credit is owed and all may sit in the repository.

| Item | Replaces | Fit, to check by ear | Use or skip |
| --- | --- | --- | --- |
| [Knocking on Door](https://freesound.org/people/Fabrizio84/sounds/458007/) (Fabrizio84) | The knocks, such as `SW_Knock_Generic_01` | Cut one knock and play it in each regular's rhythm, so you can still tell who's there | Use |
| [Phone vibrating on a wood table](https://freesound.org/people/mobaudio/sounds/384485/) (mobaudio), or [this one](https://freesound.org/people/Breviceps/sounds/515295/) | `SW_PhoneBuzz_01` to `_03` | The first loops and is on wood, like ours | Use |
| [Scissor snips](https://freesound.org/people/Hanbaal/sounds/178669/) (Hanbaal) | `SW_Snip_01` to `_04` | About 20 quick snips, so there are takes to pick from. No stem crunch | Use |
| [Money count](https://freesound.org/people/Walter_Odington/sounds/18623/) (Walter_Odington) | `SW_CashCount_01` to `_03` | Its uploader calls it noisy | Try |
| [Digital beep](https://freesound.org/people/razor2988/sounds/172875/) (razor2988) | `SW_Scale_Beep` | A plain beep, not a real scale | Try |
| [Zipper](https://freesound.org/people/husky70/sounds/157289/) (husky70) | `SW_BagSeal_01` to `_03` | A pencil case slowed down, not a plastic zip bag | Try |
| [Filling a watering can](https://freesound.org/people/Garuda1982/sounds/576579/) (Garuda1982) | Nothing yet | Filling the can, **not** pouring into soil. For [the tap](../../SourceArt/README.md#sounds-for-the-first-ten-minutes) | Try |
| [Room tone](https://freesound.org/people/BenDrain/sounds/488045/) (BenDrain) | `SW_Amb_Fridge_Loop` | An empty store with fridges, not a home fridge | Try |

## Sound packs and music

| Item | Replaces | Style fit | Unreal versions listed | License as its page states | Credit | Public repo | Use or skip |
| --- | --- | --- | --- | --- | --- | --- | --- |
| [Kenney Interface Sounds](https://kenney.nl/assets/interface-sounds) and [UI Audio](https://kenney.nl/assets/ui-audio) | Browser: `Tap`, `Refuse`, `StepDone`, `Tally` | Clean interface clicks | Any (plain files) | "Creative Commons CC0" | No | Yes | Use |
| [100 CC0 SFX](https://opengameart.org/content/100-cc0-sfx) (rubberduck) | Browser: `Creak`, `DoorClose`, `Paper` | Recorded on a phone, so check the quality | Any | "CC0" | No | Yes | Try |
| [Sonniss GDC bundles](https://sonniss.com/gameaudiogdc/) | Pouring, bags, rain, street (not checked file by file) | Professional recordings, large | Any | "personal and commercial projects", "without attribution" | No | **No** | Later, kept outside git until the repository is private |
| [Kevin MacLeod](https://incompetech.com/music/royalty-free/faq.html) | Radio and score | Big catalogue, no track picked | Any | "Creative Commons: By Attribution 4.0" | **Yes** | Yes, with credit | Only if a track beats ours |
| [Indie Meditations](https://opengameart.org/content/indie-meditations-free-music-pack) (YannZ) | Calm-day music | Not listened to | Any | "CC BY 4.0" | **Yes** | Yes, with credit | Maybe |

## Graphics

| Item | Replaces | Style fit | Unreal versions listed | License as its page states | Credit | Public repo | Use or skip |
| --- | --- | --- | --- | --- | --- | --- | --- |
| [Worn Plaster Wall](https://polyhaven.com/a/worn_plaster_wall) | Wall boxes | Chipped to the concrete, so maybe too ruined. [Plastered Wall](https://polyhaven.com/a/plastered_wall) is the other to look at. Tint to Old cream | Any (image files) | [CC0](https://polyhaven.com/license): "any purpose, including commercial work" | No | Yes | Use after the fun check |
| [Wood Floor Worn](https://polyhaven.com/a/wood_floor_worn) | Floor box | Scratched pine planks. Tint to Worn brown | Any | CC0, as above | No | Yes | Use after the fun check |
| [ambientCG](https://ambientcg.com) | Wood, fabric, metal, paper surfaces | Photo textures, pick the worn ones | Any | [CC0](https://docs.ambientcg.com/license): "You can include the raw files in your project" | No | Yes | Use after the fun check |
| [Lightbulb 01](https://polyhaven.com/a/lightbulb_01) and [Pull Chain Light Socket](https://polyhaven.com/a/pull_chain_light_socket) | `SM_CeilingBulb` | Worn glass and porcelain. A close fit | Any (model files) | CC0 | No | Yes | Use after the fun check |
| [Cardboard Box 01](https://polyhaven.com/a/cardboard_box_01) | `SM_StarterKitBox` | Creased and taped. Rescale to ours | Any | CC0 | No | Yes | Use after the fun check |
| [Side Table 01](https://polyhaven.com/a/side_table_01), [Steel Frame Shelves 02](https://polyhaven.com/a/steel_frame_shelves_02) (pages not opened) | Table and shelf boxes | Judge by the preview | Any | CC0 (site license) | No | Yes | Try |
| [Kenney Input Prompts](https://kenney.nl/assets/input-prompts) | Controller and Steam Deck buttons. Our icons only have the mouse | Flat, recolor to paper white | Any (images) | "Creative Commons CC0" | No | Yes | Use in version 6 |
| Megascans, on Fab | Grime, decals, surfaces, clutter | Excellent for worn and lived-in | Depends on the asset | Fab Standard License | No | **No** | Later, after going private |
| [Universal Animation Library](https://quaternius.com/packs/universalanimationlibrary.html) (Quaternius) | Visitors and Ash, later | Only part of the kit is free; check the moves | Unreal 5 and up is named for the paid tier | "CC0" | No | Yes | Try the free part |
| [Mixamo](https://helpx.adobe.com/ca/creative-cloud/faq/mixamo-faq.html) | Visitors and Ash, later | Pick the plain moves | Any (FBX) | "royalty free for personal, commercial, and non-profit projects". Needs an Adobe ID | Not mentioned | **Treat as no** | Only if the files stay out of the repository |

## Mechanics

| Item | What it gives | Style fit | Unreal versions listed | License as its page states | Credit | Public repo | Use or skip |
| --- | --- | --- | --- | --- | --- | --- | --- |
| [Subtitles and Closed Captions](https://dev.epicgames.com/documentation/unreal-engine/subtitles-and-closed-captions-plugin-in-unreal-engine) (Epic) | Captions, fed from our caption table | Ships with Unreal | 5.9 | Unreal's own [agreement](https://www.unrealengine.com/eula/unrealengine) | No | Nothing to commit | Try first when captions are built |
| [SettingsWidgetConstructor](https://github.com/JanSeliv/SettingsWidgetConstructor) | A settings menu built from a data table, which is our rule | Plain widgets we'd restyle | 5.2 to 5.7. 5.9 and Linux not stated | "licensed under the terms of the MIT license" | Keep the notice | Yes | Test a 5.9 Linux build before relying on it |
| [Day Sequence](https://dev.epicgames.com/documentation/unreal-engine/day-sequence-time-of-day-plugin-for-unreal-engine) (Epic) | A day and night cycle | Built for sun and sky, more than one window needs | 5.9, **Experimental** | Unreal's own agreement | No | Nothing to commit | Skip |

## Nothing free found: keep our own

- **Models:** mattress, grow lamp, pot, the plant, scale, bags, watering can, phone, cash jar.
- **Sounds:** pouring into soil, a real plastic zip bag, the yawn. You could record the first two yourself with your phone, which is yours to use and share.
- **Effects and code:** pouring water, a phone screen, pick up and inspect, hold to pour. We write these.

## For the browser game today

It makes every sound in code, so using files means adding a small loader to [`sound.js`](../../Tools/prototype/web/sound.js). Start with Kenney for the taps and refusals, then the knock and the phone buzz. It draws everything itself, so the textures and models don't help it.

## Traps

- **Freesound licenses are per sound.** The one next to it may be non-commercial. Check the page you download from. Freesound downloads need a free account, which is yours to make.
- **A knock by qubodup** is marked CC0, but the page also notes that the uploader's profile asks for credit. It's left out.
- **No license on the page means no permission**, however free the download is.
- **CC0 doesn't cover trademarks.** Controller button pictures may include console makers' logos, which have their own rules (not checked).
- **AI:** none of these pages says its asset was made with AI. Most say nothing either way.

**Not listed because the terms couldn't be read in full:** FilmCow's sound packs, Cozy Tunes, Pixabay, and Epic's Game Animation Sample.

## When you use one

Log it in [`SourceArt/asset-log.csv`](../../SourceArt/asset-log.csv) with its link and license, and follow [adding something new](../legal/credits.md#adding-something-new). Save the file's page too: a license can change later.
