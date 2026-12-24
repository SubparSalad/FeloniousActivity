# To review: the packaging scripts

| Choice | Picked | Why | The other way |
| --- | --- | --- | --- |
| Packaging where HOME isn't set and no builds folder is named | **Stop before Unreal starts and say to set `BUILDS_DIR`** | It's what the scripts already do for Unreal's folder, and builds are too big to put in a guessed place. It hardly happens on a normal PC | **Look the home folder up in the system's user list** and package into `Dev/Builds` there |
