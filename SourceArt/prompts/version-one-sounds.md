# Version one sounds: prompts for ElevenLabs

Version one already has free placeholder sounds, made by `Tools/make-placeholder-sounds.py`. These prompts are for when you want better takes from ElevenLabs. They follow the [Generated art and sound plan](https://claude.ai/artifact/1BUEazXGHSdCpEDwD9VEwt): one sound space for every prompt, no brands, no real people, and nothing that works as real-world instructions.

**Before any of these are run:**

- Your ElevenLabs account must be on a paid plan. Free carries no commercial license, so nothing made on it can go in the game. The account was still on Free on 21 December 2026.
- Switch this repository to private before the first ElevenLabs file is committed (the plan's rule for generated files).
- Each run gets a row in [`../asset-log.csv`](../asset-log.csv): file, model, prompt, date, plan and generation ID.

## Cost

11 prompts at 4 takes each is about 4,400 credits. That's an estimate from the plan's measured rate of about 100 credits a take, which fits easily in ElevenLabs Starter's 30,000 monthly credits. Starter was $1 for the first month and $6 a month after on 21 December 2026, so subscribe, generate, keep the best take of each, and cancel. Files made during a paid month stay licensed after you cancel.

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

## Checking a take

- Listen to it next to the placeholder in the editor's Content Browser (hover and click the play button).
- Play it ten times in a row in game. If it grates, keep a second take and let a MetaSound pick one at random.
- Cut silence from the start, so the sound lands on the action.
