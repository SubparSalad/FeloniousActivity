Pull requests no longer commit `docs/status.md`, the page that says where everything stands. It is made from the whole
repository, so every pull request that committed its own copy collided with every other one, and each merge sent the
rest back through ten minutes of checks. A pull request now changes only the list of parts
(`Tools/status/systems.toml`), and the daily checks bring the page up to date in one place, so it can be a day behind.
`bash Tools/check-repo.sh` still fails when the list names something that isn't there, and when a branch changed the
page and left it wrong. `python3 Tools/status.py --page` builds the phone page without touching `docs/status.md`.
