#!/usr/bin/env bash
# Shared setup for the Unreal helper scripts. Not meant to be run by itself.
# Finds the repository, its .uproject and the Linux Unreal Engine install.
#
# Unreal's location: $UE_ROOT if set, otherwise ~/UnrealEngine/5.9.
# To set it permanently in fish:  set -Ux UE_ROOT /path/to/UnrealEngine/5.9
# In bash:                        echo 'export UE_ROOT=/path/to/UnrealEngine/5.9' >> ~/.bashrc

set -euo pipefail

REPO_ROOT="$(git -C "$(dirname "$(realpath "${BASH_SOURCE[0]}")")" rev-parse --show-toplevel)"
if [[ -z "${UE_ROOT:-}" && -z "${HOME:-}" ]]; then
  echo "HOME isn't set, so Unreal's usual place (~/UnrealEngine/5.9) can't be worked out. Set UE_ROOT to the folder Unreal is in." >&2
  exit 1
fi
UE_ROOT="${UE_ROOT:-$HOME/UnrealEngine/5.9}"

if [[ ! -x "$UE_ROOT/Engine/Binaries/Linux/UnrealEditor" ]]; then
  echo "Can't find Unreal Engine at: $UE_ROOT" >&2
  echo "Install it as in docs/guides/project-setup.md (step 3), or point UE_ROOT at it." >&2
  exit 1
fi

shopt -s nullglob
uprojects=("$REPO_ROOT"/*.uproject)
shopt -u nullglob

if [[ ${#uprojects[@]} -eq 0 ]]; then
  echo "No .uproject in $REPO_ROOT yet. Create the Unreal project first (docs/guides/project-setup.md, step 5)." >&2
  exit 1
fi
if [[ ${#uprojects[@]} -gt 1 ]]; then
  echo "More than one .uproject in $REPO_ROOT; there should be exactly one." >&2
  exit 1
fi

PROJECT_FILE="${uprojects[0]}"
PROJECT_NAME="$(basename "$PROJECT_FILE" .uproject)"
