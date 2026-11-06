#!/usr/bin/env bash
# Server-side near-stalker scan: `.debug creaturehp` (Northgate Rebel 41015 + Frenzied Stalker 35627 within 70 yd of
# Crowley) every GAP s, N samples, each block stamped in UTC. Usage: creaturehp-scan.sh <slice> <N> <GAP> <out>
set -euo pipefail
S=$1; N=$2; GAP=$3; OUT=$4
cd /home/accoleon/wowmidnight
for k in $(seq 1 "$N"); do
  { echo "=== sample $k $(date -u +%FT%TZ)"; tools/observe/observe "$S" console ".debug creaturehp 654 -1619.57 1498.06 70 35627 41015"; } >> "$OUT"
  if [ "$k" -lt "$N" ]; then sleep "$GAP"; fi
done
grep -c . "$OUT"
