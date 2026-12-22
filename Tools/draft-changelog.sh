#!/usr/bin/env bash
# Drafts changelog entries from commit messages since the last release tag
# (or from the start, if there are no tags yet). Paste the result under the
# new version in CHANGELOG.md and edit it into plain player-facing lines.
#
# Usage: bash Tools/draft-changelog.sh            (since the last tag)
#        bash Tools/draft-changelog.sh v0.1.0     (since a given tag)

set -euo pipefail

cd "$(git rev-parse --show-toplevel)"

since="${1:-$(git describe --tags --abbrev=0 2>/dev/null || true)}"
if [[ -n "$since" ]] && ! git rev-parse --verify --quiet "$since^{commit}" >/dev/null; then
  echo "There's no version or commit called $since. Your versions: $(git tag --list | paste -sd ' ' | sed 's/^$/none yet/')" >&2
  exit 1
fi
range="${since:+$since..}HEAD"

declare -A section=(
  [feature]="Added"
  [fix]="Fixed"
  [balance]="Balance"
  [art]="Art"
  [performance]="Performance"
  [docs]="Docs"
  [tools]="Project"
)
order=(feature fix balance art performance docs tools)

declare -A lines=()
other=""

while IFS= read -r subject; do
  type="${subject%%:*}"
  type="${type,,}"
  if [[ "$subject" == *:* && -n "${section[$type]:-}" ]]; then
    text="${subject#*:}"
    text="${text# }"
    lines[$type]+="- ${text^}"$'\n'
  else
    other+="- $subject"$'\n'
  fi
done < <(git log --no-merges --reverse --format='%s' "$range")

echo "## [Unreleased]${since:+ (changes since $since)}"
echo
for type in "${order[@]}"; do
  if [[ -n "${lines[$type]:-}" ]]; then
    echo "### ${section[$type]}"
    echo
    printf '%s' "${lines[$type]}"
    echo
  fi
done
if [[ -n "$other" ]]; then
  echo "### Other (commit messages without a type)"
  echo
  printf '%s' "$other"
fi
