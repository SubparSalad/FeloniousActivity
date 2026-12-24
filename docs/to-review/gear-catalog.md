# To review: gear catalogue

Picks made without asking, on 24 December 2026. Each is easy to change.

| The choice | What I picked | Why | The other option |
| --- | --- | --- | --- |
| What "create items" means | Data rows for more grow gear, with specs, prices and a shop line | Everything later, pictures and models included, starts from the data | Pictures or 3D models of each item (a follow-up) |
| Where they live | A table of their own, `DT_GearCatalog`, read by nothing | No balance, save or download change, and no clash with the lamps jobs | Rows straight in `DT_Equipment` |
| Prices | The middle of the shop range, scaled for tents, pots, soil and air gear to fit what the game already sells | The game's prices already sit at shop prices | One flat factor for everything |
| Where shop prices cross | A bigger size costs at least $1 more than the smaller one | A 38 L pot cheaper than a 26 L one reads as a mistake | Keep the raw shop prices |
| Weak prices | Kept where one real listing or sale price was found; left out where none was | Stick to fact | Guess the missing ones |
| Brands | The game's own made-up shop brands | No real brands or trademarks | No brand at all |
| Left out | Extraction and pressing gear, and carbon dioxide gear | Neither is needed to grow the demo's plant | Add CO2 gear later |
