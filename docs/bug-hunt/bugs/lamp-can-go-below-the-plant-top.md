The grow lamp can be dragged down past the top of the plant. Under a plant 68 cm tall the game takes a lamp height of 63 cm
and gives the gap between the two as -5.2 cm, as if the lamp hung inside the plant. The command only keeps the height between
the lamp's lowest and highest setting (`LampMinCm` and `LampMaxCm` in `Tools/prototype/core/Game.cpp`) and never looks at the
plant. The rendered closet stops its picture of the lamp just above the top bud, so it looks right while the number under it
is wrong.

Found: 2026-12-23
Where: browser prototype
