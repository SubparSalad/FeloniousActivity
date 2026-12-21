# Music and ambience: prompts for later

The one-room demo already has free placeholders for all of its music and background sound, made by `Tools/make-ambience.py` and `Tools/make-music.py`. These prompts are for when you want something code can't do: real voices through a wall, real rain, a real band. When each one plays is in [the audio direction](../../docs/audio/README.md).

**Nothing here has been run, and paid generation isn't approved.** Before any of it is:

- Say yes to the spending, and check the price on the day. These are longer files than the version-one sounds, so don't assume the same cost per take. Run one, look at what it used, then decide on the rest.
- The ElevenLabs account must be on a paid plan. Free carries no commercial license, so nothing made on it can go in the game.
- Switch this repository to private before the first generated file is committed.
- Each run gets a row in [`../asset-log.csv`](../asset-log.csv): file, model, prompt, date, plan and generation ID.
- Check the music model's own terms for games on Steam before using any song. Music licenses are often stricter than sound effects.

## What to replace first

Code is good at hums and bad at people. In this order:

1. **The street and the building in the evening.** Voices and traffic are where a synthetic sound gives itself away.
2. **Rain and thunder** (version 5).
3. **The three radio songs** (version 5), since the player will sit and listen to them.
4. **Leave these as they are:** the room tone, the lamp, the fan, the fridge, the hallway tubes, the outage and the three tense layers. They're hums, and the real ones sound just like that.

## Background sounds

**Model:** ElevenLabs sound effects, the newest on the day. **Takes:** 4. **Prompt influence:** about 0.5, since these are scenes and not single hits. Turn on looping where the table says so.

Every prompt ends with the same sound space: *heard from inside a small carpeted apartment, no music.*

| File it replaces | Length | Loop | Prompt |
| --- | --- | --- | --- |
| `Audio/Ambience/SW_Amb_BuildingDay_Loop` | 22 s | Yes | A quiet old apartment building on a weekday, muffled through a plaster wall: a vacuum cleaner far off, a faint television, water in a pipe, |
| `Audio/Ambience/SW_Amb_BuildingEvening_Loop` | 22 s | Yes | Neighbors at home in the evening, muffled through a plaster wall: adults talking over dinner with no words you can make out, dishes, a television, |
| `Audio/Ambience/SW_Amb_BuildingNight_Loop` | 22 s | Yes | An old apartment building asleep at 3 a.m.: near silence, a slow tick in the pipes, a very faint low hum, |
| `Audio/Ambience/SW_Amb_StreetDay_Loop` | 22 s | Yes | A small city side street by day through a closed window, soft passing cars, a distant truck, no horns, no voices, |
| `Audio/Ambience/SW_Amb_StreetNight_Loop` | 22 s | Yes | An empty small city street late at night through a closed window, a single car passing far away, faint air, |
| `Audio/Ambience/SW_Amb_RainLight_Loop` | 22 s | Yes | Light steady rain on an apartment window, small drops on glass, a slow drip on the sill, |
| `Audio/Ambience/SW_Amb_RainHeavy_Loop` | 22 s | Yes | Heavy rain driven against an old apartment window, water running down the glass, no thunder, |
| `Audio/Spots/SW_Spot_ThunderFar_01` (keep 3 takes) | 6 s | No | One long roll of distant thunder, low and soft, no crack, no rain, |
| `Audio/Spots/SW_Spot_DogFar_01` (keep 2 takes) | 3 s | No | A large dog barking three times, two blocks away at night, |
| `Audio/Spots/SW_Spot_DoorDownHall_01` (keep 2 takes) | 2 s | No | An apartment door closing at the far end of a carpeted hallway, a latch click, then quiet, no knocking, |
| `Audio/Spots/SW_Spot_StepsOverhead_01` (keep 3 takes) | 4 s | No | Slow footsteps crossing the floor of the apartment above, soft thuds through the ceiling, |
| `Audio/Spots/SW_Spot_PatrolPass_01` (keep 2 takes) | 12 s | No | A heavy sedan slowing almost to a stop outside at night, idling for a moment, then pulling away gently, no siren, |

## Voices

Invented people only, all adults, and never a voice made to sound like someone real.

| For | Length | Direction | Script |
| --- | --- | --- | --- |
| Doreen's podcast, heard through two walls | 60 s | A woman in her fifties telling a true-crime story slowly, enjoying herself. It gets muffled until only the rhythm is left, so any made-up case works | Ask Claude for a script in the game's voice when it's time |
| Radio news | 20 to 30 s a bulletin | A calm adult newsreader who has read worse | Written with the story in version 5. It can mention what the block has noticed, never what the player did |
| Radio news, angrier | The same bulletins | The same news, taken personally | The same scripts, with the adjectives changed |

## Songs

**Model:** ElevenLabs music, the newest on the day, instrumental. Make each as a full song of two to three minutes, then loop it. No artist names in a prompt, ever: they get refused, and they'd put someone else's style in your game.

| File it replaces | Prompt |
| --- | --- |
| `Audio/Music/SW_Music_Radio_SlowSoul_Loop`, and then `SW_Music_Neighbor4C_Loop` from the same recording | An original slow soul instrumental, 72 BPM in E flat major, a small late-night drawbar organ, warm electric piano, round electric bass, brushed drums, a muted trumpet melody that sounds like someone thinking about an old address. Warm vinyl recording. Loops cleanly |
| `Audio/Music/SW_Music_Radio_LateBeat_Loop` | An original dusty instrumental hip-hop beat, 80 BPM in D minor, tired swinging drums, electric piano chords with wow and flutter, deep simple bass, a short wandering keyboard lick. Unhurried, a little broke. Loops cleanly |
| `Audio/Music/SW_Music_Radio_NightTrio_Loop` | An original minor blues for a jazz piano trio, 120 BPM swing in B flat minor, walking upright bass, brushes, a sparse soft piano solo, a nearly empty bar at closing time. Loops cleanly |
| `Audio/Music/SW_Music_Radio_News_Loop` | A 20-second bed under a local radio news bulletin, 100 BPM in D minor, ticking synth pulse, short brass stabs, serious and slightly cheap. Loops cleanly |

After choosing the slow soul take, Claude makes the neighbor's version from it by running it through the same wall as the placeholder, so the player really is hearing the same record.

## The score: hire a person, or keep the code

A music generator can't be trusted to play a tune you give it, and the score is one tune. So don't prompt the score. Keep the code versions, or give a musician this:

- **The theme:** C, D, A (a long one), G (longer), in F major at a walking pace. The first two notes are a beat each, the A holds three, the G doesn't resolve.
- **Minor version** (caught, evicted): A, B flat, F, E in D minor. The same shape, starting on a darker step.
- **It resolves once,** to F, in the moving-up ending. Nowhere else.
- **Instruments:** a felt piano close up, an old electric piano, low strings, glass. No big drums, no choir.
- **The three tense layers** are 32, 24 and 40 seconds and must sound right starting at any moment over each other: low D drone, muted pulse on D, high glass on A and B flat.

## After download

Give Claude the file and its name. Claude brings it to the same loudness as the rest (loops and music average -23 LUFS, one-shots at -20), checks that a loop doesn't click where it repeats, converts it to a 48 kHz WAV and adds its row to the asset log. Then listen to it in place: `python Tools/preview-soundscape.py`.
