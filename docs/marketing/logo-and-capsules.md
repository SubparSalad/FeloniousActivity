# Logo and store art: the blinds is the logo

Four ideas were drawn for the game's logo, each with the pictures Steam asks for. **Idea 4, the blinds, is the logo,** picked on 23 December 2026. The other three are kept as a record. **These are drafts, not final art.** Nothing here has gone to Steam.

![The four ideas under each other: the peephole, the chain, the case file and the blinds, then all four at the smallest size Steam uses](store-art/compare.png)

| | What it says | What's good | What's weak |
| --- | --- | --- | --- |
| **1. [The peephole](store-art/not-chosen/peephole.png)** | You, looking out. Somebody is about to knock. | The idea sits in the name itself: the O is the peephole. It's the easiest to read when tiny, and the icon still shows a hat at 32 pixels. The first screenshot and the trailer start with the same view | It's dark, and so is Steam's page |
| **2. [The chain](store-art/not-chosen/chain.png)** | The door between you, as far as it goes. | The most tension in one picture, and it's how you sell in the game | The gap breaks the name into four pieces. Someone new may read "felo nious" |
| **3. [The case file](store-art/not-chosen/case-file.png)** | What they have on you so far. | The only light one, so it stands out most in a list. It shows what no other game leads with: the case | A stamp and red string are familiar from detective games. It says nothing about your room |
| **4. [The blinds](store-art/blinds.png)** | Them, looking in. You, looking back. | The boldest colors, and an eye is hard to scroll past | Red and blue letters are the hardest to read when tiny. It could be a thriller about anything |

**You picked 4, the blinds.** Before the pick, Claude suggested the peephole, with the case file as a second picture to swap in later and compare visits. That swap can still be tried later.

**To change the pick:** tell Claude a number. Mixing works too, such as *"the logo of 4 with the picture of 3"*.

## What Steam asks for

Read on [Steam's own pages](https://partner.steamgames.com/doc/store/assets/standard?language=english) on 22 December 2026. The copies we could read were up to ten weeks old, so check once more before uploading.

| File | Size | Where it shows | Drawn? |
| --- | --- | --- | --- |
| `main` | 1232 x 706 | The big rotating picture on the front page | Yes |
| `header` | 920 x 430 | The top of the game's page | Yes |
| `small` | 462 x 174 | Search and lists. Steam shrinks it to 184 x 69 and 120 x 45 | Yes |
| `vertical` | 748 x 896 | Seasonal sales | Yes |
| `icon` | 512 x 512 | The desktop shortcut | Yes |
| `app-icon` | 184 x 184, JPG | The library's list, chat and notifications | Yes, made from `icon` |
| `logo` | 1280 wide | On top of the library picture, see-through around it | Yes |
| `library-capsule` | 600 x 900 | The tall picture in a player's library | Yes, for the blinds only |
| `library-hero` | 3840 x 1240 | The wide picture above the game in the library, with no words on it | Yes, for the blinds only |
| `page-background` | 1438 x 810 | Behind the store page, very dark so the text stays readable | Yes, for the blinds only |

The rules that shape them, from [Steam's asset rules](https://partner.steamgames.com/doc/store/assets/rules?language=english) and our [age ratings research](../research/age-ratings-and-stores.md#the-steam-page):

- **Only the game's name.** No tagline, no quotes, no "wishlist now". So the case file's power bill has gray lines instead of words, and the nameplates on the peephole's hallway doors are blank.
- **Fine for a 13-year-old.** No plant, no product, nobody using anything, no weapon. The blinds shows an eye and two fingers, and the deputy in two of the other ideas has a hat, a star and a belt.
- **Nothing real.** The star has no words on it and belongs to no real police force.
- **Readable at the smallest size.** The script measures it. For the hardest letter of each at 120 x 45, against the 4.5 this project asks of all its words:

| Idea | Contrast |
| --- | --- |
| The peephole | 10.2 |
| The chain | 10.6, but the gap in the name costs more than that number shows |
| The case file | 5.6 |
| The blinds | 4.9 |

## After the pick

1. Every size Steam asks for is drawn. The logo is on the [title screen's plan](../guides/demo-screens/title.md) and the [trailer's title cards](trailer.md#the-two-title-cards). **The three ideas you didn't pick are kept** in [`store-art/not-chosen/`](store-art/not-chosen/README.md), and their fonts in `SourceArt/Marketing/Fonts/not-chosen/`, so you can come back to them.
2. These drafts are good enough for a devlog or a page for friends. For the real Steam page, the [store page draft](steam-store-page.md#capsule-art-brief) still suggests a human artist finishing the main picture. That costs money, so it's your call, and later.
3. **Say how they were made.** A script that Claude wrote drew these. If any of them goes on Steam, the [AI disclosure](steam-store-page.md#ai-disclosure) has to say so.
4. **Check the logo, not only the name.** The trademark search planned before the page goes up should look at pictures too. Other games on Steam use a peephole, and nobody has compared the blinds with other games' logos yet.

## The website's tab icon

![The icon large, in a light and a dark browser tab, pixel by pixel at 16 and 32 pixels, and on a phone](favicon.png)

The small picture in the browser's tab (the favicon) is the blinds made simpler. The two fingers and most of the slats are gone, because at 16 pixels they turn to mush. What's left is the eye, a lit slat above and below it, and red and blue light from the sides. `python3 Tools/make-favicon.py --set` draws it and makes every file the website needs in `Saved/Favicon/`. The picks are in [the website icon's list](../to-review/favicon.md).

## Change something

Tell Claude what to change, such as *"make the eye bigger"* or *"less red"*. The drawings are made by [`Tools/make-store-art.py`](../../Tools/make-store-art.py), so every size changes together:

```text
python3 Tools/make-store-art.py --png
```

It draws the vector files in `docs/marketing/store-art/` (the blinds in `blinds/`, the rest in `not-chosen/`), the pictures on this page, and a PNG of everything at Steam's sizes in `Saved/StoreArt/`, which stays on your PC. It needs `python-fonttools` and `chromium`, both from `pacman`, and takes about 20 seconds.

**The colors** are the [style guide's](../look/visual-style.md), plus a stronger red and blue for police lights. Those two are only for store art.

**The fonts** are all free to use for a logo that's sold, with no credit needed ([the license's own answers](https://openfontlicense.org/ofl-faq/), 1.1). Each is in `SourceArt/Marketing/Fonts/` with its license (the three for the ideas not chosen are in its `not-chosen` folder), and none of them ships in the game:

| Idea | Font |
| --- | --- |
| The peephole | [League Spartan](https://github.com/google/fonts/tree/main/ofl/leaguespartan) |
| The chain | [Anton](https://github.com/google/fonts/tree/main/ofl/anton) |
| The case file | [Alfa Slab One](https://github.com/google/fonts/tree/main/ofl/alfaslabone) |
| The blinds | [Archivo](https://github.com/google/fonts/tree/main/ofl/archivo) |
