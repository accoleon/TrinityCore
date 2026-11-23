#!/bin/bash
# Decay staging (item 1144): three mages (one per party) leave combat by .bots teleport to Stormwind, stay out of combat
# for $1 seconds (30 s regen interrupt + decay ticks of 1 charge per 5 s), then .bots teleport next to their party's tank.
O=/home/accoleon/wowmidnight/tools/observe/observe; S=slice-i1144; WAIT=${1:-38}
declare -A TANK=( [Kmagb]=Kbmta [Kmagg]=Kbmtc [Kmagd]=Kbmtb )
for m in "${!TANK[@]}"; do $O $S console ".bots teleport $m Stormwind" & done; wait
echo "out at $(date +%s%3N)"
$O $S wait --for "$WAIT" >/dev/null
for m in "${!TANK[@]}"; do
  pos=$($O $S console ".bots position ${TANK[$m]}" | head -1 | sed -E 's/.*at \(([-0-9.]+), ([-0-9.]+), ([-0-9.]+)\) map ([0-9]+).*/\1 \2 \3 \4/')
  $O $S console ".bots teleport $m $pos" &
done; wait
echo "back at $(date +%s%3N)"
