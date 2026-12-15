#!/usr/bin/env bash
# Usage: scan-sites.sh SLICE BOT OUTDIR - per site in sites.txt: teleport BOT there, wait until it is on the map, run
# .bots liquidscan and write the console answer to OUTDIR/<label>.txt.
set -euo pipefail
slice=$1 bot=$2 out=$3; here=$(dirname "$0"); obs=/home/accoleon/wowmidnight/tools/observe/observe
mkdir -p "$out"
grep -v '^#' "$here/sites.txt" | while read -r label map x y z r s; do
  tz=$(python3 -c "print($z+2)")
  $obs "$slice" console ".bots teleport $bot $x $y $tz $map" | tail -1
  $obs "$slice" wait --console "bots position $bot" --grep "map $map," --timeout 60 | tail -1
  $obs "$slice" console ".bots liquidscan $bot $x $y $z $r $s" > "$out/$label.txt"
  echo "$label: $(tail -1 "$out/$label.txt")"
done
