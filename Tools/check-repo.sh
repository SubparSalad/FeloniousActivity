#!/usr/bin/env bash
# Checks that the repository stays clean:
#   1. Files that .gitattributes sends to Git LFS really are stored in LFS.
#   2. No other file is binary, or bigger than 10 MB (its type belongs in .gitattributes).
#   3. No generated Unreal folders (Saved, Intermediate, Binaries, DerivedDataCache).
#   4. No secret files, such as .env, *.pem, *.key or id_ed25519. Commits that aren't on GitHub yet are
#      looked at too, because a push sends every one of them.
#   5. Every cell of the data tables under Data/ fits its column, its links and the design
#      rules (Tools/check-data.py). If one doesn't, the checks that play with those numbers
#      wait (6, 7, 9, 10, 12, 16, 18, 20, 21 and 24): they would trip over the same mistake.
#   6. The progression climb still meets its pacing targets (Tools/pacing.py --check).
#   7. Getting caught stays fair: no arrest is a dead end (Tools/caught.py --check).
#   8. The docs match the repository: links and file names (Tools/check-docs.py).
#   9. The rival crews still keep their design rules (Tools/turf.py --check).
#   10. Everything a player reads can be translated later, and the fonts have its letters (Tools/check-text.py).
#   11. The columns in Tools/check-data.py match the C++ structs Unreal reads the tables with
#       (Tools/check-structs.py).
#   12. The invented products still keep their design rules (Tools/products.py --check).
#   13. The C++ that talks to Unreal follows Unreal's header rules (Tools/check-unreal.py --rules).
#       The full check, which also compiles it, runs on GitHub.
#   14. The game's version and its save format agree (Tools/versions.py --check).
#   15. The list of parts behind the project's status page fits the repository, and a branch that
#       changed the page left it right (Tools/status.py --check). A page that's only behind passes.
#   16. The dialogue holds together, and the script made from it is up to date (Tools/story.py check).
#   17. Every page uses the same colors, words can be read on them, and each font has its license
#       (Tools/make-style-sheet.py --check).
#   18. Running a front business still keeps its design rules (Tools/fronts.py --check).
#       It plays the game's own money code, so it's skipped where there is no C++ compiler.
#   19. Nothing the simulation remembers is missing from the save (Tools/check-saves.py).
#   20. The trailer's shot list only shows what the demo has by then, quotes lines that are really
#       in the game, and matches its page (Tools/make-storyboard.py --check).
#   21. Everybody at the door, on the crew and in a rival crew has a character sheet that fits the
#       story, the gray boxes and the style guide (Tools/cast_sheets.py check).
#   22. Every change waiting in docs/changes/ can be gathered into the changelog and the patch notes,
#       and nobody added a line to CHANGELOG.md by hand (Tools/changes.py --check).
#   23. The bug files are written the way the bug hunt page is made from (Tools/bugs.py --check).
#   24. The game's own table loaders take every table they read (Tools/check-loaders.py).
#       It's skipped where there is no C++ compiler.
#   25. No tracked file holds a home folder path, an email address or a private claude.ai link
#       (Tools/check-private.py).
# Checks 1 to 4 look at the last commit (HEAD); checks 5 to 25 read the files in the folder.
# Run it before pushing: bash Tools/check-repo.sh
# GitHub runs it on every push and pull request.

set -euo pipefail

# The repository is the one this script is in, whichever folder it was started from. If Git
# can't read it (a copy without its .git folder, a drive another user owns, no Git at all),
# that is a failure: "nothing to check" is only true of a repository with no commits yet.
if ! REPO_ROOT="$(git -C "$(dirname "${BASH_SOURCE[0]}")" rev-parse --show-toplevel)"; then
  echo "Git can't read the repository this script is in (its message is above), so nothing was checked." >&2
  exit 1
fi
cd "$REPO_ROOT"

if ! git rev-parse --verify --quiet HEAD >/dev/null; then
  echo "No commits yet, nothing to check."
  exit 0
fi

if ! git lfs version >/dev/null 2>&1; then
  echo "Git LFS is not installed. Install it with: sudo pacman -S git-lfs   then run: git lfs install"
  exit 1
fi

if ! command -v python3 >/dev/null 2>&1; then
  echo "Python 3 is not installed, and most of these checks need it. Install it with: sudo pacman -S python"
  exit 1
fi

max_bytes=$((10 * 1024 * 1024))
problems=0

report() {
  echo "  ✗ $1"
  problems=$((problems + 1))
}

# Files stored as LFS pointers in HEAD.
declare -A in_lfs=()
while IFS= read -r -d '' path; do
  in_lfs["$path"]=1
done < <(git lfs ls-files --name-only HEAD | tr '\n' '\0')

# Files whose type .gitattributes sends to LFS.
declare -A wants_lfs=()
while IFS= read -r -d '' path && IFS= read -r -d '' _attr && IFS= read -r -d '' value; do
  if [[ "$value" == "lfs" ]]; then
    wants_lfs["$path"]=1
  fi
done < <(git ls-tree -r -z --name-only HEAD | git check-attr -z --stdin filter)

# Files Git can't read as text: compared with an empty folder, their lines can't be counted.
declare -A binary=()
while IFS=$'\t' read -r -d '' added _removed path; do
  if [[ "$added" == "-" ]]; then
    binary["$path"]=1
  fi
done < <(git diff-tree -r -z --numstat --no-renames "$(git hash-object -t tree /dev/null)" HEAD)

is_secret() {
  [[ "${1,,}" =~ (^|/)(\.env(\..*)?|[^/]*\.env|\.envrc|\.netrc|\.git-credentials|credentials\.json|id_(rsa|dsa|ecdsa|ed25519)|[^/]*\.(pem|key|ppk|p12|pfx|jks|keystore))$ ||
    "${1,,}" =~ (^|/)\.env/ ]]
}

declare -A reported_folders=()
declare -A reported_secrets=()

echo "Checking $(git rev-parse --short HEAD)..."

# Every tracked file in HEAD, with its size: "<mode> <type> <id> <size>\t<path>"
while IFS= read -r -d '' entry; do
  meta="${entry%%$'\t'*}"
  path="${entry#*$'\t'}"
  size="${meta##* }"

  # Git LFS leaves an empty file as it is.
  if [[ -n "${wants_lfs[$path]:-}" && -z "${in_lfs[$path]:-}" && "$size" != 0 ]]; then
    report "$path should be stored in Git LFS but isn't. Fix: git rm --cached \"$path\" then add and commit it again with Git LFS installed."
  elif [[ -z "${in_lfs[$path]:-}" && "$size" =~ ^[0-9]+$ && "$size" -gt "$max_bytes" ]]; then
    report "$path is $((size / 1024 / 1024)) MB and not in Git LFS. Add its file type to .gitattributes."
  elif [[ -z "${in_lfs[$path]:-}" && -n "${binary[$path]:-}" ]]; then
    base="${path##*/}"
    small="${path%"$base"}${base,,}"
    if [[ "$base" != *.* ]]; then
      kind="$path"
    else
      kind="*.${base##*.}"
    fi
    if [[ "$(git check-attr filter -- "$small")" == *": lfs" ]]; then
      report "$path has capitals in its ending, so Git doesn't store it in Git LFS. Write the ending in small letters: git mv \"$path\" \"${path%.*}.${small##*.}\""
    else
      report "$path is a binary file of a type Git doesn't know yet. Add $kind to .gitattributes, like the others there, then run git rm --cached \"$path\" and add and commit it again."
    fi
  fi

  if [[ "$path" =~ ^(.*/)?(Saved|Intermediate|Binaries|DerivedDataCache)/ ]]; then
    folder="${BASH_REMATCH[1]}${BASH_REMATCH[2]}"
    if [[ -z "${reported_folders[$folder]:-}" ]]; then
      reported_folders["$folder"]=1
      report "$folder/ is a folder Unreal generates and shouldn't be committed. Remove it with: git rm -r --cached \"$folder\""
    fi
  fi

  if is_secret "$path"; then
    reported_secrets["$path"]=1
    report "$path looks like a secret file. Remove it, and change any password or key it held."
  fi
done < <(git ls-tree -r -z -l HEAD)

# Every file in the commits that GitHub doesn't have yet, also the ones a later commit took out again.
while IFS= read -r -d '' path; do
  if is_secret "$path" && [[ -z "${reported_secrets[$path]:-}" ]]; then
    reported_secrets["$path"]=1
    report "$path looks like a secret file. It's gone now, but an earlier commit that isn't on GitHub yet still has it. Don't push: that sends every commit. Ask Claude to take it out of that commit."
  fi
done < <(git log -z --format= --name-only --no-renames --diff-filter=d HEAD --not --remotes)

# 5. The data tables: column names, values and links between tables.
if [[ -d Data ]]; then
  if ! python3 Tools/check-data.py; then
    problems=$((problems + 1))
    echo "  - The checks that play with these numbers, or read these texts, wait until the tables are fixed."
  else
    # 6. The climb from a broke start to the way out (docs/design/progression.md).
    if ! python3 Tools/pacing.py --check; then
      problems=$((problems + 1))
    fi
    # 7. What an arrest leads to (docs/design/after-the-arrest.md).
    if ! python3 Tools/caught.py --check; then
      problems=$((problems + 1))
    fi
    # 9. Twelve weeks beside each rival crew (docs/design/rivals.md).
    if ! python3 Tools/turf.py --check; then
      problems=$((problems + 1))
    fi
    # 12. Every invented product on one ruler, and the fake beside the real one (docs/design/products.md).
    if ! python3 Tools/products.py --check; then
      problems=$((problems + 1))
    fi
    # 18. Twelve weeks of owning the laundromat (docs/design/fronts.md).
    if ! python3 Tools/fronts.py --check; then
      problems=$((problems + 1))
    fi
    # 10. Everything a player reads can be translated later (docs/translation/README.md).
    if ! python3 Tools/check-text.py; then
      problems=$((problems + 1))
    fi
    # 16. The dialogue, and the script and tag table made from it (Data/Story/README.md).
    if ! python3 Tools/story.py check; then
      problems=$((problems + 1))
    fi
    # 20. The trailer's shots, and the lines of dialogue in them (docs/marketing/trailer.md).
    if ! python3 Tools/make-storyboard.py --check; then
      problems=$((problems + 1))
    fi
    # 24. The rules only the game's own loaders know.
    if ! python3 Tools/check-loaders.py; then
      problems=$((problems + 1))
    fi
    # 21. The character sheets and their prompts.
    if ! python3 Tools/cast_sheets.py check; then
      problems=$((problems + 1))
    fi
  fi
  # 11. Every column fits its property in the C++ row struct (Data/row-structs.md).
  if ! python3 Tools/check-structs.py; then
    problems=$((problems + 1))
  fi
else
  report "The Data folder is missing, with every data table in it. Bring it back: in VS Code's Source Control panel, right-click it and pick Discard Changes."
fi

# 13. Unreal's own rules for its C++ types, which stop a build before it starts.
if ! python3 Tools/check-unreal.py --rules; then
  problems=$((problems + 1))
fi

# 8. The docs: links, file names and table names.
if ! python3 Tools/check-docs.py; then
  problems=$((problems + 1))
fi

# 14. The game's version and its save format (docs/guides/builds-and-releases.md#versions-and-saves).
if ! python3 Tools/versions.py --check; then
  problems=$((problems + 1))
fi

# 19. Every struct in the simulation is saved, or says why not (Plugins/FeloniousSim/Saving.md).
if command -v python3 >/dev/null 2>&1 && ! python3 Tools/check-saves.py; then
  problems=$((problems + 1))
fi

# 15. The status page: what exists for each part of the game (docs/status.md). Pull requests don't
#     commit the page, so one that's behind passes. The weekly checks bring it up to date.
if ! python3 Tools/status.py --check; then
  problems=$((problems + 1))
fi

# 17. The colors and fonts, the same on every page (docs/look/visual-style.md).
if ! python3 Tools/make-style-sheet.py --check; then
  problems=$((problems + 1))
fi

# 22. One small file for each change, so pull requests don't collide in CHANGELOG.md (docs/changes/README.md).
if ! python3 Tools/changes.py --check; then
  problems=$((problems + 1))
fi

# 23. One small file for each bug, which the bug hunt page is made from (docs/bug-hunt/how-to.md).
if ! python3 Tools/bugs.py --check; then
  problems=$((problems + 1))
fi

# 25. Nothing personal in a public repository: home folder paths, email addresses, private links.
if ! python3 Tools/check-private.py; then
  problems=$((problems + 1))
fi

if [[ $problems -gt 0 ]]; then
  echo
  echo "Found $problems problem(s). Ask Claude to help fix them before pushing."
  exit 1
fi

echo "  ✓ All clean: big files are in Git LFS, no generated folders or secrets are committed, and the data tables, dialogue, pacing, arrests, rivals, products, fronts, Unreal code, docs, versions, saves, status, colors, trailer, character sheets, waiting changes and bug files check out, with nothing personal in the files."
