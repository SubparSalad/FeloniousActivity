# Character sheets: the demo's people

*Made by `python3 Tools/cast_sheets.py build` from [cast-looks.csv](../Characters/cast-looks.csv) and [cast-clothes.csv](../Characters/cast-clothes.csv). Change those, not this page.*

Everybody the one-room demo ever shows, in the order the demo's versions need them. Seven of them can join your crew later, and they look the same when they do.

**Nothing here has been made, and nothing was spent.** Read [how to use the prompts](characters.md) first. All of this page would be about 160 pictures and 13 models: roughly 30,400 ElevenLabs credits and 460 Meshy credits before any second tries, at the rates the art plan read on 21 December 2026. Check the price on the day.

![Everybody side by side, at their real heights and in their real colors](../Characters/cast-lineup.svg)

| Who | Age | Height | From across the room |
| --- | --- | --- | --- |
| [Lenny](#lenny) | 58 | 175 cm | The bald top and the gray fringe |
| [Kai](#kai) | 26 | 174 cm | The picked-off square on the left of the chest |
| [Nadia](#nadia) | 41 | 166 cm | The sharp black bob |
| [Mitch](#mitch) | 38 | 179 cm | The shop's fold lines down the jacket |
| [Doreen](#doreen) | 67 | 159 cm | The short white curls |
| [Mr. Pruitt](#mr-pruitt) | 63 | 170 cm | The small wire glasses |
| [Ms. Varga](#ms-varga) | 56 | 163 cm | The low ponytail with its gray streaks |
| [Sal](#sal) | 51 | 174 cm | The full mustache |
| [Deputy Coombs](#deputy-coombs) | 40 | 183 cm | The blank six-sided badge, with no star, bird, seal or writing |
| [Tobes](#tobes) | 29 | 188 cm | The high auburn quiff |
| [Wren](#wren) | 33 | 165 cm | The loose knot on top |
| [Plumber](#plumber) | 38 | 178 cm | The trimmed dark beard |
| [Emmett](#emmett) | 34 | 176 cm | The blank washed-out teal vest |

## Lenny

Regular customer and the heavy user. Retired bus mechanic with a bad back, short on money, the first to ask for credit and the one whose life visibly slips.

| | |
| --- | --- |
| **Age and size** | 58, he, 175 cm. An average build gone soft at the belly, with thin legs and big, square mechanic's hands |
| **Hair** | Bald on top, with a soft gray fringe around the back and sides that needs a trim (`HairGrey`) |
| **Face** | A long, creased, kind face with heavy gray eyebrows, pouches under the eyes, a big straight nose, and gray stubble he missed on the left side of his chin. Skin `SkinTone04`, eyes `EyesHazel` |
| **Clothes** | A thin zip-up windbreaker with a soft collar and cuffs gone shiny: faded blue `#4f6178`<br>A checked cotton shirt buttoned to the neck: tan `#9c8a6c`<br>Old work trousers with a crease ironed in: gray-brown `#5e564b`<br>Cushioned walking shoes: brown `#4b3a2c` |
| **Clothes: bad night** | A checked cotton shirt buttoned one hole wrong, and no jacket: tan `#9c8a6c`<br>The same old work trousers, without the crease: gray-brown `#5e564b`<br>Worn house slippers: pale gray `#a9a59c` |
| **How he stands** | Bent forward from a bad back, most of his weight on his left leg, one hand looking for a wall to lean on |

**Never changes:**

- The bald top and the gray fringe
- The heavy eyebrows
- The missed stubble on the left of the chin
- The faded blue windbreaker

<details>
<summary>The prompts for Lenny</summary>

**1. Face.** Nothing: this one comes first. Make 4 and keep 1.

```text
Photorealistic, muted colors, natural skin with pores, lines and small asymmetries, no retouching. Head and shoulders of an invented 58-year-old adult man. Bald on top, with a soft gray fringe around the back and sides that needs a trim (hair #8d8a86). A long, creased, kind face with heavy gray eyebrows, pouches under the eyes, a big straight nose, and gray stubble he missed on the left side of his chin. Skin about #d9a786, hazel eyes. Wearing a thin zip-up windbreaker with a soft collar and cuffs gone shiny (faded blue, #4f6178); a checked cotton shirt buttoned to the neck (tan, #9c8a6c). A resting face, mouth closed. Looking into the camera. Plain mid-gray background, soft overcast light from the front, almost no shadows. 85 mm lens, square picture. This is an invented person with an ordinary face, not anybody real. No text, no logos.
```

**2. Front.** Reference 1: the face you kept.

```text
Reference 1 gives this person's face and hair: keep them exactly. Photorealistic, muted colors, natural skin with pores, lines and small asymmetries, no retouching. Full-body picture of the same invented 58-year-old adult man, 175 cm tall. An average build gone soft at the belly, with thin legs and big, square mechanic's hands. Bald on top, with a soft gray fringe around the back and sides that needs a trim (hair #8d8a86). A long, creased, kind face with heavy gray eyebrows, pouches under the eyes, a big straight nose, and gray stubble he missed on the left side of his chin. Skin about #d9a786, hazel eyes. Wearing a thin zip-up windbreaker with a soft collar and cuffs gone shiny (faded blue, #4f6178); a checked cotton shirt buttoned to the neck (tan, #9c8a6c); old work trousers with a crease ironed in (gray-brown, #5e564b); cushioned walking shoes (brown, #4b3a2c). Standing straight and facing the camera, arms straight and held away from the body at about 40 degrees, empty hands with the fingers slightly apart, feet a little apart. The whole body is in the picture from the top of the head to the soles, with space around it. Camera at chest height, 85 mm lens, 2:3 portrait. Plain mid-gray background, soft overcast light from the front, almost no shadows. No text, no logos.
```

**3. Side.** Reference 1: the front picture you kept.

```text
Edit reference 1. Change only the angle: the same man is now seen exactly from his left side, facing the left edge of the picture, in the same pose. Keep exactly as they are: the bald top and the gray fringe; the heavy eyebrows; the missed stubble on the left of the chin; the faded blue windbreaker. Also keep the clothes, colors, light, background, distance and picture size. No text, no logos.
```

**4. Back.** Reference 1: the front picture you kept.

```text
Edit reference 1. Change only the angle: the same man is now seen exactly from behind, in the same pose, and his face can't be seen. Keep his hair, build, clothes and colors exactly as they are, and the light, background, distance and picture size too. No text, no logos.
```

**5. In the game.** Reference 1: the face. Reference 2: the front picture.

```text
Reference 1 gives this person's face, reference 2 his body and clothes: keep both exactly. Photorealistic, muted colors, natural skin with pores, lines and small asymmetries, no retouching. The same man seen through the peephole of an apartment door: a round, wide-angle picture with bent edges and black around it. He is leaning one shoulder on the hallway wall with one arm around a full paper grocery bag, looking hopefully into the wrong part of the peephole. He is about a meter from the door, in a narrow, worn hallway with old cream walls and one weak ceiling light. No text, no logos.
```

**6. Bad night.** Reference 1: the front picture you kept.

```text
Edit reference 1. Change only the clothes. The same man now wears a checked cotton shirt buttoned one hole wrong, and no jacket (tan, #9c8a6c); the same old work trousers, without the crease (gray-brown, #5e564b); worn house slippers (pale gray, #a9a59c). Keep his face, hair, body, pose, light, background, distance and picture size exactly the same. No text, no logos.
```

</details>

## Kai

Regular customer and Ash's old coworker. They were laid off by the same robot. Steady, loyal, talks too much, brings people.

| | |
| --- | --- |
| **Age and size** | 26, he, 174 cm. Slim and wiry, with a cyclist's strong calves |
| **Hair** | Thick black hair, messy, pushed up at the front by a bike helmet (`HairBlack`) |
| **Face** | An open, narrow face with a wide mouth that's nearly always about to grin, a small gap between the front teeth, thick straight eyebrows, a thin nose with a slight bump, and patchy stubble along the jaw. Skin `SkinTone07`, eyes `EyesDarkBrown` |
| **Clothes** | A warehouse hoodie with nothing printed on it and, on the left of the chest, a darker square with loose threads where a logo was picked off: heather gray `#7b7d80`<br>A T-shirt gone thin at the neck: off-white `#d8d5cc`<br>Slim work trousers, the right leg turned up once for a bike chain: black `#26272a`<br>Worn sneakers: off-white `#cfcbc1` |
| **How he stands** | Up on his toes with both hands in the hoodie's front pocket and his head a little forward, never quite still |

**Never changes:**

- The picked-off square on the left of the chest
- The gap in his front teeth
- The messy black hair
- The right trouser leg turned up

<details>
<summary>The prompts for Kai</summary>

**1. Face.** Nothing: this one comes first. Make 4 and keep 1.

```text
Photorealistic, muted colors, natural skin with pores, lines and small asymmetries, no retouching. Head and shoulders of an invented 26-year-old adult man. Thick black hair, messy, pushed up at the front by a bike helmet (hair #1c1a19). An open, narrow face with a wide mouth that's nearly always about to grin, a small gap between the front teeth, thick straight eyebrows, a thin nose with a slight bump, and patchy stubble along the jaw. Skin about #b07650, dark brown eyes. Wearing a warehouse hoodie with nothing printed on it and, on the left of the chest, a darker square with loose threads where a logo was picked off (heather gray, #7b7d80); a T-shirt gone thin at the neck (off-white, #d8d5cc). A small, relaxed smile that shows the front teeth. Looking into the camera. Plain mid-gray background, soft overcast light from the front, almost no shadows. 85 mm lens, square picture. This is an invented person with an ordinary face, not anybody real. No text, no logos.
```

**2. Front.** Reference 1: the face you kept.

```text
Reference 1 gives this person's face and hair: keep them exactly. Photorealistic, muted colors, natural skin with pores, lines and small asymmetries, no retouching. Full-body picture of the same invented 26-year-old adult man, 174 cm tall. Slim and wiry, with a cyclist's strong calves. Thick black hair, messy, pushed up at the front by a bike helmet (hair #1c1a19). An open, narrow face with a wide mouth that's nearly always about to grin, a small gap between the front teeth, thick straight eyebrows, a thin nose with a slight bump, and patchy stubble along the jaw. Skin about #b07650, dark brown eyes. Wearing a warehouse hoodie with nothing printed on it and, on the left of the chest, a darker square with loose threads where a logo was picked off (heather gray, #7b7d80); a T-shirt gone thin at the neck (off-white, #d8d5cc); slim work trousers, the right leg turned up once for a bike chain (black, #26272a); worn sneakers (off-white, #cfcbc1). Standing straight and facing the camera, arms straight and held away from the body at about 40 degrees, empty hands with the fingers slightly apart, feet a little apart. The whole body is in the picture from the top of the head to the soles, with space around it. Camera at chest height, 85 mm lens, 2:3 portrait. Plain mid-gray background, soft overcast light from the front, almost no shadows. No text, no logos.
```

**3. Side.** Reference 1: the front picture you kept.

```text
Edit reference 1. Change only the angle: the same man is now seen exactly from his left side, facing the left edge of the picture, in the same pose. Keep exactly as they are: the picked-off square on the left of the chest; the gap in his front teeth; the messy black hair; the right trouser leg turned up. Also keep the clothes, colors, light, background, distance and picture size. No text, no logos.
```

**4. Back.** Reference 1: the front picture you kept.

```text
Edit reference 1. Change only the angle: the same man is now seen exactly from behind, in the same pose, and his face can't be seen. Keep his hair, build, clothes and colors exactly as they are, and the light, background, distance and picture size too. No text, no logos.
```

**5. In the game.** Reference 1: the face. Reference 2: the front picture.

```text
Reference 1 gives this person's face, reference 2 his body and clothes: keep both exactly. Photorealistic, muted colors, natural skin with pores, lines and small asymmetries, no retouching. The same man seen through the peephole of an apartment door: a round, wide-angle picture with bent edges and black around it. He is waving one hand at the peephole as if it were a camera, his other hand in the hoodie's front pocket. He is about a meter from the door, in a narrow, worn hallway with old cream walls and one weak ceiling light. No text, no logos.
```

</details>

## Nadia

Regular customer who buys less often and pays more. A paralegal who reads case files all day. Cares about weight, smell and how a bag looks.

| | |
| --- | --- |
| **Age and size** | 41, she, 166 cm. Slim and upright, with narrow shoulders |
| **Hair** | A sharp black bob that ends at the jaw, parted on her left (`HairBlack`) |
| **Face** | A narrow, composed face with high cheekbones, a straight nose, a firm mouth, thin arched eyebrows, and two fine lines between them. Skin `SkinTone09`, eyes `EyesDarkBrown` |
| **Clothes** | A long wool coat to the middle of the shin, belted, with a sharp collar: dark plum gray `#463c46`<br>A plain blouse buttoned to the neck: ivory `#dad4c6`<br>Pressed trousers: charcoal `#34353a`<br>Low, polished leather shoes: black `#222326`<br>A small steel watch on a black strap, on the left wrist: steel `#8e9194` |
| **How she stands** | Upright and completely still, feet together, her left wrist raised to read her watch |
| **For the model only** | The coat is unbuttoned below the belt and hangs open, so both legs can be seen from the hip to the shoe |

**Never changes:**

- The sharp black bob
- The belted coat that reaches her shins
- The watch on her left wrist
- No other jewelry

<details>
<summary>The prompts for Nadia</summary>

**1. Face.** Nothing: this one comes first. Make 4 and keep 1.

```text
Photorealistic, muted colors, natural skin with pores, lines and small asymmetries, no retouching. Head and shoulders of an invented 41-year-old adult woman. A sharp black bob that ends at the jaw, parted on her left (hair #1c1a19). A narrow, composed face with high cheekbones, a straight nose, a firm mouth, thin arched eyebrows, and two fine lines between them. Skin about #83543b, dark brown eyes. Wearing a long wool coat to the middle of the shin, belted, with a sharp collar (dark plum gray, #463c46); a plain blouse buttoned to the neck (ivory, #dad4c6). A resting face, mouth closed. Looking into the camera. Plain mid-gray background, soft overcast light from the front, almost no shadows. 85 mm lens, square picture. This is an invented person with an ordinary face, not anybody real. No text, no logos.
```

**2. Front.** Reference 1: the face you kept.

```text
Reference 1 gives this person's face and hair: keep them exactly. Photorealistic, muted colors, natural skin with pores, lines and small asymmetries, no retouching. Full-body picture of the same invented 41-year-old adult woman, 166 cm tall. Slim and upright, with narrow shoulders. A sharp black bob that ends at the jaw, parted on her left (hair #1c1a19). A narrow, composed face with high cheekbones, a straight nose, a firm mouth, thin arched eyebrows, and two fine lines between them. Skin about #83543b, dark brown eyes. Wearing a long wool coat to the middle of the shin, belted, with a sharp collar (dark plum gray, #463c46); a plain blouse buttoned to the neck (ivory, #dad4c6); pressed trousers (charcoal, #34353a); low, polished leather shoes (black, #222326); a small steel watch on a black strap, on the left wrist (steel, #8e9194). The coat is unbuttoned below the belt and hangs open, so both legs can be seen from the hip to the shoe. Standing straight and facing the camera, arms straight and held away from the body at about 40 degrees, empty hands with the fingers slightly apart, feet a little apart. The whole body is in the picture from the top of the head to the soles, with space around it. Camera at chest height, 85 mm lens, 2:3 portrait. Plain mid-gray background, soft overcast light from the front, almost no shadows. No text, no logos.
```

**3. Side.** Reference 1: the front picture you kept.

```text
Edit reference 1. Change only the angle: the same woman is now seen exactly from her left side, facing the left edge of the picture, in the same pose. Keep exactly as they are: the sharp black bob; the belted coat that reaches her shins; the watch on her left wrist; no other jewelry. Also keep the clothes, colors, light, background, distance and picture size. No text, no logos.
```

**4. Back.** Reference 1: the front picture you kept.

```text
Edit reference 1. Change only the angle: the same woman is now seen exactly from behind, in the same pose, and her face can't be seen. Keep her hair, build, clothes and colors exactly as they are, and the light, background, distance and picture size too. No text, no logos.
```

**5. In the game.** Reference 1: the face. Reference 2: the front picture.

```text
Reference 1 gives this person's face, reference 2 her body and clothes: keep both exactly. Photorealistic, muted colors, natural skin with pores, lines and small asymmetries, no retouching. The same woman seen through the peephole of an apartment door: a round, wide-angle picture with bent edges and black around it. She is checking the watch on her raised left wrist, standing exactly in the middle of the hallway, not touching anything. She is about a meter from the door, in a narrow, worn hallway with old cream walls and one weak ceiling light. No text, no logos.
```

</details>

## Mitch

A buyer who isn't what he says. Says he manages a warehouse but can't say which one. His tells are the kind news reports describe: too eager, wants in, asks about amounts, never haggles.

| | |
| --- | --- |
| **Age and size** | 38, he, 179 cm. Solid and broad across the shoulders, fit in a way that takes effort |
| **Hair** | Short light brown hair, freshly cut and squared off at the neck (`HairLightBrown`) |
| **Face** | A square, friendly, forgettable face, clean-shaven, with very even teeth, a dimple in the middle of the chin, and small, close-set eyes that smile less than the mouth does. Skin `SkinTone03`, eyes `EyesBlue` |
| **Clothes** | A brand-new, stiff canvas work jacket with the shop's fold lines still down the front and a small blank paper tag on a string at the left cuff: sand tan `#8c7a5c`<br>A new T-shirt: white `#dedcd6`<br>New jeans with a crease down the front: dark denim blue `#34455c`<br>Work boots without a scratch on them: chestnut brown `#5f4535` |
| **How he stands** | Feet planted shoulder-width apart, hands loose where you can see them, smiling before the door opens |

**Never changes:**

- The shop's fold lines down the jacket
- The blank paper tag at the left cuff
- The spotless boots
- The smile that stops at the mouth

<details>
<summary>The prompts for Mitch</summary>

**1. Face.** Nothing: this one comes first. Make 4 and keep 1.

```text
Photorealistic, muted colors, natural skin with pores, lines and small asymmetries, no retouching. Head and shoulders of an invented 38-year-old adult man. Short light brown hair, freshly cut and squared off at the neck (hair #8a6446). A square, friendly, forgettable face, clean-shaven, with very even teeth, a dimple in the middle of the chin, and small, close-set eyes that smile less than the mouth does. Skin about #e2b69a, blue eyes. Wearing a brand-new, stiff canvas work jacket with the shop's fold lines still down the front and a small blank paper tag on a string at the left cuff (sand tan, #8c7a5c); a new T-shirt (white, #dedcd6). A small, relaxed smile that shows the front teeth. Looking into the camera. Plain mid-gray background, soft overcast light from the front, almost no shadows. 85 mm lens, square picture. This is an invented person with an ordinary face, not anybody real. No text, no logos.
```

**2. Front.** Reference 1: the face you kept.

```text
Reference 1 gives this person's face and hair: keep them exactly. Photorealistic, muted colors, natural skin with pores, lines and small asymmetries, no retouching. Full-body picture of the same invented 38-year-old adult man, 179 cm tall. Solid and broad across the shoulders, fit in a way that takes effort. Short light brown hair, freshly cut and squared off at the neck (hair #8a6446). A square, friendly, forgettable face, clean-shaven, with very even teeth, a dimple in the middle of the chin, and small, close-set eyes that smile less than the mouth does. Skin about #e2b69a, blue eyes. Wearing a brand-new, stiff canvas work jacket with the shop's fold lines still down the front and a small blank paper tag on a string at the left cuff (sand tan, #8c7a5c); a new T-shirt (white, #dedcd6); new jeans with a crease down the front (dark denim blue, #34455c); work boots without a scratch on them (chestnut brown, #5f4535). Standing straight and facing the camera, arms straight and held away from the body at about 40 degrees, empty hands with the fingers slightly apart, feet a little apart. The whole body is in the picture from the top of the head to the soles, with space around it. Camera at chest height, 85 mm lens, 2:3 portrait. Plain mid-gray background, soft overcast light from the front, almost no shadows. No text, no logos.
```

**3. Side.** Reference 1: the front picture you kept.

```text
Edit reference 1. Change only the angle: the same man is now seen exactly from his left side, facing the left edge of the picture, in the same pose. Keep exactly as they are: the shop's fold lines down the jacket; the blank paper tag at the left cuff; the spotless boots; the smile that stops at the mouth. Also keep the clothes, colors, light, background, distance and picture size. No text, no logos.
```

**4. Back.** Reference 1: the front picture you kept.

```text
Edit reference 1. Change only the angle: the same man is now seen exactly from behind, in the same pose, and his face can't be seen. Keep his hair, build, clothes and colors exactly as they are, and the light, background, distance and picture size too. No text, no logos.
```

**5. In the game.** Reference 1: the face. Reference 2: the front picture.

```text
Reference 1 gives this person's face, reference 2 his body and clothes: keep both exactly. Photorealistic, muted colors, natural skin with pores, lines and small asymmetries, no retouching. The same man seen through the peephole of an apartment door: a round, wide-angle picture with bent edges and black around it. He is facing the peephole squarely with his hands loose at his sides, already smiling. He is about a meter from the door, in a narrow, worn hallway with old cream walls and one weak ceiling light. No text, no logos.
```

</details>

## Doreen

The neighbor in 4A. Retired mail carrier, true-crime podcast fan, with a cat named Sergeant. Becomes a lookout or a snitch depending on how Ash treats her.

| | |
| --- | --- |
| **Age and size** | 67, she, 159 cm. Small and sturdy, with strong legs from decades of walking a mail route |
| **Hair** | Short white curls, neatly set, close to the head (`HairWhite`) |
| **Face** | A round, lined, alert face with bright eyes, a strong chin, deep smile lines, and a small mole on the left cheek. Skin `SkinTone10`, eyes `EyesDarkBrown` |
| **Clothes** | A quilted robe to the ankles, sewn in soft bands and tied with a belt of the same cloth: dusty rose `#a88a8e`<br>Cotton pajama trousers with a tiny flower print: cream `#d5cbb6`<br>Fleece-lined slippers: pale sand `#cdbfa8` |
| **Clothes: outside** | A knee-length raincoat, softened by years of weather, with two small pinholes on the chest where a badge used to be: gray-blue `#66727d`<br>A roll-neck sweater: dusty rose `#a88a8e`<br>Straight wool trousers: navy `#2f3848`<br>Thick-soled walking shoes: black `#26272a`<br>A canvas shoulder bag worn smooth by twenty-six years of mail, with nothing written on it: faded tan `#978768` |
| **How she stands** | A little rounded at the shoulders with her chin up, looking past you into the room, her left arm usually full of cat |
| **Made by itself** | A canvas shoulder bag worn smooth by twenty-six years of mail, with nothing written on it |
| **For the model only** | The robe is tied at the waist and parted below the belt, so both pajama legs can be seen down to the slippers |

**Never changes:**

- The short white curls
- The mole on her left cheek
- The bands of quilting on the dusty rose robe
- The pale slippers

<details>
<summary>The prompts for Doreen</summary>

**1. Face.** Nothing: this one comes first. Make 4 and keep 1.

```text
Photorealistic, muted colors, natural skin with pores, lines and small asymmetries, no retouching. Head and shoulders of an invented 67-year-old adult woman. Short white curls, neatly set, close to the head (hair #d8d4ce). A round, lined, alert face with bright eyes, a strong chin, deep smile lines, and a small mole on the left cheek. Skin about #6e4431, dark brown eyes. Wearing a quilted robe to the ankles, sewn in soft bands and tied with a belt of the same cloth (dusty rose, #a88a8e). A resting face, mouth closed. Looking into the camera. Plain mid-gray background, soft overcast light from the front, almost no shadows. 85 mm lens, square picture. This is an invented person with an ordinary face, not anybody real. No text, no logos.
```

**2. Front.** Reference 1: the face you kept.

```text
Reference 1 gives this person's face and hair: keep them exactly. Photorealistic, muted colors, natural skin with pores, lines and small asymmetries, no retouching. Full-body picture of the same invented 67-year-old adult woman, 159 cm tall. Small and sturdy, with strong legs from decades of walking a mail route. Short white curls, neatly set, close to the head (hair #d8d4ce). A round, lined, alert face with bright eyes, a strong chin, deep smile lines, and a small mole on the left cheek. Skin about #6e4431, dark brown eyes. Wearing a quilted robe to the ankles, sewn in soft bands and tied with a belt of the same cloth (dusty rose, #a88a8e); cotton pajama trousers with a tiny flower print (cream, #d5cbb6); fleece-lined slippers (pale sand, #cdbfa8). The robe is tied at the waist and parted below the belt, so both pajama legs can be seen down to the slippers. Standing straight and facing the camera, arms straight and held away from the body at about 40 degrees, empty hands with the fingers slightly apart, feet a little apart. The whole body is in the picture from the top of the head to the soles, with space around it. Camera at chest height, 85 mm lens, 2:3 portrait. Plain mid-gray background, soft overcast light from the front, almost no shadows. No text, no logos.
```

**3. Side.** Reference 1: the front picture you kept.

```text
Edit reference 1. Change only the angle: the same woman is now seen exactly from her left side, facing the left edge of the picture, in the same pose. Keep exactly as they are: the short white curls; the mole on her left cheek; the bands of quilting on the dusty rose robe; the pale slippers. Also keep the clothes, colors, light, background, distance and picture size. No text, no logos.
```

**4. Back.** Reference 1: the front picture you kept.

```text
Edit reference 1. Change only the angle: the same woman is now seen exactly from behind, in the same pose, and her face can't be seen. Keep her hair, build, clothes and colors exactly as they are, and the light, background, distance and picture size too. No text, no logos.
```

**5. In the game.** Reference 1: the face. Reference 2: the front picture.

```text
Reference 1 gives this person's face, reference 2 her body and clothes: keep both exactly. Photorealistic, muted colors, natural skin with pores, lines and small asymmetries, no retouching. The same woman seen through the peephole of an apartment door: a round, wide-angle picture with bent edges and black around it. She is holding a plate covered in foil out in front of her with her right hand, a heavy gray tabby cat tucked in her left arm. She is about a meter from the door, in a narrow, worn hallway with old cream walls and one weak ceiling light. No text, no logos.
```

**6. Outside.** Reference 1: the front picture you kept.

```text
Edit reference 1. Change only the clothes. The same woman now wears a knee-length raincoat, softened by years of weather, with two small pinholes on the chest where a badge used to be (gray-blue, #66727d); a roll-neck sweater (dusty rose, #a88a8e); straight wool trousers (navy, #2f3848); thick-soled walking shoes (black, #26272a). Keep her face, hair, body, pose, light, background, distance and picture size exactly the same. No text, no logos.
```

</details>

## Mr. Pruitt

The landlord of the Halcyon. Collects rent in cash every week. On the phone he's only MGMT until he starts knocking in version 2.

| | |
| --- | --- |
| **Age and size** | 63, he, 170 cm. Narrow and slack, with sloping shoulders |
| **Hair** | A thin band of gray hair combed flat around a bare crown (`HairGrey`) |
| **Face** | A long, flat, tired face, clean-shaven, with hanging cheeks, a long upper lip, thin lips that turn down at the ends, and a long nose. Skin `SkinTone02`, eyes `EyesGrey` |
| **Clothes** | A buttoned wool cardigan with stretched pockets, and a third button from the top that doesn't match: brown going gray `#6a5b4c`<br>A shirt buttoned to the neck, without a tie: off-white `#d2cdbf`<br>Flannel trousers: gray `#5c5e62`<br>Resoled lace-up shoes: black `#26272a`<br>Small wire-framed glasses: steel `#8e9194` |
| **How he stands** | Slightly bowed with his elbows in, both hands on a book of envelopes at his chest, already half turned to leave |
| **Made by itself** | Small wire-framed glasses |

**Never changes:**

- The small wire glasses
- The one cardigan button that doesn't match, third from the top
- The mouth that turns down
- The pulled-out cardigan pockets

<details>
<summary>The prompts for Mr. Pruitt</summary>

**1. Face.** Nothing: this one comes first. Make 4 and keep 1.

```text
Photorealistic, muted colors, natural skin with pores, lines and small asymmetries, no retouching. Head and shoulders of an invented 63-year-old adult man. A thin band of gray hair combed flat around a bare crown (hair #8d8a86). A long, flat, tired face, clean-shaven, with hanging cheeks, a long upper lip, thin lips that turn down at the ends, and a long nose. Skin about #eac6af, grey eyes. Wearing a buttoned wool cardigan with stretched pockets, and a third button from the top that doesn't match (brown going gray, #6a5b4c); a shirt buttoned to the neck, without a tie (off-white, #d2cdbf); small wire-framed glasses (steel, #8e9194). A resting face, mouth closed. Looking into the camera. Plain mid-gray background, soft overcast light from the front, almost no shadows. 85 mm lens, square picture. This is an invented person with an ordinary face, not anybody real. No text, no logos.
```

**2. Front.** Reference 1: the face you kept.

```text
Reference 1 gives this person's face and hair: keep them exactly. Photorealistic, muted colors, natural skin with pores, lines and small asymmetries, no retouching. Full-body picture of the same invented 63-year-old adult man, 170 cm tall. Narrow and slack, with sloping shoulders. A thin band of gray hair combed flat around a bare crown (hair #8d8a86). A long, flat, tired face, clean-shaven, with hanging cheeks, a long upper lip, thin lips that turn down at the ends, and a long nose. Skin about #eac6af, grey eyes. Wearing a buttoned wool cardigan with stretched pockets, and a third button from the top that doesn't match (brown going gray, #6a5b4c); a shirt buttoned to the neck, without a tie (off-white, #d2cdbf); flannel trousers (gray, #5c5e62); resoled lace-up shoes (black, #26272a). Take off the glasses, and leave his face as it is. Standing straight and facing the camera, arms straight and held away from the body at about 40 degrees, empty hands with the fingers slightly apart, feet a little apart. The whole body is in the picture from the top of the head to the soles, with space around it. Camera at chest height, 85 mm lens, 2:3 portrait. Plain mid-gray background, soft overcast light from the front, almost no shadows. No text, no logos.
```

**3. Side.** Reference 1: the front picture you kept.

```text
Edit reference 1. Change only the angle: the same man is now seen exactly from his left side, facing the left edge of the picture, in the same pose. Keep exactly as they are: the one cardigan button that doesn't match, third from the top; the mouth that turns down; the pulled-out cardigan pockets. Also keep the clothes, colors, light, background, distance and picture size. No text, no logos.
```

**4. Back.** Reference 1: the front picture you kept.

```text
Edit reference 1. Change only the angle: the same man is now seen exactly from behind, in the same pose, and his face can't be seen. Keep his hair, build, clothes and colors exactly as they are, and the light, background, distance and picture size too. No text, no logos.
```

**5. In the game.** Reference 1: the face. Reference 2: the front picture.

```text
Reference 1 gives this person's face, reference 2 his body and clothes: keep both exactly. Photorealistic, muted colors, natural skin with pores, lines and small asymmetries, no retouching. The same man seen through the peephole of an apartment door: a round, wide-angle picture with bent edges and black around it. He is counting through a worn book of cash envelopes held in both hands, a very small tan and gray dog sitting at his feet. He is about a meter from the door, in a narrow, worn hallway with old cream walls and one weak ceiling light. He also wears small wire-framed glasses (steel, #8e9194). No text, no logos.
```

</details>

## Ms. Varga

The county building inspector. Comes once, with Mr. Pruitt, two days after the inspection notice.

| | |
| --- | --- |
| **Age and size** | 56, she, 163 cm. Compact and steady, with square shoulders |
| **Hair** | Dark brown hair streaked with gray, pulled back into a low ponytail (`HairDarkBrown`) |
| **Face** | A broad, calm face with full cheeks, a strong curved nose, dark even eyebrows, and a small, patient half-smile. Skin `SkinTone05`, eyes `EyesHazel` |
| **Clothes** | A plain buttoned field jacket with a collar, a pen in the chest pocket, and no badge or writing: olive gray `#5c5e50`<br>A cotton shirt: pale blue-gray `#aeb6bc`<br>Sturdy trousers: dark brown `#42382f`<br>Rubber-soled shoes: brown `#55422f`<br>Large round glasses with a thin metal frame: dull gold `#8f8059` |
| **How she stands** | Weight even on both feet and in no hurry, a clipboard along her left forearm, a flashlight in her right hand pointed at the floor |
| **Made by itself** | Large round glasses with a thin metal frame |

**Never changes:**

- The low ponytail with its gray streaks
- The large round glasses
- The patient half-smile
- The pen in the chest pocket

<details>
<summary>The prompts for Ms. Varga</summary>

**1. Face.** Nothing: this one comes first. Make 4 and keep 1.

```text
Photorealistic, muted colors, natural skin with pores, lines and small asymmetries, no retouching. Head and shoulders of an invented 56-year-old adult woman. Dark brown hair streaked with gray, pulled back into a low ponytail (hair #3b2a20). A broad, calm face with full cheeks, a strong curved nose, dark even eyebrows, and a small, patient half-smile. Skin about #cb9674, hazel eyes. Wearing a plain buttoned field jacket with a collar, a pen in the chest pocket, and no badge or writing (olive gray, #5c5e50); a cotton shirt (pale blue-gray, #aeb6bc); large round glasses with a thin metal frame (dull gold, #8f8059). A resting face, mouth closed. Looking into the camera. Plain mid-gray background, soft overcast light from the front, almost no shadows. 85 mm lens, square picture. This is an invented person with an ordinary face, not anybody real. No text, no logos.
```

**2. Front.** Reference 1: the face you kept.

```text
Reference 1 gives this person's face and hair: keep them exactly. Photorealistic, muted colors, natural skin with pores, lines and small asymmetries, no retouching. Full-body picture of the same invented 56-year-old adult woman, 163 cm tall. Compact and steady, with square shoulders. Dark brown hair streaked with gray, pulled back into a low ponytail (hair #3b2a20). A broad, calm face with full cheeks, a strong curved nose, dark even eyebrows, and a small, patient half-smile. Skin about #cb9674, hazel eyes. Wearing a plain buttoned field jacket with a collar, a pen in the chest pocket, and no badge or writing (olive gray, #5c5e50); a cotton shirt (pale blue-gray, #aeb6bc); sturdy trousers (dark brown, #42382f); rubber-soled shoes (brown, #55422f). Take off the glasses, and leave her face as it is. Standing straight and facing the camera, arms straight and held away from the body at about 40 degrees, empty hands with the fingers slightly apart, feet a little apart. The whole body is in the picture from the top of the head to the soles, with space around it. Camera at chest height, 85 mm lens, 2:3 portrait. Plain mid-gray background, soft overcast light from the front, almost no shadows. No text, no logos.
```

**3. Side.** Reference 1: the front picture you kept.

```text
Edit reference 1. Change only the angle: the same woman is now seen exactly from her left side, facing the left edge of the picture, in the same pose. Keep exactly as they are: the low ponytail with its gray streaks; the patient half-smile; the pen in the chest pocket. Also keep the clothes, colors, light, background, distance and picture size. No text, no logos.
```

**4. Back.** Reference 1: the front picture you kept.

```text
Edit reference 1. Change only the angle: the same woman is now seen exactly from behind, in the same pose, and her face can't be seen. Keep her hair, build, clothes and colors exactly as they are, and the light, background, distance and picture size too. No text, no logos.
```

**5. In the game.** Reference 1: the face. Reference 2: the front picture.

```text
Reference 1 gives this person's face, reference 2 her body and clothes: keep both exactly. Photorealistic, muted colors, natural skin with pores, lines and small asymmetries, no retouching. The same woman seen through the peephole of an apartment door: a round, wide-angle picture with bent edges and black around it. She is reading a clipboard on her left forearm, a small flashlight in her right hand. She is about a meter from the door, in a narrow, worn hallway with old cream walls and one weak ceiling light. She also wears large round glasses with a thin metal frame (dull gold, #8f8059). No text, no logos.
```

</details>

## Sal

The real plumber, sent by the landlord when Ash's pipe leaks.

| | |
| --- | --- |
| **Age and size** | 51, he, 174 cm. Broad all over, with a round belly, thick forearms and heavy hands |
| **Hair** | Short black hair going gray at the sides, mostly under a cap (`HairBlack`) |
| **Face** | A wide, cheerful, weathered face with a full black and gray mustache, a nose that was broken once, and deep creases around the eyes. Skin `SkinTone06`, eyes `EyesBrown` |
| **Clothes** | A work shirt with a collar and two chest pockets, tight over the belly: blue-gray `#5b6670`<br>Heavy work trousers, damp at one knee: brown `#54483a`<br>Scuffed work boots: dark brown `#3e3026`<br>A soft cotton cap with a curved peak and nothing on the front: blue-gray `#5b6670` |
| **How he stands** | Belly first, his right shoulder pulled lower than the left by years of carrying a toolbox |

**Never changes:**

- The full mustache
- The cap in the same blue-gray as the shirt
- The two chest pockets
- How wide he is

<details>
<summary>The prompts for Sal</summary>

**1. Face.** Nothing: this one comes first. Make 4 and keep 1.

```text
Photorealistic, muted colors, natural skin with pores, lines and small asymmetries, no retouching. Head and shoulders of an invented 51-year-old adult man. Short black hair going gray at the sides, mostly under a cap (hair #1c1a19). A wide, cheerful, weathered face with a full black and gray mustache, a nose that was broken once, and deep creases around the eyes. Skin about #be8662, brown eyes. Wearing a work shirt with a collar and two chest pockets, tight over the belly (blue-gray, #5b6670); a soft cotton cap with a curved peak and nothing on the front (blue-gray, #5b6670). A resting face, mouth closed. Looking into the camera. Plain mid-gray background, soft overcast light from the front, almost no shadows. 85 mm lens, square picture. This is an invented person with an ordinary face, not anybody real. No text, no logos.
```

**2. Front.** Reference 1: the face you kept.

```text
Reference 1 gives this person's face and hair: keep them exactly. Photorealistic, muted colors, natural skin with pores, lines and small asymmetries, no retouching. Full-body picture of the same invented 51-year-old adult man, 174 cm tall. Broad all over, with a round belly, thick forearms and heavy hands. Short black hair going gray at the sides, mostly under a cap (hair #1c1a19). A wide, cheerful, weathered face with a full black and gray mustache, a nose that was broken once, and deep creases around the eyes. Skin about #be8662, brown eyes. Wearing a work shirt with a collar and two chest pockets, tight over the belly (blue-gray, #5b6670); heavy work trousers, damp at one knee (brown, #54483a); scuffed work boots (dark brown, #3e3026); a soft cotton cap with a curved peak and nothing on the front (blue-gray, #5b6670). Standing straight and facing the camera, arms straight and held away from the body at about 40 degrees, empty hands with the fingers slightly apart, feet a little apart. The whole body is in the picture from the top of the head to the soles, with space around it. Camera at chest height, 85 mm lens, 2:3 portrait. Plain mid-gray background, soft overcast light from the front, almost no shadows. No text, no logos.
```

**3. Side.** Reference 1: the front picture you kept.

```text
Edit reference 1. Change only the angle: the same man is now seen exactly from his left side, facing the left edge of the picture, in the same pose. Keep exactly as they are: the full mustache; the cap in the same blue-gray as the shirt; the two chest pockets; how wide he is. Also keep the clothes, colors, light, background, distance and picture size. No text, no logos.
```

**4. Back.** Reference 1: the front picture you kept.

```text
Edit reference 1. Change only the angle: the same man is now seen exactly from behind, in the same pose, and his face can't be seen. Keep his hair, build, clothes and colors exactly as they are, and the light, background, distance and picture size too. No text, no logos.
```

**5. In the game.** Reference 1: the face. Reference 2: the front picture.

```text
Reference 1 gives this person's face, reference 2 his body and clothes: keep both exactly. Photorealistic, muted colors, natural skin with pores, lines and small asymmetries, no retouching. The same man seen through the peephole of an apartment door: a round, wide-angle picture with bent edges and black around it. He is setting a dented metal toolbox down beside his right boot, whistling. He is about a meter from the door, in a narrow, worn hallway with old cream walls and one weak ceiling light. No text, no logos.
```

</details>

## Deputy Coombs

Corvale County Sheriff's Office. Knocks when the heat is high enough.

| | |
| --- | --- |
| **Age and size** | 40, he, 183 cm. Tall, solid and square, with a straight back |
| **Hair** | Very short black hair, under a wide-brimmed hat (`HairBlack`) |
| **Face** | A long, even, unreadable face, clean-shaven, with a strong jaw, a broad nose, and patient eyes with heavy lids. Skin `SkinTone11`, eyes `EyesDarkBrown` |
| **Clothes** | A pressed uniform shirt with a collar and a plain six-sided metal badge with nothing on it on the left of the chest: khaki `#a09272`<br>Pressed uniform trousers: dark brown `#42382f`<br>Polished boots: black `#222326`<br>A felt hat with a wide, flat brim, a dark band and a small plain metal disc at the front: khaki `#a09272`<br>A duty belt with closed, plain pouches, and a small radio handset clipped at the left shoulder: black `#222326` |
| **How he stands** | Weight back on his heels, thumbs in the belt, looking slightly to one side |

**Never changes:**

- The blank six-sided badge, with no star, bird, seal or writing
- The wide khaki hat with its dark band
- The khaki shirt over dark brown trousers
- The radio at his left shoulder

<details>
<summary>The prompts for Deputy Coombs</summary>

**1. Face.** Nothing: this one comes first. Make 4 and keep 1.

```text
Photorealistic, muted colors, natural skin with pores, lines and small asymmetries, no retouching. Head and shoulders of an invented 40-year-old adult man. Very short black hair, under a wide-brimmed hat (hair #1c1a19). A long, even, unreadable face, clean-shaven, with a strong jaw, a broad nose, and patient eyes with heavy lids. Skin about #553425, dark brown eyes. Wearing a pressed uniform shirt with a collar and a plain six-sided metal badge with nothing on it on the left of the chest (khaki, #a09272); a felt hat with a wide, flat brim, a dark band and a small plain metal disc at the front (khaki, #a09272). A resting face, mouth closed. Looking into the camera. Plain mid-gray background, soft overcast light from the front, almost no shadows. 85 mm lens, square picture. This is an invented person with an ordinary face, not anybody real. No text, no logos.
```

**2. Front.** Reference 1: the face you kept.

```text
Reference 1 gives this person's face and hair: keep them exactly. Photorealistic, muted colors, natural skin with pores, lines and small asymmetries, no retouching. Full-body picture of the same invented 40-year-old adult man, 183 cm tall. Tall, solid and square, with a straight back. Very short black hair, under a wide-brimmed hat (hair #1c1a19). A long, even, unreadable face, clean-shaven, with a strong jaw, a broad nose, and patient eyes with heavy lids. Skin about #553425, dark brown eyes. Wearing a pressed uniform shirt with a collar and a plain six-sided metal badge with nothing on it on the left of the chest (khaki, #a09272); pressed uniform trousers (dark brown, #42382f); polished boots (black, #222326); a felt hat with a wide, flat brim, a dark band and a small plain metal disc at the front (khaki, #a09272); a duty belt with closed, plain pouches, and a small radio handset clipped at the left shoulder (black, #222326). Standing straight and facing the camera, arms straight and held away from the body at about 40 degrees, empty hands with the fingers slightly apart, feet a little apart. The whole body is in the picture from the top of the head to the soles, with space around it. Camera at chest height, 85 mm lens, 2:3 portrait. Plain mid-gray background, soft overcast light from the front, almost no shadows. No text, no logos.
```

**3. Side.** Reference 1: the front picture you kept.

```text
Edit reference 1. Change only the angle: the same man is now seen exactly from his left side, facing the left edge of the picture, in the same pose. Keep exactly as they are: the blank six-sided badge, with no star, bird, seal or writing; the wide khaki hat with its dark band; the khaki shirt over dark brown trousers; the radio at his left shoulder. Also keep the clothes, colors, light, background, distance and picture size. No text, no logos.
```

**4. Back.** Reference 1: the front picture you kept.

```text
Edit reference 1. Change only the angle: the same man is now seen exactly from behind, in the same pose, and his face can't be seen. Keep his hair, build, clothes and colors exactly as they are, and the light, background, distance and picture size too. No text, no logos.
```

**5. In the game.** Reference 1: the face. Reference 2: the front picture.

```text
Reference 1 gives this person's face, reference 2 his body and clothes: keep both exactly. Photorealistic, muted colors, natural skin with pores, lines and small asymmetries, no retouching. The same man seen through the peephole of an apartment door: a round, wide-angle picture with bent edges and black around it. He is standing with his thumbs in his belt, looking politely at the wrong door. He is about a meter from the door, in a narrow, worn hallway with old cream walls and one weak ceiling light. No text, no logos.
```

</details>

## Tobes

Kai's plus-one. Too curious, too clean. Left ambiguous on purpose.

| | |
| --- | --- |
| **Age and size** | 29, he, 188 cm. Tall and lean, with long arms |
| **Hair** | Auburn hair swept up and back into a high quiff, short at the sides (`HairAuburn`) |
| **Face** | A long, good-looking face, clean-shaven, with sharp cheekbones, a slightly crooked smile that goes up on the left, and pale eyes that keep moving past you. Skin `SkinTone03`, eyes `EyesGreen` |
| **Clothes** | A spotless zip-up jacket with a tall collar closed right up to the chin: pale stone `#c2bfb6`<br>Slim trousers: charcoal `#3a3c40`<br>Sneakers that look as if they've never been outside: off-white `#dedcd6` |
| **How he stands** | Leaning in with his weight on his front foot, his hands open and his head tipped to one side |

**Never changes:**

- The high auburn quiff
- The tall collar zipped to the chin
- Not one mark on the jacket
- The smile that goes up on the left

<details>
<summary>The prompts for Tobes</summary>

**1. Face.** Nothing: this one comes first. Make 4 and keep 1.

```text
Photorealistic, muted colors, natural skin with pores, lines and small asymmetries, no retouching. Head and shoulders of an invented 29-year-old adult man. Auburn hair swept up and back into a high quiff, short at the sides (hair #7a3524). A long, good-looking face, clean-shaven, with sharp cheekbones, a slightly crooked smile that goes up on the left, and pale eyes that keep moving past you. Skin about #e2b69a, green eyes. Wearing a spotless zip-up jacket with a tall collar closed right up to the chin (pale stone, #c2bfb6). A resting face, mouth closed. Looking into the camera. Plain mid-gray background, soft overcast light from the front, almost no shadows. 85 mm lens, square picture. This is an invented person with an ordinary face, not anybody real. No text, no logos.
```

**2. Front.** Reference 1: the face you kept.

```text
Reference 1 gives this person's face and hair: keep them exactly. Photorealistic, muted colors, natural skin with pores, lines and small asymmetries, no retouching. Full-body picture of the same invented 29-year-old adult man, 188 cm tall. Tall and lean, with long arms. Auburn hair swept up and back into a high quiff, short at the sides (hair #7a3524). A long, good-looking face, clean-shaven, with sharp cheekbones, a slightly crooked smile that goes up on the left, and pale eyes that keep moving past you. Skin about #e2b69a, green eyes. Wearing a spotless zip-up jacket with a tall collar closed right up to the chin (pale stone, #c2bfb6); slim trousers (charcoal, #3a3c40); sneakers that look as if they've never been outside (off-white, #dedcd6). Standing straight and facing the camera, arms straight and held away from the body at about 40 degrees, empty hands with the fingers slightly apart, feet a little apart. The whole body is in the picture from the top of the head to the soles, with space around it. Camera at chest height, 85 mm lens, 2:3 portrait. Plain mid-gray background, soft overcast light from the front, almost no shadows. No text, no logos.
```

**3. Side.** Reference 1: the front picture you kept.

```text
Edit reference 1. Change only the angle: the same man is now seen exactly from his left side, facing the left edge of the picture, in the same pose. Keep exactly as they are: the high auburn quiff; the tall collar zipped to the chin; not one mark on the jacket; the smile that goes up on the left. Also keep the clothes, colors, light, background, distance and picture size. No text, no logos.
```

**4. Back.** Reference 1: the front picture you kept.

```text
Edit reference 1. Change only the angle: the same man is now seen exactly from behind, in the same pose, and his face can't be seen. Keep his hair, build, clothes and colors exactly as they are, and the light, background, distance and picture size too. No text, no logos.
```

**5. In the game.** Reference 1: the face. Reference 2: the front picture.

```text
Reference 1 gives this person's face, reference 2 his body and clothes: keep both exactly. Photorealistic, muted colors, natural skin with pores, lines and small asymmetries, no retouching. The same man seen through the peephole of an apartment door: a round, wide-angle picture with bent edges and black around it. He is standing with his hands at his sides, his head turned to look down the hallway at the other doors. He is about a meter from the door, in a narrow, worn hallway with old cream walls and one weak ceiling light. No text, no logos.
```

</details>

## Wren

Nadia's friend, a bartender. Nadia sends her once she trusts Ash. Works late, so most visits come after 10 p.m., which the neighbors notice.

| | |
| --- | --- |
| **Age and size** | 33, she, 165 cm. Slight, with strong wrists and forearms from carrying trays |
| **Hair** | Dark blonde hair twisted into a loose knot on top of the head, with strands escaping at the neck (`HairDarkBlonde`) |
| **Face** | An oval face with freckles across the nose and cheeks, faint shadows under the eyes from late nights, a wide, worried mouth, and pale eyebrows. Skin `SkinTone02`, eyes `EyesGrey` |
| **Clothes** | An open wool coat that reaches just below the knee: dusty teal-gray `#4e5f63`<br>A work shirt with the sleeves rolled up: off-white `#d8d5cc`<br>A bar apron tied at the waist, damp at the edge: black `#26272a`<br>Jeans: black `#2c2d31`<br>Flat non-slip shoes: black `#26272a` |
| **How she stands** | Shoulders up near her ears and elbows in, as if to take up less room, holding an index card |
| **For the model only** | The coat hangs open, and the apron stops above the knee, so both legs can be seen |

**Never changes:**

- The loose knot on top
- The freckles
- The black bar apron under the open coat
- The shadows under her eyes

<details>
<summary>The prompts for Wren</summary>

**1. Face.** Nothing: this one comes first. Make 4 and keep 1.

```text
Photorealistic, muted colors, natural skin with pores, lines and small asymmetries, no retouching. Head and shoulders of an invented 33-year-old adult woman. Dark blonde hair twisted into a loose knot on top of the head, with strands escaping at the neck (hair #9c7a4e). An oval face with freckles across the nose and cheeks, faint shadows under the eyes from late nights, a wide, worried mouth, and pale eyebrows. Skin about #eac6af, grey eyes. Wearing an open wool coat that reaches just below the knee (dusty teal-gray, #4e5f63); a work shirt with the sleeves rolled up (off-white, #d8d5cc). A resting face, mouth closed. Looking into the camera. Plain mid-gray background, soft overcast light from the front, almost no shadows. 85 mm lens, square picture. This is an invented person with an ordinary face, not anybody real. No text, no logos.
```

**2. Front.** Reference 1: the face you kept.

```text
Reference 1 gives this person's face and hair: keep them exactly. Photorealistic, muted colors, natural skin with pores, lines and small asymmetries, no retouching. Full-body picture of the same invented 33-year-old adult woman, 165 cm tall. Slight, with strong wrists and forearms from carrying trays. Dark blonde hair twisted into a loose knot on top of the head, with strands escaping at the neck (hair #9c7a4e). An oval face with freckles across the nose and cheeks, faint shadows under the eyes from late nights, a wide, worried mouth, and pale eyebrows. Skin about #eac6af, grey eyes. Wearing an open wool coat that reaches just below the knee (dusty teal-gray, #4e5f63); a work shirt with the sleeves rolled up (off-white, #d8d5cc); a bar apron tied at the waist, damp at the edge (black, #26272a); jeans (black, #2c2d31); flat non-slip shoes (black, #26272a). The coat hangs open, and the apron stops above the knee, so both legs can be seen. Standing straight and facing the camera, arms straight and held away from the body at about 40 degrees, empty hands with the fingers slightly apart, feet a little apart. The whole body is in the picture from the top of the head to the soles, with space around it. Camera at chest height, 85 mm lens, 2:3 portrait. Plain mid-gray background, soft overcast light from the front, almost no shadows. No text, no logos.
```

**3. Side.** Reference 1: the front picture you kept.

```text
Edit reference 1. Change only the angle: the same woman is now seen exactly from her left side, facing the left edge of the picture, in the same pose. Keep exactly as they are: the loose knot on top; the freckles; the black bar apron under the open coat; the shadows under her eyes. Also keep the clothes, colors, light, background, distance and picture size. No text, no logos.
```

**4. Back.** Reference 1: the front picture you kept.

```text
Edit reference 1. Change only the angle: the same woman is now seen exactly from behind, in the same pose, and her face can't be seen. Keep her hair, build, clothes and colors exactly as they are, and the light, background, distance and picture size too. No text, no logos.
```

**5. In the game.** Reference 1: the face. Reference 2: the front picture.

```text
Reference 1 gives this person's face, reference 2 her body and clothes: keep both exactly. Photorealistic, muted colors, natural skin with pores, lines and small asymmetries, no retouching. The same woman seen through the peephole of an apartment door: a round, wide-angle picture with bent edges and black around it. She is reading a small index card in her right hand, her lips moving slightly, her left hand holding the coat closed at the neck. She is about a meter from the door, in a narrow, worn hallway with old cream walls and one weak ceiling light. No text, no logos.
```

</details>

## Plumber

The shady contact. Gives Ash the starter kit, teaches the basics by text, and later fronts product, sells seeds and buys back harvests. Real name never given.

| | |
| --- | --- |
| **Age and size** | 38, he, 178 cm. Solid and compact, with nothing loose about him |
| **Hair** | Short dark brown hair, flat and neat (`HairDarkBrown`) |
| **Face** | A square, calm face with a full, neatly trimmed dark brown beard, straight eyebrows with a small scar through the left one, and steady eyes that don't seem to blink. Skin `SkinTone05`, eyes `EyesAmber` |
| **Clothes** | A clean zip-up work jacket with a collar and two chest pockets, washed often and never stained: stone gray `#7d7a72`<br>A plain T-shirt: dark gray `#3f4144`<br>Work trousers: charcoal `#3a3c40`<br>Clean work boots: black `#26272a` |
| **How he stands** | Completely still with his weight even, a closed toolbox in his right hand, his left hand empty |

**Never changes:**

- The trimmed dark beard
- The scar through the left eyebrow
- The work jacket without one stain
- The toolbox that stays closed

<details>
<summary>The prompts for Plumber</summary>

**1. Face.** Nothing: this one comes first. Make 4 and keep 1.

```text
Photorealistic, muted colors, natural skin with pores, lines and small asymmetries, no retouching. Head and shoulders of an invented 38-year-old adult man. Short dark brown hair, flat and neat (hair #3b2a20). A square, calm face with a full, neatly trimmed dark brown beard, straight eyebrows with a small scar through the left one, and steady eyes that don't seem to blink. Skin about #cb9674, amber eyes. Wearing a clean zip-up work jacket with a collar and two chest pockets, washed often and never stained (stone gray, #7d7a72); a plain T-shirt (dark gray, #3f4144). A resting face, mouth closed. Looking into the camera. Plain mid-gray background, soft overcast light from the front, almost no shadows. 85 mm lens, square picture. This is an invented person with an ordinary face, not anybody real. No text, no logos.
```

**2. Front.** Reference 1: the face you kept.

```text
Reference 1 gives this person's face and hair: keep them exactly. Photorealistic, muted colors, natural skin with pores, lines and small asymmetries, no retouching. Full-body picture of the same invented 38-year-old adult man, 178 cm tall. Solid and compact, with nothing loose about him. Short dark brown hair, flat and neat (hair #3b2a20). A square, calm face with a full, neatly trimmed dark brown beard, straight eyebrows with a small scar through the left one, and steady eyes that don't seem to blink. Skin about #cb9674, amber eyes. Wearing a clean zip-up work jacket with a collar and two chest pockets, washed often and never stained (stone gray, #7d7a72); a plain T-shirt (dark gray, #3f4144); work trousers (charcoal, #3a3c40); clean work boots (black, #26272a). Standing straight and facing the camera, arms straight and held away from the body at about 40 degrees, empty hands with the fingers slightly apart, feet a little apart. The whole body is in the picture from the top of the head to the soles, with space around it. Camera at chest height, 85 mm lens, 2:3 portrait. Plain mid-gray background, soft overcast light from the front, almost no shadows. No text, no logos.
```

**3. Side.** Reference 1: the front picture you kept.

```text
Edit reference 1. Change only the angle: the same man is now seen exactly from his left side, facing the left edge of the picture, in the same pose. Keep exactly as they are: the trimmed dark beard; the scar through the left eyebrow; the work jacket without one stain. Also keep the clothes, colors, light, background, distance and picture size. No text, no logos.
```

**4. Back.** Reference 1: the front picture you kept.

```text
Edit reference 1. Change only the angle: the same man is now seen exactly from behind, in the same pose, and his face can't be seen. Keep his hair, build, clothes and colors exactly as they are, and the light, background, distance and picture size too. No text, no logos.
```

**5. In the game.** Reference 1: the face. Reference 2: the front picture.

```text
Reference 1 gives this person's face, reference 2 his body and clothes: keep both exactly. Photorealistic, muted colors, natural skin with pores, lines and small asymmetries, no retouching. The same man seen through the peephole of an apartment door: a round, wide-angle picture with bent edges and black around it. He is standing completely still with a closed metal toolbox in his right hand, looking straight into the peephole. He is about a meter from the door, in a narrow, worn hallway with old cream walls and one weak ceiling light. No text, no logos.
```

</details>

## Emmett

Brings the gear up four floors for Nowish, a delivery app that times him at every door and asks him about the address.

| | |
| --- | --- |
| **Age and size** | 34, he, 176 cm. Lean, with a runner's legs and strong shoulders |
| **Hair** | Short black hair under a cap (`HairBlack`) |
| **Face** | A lean, friendly face shining with sweat, clean-shaven, with a broad nose, laugh lines, and one chipped front tooth. Skin `SkinTone10`, eyes `EyesBrown` |
| **Clothes** | A thin sleeveless delivery vest, blank on the front and the back: washed-out teal `#5f8583`<br>A long-sleeved sports top: gray `#6b6e70`<br>Light cargo trousers: dark gray `#45474a`<br>Running shoes worn through at the toes: gray-blue `#5f6a78`<br>A plain cap with nothing on the front: gray `#6b6e70`<br>A phone with a dark screen, strapped to the right forearm: black `#222326` |
| **How he stands** | Half turned to the stairs already, breathing hard, a box on his left shoulder and his right wrist up to read a phone |

**Never changes:**

- The blank washed-out teal vest
- The phone strapped to his right forearm
- The chipped front tooth
- The gray cap

<details>
<summary>The prompts for Emmett</summary>

**1. Face.** Nothing: this one comes first. Make 4 and keep 1.

```text
Photorealistic, muted colors, natural skin with pores, lines and small asymmetries, no retouching. Head and shoulders of an invented 34-year-old adult man. Short black hair under a cap (hair #1c1a19). A lean, friendly face shining with sweat, clean-shaven, with a broad nose, laugh lines, and one chipped front tooth. Skin about #6e4431, brown eyes. Wearing a thin sleeveless delivery vest, blank on the front and the back (washed-out teal, #5f8583); a long-sleeved sports top (gray, #6b6e70); a plain cap with nothing on the front (gray, #6b6e70). A small, relaxed smile that shows the front teeth. Looking into the camera. Plain mid-gray background, soft overcast light from the front, almost no shadows. 85 mm lens, square picture. This is an invented person with an ordinary face, not anybody real. No text, no logos.
```

**2. Front.** Reference 1: the face you kept.

```text
Reference 1 gives this person's face and hair: keep them exactly. Photorealistic, muted colors, natural skin with pores, lines and small asymmetries, no retouching. Full-body picture of the same invented 34-year-old adult man, 176 cm tall. Lean, with a runner's legs and strong shoulders. Short black hair under a cap (hair #1c1a19). A lean, friendly face shining with sweat, clean-shaven, with a broad nose, laugh lines, and one chipped front tooth. Skin about #6e4431, brown eyes. Wearing a thin sleeveless delivery vest, blank on the front and the back (washed-out teal, #5f8583); a long-sleeved sports top (gray, #6b6e70); light cargo trousers (dark gray, #45474a); running shoes worn through at the toes (gray-blue, #5f6a78); a plain cap with nothing on the front (gray, #6b6e70); a phone with a dark screen, strapped to the right forearm (black, #222326). Standing straight and facing the camera, arms straight and held away from the body at about 40 degrees, empty hands with the fingers slightly apart, feet a little apart. The whole body is in the picture from the top of the head to the soles, with space around it. Camera at chest height, 85 mm lens, 2:3 portrait. Plain mid-gray background, soft overcast light from the front, almost no shadows. No text, no logos.
```

**3. Side.** Reference 1: the front picture you kept.

```text
Edit reference 1. Change only the angle: the same man is now seen exactly from his left side, facing the left edge of the picture, in the same pose. Keep exactly as they are: the blank washed-out teal vest; the phone strapped to his right forearm; the chipped front tooth; the gray cap. Also keep the clothes, colors, light, background, distance and picture size. No text, no logos.
```

**4. Back.** Reference 1: the front picture you kept.

```text
Edit reference 1. Change only the angle: the same man is now seen exactly from behind, in the same pose, and his face can't be seen. Keep his hair, build, clothes and colors exactly as they are, and the light, background, distance and picture size too. No text, no logos.
```

**5. In the game.** Reference 1: the face. Reference 2: the front picture.

```text
Reference 1 gives this person's face, reference 2 his body and clothes: keep both exactly. Photorealistic, muted colors, natural skin with pores, lines and small asymmetries, no retouching. The same man seen through the peephole of an apartment door: a round, wide-angle picture with bent edges and black around it. He is holding a cardboard box on his left shoulder and reading the phone strapped to his raised right forearm, out of breath. He is about a meter from the door, in a narrow, worn hallway with old cream walls and one weak ceiling light. No text, no logos.
```

</details>
