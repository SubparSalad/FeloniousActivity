#!/usr/bin/env bash
# Packages the game into a folder that runs without the editor, as Platforms > Linux >
# Package Project does, and writes down exactly what it was made from.
#
# Usage:
#   bash Tools/package-game.sh             a test build for yourself: the console, stat commands and log work
#   bash Tools/package-game.sh --shipping  a build for somebody else: everything committed and pushed, with a new version
#
# Builds go to ~/Dev/Builds, each in a folder of its own, such as test-2027-03-14-1530
# or 0.1.0. Put BUILDS_DIR=/some/folder in front to use another place.
# The guide is docs/guides/making-a-build.md.

set -euo pipefail

usage() {
  sed -n '5,7s/^# \{0,1\}//p' "${BASH_SOURCE[0]}"
}

stop() {
  echo "$1" >&2
  exit 1
}

KIND=Development
case "${1:-}" in
  "") ;;
  --shipping) KIND=Shipping ;;
  -h | --help)
    usage
    exit 0
    ;;
  *)
    echo "Unknown option: $1" >&2
    usage >&2
    exit 2
    ;;
esac

# realpath finds the script itself when it was started through a link.
source "$(dirname "$(realpath "${BASH_SOURCE[0]}")")/unreal-env.sh"

if [[ -z "${BUILDS_DIR:-}" && -z "${HOME:-}" ]]; then
  stop "HOME isn't set, so the usual place for builds (~/Dev/Builds) can't be worked out. Set BUILDS_DIR to the folder they go in."
fi
BUILDS_DIR="$(realpath -m "${BUILDS_DIR:-$HOME/Dev/Builds}")"
if [[ "$BUILDS_DIR/" == "$REPO_ROOT"/* ]]; then
  stop "BUILDS_DIR is inside the repository. Builds are huge, so they go somewhere else, such as ~/Dev/Builds."
fi

# What the build is made from. A build for somebody else has to be possible to make again
# from GitHub, and its version has to be new, or nobody can tell two builds apart.
VERSION="$(python3 "$REPO_ROOT/Tools/versions.py" --version)"
CHANGES="$(git -C "$REPO_ROOT" status --short --untracked-files=all)"
if [[ "$KIND" == "Shipping" ]]; then
  python3 "$REPO_ROOT/Tools/versions.py" --release || exit 1
  if [[ -n "$CHANGES" ]]; then
    stop "These changes aren't committed yet. Commit and push them first, then package again:"$'\n'"$CHANGES"
  fi
  # Committed isn't enough: a commit that only this PC has can't be built again from GitHub.
  # This looks at what Git remembers of GitHub from the last push or pull, so it needs no network.
  if [[ -n "$(git -C "$REPO_ROOT" rev-list -1 HEAD --not --remotes)" ]]; then
    stop "The last commit isn't on GitHub yet. Push it first (in VS Code: Sync Changes), then package again."
  fi
  NAME="$VERSION"
else
  NAME="test-$(date +%Y-%m-%d-%H%M)"
  if [[ -n "$CHANGES" ]]; then
    echo "Note: this build has uncommitted changes in it. That's fine for a test."
  fi
fi

OUT="$BUILDS_DIR/$NAME"
if [[ -e "$OUT" ]]; then
  stop "$OUT is already there. If nobody else has that build, delete the folder and try again."
fi
if pgrep -f "^(/.*/)?UnrealEditor .*$PROJECT_NAME\.uproject" >/dev/null; then
  echo "Note: the editor is open. Whatever you haven't saved there (Ctrl+Shift+S) won't be in the build."
fi

# The build gets its real name only once it's whole, so a folder called 0.1.0 can be trusted.
UNFINISHED="$BUILDS_DIR/unfinished"
rm -rf "$UNFINISHED"
mkdir -p "$UNFINISHED"
LOG="$UNFINISHED/package.log"

failed() {
  echo >&2
  echo "$1" >&2
  stop "The log is $LOG. Ask Claude: \"Packaging failed. Read that log and tell me why.\""
}

# Meant to match what the editor's own Package Project passes: it prints that line, starting
# with BuildCookRun, in the Output Log. Which maps go in comes from Project Settings >
# Packaging, so there are none here.
FLAGS=(
  -project="$PROJECT_FILE" -platform=Linux -clientconfig="$KIND" -noP4 -utf8output
  -build -cook -stage -package -pak -iostore -compressed -prereqs
  -archive -archivedirectory="$UNFINISHED"
)
if [[ -f "$UE_ROOT/Engine/Build/InstalledBuild.txt" ]]; then
  FLAGS+=(-installed)
fi
# Unreal's profiler thread can crash as the program starts and leave it asleep for good, so it stays off.
COOKER="-notracethreading"
# Unreal's cache server is only looked for at the IPv6 address [::1]. Some VPNs switch IPv6 off,
# and then the cook crashes, so it goes without the server.
if [[ "$(cat /proc/sys/net/ipv6/conf/lo/disable_ipv6 2>/dev/null)" == 1 ]]; then
  COOKER+=" -SkipZenStore"
fi
FLAGS+=("-AdditionalCookerOptions=$COOKER")
if [[ "$KIND" == "Shipping" ]]; then
  # The files that make a crash readable are kept apart, below, and never handed out.
  FLAGS+=(-nodebuginfo)
fi

echo "Packaging a $KIND build. The first one takes long, because every shader is made again."
if ! "$UE_ROOT/Engine/Build/BatchFiles/RunUAT.sh" BuildCookRun "${FLAGS[@]}" 2>&1 | tee "$LOG"; then
  failed "Unreal couldn't package the game."
fi

GAME="$UNFINISHED/Linux"
PROGRAM="$PROJECT_NAME"
if [[ "$KIND" == "Shipping" ]]; then
  PROGRAM="$PROJECT_NAME-Linux-Shipping"
fi
for expected in "$GAME/$PROJECT_NAME.sh" "$GAME/$PROJECT_NAME/Binaries/Linux/$PROGRAM"; do
  if [[ ! -f "$expected" ]]; then
    failed "Unreal says it finished, but $expected isn't there, so this isn't a $KIND build that can be played."
  fi
done

# The same goes for the game the player starts.
sed -i "s/ $PROJECT_NAME \"\$@\"/ $PROJECT_NAME -notracethreading \"\$@\"/" "$GAME/$PROJECT_NAME.sh"
grep -q -- -notracethreading "$GAME/$PROJECT_NAME.sh" || echo "Note: the start file isn't as expected, so it starts with the profiler on."
unreal_version() {
  python3 -c 'import json, sys
print("{MajorVersion}.{MinorVersion}.{PatchVersion}".format(**json.load(open(sys.argv[1]))))' \
    "$UE_ROOT/Engine/Build/Build.version" 2>/dev/null || echo "unknown"
}
{
  echo "Felonious Activity ${VERSION:-(no version yet)}"
  echo "Kind:   $KIND"
  echo "Made:   $(date '+%Y-%m-%d %H:%M')"
  echo "Commit: $(git -C "$REPO_ROOT" rev-parse HEAD)${CHANGES:+, with uncommitted changes}"
  echo "Unreal: $(unreal_version)"
  echo "Saves:  $(python3 "$REPO_ROOT/Tools/versions.py" --saves)"
} >"$GAME/build-info.txt"

# The fonts are free to ship, as long as their licenses travel with them (docs/look/visual-style.md#fonts).
# So does the license of the star data behind the night sky (SourceArt/Environment/Sky).
for license in "$REPO_ROOT"/SourceArt/UI/Fonts/*-License.txt "$REPO_ROOT"/SourceArt/Environment/Sky/*-License.txt; do
  if [[ -f "$license" ]]; then
    mkdir -p "$GAME/Licenses"
    cp "$license" "$GAME/Licenses/"
  fi
done
# Epic asks for its notice, with this year in it (docs/legal/credits.md).
CREDITS="$REPO_ROOT/docs/legal/credits.txt"
if [[ -f "$CREDITS" ]]; then
  mkdir -p "$GAME/Licenses"
  sed "s/{YEAR}/$(date '+%Y')/g" "$CREDITS" >"$GAME/Licenses/Credits.txt"
fi

if [[ "$KIND" == "Shipping" ]]; then
  mkdir "$UNFINISHED/Symbols"
  if ! cp "$REPO_ROOT/Binaries/Linux/$PROGRAM"* "$UNFINISHED/Symbols/" 2>/dev/null; then
    echo "Note: found no symbol files in Binaries/Linux/, so a crash in this build will be hard to read."
  fi
  ARCHIVE="$PROJECT_NAME-$VERSION-linux.tar.gz"
  echo "Making the file to hand over..."
  tar -C "$UNFINISHED" -czf "$UNFINISHED/$ARCHIVE" --transform "flags=r;s|^Linux|$PROJECT_NAME-$VERSION|" Linux
fi
mv "$UNFINISHED" "$OUT"

echo
echo "Done in $((SECONDS / 60)) minutes: $OUT"
echo "  Play it:      $OUT/Linux/$PROJECT_NAME.sh"
if [[ "$KIND" == "Shipping" ]]; then
  echo "  It saves in:  ~/.config/Epic/$PROJECT_NAME/Saved/ (every Shipping build shares it)"
  echo "  Give people:  $OUT/$ARCHIVE"
  echo "  Keep private: $OUT/Symbols/ (a crash in this build can't be read without it)"
else
  echo "  It saves in:  $OUT/Linux/$PROJECT_NAME/Saved/"
fi
