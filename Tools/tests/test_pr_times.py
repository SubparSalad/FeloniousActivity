"""Tests for Tools/pr-times.py, with made-up pull requests and no network.

Run them from anywhere:  python3 Tools/test-tools.py pr_times
"""

import importlib.util
import re
import unittest
from pathlib import Path

spec = importlib.util.spec_from_file_location("pr_times", Path(__file__).resolve().parent.parent / "pr-times.py")
pr_times = importlib.util.module_from_spec(spec)
spec.loader.exec_module(pr_times)

NOW = "2026-12-24T12:00:00Z"


def at(clock, day=24):
    return f"2026-12-{day}T{clock}:00Z"


def pull(number, opened, merged=None, closed=None, branch="claude/project-thread-aaa111", updated=None):
    closed = closed or merged
    return {"number": number, "created_at": opened, "merged_at": merged, "closed_at": closed,
            "updated_at": updated or closed or opened, "head": {"ref": branch}}


def commit(written, parents=1, rewritten=None):
    return {"parents": [{}] * parents, "commit": {"author": {"date": written}, "committer": {"date": rewritten or written}}}


class GitHub:
    """Answers like "gh api", a page at a time, and remembers what was asked."""

    def __init__(self, pulls, commits=None):
        self.pulls = sorted(pulls, key=lambda one: one["updated_at"], reverse=True)
        self.commits = commits or {}
        self.asked = []

    def __call__(self, path):
        self.asked.append(path)
        page = int(re.search(r"[?&]page=(\d+)", path)[1])
        found = re.match(r"pulls/(\d+)/commits", path)
        items = self.commits.get(int(found[1]), [commit(at("09:00"))])[:250] if found else self.pulls
        return items[(page - 1) * 100:page * 100]


def measure(pulls, commits=None, hours=8):
    rows, closed = pr_times.measure(GitHub(pulls, commits), hours, pr_times.when(NOW))
    return {row["number"]: row for row in rows}, closed


class PrTimesTest(unittest.TestCase):
    def test_step_and_wait_in_whole_minutes(self):
        rows, _ = measure([pull(1, "2026-12-24T10:00:00Z", "2026-12-24T10:30:40Z")], {1: [commit(at("09:15")), commit(at("09:00"))]})
        self.assertEqual((rows[1]["step"], rows[1]["wait"], rows[1]["branch"]), (91, 31, "aaa111"))

    def test_merged_main_is_not_the_first_commit(self):
        rows, _ = measure([pull(1, at("10:00"), at("11:00"))], {1: [commit(at("01:00"), parents=2), commit(at("09:00"))]})
        self.assertEqual(rows[1]["step"], 120)

    def test_only_merges_has_no_step(self):
        rows, _ = measure([pull(1, at("10:00"), at("11:00"))], {1: [commit(at("09:00"), parents=2)]})
        self.assertEqual((rows[1]["step"], rows[1]["wait"]), (None, 60))

    def test_a_branch_used_again_is_a_step_each_time(self):
        pulls = [pull(1, at("09:30"), at("10:00")), pull(2, at("10:30"), at("11:00"))]
        rows, _ = measure(pulls, {1: [commit(at("09:00"))], 2: [commit(at("09:50"))]})
        self.assertEqual((rows[1]["step"], rows[2]["step"]), (60, 70))
        self.assertEqual((rows[1]["overlaps"], rows[2]["overlaps"]), (False, True))
        self.assertIn("aaa111  2x   65", pr_times.report(list(rows.values()), 0, 8, pr_times.when(NOW)))

    def test_a_copied_commit_keeps_its_old_date_and_is_marked(self):
        rows, _ = measure([pull(1, at("10:00"), at("11:00"))], {1: [commit(at("08:00", 20), rewritten=at("09:55"))]})
        self.assertTrue(rows[1]["copied"])
        self.assertEqual(rows[1]["step"], 4 * 1440 + 180)

    def test_more_than_250_commits_is_marked(self):
        rows, _ = measure([pull(1, at("10:00"), at("11:00"))], {1: [commit(at("09:00"))] * 300})
        self.assertTrue(rows[1]["too_many"])
        self.assertIn("1+", pr_times.cell(rows[1]))

    def test_closed_unmerged_is_left_out_and_counted(self):
        rows, closed = measure([pull(1, at("10:00"), closed=at("10:10")), pull(2, at("10:00"))])
        self.assertEqual((list(rows), closed), ([2], 1))
        self.assertIsNone(rows[2]["merged"])

    def test_opened_or_merged_in_the_window(self):
        pulls = [pull(1, at("01:00"), at("05:00")),                 # merged in it
                 pull(2, at("01:00"), at("03:00")),                 # all before it
                 pull(3, at("01:00"), updated=at("11:00")),         # only commented on in it
                 pull(4, at("11:00"), at("12:30")),                 # merged after "now", so still open
                 pull(5, at("12:10"))]                              # opened after "now"
        rows, closed = measure(pulls)
        self.assertEqual((sorted(rows), closed), ([1, 4], 0))
        self.assertIsNone(rows[4]["step"])

    def test_reads_past_the_first_page_and_stops_at_old_ones(self):
        github = GitHub([pull(number, at("10:00"), at("11:00")) for number in range(1, 151)]
                        + [pull(number, at("10:00", "01"), at("11:00", "01")) for number in range(151, 401)])
        rows, _ = pr_times.measure(github, 8, pr_times.when(NOW))
        self.assertEqual(len(rows), 150)
        lists = [path for path in github.asked if path.startswith("pulls?")]
        self.assertEqual(len(lists), 2)

    def test_median_nine_in_ten_and_longest(self):
        line = pr_times.spread("step", list(range(1, 21)))
        self.assertEqual(line, "step: median 11, 9 in 10 within 18, longest 20  (20 merged)")
        self.assertEqual(pr_times.spread("wait", []), "wait: none merged yet")

    def test_a_busy_day_fits_in_60_lines_and_says_what_it_left_out(self):
        pulls = [pull(number, at("10:00"), at("11:00"), branch=f"claude/project-thread-{number:06d}") for number in range(1, 301)]
        rows, _ = measure(pulls)
        text = pr_times.report(list(rows.values()), 0, 8, pr_times.when(NOW))
        self.assertLessEqual(len(text.splitlines()), 60)
        self.assertIn("oldest by number are left out of this list", text)
        self.assertIn("branches with the fewest steps left out", text)
        self.assertIn("(300 merged)", text)

    def test_a_quiet_window(self):
        text = pr_times.report([], 0, 8, pr_times.when(NOW))
        self.assertIn("0 merged, 0 open", text)


if __name__ == "__main__":
    unittest.main()
