"""The wall clock's level, L_Studio_Clock."""

import unreal

ROWS = ["WallClock", "WallClock_HourHand", "WallClock_MinuteHand"]
CLOCK = (4, 20)  # The time the level is saved showing. In the game the hands follow the game's clock.
USABLE = {"WallClock": "WallClock"}  # AWallClock turns them.


def wire(placed, kit):
    """Turns the two hands, about the axis out of the clock's face, to CLOCK, and hands them to the clock."""
    math = unreal.MathLibrary
    hours, minutes = CLOCK
    for name, degrees in (("WallClock_HourHand", (hours % 12) * 30 + minutes * 0.5),
                          ("WallClock_MinuteHand", minutes * 6)):
        hand = placed[name]
        # In the mesh a hand points to 12 along its long axis and floats in front of the pivot,
        # out of the face. Read both directions from the mesh, so the import's axes don't matter.
        box = hand.static_mesh_component.static_mesh.get_bounding_box()
        center = [(box.max.x + box.min.x) / 2, (box.max.y + box.min.y) / 2, (box.max.z + box.min.z) / 2]
        size = [box.max.x - box.min.x, box.max.y - box.min.y, box.max.z - box.min.z]
        long_axis = size.index(max(size))
        face_axis = max((i for i in range(3) if i != long_axis), key=lambda i: abs(center[i]))
        turn = hand.get_actor_rotation()
        axes = []
        for axis in (long_axis, face_axis):
            local = [0.0, 0.0, 0.0]
            local[axis] = 1.0 if center[axis] > 0 else -1.0
            axes.append(math.greater_greater_vector_rotator(unreal.Vector(*local), turn))
        twelve, out = axes
        # The viewer looks against `out`; their right hand side is up x forward.
        right = math.cross_vector_vector(twelve, unreal.Vector(-out.x, -out.y, -out.z))
        angle = math.deg_cos(degrees), math.deg_sin(degrees)
        want = unreal.Vector(twelve.x * angle[0] + right.x * angle[1],
                             twelve.y * angle[0] + right.y * angle[1],
                             twelve.z * angle[0] + right.z * angle[1])
        for signed in (degrees, -degrees):
            spin = math.rotator_from_axis_and_angle(out, signed)
            got = math.greater_greater_vector_rotator(twelve, spin)
            if math.dot_vector_vector(got, want) > 0.999:
                hand.set_actor_rotation(math.compose_rotators(turn, spin), False)
                break
        else:
            raise AssertionError(name + ": could not turn the hand to the time")
        hand.static_mesh_component.set_mobility(unreal.ComponentMobility.MOVABLE)
        # Which way round this face a turn about `out` goes: a quarter turn shows.
        quarter = math.greater_greater_vector_rotator(twelve, math.rotator_from_axis_and_angle(out, 90))
        way = 1.0 if math.dot_vector_vector(quarter, right) > 0 else -1.0
        clockwise = unreal.Vector(out.x * way, out.y * way, out.z * way)
    clock = placed["WallClock"]
    clock.set_editor_properties({"hour_hand": placed["WallClock_HourHand"], "minute_hand": placed["WallClock_MinuteHand"],
                                 "clockwise_axis": clockwise, "placed_at_minute": hours * 60 + minutes})
    # The game state reads this table for how long a day takes and when a new run's clock starts.
    kit.table("Data/Core/DT_GameRules.csv", unreal.GameRulesRow, "VersionOne")
