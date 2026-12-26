# To review: real assets for the PC game

Picked on 26 December 2026, after the director said "pick all assets you think would be good to use". The director then said yes to the download. The sets below are in `Content/FeloniousActivity/Art`, not yet placed in any level. All free.

**Picked:** one photo-real, worn set from Poly Haven and ambientCG (CC0, no account, no credit owed, may sit in the public repo).
**Why:** one scanned style that suits the dark room. **The other option:** mix in the simpler Sketchfab and Fab models.
**To change it:** swap one name below before or after the import.

| Set | Size | Names |
| --- | --- | --- |
| Room (2K textures) | 114 MB | vintage_day_bed, wooden_table_02, painted_wooden_chair_02, pull_chain_light_socket, desk_lamp_arm_01, lightbulb_01, cardboard_box_01, Television_01, boombox, worn_metal_rack, mounted_fluorescent_lights, planter_pot_clay, compost_bag_02, watering_can_metal_01, seeding_tray_01, weathered_brown_planks; ambientCG PaintedPlaster017 |
| City block (1K textures) | 52 MB | modular_urban_apartments_facade, street_lamp_01, modular_chainlink_fence, modular_fire_escape, covered_car, metal_trash_can, utility_box_01; ambientCG Asphalt031, Concrete034 |

## How they came in

- One shared material for the four surfaces (`Art/Surfaces/M_Surface`), so color and brightness are numbers to turn.
- Meshes with glass or fence wire have Nanite off, because Nanite draws nothing see-through.
- The chair is 126 cm tall as made: scale it to 74% when it's placed.
- To get the originals again: `Tools/get-art.py`, then `Tools/import-art.py`. They're kept outside the repository.

## Later, with the director's accounts

Sketchfab, all CC Attribution (the credit line is the title and maker, plus "CC BY 4.0"): "Worn Red Door" (FinleySearle), "Old Blue Wardrobe" (victorllorens), "Retro-style Desk Fan" (futaba_blender), "Glass jar" (pranavchavan0937), "Cannabis Sativa plant" (zbrojmistrz), "Weed Bud" (shanti.rize).

Fab (Fab Standard License, stays out of the public repo): Megascans "Flaked Paint Wall" and "Trash Pile".

Left out: City Sample Vehicles (very large, not needed yet), cigarette_pack (check for a brand first). No good free grow tent, pocket scale or set of growth stages: keep our own.
