#!/usr/bin/env python3
"""Says how long pull requests really take, so a guess about the next one can start from what happened.

It asks GitHub for every pull request that was opened or merged in the last few hours, and for the
commits of each. It reads only, through "gh api", so gh has to be signed in.

Two times are measured, in whole minutes:

  - "step": from the first commit of the pull request to the merge. This is the whole piece of work.
  - "wait": from opening the pull request to the merge. This is the checks and the queue.

Choices worth knowing:

  - The first commit is the earliest author date among the pull request's own commits. Merge
    commits (two parents) are skipped, so merging main into a branch doesn't count.
  - A commit that was cherry-picked or rebased keeps its old author date, and GitHub can't say
    which of the two happened. The old date is kept, because the work did start then, and the row
    is marked "~" when the commit was written again more than 30 minutes later.
  - A branch used for one pull request after another counts each as a step of its own. Work for
    the next one often starts before the last one is merged, so steps overlap and don't add up.
  - GitHub lists at most 250 commits of a pull request. Such a row is marked "+".
  - A pull request closed without merging is left out and counted.

Usage:
  python3 Tools/pr-times.py                               the last 8 hours
  python3 Tools/pr-times.py --hours 24
  python3 Tools/pr-times.py --now 2026-12-24T02:00:00Z    as if it were then, for tests

All times are UTC. Only the Python standard library is used.
"""

import argparse
import concurrent.futures
import datetime
import json
import math
import statistics
import subprocess
import sys

REPOSITORY = "subparsalad/feloniousactivity"
BRANCH_FRONT = "claude/project-thread-"
MOST_COMMITS = 250       # GitHub lists no more than this for one pull request.
COPIED_AFTER = 30        # minutes between writing a commit and writing it again, before the row is marked
MOST_LINES = 60
BRANCH_LINES = 14
ACROSS = 3               # pull requests side by side
BRANCHES_ACROSS = 6


def api(path):
    """One page from GitHub's REST API."""
    try:
        done = subprocess.run(["gh", "api", f"repos/{REPOSITORY}/{path}"], capture_output=True, text=True)
    except FileNotFoundError:
        sys.exit("✗ gh isn't installed. It's in the github-cli package.")
    if done.returncode:
        sys.exit(f"✗ GitHub didn't answer for {path}: {done.stderr.strip()}")
    return json.loads(done.stdout)


def when(text):
    """GitHub's "2026-12-24T02:00:00Z" as a time, and nothing as None."""
    if not text:
        return None
    moment = datetime.datetime.fromisoformat(text.replace("Z", "+00:00"))
    return (moment if moment.tzinfo else moment.replace(tzinfo=datetime.timezone.utc)).astimezone(datetime.timezone.utc)


def minutes(start, end):
    return math.floor((end - start).total_seconds() / 60 + 0.5)


def pages(ask, path):
    """Every item of a list, a page at a time, until a page comes back short."""
    page = 1
    while True:
        items = ask(f"{path}{'&' if '?' in path else '?'}per_page=100&page={page}")
        yield from items
        if len(items) < 100:
            return
        page += 1


def pull_requests(ask, since):
    """Every pull request touched since then. One opened or merged since then is always among them."""
    found = {}
    for pull in pages(ask, "pulls?state=all&sort=updated&direction=desc"):
        if when(pull["updated_at"]) < since:
            break
        found[pull["number"]] = pull   # one that moved between two pages shows up twice
    return list(found.values())


def first_commit(commits):
    """The pull request's own earliest commit, or None when it holds only merges."""
    own = [commit for commit in commits if len(commit["parents"]) < 2]
    return min(own, key=lambda commit: when(commit["commit"]["author"]["date"]), default=None)


def measure(ask, hours, now):
    """The rows of the pull requests opened or merged in the window, and how many were closed unmerged."""
    since = now - datetime.timedelta(hours=hours)
    everything = pull_requests(ask, since)
    chosen, closed = [], 0
    for pull in everything:
        opened, merged, shut = when(pull["created_at"]), when(pull["merged_at"]), when(pull.get("closed_at"))
        merged = merged if merged and merged <= now else None
        opened_in = since <= opened <= now
        if not merged and shut and shut <= now and not when(pull["merged_at"]):
            closed += opened_in
        elif opened_in or (merged and merged >= since):
            chosen.append((pull, opened, merged))

    def commits_of(pull):
        return list(pages(ask, f"pulls/{pull['number']}/commits"))

    with concurrent.futures.ThreadPoolExecutor(8) as pool:
        lists = list(pool.map(commits_of, [pull for pull, _, _ in chosen]))

    rows = []
    for (pull, opened, merged), commits in zip(chosen, lists):
        first = first_commit(commits)
        start = when(first["commit"]["author"]["date"]) if first else None
        branch = pull["head"]["ref"]
        earlier = [when(other["merged_at"]) for other in everything
                   if other["head"]["ref"] == branch and other["number"] < pull["number"] and other["merged_at"]]
        rows.append({
            "number": pull["number"],
            "branch": branch.removeprefix(BRANCH_FRONT),
            "first": start,
            "opened": opened,
            "merged": merged,
            "step": minutes(start, merged) if start and merged else None,
            "wait": minutes(opened, merged) if merged else None,
            "copied": bool(first) and minutes(start, when(first["commit"]["committer"]["date"])) > COPIED_AFTER,
            "too_many": len(commits) >= MOST_COMMITS,
            "overlaps": bool(start and earlier and start < max(earlier)),
        })
    rows.sort(key=lambda row: row["number"], reverse=True)
    return rows, closed


def middle(values):
    return math.floor(statistics.median(values) + 0.5)


def spread(name, values):
    """The median, the time 9 in 10 stayed within, and the longest."""
    if not values:
        return f"{name}: none merged yet"
    ordered = sorted(values)
    return (f"{name}: median {middle(ordered)}, 9 in 10 within {ordered[math.ceil(len(ordered) * 9 / 10) - 1]}, "
            f"longest {ordered[-1]}  ({len(ordered)} merged)")


def cell(row):
    """One pull request in 40 characters."""
    def clock(moment):
        return f"{moment:%H:%M}" if moment else "-"

    def number(value):
        return "-" if value is None else str(value)

    branch = row["branch"] if len(row["branch"]) <= 6 else row["branch"][:5] + "…"
    mark = ("~" if row["copied"] else "") + ("+" if row["too_many"] else "")
    merged = clock(row["merged"]) if row["merged"] else "open"
    return (f"{branch:<6} {str(row['number']) + mark:<5} {clock(row['first']):>5} {clock(row['opened']):>5} "
            f"{merged:>5} {number(row['step']):>4} {number(row['wait']):>4}")


def side_by_side(cells, across):
    """Cells in columns that are read down, then across."""
    if not cells:
        return []
    tall = math.ceil(len(cells) / across)
    return ["  |  ".join(cells[place::tall]).rstrip() for place in range(tall)]


def report(rows, closed, hours, now):
    since = now - datetime.timedelta(hours=hours)
    open_now = sum(not row["merged"] for row in rows)
    top = [f"Pull requests opened or merged, {since:%d %b %H:%M} to {now:%d %b %H:%M} UTC: "
           f"{len(rows) - open_now} merged, {open_now} open, {closed} closed unmerged (left out)."]

    steps = {}
    for row in rows:
        if row["step"] is not None:
            steps.setdefault(row["branch"], []).append(row["step"])
    cells = [f"{name[:6]:<6} {len(found):>2}x {middle(found):>4}" for name, found in sorted(steps.items(), key=lambda item: (-len(item[1]), item[0]))]
    shown = cells[:BRANCH_LINES * BRANCHES_ACROSS]
    branches = ["", "Per branch: how many merged steps, and their median step in minutes."
                + (f" {len(cells) - len(shown)} branches with the fewest steps left out." if len(cells) > len(shown) else "")]
    branches += side_by_side(shown, BRANCHES_ACROSS)

    bottom = ["", spread("step, first commit to merged", [row["step"] for row in rows if row["step"] is not None]),
              spread("wait, opened to merged      ", [row["wait"] for row in rows if row["wait"] is not None])]
    bottom.append(f"{sum(row['overlaps'] for row in rows)} steps began before the same branch's last pull request merged, so steps don't add up.")
    bottom.append("~ first commit cherry-picked or rebased (old date kept).  + over 250 commits, only 250 read.")

    head = f"{'branch':<6} {'PR':<5} {'first':>5} {'open':>5} {'merge':>5} {'step':>4} {'wait':>4}"
    room = (MOST_LINES - len(top) - len(branches) - len(bottom) - 2) * ACROSS
    table = []
    if len(rows) > room:
        table.append(f"The {len(rows) - room} oldest by number are left out of this list, and still counted below.")
    listed = rows[:room]
    if listed:
        columns = min(ACROSS, math.ceil(len(listed) / math.ceil(len(listed) / ACROSS)))
        table.append("  |  ".join([head] * columns))
        table += side_by_side([f"{cell(row):<40}" for row in listed], ACROSS)
    return "\n".join(top + table + branches + bottom)


def main(argv=None, ask=api):
    parser = argparse.ArgumentParser(description="Says how long pull requests really take.")
    parser.add_argument("--hours", type=float, default=8, help="how far back to look (default 8)")
    parser.add_argument("--now", help="the end of the window, such as 2026-12-24T02:00:00Z (default: now)")
    arguments = parser.parse_args(argv)
    if not arguments.hours > 0:
        parser.error("--hours must be more than 0")
    try:
        now = when(arguments.now) or datetime.datetime.now(datetime.timezone.utc)
    except ValueError:
        parser.error(f'--now "{arguments.now}" isn\'t a time. Write it as 2026-12-24T02:00:00Z')
    rows, closed = measure(ask, arguments.hours, now)
    print(report(rows, closed, arguments.hours, now))
    return 0


if __name__ == "__main__":
    sys.exit(main())
