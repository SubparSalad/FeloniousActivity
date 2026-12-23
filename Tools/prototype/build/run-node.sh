#!/usr/bin/env bash
# run_node <script> <what it needs>: runs one of the browser game's scripts in Node, and stops it
# when it never ends. Not meant to be run by itself: Tools/test-prototype.sh uses it, with Node in $NODE.
#
# Node 24 can hang as it closes. It waits for its helper threads, and one of those may be waiting for
# memory that only the main thread could free: https://github.com/nodejs/node/issues/64274
# The helpers that ask for memory are two of its compilers, which Node 22 didn't have on. They only make
# long-running JavaScript faster, so the tests do without them and come out the same. Should it hang all
# the same, the time limit ends it, and it counts as failed.

run_node() {
  local Answer=0 Limit="${NODE_LIMIT:-300}" # in seconds; the longest script takes well under one minute
  # In the foreground, so Ctrl-C still reaches Node.
  timeout --foreground --kill-after=5 "$Limit" "$NODE" --no-maglev --no-concurrent-sparkplug "$@" || Answer=$?
  if [[ "$Answer" == 124 || "$Answer" == 137 ]]; then
    echo "  ✗ $(basename "$1") didn't end within $Limit seconds and was stopped. If it printed that all went well, Node hung while closing: run the check again." >&2
  fi
  return "$Answer"
}
