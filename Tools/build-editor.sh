#!/usr/bin/env bash
# Compiles the game's C++ code for the editor (the same build the editor asks
# for when it says modules are out of date). Close the editor first.
# Usage: bash Tools/build-editor.sh

source "$(dirname "${BASH_SOURCE[0]}")/unreal-env.sh"

exec "$UE_ROOT/Engine/Build/BatchFiles/Linux/Build.sh" \
  "${PROJECT_NAME}Editor" Linux Development \
  -Project="$PROJECT_FILE" -WaitMutex "$@"
