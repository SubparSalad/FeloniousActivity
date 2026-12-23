# Free assets: what to use, and when

*Checked on 23 December 2026. Nothing was downloaded, no account was made and no terms were accepted. **Nobody has listened to any sound or tried any model**, so these are candidates until you do. This isn't legal advice.*

Everything in the tables may be used in a game that's sold, except that [the Fab library picks](#from-the-directors-fab-library) still need their licenses checked. Licenses were read on the pages linked here, partly through stored copies a few days or weeks old. Open source code from other games is in [similar games](similar-games.md#open-source-what-we-can-use-and-what-we-can-only-learn-from) and isn't repeated.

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

The browser game has been trying them since 23 December 2026 ([what plays where](../../Tools/prototype/web/sound-picks.js)).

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

- **Models:** mattress, grow lamp, pot, the plant, scale, bags, watering can, phone, cash jar. ([Your Fab library](#from-the-directors-fab-library) has one lab balance that could stand in for the jeweler's scale.)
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

## From the director's Fab library

Judged from the list the director pasted on 23 December 2026: 2,176 items, the whole library. Nobody has looked inside a pack. Fit comes from titles and, where it could be opened, the public listing page. Those pages rarely showed a license or Unreal version, so check both in Fab before using one. These are all Fab listings, so **treat every one as not allowed in our public repository** (the rule at the top).

**The library fills none of the gaps except part of the scale.** Going by titles, it has no cannabis plant, pocket scale, zip bags, grow lamp, water pour, pot, soil, jar, scissors, watering can, mobile phone, cash, knock or phone buzz. Keep our own for those.

### For the first demo

| Item | Replaces or adds | Style fit | Unreal versions listed | License as its page states |
| --- | --- | --- | --- | --- |
| [Lab Instruments Starter](https://www.fab.com/listings/9015b4dc-802e-4c0f-802c-89cdd5529c83) | `SM_Scale_Jeweler`: it includes a 0.01 g balance | Clean lab look, needs grime | 5.8 project, and FBX | Fab Standard License |
| [Post Soviet Furniture - Living Room](https://www.fab.com/listings/6aa461c1-7809-4d19-a45b-d59a6a95ca93) | Table and shelf boxes (37 meshes) | Realistic, old-fashioned | Not shown | Not shown |
| [Old Furniture Pack](https://www.fab.com/listings/2e77512a-87a4-4992-8d80-02f0e8d07b7f) | `SM_Chair`, `SM_Rug`, `SM_WallShelf` | Realistic | Not shown | Not shown |
| [Post-Soviet Interior Props Vol. 1](https://www.fab.com/listings/d1cb0529-db1b-4217-a606-f13f2fe32758) | `SM_Chair`, `SM_CeilingBulb`, a mug | Good, everyday. Page says made with AI | "Created with" 5.9 | Not shown |
| [Old Living Room - Props Pack Vol.02](https://www.fab.com/listings/f7962d3d-e4f6-47c5-863e-1d69e0d70a10) | Cabinet and side table | Realistic | Not shown | Not shown |
| [Window Blind, Motel](https://www.fab.com/listings/95854aab-1b96-4aa9-8189-908ac1eb6b41) | `SM_Blinds`, `SM_Blinds_Raised` | Cheap motel look, fits | 5.3 or later | Not shown |
| [Cardboard Box](https://www.fab.com/listings/4a04dd6f-e0b9-4109-aa16-a8b75155ba8e) | `SM_StarterKitBox` and clutter | Photo scan | Not shown | Not shown |
| [Trash](https://www.fab.com/listings/071f99d2-1399-4420-a323-290cf087e330) | Litter: boxes and bottles | Lived-in, simple shapes | Not shown | Not shown |
| [Fridge Megapack](https://www.fab.com/listings/1eeff96b-cbed-465f-b1e2-9e4665c6a423) | `SM_Fridge`: pick an old one | Title only | Not checked | Not checked |
| [Wood Plank 8K](https://www.fab.com/listings/122576da-448a-47ca-b032-8dac8428ee24) | Floor | Weathered pine | Not shown | Not shown |
| [Wallpaper Decay](https://www.fab.com/listings/892d6143-8c13-4efb-8ba9-b40ac7c3454c) | Walls | Peeling, lived-in. Made with AI. Needs the Geometry Script plugin | "Unreal Engine 5" | Not shown |
| [Plaster Wall Material](https://www.fab.com/listings/b2d5ad89-b0cd-4f5e-b877-8424db90c31f) | Walls | Title only | Not checked | Not checked |
| [20 Free Dirt & Grime Decals](https://www.fab.com/listings/6a16a914-49ea-46a5-961d-478519f4d1ed) | Grime | Title only | Not checked | Not checked |
| [Water Leak & Puddle Decals](https://www.fab.com/listings/cd166925-215d-4737-bb35-4f4133ebd36a) | Stains, `SM_Puddle` | Good. Page lists Windows | 5.9 | Not shown |
| [Concrete Crack Decals](https://www.fab.com/listings/291a9a82-871d-4393-8c8b-e74ac53a0589) | Cracks | Good. Page lists Windows | 5.8 | Not shown |
| [Fabric Worn 1](https://www.fab.com/listings/d512600a-b48d-48db-ab31-a140af0107d0) | `SM_Mattress`, `SM_Blanket` | Worn cloth | Not shown | Not shown |
| [Tent Material Pack](https://www.fab.com/listings/5154d3cb-4371-428a-a12c-b51a03d650e1) | Fabric for `SM_GrowTent_2x4` | 10 tent materials | Not shown | Not shown |
| [IES Light Profile Pack](https://www.fab.com/listings/e0131df5-6fcd-42f4-86db-b406a3b4127d) | The shape of the bulb and lamp light | Helps the lamp-lit look | Not shown | Not shown |
| [Latches sound pack](https://www.fab.com/listings/2a90a855-ec57-4475-bcb4-fe5a8af60813) | Deadbolt and chain clicks | Sound | Not shown | Not shown |
| [Essential Ambience SFX](https://www.fab.com/listings/c4e9f60e-f1c1-433c-8b1b-fb5867da0d64) | Room tone and outside noise | 96 clips, mostly loops | Not shown | Not shown |
| [Free City Ambiences](https://www.fab.com/listings/0e525517-8240-491c-85cc-53bc2802df44) | Street through the window | 10 real recordings | Not shown | Description: free for personal or professional use |
| [Interface & Item Sounds Pack](https://www.fab.com/listings/78e31bcc-adfc-4816-8e10-609320deeeb1) | Handling items, taps | 117 sounds | Not shown | "Permanently Free Collection" |
| [Cozy UI Sound Effects Lite](https://www.fab.com/listings/059df9df-317d-45d5-9d83-bbd7d1d671d3) | Paper and wood taps on screens | Warm. Made with AI | Not shown | Fab Standard License |
| [SFX Essentials (Free Sample)](https://www.fab.com/listings/c1913024-9011-41c6-95e9-3273724c3bd0) | Spare sounds | 50 sounds | Not shown | Not shown |
| [Essential Footsteps SFX](https://www.fab.com/listings/d8833d76-3270-41d5-8fd0-efeae4057750) | Footsteps | Title only | Not checked | Not checked |
| [Dean](https://www.fab.com/listings/e1d48737-3252-4242-a1f2-2f3f9c81f506) and [Mason](https://www.fab.com/listings/a8d33031-627b-4904-86b5-a7bb76805e9b) (MetaHuman presets) | Two visitors | Realistic | 5.6 or later | Not shown |
| [Maria (MetaHuman)](https://www.fab.com/listings/25b274c0-e856-46e1-b525-06feb71e62f0) | A visitor, clothes not included | Realistic | Not shown | Not shown |
| [Sweater](https://www.fab.com/listings/d401d47a-204f-4fde-aaec-c230042e7f60), [Hoodie](https://www.fab.com/listings/fae6467c-1d14-412c-b9b0-a579f0eb1b22), [Jeans](https://www.fab.com/listings/07dc895c-7402-411c-a74a-e1c47b33ac68), [T-shirts](https://www.fab.com/listings/1b1009ae-4327-4c9d-9567-9314d88e7a86) (MetaHuman) | Visitor clothes | Everyday wear. Jeans and T-shirts not checked | Not shown | Not shown |
| [Daily Life Mocap, free sample](https://www.fab.com/listings/10fb2624-2007-479c-9dc2-a84e99202651) | Visitor waiting, phone and chair moves | 12 motions | 5.4 to 5.8, "checked" on 5.9 | Not shown |
| [Animation Starter Pack](https://www.fab.com/listings/98ff449d-79db-4f54-9303-75486c4fb9d9) | Stand-in visitor moves | Old mannequin, placeholder only | Not shown | "UE-Only Content" |
| [60 Finger Poses](https://www.fab.com/listings/270419de-d3d7-4a7e-ae95-fc7781fe56ba) | Your hands gripping things | Title only | Not checked | Not checked |

Visitors: the [MetaHuman Creator plugin runs on Linux since 5.7](https://www.metahuman.com/releases/metahuman-5-7-is-now-available). Every visitor must read as an adult and match [the cast](../../SourceArt/Characters/cast-looks.csv).

Megascans: the library has its sample scenes, but I found no single Megascans surfaces or decals. Those are reported free on Fab again (the graphics table above; not checked). Claiming them would be your click, and they need the private repository too.

### For later versions

| For | Items (pages not opened) |
| --- | --- |
| The hallway and stairs | [Derelict Corridor Megascans Sample](https://www.fab.com/listings/d825ff9c-77da-45a4-9619-c989e6dfdda6), [Post Soviet Hospital Corridor](https://www.fab.com/listings/a29147fa-a931-44ab-9870-4573988b8245), [Electricity Meter](https://www.fab.com/listings/01fe6113-a7b9-42de-98ab-903a1f38139e) |
| The street | [Dusty Urban Alley Corner](https://www.fab.com/listings/7dba410c-cadd-431d-aecd-20ac3d3ba4ac), [City Street Props](https://www.fab.com/listings/717d655e-923f-4c03-bc0b-3509fd1b0ec8), [Roadside Construction](https://www.fab.com/listings/6426cc8a-2410-45be-b3ce-edfea87d09cc), [Dumpsters](https://www.fab.com/listings/f97598aa-afd2-4b01-95bc-79a2d08b8e5e), [MetaHuman Crowd Sample](https://www.fab.com/listings/5f481d73-afb1-4d94-ba6e-7cabf5d296fa) |
| Storms | [LumioLab Rain Free Sample](https://www.fab.com/listings/3f0bed35-4bd6-4d55-9533-a1126d4c6c96), [Rain and Weather System](https://www.fab.com/listings/744870eb-585f-4862-8c17-05c517d1df28), [Free Thunder Sounds](https://www.fab.com/listings/c832a656-f75c-45fc-bdb1-8fb702a7ba90) |
| Police | [CCTV Security Camera System](https://www.fab.com/listings/76306c58-4ea5-4b41-92a0-83be80527312) |
| Cars | [Vehicle Variety Pack Volume 2](https://www.fab.com/listings/591e3b3f-9d49-4cd2-8e28-d471c1a10cab) |

### Skip

- **Ready-made inventory, interaction, dialogue, save and settings systems.** Our rules are our own C++ with tests, and the server is in charge. A second system would fight that. Open one only to see how something feels.
- **Old Telephones:** rotary phones only.
- **The free pee effect** as a water pour: its page says it is meant for humorous use only.
- **Footstep System Lite's code:** its page lists 5.8 and Windows only.
- **The MetaHumans sample:** a film scene with two characters, not our visitors.
- **The Megaplants:** other species. None is our plant.
- **Fantasy, sci-fi, cartoon and weapon packs,** and one listing that uses a real actor's likeness, which [our content rules](../content-rules.md) don't allow.

## When you use one

Log it in [`SourceArt/asset-log.csv`](../../SourceArt/asset-log.csv) with its link and license, and follow [adding something new](../legal/credits.md#adding-something-new). Save the file's page too: a license can change later.
