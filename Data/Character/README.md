# Character data

The tables behind character creation: everything a player can pick for their character, as CSV files that Unreal imports as data tables. Nothing here is in the game yet. The first version of the creator arrives with demo version 5 (stage 3) and the full creator with version 6. Until then everyone plays Ash, the name in the `Player` row of [`Data/Story/DT_Characters.csv`](../Story/DT_Characters.csv).

The design, with the reasoning, the art pipeline and the costs, is the [character creation design](https://claude.ai/artifact/SCpM5RJLNjG3r4ep1rGCm9) (private to the project's owner). When the two disagree, the design doc wins and this folder is updated to match.

## What's here

| File | What it holds | Rows in version 5 | Rows in version 6 |
| --- | --- | --- | --- |
| [DT_CreatorRules.csv](DT_CreatorRules.csv) | One row per preset in `DT_GameRules`: whether the card shows, the defaults for a new character, name length, height range and voice pitch | `VersionOne` (no card), `FullDemo`, `FullGame` | |
| [DT_PronounSets.csv](DT_PronounSets.csv) | they/them, she/her and he/him, with every form the dialogue fills in | 3 | Custom pronouns are typed by the player |
| [DT_LookPresets.csv](DT_LookPresets.csv) | The six starting looks: body, face, hair, clothes, colors and shape, each with a name and no gender | 6 | |
| [DT_AppearanceParts.csv](DT_AppearanceParts.csv) | Every piece a character is made of or wears, one slot each: body, head, hair, facial hair, brows, top, bottom, shoes, glasses | 31 | 11 more |
| [DT_AppearanceColors.csv](DT_AppearanceColors.csv) | Swatches: 12 skin tones, hair colors, eye colors and clothing colors | 39 | 4 dyed hair colors and 2 eye colors |
| [DT_VoiceSets.csv](DT_VoiceSets.csv) | The player's voices, by sound, with the voice card each was designed from | 3 | 1 more |
| [DT_BodySliders.csv](DT_BodySliders.csv) | The body and face sliders and the words at each end | none | 4 body, 8 face |

The C++ row structs are in [row-structs.md](../row-structs.md#charactercharacterrowsh), and `python3 Tools/check-data.py` checks these tables with the rest.

## How the creator uses them

- **A new game** reads the `DT_CreatorRules` row with the same name as the game's preset in `DT_GameRules`. With `bShowCreator` False, nobody sees the card and everyone is the default character.
- **The card** starts from `DefaultLook`, `DefaultPronouns` and `DefaultVoice`, and the name from `DT_Characters`. Looks, voice and pronouns are three separate choices: picking one never changes another.
- **A look** is a row of `DT_LookPresets`. In version 5 the game shows its `CombinedMesh` and colors it from its color columns. From version 6 the game builds the look from its parts with Mutable, and the player can change each part, color and slider.
- **Parts** share one skeleton. A part's `ColorPalette` says which swatches recolor it: body and head follow the one skin tone, and hair, facial hair and brows follow the one hair color.
- **Height** is a slider position from 0 to 1. The game turns it into centimeters with `HeightMinCm` and `HeightMaxCm` and scales the whole skeleton by height divided by `BaseHeightCm`. The collision capsule and reach never change.
- **Asset paths** in `Mesh`, `CombinedMesh` and `VoiceAsset` say where each asset goes when it is made. Until an asset exists, its slot shows a gray box.

## The character profile

The game saves and shares a character as one small profile, about 100 bytes. Claude writes it as C++ when the card is built:

| Field | Holds |
| --- | --- |
| `Name` | What the player typed |
| `Pronouns` | A row of `DT_PronounSets`, or `Custom` |
| `CustomPronouns` | The five forms the player typed and the plural-verbs switch, when `Pronouns` is `Custom` |
| `Look` | The row of `DT_LookPresets` it started from |
| `Parts` | One row of `DT_AppearanceParts` per slot, or None for hair, facial hair and glasses |
| `Colors` | Skin tone, hair color, eye color, and a clothing color per worn piece, as rows of `DT_AppearanceColors` |
| `Sliders` | Slider name to position, from 0 to 1 |
| `Voice` and `VoicePitch` | A row of `DT_VoiceSets`, and a position from 0 to 1 |
| `ProfileVersion` | Raised when a field's meaning changes, so older profiles can be upgraded |

The profile holds row names and positions, never asset paths or centimeters, so retuning a range or adding rows never breaks a saved character. A row that is later removed falls back to the slot's part in the default look.

It is saved in the player's own character file, so a player can bring a character into a friend's world. Anything that changes play, such as background, perks, flaws, skills and clothes bought with game money, is saved in the world save on the server instead. In co-op the server checks a joining player's profile once (every row exists in this build, sliders between 0 and 1, the name passes the name rules) and puts it on that player's `PlayerState`, and every machine builds the character from it.

## Names

- `NameMinLength` to `NameMaxLength` characters, 1 to 16 today.
- The same block list as product names (version one, feature 10), plus slurs.
- Only letters, spaces, hyphens and apostrophes the game font can draw.
- The server checks the name, not the player's screen.

## Pronouns in dialogue

Lines speak to the player as "you" and use `{PlayerName}`, so solo dialogue needs no pronouns. When a line talks about another player, as in co-op, it uses the about tokens: `{AboutName}`, `{AboutThey}`, `{AboutThem}`, `{AboutTheir}`, `{AboutTheirs}`, `{AboutThemself}` and the verb helpers `{AboutIs}`, `{AboutWas}` and `{AboutHas}`. They are added to `Data/Story/Tokens.csv` with the first line that uses one, because the story check warns about tokens no line uses.

Three writing rules keep every pronoun set grammatical: start a sentence with the name, never a pronoun token; after a pronoun token use past tense or a verb helper; and no contractions after a pronoun token. "{AboutName} let me in last night. tell {AboutThem} thanks" works for every player.

For other languages, `TextGender` and `bPluralVerbs` feed Unreal's gender and plural forms. Custom pronouns are English only.

## Voices

The player's voice is short sounds, never lines: the player's dialogue stays as text choices. Each voice set holds 15 efforts, each a sound wave with 2 or 3 takes:

`Sigh`, `Yawn`, `Cough`, `ClearThroat`, `Breath`, `LiftShort`, `LiftLong`, `PainLight`, `PainSharp`, `Relief`, `Startle`, `Hmm`, `LaughShort`, `Tsk` and `WakeUp`.

Voices are made with ElevenLabs voice design from the `VoiceCard`, during a paid month (the free plan has no commercial license). A voice card always says the voice is an adult and never names or imitates a real person, and the data check refuses one that doesn't say "adult". From version 6 the pitch slider moves a voice up to `VoicePitchMaxSemitones` up or down in MetaSounds.

## Changing a table

1. Edit the CSV here, in a text editor or LibreOffice Calc (save as CSV, UTF-8, commas, and leave **Detect special numbers** unticked when it opens, or a color such as `6E4431` becomes a number: [the clicks](../../docs/guides/changing-numbers.md#with-a-spreadsheet)).
2. Run `python3 Tools/check-data.py`. It says which row and column is wrong and how to fix it.
3. In Unreal, right-click the table and choose **Reimport**.

Colors are six sRGB hex digits without `#`, such as `8D5524`. The skin tones are a placeholder ramp from light to deep: tune them by eye under the studio's lamp light in the art plan's style test, and keep them in order.

## Importing into Unreal

Once the row structs from [row-structs.md](../row-structs.md#charactercharacterrowsh) are compiled, import each CSV into `Content/FeloniousActivity/Data/Character/` as described in [Data/README.md](../README.md#import-a-table-into-unreal):

| CSV | Row struct |
| --- | --- |
| `DT_CreatorRules` | `CreatorRulesRow` |
| `DT_PronounSets` | `PronounSetRow` |
| `DT_LookPresets` | `LookPresetRow` |
| `DT_AppearanceParts` | `AppearancePartRow` |
| `DT_AppearanceColors` | `AppearanceColorRow` |
| `DT_VoiceSets` | `VoiceSetRow` |
| `DT_BodySliders` | `BodySliderRow` |

## Content rules

These tables follow [docs/content-rules.md](../../docs/content-rules.md), and the data check enforces what it can:

- **Adults only (rule 5).** There is no age slider and no eye-size slider. Height starts at 160 cm, and the check refuses a `HeightMinCm` below 150. Every face is generated at an adult age, and every voice card says "adult".
- **Looks never pay.** No look, body, skin tone or pronoun changes a stat, a price, reach, the collision capsule or how anyone treats the character.
- **No labels by gender.** Looks have names, voices are named by how they sound, and every piece of clothing fits every body.
- **Nobody comments on the character's body, skin or gender.** Dialogue uses the name and pronoun tokens only.
- **Invented brands only (rule 6)** on any clothing, once clothes carry logos.
