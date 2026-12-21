#!/usr/bin/env bash
# Opens Felonious Activity in the Unreal Editor.
# Usage: bash Tools/open-editor.sh
# If menus misbehave under Wayland: SDL_VIDEODRIVER=x11 bash Tools/open-editor.sh

source "$(dirname "${BASH_SOURCE[0]}")/unreal-env.sh"

exec "$UE_ROOT/Engine/Binaries/Linux/UnrealEditor" "$PROJECT_FILE" "$@"
