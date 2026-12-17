#!/usr/bin/env bash
# One set of Twin Fangs pulls: telemetry encounter N --ref per pull, the Submerge+Slick window (i1847a submerge_window.py)
# and the Vile Flood window (i1847e flood_window.py). Usage: measure.sh <slice> <set> <enc,enc,...>
set -euo pipefail
slice=$1 set=$2 encs=$3
root=/home/accoleon/wowmidnight
tree=$root/stacks/active/$slice/tree
ev=$tree/docs/evidence/i1847f/$set
db=$root/stacks/active/$slice/logs/worldserver/bots-events.sqlite
mkdir -p "$ev"
for n in ${encs//,/ }; do
  $root/tools/telemetry/telemetry "$slice" encounter "$n" --ref > "$ev/encounter-$n-ref.txt"
  $root/tools/telemetry/telemetry "$slice" encounter "$n" --ref --json > "$ev/encounter-$n-ref.json"
done
python3 -I $tree/docs/evidence/i1847a/scripts/submerge_window.py "$db" --encounters "$encs" \
  --retail $tree/docs/evidence/i1847a/retail-window.json --json "$ev/submerge-window.json" > "$ev/submerge-window.txt"
python3 -I $tree/docs/evidence/i1847e/scripts/flood_window.py "$db" --encounters "$encs" --json "$ev/flood-window.json" > "$ev/flood-window.txt"
tail -6 "$ev/submerge-window.txt"; tail -3 "$ev/flood-window.txt"
