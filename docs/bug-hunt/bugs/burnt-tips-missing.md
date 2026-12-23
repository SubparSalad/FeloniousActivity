A plant burnt by its lamp would have shown brown tips on its big leaves and next to none on its small ones. Some small words on the screens, as the guides laid them out, also sat straight over the room, where a bright window could hide them. Now burnt tips show on every leaf, and those words sit on dark panels.

Found: 2026-12-22
Fixed: 2026-12-22
Where: art and sound
Link: https://github.com/SubparSalad/FeloniousActivity/pull/110
Commit: 481db63b5240
Title: Small leaves would have barely shown burnt tips
Page: guides-and-art

## What was broken

```diff
@@ make-graybox-meshes.py @@
  DROOP_LENGTH_CM = 20.0   # the droop weight reaches 1 this far along a leaf
! alpha.append(min(1.0, (start_distance + x) / DROOP_LENGTH_CM))
```

```diff
@@ weeks-05-09.md @@
- 3. **Burnt tips.** The models store, in their **Vertex Color**'s alpha (**A**), how far along a leaf each point is: 0 at the stem, 1 at the tip. …
```

A script builds the plant models and hides a number called alpha in each point of a leaf. It was made for drooping: the distance from the stem, divided by 20 cm (`min` stops it passing 1), so only long leaves came near 1 at the tip. The week 7 guide took it to mean how far along its own leaf a point is, and used it to color the burn. A seedling's leaf tips are less than 4 cm from the stem, so even there alpha stayed under 0.2, and the guide then multiplied that by itself, which made it smaller still.

```diff
@@ pause.md @@
- | 3 | Size Box | `Root` | `LeftWidth` | **Anchors** top left<br>**Position** X 160, Y 130<br>…
```

This row of the pause screen's guide put the left column of words and buttons straight over the room, which still shows through, only dimmed. Small gray words in front of the window would have been lost.

## What fixed it

```diff
@@ make-graybox-meshes.py @@
+ along.append(s)
  …
+ if mat_name == "Graybox_Leaf":
+     color[:, 0] = part.along
```

```diff
@@ weeks-05-09.md @@
+ 3. **Burnt tips.** The models store two things in their **Vertex Color**. The red (**R**) says where along its leaf a point is: 0 where the leaf starts, 1 at the tip. …
```

`s` runs from 0 to 1 along each finger of a leaf, from where it starts to its tip, however long it is. `along` keeps it for every point, and the last line writes it into the first of each leaf point's four color numbers, which is red. The guide now colors the burn by the red number, and drooping keeps the alpha.

```diff
@@ pause.md @@
+ | 3 | Border | `Root` | `LeftCard` | … rounded box: color `#17191d`, corners 16, …
+ | 4 | Size Box | `LeftCard` | `LeftWidth` | tick **Width Override**, 480 |
```

The column, in `LeftWidth`, now goes inside `LeftCard`, a dark card. The title screen's version number got a panel too, and the color check learned to catch words with no panel, unlisted colors in more places and fonts without the right license.
