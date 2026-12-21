#!/usr/bin/env bash
# Makes the VS Code project files (FeloniousActivity.code-workspace and .vscode/).
# Run it after creating the project, and again after adding or removing C++ files.
# Usage: bash Tools/generate-project-files.sh

source "$(dirname "${BASH_SOURCE[0]}")/unreal-env.sh"

generator="$UE_ROOT/Engine/Build/BatchFiles/Linux/GenerateProjectFiles.sh"
if [[ ! -f "$generator" ]]; then
  generator="$UE_ROOT/GenerateProjectFiles.sh"
fi

exec bash "$generator" -project="$PROJECT_FILE" -game -vscode "$@"
