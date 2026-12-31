# Audio direction: music and background sound

When each piece of music and each background sound plays, how it follows the clock, the weather and the heat, and how to put version one's part into Unreal.

**Status:** built for the PC game and waiting for its first run in Unreal. The rules for what plays when are plain C++ ([`SoundscapeModel.h`](../../Plugins/FeloniousSim/Source/FeloniousSim/Public/Audio/SoundscapeModel.h)), and [`RoomSoundsComponent`](../../Source/FeloniousActivity/Public/Audio/RoomSoundsComponent.h) plays them. Nobody has listened to it yet. The 54 background files are in `SourceArt/Audio/`, made from code for $0, and the table that runs them is [`DT_Soundscape`](../../Data/Audio/DT_Soundscape.csv). The browser game already plays a few: the hall, the street by day, the small sounds of the building and [four pieces of music](../../Tools/prototype/web/music/CREDITS.md).

## Hear it now, without Unreal

```
git lfs pull
python Tools/preview-soundscape.py
```

That plays a whole day of version one in two and a half minutes, as one WAV in `Saved/SoundPreview/`. Change a volume or an hour in the table, run it again and listen. Two more worth hearing:

```
python Tools/preview-soundscape.py --version 2 --tension 3 --from 21 --to 30 --event Heat.Patrol.Slowed@22.5
python Tools/preview-soundscape.py --version 5 --weather Storm --from 18 --to 27 --event Room.Radio.News@20 --event Power.Outage@25
```

## The five rules

1. **The building is the instrument.** You spend the whole demo in one room, so the walls, the window and the hallway do the work that a map does in other games. You should know roughly what time it is with your eyes shut.
2. **Music comes from somewhere first.** Version one has no score at all. The only music is 4C's record through the wall. A score arrives with heat in version 2, so the first music that comes from nowhere is a bad sign.
3. **Quiet is information.** Doreen's podcast stops. The record ends at ten. The power goes. Something going silent is louder than something starting.
4. **Never the only messenger.** Anything the player needs to know is also visible or written. Turn music and background off and the game still plays fairly.
5. **Never a spoiler.** Sound follows signs the player has already been shown, never the hidden heat number.

## A day in version one

| Time | The building | The street | What it tells you |
| --- | --- | --- | --- |
| 7:00 to 9:00 | Footsteps upstairs, close together. Pipes | Traffic | Morning. People are leaving for work |
| 9:00 to 17:00 | A vacuum, a TV, a door down the hall | Traffic | The long middle of the day: tend the plant, answer texts from 10:00 |
| 17:00 to 18:00 | Everyone comes home: voices, dinner, a TV | Traffic | Get ready |
| 18:00 to 22:00 | **4C puts on their record** | Thins out after 20:00 | Customers knock in these hours. The song is their cue and yours |
| 22:00 to 7:00 | The record stops. Creaks, a dog far off | A car now and then | Night. You're now the loudest thing in the building |

Under all of it, always: the room's own tone, the hallway's tube lights under the door, and the grow lamp's hum from the closet. The hum is twice as loud with the closet open, and swells for a moment as [the nudge](../demo/first-ten-minutes.md) for a player who hasn't found it.

One-shots (pipes, steps, creaks) come at random gaps set in the table, never the same take twice in a row. In a 15-minute day you hear about fifteen of them.

## Weather (version 5, #264)

| Weather | Adds | Changes |
| --- | --- | --- |
| Dry | Nothing | |
| Rain | Light rain on the window | Fades in over 15 seconds |
| Storm | Heavy rain, wind in the bad window frame, thunder far off | The flash comes first and the thunder two to four seconds later |

**Sirens** are somebody else's night. They're far away, they come at random, and they never mean you. If a siren ever tracked the player's heat, every siren would become a warning.

**An outage** (#298) cuts every row whose `bNeedsPower` is True in the same instant: the lamp, the fan, the fridge, the radio, the hallway, 4C's record, Doreen's podcast. What's left is the street and your own room, which you've never heard before.

## Heat (version 2)

The server sends each PC one small number, the **tension step**, never the heat. It only goes up after the player has been shown a sign, and it comes down at a morning once the heat behind it has faded, when the day's summary says things have cooled off.

| Step | The sign you were already shown | What changes at night (22:00 to 6:00) |
| --- | --- | --- |
| 0 | None | No score |
| 1 | A neighbor said something | A low D, breathing |
| 2 | The inspection notice, or the flyer in the lobby | Adds a muted low string, like someone trying to stay calm. **Evenings:** the voices through the wall drop to half. They're listening |
| 3 | A patrol car slowed outside | Adds glass, and the game's theme far away. A car idles at the curb, and it's there if you look out of the window |

Each layer fades over 12 seconds, and the layers have different lengths on purpose, so the mix doesn't repeat while you're in it.

**Moments:**

- **A patrol slows** (`Heat.Patrol.Slowed`): the car passes the window with its lights on the ceiling.
- **Doreen notices** (any `Heat.Noticed` event, while her podcast is on from 14:15 to 21:00): it stops within half a second and stays off for 20 seconds (`HushedBy` and `HushSeconds` in the table), along with the darkened peephole from [neighbors who remember](../mechanics/03-the-grapevine.md).
- **The police knock** (`Heat.Knock.Police`): the knock, then one low hit, then a radio crackling behind the door. Customers' knocks never get the hit, so the game never cries wolf. After the hit there's **no music for the thirty seconds of hiding**. You need to hear the hallway.

## The theme

Four notes that climb and don't quite arrive: **C, D, up to A, back to G**. Every score piece is that tune in a different mood. It only resolves, down to F, if you move up and out.

| Piece | When | Version |
| --- | --- | --- |
| Tense, three layers | Nights, by tension step | 2 |
| Knock sting (5 s) | The police knock | 2 |
| Caught (22 s) | The caught ending (#274). The theme, played by something heavy | 2 |
| Calm day | A daytime pass at step 0, then four to seven minutes of rest | 5 |
| Day summary (10 s) | The numbers come up. The same tune for a good day and a bad one | 5 |
| Closing (39 s) | The closing scene at the window (#278), from its first line. Stops on a question. Also under the last moment of the still-here ending, because the tune only lands if you move out | 6 |
| Moved up (29 s) | The end card, with a band behind it. The tune lands | 6 |
| Evicted (27 s) | The keys go back. One piano, in minor, and it falls | 6 |

## The radio (version 5, #170)

"It gets two stations. One is news. The other is also news, but angrier." That stays true by day. The angrier station plays the same jingle, faster, with more drums. **After ten at night both run out of news and play records**, which keeps the joke and gives the player real music to work to:

| Station | 6:00 to 22:00 | 22:00 to 2:00 | 2:00 to 6:00 |
| --- | --- | --- | --- |
| News | News bed | *Calder Street, After Rain*, slow soul | *Third Shift*, a minor blues for piano trio |
| News, angrier | The same bed, angrier | *Rent Is Due*, a dusty beat | *Rent Is Due* |

*Calder Street, After Rain* is the song 4C has been playing through the wall since version one. The radio is the first time you hear it properly.

Every song is original and made for the game: no real songs, artists or stations. The newsreaders need voices, which aren't made yet; their prompts are in [music and ambience prompts](../../SourceArt/prompts/music-and-ambience.md).

What they say, how the news picks its stories and what it never says is in [the radio](radio.md).

## The mix

- **Files are all equally loud** (loops and music average -23 LUFS, one-shots peak at -20). The balance is only in the table's `Volume` column, from 0 to 1.
- **Hands first.** With version one's volumes, everything in the background together averages about -35 LUFS, some 15 dB under a snip or a knock.
- **Groups.** Every row belongs to one of the five volume sliders. Here that's Background and Music, plus one Cue: the patrol car.
- **Distance.** Walls, windows and ceilings are heard from anywhere in the room. A row with `bUpClose` fades as you walk away, so the lamp leads you to the closet. So do the sounds of your hands, but a buzz or a knock carries through the whole room.
- **Cues duck the rest.** While a phone buzz or a knock plays, music and background drop to about 40% and come back over a second and a half.
- **The score and the radio never play together.** The radio wins, except at step 3, when the score does.

## The sounds of your hands

[`DT_HandSounds`](../../Data/Audio/DT_HandSounds.csv) has a row for everything you do that makes a sound: the switch, the doors, the can, the seeds, the scissors, the scale, the bags, the jar and the phone. A row that has a caption has the caption's name, so [the captions](../demo/settings-and-accessibility.md) find it.

- **A new sound for an action is one row and one line.** Where the change shows on every PC, such as in an `OnRep_` function: `RoomSounds::Play(this, TEXT("Snip"), GetActorLocation());`
- **Picking up and putting down** look for the thing's own row first, such as `PickUp_WateringCan`, and use `PickUp` or `PutDown` for the rest.
- **Several takes** never play the same one twice in a row.

## Recordings

Recordings stay out of the repository. On a computer that has them, they go in `LocalAudio/Room/`, and each one plays in place of the code-made sound of the same name. `SW_Snip_01.wav` to `SW_Snip_04.wav` replace the scissors, with as many takes as there are files. Take a file out and the game's own sound is back.

- Quiet before a short sound is skipped, so your hands never feel late.
- `python3 Tools/wall-song.py` makes 4C's record from recorded songs, through the same wall as the code-made one.
- A file in `LocalAudio/Room/set-aside/` isn't played.

## How it gets into Unreal

A script does all of it, with the editor closed and the C++ built:

```bash
bash -c '~/UnrealEngine/5.9/Engine/Binaries/Linux/UnrealEditor-Cmd $PWD/FeloniousActivity.uproject -ExecutePythonScript=$PWD/Tools/build-sounds.py -nullrhi -unattended'
```

It imports version one's sounds, sets the loops, makes the five volume groups in `Content/FeloniousActivity/Audio/Classes/`, puts every sound in its group, and imports `DT_Soundscape`, `DT_HandSounds` and `DT_SoundRules`. Run it again after changing a sound or a table.

The places in the `Place` column are the names of things in [the room's layout](../level/studio-layout.csv), which the level script puts on each thing as a tag.

**Try it:**

1. Press the `` ` `` key in the demo room and type `fa.Sounds`. It lists what plays now, what you heard last, and anything that is silent and why. `fa.Sounds Snip` plays one row.
2. Set `RealMinutesPerGameDay` to 3, reimport `DT_GameRules`, press **Play** and stand still for a day. Say the time out loud when you think it's evening, then look at the clock.
3. Set it back to 15. Play one real day with the hands-on sounds. If you ever think "that's loud" about the background, halve that row's `Volume` and reimport.
4. Walk to the closet with your eyes shut. The hum should lead you there.
5. **Two players** (Number of Players 2, Play As Listen Server): both windows change to evening at the same moment. The creaks and pipes come at different times in each window, and that's fine: nobody has to agree on a creak.

**Done when:**

- [ ] With your eyes shut you can tell morning, evening and night apart
- [ ] The record starts with the first possible knock and stops at ten
- [ ] A phone buzz is never missed under the record
- [ ] No click, gap or obvious repeat in ten minutes of standing still
- [ ] With Music and Room and street at 0, you miss nothing you needed

## Two players and the server

Sound is only a look, so each PC plays its own from things it already has: the clock, the weather, the power, the tension step and events every player gets. The server never picks a creak. The tension step is the one new thing it sends, and since it only follows signs already shown, a cheat that reads it learns nothing.

Somebody who joins, or loads a save, is told of every change there ever was in one go. So for the first two seconds in the room no sound of hands is heard, only the room itself.

## Events this page adds

Most `StartsOn` names already exist in the story and heat tables. These four are new and need raising when their feature is built: `Room.Summary.Opened`, `Room.Radio.News`, `Room.Radio.NewsAngrier` and `Room.EndCard.MoveUp`.

## Choices to check with your ears

Nobody has listened to these files yet. They were checked by measurement: loudness against a second tool, no click where a loop repeats, the notes of each song against its chords, and enough sound in the range small speakers can play. Whether they're *pleasant* is your call. Three assumptions to confirm:

- There's a floor above 4B, for the footsteps.
- 4C plays the same record every evening. It's a character note and a clock, but it could grate. If it does, lower `Neighbor4C` or give it every other evening off.
- Both radio stations play records after ten.

## Changing a sound

| You want | Do this |
| --- | --- |
| A different volume, hour or gap | Edit `DT_Soundscape`, or `DT_HandSounds` for your hands, then run `Tools/build-sounds.py` |
| A different recipe | Ask Claude to change it in `Tools/make-ambience.py` or `Tools/make-music.py`, then run it with part of the name: `python Tools/make-music.py CalmDay` |
| A new sound | Ask Claude for a recipe and a row. `python3 Tools/check-data.py` complains if a file has no row or a row has no file |
| Something better than code can make | [Music and ambience prompts](../../SourceArt/prompts/music-and-ambience.md), once paid generation is approved |

## Content rules

Checked against [the content rules](../content-rules.md): no real songs, artists, stations or agencies (6), the police radio has no words and the patrol behaves like any news report's (10), nothing here rewards using product (3), and the newsreaders will be adults (5).
