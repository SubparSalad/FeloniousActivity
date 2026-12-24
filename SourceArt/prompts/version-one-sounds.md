# Version one sounds: prompts for ElevenLabs

Version one already has free placeholder sounds, made by `Tools/make-placeholder-sounds.py`. These prompts are for when you want better takes from ElevenLabs. They follow the [Generated art and sound plan](https://claude.ai/artifact/1BUEazXGHSdCpEDwD9VEwt): one sound space for every prompt, no brands, no real people, and nothing that works as real-world instructions.

**Before any of these are run:**

- Your ElevenLabs account must be on a paid plan. Free carries no commercial license, so nothing made on it can go in the game. The account was still on Free on 21 December 2026.
- Switch this repository to private before the first ElevenLabs file is committed (the plan's rule for generated files).
- Each run gets a row in [`../asset-log.csv`](../asset-log.csv): file, model, prompt, date, plan and generation ID.

## Cost

26 prompts at 4 takes each is about 10,400 credits: 11 for the first placeholders and 15 for the first ten minutes. That's an estimate from the plan's measured rate of about 100 credits a take, which fits in ElevenLabs Starter's 30,000 monthly credits with room for retakes. Starter was $1 for the first month and $6 a month after on 21 December 2026, so subscribe, generate, keep the best take of each, and cancel. Files made during a paid month stay licensed after you cancel.

The scale's beep stays the generated one: a synthetic beep is exactly what a real scale makes.

## Settings for every prompt

- **Model:** ElevenLabs sound effects, the newest version available on the day. Use the same version for all of them.
- **Takes:** 4. Keep the best, and keep a second one where the table asks for variations.
- **Prompt influence:** high (about 0.7), so takes stay close to the description.
- **Every prompt ends with the same sound space:** *close, small carpeted apartment, dry.*
- **After download:** convert it to a 48 kHz WAV at about the placeholders' loudness with `ffmpeg -i take.mp3 -af loudnorm=I=-20:TP=-1 -ar 48000 -ac 1 SW_Snip_01.wav`, give it the placeholder's name, and import it over the old one in Unreal.

## The prompts

| File it replaces | Length | Loop | Prompt |
| --- | --- | --- | --- |
| `UI/SW_PhoneBuzz_01` (keep 2 takes) | 1.5 s | No | A smartphone vibrating twice on a wooden table, a short buzz-buzz text alert, the phone rattling lightly against the wood, close, small carpeted apartment, dry. |
| `Growing/SW_PourWater_Loop` | 4 s | Yes | A steady stream of water pouring from a watering can spout into a plant pot full of soil, soft splashing and trickling, no music, close, small carpeted apartment, dry. |
| `Growing/SW_PourWater_Stop` | 1.5 s | No | The last few drips falling from a watering can spout into damp soil after the pouring stops, close, small carpeted apartment, dry. |
| `Growing/SW_Snip_01` (keep 3 takes) | 0.5 s | No | Small spring-loaded trimming scissors snipping through a thin green plant stem once, a crisp metal snip, close, small carpeted apartment, dry. |
| `Products/SW_Scale_Tap_01` (keep 2 takes) | 0.5 s | No | A few small dry plant buds set down gently on the metal platform of a pocket digital scale, a light tap, close, small carpeted apartment, dry. |
| `Products/SW_BagSeal_01` (keep 2 takes) | 1 s | No | Fingers pressing a small plastic zip-top bag closed, a quick run of tiny zipper clicks along the seal, close, small carpeted apartment, dry. |
| `Environment/Studio/SW_Knock_Lenny_01` | 1.5 s | No | Knuckles on a thin apartment front door, heard from inside: two knocks close together, a pause, then one firm knock. Unhurried and heavy. Close, small carpeted apartment, dry. |
| `Environment/Studio/SW_Knock_Kai_01` | 1 s | No | Knuckles on a thin apartment front door, heard from inside: three quick, slightly rushed knocks. Close, small carpeted apartment, dry. |
| `Environment/Studio/SW_Knock_Nadia_01` | 1 s | No | Knuckles on a thin apartment front door, heard from inside: three crisp, light knocks, perfectly evenly spaced. Close, small carpeted apartment, dry. |
| `Economy/SW_CashCount_01` (keep 2 takes) | 2 s | No | Counting a short stack of paper banknotes by hand, eight quick crisp flicks, then the stack tapped square on a table, close, small carpeted apartment, dry. |
| `Economy/SW_CashTake_01` | 0.6 s | No | Taking a few folded paper banknotes from someone's hand, a short paper rustle, close, small carpeted apartment, dry. |

The knocks follow the demo script: Lenny's signature "Knock knock. Knock.", Kai who knocks "like a normal person", and Nadia, exactly on time.

### The first ten minutes

These replace the sounds from [How version one teaches itself](../../docs/demo/first-ten-minutes.md). The lamp's hum is a loop and is prompted with the ambience, not here.

| File it replaces | Length | Loop | Prompt |
| --- | --- | --- | --- |
| `Environment/Studio/SW_ClosetCreak_Long` | 1.5 s | No | A small closet door on dry hinges swinging fully open with a long wooden creak, then softly bumping its stop, close, small carpeted apartment, dry. |
| `Environment/Studio/SW_ClosetCreak_Short` | 0.6 s | No | A small closet door on dry hinges drifting open a few centimetres on its own, one short quiet creak, close, small carpeted apartment, dry. |
| `Growing/SW_SoilPour` | 2 s | No | Loose potting soil poured from a paper bag into a fabric plant pot, a soft rush of soil and small clumps landing, then a last trickle, close, small carpeted apartment, dry. |
| `Growing/SW_SoilBagSlump` | 0.5 s | No | A half-full paper bag of potting soil sagging over on a wooden shelf, a soft papery thump, close, small carpeted apartment, dry. |
| `Growing/SW_SeedPat_01` (keep 2 takes) | 0.5 s | No | A fingertip pressing into soft potting soil and patting it down twice, a quiet muffled pat, close, small carpeted apartment, dry. |
| `Growing/SW_SeedPacketRattle` | 0.6 s | No | A small paper seed packet sliding a few centimetres on a wooden shelf, the seeds inside rattling lightly, close, small carpeted apartment, dry. |
| `Growing/SW_OverflowDrip` | 2 s | No | Water running out of the bottom of an overfull plant pot onto a hard floor, a short trickle, then drops falling into a small puddle, slowing down, close, small carpeted apartment, dry. |
| `Growing/SW_CanDrip` | 0.3 s | No | A single drop of water falling from a watering can spout into a puddle, one clear plink, close, small carpeted apartment, dry. |
| `Growing/SW_LampChain_Notch_01` (keep 2 takes) | 0.5 s | No | A light metal chain slipping one link over a ceiling hook, a small metallic click, a hanging lamp shade ringing faintly, close, small carpeted apartment, dry. |
| `Growing/SW_SproutCrack` | 0.4 s | No | A tiny seedling pushing up through dry potting soil, a few very small crackles and a soft crumble, close, small carpeted apartment, dry. |
| `Environment/Studio/SW_FrontDoor_Rattle_01` (keep 2 takes) | 0.5 s | No | An apartment front door rattling in its frame after a hard knock, the loose latch chattering against the strike plate, heard from inside, close, small carpeted apartment, dry. |
| `Environment/Studio/SW_FrontDoor_Open` | 0.8 s | No | An apartment front door handle turning, the latch clicking open, and the door starting to swing with a short hinge creak, heard from inside, close, small carpeted apartment, dry. |
| `Environment/Studio/SW_DoorChain_Clank` | 0.7 s | No | An apartment door pulled open until its security chain snaps taut, the chain links rattling and one hard metal clank, close, small carpeted apartment, dry. |
| `Environment/Studio/SW_FrontDoor_Close` | 0.8 s | No | An apartment front door pushed shut, a solid wooden thud and the latch clicking into place, heard from inside, close, small carpeted apartment, dry. |
| `Characters/Player/SW_Yawn_01` (keep 2 takes) | 2.5 s | No | One adult with a mid-range voice yawning: a long breath in with the mouth wide open, then a relaxed sigh that trails off, no words, close, small carpeted apartment, dry. |

For the yawn, keep a take whose voice could belong to anyone: Ash has no set gender, and character creation (stage 3) is where the player picks a voice.

## Checking a take

- Listen to it next to the placeholder in the editor's Content Browser (hover and click the play button).
- Play it ten times in a row in game. If it grates, keep a second take and let a MetaSound pick one at random.
- Cut silence from the start, so the sound lands on the action.
