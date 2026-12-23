GitHub's checks on a pull request now stop when a newer push to the same pull request replaces them, so the old run
gives its place in the queue to the new one. With fifteen pull requests open the queue was 62 runs deep and a check
waited twenty minutes before it started. Runs on `main` are never stopped: every merge is still checked.
