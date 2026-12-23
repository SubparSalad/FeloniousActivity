"""Tests for Tools/status.py, in a small repository made for each test.

Run them from anywhere:  python3 -m unittest discover -s Tools/tests
"""

import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

TOOLS = Path(__file__).resolve().parent.parent

SYSTEMS = """
[[system]]
name = "The plant"
about = "It grows."
stage = "1"
design = ["@/plant.md"]
numbers = ["Data/Growing"]
unreal = ["BP_Plant"]
weeks = "Build week 5"
guide = "@/plant.md#build-it"

[[system]]
name = "Heat"
about = "It builds."
stage = "2"
design = ["@/heat.md"]
coming = ["code"]
"""

TODAY = 'today = { text = "Play [the plant](@/plant.md#build-it)." }\n'

# The two label pictures, as the summary writes them.
TESTED = "![Tested, switched off](pictures/label-tested.svg)"
PLANNED = "![Only planned](pictures/label-planned.svg)"

PLAN = """
private = {}
""" + TODAY + """list = [{ heading = "@/plant.md#decisions-for-you", time = "now", later = { P3 = "2" } }]
[ignore]
pages = ["@/README.md", "@/roadmap.md", "@/mobile-game.md"]
[[group]]
stage = "1"
title = "Version one"
row = "**One room:** a plant"
when = "Now"
[[group]]
stage = "2"
title = "Stage 2"
row = "**Heat:** a knock"
when = "Later"
[[step]]
name = "The project"
part = "Week 1"
guide = "@/plant.md"
start = "@/plant.md#build-it"
first = "Make it"
found = ["Game.uproject"]
[[step]]
name = "The plant"
part = "Week 5"
guide = "@/plant.md"
start = "@/plant.md#build-it"
first = "Grow it"
found = ["BP_Plant"]
box = "Weeks 5"
[[time]]
key = "now"
title = "Now"
[[time]]
key = "2"
title = "Before stage 2"
[[read]]
title = "Start"
pages = [{ page = "@/plant.md", why = "It's short." }]
"""

PLANT = """# The plant

## Build it

Steps.

## Decisions for you

| # | Question | Recommendation |
| --- | --- | --- |
| P1 | Is it **green**? | Yes, see [heat](heat.md) & <script>alert(1)</script> |
| P2 | Is it tall? | Decided: no |
| P3 | Does it sing? | No |
"""


# The browser version's build order: one step of two is built.
MOBILE = """# Phone game

## The build order

| | Step | Done when |
| --- | --- | --- |
| 1 | **A goal**. *Built* | It shows |
| 2 | **A sale** | It pays |
"""

# The front page, with its two number markers and nothing between them yet.
START = "<!-- The numbers from here to the next marker are made by python3 Tools/status.py. Don't change them by hand. -->"
END = "<!-- End of the numbers made by python3 Tools/status.py. -->"
FRONT = f"# Game\n\n{START}\n\n{END}\n\nMore words.\n"


def named(text):
    """Puts the docs folder where the tests write @. A made-up page written out would fail Tools/check-docs.py."""
    return text.replace("@/", "docs" + "/")


class StatusTest(unittest.TestCase):
    def setUp(self):
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        self.root = Path(folder.name)
        for name in ("status.py", "status/page.html"):
            self.write(f"Tools/{name}", (TOOLS / name).read_text(encoding="utf-8"))
        self.write("Tools/status/systems.toml", SYSTEMS)
        self.write("Tools/status/plan.toml", PLAN)
        self.write("@/roadmap.md", "# Roadmap\n\n### Stage 1: One room 🔨\n\n- [ ] Weeks 5: a plant\n\n### Stage 2: Heat\n")
        self.write("@/README.md", "# Docs\n")
        self.write("@/plant.md", PLANT)
        self.write("@/heat.md", "# Heat\n")
        self.write("@/mobile-game.md", MOBILE)
        self.write("README.md", FRONT)
        for label in ("tested", "planned"):
            self.write(f"@/pictures/label-{label}.svg", "<svg/>\n")
        self.write("Data/" + "Growing/Plant.csv", "Name\n")
        self.write(".gitignore", "Saved/\n")
        subprocess.run(["git", "init", "-q"], cwd=self.root, check=True)
        self.run_script()

    def write(self, name, text):
        path = self.root / named(name)
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(named(text), encoding="utf-8")

    def run_script(self, *arguments, code=0):
        done = subprocess.run([sys.executable, "Tools/status.py", *arguments], cwd=self.root, capture_output=True, text=True)
        self.assertEqual(done.returncode, code, done.stdout + done.stderr)
        return done.stdout

    def summary(self):
        return (self.root / named("@/status.md")).read_text(encoding="utf-8")

    def front(self):
        return (self.root / "README.md").read_text(encoding="utf-8")

    def test_the_front_page_numbers_go_between_the_markers(self):
        top, rest = self.front().split(START)
        inside, bottom = rest.split(END)
        self.assertEqual((top, bottom), ("# Game\n\n", "\n\nMore words.\n"))
        self.assertTrue(inside.startswith("\n\n**The browser version is 50% of the way** through its plan as a phone game: "
                                          "1 of 2 steps is built.\n\n| The 3D game, stage by stage | Groundwork | Built in 3D |\n"))
        self.assertIn("| **One room:** a plant | 100% | 0% |\n| **Heat:** a knock | 50% | 0% |\n", inside)
        self.assertTrue(inside.endswith("about once a week.\n\n"))
        self.assertIn("| Version one, now | 100% | 0% |\n| Stage 2 | 50% | 0% |", self.summary())
        self.assertNotIn("README.md changed", self.run_script())
        self.write("README.md", FRONT)
        self.assertIn("commit README.md together with " + named("@/status.md"), self.run_script())

    def test_groundwork_rounds_down_and_untested_code_doesnt_count(self):
        self.write("Plugins/" + "FeloniousSim/Source/FeloniousSim/Public/Heat/Made.h", "struct FHeat {};\n")
        written = SYSTEMS.replace('coming = ["code"]', 'code = ["Heat"]\nnumbers = ["Data/Growing"]')
        self.write("Tools/status/systems.toml", written)
        self.run_script()
        self.assertIn("| **Heat:** a knock | 66% | 0% |", self.front())  # Design and numbers of three.
        self.write("Plugins/" + "FeloniousSim/Tests/MadeHeatTests.cpp", "SIM_TEST(HeatFades)\n{\n}\n")
        self.write("Tools/status/systems.toml", written + 'tests = ["MadeHeatTests.cpp"]\n')
        self.run_script()
        self.assertIn("| **Heat:** a knock | 100% | 0% |", self.front())

    def test_built_in_3d_rises_when_the_assets_arrive(self):
        self.write("Tools/status/systems.toml", SYSTEMS.replace('unreal = ["BP_Plant"]', 'unreal = ["BP_Plant", "BP_Lamp"]')
                   + '\n[[system]]\nname = "Smell"\nabout = "It drifts."\nstage = "2"\ndesign = ["@/heat.md"]\n'
                   + 'unreal = ["BP_Smell"]\n')
        self.write("Content/Plants/BP_Plant.uasset", "")
        self.write("Content/Heat/BP_Smell.uasset", "")
        self.run_script()
        self.assertIn("| **One room:** a plant | 100% | 50% |", self.front())
        # Heat names no asset yet, so the one that arrived for its stage isn't the whole of it.
        self.assertIn("| **Heat:** a knock | 66% | 50% |", self.front())
        self.write("Content/Plants/BP_Lamp.uasset", "")
        self.run_script()
        self.assertIn("| **One room:** a plant | 100% | 100% |", self.front())

    def test_a_build_order_that_cant_be_read_is_never_a_silent_zero(self):
        for page in (MOBILE.replace("## The build order", "## Another plan"), "# Phone game\n\n## The build order\n\nSoon.\n"):
            self.write("@/mobile-game.md", page)
            out = self.run_script("--check", code=1)
            self.assertIn(named("@/mobile-game.md"), out)

    def test_front_page_numbers_that_are_only_behind_pass(self):
        self.becomes_main()
        self.write("@/mobile-game.md", MOBILE + "| 3 | **A sticker** | It sticks |\n")
        self.assertIn("README.md's numbers are behind, which is fine", self.run_script("--check"))

    def test_front_page_numbers_changed_on_the_branch_have_to_be_right(self):
        self.becomes_main()
        self.write("README.md", self.front().replace("| 100% | 0% |", "| 100% | 80% |"))
        self.assertIn("were changed on this branch", self.run_script("--check", code=1))
        self.run_script()
        self.assertIn("README.md's numbers match", self.run_script("--check"))

    def test_the_first_numbers_on_a_branch_have_to_be_right(self):
        numbers = self.front()
        self.write("README.md", "# Game\n")
        self.becomes_main()
        self.write("README.md", numbers.replace("50% of the way", "90% of the way"))
        self.assertIn("were changed on this branch", self.run_script("--check", code=1))

    def test_missing_markers_say_what_to_put_back(self):
        self.write("README.md", "# Game\n")
        out = self.run_script("--check", code=1)
        self.assertIn(START, out)
        self.assertIn(END, out)

    def test_every_stage_needs_words_for_the_front_page(self):
        self.write("Tools/status/plan.toml", PLAN.replace('row = "**Heat:** a knock"\n', ""))
        self.assertIn("has no row", self.run_script(code=1))

    def test_a_fresh_summary_passes(self):
        self.assertIn("matches the repository", self.run_script("--check"))
        self.assertIn("| [The plant](plant.md) | ✅ | ✅ |  |  |  | [Build week 5](plant.md#build-it) |", self.summary())
        self.assertIn(f"| [Heat](heat.md) | {PLANNED} | ✅ |  |", self.summary())

    def git(self, *arguments):
        subprocess.run(["git", "-c", "user.name=Test", "-c", "user.email=test@example.com", "-c", "commit.gpgsign=false",
                        *arguments], cwd=self.root, check=True, capture_output=True)

    def becomes_main(self):
        """Commits everything, and says that's where origin/main is."""
        self.git("add", "-A")
        self.git("commit", "-q", "-m", "main")
        self.git("update-ref", "refs/remotes/origin/main", "HEAD")

    def test_a_summary_thats_only_behind_passes(self):
        self.becomes_main()
        self.write("@/rats.md", "# Rats\n")
        self.git("add", "-A")
        self.git("commit", "-q", "-m", "a pull request that adds a page and leaves the summary alone")
        self.assertIn("behind, which is fine", self.run_script("--check"))
        self.assertNotIn("## Not sorted yet", self.summary())

    def test_a_summary_changed_on_the_branch_has_to_be_right(self):
        self.becomes_main()
        self.write("@/rats.md", "# Rats\n")
        self.write("@/status.md", self.summary() + "\nA line somebody typed in.\n")
        out = self.run_script("--check", code=1)
        self.assertIn("git checkout origin/main -- " + named("@/status.md"), out)
        self.assertIn("A line somebody typed in.", out)
        self.assertIn(named("@/rats.md"), out)
        self.run_script()
        self.assertIn("## Not sorted yet", self.summary())
        self.assertIn("matches the repository", self.run_script("--check"))

    def test_mains_newest_copy_passes_on_a_branch_that_started_earlier(self):
        self.becomes_main()
        started = subprocess.run(["git", "rev-parse", "HEAD"], cwd=self.root, capture_output=True, text=True).stdout.strip()
        self.write("@/rats.md", "# Rats\n")
        self.run_script()
        self.becomes_main()
        self.git("reset", "-q", "--hard", started)
        self.write("@/cats.md", "# Cats\n")
        self.git("checkout", "origin/main", "--", named("@/status.md"))
        self.assertIn("behind, which is fine", self.run_script("--check"))

    def test_without_a_main_to_compare_with_a_summary_thats_behind_passes(self):
        self.write("@/rats.md", "# Rats\n")
        self.assertIn("behind, which is fine", self.run_script("--check"))

    def test_the_phone_page_leaves_the_summary_alone(self):
        self.write("@/rats.md", "# Rats\n")
        self.run_script("--page")
        self.assertNotIn("## Not sorted yet", self.summary())

    def test_a_moved_file_is_named(self):
        (self.root / named("@/heat.md")).rename(self.root / named("@/warmth.md"))
        self.assertIn(named('"Heat": @/heat.md doesn\'t exist'), self.run_script(code=1))

    def test_a_typo_in_the_settings_is_named_with_its_line(self):
        self.write("Tools/status/systems.toml", SYSTEMS.replace('about = "It grows."', 'about = "It grows.'))
        done = subprocess.run([sys.executable, "Tools/status.py", "--check"], cwd=self.root, capture_output=True, text=True)
        self.assertEqual(done.returncode, 1)
        self.assertIn("Tools/status/systems.toml can't be read", done.stderr)
        self.assertIn("line 4", done.stderr)

    def test_something_that_arrived_cant_still_be_coming(self):
        self.write("Tools/status/systems.toml", SYSTEMS.replace('numbers = ["Data/Growing"]', 'numbers = ["Data/Growing"]\ncoming = ["numbers"]'))
        self.assertIn("take it out of `coming`", self.run_script(code=1))

    def test_unreal_progress_never_fails_the_check(self):
        self.assertIn("| [Week 1](plant.md) | The project | Not yet |", self.summary())
        self.assertIn("nothing has run in the real Unreal editor", self.summary())
        self.assertIn("None of the 2 steps to the fun check is done yet.", self.summary())
        self.write("Game.uproject", "{}")
        self.assertIn("ticks it off", self.run_script("--check"))
        self.run_script()
        self.assertIn("| [Week 1](plant.md) | The project | Done |", self.summary())
        self.assertIn("| [Week 5](plant.md) | The plant | Not yet |", self.summary())
        self.assertIn("1 of the 2 steps to the fun check is done.", self.summary())
        self.assertNotIn("nothing has run", self.summary())
        self.write("Content/Plants/BP_Plant.uasset", "")
        self.assertIn("ticks it off", self.run_script("--check"))
        self.run_script()
        self.assertNotIn("Not yet", self.summary())
        self.assertIn("All 2 steps to the fun check are done.", self.summary())
        self.assertIn("- The plant: `BP_Plant`", self.summary())

    def test_a_ticked_roadmap_box_counts_for_the_steps_before_it(self):
        self.write("@/roadmap.md", (self.root / named("@/roadmap.md")).read_text(encoding="utf-8").replace("- [ ]", "- [x]"))
        self.run_script()
        self.assertEqual(self.summary().count("| Done |"), 2)

    def test_open_choices_are_found_and_decided_ones_left_out(self):
        text = self.summary()
        now, later = text.split("### Now")[1].split("### Before stage 2")
        self.assertIn("  - P1 Is it green?", now)
        self.assertNotIn("sing", now)
        self.assertIn("  - P3 Does it sing?", later)
        self.assertNotIn("Is it tall", text)
        self.assertIn("<summary>1 choice</summary>", now)
        self.write("@/heat.md", "# Heat\n\n## Open questions\n\n- **Is it hot?** Maybe.\n  It depends.\n- **Cold.** Decided: never.\n")
        self.run_script()
        undated = self.summary().split("### No date yet")[1]
        self.assertIn("  - Is it hot?", undated)
        self.assertNotIn("Cold", undated)

    def test_the_page_is_filled_in_and_safe(self):
        self.run_script("--page")
        page = (self.root / "Saved/Status/index.html").read_text(encoding="utf-8")
        self.assertNotIn("{{", page)
        self.assertNotIn("<script>alert", page)
        self.assertIn("&lt;script&gt;", page)
        self.assertIn('/blob/main/docs/heat.md">heat</a>', page)
        self.assertNotIn("play the first week", page)
        self.run_script("--page", "--play", "https://example.com/play")
        self.assertIn('href="https://example.com/play"', (self.root / "Saved/Status/index.html").read_text(encoding="utf-8"))

    def test_a_stranger_reads_what_can_be_played_first(self):
        top = self.summary().split("## At a glance")[0]
        self.assertTrue(top.startswith("# Where everything stands\n\n"))
        self.assertIn("\n[Home](../README.md) · **Project status** · [Roadmap](roadmap.md)", top)
        self.assertIn("## What can be played today\n\nPlay [the plant](plant.md#build-it).\n", top)

    def test_the_words_at_the_top_have_to_be_there_and_lead_somewhere(self):
        self.write("Tools/status/plan.toml", PLAN.replace(TODAY, ""))
        self.assertIn("[today] has no text", self.run_script(code=1))
        self.write("Tools/status/plan.toml", PLAN.replace(TODAY, 'today = { text = "Play [it](@/gone.md)." }\n'))
        self.assertIn(named("@/gone.md doesn't exist"), self.run_script(code=1))

    def test_the_glance_table_is_counted_and_only_code_with_tests_is_tested(self):
        self.assertIn("All 2 parts of the game have a design.", self.summary())
        self.assertIn("| Version one, now (1 part) | 1 of 1 | None needed |", self.summary())
        self.assertIn("| Stage 2 (1 part) | None needed | 0 of 1 |", self.summary())
        self.assertIn("<summary>1 part, none with tested code</summary>", self.summary())
        self.write("Plugins/" + "FeloniousSim/Source/FeloniousSim/Public/Heat/Made.h", "struct FHeat {};\n")
        written = SYSTEMS.replace('coming = ["code"]', 'code = ["Heat"]')
        self.write("Tools/status/systems.toml", written)
        self.run_script()
        self.assertIn("| Stage 2 (1 part) | None needed | 0 of 1 |", self.summary())
        self.assertIn("| Written, switched off |", self.summary())
        self.write("Plugins/" + "FeloniousSim/Tests/MadeHeatTests.cpp", "SIM_TEST(HeatFades)\n{\n}\n")
        self.write("Tools/status/systems.toml", written + 'tests = ["MadeHeatTests.cpp"]\n')
        self.run_script()
        self.assertIn("| Stage 2 (1 part) | None needed | 1 of 1 |", self.summary())
        self.assertIn("<summary>1 part, 1 with tested code</summary>", self.summary())
        self.assertIn(f"| [Heat](heat.md) | {TESTED} | ✅ |  | ✅ |", self.summary())

    def test_only_stages_still_to_come_are_folded_away(self):
        parts = self.summary().split("## What exists for each part")[1].split("<!--")[0]
        first, later = parts.split("### Stage 2")
        self.assertNotIn("<details>", first)
        self.assertIn("| Unreal guide |", first)
        self.assertIn("<details>", later)
        self.assertIn("| Where it stands |", later)
        self.write("@/roadmap.md", "# Roadmap\n\n### Stage 1: One room\n\n- [ ] Weeks 5: a plant\n\n### Stage 2: Heat 🔨\n")
        self.run_script()
        parts = self.summary().split("## What exists for each part")[1].split("<!--")[0]
        self.assertNotIn("<details>", parts)
        self.assertNotIn("Where it stands", parts)

    def test_a_design_only_the_owner_can_open_is_marked(self):
        law = 'private = { law = { title = "Law", link = "https://example.com/law" } }'
        self.write("Tools/status/plan.toml", PLAN.replace("private = {}", law))
        self.write("Tools/status/systems.toml", SYSTEMS.replace('design = ["@/heat.md"]', 'design = ["private:law"]'))
        self.run_script()
        self.assertIn("| [Heat](https://example.com/law) (private) |", self.summary())

    def test_short_words_are_for_the_summary_and_the_phone_keeps_next(self):
        self.write("Tools/status/systems.toml", SYSTEMS + 'next = "A long wait. It has two sentences."\nshort = "Waits for the launch"\n')
        self.run_script()
        self.assertIn(f"| {PLANNED} Waits for the launch |", self.summary())
        self.assertNotIn("A long wait", self.summary())
        self.run_script("--page")
        page = (self.root / "Saved/Status/index.html").read_text(encoding="utf-8")
        self.assertIn("A long wait. It has two sentences.", page)
        self.assertNotIn("Waits for the launch", page)

    def test_on_the_phone_page_the_browser_game_goes_before_unreal(self):
        self.run_script("--page", "--play", "https://example.com/play")
        page = (self.root / "Saved/Status/index.html").read_text(encoding="utf-8")
        self.assertLess(page.index("play the first week"), page.index("Later, at your PC: make it"))
        self.assertIn("Next in Unreal", page)
        self.assertNotIn("You are here", page)
        self.assertNotIn("needs you at your PC", page)
        self.write("Game.uproject", "{}")
        self.run_script("--page")
        page = (self.root / "Saved/Status/index.html").read_text(encoding="utf-8")
        self.assertIn("At your PC: grow it", page)
        self.assertIn("You are here", page)

    def test_short_without_next_is_a_typo_worth_naming(self):
        self.write("Tools/status/systems.toml", SYSTEMS + 'short = "Waits for the launch"\n')
        self.assertIn('"Heat": `short` is `next` said for ' + named("@/status.md"), self.run_script(code=1))

    def test_a_later_part_with_nothing_left_to_make_isnt_called_planned(self):
        paper = SYSTEMS.replace('coming = ["code"]', 'unreal = []')
        self.write("Tools/status/systems.toml", paper)
        self.run_script()
        self.assertIn("| [Heat](heat.md) | Written, nothing to build | ✅ |", self.summary())
        self.write("Tools/status/systems.toml", paper + 'next = "Waits for a reader"\n')
        self.run_script()
        self.assertIn("| [Heat](heat.md) | Waits for a reader | ✅ |", self.summary())
        self.write("Tools/status/systems.toml", SYSTEMS.replace('coming = ["code"]\n', ""))
        self.run_script()
        self.assertIn(f"| [Heat](heat.md) | {PLANNED} | ✅ |", self.summary())  # Still to be made in Unreal.

    def test_the_label_pictures_have_to_be_there(self):
        (self.root / named("@/pictures/label-planned.svg")).unlink()
        self.assertIn(named("@/pictures/label-planned.svg doesn't exist"), self.run_script("--check", code=1))

    def test_a_new_asset_on_top_of_mains_copy_is_fine(self):
        self.becomes_main()
        self.write("Game.uproject", "{}")
        self.assertIn("ticks it off", self.run_script("--check"))

    def test_a_later_parts_asset_changes_only_the_unreal_part(self):
        self.write("Tools/status/systems.toml", SYSTEMS.replace('coming = ["code"]', 'unreal = ["BP_Heat"]'))
        self.run_script()
        self.becomes_main()
        self.write("Content/Heat/BP_Heat.uasset", "")
        self.assertIn("ticks it off", self.run_script("--check"))

    def test_the_phone_page_calls_code_tested_only_where_it_counts_tests(self):
        self.write("Plugins/" + "FeloniousSim/Source/FeloniousSim/Public/Growing/Row.h", "struct FRow {};\n")
        self.write("Tools/status/systems.toml", SYSTEMS.replace('unreal = ["BP_Plant"]', 'unreal = ["BP_Plant"]\ncode = ["Growing"]'))
        self.run_script()
        self.assertIn("| Version one, now (1 part) | 1 of 1 | 0 of 1 |", self.summary())
        self.run_script("--page")
        page = (self.root / "Saved/Status/index.html").read_text(encoding="utf-8")
        self.assertIn("Code: 1 of 1 for version one", page)
        self.assertNotIn("Tested code", page)

    def test_without_a_play_link_the_phone_page_still_puts_the_browser_game_first(self):
        self.run_script("--page")
        page = (self.root / "Saved/Status/index.html").read_text(encoding="utf-8")
        browser, choices, unreal = (page.index(words) for words in
                                    ("the browser version comes first", "When you have a minute", "Later, at your PC"))
        self.assertTrue(browser < choices < unreal)
        self.assertIn(named('class="go quiet" href="https://github.com/SubparSalad/FeloniousActivity/blob/main/'
                            '@/plant.md#build-it">Open the guide'), page)
        self.assertIn("Build week 5 · Unreal, later", page)
        self.assertNotIn("At your PC", page)
        self.write("Game.uproject", "{}")
        self.run_script("--page")
        page = (self.root / "Saved/Status/index.html").read_text(encoding="utf-8")
        self.assertNotIn("the browser version comes first", page)
        self.assertLess(page.index("At your PC: grow it"), page.index("When you have a minute"))
        self.assertIn("Build week 5 · At your PC", page)


if __name__ == "__main__":
    unittest.main()
