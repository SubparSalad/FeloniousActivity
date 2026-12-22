#!/usr/bin/env bash
# Compiles the game's C++ code for the editor (the same build the editor asks
# for when it says modules are out of date). Close the editor first.
# Usage: bash Tools/build-editor.sh

source "$(dirname "${BASH_SOURCE[0]}")/unreal-env.sh"

# The time this build started is kept once it works, so Tools/test-unreal.sh can tell when the
# C++ has changed since. A file changed while it builds counts as changed.
mkdir -p "$REPO_ROOT/Saved"
touch "$REPO_ROOT/Saved/BuildStarted"

"$UE_ROOT/Engine/Build/BatchFiles/Linux/Build.sh" \
  "${PROJECT_NAME}Editor" Linux Development \
  -Project="$PROJECT_FILE" -WaitMutex "$@"

mv -f "$REPO_ROOT/Saved/BuildStarted" "$REPO_ROOT/Saved/LastEditorBuild"
