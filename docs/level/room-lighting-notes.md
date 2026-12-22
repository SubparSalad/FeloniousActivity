# Working notes: the room's lighting and effects (not a guide yet)

Notes saved while this work is paused. They become two beginner guides, a lighting plan by time of day and an effects list, both linked from `docs/README.md`; this file is then deleted. Until then it isn't linked, so `Tools/check-docs.py` will report it as a lost page. Nothing here has been tried in Unreal.

## Findings to act on

1. **The planned lamp is far too bright for the planned exposure.** The studio layout has `Closet_GrowLight` at 2500 lumens and exposure fixed at EV100 1. Worked by hand: 2500 lm from a Rect Light is about 796 cd (Epic: 1 cd is about 3.14 lm), so about 1,490 lux on the soil at the 80 cm start (73 cm from the light), against about 11 lux on the floor under the 800 lm bulb. The plant would be pure white, and it has to be read by its color.
   - Values to try: exposure Min and Max EV100 both 3, bulb 800 lm, lamp about 80 to 150 lm. They aim for a dim but walkable night room, a leaf that shows its color at 40 cm and turns harsh white below 25 cm.
   - Changing them means updating the Light rows in `docs/level/studio-layout.csv` and rerunning `Tools/make-studio-plan.py`.
2. **Week 4's sun can't turn the window orange at 6 p.m.** Its path (pitch = progress × -180) goes straight overhead, so direct sun stops coming in at about 12:15 p.m. and the sun spends the afternoon behind the building. `docs/first-ten-minutes.md` wants an orange window around 6 p.m.
   - Proposed path, for `BP_DayNight`'s `UpdateSun`, with p = Get Sun Progress: height = sin(180° × p); pitch = -60 × height; yaw = SunYaw + a sweep from one side to the other (about 70° each way).
   - Sweep direction: morning light heads toward -X (the mattress, behind the waking player, so the closet stays the brightest thing in the first frame), evening light toward +X (the closet front, the clock).
   - Color: Use Temperature on, Set Temperature = 2000 + 4500 × height, about 3950 K at 6 p.m.
   - Sun strength to try: about 400 lux, with the same exposure all day. Not checked yet.
   - Weeks 3 and 4 belong to the thread "Prepare tables and guide for first build". It has not been told about this yet.
3. **Water has no visible effect in the build weeks.** The accessibility check counts on drips and a puddle when the pot is full, and week 8 only darkens the soil. Add a pour stream, a drip and a puddle to the effects list for version one.

## Effects by version

- **Version one, build now:** lamp glow (emissive `Graybox_Emitter`, a little bloom), dust in the light (`NS_LampDust`), water stream, drip and puddle.
- **Version 5, write down and don't build:** steam and smoke (hot plate, #168) and rain on the window (#264). Version 2 has the hallway tube's slow flicker, never a strobe.

## Checked against Epic's pages (5.9 unless marked)

- Units: Point, Spot and Rect Lights take lumens; Directional Light is in lux. 1 cd is about 12.6 lm for a Point Light. ([physical units](https://dev.epicgames.com/documentation/unreal-engine/using-physical-lighting-units-in-unreal-engine))
- Equal Min and Max EV100 switches auto exposure off. Each EV step is a factor of two. Local Exposure's Highlight and Shadow Contrast usually sit between 0.6 and 1. ([auto exposure](https://dev.epicgames.com/documentation/en-us/unreal-engine/auto-exposure-in-unreal-engine))
- Lumen: walls at least 10 cm thick for software tracing; the closet's are exactly 10. Small glowing meshes light unevenly unless Emissive Light Source is ticked. ([Lumen details](https://dev.epicgames.com/documentation/en-us/unreal-engine/lumen-technical-details-in-unreal-engine))
- Low quality turns Lumen off; High aims at 60 fps on current consoles. ([Lumen performance](https://dev.epicgames.com/documentation/en-us/unreal-engine/lumen-performance-guide-for-unreal-engine))
- Sky Light Real Time Capture needs Stationary or Movable and spreads its cost over frames. ([sky lights](https://dev.epicgames.com/documentation/en-us/unreal-engine/sky-lights-in-unreal-engine))
- Set Temperature works on a Light Component. ([node](https://dev.epicgames.com/documentation/unreal-engine/BlueprintAPI/Rendering/Components/Light/SetTemperature?lang=en-US))
- Any movement of a light throws away its cached shadows, so a sun that moves every half second costs something. The page lists Linux with NVIDIA 2080 or newer and doesn't mention AMD on Linux: measure on the RX 6700 XT. ([virtual shadow maps](https://dev.epicgames.com/documentation/en-us/unreal-engine/virtual-shadow-maps-in-unreal-engine))
- Volumetric Fog is off at Low and Medium shadow quality, so use dust particles, not fog, for the light beam. ([volumetric fog](https://dev.epicgames.com/documentation/unreal-engine/volumetric-fog-in-unreal-engine?lang=en-US))
- MegaLights needs hardware ray tracing and its page is tagged experimental: leave it off. ([MegaLights](https://dev.epicgames.com/documentation/unreal-engine/megalights-in-unreal-engine?lang=en-US))
- Dust: right-click, Niagara System, New system from selected emitter(s), Hanging Particulates, +, Finish; then Shape Location, Initialize Particle and Spawn Rate. The Hanging Particulates steps are from Epic's Fortnite editor tutorial ([dust 1](https://dev.epicgames.com/documentation/fortnite/dust-tutorial-1-create-a-dust-particle-material-and-niagara-system-in-unreal-editor-for-fortnite)); the 5.8 Unreal pages show the same window with Simple Sprite Burst, and a second version of it with a Template category.

## Still unknown

- The default cube material's brightness and the Basic level's default sun strength. Both change how bright the room looks.
- How Unreal treats a movable Rect Light's size: Epic's 5.8 page says it only affects highlights.

## Next steps

1. Write a small light calculator that reads `docs/level/studio-layout.csv` and works out the brightness at the plant, floor, walls and window for each hour, with a preview picture. Use it to settle the numbers above.
2. Write the lighting plan and the effects list for a complete beginner on Linux, every click spelled out, with what each setting looks like when it's right and what couldn't be tested.
3. Update the layout's Light rows, send the week 4 sun change to the thread that owns weeks 3 and 4, link both pages, add the changelog line, delete this file, merge `main`, run `bash Tools/check-repo.sh`, open the pull request.
