#!/usr/bin/env bash
# Makes the folder that is ready to drag into Cloudflare Pages, the host picked in
# docs/research/ads-and-visitor-counts.md. It only makes files on this PC: nothing goes
# online, and no account is needed.
#
#   1. Builds the browser game (Tools/build-prototype.sh), or copies a finished build.
#   2. Writes the values of Tools/prototype/website.json into the copy's online.js, which
#      holds the switches for a website. The repository's online.js is never changed.
#      Once the site has an address, the copy also gets its title, description, icon and the
#      picture for shared links, from docs/marketing/phone-page. With the counter on, it gets
#      privacy.html too, made from the words in docs/legal/privacy-notice.md.
#   3. Leaves out what nothing in the page loads, and stops when the folder couldn't be
#      uploaded. Tools/prototype/build/package-web.mjs does steps 2 and 3.
#
# The folder is Saved/Prototype/upload unless you name another. Beside it (never inside, so
# it isn't uploaded) a note called <folder>.made-by-package-web lists what this script put
# there. It only empties a folder when every file in it is still as that note says.
#
# Usage: bash Tools/package-web.sh [--from <built folder>] [--values <file>] [--page <folder>] [--notice <file>] [--zip] [folder]
#   --from    copy a finished build instead of building one
#   --values  read the switches from another file than Tools/prototype/website.json
#   --page    take head.html, share.png and icon.png from another folder than docs/marketing/phone-page
#   --notice  make privacy.html from another file than docs/legal/privacy-notice.md
#   --zip     also make <folder>.zip with index.html at its top, for itch.io

set -euo pipefail

REPO_ROOT="$(git -C "$(dirname "${BASH_SOURCE[0]}")" rev-parse --show-toplevel)"
HELPER="$REPO_ROOT/Tools/prototype/build/package-web.mjs"
NOTE_FIRST="Tools/package-web.sh made the folder beside this note, and empties it on the next run. These are its files:"

# refuse <sentences>: says why nothing was made, and stops.
refuse() {
  printf '%s\n' "$@" >&2
  exit 1
}

FROM=""
VALUES="$REPO_ROOT/Tools/prototype/website.json"
PAGE="$REPO_ROOT/docs/marketing/phone-page"
NOTICE="$REPO_ROOT/docs/legal/privacy-notice.md"
ZIP_WANTED=0
FOLDER=""
while (($#)); do
  case "$1" in
    --from | --values | --page | --notice)
      [[ -n "${2:-}" ]] || refuse "$1 needs a name after it. See the top of Tools/package-web.sh."
      case "$1" in
        --from) FROM="$2" ;;
        --values) VALUES="$2" ;;
        --page) PAGE="$2" ;;
        --notice) NOTICE="$2" ;;
      esac
      shift 2
      ;;
    --zip)
      ZIP_WANTED=1
      shift
      ;;
    -h | --help)
      sed -n '/^# Usage:/,/^$/p' "${BASH_SOURCE[0]}" | sed 's/^# \?//'
      exit 0
      ;;
    -*) refuse "There is no option called $1. See the top of Tools/package-web.sh." ;;
    *)
      [[ -z "$FOLDER" ]] || refuse "Name one folder, not two."
      FOLDER="$1"
      shift
      ;;
  esac
done
OUT="$(realpath -m -- "${FOLDER:-$REPO_ROOT/Saved/Prototype/upload}")"
NOTE="$OUT.made-by-package-web"
ZIP="$OUT.zip"
if [[ -n "$FROM" ]]; then
  [[ -d "$FROM" ]] || refuse "There is no folder called $FROM. Build one with: bash Tools/build-prototype.sh"
  FROM="$(realpath -- "$FROM")"
  case "$OUT/" in
    "$FROM"/?*) refuse "$OUT is inside the folder you're copying. Name a folder somewhere else." ;;
  esac
fi

# Node reads the switches. Emscripten brings one along, for a PC that has none of its own.
NODE="${NODE:-$(command -v node || true)}"
if [[ -z "$NODE" ]]; then
  source "$REPO_ROOT/Tools/prototype/build/emsdk-env.sh"
fi

BUILD_DIR="$(mktemp -d)"
trap 'rm -rf "$BUILD_DIR"' EXIT

# checksums <folder>: one line for every file in it, saying what is in the file.
checksums() {
  (cd "$1" && find . -mindepth 1 ! -type d ! -name .directory ! -name .DS_Store -print0 | xargs -0 -r sha256sum) | LC_ALL=C sort
}

# Is the folder ours to empty? Asked first, before a build that takes a while.
OURS=0
if [[ -f "$NOTE" && "$(head -n 1 "$NOTE")" == "$NOTE_FIRST" ]]; then
  OURS=1
fi
if [[ -e "$OUT" ]]; then
  [[ -d "$OUT" ]] || refuse "$OUT is a file, not a folder. Name another folder."
  if [[ -n "$(find "$OUT" -mindepth 1 ! -name .directory ! -name .DS_Store -print -quit)" ]]; then
    ((OURS)) || refuse "$OUT has files in it that this script didn't make, so it was left alone." \
      "Name a folder that is empty or doesn't exist yet, or move those files away."
    [[ -z "$(find "$OUT" -type l -print -quit)" ]] || refuse "$OUT has a link in it that this script didn't make." \
      "Move it away, or name another folder."
    checksums "$OUT" >"$BUILD_DIR/there"
    grep -E '^[0-9a-f]{64} ' "$NOTE" | LC_ALL=C sort >"$BUILD_DIR/known" || true
    CHANGED="$(LC_ALL=C comm -23 "$BUILD_DIR/there" "$BUILD_DIR/known" | cut -c67- | sed -n '1,5s/^\.\//  /p')"
    [[ -z "$CHANGED" ]] || refuse "These files in $OUT are new or changed since this script made the folder:" "$CHANGED" \
      "Nothing was touched. Move them somewhere safe and delete the folder, or name another folder."
  fi
fi
if ((ZIP_WANTED)) && [[ -e "$ZIP" ]] && ! { ((OURS)) && grep -qx "zip" "$NOTE"; }; then
  refuse "$ZIP is already there, and this script didn't make it. Move it away, or name another folder."
fi

# A mistake in the values is said now, not after the build.
"$NODE" "$HELPER" values "$REPO_ROOT/Tools/prototype/web/online.js" "$VALUES"

# Everything happens in a temporary folder, so a run that stops leaves the last good one alone.
SITE="$BUILD_DIR/site"
if [[ -n "$FROM" ]]; then
  mkdir "$SITE"
  cp -rL -- "$FROM/." "$SITE/" # -L copies what a link points to, so nothing outside is ever written to
else
  echo "Building the game first. It goes into a temporary folder, and from there into $OUT."
  bash "$REPO_ROOT/Tools/build-prototype.sh" "$SITE"
  echo
fi
"$NODE" "$HELPER" folder "$SITE" "$VALUES" "$BUILD_DIR/summary" "$ZIP_WANTED" "$PAGE" "$NOTICE"

if ((ZIP_WANTED)); then
  (cd "$SITE" && shopt -s dotglob && python3 -I -m zipfile -c "$BUILD_DIR/upload.zip" ./*)
fi

# Only now touch the folder. The note first lists the old files and the new ones, so a run
# that is cut off halfway can still tell that they're its own.
mkdir -p "$OUT"
checksums "$SITE" >"$BUILD_DIR/new"
OLD_ZIP=0
if ((OURS)) && grep -qx "zip" "$NOTE"; then
  OLD_ZIP=1
fi
{
  echo "$NOTE_FIRST"
  if ((ZIP_WANTED || OLD_ZIP)); then echo "zip"; fi
  if ((OURS)); then grep -E '^[0-9a-f]{64} ' "$NOTE" || true; fi
  cat "$BUILD_DIR/new"
} >"$BUILD_DIR/note"
cp "$BUILD_DIR/note" "$NOTE"
find "$OUT" -mindepth 1 -delete
cp -r "$SITE/." "$OUT/"
# A zip from an earlier run would hold old values, and could be uploaded by mistake.
if ((OLD_ZIP)); then
  rm -f "$ZIP"
fi
if ((ZIP_WANTED)); then
  mv "$BUILD_DIR/upload.zip" "$ZIP"
fi
{
  echo "$NOTE_FIRST"
  if ((ZIP_WANTED)); then echo "zip"; fi
  cat "$BUILD_DIR/new"
} >"$NOTE"

echo "Ready: $OUT"
cat "$BUILD_DIR/summary"
if ((ZIP_WANTED)); then
  echo "Zip for itch.io: $ZIP"
fi
echo
echo "Nothing has gone online. To try the folder on this PC, type this and open http://localhost:8000"
echo "  python3 -m http.server 8000 --directory \"$OUT\""
echo "When you want it online: in Cloudflare, make a Pages project, choose to upload your files,"
echo "and drag the folder $OUT into the box. That makes the game public."
if ((ZIP_WANTED)); then
  echo "For itch.io instead: make a project of the kind HTML, upload the zip, and keep it a draft until you've looked."
fi
echo "All the steps: docs/research/ads-and-visitor-counts.md, under \"When we're ready\"."
