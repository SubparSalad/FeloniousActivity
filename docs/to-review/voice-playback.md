# Choices made: playing recorded voices (24 December 2026)

| Choice | Picked | Why | The other way |
| --- | --- | --- | --- |
| How a line finds its sound | A naming rule: `<Speaker>/<line name>.wav` | A new recording needs no table row, and it's how the files are already named | A table with one row per line, which could give one recording to two lines |
| Where the files sit | `LocalAudio/Voice/` in the project folder, ignored by Git | The recordings stay out of the public repository, and the editor doesn't try to import them | Imported as Unreal assets under `Content/`, which packaged builds need once you say the audio may be public |
| Loud and where from | Plain sound in both ears, at the volume the caller passes | No screen or door actor exists yet to place it on | Comes from the door or the phone in the room |
| A new line while one plays | It cuts the old one off; a line with no recording leaves it playing | Two voices at once are hard to follow | Queue them one after another |
