#!/usr/bin/env bash
# Shared setup for the browser prototype's scripts. Not meant to be run by itself.
# Finds Emscripten, the compiler that turns C++ into WebAssembly, at the one
# version every build uses, so two builds of the same code give the same answers.
#
# Emscripten's location: $EMSDK_ROOT if set, otherwise ~/emsdk. To install it (2 GB):
#   git clone https://github.com/emscripten-core/emsdk ~/emsdk
#   ~/emsdk/emsdk install 7.0.5 && ~/emsdk/emsdk activate 7.0.5

EMSDK_VERSION=7.0.5
if [[ -z "${EMSDK_ROOT:-}" && -z "${HOME:-}" ]]; then
  echo "HOME isn't set, so Emscripten's usual place (~/emsdk) can't be worked out. Set EMSDK_ROOT to the folder it is in." >&2
  exit 1
fi
EMSDK_ROOT="${EMSDK_ROOT:-$HOME/emsdk}"

if [[ ! -f "$EMSDK_ROOT/emsdk_env.sh" ]]; then
  echo "Can't find Emscripten at: $EMSDK_ROOT" >&2
  echo "Install it with the commands at the top of ${BASH_SOURCE[0]}, or point EMSDK_ROOT at it." >&2
  exit 1
fi
# shellcheck disable=SC1091
source "$EMSDK_ROOT/emsdk_env.sh" >/dev/null 2>&1
export EMSDK_ROOT="$EMSDK" # its own script clears it, and one script here runs another

FOUND_VERSION="$(em++ -dumpversion 2>/dev/null || echo none)"
if [[ "$FOUND_VERSION" != "$EMSDK_VERSION" ]]; then
  echo "The browser prototype needs Emscripten $EMSDK_VERSION, but $EMSDK_ROOT has: $FOUND_VERSION" >&2
  echo "Fix: $EMSDK_ROOT/emsdk install $EMSDK_VERSION && $EMSDK_ROOT/emsdk activate $EMSDK_VERSION" >&2
  exit 1
fi
NODE="${EMSDK_NODE:-node}"
