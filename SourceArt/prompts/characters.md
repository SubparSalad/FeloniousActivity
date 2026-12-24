# The cast: how to use the character sheets

Everybody in the game has to look like the same person every time you see them: at the peephole, on the street, in court. A generator forgets, so these sheets remember.

- [The demo's people](cast-demo.md): the 13 people the one-room demo shows.
- [The regulars who come later](cast-block.md): 4 more, one a week after the first fortnight.
- [The crew you can hire](cast-crew.md): 11 more for Update 2.
- [The rival crews](cast-rivals.md): 10 more, from stage 3 on. That page gives some of their story away.

![Everybody side by side, at their real heights and in their real colors](../Characters/cast-lineup.svg)

**Nothing has been generated and nothing has been spent.** This is for the art pass in demo versions 5 and 6, after the fun check. Until then the [gray boxes](../later-models.md#the-people-at-the-door) stand in, and the sheets use the same heights and shapes.

- [Before anything is made](#before-anything-is-made)
- [What's on a sheet](#whats-on-a-sheet)
- [Making one person](#making-one-person)
- [Is it still the same person?](#is-it-still-the-same-person)
- [The cat, the dog and a photo](#the-cat-the-dog-and-a-photo)
- [Who has no sheet](#who-has-no-sheet)
- [Changing somebody](#changing-somebody)
- [What hasn't been tested](#what-hasnt-been-tested)

## Before anything is made

1. **Say yes to the spending,** and check the price on the day. Each page says about how much it would take. Together they're more pictures than the [art plan](https://claude.ai/artifact/1BUEazXGHSdCpEDwD9VEwt) counted on for the whole demo, so do Lenny first, then decide about the rest.
2. **Use paid plans only.** ElevenLabs' free plan has no commercial license, and on Meshy's free plan anybody may reuse the model.
3. **Switch this repository to private** before the first generated file is committed.
4. **Give each file a row** in [`../asset-log.csv`](../asset-log.csv): file, model, prompt, date, plan and generation ID. The Steam disclosure is written from it.

## What's on a sheet

| Part | What it's for |
| --- | --- |
| Age, body, hair, face | The words that go into the prompts, always the same ones |
| Clothes, each with a color | One color for each piece. They're all muted, because the plant is the only strong green and nothing in the building is loud |
| How they stand | For the person who picks or makes their animations. It isn't in the prompts for the model: see step 4 below |
| Made by itself | Glasses, a scarf, headphones, a bag. Thin and loose things come out as lumps, so they're made apart and put on in Unreal |
| **Never changes** | Three to five things. If one is wrong, it's the wrong person, however good the picture is |

**New clothes mean something.** Almost everybody wears things until they fall apart. Mitch's jacket still has its folds and a tag, Tobes has no mark on him, and Plumber's work jacket has never worked. The Pressers' jackets are always just ironed. Don't let a generator make those look lived-in, or anybody else look new.

## Making one person

Use one image model for the whole cast. On 22 December 2026 ElevenLabs' own guide named **Nano Banana Pro** (`gemini-3-pro-image`) for keeping one character the same across many pictures. Look again on the day, then stay with your choice.

1. **The face.** Paste prompt 1. Make four and keep one. This is the most important choice, because everything after it copies this picture. Throw a face away if it reminds you of anybody real, or if you'd ask that person for ID.
2. **The front.** Give it the face as reference 1 and paste prompt 2.
3. **The side and the back.** Give it the *front* picture each time, never the side for the back. Each copy of a copy drifts a little further.
4. **Look before you go on.** The arms are clear of the body, both legs can be seen, the hands are empty, and the person stands straight. Lenny's stoop and Ivo's bent neck come from their animation. If they're in the model as well, they bend twice.
5. **The model.** In Meshy, use **Multi-Image to 3D** with the front picture first, then the side and the back:

   | Setting | Value |
   | --- | --- |
   | Pose | A-pose |
   | Remesh | On, about 30,000 triangles |
   | PBR textures | On, 4K |
   | Remove lighting | On |
   | Image enhancement | Off, so it doesn't "improve" the face |
   | Rigging height | The height on the sheet, in meters |

6. **In the game.** Prompt 5 is a picture to compare with, not something to import. Stand the model in the hallway, look through the peephole, and hold the two side by side.
7. **Other clothes,** such as Lenny on his bad night, start from the front picture again and need their own side, back and model.

**Every word on their clothes is typed in Unreal,** and so is every badge and label. That's why the prompts ask for blank ones.

## Is it still the same person?

Put the new picture next to the face you kept, and go down the list:

- [ ] Everything under **Never changes** is there, and on the right side. Left always means *their* left
- [ ] They read as their age. Everybody in the game is an adult, and Juno (22), Rory (23), Tansy and Teddy (24) have to look it at a glance
- [ ] The colors are close to the sheet's, in the same light
- [ ] There's no writing, no logo, and no badge that looks like a real one
- [ ] They don't look like anybody real
- [ ] In a small, black and white copy you can still tell them from the others

**One thing wrong?** Edit the picture instead of making a new one. Say what to change and what to keep: *"Edit reference 1. Change only the watch: move it to her left wrist. Keep everything else exactly the same."*

**The face drifted?** Go back to the picture you kept in step 1. Never use the drifted one as a reference.

## The cat, the dog and a photo

Meshy's skeletons are for people, so the animals are made in a few fixed poses, like [their gray boxes](../later-models.md#the-people-at-the-door).

**Sergeant,** Doreen's cat. Never changes: the white bib, the torn tip of the left ear, the weight.

```text
Photorealistic, muted colors. A heavy, middle-aged gray tabby cat with dark stripes, a white bib and white front paws, a broad face, yellow-green eyes and a small tear in the tip of the left ear. Sitting upright and facing the camera like a guard. No collar. Plain mid-gray background, soft overcast light from the front, almost no shadows. The whole cat is in the picture. No text, no logos.
```

**Lawsuit,** Mr. Pruitt's dog, the size of a loaf of bread. Never changes: the size, the folded ears, the dull red collar.

```text
Photorealistic, muted colors. A very small adult mixed-breed dog, about 22 cm tall, with a short wiry tan and gray coat, folded ears, a gray muzzle, dark eyes and a thin tail held up. A plain dull red collar with nothing on it. Standing side-on with its head turned to the camera, unimpressed. Plain mid-gray background, soft overcast light from the front, almost no shadows. The whole dog is in the picture. No text, no logos.
```

For the other poses, edit the picture you kept: *walking with its tail straight up* and *held against somebody's chest* for Sergeant, *sitting* and *with its nose to the floor* for Lawsuit.

**Lenny's photo from the bus garage** (the gift `SM_Gift_BusPhoto`). He's the one with the hair, about thirty years ago. Give it the face you kept for Lenny as reference 1.

```text
Reference 1 gives the face of the man in the middle, but thirty years earlier: he is about 28, an adult, with the same long face, big straight nose and heavy eyebrows, and a great deal of thick brown hair. A faded color photograph of eleven adult bus mechanics in blue-gray overalls, standing in two rows in front of a cream and brown city bus in a garage. The man in the middle holds up a large wrench with both hands, as proud as if it were a fish he had caught. Everybody else is an invented person too, each with a different face. Slightly soft, colors gone warm with age, a thin white border. No text, no logos.
```

## Who has no sheet

| Who | Why |
| --- | --- |
| Ash | Yours to make. The six starting looks are in [Data/Character](../../Data/Character/README.md), and no line ever says what Ash looks like |
| Mom, Marjorie, Denise, Odile Penn, Buck Tarrant | Only ever a voice or a text |
| The unknown number | The phone never shows a face, and that's the point. Whoever it is has a sheet on [the rivals' page](cast-rivals.md), which gives it away |
| The second person of a kind | Anybody hired after the first trimmer or runner is put together from the parts in [Data/Character](../../Data/Character/README.md), at an adult age |
| The people you meet after an arrest | Stage 2: the lawyer, the detective and the judge are next when that stage gets its art |

## Changing somebody

1. Tell Claude who and what, such as *"Wren's hair should be red."*
2. Claude changes one cell in [cast-looks.csv](../Characters/cast-looks.csv) or [cast-clothes.csv](../Characters/cast-clothes.csv) and runs `python3 Tools/cast_sheets.py build`. The sheet, every prompt and the lineup follow.
3. Pictures that were already made don't. Start that person again from the first prompt that changed.

`bash Tools/check-repo.sh` checks the sheets before every push. It stops when somebody at the door, on the crew or in a rival crew has no sheet, when a height doesn't match the gray box, when clothes are too loud, when two people look too much alike, and when a prompt would ask for somebody young or somebody famous. Ages come straight from the story's tables.

**Decided here for the first time:** skin, eyes, most hair colors, the colors of the clothes, and everything about how the crew of Update 2 looks. The door guide, the gray boxes and the rivals' story already had the rest. If somebody isn't how you pictured them, say so. It costs nothing until the first picture is made.

## What hasn't been tested

- **All of it.** No prompt here has been run. Lenny is the test: if his front, side and back come out as one man, the rest should follow.
- **Meshy with these pictures.** The settings come from [its documentation](https://docs.meshy.ai/en/api/multi-image-to-3d), and the rules about poses and long coats from [its rigging page](https://www.meshy.ai/developers/cookbook/recipes/rig-3d-character/), read on 22 December 2026. Nadia's coat and Doreen's robe are the likeliest to go wrong.
- **Faces up close.** The art plan calls generated faces weak at arm's length. Through a peephole or a 9.6 cm gap they should do. Ms. Varga and Sal come inside, so look hardest at those two.
