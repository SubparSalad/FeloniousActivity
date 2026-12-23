# To review: the browser game's graphics

The look and how it is made are in the [style guide](../visual-style.md#the-browser-games-pictures). These are the choices made on the way. Work carries on with the picks, so nothing here waits, except where it says **needs your yes**.

| Choice | Picked | Why | The other way |
| --- | --- | --- | --- |
| How to get rid of the paper cut-out look | **Render the room from 3D models and light it on the phone** | Sides, real light and shadows are exactly what the flat drawing lacked, and one set of pictures gives every hour and lamp height | **Shade the drawings by hand in code:** smaller to download, but light stays a shape laid on top, and it still reads as drawn |
| Where the models come from | **Built by the render scripts themselves.** Nothing bought, nothing downloaded | It costs nothing and the repository can stay public | **Bought or hand-made models** for the lamp, pot and plant. Better close up. **Needs your yes:** it costs money, and bought files need a private repository |
| When the pictures load | **At the first touch,** with the old drawing standing in until they have come | The game's start has 30 KB of its 450 left. Pictures that load by themselves would count against it | **Behind the title,** which needs a bigger start limit. That is your call, and the polish job's review list has the numbers |
| Phones that can't show the pictures | **They keep the old drawing** | Nobody is locked out, and the game never waits for a picture | **A loading screen** until the pictures are there |
| How dark the room is | **Dreary: gray by day, deep orange at dusk, near dark at night. Only the lit closet is warm and bright** | You said dark and dreary, brighter where the place fits. The closet is the grow space | **Brighter all round,** easier to read on a phone in daylight |
| The grow lamp's light | **Dimmer and warmer than the first try** (warm white, strength 0.42) | At full strength it washed the wall behind the plant to plain white | **Stronger and whiter,** more like a real LED panel, but the wall loses its grain |
| How the plant is put together | **Leaves in pairs, each pair crosswise to the one below: one finger, then three, five, seven, and back to five and three near the buds. A side branch at every pair, longest at the bottom** | That is how the plant really grows, and it is what makes it read as cannabis and not a fern | **One picture for each stage:** simpler, but the plant couldn't droop, yellow or stretch leaf by leaf |
| How a sick leaf is shown | **Painted by the game onto the healthy leaf:** pale yellow from the bottom up, burnt tips from the top down | Every mix of hunger, burn and shade is possible without a picture for each | **Rendered sick leaves:** truer color, three times the download |
| A weak phone | **It gets less:** the wall repaints less often while its light moves, and a lighter plant (no leaves along the branches) is built and tested, but not switched on yet | An old phone should play smoothly before it plays prettily | **The same for everybody,** and old phones stutter |
| The bar under the room | **As dark as the buttons below it,** and the floor fades into it | The picture used to end in a hard line above an empty band | **A band of floor** all the way down |
| Where things stand | **Where the places you tap already were.** The can and the soil bag moved a little to fit | Another job was changing what a tap does at the same time, so the places to tap stayed put | **Move the places to tap** to where the things look best |
| Sharpness | **Two picture dots to every unit of the room** | Sharp on a phone held in the hand, and half the weight of three | **Three,** for tablets and big phones: about 650 KB a place |
| Where the wall clock hangs | **Smaller, about 22 cm across, and clear of the door's frame** | You said it was way too close to the door. The wall between the edge of a phone's screen and the frame is 83 units wide, so a clock that stays clear of both has to be smaller than the first one, which was 30 cm | **Full size,** in a place that has a wider wall for it |
| Where the grow lamp plugs in | **Inside the closet, low on the back wall,** with the cord up the corner to the rail | You asked why the outlet was outside. There was no reason for it: the old drawing had a line along the floor to the door, and the first render gave it an outlet to end in. The outlet timer of slice 7 can sit on this one | **Outside by the door,** with the cord under the door, as it was |

## Not decided here

- **A real phone.** Everything was measured in one browser on a server, which has no graphics chip. The polish job's list already asks you for ten minutes with a phone.
- **The other three places.** The door, the table and the bed are still drawings. They are made the same way, one small pull request each.
