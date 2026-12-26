# Night sky (26 December 2026)

1. **Which sky.** Picked 40° north on a late April night: at 4:20 the Milky Way stands to the south, the Summer
   Triangle is overhead and the Big Dipper is in the north-west. Other option: a winter sky, which has Orion but a
   much fainter Milky Way (`StarHoursAt420` in `Data/World/Sky/DT_SkySettings.csv`; 5.5 is winter).
2. **The window looks south**, so the best of the sky is outside it (`NorthYaw`).
3. **The jokes:** a middle finger (Digitus Impudicus, "The Landlord's Regards"), a seven-leaf (Herba Felix) and a
   bitten doughnut with sprinkles (Torus Vigilum, "The Officer's Breakfast"). Other options: swap or add figures
   in `Tools/sky/jokes.json`.
4. **How they're found.** Stare at any constellation for 2 seconds and it draws itself with its name; at 4:20 the
   leaf shows itself. Other option: lines always on, or never.
5. **The Moon** is a thin crescent low in the east, so it doesn't wash out the Milky Way, and twice its real size
   so you can see its craters. Other option: a full Moon (`MoonLit` 1), or real size (`MoonDiameter` 0.52).
6. **Stars stop at magnitude 6**, what the best human eye sees. Other option: add fainter ones for a busier sky.
7. **The room's exposure doesn't change the sky**, so it looks the same from any level; `EngineBrightness` in
   `DT_SkySettings.csv` turns it up or down (8 now). Other option: let each level's exposure dim it.
8. **The names** under the constellations are drawn over the sky in warm yellow. Other option: no names.
9. **The days start on 10 May at 40° north**, so the Sun rises near 6 and sets near 20, as the game's rules say.
   Other option: another season or latitude (`Sky/SkyModel.h`).
10. **The weather leans gray:** about one day in four is clear, the rest cloudy, overcast, rainy or stormy. Other
    option: sunnier (`Kinds` in `Sky/SkyModel.cpp`). 
11. **Rain and fog are drawn on the sky,** so rain never falls indoors, but buildings aren't hazed and no
    drops fall in front of them. Other option: real drops and fog in the world, once the street is built.
12. **The sky outside stays at 4:20,** like the clock on the wall, and picks a clear enough night each
    time you play. Other option: follow the game's clock, with all its weather, once the lamps and
    sunlight follow it too.
