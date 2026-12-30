"""Tests for the one-room demo's models, made by Tools/make-demo-plant.py and Tools/make-demo-gear.py: the names,
sizes, pivots, UVs and vertex colors that the room, its Blueprints and its materials count on.

The models are built in memory, so nothing is written into SourceArt. They need numpy and are skipped without it.

Run them from anywhere:  python3 -m unittest discover -s Tools/tests
"""

import copy
import functools
import importlib.util
import json
import struct
import sys
import tempfile
import unittest
from pathlib import Path

TOOLS = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(TOOLS))
NUMPY = importlib.util.find_spec("numpy")
NEEDS_NUMPY = unittest.skipUnless(NUMPY, "needs numpy")  # GitHub's test machine has none
if NUMPY:
    import numpy as np

STAGES = ("Seedling", "Vegetative", "Flowering", "Ripe")
LAMP = "SM_GrowLamp_GC75"
BAGS = ("SM_Baggie_Empty", "SM_Baggie_Part", "SM_Baggie_Filled")
# What the two scripts make, as folder/name. The game and the guides ask for the files by these names.
EXPECTED = [f"Growing/SM_Plant_{stage}{look}" for stage in STAGES for look in ("", "_Thirsty", "_Hungry", "_Burnt")] + [
    *(f"Growing/SM_Plant_Tall_{stage}{look}" for stage in STAGES[1:] for look in ("", "_Thirsty", "_Hungry", "_Burnt")),
    "Growing/SM_Plant_Tall_Overripe", "Growing/SM_Plant_Overripe", "Growing/SM_Plant_Dead", "Growing/SM_Bud", f"Growing/{LAMP}",
    "Products/SM_Scale_Pocket", *(f"Products/{bag}" for bag in BAGS)]


def script(name):
    """A script from Tools/ as a module. Ask for the model scripts only where numpy is: without it they stop Python."""
    return importlib.import_module(name)


@functools.lru_cache(maxsize=None)
def plants():
    """Each plant with its parts by slot, as they go into the file. Built once: it takes a few seconds."""
    return tuple((model, model.merged()) for model in script("make-demo-plant").plants())


@functools.lru_cache(maxsize=None)
def gear():
    """The same for the trimmed bud, the lamp, the scale and the bags."""
    models = [script("make-demo-plant").trimmed_bud(), *script("make-demo-gear").models()]
    return tuple((model, model.merged()) for model in models)


def gear_parts(name):
    return next(parts for model, parts in gear() if model.name == name)


def points(parts):
    return np.concatenate([part.pos for part in parts.values()])


def stage_of(name):
    """Whose size a plant keeps: its own stage's. Overripe and Dead are looks of the ripe plant."""
    stage = name.replace("_Tall_", "_").split("_")[2]
    return stage if stage in STAGES else "Ripe"


def healthy(name):
    """The healthy plant a look belongs to: the same stage of the same strain."""
    return f"SM_Plant_{'Tall_' if '_Tall_' in name else ''}{stage_of(name)}"


def bounds(name):
    """The lowest and highest corner in MODEL_BOUNDS of Tools/make-studio-plan.py, in the axes the models are
    built in: Unreal shows a script's -Y as +Y."""
    x0, x1, y0, y1, z0, z1 = script("make-studio-plan").MODEL_BOUNDS[name]
    return (x0, -y1, z0), (x1, -y0, z1)


def colors(path):
    """The COLOR_0 accessor and its numbers for every part in a .glb file."""
    data = path.read_bytes()
    length = struct.unpack_from("<I", data, 12)[0]   # after 12 bytes of header: the JSON's length, its name, the JSON
    doc, blob = json.loads(data[20:20 + length]), data[28 + length:]
    found = []
    for primitive in doc["meshes"][0]["primitives"]:
        accessor = doc["accessors"][primitive["attributes"]["COLOR_0"]]
        start = doc["bufferViews"][accessor["bufferView"]]["byteOffset"]
        kind = {5121: "u1", 5126: "<f4"}[accessor["componentType"]]
        found.append((accessor, np.frombuffer(blob, kind, accessor["count"] * 4, start).reshape(-1, 4)))
    return found


@NEEDS_NUMPY
class Files(unittest.TestCase):
    def test_every_model_is_made_exactly_once(self):
        self.assertCountEqual([f"{model.folder}/{model.name}" for model, _ in plants() + gear()], EXPECTED)

    def test_vertex_colors_are_bytes_only_when_small_color_is_set(self):
        seedling = next(model for model, _ in plants() if model.name == "SM_Plant_Seedling")   # small, and has leaves
        read = {}
        with tempfile.TemporaryDirectory() as folder:
            for small in (True, False):
                model = copy.copy(seedling)
                model.small_color = small
                path = Path(folder) / f"small_color_{small}.glb"
                script("meshkit").write_glb(model, path, "Tools/tests", "1")
                read[small] = colors(path)
        self.assertEqual(len(read[True]), len(seedling.slots))
        for (as_bytes, rounded), (as_floats, exact) in zip(read[True], read[False]):
            self.assertEqual((as_bytes["componentType"], as_bytes.get("normalized")), (5121, True))
            self.assertEqual((as_floats["componentType"], as_floats.get("normalized")), (5126, None))
            np.testing.assert_allclose(rounded / 255, exact, rtol=0, atol=0.5 / 255 + 1e-6)


@NEEDS_NUMPY
class Shapes(unittest.TestCase):
    def test_no_model_has_a_fault(self):
        unchecked = script("meshkit").FIRST_DATE
        for model, _ in plants() + gear():
            with self.subTest(model.name):
                self.assertNotEqual(model.made, unchecked, "faults() passes models of this date without looking")
                self.assertEqual(model.faults(), [])

    def test_every_model_keeps_to_its_triangle_budget(self):
        for models, budget in ((plants(), 45_000), (gear(), 30_000)):
            for model, parts in models:
                with self.subTest(model.name):
                    self.assertLessEqual(sum(len(part.idx) for part in parts.values()) // 3, budget)

    def test_plants_and_gear_stay_inside_the_studio_plans_widths(self):
        for model, parts in plants() + gear():
            planned = f"SM_Plant_{stage_of(model.name)}" if model.name.startswith("SM_Plant_") else model.name
            if planned == "SM_Baggie_Part":
                planned = "SM_Baggie_Filled"      # the plan has no half-full bag: it's the same bag
            low, high = bounds(planned)
            where = points(parts)
            with self.subTest(model.name):
                for axis, letter in enumerate("xy"):
                    self.assertGreaterEqual(where[:, axis].min(), low[axis] - 1e-6, letter)
                    self.assertLessEqual(where[:, axis].max(), high[axis] + 1e-6, letter)

    def test_healthy_plants_reach_their_stage_height_and_no_look_is_taller(self):
        for model, parts in plants():
            stage = stage_of(model.name)
            top, height = points(parts)[:, 2].max(), bounds(f"SM_Plant_{stage}")[1][2]   # 7, 33, 51 and 60 cm
            if "_Tall_" in model.name:
                height = script("make-demo-plant").TALL[stage]      # the tall strain's own: 46, 76 and 90 cm
            with self.subTest(model.name):
                self.assertLessEqual(top, height + 0.01)
                if model.name == healthy(model.name):
                    self.assertGreaterEqual(top, height - 0.01)

    def test_nothing_reaches_below_the_floor(self):
        for model, parts in plants() + gear():
            if model.name == LAMP:      # it hangs under its pivot: see the lamp's own tests
                continue
            for slot, part in parts.items():
                # The pivot is the middle of the stem's flat foot, and the stem leans a little, so half of that
                # foot is a hair under the soil. Stems may be half a millimeter under, nothing else at all.
                floor = -0.05 if slot.startswith("Graybox_Stem") else -1e-6
                with self.subTest(model.name, slot=slot):
                    self.assertGreaterEqual(part.pos[:, 2].min(), floor)

    def test_every_look_of_a_stage_stands_on_the_same_stem_foot(self):
        feet = {}
        for model, parts in plants():
            stem = parts.get("Graybox_Stem") or parts.get("Graybox_Stem_Dead")
            feet[model.name] = stem.pos[stem.pos[:, 2] < 0.05]
        for name, foot in feet.items():
            with self.subTest(name):
                self.assertLess(np.linalg.norm(foot, axis=1).min(initial=np.inf), 1e-6, "no stem foot at the pivot")
                if name != "SM_Plant_Dead":   # built on the flowering stems: it only shares the pivot
                    apart = np.linalg.norm(foot[:, None] - feet[healthy(name)][None], axis=2)
                    self.assertLessEqual(max(apart.min(axis=0).max(), apart.min(axis=1).max()), 0.05)

    def test_leaf_slots_carry_sag_and_distance_along_from_0_to_1(self):
        for model, parts in plants():
            leaves = [part for slot, part in parts.items() if slot.startswith("Graybox_Leaf")]
            with self.subTest(model.name):
                self.assertTrue(model.droop, "the file only gets vertex colors when droop is set")
                for part in leaves:
                    for numbers in (part.alpha, part.along):
                        self.assertGreaterEqual(numbers.min(), 0)
                        self.assertLessEqual(numbers.max(), 1)
                # and they say something: the leaves can sag, and their tips are marked as tips
                self.assertGreater(max(part.alpha.max() for part in leaves), 0)
                self.assertGreater(max(part.along.max() for part in leaves), 0.9)


@NEEDS_NUMPY
class Gear(unittest.TestCase):
    def test_the_lamps_lit_face_is_6_55_cm_under_its_pivot(self):
        parts = gear_parts(LAMP)
        self.assertAlmostEqual(parts["Graybox_Emitter"].pos[:, 2].min(), -6.55, delta=0.001)
        self.assertGreaterEqual(points(parts)[:, 2].min(), -6.551, "something hangs below the lit face")

    def test_the_lamps_top_is_its_pivot(self):
        self.assertAlmostEqual(points(gear_parts(LAMP))[:, 2].max(), 0.0, delta=0.01)

    def test_the_scales_platform_top_is_2_3_cm_up(self):
        parts = gear_parts("SM_Scale_Pocket")
        self.assertAlmostEqual(parts["Graybox_Metal"].pos[:, 2].max(), 2.3, delta=0.01)      # the steel plate
        self.assertLessEqual(points(parts)[:, 2].max(), 2.3 + 1e-6, "something stands higher than the platform")

    def test_the_scales_screen_is_mapped_from_0_to_1(self):
        uv = gear_parts("SM_Scale_Pocket")["Graybox_Screen"].uv
        np.testing.assert_allclose([uv.min(axis=0), uv.max(axis=0)], [(0, 0), (1, 1)], rtol=0, atol=1e-9)

    def test_bags_fit_7_5_by_10_cm(self):
        for name in BAGS:
            where = points(gear_parts(name))
            with self.subTest(name):
                self.assertLessEqual(np.abs(where[:, 0]).max(), 3.75 + 1e-6)
                self.assertLessEqual(np.abs(where[:, 1]).max(), 5.0 + 1e-6)

    def test_only_the_part_and_full_bags_have_a_label_mapped_from_0_to_1(self):
        labels = {model.name: parts["Graybox_Label"] for model, parts in gear() if "Graybox_Label" in parts}
        self.assertEqual(sorted(labels), ["SM_Baggie_Filled", "SM_Baggie_Part"])
        for name, label in labels.items():
            with self.subTest(name):
                uv = [label.uv.min(axis=0), label.uv.max(axis=0)]
                np.testing.assert_allclose(uv, [(0, 0), (1, 1)], rtol=0, atol=1e-9)


if __name__ == "__main__":
    unittest.main()
