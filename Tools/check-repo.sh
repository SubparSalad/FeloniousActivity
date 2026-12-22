#!/usr/bin/env bash
# Checks that the repository stays clean:
#   1. Files that .gitattributes sends to Git LFS really are stored in LFS.
#   2. No other file is bigger than 10 MB (its type belongs in .gitattributes).
#   3. No generated Unreal folders (Saved, Intermediate, Binaries, DerivedDataCache).
#   4. No secret files (.env, *.pem, *.key).
#   5. Every cell of the data tables under Data/ fits its column, its links and the design
#      rules (Tools/check-data.py). If one doesn't, the checks that play with those numbers
#      wait (6, 7, 9, 10, 12, 16 and 18): they would trip over the same mistake.
#   6. The progression climb still meets its pacing targets (Tools/pacing.py --check).
#   7. Getting caught stays fair: no arrest is a dead end (Tools/caught.py --check).
#   8. The docs match the repository: links, file names and test counts (Tools/check-docs.py).
#   9. The rival crews still keep their design rules (Tools/turf.py --check).
#   10. Everything a player reads can be translated later (Tools/check-text.py).
#   11. The columns in Tools/check-data.py match the C++ structs Unreal reads the tables with
#       (Tools/check-structs.py).
#   12. The invented products still keep their design rules (Tools/products.py --check).
#   13. The C++ that talks to Unreal follows Unreal's header rules (Tools/check-unreal.py --rules).
#       The full check, which also compiles it, runs on GitHub.
#   14. The game's version and its save format agree (Tools/versions.py --check).
#   15. The project's status page matches the repository (Tools/status.py --check).
#   16. The dialogue holds together, and the script made from it is up to date (Tools/story.py check).
#   17. Every page uses the same colors, words can be read on them, and each font has its license
#       (Tools/make-style-sheet.py --check).
#   18. Running a front business still keeps its design rules (Tools/fronts.py --check).
#       It plays the game's own money code, so it's skipped where there is no C++ compiler.
#   19. Nothing the simulation remembers is missing from the save (Tools/check-saves.py).
# Checks 1 to 4 look at the last commit (HEAD); checks 5 to 19 read the files in the folder.
# Run it before pushing: bash Tools/check-repo.sh
# GitHub runs it on every push and pull request.

set -euo pipefail

cd "$(git rev-parse --show-toplevel)"

if ! git rev-parse --verify --quiet HEAD >/dev/null; then
  echo "No commits yet, nothing to check."
  exit 0
fi

if ! git lfs version >/dev/null 2>&1; then
  echo "Git LFS is not installed. Install it with: sudo pacman -S git-lfs   then run: git lfs install"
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

declare -A reported_folders=()

echo "Checking $(git rev-parse --short HEAD)..."

# Every tracked file in HEAD, with its size: "<mode> <type> <id> <size>\t<path>"
while IFS= read -r -d '' entry; do
  meta="${entry%%$'\t'*}"
  path="${entry#*$'\t'}"
  size="${meta##* }"

  if [[ -n "${wants_lfs[$path]:-}" && -z "${in_lfs[$path]:-}" ]]; then
    report "$path should be stored in Git LFS but isn't. Fix: git rm --cached \"$path\" then add and commit it again with Git LFS installed."
  elif [[ -z "${in_lfs[$path]:-}" && "$size" =~ ^[0-9]+$ && "$size" -gt "$max_bytes" ]]; then
    report "$path is $((size / 1024 / 1024)) MB and not in Git LFS. Add its file type to .gitattributes."
  fi

  if [[ "$path" =~ ^(.*/)?(Saved|Intermediate|Binaries|DerivedDataCache)/ ]]; then
    folder="${BASH_REMATCH[1]}${BASH_REMATCH[2]}"
    if [[ -z "${reported_folders[$folder]:-}" ]]; then
      reported_folders["$folder"]=1
      report "$folder/ is a folder Unreal generates and shouldn't be committed. Remove it with: git rm -r --cached \"$folder\""
    fi
  fi

  base="${path##*/}"
  if [[ "$base" == ".env" || "$base" == .env.* || "$base" == *.pem || "$base" == *.key ]]; then
    report "$path looks like a secret file. Remove it, and change any password or key it held."
  fi
done < <(git ls-tree -r -z -l HEAD)

# 5. The data tables: column names, values and links between tables.
if [[ -d Data ]]; then
  if command -v python3 >/dev/null 2>&1; then
    if ! python3 Tools/check-data.py; then
      problems=$((problems + 1))
      echo "  - The checks that play with these numbers, or read these texts, wait until the tables are fixed."
    else
      # 6. The climb from a broke start to the way out (docs/progression.md).
      if ! python3 Tools/pacing.py --check; then
        problems=$((problems + 1))
      fi
      # 7. What an arrest leads to (docs/after-the-arrest.md).
      if ! python3 Tools/caught.py --check; then
        problems=$((problems + 1))
      fi
      # 9. Twelve weeks beside each rival crew (docs/rivals.md).
      if ! python3 Tools/turf.py --check; then
        problems=$((problems + 1))
      fi
      # 12. Every invented product on one ruler, and the fake beside the real one (docs/products.md).
      if ! python3 Tools/products.py --check; then
        problems=$((problems + 1))
      fi
      # 18. Twelve weeks of owning the laundromat (docs/fronts.md).
      if ! python3 Tools/fronts.py --check; then
        problems=$((problems + 1))
      fi
      # 10. Everything a player reads can be translated later (docs/translation.md).
      if ! python3 Tools/check-text.py; then
        problems=$((problems + 1))
      fi
      # 16. The dialogue, and the script and tag table made from it (Data/Story/README.md).
      if ! python3 Tools/story.py check; then
        problems=$((problems + 1))
      fi
    fi
    # 11. Every column fits its property in the C++ row struct (Data/row-structs.md).
    if ! python3 Tools/check-structs.py; then
      problems=$((problems + 1))
    fi
  else
    echo "  - Python 3 is not installed, so the data tables were not checked. Install it with: sudo pacman -S python"
  fi
fi

# 13. Unreal's own rules for its C++ types, which stop a build before it starts.
if command -v python3 >/dev/null 2>&1 && ! python3 Tools/check-unreal.py --rules; then
  problems=$((problems + 1))
fi

# 8. The docs: links, file names, table names and test counts.
if command -v python3 >/dev/null 2>&1 && ! python3 Tools/check-docs.py; then
  problems=$((problems + 1))
fi

# 14. The game's version and its save format (docs/builds-and-releases.md#versions-and-saves).
if command -v python3 >/dev/null 2>&1 && ! python3 Tools/versions.py --check; then
  problems=$((problems + 1))
fi

# 19. Every struct in the simulation is saved, or says why not (Plugins/FeloniousSim/Saving.md).
if command -v python3 >/dev/null 2>&1 && ! python3 Tools/check-saves.py; then
  problems=$((problems + 1))
fi

# 15. The status page: what exists for each part of the game (docs/status.md).
if command -v python3 >/dev/null 2>&1 && ! python3 Tools/status.py --check; then
  problems=$((problems + 1))
fi

# 17. The colors and fonts, the same on every page (docs/visual-style.md).
if command -v python3 >/dev/null 2>&1 && ! python3 Tools/make-style-sheet.py --check; then
  problems=$((problems + 1))
fi

if [[ $problems -gt 0 ]]; then
  echo
  echo "Found $problems problem(s). Ask Claude to help fix them before pushing."
  exit 1
fi

echo "  ✓ All clean: big files are in Git LFS, no generated folders or secrets are committed, and the data tables, dialogue, pacing, arrests, rivals, products, fronts, Unreal code, docs, versions, saves, status and colors check out."
