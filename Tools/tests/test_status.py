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

PLAN = """
private = {}
list = [{ heading = "@/plant.md#decisions-for-you", time = "now", later = { P3 = "2" } }]
[ignore]
pages = ["@/README.md", "@/roadmap.md"]
[[group]]
stage = "1"
title = "Version one"
when = "Now"
[[group]]
stage = "2"
title = "Stage 2"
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

    def test_a_fresh_summary_passes(self):
        self.assertIn("matches the repository", self.run_script("--check"))
        self.assertIn("| [The plant](plant.md) | ✅ | ✅ |  |  |  | [Build week 5](plant.md#build-it) |", self.summary())
        self.assertIn("Claude can prepare its code", self.summary())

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
        self.assertIn("| [Week 1](plant.md) | The project | **You are here** |", self.summary())
        self.write("Game.uproject", "{}")
        self.assertIn("ticks it off", self.run_script("--check"))
        self.run_script()
        self.assertIn("| [Week 5](plant.md) | The plant | **You are here** |", self.summary())
        self.write("Content/Plants/BP_Plant.uasset", "")
        self.assertIn("ticks it off", self.run_script("--check"))
        self.run_script()
        self.assertNotIn("You are here", self.summary())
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


if __name__ == "__main__":
    unittest.main()
