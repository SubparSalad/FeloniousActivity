#!/usr/bin/env bash
# Adds "Felonious Activity" to your desktop's app launcher, so the project
# opens in the Unreal Editor with a click. Run it again if you move the repository.
# Usage: bash Tools/install-desktop-launcher.sh

# Stop at the first thing that fails, the setup below included: without it the lines after would run with
# empty folder names. realpath finds the script itself when it was started through a link.
set -euo pipefail
source "$(dirname "$(realpath "${BASH_SOURCE[0]}")")/unreal-env.sh"

# The desktop's own rule: XDG_DATA_HOME only counts when it is a whole path, from / on.
# Anything else would put the launcher in the folder this was started from.
data_home="${XDG_DATA_HOME:-}"
if [[ "$data_home" != /* ]]; then
  if [[ -z "${HOME:-}" ]]; then
    echo "HOME isn't set, so there is no app launcher folder (~/.local/share/applications) to add to." >&2
    exit 1
  fi
  data_home="$HOME/.local/share"
fi
apps_dir="$data_home/applications"
launcher="$apps_dir/felonious-activity-editor.desktop"
mkdir -p "$apps_dir"

# for_exec <text>: the text as one quoted word of a launcher's Exec line. Inside the quotes a
# launcher reads " ` $ and \ as its own signs unless a backslash stands in front, that backslash
# is doubled because the file reads backslashes once more, and % starts a code unless doubled.
for_exec() {
  local text="$1"
  text="${text//\\/\\\\\\\\}"
  text="${text//\"/\\\\\"}"
  text="${text//\`/\\\\\`}"
  text="${text//\$/\\\\\$}"
  text="${text//%/%%}"
  printf '"%s"' "$text"
}

cat > "$launcher" <<DESKTOP
[Desktop Entry]
Type=Application
Name=Felonious Activity
Comment=Open the Felonious Activity project in the Unreal Editor
Exec=env $(for_exec "UE_ROOT=$UE_ROOT") bash $(for_exec "$REPO_ROOT/Tools/open-editor.sh")
Icon=applications-games
Terminal=false
Categories=Development;Game;
DESKTOP

if command -v update-desktop-database >/dev/null 2>&1; then
  update-desktop-database "$apps_dir" >/dev/null 2>&1 || true
fi

echo "Added \"Felonious Activity\" to your app launcher ($launcher)."
