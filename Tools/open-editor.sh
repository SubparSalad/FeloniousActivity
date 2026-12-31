#!/usr/bin/env bash
# Opens Felonious Activity in the Unreal Editor.
# Usage: bash Tools/open-editor.sh
#
# The editor runs in X11 mode (through XWayland on a Wayland desktop such as
# KDE Plasma). Epic's SDL3 notes say the editor is unusable under pure Wayland:
# mouse clicks don't register. To try Wayland anyway: SDL_VIDEODRIVER=wayland bash Tools/open-editor.sh

# Stop at the first thing that fails, the setup below included: without it the lines after would run with
# empty folder names. realpath finds the script itself when it was started through a link.
set -euo pipefail
source "$(dirname "$(realpath "${BASH_SOURCE[0]}")")/unreal-env.sh"

export SDL_VIDEODRIVER="${SDL_VIDEODRIVER:-x11}"

# At most 60 frames a second, so the editor leaves the graphics card room for the rest of the desktop.
exec "$UE_ROOT/Engine/Binaries/Linux/UnrealEditor" "$PROJECT_FILE" -ExecCmds="t.MaxFPS 60" -notracethreading "$@"
