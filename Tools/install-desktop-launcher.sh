#!/usr/bin/env bash
# Adds "Felonious Activity" to your desktop's app launcher, so the project
# opens in the Unreal Editor with a click. Run it again if you move the repository.
# Usage: bash Tools/install-desktop-launcher.sh

source "$(dirname "${BASH_SOURCE[0]}")/unreal-env.sh"

apps_dir="${XDG_DATA_HOME:-$HOME/.local/share}/applications"
launcher="$apps_dir/felonious-activity-editor.desktop"
mkdir -p "$apps_dir"

cat > "$launcher" <<DESKTOP
[Desktop Entry]
Type=Application
Name=Felonious Activity
Comment=Open the Felonious Activity project in the Unreal Editor
Exec=env "UE_ROOT=$UE_ROOT" bash "$REPO_ROOT/Tools/open-editor.sh"
Icon=applications-games
Terminal=false
Categories=Development;Game;
DESKTOP

if command -v update-desktop-database >/dev/null 2>&1; then
  update-desktop-database "$apps_dir" >/dev/null 2>&1 || true
fi

echo "Added \"Felonious Activity\" to your app launcher ($launcher)."
