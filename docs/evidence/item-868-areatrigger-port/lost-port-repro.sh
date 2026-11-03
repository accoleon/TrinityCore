#!/usr/bin/env bash
# Lost-port repro: a questing bot on Darnassus Fishing Dailies step 4 (target Rut'theran, trip over edge 46 / trigger 527)
# starts its trip at the fishing trainer; once its trip opens it is GM-teleported into trigger 527's centre.
# usage: repro2.sh <bot> <rounds> <delay_s_after_trip_open>
set -u
cd /home/accoleon/wowmidnight
O=(tools/observe/observe slice-868)
bot=$1; n=$2; d=${3:-1}
for i in $(seq 1 "$n"); do
  echo "== round $i $(date +%T.%N | cut -c1-12)"
  "${O[@]}" console "bots teleport $bot 9838.5 2431.6 1315.8 1" 2>&1 | tail -1
  "${O[@]}" console "bots guide stage $bot 4 Daily Guides\\Classic Dailies\\Darnassus\\Darnassus Fishing Dailies" 2>&1 | tail -1
  "${O[@]}" wait --log Bots.log --grep "$bot' (travelling by air|detours|passes vendor)|$bot' .*mount" --from now --timeout 10 2>&1 | tail -1
  sleep "$d"
  "${O[@]}" console "bots teleport $bot 9947.5 2628.0 1316.5 1" 2>&1 | tail -1
  "${O[@]}" wait --log Bots.log --grep "$bot' leaves area trigger 527" --from now --timeout 6 2>&1 | tail -1
  sleep 2
  "${O[@]}" console "bots position $bot" 2>&1 | grep "is online at"
done
