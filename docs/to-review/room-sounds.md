# Choices to review: the room's sounds

Picked while building the sounds, so that nothing had to wait. Each is easy to change.

| Choice | Picked | Why | The other option |
| --- | --- | --- | --- |
| Recorded sounds or the ones made from code | A recording plays wherever this computer has one. The game's own sound plays everywhere else | The recordings can't go in the repository, and the game must not be silent without them | Only the code-made sounds, until each recording has been listened to |
| The hallway recording | Set aside, in `LocalAudio/Room/set-aside/` | It has one loud bang, 20 dB over the rest. In a 22-second loop you'd hear the same bang three times a minute | Cut the bang out and use the rest |
| 4C's record | The two recorded songs, one after the other, through the wall: almost four minutes before it repeats | The code-made song repeats much sooner | The code-made one: take `SW_Music_Neighbor4C_Loop.wav` out of `LocalAudio/Room/` |
| Takes of a sound | Picked in code, never the same one twice in a row | One rule for both kinds of sound, and it can be tested | A MetaSound for each sound, made by hand in the editor |
| Quieter under a buzz or a knock | The player turns music and background down to 40% itself | It leaves the settings screen's sliders alone | Unreal's Sound Mix, made by hand |
| Sounds that don't exist yet | Putting the watering can down borrows the toolbox, and most things use the stash's sound when picked up or put down | They're close, and new sounds cost credits | Record or make a sound for each |
| How far you hear things | Walls and street everywhere in the room, the lamp and your hands from close by | The lamp should lead you to the closet with your eyes shut | One distance for all |

**What only ears can judge:** whether the sounds are pleasant, whether the recorded knocks are loud enough, and whether 4C's songs grate after a week. Type `fa.Sounds` in the demo room to see which file you just heard.
