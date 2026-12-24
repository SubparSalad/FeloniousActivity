# Where the lamp stops

For us to go through at the end. Both are easy to change (`FGame::MoveLamp` in `Tools/prototype/core/Game.cpp`).

| Choice | Picked | Why | The other option |
| --- | --- | --- | --- |
| How low the lamp goes over a plant | Down to the top of the plant, a gap of 0 cm | Leaves burning from a lamp held too close still happens, and nothing about light changes | Stop a few cm higher |
| A plant that grows up into the lamp | The lamp stays put and the gap reads 0 cm until you move it | Raising it for you would take the job of minding the lamp away | The lamp rides up with the plant |
