# Week 2: Blueprints in the sandbox

**By the end of this week** you've built, by hand, a can you can pick up with E, carry and drop. It's a practice version in the Sandbox. The real one in week 4 is built differently (in C++, with the server in charge), but you'll understand every idea in it because you built them here first: events, variables, input, traces and attaching.

Blueprints are Unreal's visual scripting: boxes (*nodes*) joined by wires instead of typed code. In this project, Blueprints are for content and quick tuning, and C++ is for the systems underneath. Knowing how to read a simple Blueprint is one of the skills the tech plan lists for your first months.

All of this week happens in the **Sandbox**. Nothing to commit.

[← Week 1](week-1.md) · [The first month](README.md) · [Week 3 →](week-3.md)

---

## Session 6: Your first Blueprint

*Weeknight, about 2 hours*

**Goal:** a lamp that switches on and off when you walk up to it.

1. Open the Sandbox and the `Lvl_DarkRoom` level from session 4.
2. In the Content Drawer, make a folder named `Practice`. Inside it, right-click → **Blueprint Class** → **Actor**. Name it `BP_Lamp` and double-click to open it.
3. In the **Components** panel (top left), click **Add**:
   - **Static Mesh**. In Details, set its **Static Mesh** to any small shape, such as `Shape_Cylinder` from Starter Content. This is the lamp's body.
   - **Point Light**. Move it just above the body.
   - **Box Collision**. Scale it so it's about 2 meters across. This is an invisible trigger zone.
4. Select the Box in Components. In Details, scroll to **Events** and click the **+** next to **On Component Begin Overlap**. A red *event* node appears in the **Event Graph**: it fires whenever something walks into the box.
5. Drag from the event's white arrow and type `Toggle Visibility`. Pick the one that targets the **PointLight**.
6. Drag from that node's white arrow and add **Print String**. Type `Lamp switched` into it. It prints on screen while playing, so you can see the event fire.
7. Click **Compile** (top left), then **Save**.
8. Drag `BP_Lamp` from the Content Drawer into your dark room. Play, walk into it, walk out, walk in again.

**What you just learned:**

- An **Actor** is anything placed in a level. A **Blueprint** is a recipe for one, and every lamp you drag in is a copy of that recipe.
- **Components** are the parts an actor is made of: a mesh to see, a light, a collision box.
- **Events** start things off. White wires decide the order things happen in; colored wires carry values.

If you want a second walkthrough of the same ideas, modules 2 and 3 of Epic's [First Hour in Unreal Engine](https://dev.epicgames.com/documentation/en-us/unreal-engine/first-hour-in-unreal-engine) build a flashlight and a coin pickup. Skip its install module: it uses the Epic Games Launcher, which Linux doesn't have.

**Done when:**

- [ ] Walking into the lamp's box switches the light, and the message prints
- [ ] You can explain the difference between `BP_Lamp` in the Content Drawer and a lamp in the level

---

## Session 7: Variables and debugging

*Weeknight, about 2 hours*

**Goal:** two lamps made from one Blueprint that start differently, and a way to see inside a Blueprint while it runs.

1. Open `BP_Lamp`. In the **My Blueprint** panel, click **+** next to **Variables**. Name it `IsOn`, and set its type to **Boolean** (true or false).
2. Click the closed-eye icon next to `IsOn` so it becomes an open eye. That makes it **Instance Editable**: each lamp in the level can have its own value. Compile.
3. Make the light match `IsOn` when the game starts. Find **Event BeginPlay** in the graph, add **Set Visibility (PointLight)**, then drag `IsOn` from My Blueprint onto the graph, choose **Get**, and wire it into **New Visibility**.
4. Replace the toggle with logic that remembers the state. After the overlap event: **Set IsOn** to **NOT IsOn** (search `NOT Boolean`), then **Set Visibility (PointLight)** to `IsOn`.
5. Add a second variable, `TimesSwitched`, type **Integer**. After each switch, add 1 to it (search `Increment Int`). Then add a **Branch**: if `TimesSwitched` is greater than 5 (search `>`), print `Stop playing with the lights`.
6. Compile and Save. In the level, place a second lamp. Select it, and in Details tick **Is On**. Play: one lamp starts on, one starts off.
7. **Debug it.** Right-click the Branch node → **Add Breakpoint**. Play and walk into a lamp. The game pauses and the Blueprint opens at the Branch. Hover over the wires to see the values. Click **Resume** in the toolbar. Remove the breakpoint when you're done.

**What you just learned:** one Blueprint, many copies, each with its own values. That's exactly how the game will work later: one `BP_Plant`, many plants, each with its own water level and growth.

**Done when:**

- [ ] Two lamps from one Blueprint start differently because of a value you set in the level
- [ ] You've paused a Blueprint with a breakpoint and read a value off a wire

---

## Session 8: Press E

*Weeknight, about 2 hours*

**Goal:** pressing E does something. E will be the game's interact key, for the watering can now and the scale, door and plant later.

Unreal's input system, **Enhanced Input**, splits a key press into two parts:

- An **Input Action** is what the player *means*: "interact", "jump", "move".
- An **Input Mapping Context** says which keys or buttons trigger which actions.

Splitting them means that changing a key later, or adding a controller in stage 4, only touches the mapping, never the game logic.

1. In the Content Drawer, search `IA_`. You'll find the template's Input Actions, such as `IA_Jump`. Open one: it's little more than a name and a value type.
2. In the same folder, right-click → **Input → Input Action**. Name it `IA_Interact`. Open it and check **Value Type** is **Digital (bool)**, a simple on or off.
3. Search `IMC_` and open the mapping context that already lists `IA_Jump`. Click **+** next to **Mappings**, choose `IA_Interact`, click the keyboard icon next to it and press **E**. Save.
4. Open the template's first-person character Blueprint (in `FirstPerson/Blueprints`). In its Event Graph, right-click and search `IA_Interact`. Pick the **EnhancedInputAction IA_Interact** event.
5. From its **Started** pin, add **Print String** with `Interact!`. Compile, Save, Play, press E.

**Extra, if there's time:** a flashlight. In the character's Components, add a **Spot Light** and drag it onto the camera component so it follows your view. Make `IA_Flashlight` on **F** that toggles its visibility. Your studio will be dark at night.

Epic's [Enhanced Input](https://dev.epicgames.com/documentation/en-us/unreal-engine/enhanced-input-in-unreal-engine) page explains the rest, such as triggers for holding a key.

**Done when:**

- [ ] Pressing E prints `Interact!`
- [ ] You can explain what an Input Action is, and what a Mapping Context is

---

## Session 9: What am I looking at?

*Weeknight, about 2 hours*

**Goal:** pressing E tells you what you're looking at, if it's within arm's reach. That's the first half of picking something up.

The tool for this is a **line trace**: an invisible ray fired from the camera that reports the first thing it hits.

In the character Blueprint, after the `IA_Interact` **Started** pin:

1. Drag the camera component from Components into the graph. From it, get **Get World Location**. That's where the ray starts.
2. From the camera, also get **Get Forward Vector** (the direction you're facing). Multiply it by `250` (search `*`), then add the start location to it (search `+`). That's a point 250 cm in front of your eyes, where the ray ends.
3. Add **Line Trace By Channel**. Wire in the start and end, and set **Draw Debug Type** to **For Duration**, so you can see the ray as a line while playing.
4. From the trace's **Return Value** (true if it hit something), add a **Branch**.
   - **True:** drag from **Out Hit** → **Break Hit Result**. From its **Hit Actor**, add **Get Display Name** and print it.
   - **False:** print `Nothing in reach`.
5. Compile, Play. Press E at the floor, a wall, a lamp, the sky. Then stand behind a wall from a lamp and press E toward the lamp.
6. Tidy up: select the camera nodes, the math and the trace (not the Branch or the prints), right-click → **Collapse to Function**, and name it `FindThingInReach`. A **function** is a named, reusable piece of Blueprint. Wires that crossed the edge of your selection become the function's inputs and outputs, so it still hands back **Return Value** and **Out Hit**. Play again to check nothing changed.

**What you just learned:** a trace stops at the first solid thing it hits. That's why you'll never be able to pick something up through a wall, without writing any extra rule for it. 250 cm is your *reach*, one of the first numbers you'll tune for feel.

**Done when:**

- [ ] E prints the name of whatever you look at within reach, and `Nothing in reach` at the sky
- [ ] You've seen the trace stop at a wall

---

## Session 10: Pick it up

*Weekend, about 5 hours*

**Goal:** walk up to a can, press E to pick it up, carry it around, press E again to drop it, and watch it fall to the floor.

### Make the can

1. In `Practice`, create an Actor Blueprint named `BP_Pickup`.
2. Add a **Static Mesh** component with `Shape_Cylinder`, scaled down to about can size (around 30 cm tall). Then drag the Static Mesh onto **DefaultSceneRoot** to make it the *root* component.
   - Why: with physics on, only the root component carries the whole actor along. Leave a physics mesh as a child and the actor gets left behind when the mesh moves. This catches out a lot of people.
3. Select the mesh. In Details → **Physics**, tick **Simulate Physics**. Place a few cans in the room and Play: they should sit on the floor and tip over if you walk into them.
4. Add two **functions** to `BP_Pickup` (in My Blueprint, **+** next to Functions):
   - `PickUp`, with one input named `HoldPoint`, of type **Scene Component**. Inside: **Set Simulate Physics** (mesh) to off, **Set Collision Enabled** (mesh) to **No Collision** so the can doesn't shove you around while you carry it, then **Attach Actor To Component** with Parent = `HoldPoint` and the location and rotation rules set to **Snap to Target**.
   - `Drop`. Inside: **Detach From Actor** (rules **Keep World**), **Set Collision Enabled** back to **Query and Physics**, and **Set Simulate Physics** on.

### Teach the character to carry

5. In the character Blueprint, add a **Scene Component** named `HoldPoint`, as a child of the camera. Set its location to about X 60, Y 20, Z -20: a little in front, to the right and down, where a hand would be.
6. Add a variable `HeldThing`. For its type, search `BP_Pickup` and choose **Object Reference**.
7. Rebuild the `IA_Interact` **Started** logic:
   - Add an **Is Valid** check on `HeldThing` (am I carrying something?).
   - **Valid:** call `Drop` on `HeldThing`, then **Set HeldThing** with nothing plugged in, which clears it.
   - **Not valid:** call `FindThingInReach`, break its **Out Hit** and take the **Hit Actor**. **Cast To BP_Pickup** (a *cast* asks "is this thing a pickup?"). On success, call `PickUp` with `HoldPoint`, then **Set HeldThing** to it. On failure, print `Can't pick that up`.
8. Compile, Save, Play.

### Test it like a tester

Try every one of these, and fix what fails before moving on:

- [ ] Pick up a can, walk around, look up and down: it stays in your hand
- [ ] Drop it: it falls and lands on the floor
- [ ] Drop it while walking, while jumping, and while looking straight down
- [ ] Press E at the wall, the floor and the lamp: nothing is picked up
- [ ] Press E at a can behind a wall: nothing is picked up
- [ ] Press E very fast, ten times
- [ ] Pick up a can, drop it, pick up a different one

You'll notice the can pokes through walls while you carry it. Real games handle that later; ignore it for now.

**Stuck?** Take a screenshot of the graph (the Print Screen key opens Spectacle on KDE), save it, and ask Claude:

> Here's a screenshot of my Blueprint: ~/Pictures/Screenshots/graph.png. When I press E to drop the can it stays in the air. What's wrong?

**Stretch, if you finish early:**

- **Throw it.** In `Drop`, after physics is back on, add **Add Impulse** to the mesh pointing where you're looking, with **Vel Change** ticked.
- **Ask Claude how a Blueprint Interface would replace the cast**, so E could work on doors and lamps too. The real game uses the same idea.

Keep the Sandbox and this can. You'll use them again in [session 16](week-4.md#session-16-why-the-server-is-in-charge) to see what happens with two players.

**Done when:**

- [ ] Every line in the test list above passes
- [ ] You can explain, in your own words, what `FindThingInReach`, the cast and `HoldPoint` each do

---

[← Week 1](week-1.md) · [The first month](README.md) · [Week 3: Gray-box the studio →](week-3.md)
