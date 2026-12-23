#!/usr/bin/env bash
# Makes the VS Code project files (FeloniousActivity.code-workspace and .vscode/).
# Run it after creating the project, and again after adding or removing C++ files.
# Usage: bash Tools/generate-project-files.sh

# Stop at the first thing that fails, the setup below included: without it the lines after would run with
# empty folder names. realpath finds the script itself when it was started through a link.
set -euo pipefail
source "$(dirname "$(realpath "${BASH_SOURCE[0]}")")/unreal-env.sh"

generator="$UE_ROOT/Engine/Build/BatchFiles/Linux/GenerateProjectFiles.sh"
if [[ ! -f "$generator" ]]; then
  generator="$UE_ROOT/GenerateProjectFiles.sh"
fi

exec bash "$generator" -project="$PROJECT_FILE" -game -vscode "$@"
