# Picking up: settings and pause (build queue job 11)

- **Status (31 December UTC):** done, and played in Unreal. Local branch `claude/settings-and-pause`, with prices, rent, sleep and the room sounds merged in. Not pushed.
- **Passes:** 1950 sim tests, 40 tests in Unreal, the play tests of settings, weighing, phone, door, sleep, studio, carrying, seed to jar and sounds, the two-player test, `Tools/window-test.sh` and `check-repo.sh`.
- **Where:** `UI/PlayerSettings` (plugin: keeps the settings), `Pause/` and `UI/SettingsInWorld` (game: the screens, brightness and volumes), `UI/ScreenKit` (colors and buttons).
- **After a change** to `Data/UI/DT_Settings.csv`, `DT_SettingOptions.csv`, `DT_SoundCaptions.csv` or `DT_ScreenText.csv`: run `Tools/import-screen-tables.py`.
- **Next:** hand over for `claude/combined`.
- **Not tried by anybody:** a person at the keyboard, sounds heard by ear at other volumes, a packaged build, Windows.
- **Choices:** [to review](../to-review/settings-and-pause.md).
