# Free assets: what to use, and when

*Checked on 23 December 2026. No account was made, no terms were accepted and nothing was bought. The models and surfaces have been tried in test pictures. The director has listened to the sounds and likes them for now. **Nothing has been tried in Unreal.** This isn't legal advice.*

Everything in the tables may be used in a game that's sold, except that [the Fab library picks](#from-the-directors-fab-library) still need their licenses checked. Each license was read on the page linked here. Open source code from other games is in [similar games](similar-games.md#open-source-what-we-can-use-and-what-we-can-only-learn-from) and isn't repeated.

**The short version:** one free library, Poly Haven, has almost the whole room and the street in one real, worn style. Our own models stay for everything you grow, weigh, bag and sell. Spend nothing now. The open choices are in [to review](../to-review/matching-assets.md).

![The one room in lamp light: a day bed with a quilt, a wooden table and chair, an old TV, a metal shelf with a boombox, a stove, and a plant under its lamp](../pictures/free-assets/room.jpg)

*A test picture, not the game. The furniture, floor and walls are free. The plant and its lamp are ours.*

## Read this first: our repository is public

A file committed here is handed to everyone. "Free" isn't enough: the license has to let us **share the file itself**.

| Source | May it sit in our public repository? |
| --- | --- |
| CC0 (Poly Haven, ambientCG, Kenney, most picks below) | Yes. No credit owed |
| CC BY, MIT, ISC, BSD | Yes, with the credit or license text, added the way [credits](../legal/credits.md#adding-something-new) says |
| **Quaternius** | **Only packs whose own page says CC0.** Since 28 August 2026 he has a second license of his own that forbids sharing the files. Every pack named on this page showed CC0 |
| **Anything from Fab, Megascans included, free or not** | **No.** The [Fab Standard License](https://www.fab.com/eula?lang=en) lets you share it with people on your project "directly, via a private repository or in the Project", and bars redistributing it "on a standalone basis" |
| **Models bought on CGTrader** | **No,** not the model. [Its license](https://www.cgtrader.com/terms-and-conditions) does allow "rendered still images", which is what the browser game shows |
| **Epic content marked "UE-Only"** | **Treat as no**, until somebody reads terms that say otherwise |
| Sonniss sound bundles | **No.** You may not "supply the sound effects as sound effects to any other person" ([license](https://sonniss.com/gdc-bundle-license/)) |
| Mixamo characters and animations | **Treat as no.** Adobe's [FAQ](https://helpx.adobe.com/ca/creative-cloud/faq/mixamo-faq.html) allows use in projects and grants nothing about sharing the files |

**Epic's engine license changed on 10 December 2026.** Engine *source code* may now be shared publicly ([what changed](https://www.unrealengine.com/news/whats-changing-in-the-unreal-engine-eula-with-5-9)). That announcement says nothing about sample content or assets, and the [agreement](https://www.unrealengine.com/eula/unrealengine) doesn't say plainly either. Don't read it as permission for those.

So: **before the first Fab file is committed, the repository goes private.**

## What "matches" means

The browser game is moving from flat drawings to pictures made from 3D models with real light and shadow. So an asset fits when it passes these five:

1. **Real and worn.** Scratched wood, chipped paint, dull metal. No cartoon shapes, nothing shiny and new.
2. **Muted.** Browns, creams and gray-greens. The plant stays the strongest green in the room.
3. **Real size.** Placed in centimeters beside our own models, it looks right.
4. **Happy under our one light:** warm from the upper left, dim and cool in the shadows.
5. **One hand.** Better to take ten things from one library than the best one from each of ten.

The same models can go into Unreal later, so both versions of the game would show the same room. That waits: [gray boxes stay until the fun check](../look/visual-style.md#the-look-in-five-words).

## The matching set

One pick for each need. "Tone down" is done while making the picture and takes two numbers: how much color and how much brightness is left.

| Need | Pick | License, credit | Public repo | What to change |
| --- | --- | --- | --- | --- |
| **Room and furniture** | [Poly Haven models](https://polyhaven.com/models), [names below](#the-names-to-take-from-poly-haven) | [CC0](https://polyhaven.com/license), none owed | Yes | Tone down the table (55%, 55%), lamp (35%, 70%) and stove (60%, 95%). Scale `painted_wooden_chair_02` to 74%: it's 126 cm tall |
| **Walls** | ambientCG [PaintedPlaster017](https://ambientcg.com/view?id=PaintedPlaster017) | [CC0](https://docs.ambientcg.com/license/), none owed | Yes | Take most of its color out, then tint to `#cfc6b4` |
| **Floor** | Poly Haven [weathered_brown_planks](https://polyhaven.com/a/weathered_brown_planks) | CC0, none owed | Yes | A little darker (75%) |
| **Small props around the room** | Poly Haven, same list | CC0, none owed | Yes | Paint over the small maker's mark on `wall_clock` |
| **What you grow, weigh, bag and sell** | **Our own models** in [`SourceArt`](../../SourceArt/README.md) | Ours | Yes | Nothing free beats them, and they hold up beside the rest (picture below) |
| **Street and buildings** | Poly Haven [modular_urban_apartments_facade](https://polyhaven.com/a/modular_urban_apartments_facade), `metal_trash_can`, `street_lamp_01`, `covered_car`, `utility_box_01`, `modular_fire_escape` | CC0, none owed | Yes | Wall to 60% color and 62% brightness. Put a warm light behind a few windows |
| **Street ground** | ambientCG [Asphalt031](https://ambientcg.com/view?id=Asphalt031), [Concrete034](https://ambientcg.com/view?id=Concrete034) | CC0, none owed | Yes | Darker (55 to 60%) |
| **Characters** | Our own cast, built on the free MakeHuman body. "Give characters personality and lore" is making them | CC0, as that job reports it (not read here) | Yes | Every visitor must read as an adult and match [the cast](../../SourceArt/Characters/cast-looks.csv) |
| **Line icons** | [Lucide](https://lucide.dev), and [Lucide Lab](https://github.com/lucide-icons/lucide-lab) for the jar and police cap | ISC. No credit on screen, but the license text ships with the files | Yes | Stroke 2.5 beside our own icons, which are a bit bolder |
| **Badges and achievements** | [Phosphor](https://github.com/phosphor-icons/core), the filled ones only | MIT, same as above | Yes | Our colors. Amber for one "look here" badge only |
| **Controller and touch buttons** | [Kenney Input Prompts](https://kenney.nl/assets/input-prompts) | CC0, none owed | Yes | White to `#f3f1ec`, red to amber |
| **Steam, sparks, splashes** | [Kenney Particle Pack](https://kenney.nl/assets/particle-pack) | CC0, none owed | Yes | Faint and small |
| **Sounds** | [BigSoundBank](https://bigsoundbank.com) and [Freesound](https://freesound.org), [listed below](#more-sounds-found) | CC0, none owed | Yes | Cut short and level them |
| **Music** | **Keep our own.** [Every song is original](../audio/README.md) | Ours | Yes | A free backup is [below](#sound-packs-and-music) |

![Our own scale, three bags, jar, scissors and cash on a free wooden table, with a free clipboard, trash bag and clay pots around them](../pictures/free-assets/table.jpg)

*Our scale, bags, jar, scissors and cash on a free table. Under the same light they belong together.*

![A brick-brown apartment building at night with a front door, tall windows, two of them lit, trash cans and an old street lamp](../pictures/free-assets/street.jpg)

*The street at night, all free. The building comes as parts you stack, so no two blocks have to look alike.*

### The names to take from Poly Haven

Each one is at `https://polyhaven.com/a/` plus its name. No account is needed. Pick **glTF** and **1K**: that's sharp enough, at 1 to 5 MB for most. The middle one of the 54 I downloaded has about 7,000 triangles. About 30 are in the pictures above.

| Where | Names |
| --- | --- |
| Furniture | `vintage_day_bed`, `wooden_table_02`, `painted_wooden_chair_02`, `wooden_stool_01`, `worn_metal_rack`, `side_table_01`, `plastic_monobloc_chair_01` |
| Kitchen | `electric_stove`, `vintage_microwave`, `vintage_electric_kettle`, `pot_enamel_01` |
| Lived-in | `television_02`, `boombox`, `wall_clock`, `desk_lamp_arm_01`, `lightbulb_01`, `pull_chain_light_socket`, `cardboard_box_01`, `trashbag`, `plastic_broom`, `clipboard`, `plastic_bottle_gallon` |
| Growing | `planter_pot_clay`, `seeding_tray_01`, `compost_bag_02`, `trowel_01`, `garden_gloves_01`, `watering_can_metal_01`, `magnifying_glass_01`, `mounted_fluorescent_lights` |
| Hall and street | `caged_hanging_light`, `power_box_01`, `exterior_aircon_unit`, `modular_chainlink_fence`, `security_camera_01` and `wooden_ladder` (these two not opened) |

**Phones never load these models.** They get small pictures made from them, so only the pictures need to be in the repository.

### Dropped, and why

| Set | Why |
| --- | --- |
| Kenney Furniture Kit, KayKit, Quaternius houses and props | Clean, simple toy shapes. Good for a plain look, but not beside a worn wooden table. They're the backup if a phone ever has to draw a room live in 3D |
| Microsoft's flat emoji drawings, recolored | The flat paper look the browser game is leaving |
| Microsoft Rocketbox people (MIT) | They'd fit the light, but they'd be a second cast. Backup for Unreal only |
| Free portrait makers (Personas, Open Peeps) | Too young and cute, or black ink. Ours are better |
| `russian_food_cans_01` | Wrong country for our apartment |
| A water stain, flies and coins | The free ones are weak. Draw ours |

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

### More sounds found

These close the three gaps this page used to have: water into soil, a plastic zip bag and a yawn. Each page showed CC0. They were chosen by measuring them. The director then listened on 23 December 2026: "I'm liking them, let it ride for now". So **these are the picks**, until something better turns up. The browser game plays them ([what each sound is made from](../../Tools/prototype/web/sounds/CREDITS.md)).

| For | Take | Watch for |
| --- | --- | --- |
| Water into soil | [Watering plant](https://freesound.org/s/739415/) (om.satalkar) | Quiet, so it needs turning up |
| Soil and the soil bag | [Trowel in potting soil](https://freesound.org/s/696531/) (dhallcomposer) | |
| Pot set down | [Pot](https://freesound.org/s/488396/) (wobesound) | |
| Zip bag: seal, then handling | [Ziploc](https://freesound.org/s/215546/) (bcimmet), [bag](https://freesound.org/s/431220/) (buzzatsea) | The seal is thin little ticks |
| Jar | [Glass jar](https://freesound.org/s/838144/) (RSSC) | |
| Counting cash | [Banknotes by hand](https://freesound.org/s/538771/) (sounds-mp3) | Should be cleaner than the one in use |
| Yawn | [Male yawn](https://freesound.org/s/272030/) (aldenroth2) | |
| Tap, light switch, lock, chain | BigSoundBank [tap](https://bigsoundbank.com/faucet-3-s0652.html), [switch](https://bigsoundbank.com/switch-desk-lamp-s0036.html), [lock](https://bigsoundbank.com/interior-door-lock-s0037.html), [chain](https://bigsoundbank.com/medium-chain-1-s0360.html) | The chain is very bright |
| Marker, text ping | BigSoundBank [marker](https://bigsoundbank.com/marker-indelible-marker-s0220.html), [message](https://bigsoundbank.com/message-1-s1111.html) | |
| A heavy police knock | BigSoundBank [door knock](https://bigsoundbank.com/door-knock-s0095.html), pitched down | Mostly low, so check it on a phone |
| Lamp hum, fan, fridge | [Hum](https://bigsoundbank.com/neon-or-transformer-1-s2118.html), [fan](https://bigsoundbank.com/ventilation-2-s0174.html), [old fridge](https://freesound.org/s/753296/) (HECKFRICKER) | The hum was made on a computer, not recorded |
| Outside and next door | [Night through a window](https://bigsoundbank.com/apartment-closed-window-s2387.html), [rain on a window](https://freesound.org/s/457153/) (ckjzam), [far siren](https://freesound.org/s/568814/) (TRP), [neighbors talking](https://bigsoundbank.com/walla-group-averages-discussions-s0684.html), [steps on stairs](https://bigsoundbank.com/step-wooden-staircase-1-s3212.html) | Muffle the neighbors, so no words can be made out |

## Sound packs and music

| Item | Replaces | Style fit | Unreal versions listed | License as its page states | Credit | Public repo | Use or skip |
| --- | --- | --- | --- | --- | --- | --- | --- |
| [Kenney Interface Sounds](https://kenney.nl/assets/interface-sounds) and [UI Audio](https://kenney.nl/assets/ui-audio) | Browser: `Tap`, `Refuse`, `StepDone`, `Tally` | Clean interface clicks | Any (plain files) | "Creative Commons CC0" | No | Yes | Use |
| [100 CC0 SFX](https://opengameart.org/content/100-cc0-sfx) (rubberduck) | Browser: `Creak`, `DoorClose`, `Paper` | Recorded on a phone, so check the quality | Any | "CC0" | No | Yes | Try |
| [Sonniss GDC bundles](https://sonniss.com/gameaudiogdc/) | Pouring, bags, rain, street (not checked file by file) | Professional recordings, large | Any | "personal and commercial projects", "without attribution" | No | **No** | Later, kept outside git until the repository is private |
| [HoliznaCC0 lo-fi](https://opengameart.org/content/happy-lo-fi-lofi-collection), [second set](https://opengameart.org/content/sad-lo-fi-lofi-collectioni) | Nothing. The backup if we ever want music that isn't ours | One composer, slow and calm. Seven loops were cut and are in the preview | Any | "public domain Cc0" | No | Yes | Backup only |
| [Kevin MacLeod](https://incompetech.com/music/royalty-free/faq.html) | Radio and score | Big catalogue, no track picked | Any | "Creative Commons: By Attribution 4.0" | **Yes** | Yes, with credit | Only if a track beats ours |
| [Indie Meditations](https://opengameart.org/content/indie-meditations-free-music-pack) (YannZ) | Calm-day music | Not listened to | Any | "CC BY 4.0" | **Yes** | Yes, with credit | Maybe |

## Mechanics

| Item | What it gives | Style fit | Unreal versions listed | License as its page states | Credit | Public repo | Use or skip |
| --- | --- | --- | --- | --- | --- | --- | --- |
| [Subtitles and Closed Captions](https://dev.epicgames.com/documentation/unreal-engine/subtitles-and-closed-captions-plugin-in-unreal-engine) (Epic) | Captions, fed from our caption table | Ships with Unreal | 5.9 | Unreal's own [agreement](https://www.unrealengine.com/eula/unrealengine) | No | Nothing to commit | Try first when captions are built |
| [SettingsWidgetConstructor](https://github.com/JanSeliv/SettingsWidgetConstructor) | A settings menu built from a data table, which is our rule | Plain widgets we'd restyle | 5.2 to 5.7. 5.9 and Linux not stated | "licensed under the terms of the MIT license" | Keep the notice | Yes | Test a 5.9 Linux build before relying on it |
| [Day Sequence](https://dev.epicgames.com/documentation/unreal-engine/day-sequence-time-of-day-plugin-for-unreal-engine) (Epic) | A day and night cycle | Built for sun and sky, more than one window needs | 5.9, **Experimental** | Unreal's own agreement | No | Nothing to commit | Skip |

## Nothing free found: keep our own

- **Models:** the plant, zip bags, scale, grow lamp, phone, cash, glass jars, and a fridge, radiator, sink and front door. ([Your Fab library](#from-the-directors-fab-library) has one lab balance that could stand in for the jeweler's scale, and fridges.)
- **Effects and code:** pouring water, a phone screen, pick up and inspect, hold to pour. We write these.
- **Icons:** a weighing scale, watering can, soil bag, seed packet and mold. We draw these.

## What money would buy

*Prices seen on 23 December 2026, before tax. Nothing was bought. The pictures on these pages couldn't be opened from here, so **look at them yourself before paying**, except where a row says I saw them.*

**My advice: spend $0 now.** The free set already covers the room and the street. The one thing money would clearly improve is the bud up close, because that's what this game is about.

| Item | Price | What it improves | Work it saves (my guess) | Fits the look? | License and our public repo |
| --- | --- | --- | --- | --- | --- |
| [Scanned cannabis buds](https://www.cgtrader.com/3d-models/scanned/various/marijuana-bud-01) (NatureScan) | **$24.50** for a set of three, $19 for one | Close-ups made from real buds, for the loupe, the jar and the scale | 1 to 3 days of modeling buds | Should: they're scans of the real thing | Model: no. Pictures made from it: yes |
| [Kitchen appliances](https://www.cgtrader.com/3d-models/interior/kitchen/abandoned-kitchen-appliances) (korboleevd) | **$9** | An old fridge, which nothing free covers. Also a stove, microwave and washer | Half a day | Sold as abandoned and worn | Same |
| [Old painted radiator](https://www.cgtrader.com/3d-models/interior/house-interior/old-metal-painted-radiator) (Mitrech) | **$10** | The radiator, also missing from the free set | 2 to 3 hours | Old painted metal | Same |
| **The three I'd actually recommend, if any** | **$43.50** | | | | |

Worth knowing, not worth buying now:

| Item | Price | Verdict |
| --- | --- | --- |
| [Three detailed buds](https://www.cgtrader.com/3d-models/plant/pot-plant/realistic-cannabis-buds-pack) | $55 | Also made from photos, sharper. Only if the $24.50 set isn't sharp enough |
| [Weed plant that grows, for Blender](https://cgtrader.com/3d-models/plant/pot-plant/weed-plant-growing-animation-in-blender) (Tikodev) | Free, with an account | Seedling to full plant. The model can't go in the repository, so ours is safer. Good to study |
| [Post-Soviet furniture](https://mef1sto.itch.io/post-soviet-furniture-pack-vol1) (Mef1Sto) | $12.99, or $27.99 for all five packs | Good and realistic, but glossy. Your Fab library already has what looks like the living room set |
| [Universal Animation Library 2, full version](https://quaternius.itch.io/universal-animation-library-2) | $14.99 or more | Moves for Unreal characters. CC0, so it may go in the repository. Try the free 42 first |
| [Game audio bundle](https://gamedev.tv/bundles/ovanti-2026-game-audio-bundle) (Ovani) | $30 | Not needed: you like the free sounds |
| [Low Poly Retro Apartments](https://cgtrader.com/3d-models/interior/house-interior/low-poly-retro-apartments-interiors-pack) | $99.90 | **No.** I saw it: a bright dollhouse look that clashes |
| [Synty](https://syntystore.com) city, shops, police and people packs | $19.99 to $299.99 | **No.** Cartoon shapes and strong colors, and the files must stay private |

**Not checked:** Fab prices (you'd see them signed in), TurboSquid, Sketchfab's store and Envato.

## Needs your account or your click

None of it holds anything up.

- **Freesound originals:** the full quality files need a free account. Without one there's a good preview version, which is what the browser game uses.
- **Kenney's site** doesn't let scripts download, so his packs are one click each in your browser. No account.
- **Anything on Fab or CGTrader,** even the free things.
- **OpenGameArt** asks AI agents to stay away from the whole site (its [rules for robots](https://opengameart.org/robots.txt)). That was only noticed partway: some sounds the browser game already uses came from there, and a few more files were fetched during this search. Their licenses are fine (CC0). Nothing more will be fetched, but you can download there yourself.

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

Megascans: the library has its sample scenes, but I found no single Megascans surfaces or decals. Those are [reported free on Fab again](https://digitalproduction.com/2026/11/13/quixel-megascans-free-again/) (not checked). Claiming them would be your click, and they need the private repository too.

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
