#!/usr/bin/env bash
# Puts the line and jar try-out page into one folder. From the project's folder:
#   bash Tools/prototype/hands/build.sh
#   python3 -m http.server 8000 --directory Saved/Hands
# then open http://localhost:8000. No compiler is needed.
set -euo pipefail
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
OUT="$(realpath -m "${1:-$HERE/../../../Saved/Hands}")"
mkdir -p "$OUT"
for file in kit.css style.css art.js words.js line.js line.css jars.js jars.css handsounds.js; do
  cp "$HERE/../web/$file" "$OUT/"
done
cp "$HERE/index.html" "$HERE/main.js" "$HERE/standin.js" "$HERE/hands.css" "$OUT/"
echo "Built $OUT"
